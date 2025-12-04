#include "MemoryMapPool.h"
#include "OSUtilities.h"
#include "Logger.h"

using namespace InuDev;

#ifndef __ANDROID__
CMemoryFileMappedArea::CMemoryFileMappedArea(const std::string& name, bool iReadOnly)
{
    mContainer.mName = name;
    mContainer.mInstanceID = (uint64_t)this;

   // boost::interprocess::mode_t openMode = iReadOnly ? boost::interprocess::read_only : boost::interprocess::read_write;
    boost::interprocess::mode_t openMode = boost::interprocess::read_write;   // change to read + write in order to update referance count

    mShmObj.reset(new boost::interprocess::shared_memory_object(boost::interprocess::open_only , name.c_str(), openMode));
    mRegion.reset(new boost::interprocess::mapped_region(*mShmObj.get(), openMode));

    mContainer.mPtr = mRegion->get_address();
}




#else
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
#include <Logger.h>
#include <android/log.h>

CMemoryAshmemMappedArea::CMemoryAshmemMappedArea(const std::string& name, bool iReadOnly)
{
    LOG_WARNING(std::string(" Creating CMemoryAshmemMappedArea ") + name + " " + std::to_string(iReadOnly));
	sockaddr_un addr;
	memset(&addr, 0, sizeof(addr)); //set to 0's
	addr.sun_family = AF_UNIX;

	std::string serviceSuffix;
	decltype(std::string::npos) underscorePos = name.find_last_of('_');
	if (underscorePos != std::string::npos)
	{
		serviceSuffix = name.substr(underscorePos + 1); // + 1 is one after the '_' character
	}

	std::string socketName = ASHMEM_SOCK_NAME + serviceSuffix;
 
	std::strcpy(&addr.sun_path[1], socketName.c_str());

	int recvsock = socket(AF_UNIX, SOCK_STREAM, 0);
	if (!recvsock)
	{
		LOG_ERROR("CMemoryAshmemMappedArea socket() error: " + std::string(strerror(errno)));
		return;
	}

	int bindLen = sizeof(addr.sun_family) + strlen(&addr.sun_path[1]) + 1; //should be strlen
    InuCommon::CLogger::Write(std::string("[dbg] bindLen = ") + std::to_string(bindLen), InuCommon::CLogger::eError, INUSERVICE_LOG_PREFIX);

	int err = connect(recvsock, (struct sockaddr*)&addr, bindLen);
	if (err != 0)
	{
		//log connection error, can't connect to service
		LOG_ERROR("CMemoryAshmemMappedArea connect() error: name = " + name + " " + std::string(strerror(errno)));
		close(recvsock);
		errno = EINVAL;
		return;// (void *) -1;
	}

	//send request for FD passing (by name)
	char ashmemName[ASHMEM_MAX_NAME_SIZE];
	strcpy(ashmemName, name.c_str());
	if (send(recvsock, ashmemName, ASHMEM_MAX_NAME_SIZE, 0) != ASHMEM_MAX_NAME_SIZE)
	{
		LOG_ERROR("CMemoryAshmemMappedArea send() error: " + std::string(strerror(errno)));
		close(recvsock);
		errno = EINVAL;
		return;// (void *) -1;
	}

	//Get the FD through ancil
	int fileDescriptor;
	if (ancil_recv_fd(recvsock, &fileDescriptor) != 0)
	{
		LOG_ERROR("CMemoryAshmemMappedArea ancil_recv_fd() error: " + std::string(strerror(errno)));
		close(recvsock);
		errno = EINVAL;
		return;// (void *) -1;
	}

	mContainer.mInstanceID = fileDescriptor;

	close(recvsock);

    mContainer.mName = name;

    int size = 0;
#if __ANDROID_API_LEVEL__ > 28
	size = ASharedMemory_getSize(mContainer.mInstanceID);
#else	
    size = ashmem_get_size_region(mContainer.mInstanceID);
#endif

    mContainer.mBufferSize = size;
    LOG_INFO("Shared memory name: " + name + ", File Descriptor " + std::to_string(mContainer.mInstanceID) + ", Memory pool size " +  std::to_string(size));

    iReadOnly = false;   // need ability to write busy status in memory header
    LOG_INFO("CMemoryAshmemMappedArea open as read write ");

    if (iReadOnly)
    {
        mContainer.mPtr = mmap(NULL, size, PROT_READ, MAP_SHARED, mContainer.mInstanceID, 0);
    }
    else
    {
        mContainer.mPtr = mmap(NULL, size, PROT_READ | PROT_WRITE, MAP_SHARED, mContainer.mInstanceID, 0);
    }
//    __android_log_print(ANDROID_LOG_INFO, "InuDev", "File pointer %llu", (long long)mContainer.mPtr);

}

CMemoryAshmemMappedArea::~CMemoryAshmemMappedArea()
{
    munmap(mContainer.mPtr, mContainer.mBufferSize);
    close(mContainer.mInstanceID); //close the ashmem
}

#endif

std::shared_ptr<CMemoryMappedArea> CMemoryMapPool::Get(const std::string& iMemoryName, bool iReadOnly)
{
    typedef decltype(mMemoryMap) MemoryTypeType;
    MemoryTypeType::iterator matchIter;
    MemoryTypeType::iterator endIter;
    std::shared_ptr<CMemoryMappedArea> mappedItem = nullptr;
    {
        //double lock, first try with read lock
        InuCommon::ReadLock rLock(mMapLock);
        matchIter = mMemoryMap.find(iMemoryName);
        endIter = mMemoryMap.end();
    }

   if ( //check if iterator isn't the end, and if the weak_pointer isn't dead
       (matchIter == endIter) ||
       ((mappedItem = matchIter->second.lock()) == nullptr)
       )
   {
       //second try with write lock
       InuCommon::WriteLock wLock(mMapLock);
       matchIter = mMemoryMap.find(iMemoryName);
       endIter = mMemoryMap.end();

       if  (//check if iterator isn't the end, and if the weak_pointer isn't dead
           (matchIter == endIter) ||
           ((mappedItem = matchIter->second.lock()) == nullptr)
           )
       {
           try
           {
               //nothing found, make a new one
               mappedItem = std::make_shared<CMemoryMappedArea>(iMemoryName, iReadOnly);
               mMemoryMap[iMemoryName] = mappedItem;
           }
           catch (...)
           {
               LOG_WARNING("Can't open  shared memroy " + iMemoryName);
           }
       }
   }

   return mappedItem;
}

void InuDev::CMemoryMapPool::Clear()
{
    InuCommon::WriteLock rLock(mMapLock);
    mMemoryMap.clear();
}

    
std::shared_ptr<CMemoryMapPool> CMemoryMapPool::Instance()
{
    static  InuCommon::BLock mMmapLock;
    static std::weak_ptr<CMemoryMapPool> sTheInstance;

    std::shared_ptr<CMemoryMapPool> sharedInstance = sTheInstance.lock();

    if (sharedInstance == nullptr) 
    {
        InuCommon::WriteLock  wLocker(mMmapLock);
        sharedInstance = sTheInstance.lock();
        // This statement is required when more than one thread tries to create the object at the same time
        if (sharedInstance == nullptr)      
        {
            sharedInstance = std::make_shared<CMemoryMapPool>();
            sTheInstance = sharedInstance;     
        }
    }

    return sharedInstance;
}

