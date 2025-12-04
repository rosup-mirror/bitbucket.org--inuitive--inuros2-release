
#ifndef __ANDROIDASHMEMALLOCATOR_H__
#define __ANDROIDASHMEMALLOCATOR_H__

#include "IShMemoryContainer.h"
#include "Locks.h"
//#include "Logger.h"
#include <thread>

namespace  InuDev
{

	////////////////////////////////////////////////////////////////////////
	/// \brief  File Descriptor server
	///
	/// Role: Socket file server that listens for Shared Memory file descriptor requests
	///
	/// Responsibilities:
	/// Comments:
	///
	////////////////////////////////////////////////////////////////////////
	class CFdServer
	{
	public:
	    static std::shared_ptr<CFdServer> Instance();
	    CFdServer();
	    ~CFdServer();

	    InuCommon::BLock mMapLock;
	    std::map <std::string ,InuDev::CSharedMemoryBlockContainer> mAshmemMap;

	private:
	    static std::shared_ptr<CFdServer> CreateInstance();

	    static InuCommon::BLock sInstanceLock;
	    static std::weak_ptr<CFdServer> sTheInstance;
	    std::thread mWorkingThread;
        bool mStartedListening;
	    bool mContinueWorking;
	    int mListeningSock;
		int serverThread();
	    int OpenSocket();
	};

    ////////////////////////////////////////////////////////////////////////
    /// \brief  Android ashmem memory allocator
    ///
    /// Role: Allocates share memory buffers
    ///
    /// Responsibilities: 
    /// Comments: 
    ///
    ////////////////////////////////////////////////////////////////////////
    class CAndroidAshmemAllocator
    {
    public:
        virtual ~CAndroidAshmemAllocator();
        CAndroidAshmemAllocator(const std::string& name, size_t num, size_t bufferSize, uint64_t fwBufferOffset = 0);
        CAndroidAshmemAllocator(const std::string& name); // Open only
        void AllocateSmBuffer(CSharedMemoryBlockContainer& iSmContainer);
        void GetMemPoolPtr(void*& iMemPoolPtr);

        std::string& GetName() { return mName; }

        void Reset() { mBlockCounter = mLastOffset = 0; }

    private:

        CSharedMemoryBlockContainer mContainer;
        size_t mNum;
        size_t mBufferSize;
        size_t mLastOffset;
        std::string mName;
        size_t mBlockCounter;
        uint64_t mFwBufferOffset;

        std::shared_ptr<CFdServer> mFdServerInstance; //hold the file descriptor server alive while the shared memory is alive
    };

    typedef CAndroidAshmemAllocator CSharedMemoryAllocator;


}

#endif

