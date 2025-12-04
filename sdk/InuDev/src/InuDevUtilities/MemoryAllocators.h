#ifndef __MEMORYALLOCATORS_H__
#define __MEMORYALLOCATORS_H__

#include "Locks.h"
#include "IAFExceptions.h"

#include <queue>
#include <list>
#include <memory>
#include <map>

namespace boost
{
    namespace interprocess
    {
        class shared_memory_object;
        class mapped_region;
    }
}

#ifndef __ANDROID__
#include "BoostSharedMemoryAllocator.h"
#else
#include "AndroidAshmemAllocator.h"
#endif

namespace InuDev
{
#define DEFAULT_MEMORY_POOL_SIZE 20
    enum EAllocationStrategies
    {
        eReuseOldestBuffer,
        eDropFrames
    };

    class CBaseFrameImp;
    //class CFwMemoryManager;
    typedef void(*FwMemoryRelease)(void* streamer, void* data);

    class IMemoryPool
    {
    public:
        virtual ~IMemoryPool() {}
        virtual void Init() = 0;
        virtual void Init(void* prototype) = 0;
        virtual std::shared_ptr<CBaseFrameImp> Allocate(void* iFwBuffer = nullptr, void* iFwBufferDataPtr = nullptr) = 0;
        virtual void ReleaseUnusedFwBuffers() = 0;
        virtual std::shared_ptr<const CBaseFrameImp> GetPrototype() = 0;
        virtual bool IsInitialized() const = 0;
        virtual bool IsSharedMemory() const = 0;
        virtual size_t AvailableBuffers() = 0;
        virtual size_t PoolSize() const = 0;
        virtual const std::string& GetName() = 0;
        virtual bool IsBusy() = 0;
        virtual void GetMemoryPoolPtr(void*& iMemPoolPtr) = 0;
        virtual void SetFwMemoryDeleter(void* streamer, FwMemoryRelease iMemReleaseFunc) = 0;
        virtual void ReleaseFwBuffers() = 0;
        virtual void ResetSharedMemoryBuffers() = 0;
    };


    ////////////////////////////////////////////////////////////////////////
    /// \brief  A class that helps the object return to its allocator
    ///
    ///
    /// Responsibilities:
    ///      1. Holds a pointer to the owning pool
    ///      2. invokes the Deallocate() method when reference count reaches 0
    ///
    /// Comments:
    ///
    ////////////////////////////////////////////////////////////////////////
    template <class ALLOCATOR_TYPE>
    class CReturnToPoolDeleter;

    template <template<class, class> class POOL_TYPE, class ELEMENT_TYPE, class ALLOCATOR_TYPE>
    class CReturnToPoolDeleter<POOL_TYPE<ELEMENT_TYPE, ALLOCATOR_TYPE>>
    {
    public:
        CReturnToPoolDeleter(std::shared_ptr<POOL_TYPE<ELEMENT_TYPE, ALLOCATOR_TYPE>> home) : mHome(home) {}
        void operator()(ELEMENT_TYPE* obj)
        {
            mHome->DeAllocate(obj);
        }

    private:
        std::shared_ptr<POOL_TYPE<ELEMENT_TYPE, ALLOCATOR_TYPE>> mHome;
    } ;


    ////////////////////////////////////////////////////////////////////////
    /// \brief  Allocator for heap objects
    ///
    /// Responsibilities:
    ///
    /// Comments:
    ////////////////////////////////////////////////////////////////////////
    template <typename ELEMENT_TYPE>
    class CHeapAllocator
    {
    public:
        CHeapAllocator(const std::string& name, size_t num, size_t bufferSize = 0, uint64_t fwBufferOffset = 0)  : mName(name) {}

        void GetMemPoolPtr(void*& iMemPoolPtr) { iMemPoolPtr = nullptr; }

        ELEMENT_TYPE* Allocate()
        {
            ELEMENT_TYPE* newObj = nullptr;
            try
            {
                newObj = new ELEMENT_TYPE();
            }
            catch (...)
            {
                delete newObj;
                newObj = nullptr;
            }

            return newObj;
        }

        ELEMENT_TYPE* Allocate(ELEMENT_TYPE* prototype)
        {
            ELEMENT_TYPE* newObj = nullptr;
            try
            {
                newObj = static_cast<ELEMENT_TYPE*>(prototype->Clone());
            }
            catch (...)
            {
                delete newObj;
                newObj = nullptr;
            }

            return newObj;
        }

        void DeAllocate(ELEMENT_TYPE* ptr)
        {
            //should be used for removing from a preallocated buffer
            delete ptr;
        }
        const std::string& GetName() { return mName; }

        bool IsSharedMemory() const  { return false; }

        // Do nothing - just for shared memory
        void Reset() { }

    private:
        std::string mName;
    };

    ////////////////////////////////////////////////////////////////////////
    /// \brief  Allocates objects that contain shared memory buffers
    ///
    /// Role:
    ///
    /// Responsibilities:
    ///      1.
    ///      2.
    ///
    /// Comments:
    ///    ELEMENT_TYPE must inherit from IShMemoryContainer
    ///
    ////////////////////////////////////////////////////////////////////////
    template <typename ELEMENT_TYPE>
    class CSmAllocatorT : public CSharedMemoryAllocator
    {
    public:

        CSmAllocatorT(const std::string& name, size_t num, size_t bufferSize, uint64_t fwBufferOffset) : CSharedMemoryAllocator(name, num, bufferSize, fwBufferOffset), mHeapAllocator(name, num, bufferSize) {}

        void GetMemPoolPtr(void*& iMemPoolPtr)
        { 
            return CSharedMemoryAllocator::GetMemPoolPtr(iMemPoolPtr);
        }

        ELEMENT_TYPE* Allocate()
        {
            ELEMENT_TYPE* newObj = nullptr;
            try
            {
                newObj = mHeapAllocator.Allocate();

                CSharedMemoryBlockContainer smContainer;
                AllocateSmBuffer(smContainer);
                ((IShMemoryContainer*)newObj)->SetInternalBuffer(smContainer);
            }
            catch(...)
            {
                delete newObj;
                newObj = nullptr;
            }

            return newObj;
        }

        ELEMENT_TYPE* Allocate(ELEMENT_TYPE* prototype)
        {
            ELEMENT_TYPE* newObj = nullptr;
            try
            {
                newObj = mHeapAllocator.Allocate(prototype);

                CSharedMemoryBlockContainer smContainer;
                AllocateSmBuffer(smContainer);
                ((IShMemoryContainer*)newObj)->SetInternalBuffer(smContainer);
            }
            catch(...)
            {
                delete newObj;
                newObj = nullptr;
            }

            return newObj;
        }

        void DeAllocate(ELEMENT_TYPE* ptr)
        {
            if (ptr == nullptr)
            {
                return;
            }
//            FreeSmBuffer(ptr->GetInternalBuffer());
            mHeapAllocator.DeAllocate(ptr);
        }
//        std::string& GetName() { return mName; }

        bool IsSharedMemory() const { return true; }

    private:
        CHeapAllocator<ELEMENT_TYPE> mHeapAllocator;
//        std::string                  mName;

    };

    ////////////////////////////////////////////////////////////////////////
    /// \brief   A basic memory pool. Holds a pointer to allocated objects.
    ///
    /// Role: TODO: write role .
    ///
    /// Responsibilities:
    ///      1.
    ///      2.
    ///
    /// Comments:
    ///
    ////////////////////////////////////////////////////////////////////////
    template <typename ELEMENT_TYPE, typename ALLOCATOR_TYPE>
    class CMemoryPool : public IMemoryPool, public std::enable_shared_from_this<CMemoryPool<ELEMENT_TYPE, ALLOCATOR_TYPE>>
    {
    public:
    	
        CMemoryPool(EAllocationStrategies strategy,const std::string& name, size_t num, size_t bufferSize, uint64_t fwBufferOffset = 0):
            mMaxPoolSize(num),
            mAllocator(name, num, bufferSize, fwBufferOffset),
            mIsInitialized(false),
            mStrategy(strategy){}
            //	mLastAllocatedBuffer() - Don't initialize it, otherwise compilation on RPI and ARMA9 will fail
        virtual ~CMemoryPool()
        {
            for (typename PoolMapType::iterator iter=mPool.begin() ; iter != mPool.end() ; iter++)
            {
                mAllocator.DeAllocate(iter->first);
            }
            mAllocator.Reset();
            mPool.clear();
        }

        
        virtual void GetMemoryPoolPtr(void*& iMemPoolPtr) override
        {
            mAllocator.GetMemPoolPtr(iMemPoolPtr);
        }
        

        virtual void Init() override
        {
            if (!mIsInitialized)
            {
                InuCommon::WriteLock wLock(mPoolLock);
                mGeneration = 0;
                for (size_t i = 0 ; i < mMaxPoolSize ; i++)
                {
                    ELEMENT_TYPE* newObj = mAllocator.Allocate();
                    AddToPool(newObj);
                }
                mLastAllocatedBuffer = mPool.begin();
                mIsInitialized = true;
            }
        }

        virtual void Init(void* prototype) override
        {
            if (!mIsInitialized)
            {
                InuCommon::WriteLock wLock(mPoolLock);
                mGeneration = 0;
                for (size_t i = 0 ; i < mMaxPoolSize ; i++)
                {
                    ELEMENT_TYPE* newObj = mAllocator.Allocate(static_cast<ELEMENT_TYPE*>(prototype));
                    AddToPool(newObj);
                }
                mLastAllocatedBuffer = mPool.begin();
                mIsInitialized = true;
            }
        }

        // Get an object from pool
        virtual std::shared_ptr<CBaseFrameImp> Allocate(void* iFwBuffer = nullptr, void* iFwBufferDataPtr = nullptr) override
        {
            InuCommon::WriteLock wLock(mPoolLock);
            std::shared_ptr<ELEMENT_TYPE> shptr;
            uint64_t  lastGeneration = 0;
            uint64_t  generation = 0;

            for (size_t i = 0; i < mPool.size(); i++)
            {
                if (++mLastAllocatedBuffer == mPool.end())
                {
                    mLastAllocatedBuffer = mPool.begin();
                }
                if (IsSharedMemory())
                {
                    if (GetIsBusy((IShMemoryContainer *)mLastAllocatedBuffer->first, generation) == false)
                    {
                        //Get a shared_ptr from the top of the queue. Uses the homing device to get back to the pool when dereferenced.
                        shptr.reset(mLastAllocatedBuffer->first, CReturnToPoolDeleter<CMemoryPool<ELEMENT_TYPE, ALLOCATOR_TYPE>>(this->shared_from_this()));
                        mLastAllocatedBuffer->second = true;
                        SetIsBusy((IShMemoryContainer *)mLastAllocatedBuffer->first, true, mGeneration++);
                         break;
                    }
                    else
                    {
                        if ((generation < lastGeneration) || (i == 0))  // in case of busy looks for lowest generation.
                        {
                             lastGeneration = generation;
                            mLowestGeneration = mLastAllocatedBuffer;
                        }
                    }

                }
                else
                {
                    if (mLastAllocatedBuffer->second == false)
                    {
                        //Get a shared_ptr from the top of the queue. Uses the homing device to get back to the pool when dereferenced.
                        shptr.reset(mLastAllocatedBuffer->first, CReturnToPoolDeleter<CMemoryPool<ELEMENT_TYPE, ALLOCATOR_TYPE>>(this->shared_from_this()));
                        mLastAllocatedBuffer->second = true;
                        break;
                    }
                }
            }

            if ((shptr == NULL)  && (IsSharedMemory()))  // no more buffers
            {
                if (mStrategy == EAllocationStrategies::eReuseOldestBuffer)
                {
                    shptr.reset(mLowestGeneration->first, CReturnToPoolDeleter<CMemoryPool<ELEMENT_TYPE, ALLOCATOR_TYPE>>(this->shared_from_this()));
                    mLowestGeneration->second = true;
                    SetIsBusy((IShMemoryContainer *)mLowestGeneration->first, true, mGeneration++);
                    mLastAllocatedBuffer = mLowestGeneration;
                 }
            }
            return shptr;
        }

        virtual void ReleaseUnusedFwBuffers() override  {}

        virtual void SetFwMemoryDeleter(void* streamer, FwMemoryRelease iMemReleaseFunc) override
        {
            // do nothing for this pool type
        }

        virtual void ReleaseFwBuffers() override
        {
            // do nothing for this pool type
        }

        virtual bool IsBusy() override
        {
            uint64_t generation;
            return !IsSharedMemory() || GetIsBusy((IShMemoryContainer *)mLastAllocatedBuffer->first, generation);
        }

        // Return an object the pool
        bool DeAllocate(ELEMENT_TYPE* objPointer)
        {
            InuCommon::WriteLock wLock(mPoolLock);
            if (IsSharedMemory())
            {
                SetIsBusy((IShMemoryContainer *)objPointer, false,0);
            }
            mPool[objPointer] = false;
            objPointer->Clear();
            return true;
        }

        virtual std::shared_ptr<const CBaseFrameImp> GetPrototype() override
        {
            InuCommon::WriteLock wLock(mPoolLock);
            std::shared_ptr<ELEMENT_TYPE> shptr = nullptr;
            if (mPool.size())
            {
#ifdef __ANDROID__                
                shptr = std::shared_ptr<ELEMENT_TYPE>(static_cast<ELEMENT_TYPE*>(mPool.begin()->first->Clone(false)));
#else 
                shptr = std::shared_ptr<ELEMENT_TYPE>(dynamic_cast<ELEMENT_TYPE*>(mPool.begin()->first->Clone(false)));
#endif                
            }
            return shptr;
        }


        virtual bool IsInitialized() const override
        {
            return mIsInitialized;
        }

        uint64_t GetSmHandleFromPointer(void* ptr)
        {
            return mAllocator.GetSmHandleFromPointer(ptr);
        }
        virtual const std::string& GetName() override { return mAllocator.GetName(); }
        virtual bool IsSharedMemory() const override { return mAllocator.IsSharedMemory(); }

        virtual size_t PoolSize() const override
        {
            return mMaxPoolSize;
        }

        // Number of unused buffers
        virtual size_t AvailableBuffers() override
        {
            size_t bufferSize = 0;
            InuCommon::WriteLock wLock(mPoolLock);
            for (typename PoolMapType::iterator iter=mPool.begin() ; iter != mPool.end() ; iter++)
            {
                bufferSize += (iter->second ? 0 : 1);
            }
            return bufferSize;
        }

        bool GetIsBusy(IShMemoryContainer* ptr, uint64_t& oGeneration)
        {
            const CSharedMemoryBlockContainer& BlockContainer = ptr->GetInternalBuffer();
            const size_t index = BlockContainer.mBlockCount;
            oGeneration = mMemoryPoolHeaderData->mPoolBlocksData[index].mGenerationCount;
            const uint32_t serverUsageCount = mMemoryPoolHeaderData->mPoolBlocksData[index].mServerUsageCount;
            const uint32_t clientUsageCount = mMemoryPoolHeaderData->mPoolBlocksData[index].mClientUsageCount;

            return (serverUsageCount > 0 || clientUsageCount > 0);
        }

        void SetIsBusy(IShMemoryContainer* ptr, bool busy,uint64_t generation)
        {
            const CSharedMemoryBlockContainer& BlockContainer = ptr->GetInternalBuffer();
            size_t index = BlockContainer.mBlockCount;

            mMemoryPoolHeaderData->mPoolBlocksData[index].mServerUsageCount = busy ? 1 : 0;
            if (busy)
            {
                mMemoryPoolHeaderData->mPoolBlocksData[index].mGenerationCount = generation;
                mMemoryPoolHeaderData->mPoolBlocksData[index].mClientUsageCount = 0;
            }
        }

        virtual void ResetSharedMemoryBuffers() override
        {
            if (!IsSharedMemory())
            {
                return;
            }

            for (auto& elem : mPool)
            {
                IShMemoryContainer* ptr = (IShMemoryContainer*)elem.first;

                const CSharedMemoryBlockContainer& BlockContainer = ptr->GetInternalBuffer();
                size_t index = BlockContainer.mBlockCount;

                mMemoryPoolHeaderData->mPoolBlocksData[index].mServerUsageCount = 0;
                mMemoryPoolHeaderData->mPoolBlocksData[index].mGenerationCount = 0;
                mMemoryPoolHeaderData->mPoolBlocksData[index].mClientUsageCount = 0;

                elem.second = false;
            }
        }


    protected:
        bool AddToPool(ELEMENT_TYPE* objPointer)
        {
            if ((mPool.size() == 0) && (IsSharedMemory() == true))  // first element
            {
                IShMemoryContainer* dataPtr = (IShMemoryContainer *)objPointer;
                const CSharedMemoryBlockContainer& BlockContainer = dataPtr->GetInternalBuffer();
                if (BlockContainer.mOffset == 0 && BlockContainer.mPtr != nullptr)
                {
                    mMemoryPoolHeaderData = (CSharedMemoryPoolBlockData*)((unsigned char*)BlockContainer.mPtr - SM_HEADER_SIZE);
                }
            }
            if (mPool.size() < mMaxPoolSize)
            {

                mPool[objPointer] = false;
                return true;
            }
            else
            {
                return false;
            }
        }

        size_t mMaxPoolSize;
        ALLOCATOR_TYPE mAllocator;

        // The boolean indicates if the buffer is allocated or not
        typedef std::map<ELEMENT_TYPE*, bool>  PoolMapType;

        //The pool holds all the elements, used for management.
        PoolMapType mPool;

        uint64_t mGeneration;      // hold the allocation generation, increment by one after each allocation, use for free the last using buffer in case of NoMoreBuffer

        // It holds pointer for the last buffer in mPool that was allocated. It comes to ensure that different buffers are allocated each time.
        typename std::map<ELEMENT_TYPE*, bool>::iterator mLastAllocatedBuffer;

        // It holds pointer for the lowest Generation buffer in the pool, this buffer will be reuse in case of NoMoreBuffer.
        typename std::map<ELEMENT_TYPE*, bool>::iterator mLowestGeneration;

        CSharedMemoryPoolBlockData* mMemoryPoolHeaderData;

        InuCommon::BLock mPoolLock;

    private:

        bool mIsInitialized;
        EAllocationStrategies mStrategy;

    };


    // CSharedMemoryPool syntactic sugar
    template <typename ELEMENT_TYPE>
    class CSharedMemoryPool : public CMemoryPool<ELEMENT_TYPE, InuDev::CSmAllocatorT<ELEMENT_TYPE>>
    {
    public:
        CSharedMemoryPool(EAllocationStrategies strategy, std::string name, size_t num, size_t bufferSize = 0, uint64_t fwBufferOffset = 0) : CMemoryPool<ELEMENT_TYPE, InuDev::CSmAllocatorT<ELEMENT_TYPE>>(strategy, name, num, bufferSize, fwBufferOffset) {}
    
    };


    // CHeapMemoryPool syntactic sugar
    template <typename ELEMENT_TYPE>
    class CHeapMemoryPool : public CMemoryPool<ELEMENT_TYPE, InuDev::CHeapAllocator<ELEMENT_TYPE>>
    {
    public:
        CHeapMemoryPool(std::string name, size_t num, size_t bufferSize  = 0) : CMemoryPool<ELEMENT_TYPE, InuDev::CHeapAllocator<ELEMENT_TYPE>>(EAllocationStrategies::eReuseOldestBuffer, name, num, bufferSize) {}
    };

    ////////////////////////////////////////////////////////////////////////
    /// \brief   A basic memory pool. Holds a pointer to allocated objects.
    ///
    /// Role: TODO: write role .
    ///
    /// Responsibilities:
    ///      1.
    ///      2.
    ///
    /// Comments:
    ///
    ////////////////////////////////////////////////////////////////////////
    template <typename ELEMENT_TYPE, typename ALLOCATOR_TYPE>
    class CFwMemoryPool : public IMemoryPool, public std::enable_shared_from_this<CFwMemoryPool<ELEMENT_TYPE, ALLOCATOR_TYPE>>
    {
    public:
    	
        CFwMemoryPool(EAllocationStrategies strategy, const std::string& name, size_t num, size_t bufferSize, uint64_t fwBufferOffset = 0) :
            mMaxPoolSize(num),
            mAllocator(name, num, bufferSize, fwBufferOffset),
            mIsInitialized(false),
            mStrategy(strategy),
            mStreamer(nullptr),
            mMemReleaseFunc(nullptr)
            {}
            
        //	mLastAllocatedBuffer() - Don't initialize it, otherwise compilation on RPI and ARMA9 will fail
        virtual ~CFwMemoryPool()
        {
            for (typename PoolMapType::iterator iter = mPool.begin(); iter != mPool.end(); iter++)
            {
                mAllocator.DeAllocate(iter->first);
            }
            mAllocator.Reset();
            mPool.clear();
        }

        
        virtual void GetMemoryPoolPtr(void*& iMemPoolPtr) override
        {
            mAllocator.GetMemPoolPtr(iMemPoolPtr);
        }


        virtual void Init() override
        {
            if (!mIsInitialized)
            {
                InuCommon::WriteLock wLock(mPoolLock);
                
                for (size_t i = 0; i < mMaxPoolSize; i++)
                {
                    ELEMENT_TYPE* newObj = mAllocator.Allocate();
                    AddToPool(newObj);
                }
                mIsInitialized = true;
            }
            else
            {
                ResetSharedMemoryBuffers();
            }
        }

        virtual void Init(void* prototype) override
        {
            if (!mIsInitialized)
            {
                InuCommon::WriteLock wLock(mPoolLock);
                for (size_t i = 0; i < mMaxPoolSize; i++)
                {
                    ELEMENT_TYPE* newObj = mAllocator.Allocate(static_cast<ELEMENT_TYPE*>(prototype));
                    AddToPool(newObj);
                }
                mIsInitialized = true;
            }
            else
            {
                InuCommon::WriteLock wLock(mPoolLock);
                for (typename PoolMapType::iterator iter = mPool.begin(); iter != mPool.end(); iter++)
                {
                    mAllocator.DeAllocate(iter->first);
                }
                mAllocator.Reset();
                mPool.clear();

                for (size_t i = 0; i < mMaxPoolSize; i++)
                {
                    ELEMENT_TYPE* newObj = mAllocator.Allocate(static_cast<ELEMENT_TYPE*>(prototype));
                    AddToPool(newObj);
                }

                ResetSharedMemoryBuffers();
            }
        }

        // Get an object from pool
        virtual std::shared_ptr<CBaseFrameImp> Allocate(void* iFwBuffer = nullptr , void* iFwBufferDataPtr = nullptr) override
        {
            InuCommon::WriteLock wLock(mPoolLock);

            // notify fw about all buffers that are no longer in use by the service or client
            ReleaseUnusedFwBuffersImpl();

            // mark the currently recieved fw buffer as not in use so it will not be mark as free by the fw
            std::shared_ptr<ELEMENT_TYPE> shptr = nullptr;

            // find the frame associated with the fw buffer
            for (auto iterPool : mPool)
            {
                ELEMENT_TYPE* temp = (ELEMENT_TYPE*)iterPool.first;
                const CSharedMemoryBlockContainer smbc = temp->GetInternalBuffer();
                char* data = (char*)smbc.mPtr + smbc.mFwBufferOffset;

                if (iFwBuffer == (void*)data)
                {
                    // mark buffer as in use
                    mBufferUsedByFw[iFwBuffer] = true;
                    // keep buffer related pData
                    mBufferDataPtr[iFwBuffer] = iFwBufferDataPtr;

                    // find the buffer matching frame inside the pool + set deleter
                    shptr.reset(iterPool.first, CReturnToPoolDeleter<CFwMemoryPool<ELEMENT_TYPE, ALLOCATOR_TYPE>>(this->shared_from_this()));
                    SetIsBusy((IShMemoryContainer *)iterPool.first, true, 0);

                    return shptr;
                }
            }

            LOG_ERROR("Could not find the FW buffer in the memory pool");

            return nullptr;
        }

        virtual void ReleaseUnusedFwBuffers() override
        {
            InuCommon::WriteLock wLock(mPoolLock);

            ReleaseUnusedFwBuffersImpl();
            
        }

        void ReleaseUnusedFwBuffersImpl()
        {
            // clean all previousley used buffers
            for (auto iterBufferUsedByFw : mBufferUsedByFw)
            {
                for (auto iterPool : mPool)
                {
                    //CBaseGeneralFrameImp* temp = (CBaseGeneralFrameImp*)iterPool.first;
                    ELEMENT_TYPE* temp = (ELEMENT_TYPE*)iterPool.first;
                    const CSharedMemoryBlockContainer smbc = temp->GetInternalBuffer();
                    char* data = (char*)smbc.mPtr + smbc.mFwBufferOffset;

                    if (iterBufferUsedByFw.first == (void*)data)
                    {
                        uint64_t generation = 0;
                        if (GetIsBusy((IShMemoryContainer *)iterPool.first, generation) == false && iterBufferUsedByFw.second == true)
                        {
                            //if (iterBufferUsedByFw.first != iFwBuffer)
                            //{
                                // call FWmemoryPoolDeleter
                                mMemReleaseFunc(mStreamer, mBufferDataPtr[iterBufferUsedByFw.first]);
                                //LOG_INFO("AllocateFromFwBuffer: delete fw buffer: " + std::to_string(uint64_t(iterBufferUsedByFw.first))+" 99999999");
                            //}
                            //else
                            //{
                                //LOG_ERROR("AllocateFromFwBuffer: Fw request for a buffer that is marked as used by fw. maybe they restart using buffers because we didn't free thier buffers");
                                //LOG_INFO("AllocateFromFwBuffer: request used buff " + std::to_string(uint64_t(iterBufferUsedByFw.first))+" 888888888");
                            //}

                            // mark as free
                            mBufferUsedByFw[iterBufferUsedByFw.first] = false;

                            // remove the related pData associated with buffer data
                            mBufferDataPtr[iterBufferUsedByFw.first] = nullptr;
                        }
                        // move on with iterBufferUsedByFw
                        break;
                    }
                }
            }

            // remove all buffers that were marked as free from mBufferUsedByFw
            std::vector<void*> buffersToRemove;
            for (auto iterBufferUsedByFw : mBufferUsedByFw)
            {
                if (iterBufferUsedByFw.second == false)
                {
                    buffersToRemove.push_back(iterBufferUsedByFw.first);
                }
            }

            for (auto iterBuffersToRemove : buffersToRemove)
            {
                mBufferUsedByFw.erase(iterBuffersToRemove);
            }
        }

        virtual void SetFwMemoryDeleter(void* streamer, FwMemoryRelease iMemReleaseFunc) override
        {
            // set the function which deletes 
            mStreamer = streamer;
            mMemReleaseFunc = iMemReleaseFunc;
        }

        virtual void ReleaseFwBuffers() override
        {
            InuCommon::WriteLock wLock(mPoolLock);
            for (auto iterBufferUsedByFw : mBufferUsedByFw)
            {
                if (iterBufferUsedByFw.second)
                {
                    mMemReleaseFunc(mStreamer, mBufferDataPtr[iterBufferUsedByFw.first]);
                    // mark as free
                    mBufferUsedByFw[iterBufferUsedByFw.first] = false;

                    // remove the related pData associated with buffer data
                    mBufferDataPtr[iterBufferUsedByFw.first] = nullptr;
                }
            }

            // remove all buffers that were marked as free from mBufferUsedByFw
            std::vector<void*> buffersToRemove;
            for (auto iterBufferUsedByFw : mBufferUsedByFw)
            {
                if (iterBufferUsedByFw.second == false)
                {
                    buffersToRemove.push_back(iterBufferUsedByFw.first);
                }
            }

            for (auto iterBuffersToRemove : buffersToRemove)
            {
                mBufferUsedByFw.erase(iterBuffersToRemove);
            }
        }

        virtual bool IsBusy() override
        {
            InuCommon::WriteLock wLock(mPoolLock);
            // check that all buffers are not used by the service or by a client 
            for (auto iterPool : mPool)
            {
                uint64_t generation = 0;
                if (GetIsBusy((IShMemoryContainer *)iterPool.first, generation))
                {
                    return true;
                }
            }

            return false;
        }

        // Return an object the pool
        bool DeAllocate(ELEMENT_TYPE* objPointer)
        {
            InuCommon::WriteLock wLock(mPoolLock);
            if (IsSharedMemory())
            {
                SetIsBusy((IShMemoryContainer *)objPointer, false, 0);
            }
            mPool[objPointer] = false;
            objPointer->Clear();
            return true;
        }

        virtual std::shared_ptr<const CBaseFrameImp> GetPrototype() override
        {
            InuCommon::WriteLock wLock(mPoolLock);
            std::shared_ptr<ELEMENT_TYPE> shptr = nullptr;
            if (mPool.size())
            {
#ifdef __ANDROID__                
                shptr = std::shared_ptr<ELEMENT_TYPE>(static_cast<ELEMENT_TYPE*>(mPool.begin()->first->Clone(false)));
#else   
                shptr = std::shared_ptr<ELEMENT_TYPE>(dynamic_cast<ELEMENT_TYPE*>(mPool.begin()->first->Clone(false)));
#endif
            }
            return shptr;
        }


        virtual bool IsInitialized() const override
        {
            return mIsInitialized;
        }

        uint64_t GetSmHandleFromPointer(void* ptr)
        {
            return mAllocator.GetSmHandleFromPointer(ptr);
        }

        virtual const std::string& GetName() override { return mAllocator.GetName(); }
        virtual bool IsSharedMemory() const override { return mAllocator.IsSharedMemory(); }

        virtual size_t PoolSize() const override
        {
            return mMaxPoolSize;
        }

        // Number of unused buffers
        virtual size_t AvailableBuffers() override
        {
            size_t bufferSize = mPool.size();
            InuCommon::WriteLock wLock(mPoolLock);
            for (auto iter : mBufferUsedByFw)
            {
                bufferSize -= (iter.second ? 1 : 0);
            }
            return bufferSize;
        }

        bool GetIsBusy(IShMemoryContainer* ptr, uint64_t& oGeneration)
        {
            const CSharedMemoryBlockContainer& BlockContainer = ptr->GetInternalBuffer();
            const size_t index = BlockContainer.mBlockCount;
            oGeneration = mMemoryPoolHeaderData->mPoolBlocksData[index].mGenerationCount;
            const uint32_t serverUsageCount = mMemoryPoolHeaderData->mPoolBlocksData[index].mServerUsageCount;
            const uint32_t clientUsageCount = mMemoryPoolHeaderData->mPoolBlocksData[index].mClientUsageCount;

            return (serverUsageCount > 0 || clientUsageCount > 0);
        }

        void SetIsBusy(IShMemoryContainer* ptr, bool busy, uint64_t generation)
        {
            const CSharedMemoryBlockContainer& BlockContainer = ptr->GetInternalBuffer();
            size_t index = BlockContainer.mBlockCount;

            mMemoryPoolHeaderData->mPoolBlocksData[index].mServerUsageCount = busy ? 1 : 0;
            if (busy)
            {
                mMemoryPoolHeaderData->mPoolBlocksData[index].mGenerationCount = generation;
                mMemoryPoolHeaderData->mPoolBlocksData[index].mClientUsageCount = 0;
            }

        }

        virtual void ResetSharedMemoryBuffers() override
        {
            if (!IsSharedMemory())
            {
                return;
            }

            for (auto& elem : mPool)
            {
                IShMemoryContainer* ptr = (IShMemoryContainer*)elem.first;

                const CSharedMemoryBlockContainer& BlockContainer = ptr->GetInternalBuffer();
                size_t index = BlockContainer.mBlockCount;

                mMemoryPoolHeaderData->mPoolBlocksData[index].mServerUsageCount = 0;
                mMemoryPoolHeaderData->mPoolBlocksData[index].mGenerationCount = 0;
                mMemoryPoolHeaderData->mPoolBlocksData[index].mClientUsageCount = 0;

                elem.second = false;
            }
        }

    protected:
        bool AddToPool(ELEMENT_TYPE* objPointer)
        {
            if ((mPool.size() == 0) && (IsSharedMemory() == true))  // first element
            {
                IShMemoryContainer* dataPtr = (IShMemoryContainer *)objPointer;
                const CSharedMemoryBlockContainer& BlockContainer = dataPtr->GetInternalBuffer();
                if (BlockContainer.mOffset == 0 && BlockContainer.mPtr != nullptr)
                {
                    mMemoryPoolHeaderData = (CSharedMemoryPoolBlockData*)((unsigned char*)BlockContainer.mPtr - SM_HEADER_SIZE);
                }
            }
            if (mPool.size() < mMaxPoolSize)
            {

                mPool[objPointer] = false;
                return true;
            }
            else
            {
                return false;
            }
        }

        size_t mMaxPoolSize;
        ALLOCATOR_TYPE mAllocator;

        // The boolean indicates if the buffer is allocated or not
        typedef std::map<ELEMENT_TYPE*, bool>  PoolMapType;

        //The pool holds all the elements, used for management.
        PoolMapType mPool;

        CSharedMemoryPoolBlockData* mMemoryPoolHeaderData;

        InuCommon::BLock mPoolLock;

    private:

        bool mIsInitialized;
        EAllocationStrategies mStrategy;
        // hoplds per buffer if it is currently in used by FW
        std::map<void*, bool> mBufferUsedByFw;

        // maps buffer to its data ptr which is used to update the fw the buffer is free 
        std::map<void*, /*inu_dataH*/void*> mBufferDataPtr;

        // holds the streamer associate with the allocator
        void* mStreamer;

        // holds a pointer to CFwMemoryManager::fwReleaseBuffer
        FwMemoryRelease mMemReleaseFunc;
    };

    
    // CFwSharedMemoryPool syntactic sugar
    template <typename ELEMENT_TYPE>
    class CFwSharedMemoryPool : public CFwMemoryPool<ELEMENT_TYPE, InuDev::CSmAllocatorT<ELEMENT_TYPE>>
    {
    public:
        CFwSharedMemoryPool(EAllocationStrategies strategy, std::string name, size_t num, size_t bufferSize, uint64_t fwBufferOffset = 0) : CFwMemoryPool<ELEMENT_TYPE, InuDev::CSmAllocatorT<ELEMENT_TYPE>>(strategy, name, num, bufferSize, fwBufferOffset) {}
    };
    

    enum EPoolMemoryType
    {
        eSharedMemoryPool,
        eHeapMemoryPool,
        eFwSharedMemoryPool
    };



    template <typename ELEMENT_TYPE>
    std::shared_ptr<IMemoryPool> GetMemoryPool(EPoolMemoryType memoryType, EAllocationStrategies strategy,  std::string name, size_t num, size_t bufferSize  = 0, uint64_t fwBufferOffset = 0)
    {
        switch (memoryType)
        {
        case eSharedMemoryPool:
            return std::make_shared<CSharedMemoryPool<ELEMENT_TYPE>>(strategy,name, num, bufferSize, fwBufferOffset);

        case eHeapMemoryPool:
            return std::make_shared<CHeapMemoryPool<ELEMENT_TYPE>>(name, num, bufferSize);

        case eFwSharedMemoryPool:
            //__android_log_print(ANDROID_LOG_INFO, "InuDev", "eFwSharedMemoryPool");
            return std::make_shared<CFwSharedMemoryPool<ELEMENT_TYPE>>(strategy, name, num, bufferSize, fwBufferOffset);

        default:
            return nullptr;
        }
    }


}

#endif

