
#ifdef __ANDROID__

#include "MessageQueueDefinitions.h"
#include "OSUtilities.h"
#include "AndroidAshmemAllocator.h"

#include "android/ndk-version.h"
#include "ashmem/shm.h"
#if __ANDROID_API_LEVEL__ > 28
#include "sharedmem.h"
#endif
#include <sys/socket.h>
#include <sys/un.h>
#include <map>
#include "Locks.h"
#include "ashmem/ancillary.h"
#include "ashmem/ashmem-dev.h"
#include <thread>
#include "Logger.h"
#include <android/log.h>

using namespace InuDev;

#define ROUND_UP(N, S) ((((N) + (S) - 1) / (S)) * (S))

InuCommon::BLock CFdServer::sInstanceLock;
std::weak_ptr<CFdServer> CFdServer::sTheInstance;

int CFdServer::serverThread()
{
    OpenSocket();
    mStartedListening = true;
    sockaddr_un addr;
    socklen_t addrLen = sizeof(addr);
    int sendsock;

    //Listening loop
    while (mContinueWorking && (sendsock = accept(mListeningSock, (struct sockaddr *) &addr, &addrLen)) != -1) {
        char ashmemName[ASHMEM_MAX_NAME_SIZE];

        if (recv(sendsock, ashmemName, ASHMEM_MAX_NAME_SIZE, 0) != ASHMEM_MAX_NAME_SIZE) {
            //DBG ("%s: ERROR: recv() returned not %d bytes", __PRETTY_FUNCTION__, sizeof(shmid));
            InuCommon::CLogger::Write("CFdServer::serverThread recv() error" , InuCommon::CLogger::eError, INUSERVICE_LOG_PREFIX);
            close(sendsock);
            continue;
        }

        InuCommon::WriteLock wlock(mMapLock);
        auto it = mAshmemMap.find(std::string(ashmemName));
        if (it != mAshmemMap.end())
        {
            if (ancil_send_fd(sendsock, (uint32_t)it->second.mInstanceID) != 0)
            {
                InuCommon::CLogger::Write("CFdServer::serverThread ancil_send_fd() error" , InuCommon::CLogger::eError, INUSERVICE_LOG_PREFIX);
            }
        }

        close(sendsock);
    }

    mStartedListening = false;

    return 0;
}

int CFdServer::OpenSocket()
{
    mListeningSock = socket(AF_UNIX, SOCK_STREAM, 0);

    sockaddr_un addr;
    memset(&addr, 0, sizeof(addr)); //set to 0's
    addr.sun_family = AF_UNIX;
    std::string socketName = ASHMEM_SOCK_NAME + std::to_string(InuCommon::COsUtilities::ProcessID());

    std::strcpy(&addr.sun_path[1], socketName.c_str());

    //Bind the socket
    int bindLen = sizeof(addr.sun_family) + strlen(&addr.sun_path[1]) + 1;

    if (bind(mListeningSock, (struct sockaddr *) &addr, bindLen) != 0)
    {
        InuCommon::CLogger::Write("CFdServer::OpenSocket bind() error" , InuCommon::CLogger::eError, INUSERVICE_LOG_PREFIX);

        return -1;
    }

    if (listen(mListeningSock, 4) != 0)
    {
        InuCommon::CLogger::Write("CFdServer::OpenSocket listen() error" , InuCommon::CLogger::eError, INUSERVICE_LOG_PREFIX);
        return -1;
    }
    return mListeningSock;
}

CFdServer::CFdServer() : mStartedListening(false), mContinueWorking(true), mWorkingThread(std::bind(&CFdServer::serverThread,this))
{
    while(!mStartedListening)
    {
        InuCommon::COsUtilities::sleep(1);
    }
}

CFdServer::~CFdServer()
{
    InuCommon::WriteLock  wLocker(sInstanceLock);
    mContinueWorking = false;
    shutdown(mListeningSock, 0);
    close(mListeningSock);
    mWorkingThread.join();
}

std::shared_ptr<CFdServer> CFdServer::Instance()
{
    std::shared_ptr<CFdServer> instance = sTheInstance.lock();
    if (instance == nullptr)
    {
        instance = CreateInstance();
    }
    return instance;
}

std::shared_ptr<CFdServer> CFdServer::CreateInstance()
{

    InuCommon::WriteLock  wLocker(sInstanceLock);
    std::shared_ptr<CFdServer> instance = sTheInstance.lock();
    // This statement is required when more than one thread tries to create the object at the same time
    if (instance == NULL)
    {
        instance = std::make_shared<CFdServer>();
        sTheInstance = instance;
    }
    return instance;
}



void InuDev::CAndroidAshmemAllocator::AllocateSmBuffer(CSharedMemoryBlockContainer& iSmContainer)
{
    volatile static uint64_t counterID = 0;
    iSmContainer.mPtr = nullptr;
    iSmContainer.mOffset = 0;
    if (mContainer.mPtr != 0 && mLastOffset < mBufferSize* mNum)
    {
          CSharedMemoryPoolBlockData* headerData = (CSharedMemoryPoolBlockData*)mContainer.mPtr;
         headerData->mPoolBlocksData[mBlockCounter].mBlockCount = mBlockCounter;
         headerData->mPoolBlocksData[mBlockCounter].mGenerationCount = 0;
         headerData->mPoolBlocksData[mBlockCounter].mInstanceID = counterID;
         headerData->mPoolBlocksData[mBlockCounter].mOffset = mLastOffset;
         headerData->mPoolBlocksData[mBlockCounter].mAllocationPtr = (char*)mContainer.mPtr + SM_HEADER_SIZE + (mLastOffset);

        iSmContainer.mPtr = (char*)mContainer.mPtr + SM_HEADER_SIZE+ mLastOffset;
        iSmContainer.mOffset = mLastOffset;
        iSmContainer.mName = mName;
        iSmContainer.mInstanceID = counterID++;
        iSmContainer.mBufferSize = mBufferSize;
        mLastOffset += mBufferSize;
        iSmContainer.mBlockCount = uint32_t(mBlockCounter++);
        iSmContainer.mFwBufferOffset = mFwBufferOffset;
    }
}

void InuDev::CAndroidAshmemAllocator::GetMemPoolPtr(void*& iMemPoolPtr)
{
	char* temp = (char*)mContainer.mPtr + SM_HEADER_SIZE;
	iMemPoolPtr = (void*)temp;
}

InuDev::CAndroidAshmemAllocator::~CAndroidAshmemAllocator()
{
    if (mFdServerInstance != nullptr)
    {
        InuCommon::WriteLock wLock(mFdServerInstance->mMapLock);
        mFdServerInstance->mAshmemMap.erase(mContainer.mName);
        munmap(mContainer.mPtr, mContainer.mBufferSize);
        close(mContainer.mInstanceID); //close the ashmem
    }
}

InuDev::CAndroidAshmemAllocator::CAndroidAshmemAllocator(const std::string& name, size_t num, size_t bufferSize, uint64_t fwBufferOffset)
	: mNum(num)
	, mBufferSize(bufferSize)
	, mLastOffset(0)
	, mName(name)
	,mBlockCounter(0)
	,mFwBufferOffset(fwBufferOffset)
{

    size_t totalSegmentSize = ((mBufferSize) *num) + SM_HEADER_SIZE;
    totalSegmentSize = ROUND_UP(totalSegmentSize, getpagesize());
    if (totalSegmentSize > 0)
    {
        mFdServerInstance = CFdServer::Instance();
        InuCommon::WriteLock wLock(mFdServerInstance->mMapLock);
        auto it = mFdServerInstance->mAshmemMap.find(name);
        if (it != mFdServerInstance->mAshmemMap.end())
        {
            mContainer = it->second;
        }
        else
        {
            mContainer.mName = name;

            mContainer.mBufferSize = totalSegmentSize;
//            __android_log_print(ANDROID_LOG_INFO, "InuDev CAndroidAshmemAllocator::CAndroidAshmemAllocator ", "Segement size  %llu ", totalSegmentSize);

//            __android_log_print(ANDROID_LOG_INFO, "InuDev CAndroidAshmemAllocator::CAndroidAshmemAllocator ", " API %d instance %llu ", __ANDROID_API_LEVEL__, mContainer.mInstanceID);
#if __ANDROID_API_LEVEL__ > 28
            mContainer.mInstanceID = ASharedMemory_create(name.c_str(), totalSegmentSize);
#else
            mContainer.mInstanceID = ashmem_create_region((ASHMEM_DIRECTORY + name).c_str(), totalSegmentSize); // file descriptor
#endif

            mContainer.mPtr = mmap(NULL, totalSegmentSize, PROT_READ |  PROT_WRITE , MAP_SHARED, mContainer.mInstanceID, 0); //map region with read/write
//            __android_log_print(ANDROID_LOG_INFO, "InuDev CAndroidAshmemAllocator::CAndroidAshmemAllocator ", "nmap  %llu ", mContainer.mPtr);

#if __ANDROID_API_LEVEL__ > 28
            int retCode =  ASharedMemory_setProt( mContainer.mInstanceID, PROT_READ | PROT_WRITE);
#endif

            mFdServerInstance->mAshmemMap[mContainer.mName] = mContainer;
        }
    }
}

InuDev::CAndroidAshmemAllocator::CAndroidAshmemAllocator(const std::string& name ):  mNum(0), mBufferSize(0), mLastOffset(0), mName(name),mBlockCounter(0)
{
    mContainer.mName = name;
}



#endif
