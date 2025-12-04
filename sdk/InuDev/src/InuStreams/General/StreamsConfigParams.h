#ifndef __STREAMSCONFIGPARAMS_H__
#define __STREAMSCONFIGPARAMS_H__

#include "PersistentData.h"
#include "IpcMessage.h"
#include "Logger.h"
#include <memory>

const uint32_t  LARGE_FILTER_MEMORY_POOL_SIZE = 50;
const uint32_t  SMALL_FILTER_MEMORY_POOL_SIZE = 10;
const uint32_t  EXTRA_SMALL_FILTER_MEMORY_POOL_SIZE = 5;

namespace InuDev
{
    ///////////////////////////////////////////////////////////////////////
    // \brief  Streams configuration class
    //
    // Role: Configurable parameters for IAFFrames
    //
    // Responsibilities:
    //      1. Singleton
    //      2. Knows how Load/Save from store
    //      3. Access to all parameters
    //
    ///////////////////////////////////////////////////////////////////////
    class CStreamsConfigParams : public InuCommon::IPersistentData
    {
    public:

        // Access to Singleton object
        static CStreamsConfigParams&	    GetTheInstance();

        // Load/Save from store - implementation of IPersistentData's abstract methods
        virtual bool                Load(const std::shared_ptr<InuCommon::IStorage>& storage) override;
        virtual bool                Save(const std::shared_ptr<InuCommon::IStorage>& storage) override;

        // Access to private data

        // Not Thread safe!!!!
        void ReloadConfiguration();


        // Storage name of this class
        static const std::string    STORAGE_NAME;

        // Singleton object
        static std::unique_ptr<CStreamsConfigParams> sTheInstance;

        struct General
        {
            bool                            mSimulationMode = false;
#ifdef __ANDROID__
            CIpcMessage::EIpcApproach       mIpcApproach = CIpcMessage::eTCPLocal;
#else
            CIpcMessage::EIpcApproach       mIpcApproach = CIpcMessage::eBoostMessageQueue;
#endif
            InuCommon::CLogger::ESeverity   mDebugLevel = InuCommon::CLogger::eNone;
            InuCommon::CLogger::ESeverity   mDebugLevelJNI = InuCommon::CLogger::eNone;
            int                             mLoggerType = InuCommon::CLogger::eAuto;
            uint32_t                        mMessageQueueBufferSize = 80;
            uint32_t                        mAllocationType = 0;
        } mGeneral;

        struct Depth
        {
            uint32_t    mMemoryPoolSize = SMALL_FILTER_MEMORY_POOL_SIZE;
        } mDepth;

        struct PointCloudStream
        {
            uint32_t    mMemoryPoolSize = SMALL_FILTER_MEMORY_POOL_SIZE;
        }mPointCloud;

        struct Injection
        {
            uint32_t    mMemoryPoolSize = SMALL_FILTER_MEMORY_POOL_SIZE;
            uint32_t    mTimeoutWaitForFrame  = 2;
        }mInjection;

        struct Video
        {
            uint32_t    mMemoryPoolSize = SMALL_FILTER_MEMORY_POOL_SIZE;
        } mVideo;

        struct WebCam
        {
            uint32_t    mMemoryPoolSize = SMALL_FILTER_MEMORY_POOL_SIZE;
        } mWebCam;

        struct Imu
        {
            uint32_t    mMemoryPoolSize = LARGE_FILTER_MEMORY_POOL_SIZE;
        } mImu;

        struct UserDefined
        {
            uint32_t    mMemoryPoolSize = SMALL_FILTER_MEMORY_POOL_SIZE;
        } mUserDefined;

        struct FeaturesTracking
        {
            uint32_t    mMemoryPoolSize = SMALL_FILTER_MEMORY_POOL_SIZE;
        } mFeaturesTracking;

        struct Slam
        {
            uint32_t    mMemoryPoolSize = SMALL_FILTER_MEMORY_POOL_SIZE;
        } mSlam;

		struct Histogram
		{
			uint32_t    mMemoryPoolSize = SMALL_FILTER_MEMORY_POOL_SIZE;

		} mHistogram;

        struct Temperatures
        {
            uint32_t    mMemoryPoolSize = SMALL_FILTER_MEMORY_POOL_SIZE;

        } mTemperatures;

        struct CNN
        {
            uint32_t    mMemoryPoolSize = SMALL_FILTER_MEMORY_POOL_SIZE;
        } mCNN;

        struct Sensor
        {
            uint32_t    mMemoryPoolSize = LARGE_FILTER_MEMORY_POOL_SIZE;
        } mSensor;

        // Params:
        virtual ~CStreamsConfigParams() {}

    private:

        // Object can be created only by Singleton function
        CStreamsConfigParams() : IPersistentData() {}

        // Create the singleton object (this function comes to eliminate code pollution).
        // It knows how to create the concrete factory
        static void                 CreateInstance();

    };

    inline CStreamsConfigParams&	CStreamsConfigParams::GetTheInstance()
    {
        if (sTheInstance == NULL)
        {
            // Do that in separate function in order to make it inline and save run time
            CreateInstance();
        }
        return *sTheInstance;
    }
}

#endif


