#ifndef __ISHMEMORYCONTAINER_H__
#define __ISHMEMORYCONTAINER_H__

#include <stdint.h>
#include <string>
#include <cstring>


namespace InuDev
{ 
#define SM_HEADER_SIZE  4096 //  align to SM_HEADER_SIZE bits for SSE

    ////////////////////////////////////////////////////////////////////////
    /// \brief  Shared memory container
    ///
    /// Role: Holds information of the shared memory block
    ///
    /// Responsibilities: 
    /// Comments: 
    ///
    ////////////////////////////////////////////////////////////////////////
    struct CSharedMemoryBlockContainer
    {
            
        CSharedMemoryBlockContainer() : mPtr(nullptr), mOffset(0), mFwBufferOffset(0), mInstanceID(0), mBufferSize(0), mBlockCount(0){}

        void* mPtr;
        uint64_t mOffset;
        uint64_t mFwBufferOffset;
        std::string mName;
        uint64_t mInstanceID;
        uint32_t mBufferSize;
        uint32_t mBlockCount;

    };
    
    struct CSharedMemorySingleBlockData
    {
        void*    mAllocationPtr;        // ptr of start of data in allocator side
        uint64_t mOffset;               // offset from pool allocation start
        uint64_t mInstanceID;
        uint64_t mBlockCount;           // buffer index
        uint64_t mGenerationCount;      // generation of block, in case need to reuse oldest generation
        uint32_t mServerUsageCount;     // server usage count
        uint32_t mClientUsageCount;     // client usage count
    };

    struct CSharedMemoryPoolBlockData    // header data
    {
        static constexpr size_t  ARRAY_SIZE = (size_t)(SM_HEADER_SIZE / sizeof(CSharedMemorySingleBlockData));
        CSharedMemorySingleBlockData mPoolBlocksData[ARRAY_SIZE];
 
        CSharedMemoryPoolBlockData()
        {
            std::memset(&mPoolBlocksData[0], 0, ARRAY_SIZE * sizeof(CSharedMemorySingleBlockData));  //clean all data
        }

    };





    ////////////////////////////////////////////////////////////////////////
    /// \brief    Shared memory container interface
    ///
    /// Role: Classes that hold shared memory should inherit this interface
    ///
    /// Comments: 
    ///
    ////////////////////////////////////////////////////////////////////////
    class IShMemoryContainer 
    {
    public :

        virtual void SetInternalBuffer(CSharedMemoryBlockContainer& iSmContainer) = 0;
        virtual const CSharedMemoryBlockContainer& GetInternalBuffer() const = 0;
        virtual ~IShMemoryContainer() {}
    };
    }



#endif
