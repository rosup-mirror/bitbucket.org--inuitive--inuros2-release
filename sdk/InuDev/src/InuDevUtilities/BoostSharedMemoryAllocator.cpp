
#ifndef __ANDROID

#include "MessageQueueDefinitions.h"
#include "OSUtilities.h"
#include "BoostSharedMemoryAllocator.h"


void InuDev::CBoostSharedMemoryAllocator::AllocateSmBuffer(CSharedMemoryBlockContainer& iSmContainer)
{
    volatile static uint64_t counterID = 0;
    iSmContainer.mPtr = nullptr;
    iSmContainer.mOffset = 0;
    if (mMappedRegion && mLastOffset < mBufferSize* mNum)
    {
        CSharedMemoryPoolBlockData* headerData = (CSharedMemoryPoolBlockData*)mMappedRegion->get_address();
        headerData->mPoolBlocksData[mBlockCounter].mBlockCount = mBlockCounter;
        headerData->mPoolBlocksData[mBlockCounter].mGenerationCount = 0;
        headerData->mPoolBlocksData[mBlockCounter].mInstanceID = counterID;
        headerData->mPoolBlocksData[mBlockCounter].mOffset = mLastOffset;
        headerData->mPoolBlocksData[mBlockCounter].mAllocationPtr = (char*)mMappedRegion->get_address() + SM_HEADER_SIZE + (mLastOffset);


        iSmContainer.mPtr = (char*)mMappedRegion->get_address() + SM_HEADER_SIZE + (mLastOffset);
        iSmContainer.mOffset = mLastOffset;
        iSmContainer.mName = mName;
        iSmContainer.mInstanceID = counterID++;
        iSmContainer.mBufferSize = uint32_t(mBufferSize);
        mLastOffset += mBufferSize;
        iSmContainer.mBlockCount = uint32_t(mBlockCounter++);
        iSmContainer.mFwBufferOffset = mFwBufferOffset;

        //printf("Allocate %i \n", (int)iSmContainer.mBlockCount);
    }

}

InuDev::CBoostSharedMemoryAllocator::~CBoostSharedMemoryAllocator()
{
    delete mMappedRegion;
    delete mSegment;
    boost::interprocess::shared_memory_object::remove(mName.c_str());
}

InuDev::CBoostSharedMemoryAllocator::CBoostSharedMemoryAllocator(const std::string& name, size_t num, size_t bufferSize, uint64_t fwBufferOffset)
    : mSegment(nullptr)
    , mMappedRegion(nullptr)
    , mNum(num)
    , mBufferSize(bufferSize)
    , mFwBufferOffset(fwBufferOffset)
    , mLastOffset(0)
    , mName(name)
    , mBlockCounter(0)
{
    boost::interprocess::shared_memory_object::remove(name.c_str());
    //add a Page size for memory management objects
    const size_t totalSegmentSize = (mBufferSize * num) + SM_HEADER_SIZE;
    boost::interprocess::permissions perm;
    perm.set_unrestricted();
    mSegment = new boost::interprocess::shared_memory_object( boost::interprocess::create_only, mName.c_str(), boost::interprocess::read_write, perm);
    mSegment->truncate(totalSegmentSize);
    if (totalSegmentSize > 0)
    {
        boost::interprocess::mapped_region* temp = new boost::interprocess::mapped_region(*mSegment, boost::interprocess::read_write);
        mMappedRegion = temp;
    }
}

InuDev::CBoostSharedMemoryAllocator::CBoostSharedMemoryAllocator(const std::string& name )
    : mSegment(nullptr)
    , mMappedRegion(nullptr)
    , mNum(0)
    , mBufferSize(0)
    , mLastOffset(0)
    , mName(name)
    , mBlockCounter(0)
{
    boost::interprocess::shared_memory_object::remove(name.c_str());
    //add a Page size for memory management objects
    boost::interprocess::permissions perm;
    perm.set_unrestricted();
    mSegment = new boost::interprocess::shared_memory_object( boost::interprocess::create_only, mName.c_str(), boost::interprocess::read_write, perm);
}


void InuDev::CBoostSharedMemoryAllocator::GetMemPoolPtr(void*& iMemPoolPtr)
{
    char* temp = (char*)mMappedRegion->get_address() + SM_HEADER_SIZE;
    iMemPoolPtr = (void*)temp;
}


#endif