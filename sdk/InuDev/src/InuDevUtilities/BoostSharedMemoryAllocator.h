
#ifndef __BOOSTSHAREDMEMORYALLOCATOR_H__
#define __BOOSTSHAREDMEMORYALLOCATOR_H__

#include "IShMemoryContainer.h"

namespace  InuDev
{

    ////////////////////////////////////////////////////////////////////////
    /// \brief  Shared memory allocator
    ///
    /// Role: Allocates share memory buffers
    ///
    /// Responsibilities: 
    /// Comments: 
    ///
    ////////////////////////////////////////////////////////////////////////
    class CBoostSharedMemoryAllocator
    {
    public:
        virtual ~CBoostSharedMemoryAllocator();
        CBoostSharedMemoryAllocator(const std::string& name, size_t num, size_t bufferSize, uint64_t fwBufferOffset = 0);
        CBoostSharedMemoryAllocator(const std::string& name); // Open only

        void AllocateSmBuffer(CSharedMemoryBlockContainer& iSmContainer);
        void ReleaseSmBuffer(CSharedMemoryBlockContainer& iSmContainer) { mBlockCounter = 0;  }

        void GetMemPoolPtr(void*& iMemPoolPtr);
        //        void FreeSmBuffer(interop_ptr buffer);

        // Dummy call in order to be compatible with Android shared memory
        std::string& GetName() { return mName; }
        uint64_t GetInstanceID() const { return 0; }

        void Reset() { mBlockCounter = mLastOffset = 0; }

    private:
        boost::interprocess::shared_memory_object*  mSegment;         // share memory segment pointer
        boost::interprocess::mapped_region*         mMappedRegion;    //  represents a portion or region created from a memory_mappable object.
        size_t mNum;                                                  // num of buffers to allocate
        size_t mBufferSize;                                           // size of buffer
        size_t mLastOffset;                                           // last allocated buffer offset from beginning of pool.
        std::string mName;                                            // pool name.
        size_t mBlockCounter;                                         // last allocated buffer index (from zero to num)
        uint64_t mFwBufferOffset;
    };

    typedef CBoostSharedMemoryAllocator CSharedMemoryAllocator;
}

#endif	//__BOOSTSHAREDMEMORYALLOCATOR_H__

