#include "General/StreamsConfigParams.h"
#include "Logger.h"
#include "Storage.h"
#include "Locks.h"
#include "OSUtilities.h"
#include "MessageQueueDefinitions.h"

using namespace InuDev;
using namespace std;
using namespace InuCommon;

//////////////////////////////////////////////////////////////////////
//                      STATIC DEFINITIONS                          //
//////////////////////////////////////////////////////////////////////
std::unique_ptr<CStreamsConfigParams>  CStreamsConfigParams::sTheInstance;
const  string   CStreamsConfigParams::STORAGE_NAME="InuStreamsParams";


//////////////////////////////////////////////////////////////////////
//                      CLASS IMPLEMENTATION                        //
//////////////////////////////////////////////////////////////////////

void   CStreamsConfigParams::CreateInstance()
{
    // Locker is in the loop in order to save the locking time
    static InuCommon::BLock sLocker;
    InuCommon::WriteLock  locker(sLocker);
    // This statement is required in case of more than one thread tries to create the object at the same time
    if (sTheInstance == NULL)
    {
        sTheInstance = std::unique_ptr<CStreamsConfigParams>(new CStreamsConfigParams());
        if (sTheInstance->Load(InuCommon::IStorage::CreateStorage(InuCommon::IStorage::eXML, InuCommon::COsUtilities::GetCommonConfigPath(), STORAGE_NAME)) == false)
        {
            // This message will be written to log file anyway
            InuCommon::CLogger::Write("Failed to load config file: " + CStreamsConfigParams::STORAGE_NAME + ". Default parameters are used", InuCommon::CLogger::eError, INUSTREAMS_LOG_PREFIX);
        }
    }
}

bool  CStreamsConfigParams::Load(const std::shared_ptr<InuCommon::IStorage>& iStorage)
{
    if (iStorage->Init() == false)
    {
        return false;
    }

    // Load from one table
    if (iStorage->SelectTable("General"))
    {
        iStorage->GetValue<bool>(mGeneral.mSimulationMode, "SimulationMode", mGeneral.mSimulationMode);

        int tmp;

        iStorage->GetValue<int>(tmp, "IPCApproach", mGeneral.mIpcApproach );
        mGeneral.mIpcApproach = CIpcMessage::EIpcApproach(tmp);

        iStorage->GetValue<int>(tmp, "DebugLevel",  mGeneral.mDebugLevel);
        mGeneral.mDebugLevel = InuCommon::CLogger::ESeverity(tmp);

        iStorage->GetValue<int>(tmp, "DebugLevelJNI",  mGeneral.mDebugLevelJNI);
        mGeneral.mDebugLevelJNI = InuCommon::CLogger::ESeverity(tmp);

        iStorage->GetValue<int>(mGeneral.mLoggerType, "LoggerType", mGeneral.mLoggerType);

        iStorage->GetValue<uint32_t>(mGeneral.mMessageQueueBufferSize, "MessageQueueBufferSize", MESSAGE_QUEUE_SIZE);
        iStorage->GetValue<uint32_t>(mGeneral.mAllocationType, "NoMoreFreeBuffers", mGeneral.mAllocationType);
    }

    if (iStorage->SelectTable("Depth"))
    {
        iStorage->GetValue<uint32_t>(this->mDepth.mMemoryPoolSize, "MemoryPoolSize", mDepth.mMemoryPoolSize);
    }

    if (iStorage->SelectTable("PointCloud"))
    {
        iStorage->GetValue<uint32_t>(mPointCloud.mMemoryPoolSize, "MemoryPoolSize", mPointCloud.mMemoryPoolSize);
    }

    if (iStorage->SelectTable("Injection"))
    {
        iStorage->GetValue<uint32_t>(mInjection.mMemoryPoolSize, "MemoryPoolSize", mInjection.mMemoryPoolSize);
        iStorage->GetValue<uint32_t>(mInjection.mTimeoutWaitForFrame, "TimeoutWaitForFrame", mInjection.mTimeoutWaitForFrame);
    }

    if (iStorage->SelectTable("Video"))
    {
        iStorage->GetValue<uint32_t>(mVideo.mMemoryPoolSize, "MemoryPoolSize",  mVideo.mMemoryPoolSize);
    }

    if (iStorage->SelectTable("Webcam"))
    {
        iStorage->GetValue<uint32_t>(mWebCam.mMemoryPoolSize, "MemoryPoolSize",  mWebCam.mMemoryPoolSize);
    }


    if (iStorage->SelectTable("IMU"))
    {
        iStorage->GetValue<uint32_t>(mImu.mMemoryPoolSize, "MemoryPoolSize", mImu.mMemoryPoolSize);
    }

    if (iStorage->SelectTable("UserDefined"))
    {
        iStorage->GetValue<uint32_t>(mUserDefined.mMemoryPoolSize, "MemoryPoolSize",  mUserDefined.mMemoryPoolSize);
    }

    if (iStorage->SelectTable("Slam"))
    {
        iStorage->GetValue<uint32_t>(mSlam.mMemoryPoolSize, "MemoryPoolSize", mSlam.mMemoryPoolSize);
    }

	if (iStorage->SelectTable("Histogram"))
	{
		iStorage->GetValue<uint32_t>(mHistogram.mMemoryPoolSize, "MemoryPoolSize", mHistogram.mMemoryPoolSize);
	}

    if (iStorage->SelectTable("Temperatures"))
    {
        iStorage->GetValue<uint32_t>(mTemperatures.mMemoryPoolSize, "MemoryPoolSize", mTemperatures.mMemoryPoolSize);
    }

    if (iStorage->SelectTable("FeaturesTracking"))
    {
        iStorage->GetValue<uint32_t>(mFeaturesTracking.mMemoryPoolSize, "MemoryPoolSize", mFeaturesTracking.mMemoryPoolSize);
    }

    if (iStorage->SelectTable("CNN"))
    {
        iStorage->GetValue<uint32_t>(mCNN.mMemoryPoolSize, "MemoryPoolSize", mCNN.mMemoryPoolSize);
    }

    if (iStorage->SelectTable("Sensor"))
    {
        iStorage->GetValue<uint32_t>(mSensor.mMemoryPoolSize, "MemoryPoolSize", mSensor.mMemoryPoolSize);
    }

    return true;
}

bool  CStreamsConfigParams::Save(const std::shared_ptr<InuCommon::IStorage>& iStorage)
{
    return iStorage->Commit();
}

void CStreamsConfigParams::ReloadConfiguration()
{
    if (sTheInstance->Load(InuCommon::IStorage::CreateStorage(InuCommon::IStorage::eXML, InuCommon::COsUtilities::GetCommonConfigPath(), STORAGE_NAME)) == false)
    {
        // This message will be written to log file anyway
        InuCommon::CLogger::Write("Failed to load config file: " + CStreamsConfigParams::STORAGE_NAME + ". Default parameters are used", InuCommon::CLogger::eError, INUSTREAMS_LOG_PREFIX);
    }
}
