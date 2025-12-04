#include "IPC/IpcClientTcp.h"
#include "InuSensorImp.h"
#include "General/StreamsConfigParams.h"
#include "Locks.h"
#include "SerializableImpl.h"

#include "Depth/DepthStreamImp.h"
#include "Stereo/StereoImageStreamImp.h"
#include "Image/ImageStreamImp.h"
#include "Imu/ImuStreamImp.h"
#include "Client/UserDefinedStreamImp.h"
#include "FT/FeaturesTrackingStreamImp.h"
#include "ControllerStreamImp.h"
#include "SensorStreamImp.h"
#include "Slam/SlamStreamImp.h"
#include "AI/CnnAppStreamImp.h"
#include "AI/CnnStreamImp.h"
#include "OSUtilities.h"
#include "PointCloud/PointCloudStreamImp.h"
#include "Injection/InjectionStreamImp.h"
#include "Histogram/HistogramStreamImp.h"
#include "Temperatures/TemperaturesStreamImp.h"
#include "SuperFrame.h"
#include "IAFExceptions.h"

#include <thread>

using namespace InuDev;
using namespace std;

std::map<void*, std::weak_ptr<CInuSensorImp>>  CInuSensorImp::sCreatedSensors;
InuCommon::BLock sensorMapLock;

//////////////////////////////////////////////////////////////////////
//                      CInuSensorImp CLASS IMPLEMENTATION          //
//////////////////////////////////////////////////////////////////////

CInuSensorImp::CInuSensorImp(const std::string& iServerName, const std::string& iIpAddress) :
    CBaseStreamImp(std::weak_ptr<CInuSensorImp>(), InuDev::CIpcMessage::ChannelIDType("0")),
    mTargetServiceId(iServerName),
    mIpAddress(iIpAddress),
    mIsSimulation(false)
{
    if (InuCommon::CLogger::GetLogType() == InuCommon::CLogger::eAuto)
    {
        auto logType = CStreamsConfigParams::GetTheInstance().mGeneral.mLoggerType;
        if (logType != InuCommon::CLogger::eAuto)
        {
            InuCommon::CLogger::SetLogType(logType);
        }
    }
    InuCommon::CLogger::SetSeverity(INUSTREAMS_LOG_PREFIX, CStreamsConfigParams::GetTheInstance().mGeneral.mDebugLevel);
    mSensorState = CInuSensor::ESensorState::eServiceNotConnected; // in InuSensor we start from eServiceNotConnected
    mSensorObjectID = uint64_t(this);
}

// return the simple provider part of the ProviderExt singleton
std::shared_ptr<CInuSensorImp> CInuSensorImp::Create(const std::string& iServiceName, const std::string& iIpAddress)
{
    InuCommon::WriteLock wLock(sensorMapLock);

    std::shared_ptr<CInuSensorImp> theSensor;

    std::shared_ptr<CInuSensorImp> newSensor(new CInuSensorImp(iServiceName, iIpAddress), CSensorDeleter());
    sCreatedSensors[newSensor.get()] = newSensor;
    theSensor = newSensor;

    // Singleton object
    return theSensor;
}

InuDev::CInuSensorImp::~CInuSensorImp()
{
    Disconnect();
    LOG_INFO_STREAMS("~CInuSensorImp");
}

shared_ptr<CDepthStream>  CInuSensorImp::CreateDepthStream(uint32_t iChannelID)
{
    auto stream = CreateStream<CDepthStream, CDepthStreamImp>(CIpcMessage::ChannelIDType(std::to_string(iChannelID)));
    mInjectFrame2Stream.Add(stream);
    return stream;
}

std::shared_ptr<CInjectionStream> CInuSensorImp::CreateInjectionStream(const std::string& iStreamerName)
{
    auto stream = CreateStream<CInjectionStream, CInjectionStreamImp>(CIpcMessage::ChannelIDType("0", iStreamerName.empty() ? "0" : iStreamerName));
    mInjectFrame2Stream.Add(stream);
    return stream;
}

std::shared_ptr<CCnnAppStream>  CInuSensorImp::CreateCnnAppStream(uint32_t iChannelID, const std::string& iCnnStreamout)
{
    return CreateStream<CCnnAppStream, CCnnAppStreamImp>(CIpcMessage::ChannelIDType(std::to_string(iChannelID), iCnnStreamout.empty() ? "0" : iCnnStreamout));
}

// Create CnnApp using Injection
std::shared_ptr<CCnnAppStream>  CInuSensorImp::CreateCnnAppStream(const std::string& iCnnStreamout)
{
    return CreateStream<CCnnAppStream, CCnnAppStreamImp>(CIpcMessage::ChannelIDType("-1", iCnnStreamout.empty() ? "0" : iCnnStreamout));
}

shared_ptr<CStereoImageStream>  CInuSensorImp::CreateStereoImageStream(uint32_t iChannelID)
{
    auto stream = CreateStream<CStereoImageStream, CStereoImageStreamImp>(CIpcMessage::ChannelIDType(std::to_string(iChannelID)));
    mInjectFrame2Stream.Add(stream);
    return stream;
}

std::shared_ptr<CImageRegisteredStream> CInuSensorImp::CreateImageRegisteredStream(
    uint32_t iImageStreamChannelID/* = DEFAULT_CHANNEL_ID*/,
    uint32_t iRegStreamChannelID/* = DEFAULT_CHANNEL_ID*/
)
{
    std::shared_ptr<CImageRegisteredStream> stream = CreateStream<CImageRegisteredStream, CImageStreamImp>(CIpcMessage::ChannelIDType(std::to_string(iImageStreamChannelID)));
    CImageStreamImp* imageStreamImp = (CImageStreamImp*)stream.get();
    imageStreamImp->SetRegStreamChannelID(iRegStreamChannelID);
    imageStreamImp->SetPostProcessingMode(CImageStream::EPostProcessing(1)/*CImageStream::EPostProcessing::eRegistered*/);
    return stream;
}

shared_ptr<CImageStream> CInuSensorImp::CreateImageStream(uint32_t iChannelID)
{
    auto stream = CreateStream<CImageStream, CImageStreamImp>(CIpcMessage::ChannelIDType(std::to_string(iChannelID)));
    mInjectFrame2Stream.Add(stream);
    return stream;
}

shared_ptr<CImuStream>  CInuSensorImp::CreateImuStream(uint32_t iChannelID)
{
    return CreateStream<CImuStream, CImuStreamImp>(CIpcMessage::ChannelIDType(std::to_string(iChannelID)));
}

shared_ptr<CFeaturesTrackingStream>  CInuSensorImp::CreateFeaturesTrackingStream(uint32_t iChannelID)
{
    auto stream = CreateStream<CFeaturesTrackingStream, CFeaturesTrackingStreamImp>(CIpcMessage::ChannelIDType(std::to_string(iChannelID)));
    mInjectFrame2Stream.Add(stream);
    return stream;
}

shared_ptr<CUserDefinedStream>  CInuSensorImp::CreateUserDefinedStream(const std::string& iChannelName/* = std::string()*/)
{
    return CreateStream<CUserDefinedStream, CUserDefinedStreamImp>(CIpcMessage::ChannelIDType(iChannelName));
}

shared_ptr<CSlamStream>  CInuSensorImp::CreateSlamStream(uint32_t iChannelID)
{
    auto stream = CreateStream<CSlamStream, CSlamStreamImp>(CIpcMessage::ChannelIDType(std::to_string(iChannelID)));
    mInjectFrame2Stream.Add(stream);
    return stream;
}

std::shared_ptr<CCnnStream>  CInuSensorImp::CreateCnnStream(const std::string& iStreamerName)
{
    return CreateStream<CCnnStream, CCnnStreamImp>(iStreamerName);
}

std::shared_ptr<CPointCloudStream>  CInuSensorImp::CreatePointCloudStream(uint32_t iChannelID)
{
    return CreateStream<CPointCloudStream, CPointCloudStreamImp>(std::to_string(iChannelID));
}

std::shared_ptr<CHistogramStream>  CInuSensorImp::CreateHistogramStream(uint32_t iSensorID)
{
    return CreateStream<CHistogramStream, CHistogramStreamImp>(std::to_string(iSensorID));
}

std::shared_ptr<CTemperaturesStream>  CInuSensorImp::CreateTemperaturesStream(uint32_t iSensorTemperatureType)
{
    return CreateStream<CTemperaturesStream, CTemperaturesStreamImp>(std::to_string(iSensorTemperatureType));
}

shared_ptr<CImuStreamExt>  CInuSensorImp::CreateImuStreamExt(uint32_t iChannelID)
{
    return static_pointer_cast<CImuStreamExt>(CreateImuStream(iChannelID));
}

InuDev::CInuError InuDev::CInuSensorImp::Init()
{
    CHwInformation hwInfo;
    CDeviceParams deviceParams;
    return  InitImp(hwInfo, deviceParams, false);
}

InuDev::CInuError InuDev::CInuSensorImp::Init(CHwInformation& oHWInfo, const CDeviceParams& iParams, const CCnnLoadParams& iCnnParams)
{
    return  InitImp(oHWInfo, iParams, false, iCnnParams);
}

InuDev::CInuError InuDev::CInuSensorImp::Init(CHwInformation& oHWInfo,
    const CDeviceParamsExt& iSensorParams, const CCnnLoadParams& iCnnParams)
{
    return  InitImp(oHWInfo, iSensorParams, false, iCnnParams);
}

InuDev::CInuError InuDev::CInuSensorImp::Init(CHwInformation& oHWInfo, const CDeviceParamsExt& iParams)
{
    return InitImp(oHWInfo, iParams, false);
}

InuDev::CInuError InuDev::CInuSensorImp::Init(CHwInformation& oHWInfo,
    std::vector<CDpeParams>& oVecDpeParams,
    const CDeviceParamsExt& iParams)
{
    CDeviceParamsImp params(iParams);
    CCnnLoadParams cnnLoadParams;
    return InitImp(oHWInfo, params, false, cnnLoadParams, &oVecDpeParams);
}


CInuError CInuSensorImp::StartAndCheckUSB()
{
    InuDev::CInuError ret(eOK);

    if (mSensorState == CInuSensor::ESensorState::eSensorDisconnected)  // first time - send Init and start, get back USB connection state
    {
        // Send Init
        shared_ptr<vector<unsigned char>> data(new vector<unsigned char>());
        CDeviceParamsExt params;
        CCnnLoadParams cnnLoadParams;
        params.mIsSimulationMode = mIsSimulation;
        ret = CSensorStreamImp::SerializeInitParamsExt(*data.get(), params, cnnLoadParams,
            eAllCameras, CIpcMessage::CURRENT_VERSION_NUMBER, mIpcClientHolder->IsRemoteClient());
        if (ret != eOK)
        {
            return ret;
        }

        // Must set timeout before first invocation of InuService
        uint32_t timeout = 1000;
#ifdef _DEBUG
        timeout *= 10;
#endif
        CBaseStreamImp::SetMessagesTimeout(timeout);

        ret = BaseInit(data);

#ifndef _DEBUG
        // In case of release, check if InuService is running in debug mode
        if (!data->empty())
        {
            if (data->operator[](0) == 1)
            {
                CBaseStreamImp::SetMessagesTimeout(timeout * 10);
            }
        }
#endif

        if (ret == eOK)
        {
            // Send Start
            ret = BaseStart();
            if (ret == eOK)
            {
                InternalRegister(); //start listening to events
                mSensorState = CInuSensor::ESensorState::eUninitialized;
            }
            else if (mIsSimulation)
            {
                ret = eOK;
                InternalRegister(); //start listening to events
                mSensorState = CInuSensor::ESensorState::eUninitialized;
            }
            else if ((eUSBDisconnect == (int)ret) || (eModuleNotReady == (int)ret)) // get connection state
            {
                mSensorState = CInuSensor::ESensorState::eSensorDisconnected;
                InternalRegister();               //start listening to events, after establish connection to server
                InuCommon::CLogger::Write("Module is disconnected", InuCommon::CLogger::eInfo, INUSTREAMS_LOG_PREFIX);
                return ret;
            }
            else  // got error
            {
                InternalRegister(); //start listening to events
                mSensorState = CInuSensor::ESensorState::eSensorDisconnected;
                return ret;
            }
        }
        else
        {
            mSensorState = eServiceNotConnected;  // Init failed
            if (mIpcClientHolder != nullptr)
            {
                mIpcClientHolder->StopListening(uint64_t(this));  // need start Listening again, case service fail to get init.
            }
        }
    }

    return ret;
}

CInuError CInuSensorImp::Connect()
{
    return ConnectImp(false);
}

CInuError CInuSensorImp::ConnectImp(bool iInternal)
{
    InuDev::CInuError ret(eOK);

    LOG_INFO_STREAMS("Connect");

    if (mIpcClientHolder == nullptr || !mIpcClientHolder->IsListening())
    {
        mSensorState = CInuSensor::ESensorState::eServiceNotConnected;
    }

    if ((mSensorState == CInuSensor::ESensorState::eServiceNotConnected) || (mSensorState == CInuSensor::ESensorState::eSensorDisconnected))
    {
        if (mIpcClientHolder == nullptr)  // IPC did not created
        {
            mIpcClientHolder = CIpcClient::Create(dynamic_pointer_cast<CInuSensorImp>(shared_from_this()), mTargetServiceId, mIpAddress);
            if (mIpcClientHolder == nullptr)
            {
                LOG_ERROR_STREAMS("Connection to server failed");
                return eServiceFailure;
            }

            SetIpcClient(mIpcClientHolder);

            //created new IPC client, start listener
            mSensorStream = CreateStream<CSensorStreamImp, CSensorStreamImp>(CIpcMessage::ChannelIDType("0"));
            mControllerStream = CreateStream<CControllerStreamImp, CControllerStreamImp>(CIpcMessage::ChannelIDType("0"));

            mInternalConnect = iInternal;
        }

        mSensorState = CInuSensor::ESensorState::eSensorDisconnected;  // still do not have info about USB connection
        ret = StartAndCheckUSB();
    }

    return ret;
}

CInuError CInuSensorImp::Disconnect(bool iDisconnectUsb)
{
    LOG_INFO_STREAMS("Disconnect");

    InuDev::CInuError ret = eStatusOK;

    // Stop listening to USB events
    std::function<void(std::shared_ptr<InuDev::CInuSensor>, std::shared_ptr<const CBaseFrame>, InuDev::CInuError)> callBackConveter = nullptr;
    ret = SetCallbackAndStartAquisition(callBackConveter, BASIC_TIMEOUT);

    if (mSensorState != CInuSensor::ESensorState::eServiceNotConnected)
    {
        // This function terminate Controller and Sensor streams but doesn't stop listening to USB events.
        ret = Terminate();

        if (mSensorState == CInuSensor::ESensorState::eUninitialized)
        {
            // Send terminate message to Service
            shared_ptr<vector<unsigned char>> data(new vector<unsigned char>());
            if (iDisconnectUsb)
            {
                data->push_back((char)true);
            }

            InuDev::CInuError tmp = BaseTerminate(data);
            if (ret == eOK)
            {
                ret = tmp;
            }
        }
    }

    // Disconnect IPC
    if (mIpcClientHolder != nullptr)
    {
        mIpcClientHolder->StopListening(uint64_t(this));
        {
            std::lock_guard<std::recursive_mutex> wLock(mStateLock);
            mSensorState = eServiceNotConnected; //remove connection state
        }

        mIpcClientHolder = nullptr;
    }

    return ret;
}

CInuError  CInuSensorImp::InitImp(
    CHwInformation& oHWInfo,
    const CDeviceParamsImp& iParams,
    bool useDefaultParams,
    const CCnnLoadParams& iCnnLoadParams,
    std::vector<CDpeParams>* oVecDpeParams
)
{
    InuDev::CInuError ret(eOK);

    if (mSensorState == CInuSensor::ESensorState::eStarted)
    {
        return ret;
    }

    mIsSimulation = iParams.mIsSimulationMode;

    ret = ConnectImp(true);
    if (ret != eOK)
    {
        return ret;
    }

    if (mSensorState == CInuSensor::eUninitialized)    // init controller and sensor stream
    {
        if (iParams.FPS == 0)
        {
            THROW_EXCEPT_STREAMS_ARGS(eUnexpectedInitParameter, "Illegal input 0 FPS");
        }

        ret = mControllerStream->Init(iParams);
        if (ret == eOK)
        {
            if (useDefaultParams)
            {
                ret = mSensorStream->Init();
            }
            else
            {
                std::vector<CDpeParams> vecDpeParams;
                ret = mSensorStream->Init(oHWInfo, vecDpeParams, iParams, iCnnLoadParams);
                if (oVecDpeParams)
                {
                    *oVecDpeParams = vecDpeParams;
                }
            }
        }
        if (ret != eOK)
        {
            InuCommon::CLogger::Write("Init ControllerStream and SensorStream failed", InuCommon::CLogger::eInfo, INUSTREAMS_LOG_PREFIX);

            //Start rollback to eUninitialized state
            if ((int)ret == eUSBDisconnect)
            {
                mSensorState = eSensorDisconnected;
            }
            else if ((int)ret == eServiceFailure)
            {
                mSensorState = eServiceNotConnected;
            }
            else
            {
                mSensorState = eUninitialized;
            }

            // On connection failure reset controller and sensors to allow reconnection attempt
            {
                std::shared_ptr<CBaseStreamImp> controllerBase = std::static_pointer_cast<CControllerStreamImp>(mControllerStream);
                std::lock_guard<std::recursive_mutex> wLock(mStateLock);
                controllerBase->mState = EStreamState::eUninitialized; //remove connection state
            }

            {
                std::shared_ptr<CBaseStreamImp> sensorBase = std::static_pointer_cast<CSensorStreamImp>(mSensorStream);
                std::lock_guard<std::recursive_mutex> wLock(mStateLock);
                sensorBase->mState = EStreamState::eUninitialized; //remove connection state
            }

            if (IsTerminalError(ret))
            {
                mIpcClientHolder->StopListening(uint64_t(this)); //If init failed with terminal error, stop listening
                mSensorState = eServiceNotConnected;
            }
        }
        else
        {
            mSensorState = eInitialized;

            mFPS = iParams.FPS;

            SetStateAllStreams(EStreamState::eUninitialized); //Set state of all streams to uninitialized (Give them the opportunity to start over)
        }

        if (iParams.mInjectionType != eInjectionNone)
        {
            mInjectFrame2Stream.SetEnable(true);
        }
    }
    else
    {  // wrong state
        return eStreamWrongState;
    }

    mSuperFrameBuilder.SetHwInformation(oHWInfo);

    return ret;
}

CInuError CInuSensorImp::Start()
{
    std::map<uint32_t, CChannelSize> channelsSize;
    std::map<uint32_t, CChannelControlParams> channelsControlParams;
    return Start(channelsSize, channelsControlParams);
}

CInuError CInuSensorImp::Start(
    std::map<uint32_t, CChannelSize>& oChannelsSize,
    std::map<uint32_t, CChannelControlParams>& ioParams
)
{
    InuDev::CInuError ret(eOK);

    if (mSensorState == CInuSensor::ESensorState::eInitialized)
    {
        if (mControllerStream->State() == EStreamState::eInitialized)
        {
            ret = mControllerStream->Start();
            if (ret != eOK)
            {
                return ret;
            }
        }
        if (mSensorStream->State() == EStreamState::eInitialized)
        {
            ret = mSensorStream->Start(ioParams, oChannelsSize);
            if (ret != eOK)
            {
                return ret;
            }
        }
        mSensorState = CInuSensor::ESensorState::eStarted;
 
        mSensorStream->UpdateChannelControlParams(mSuperFrameBuilder.mHWInfo,  ioParams);
    }
    else if (mSensorState != eStarted)
    {
        ret = eStreamWrongState;
    }

    return ret;
}

CInuError InuDev::CInuSensorImp::Start(
    std::map<uint32_t, CChannelSize>& oChannelsSize,
    CStartDeviceParamsExt& ioStartDeviceParams
)
{
    InuDev::CInuError ret(eOK);

    if (mSensorState == CInuSensor::ESensorState::eInitialized)
    {
        if (mControllerStream->State() == EStreamState::eInitialized)
        {
            ret = mControllerStream->Start();
            if (ret != eOK)
            {
                return ret;
            }
        }
        if (mSensorStream->State() == EStreamState::eInitialized)
        {
            ret = mSensorStream->Start(oChannelsSize, ioStartDeviceParams);
            if (ret != eOK)
            {
                return ret;
            }
        }
        mSensorState = CInuSensor::ESensorState::eStarted;
    }
    else if (mSensorState != eStarted)
    {
        ret = eStreamWrongState;
    }

    return ret;
}

InuDev::CInuError InuDev::CInuSensorImp::Stop()
{
    InuDev::CInuError ret = eStatusOK;


    if (mSensorState == CInuSensor::eStarted)
    {
        // If sensor is stopped then all streams should be terminated as well
        ret = TerminateAllStreams();

        InuDev::CInuError tmp = mSensorStream->Stop();
        if (ret == eOK)
        {
            ret = tmp;
        }

        tmp = mControllerStream->Stop();
        if (ret == eOK)
        {
            ret = tmp;
        }

        if (ret == eOK)
        {
            // We should not stop the acquisition thread which monitors the connection state and is controlled by Init and Terminate,
            // therefore BaseStop isn't invoked
            std::lock_guard<std::recursive_mutex> wLock(mStateLock);
            mSensorState = CInuSensor::eInitialized;
        }
    }

    return ret;
}

InuDev::CInuError InuDev::CInuSensorImp::TerminateAllStreams()
{
    InuDev::CInuError ret = eStatusOK;
    FOR_EACH(auto & streamPair, mCreatedStreams)
    {
        std::shared_ptr<CBaseStreamImp> streamPtr = streamPair.second.lock();
        if (streamPtr && (dynamic_pointer_cast<CSensorStreamImp>(streamPtr) == nullptr && dynamic_pointer_cast<CControllerStreamImp>(streamPtr) == nullptr))
        {
            const bool isStarted = (streamPtr->GetStream().State() == EStreamState::eStarted);
            InuDev::CInuError tmp = streamPtr->GetStream().Terminate();
            if (tmp != eOK)
            {
                ret = tmp;
            }

            string serviceName = CIpcMessage::ServiceName(streamPtr->GetServiceType());

            // Release the object
            streamPtr = nullptr;

            if (isStarted && (int(tmp) == eFailedToCloseStream))
            {
                // Context switch -
                // Wait until invocation (if it is still running) of callback is ended, if the callback execution time takes more than 1 sec
                int timeout(1000);
                while ((streamPair.second.lock() != nullptr) && (timeout > 0))
                {
                    InuCommon::COsUtilities::sleep(100);
                    timeout -= 100;
                }
                if ((timeout <= 0) && (ret == eOK))
                {
                    LOG_WARNING_STREAMS(serviceName + " - Failed to release, probably is held by the client application ");
                }
            }
        }
    }

    return ret;
}

InuDev::CInuError InuDev::CInuSensorImp::Terminate()
{
    InuDev::CInuError ret = eStatusOK;
    if (mSensorState == CInuSensor::eServiceNotConnected)
    {
        return ret;
    }

    mInjectFrame2Stream.SetEnable(false);

    ret = TerminateAllStreams();

    if (mSensorStream != nullptr)
    {
        InuDev::CInuError tmp = mSensorStream->Terminate();
        if (ret == eOK)
        {
            ret = tmp;
        }
    }

    if (mControllerStream != nullptr)
    {
        InuDev::CInuError tmp = mControllerStream->Terminate();
        if (ret == eOK)
        {
            ret = tmp;
        }
    }

    if ((mSensorState != CInuSensor::eSensorDisconnected) && (mSensorState != CInuSensor::eServiceNotConnected))
    {
        mSensorState = CInuSensor::eUninitialized;
    }

    if (mInternalConnect) 
    {
        mInternalConnect = false;
        Disconnect();
    }

    if (int(ret) == eServiceNotInitaliazed || int(ret) == eUSBDisconnect)
    {
        // The terminate process should succeeds in case of disconnected USB device
        ret = eStatusOK;
    }

    return ret;
}

CInuError  CInuSensorImp::Reset(bool iOnlyStream)
{
    CInuError ret(eOK);

    if (mSensorState != InuDev::CInuSensor::ESensorState::eServiceNotConnected)
    {
        TerminateAllStreams();
        ret = mSensorStream->Reset(iOnlyStream);

        if (ret == eOK && !iOnlyStream)
        {
            ConnectionCallback(std::static_pointer_cast<CInuSensorImp>(shared_from_this()), nullptr, eUSBDisconnect);
        }
    }
    else
    {
        ret = EErrorCode::eStreamWrongState;
    }
    return ret;
}

void InuDev::CInuSensorImp::ConnectionCallback(std::shared_ptr<CInuSensorImp> iSensor, shared_ptr<const CDummy> iState, CInuError iError)
{
    LOG_INFO_STREAMS("ConnectionCallback, input state: " + string(iError));

    //Change state locally
    shared_ptr<CBaseStreamImp> mControllerStreamBasePtr;
    shared_ptr<CBaseStreamImp> mSensorStreamBasePtr;
    switch ((int)iError)
    {
    case eModuleNotReady:
    case eUSBDisconnect:
        SetStateAllStreams(EStreamState::eSensorDisconnected);
        mSensorState = CInuSensor::eSensorDisconnected;
        mControllerStream->mState = EStreamState::eUninitialized;
        mSensorStream->mState = EStreamState::eUninitialized;
        break;

    case eServiceFailure:
        SetStateAllStreams(EStreamState::eSensorDisconnected);
        // Set the state before invoking Disconnect
        mSensorState = CInuSensor::eServiceNotConnected;
        {
            std::thread  disconnectionThread([&] { Disconnect(); });
            disconnectionThread.detach();
        }
        mControllerStream->mState = EStreamState::eSensorDisconnected;
        mSensorStream->mState = EStreamState::eSensorDisconnected;
        break;

    case eModuleReady:
        mSensorState = CInuSensor::eUninitialized;
        mControllerStream->mState = EStreamState::eUninitialized;
        mSensorStream->mState = EStreamState::eUninitialized;
        SetStateAllStreams(EStreamState::eUninitialized);
        break;

    case eTimeoutError:
        return;

    default:
        break;
    }

    //Call the user call back function
    if (mConnectionCallback != nullptr)
    {
        // No need to lock. Already locked by the caller function.
        // std::unique_lock<timed_mutex> rLock(mCallBackLock);
        mConnectionCallback(iSensor, GetConnectionState(), iError);
    }
}

void InuDev::CInuSensorImp::SetStateAllStreams(EStreamState iNewState)
{
    InuCommon::ReadLock rLock(mStreamsLock);
    FOR_EACH(auto & streamPair, mCreatedStreams)
    {
        std::shared_ptr<CBaseStreamImp> streamPtr = streamPair.second.lock();
        if (streamPtr && (dynamic_pointer_cast<CSensorStreamImp>(streamPtr) == nullptr && dynamic_pointer_cast<CControllerStreamImp>(streamPtr) == nullptr))
        {
            std::lock_guard<std::recursive_mutex> wLock(mStateLock);
            streamPtr->mState = EStreamState(iNewState);
        }
    }
}

CInuError CInuSensorImp::Register(CallbackFunction iCallback)
{
    CInuError retCode = eStatusOK;
    boost::unique_lock<boost::timed_mutex> lock(mCallBackLock, boost::defer_lock);
    if (!lock.try_lock_for(boost::chrono::milliseconds(InuCommon::COsUtilities::DEADLOCK_TIMEOUT)))
    {
        LOG_ERROR_STREAMS(CIpcMessage::ServiceName(GetServiceType()) + " Callback is stuck, can't release object");
        retCode = eSyncObjectException;
    }

    if ((iCallback == nullptr) || (retCode == eOK))
    {
        // In case of unregister, reset the callback pointer even if there is an error
        mConnectionCallback = iCallback;
    }

    return retCode;
}

CInuError CInuSensorImp::InternalRegister()
{
    InuDev::CInuError result(eOK);
    if (mFCallback)
    {
        return eStatusOK;
    }

    // Connection messages are received only upon connection/disconnection event and therefore there is no need to send timeout messages.
    mIgnoreTimeout = true;

    //register internal connection callback function.
    std::function<void(std::shared_ptr<InuDev::CInuSensorImp>, std::shared_ptr<const CDummy>, InuDev::CInuError)> callBackConveter;
    callBackConveter = std::bind(&CInuSensorImp::ConnectionCallback, this, std::placeholders::_1, std::placeholders::_2, std::placeholders::_3);
    result = SetCallbackAndStartAquisition(callBackConveter, BASIC_TIMEOUT);

    return result;
}

void InuDev::CInuSensorImp::CSensorDeleter::operator()(CInuSensorImp* deletedSensor)
{
    InuCommon::WriteLock wLock(sensorMapLock);
    sCreatedSensors.erase(deletedSensor);
    delete deletedSensor;
}

InuDev::CInuSensorImp::CStreamDeleter::CStreamDeleter(std::shared_ptr<CInuSensorImp> iMySensor) : mMySensor(iMySensor)
{

}

void InuDev::CInuSensorImp::CStreamDeleter::operator()(CBaseStream* myStream)
{
    std::shared_ptr<CInuSensorImp>  tmp = mMySensor.lock();
    if (tmp != nullptr)
    {
        InuCommon::WriteLock wLock(tmp->mStreamsLock);
        tmp->mCreatedStreams.erase(myStream);
    }
    delete myStream;
}

CInuError  CInuSensorImp::SetProjectorLevel(EProjectorLevel iLevel, EProjectors iProjector) const
{
    CInuError ret(eStatusOK);
    std::shared_ptr<vector<unsigned char>> tmp(new vector<unsigned char>());
    tmp->push_back((unsigned char)iLevel);
    tmp->push_back((unsigned char)iProjector);

    ret = InvokeServer(CIpcMessage::eController, CIpcMessage::eSetProjectorLevel, BASIC_TIMEOUT, tmp);
    return ret;
}

CInuError CInuSensorImp::GetProjectorLevel(EProjectorLevel& oLevel, EProjectors iProjector) const
{
    CInuError ret(eStatusOK);

    std::shared_ptr<vector<unsigned char>>  data(new vector<unsigned char>());
    data->push_back((unsigned char)iProjector);

    ret = InvokeServer(CIpcMessage::eController, CIpcMessage::eGetProjectorLevel, BASIC_TIMEOUT, data);
    if (ret == eOK)
    {
        oLevel = *reinterpret_cast<EProjectorLevel*>(&(*data)[0]);
    }

    return ret;
}

CInuError CInuSensorImp::BaseInit()
{
    shared_ptr<vector<unsigned char>> data;
    return BaseInit(data);
}

CInuError CInuSensorImp::BaseInit(shared_ptr<vector<unsigned char>>& iData)
{
    std::lock_guard<std::recursive_mutex> wLock(mStateLock);
    mIsStreaming = false;

    return InvokeServer(GetServiceType(), CIpcMessage::eInit, LONG_TIMEOUT, iData);
}

CInuError CInuSensorImp::BaseStart()
{
    shared_ptr<vector<unsigned char>> data;
    return BaseStart(data);
}

CInuError CInuSensorImp::BaseStart(shared_ptr<vector<unsigned char>>& iData)
{
    std::lock_guard<std::recursive_mutex> wLock(mStateLock);
    CInuError ret(eStatusOK);

    if (IsServiceDisconnected())
    {
        return eServiceFailure;
    }

    ret = InvokeServer(GetServiceType(), CIpcMessage::eStart, LONG_TIMEOUT, iData);
    if (ret == eOK)
    {
        //std::shared_ptr<CIpcClient> ipcClient = mIpcClientHolder.lock();
        //if (iData->size() > 0 && ipcClient && ipcClient->SerializationType() == eSharedMemory)
        //{
        //    uint32_t nameSize;
        //    InuCommon::COsUtilities::memcpy((char*)&nameSize, sizeof(nameSize), (char*)iData->data(), sizeof(uint32_t));
        //    unsigned char* namePlace = iData->data() + sizeof(uint32_t);
        //    std::string poolName = std::string(namePlace, namePlace + nameSize);
        //    if (!mMemoryMappedArea || (mMemoryMappedArea->mContainer.mName != poolName))
        //    {
        //        mMemoryMappedArea = CMemoryMapPool::Instance()->Get(poolName, true);
        //    }
        //}
        StartStreamAcquisition();
    }
    else
    {
        if ((int)ret == eUSBDisconnect)
        {
            mSensorState = CInuSensor::eSensorDisconnected;
            return ret;
        }
    }
    // after the state is started, check if there's a function pointer to start service streaming
    if (mFCallback)
    {
        StartServiceAcquisition();
    }

    return ret;
}


CInuError CInuSensorImp::BaseStop(shared_ptr<vector<unsigned char>> iData)
{
    CInuError ret = eStatusOK;
    std::lock_guard<std::recursive_mutex> wLock(mStateLock);

    // If state is not  eStarted then there is nothing to do (stream is already stopped)
    // Also stop acquisition thread if sensor is disconnected
    if (int(mState) == int(eStarted) || int(mState) == int(eSensorDisconnected))
    {
        StopStreamsAcquisitionThread();
        ret = InvokeServer(GetServiceType(), CIpcMessage::eStop, LONG_TIMEOUT, iData);
        if (int(ret) == eServiceFailure)
        {
            return ret;
        }

        if (int(ret) == eServiceFailure || int(ret) == eIPCException)
        {
            // Connection with InuService is lost. InuService stops the appropriate services when connection is lost
            mSensorState = CInuSensor::eServiceNotConnected;
        }
        else if (ret == eOK)
        {
            mSensorState = CInuSensor::eUninitialized;
        }

        InuCommon::COsUtilities::sleep(5); // Let any new request of GetFrame (before state was changed to start waiting)
        InuCommon::ReadLock rLock(mEventsLock);
        FOR_EACH(auto & eventPtr, mActiveEvents)
        {
            InuCommon::COsUtilities::EventCancel(eventPtr.get());
        }

        mMemoryMappedArea = nullptr;
    }

    if (IsUsbDisconnected())
    {
        ret = eUSBDisconnect;
    }

    return ret;
}


CInuError InuDev::CInuSensorImp::BaseTerminate(shared_ptr<vector<unsigned char>> iData)
{
    CInuError ret = eStatusOK;

    // At first try to stop the stream
    ret = BaseStop();

    if (ret == eOK)
    {
        std::lock_guard<std::recursive_mutex> wLock(mStateLock);
        if (mSensorState == CInuSensor::eUninitialized)
        {
            ret = InvokeServer(GetServiceType(), CIpcMessage::eFinalize, LONG_TIMEOUT, iData);
            if (ret == eOK || int(ret) == eServiceFailure || int(ret) == eIPCException || int(ret) == eServiceFailure)
            {
                // If connection with InuService is lost InuService stops the appropriate services
                mSensorState = eSensorDisconnected;
            }
        }
    }

    return ret;
}

void CInuSensorImp::ServiceIsDisconnected()
{
    mSensorState = eServiceNotConnected;
    Terminate();
}

EConnectionState CInuSensorImp::GetConnectionState() const
{
    switch (mSensorState)
    {
    case CInuSensor::eUninitialized:
    case CInuSensor::eInitialized:
    case CInuSensor::eStarted:
        return EConnectionState::eConnected;
        break;
    case CInuSensor::eSensorDisconnected:
        return EConnectionState::eDisconnected;
        break;
    case CInuSensor::eServiceNotConnected:
        return EConnectionState::eServiceDisconnected;
        break;
    default:
        return EConnectionState::eUnknownConnectionState;
    }

    return EConnectionState::eUnknownConnectionState;
}

std::shared_ptr<CBaseStreamImp> CInuSensorImp::GetSreamById(uint64_t iStreamId)
{
    for (std::map<void*, std::weak_ptr<CInuSensorImp>>::iterator  itSensors = sCreatedSensors.begin();
        itSensors != sCreatedSensors.end(); ++itSensors)
    {
        std::weak_ptr<CInuSensorImp> wpSensor = itSensors->second;
        if (!wpSensor.expired())
        {
            if (std::shared_ptr<CInuSensorImp> spSensor = wpSensor.lock())
            {
                for (std::map<void*, std::weak_ptr<CBaseStreamImp>>::iterator  it = spSensor->mCreatedStreams.begin();
                    it != spSensor->mCreatedStreams.end(); ++it)
                {
                    std::weak_ptr<CBaseStreamImp> wpStream = it->second;
                    if (!wpStream.expired())
                    {
                        if (std::shared_ptr<CBaseStreamImp> spStream = wpStream.lock())
                        {
                            if (spStream->StreamID() == iStreamId)
                            {
                                return spStream;
                            }
                        }
                    }
                }
            }
        }
    }
    return nullptr;
}

CInuError  CInuSensorImp::InjectStereoImage2DepthStream(
    const std::string& iFramePath,
    std::shared_ptr<const CImageFrame>& oFrame
)
{
    return mInjectFrame2Stream.InjectFrame2Depth(iFramePath, oFrame);
}

CInuError  CInuSensorImp::InjectStereoImage2StereoStream(
    const std::string& iFramePath,
    std::shared_ptr<const CStereoImageFrame>& oFrame
)
{
    return mInjectFrame2Stream.InjectFrame2Stereo(iFramePath, oFrame);
}

CInuError  CInuSensorImp::InjectTrackingImage2TrackingStream(
    const std::string& iFramePath,
    std::shared_ptr<const CImageFrame>& oFrame
)
{
    return mInjectFrame2Stream.InjectFrame2Tracking(iFramePath, oFrame);
}

CInuError  CInuSensorImp::InjectTrackingImage2FeaturesTrackingStream(
    const std::string& iFramePath,
    std::shared_ptr<const CFeaturesTrackingFrame>& oFrame
)
{
    return mInjectFrame2Stream.InjectFrame2FeaturesTrackingStream(iFramePath, oFrame);
}

CInuError  CInuSensorImp::InjectTrackingImage2SlamStream(
    const std::string& iFramePath,
    std::shared_ptr<const CSlamFrame>& oFrame
)
{
    return mInjectFrame2Stream.InjectFrame2SlamStream(iFramePath, oFrame);
}

CInuError CInuSensorImp::InjectStereoImage2DepthStream(
    uint32_t iWidth,
    uint32_t iHeight,
    uint32_t iBytesPerPixel,
    const unsigned char* iData,
    std::shared_ptr<const CImageFrame>& oFrame
)
{
    return mInjectFrame2Stream.InjectFrame2Depth(iWidth, iHeight, iBytesPerPixel, iData, oFrame);
}

CInuError CInuSensorImp::InjectStereoImage2StereoStream(
    uint32_t iWidth,
    uint32_t iHeight,
    uint32_t iBytesPerPixel,
    const unsigned char* iData,
    std::shared_ptr<const CStereoImageFrame>& oFrame
)
{
    return mInjectFrame2Stream.InjectFrame2Stereo(iWidth, iHeight, iBytesPerPixel, iData, oFrame);
}

CInuError  CInuSensorImp::InjectTrackingImage2TrackingStream(
    uint32_t iWidth,
    uint32_t iHeight,
    uint32_t iBytesPerPixel,
    const unsigned char* iData,
    std::shared_ptr<const CImageFrame>& oFrame
)
{
    return mInjectFrame2Stream.InjectFrame2Tracking(iWidth, iHeight, iBytesPerPixel, iData, oFrame);
}

CInuError  CInuSensorImp::InjectTrackingImage2FeaturesTrackingStream(
    uint32_t iWidth,
    uint32_t iHeight,
    uint32_t iBytesPerPixel,
    const unsigned char* iData,
    std::shared_ptr<const CFeaturesTrackingFrame>& oFrame
)
{
    return mInjectFrame2Stream.InjectFrame2FeaturesTrackingStream(iWidth, iHeight, iBytesPerPixel, iData, oFrame);
}

CInuError  CInuSensorImp::InjectTrackingImage2SlamStream(
    uint32_t iWidth,
    uint32_t iHeight,
    uint32_t iBytesPerPixel,
    const unsigned char* iData,
    std::shared_ptr<const CSlamFrame>& oFrame
)
{
    return mInjectFrame2Stream.InjectFrame2SlamStream(iWidth, iHeight, iBytesPerPixel, iData, oFrame);
}

CInuError CInuSensorImp::Record(
    const string& iDestinationDirectory,
    const std::string& iTemplateName,
    uint64_t iNumberOfFrames,
    const std::vector<uint32_t>& iChannelIds/* = std::vector<uint32_t>()*/,
    bool iFlatRecordingFormat/* = false*/
) const
{
    string tmpStr;
    SerializeRecordInfo(tmpStr, iDestinationDirectory, iTemplateName, iNumberOfFrames, CBaseStream::RECORD_INFINITE, iFlatRecordingFormat, iChannelIds);
    shared_ptr<vector<unsigned char>> data(new vector<unsigned char>(tmpStr.begin(), tmpStr.end()));
    return InvokeServer(CIpcMessage::eController, CIpcMessage::eRecord, BASIC_TIMEOUT * 3, data);
}

CInuError CInuSensorImp::Snapshot(
    const std::string& iDestinationDirectory,
    const std::string& iTemplateName/* = std::string()*/,
    uint64_t iFileNameIndex/* = CBaseStream::RECORD_INFINITE*/,
    const std::vector<uint32_t>& iChannelIds/* = std::vector<uint32_t>()*/,
    bool iFlatRecordingFormat/* = false*/
) const
{
    string tmpStr;
    SerializeRecordInfo(tmpStr, iDestinationDirectory, iTemplateName, CBaseStream::RECORD_INFINITE, iFileNameIndex, iFlatRecordingFormat, iChannelIds);
    shared_ptr<vector<unsigned char>> data(new vector<unsigned char>(tmpStr.begin(), tmpStr.end()));
    return InvokeServer(CIpcMessage::eController, CIpcMessage::eSnapshot, BASIC_TIMEOUT * 3, data);
}

void CInuSensorImp::SerializeRecordInfo(
    std::string& oOutputStr,
    const std::string& iDestinationDirectory,
    const std::string& iTemplateName,
    uint64_t iDuration,
    uint64_t iSnapShotIndex,
    bool iFlatRecordingFormat,
    const std::vector<uint32_t>& iChannelIds
)
{
    oOutputStr.resize(
        iDestinationDirectory.length() +
        iTemplateName.length() +
        2 * sizeof(uint32_t) +
        sizeof(uint64_t) + // iDuration
        sizeof(uint64_t) + // iSnapShotIndex
        sizeof(uint32_t) + // iFlatRecordingFormat
        sizeof(uint32_t) + iChannelIds.size() * sizeof(uint32_t) //iChannelIds
    );

    uint32_t size = uint32_t(iDestinationDirectory.size());
    char* place = COPY_TO_PLACE(size, &oOutputStr[0]);
    if (size > 0)
    {
        InuCommon::COsUtilities::memcpy(place, size, iDestinationDirectory.c_str(), size);
        place += size;
    }

    size = uint32_t(iTemplateName.size());
    place = COPY_TO_PLACE(size, place);
    if (size > 0)
    {
        InuCommon::COsUtilities::memcpy(place, size, iTemplateName.c_str(), size);
        place += size;
    }

    place = COPY_TO_PLACE(iDuration, place);
    place = COPY_TO_PLACE(iSnapShotIndex, place);
    uint32_t flatRecordingFormat = iFlatRecordingFormat;
    place = COPY_TO_PLACE(flatRecordingFormat, place);

    size = uint32_t(iChannelIds.size());
    place = COPY_TO_PLACE(size, place);
    if (size > 0)
    {
        InuCommon::COsUtilities::memcpy(place, size * sizeof(uint32_t), &iChannelIds[0], size * sizeof(uint32_t));
        place += size;
    }
}

bool CInuSensorImp::DeserializeRecordInfo(
    int iVersion,
    const std::string& iInputStr,
    std::string& oDestinationDirectory,
    std::string& oTemplateName,
    uint64_t& oDuration,
    uint64_t& oSnapShotIndex,
    bool& oFlatRecordingFormat,
    std::vector<uint32_t>& oChannelIds
)
{
    vector<unsigned char>  buffer(iInputStr.begin(), iInputStr.end());
    uint32_t size(0);
    size_t pos = 0;
    bool result = CopyFromBuffer(buffer, pos, sizeof(size), &size);
    if (size > 0)
    {
        oDestinationDirectory = std::string((char*)&buffer[pos], size);
        pos += size;
    }

    result = result && CopyFromBuffer(buffer, pos, sizeof(size), &size);
    if (size > 0 && (buffer.size() - pos > size))
    {
        oTemplateName = std::string((char*)&buffer[pos], size);
        pos += size;
    }

    result = result && CopyFromBuffer(buffer, pos, sizeof(uint64_t), &oDuration);

    if (iVersion >= 5)
    {
        result = result && CopyFromBuffer(buffer, pos, sizeof(uint64_t), &oSnapShotIndex);
    }

    uint32_t flatRecordingFormat = 0;
    result = result && CopyFromBuffer(buffer, pos, sizeof(flatRecordingFormat), &flatRecordingFormat);
    oFlatRecordingFormat = flatRecordingFormat != 0;

    result = result && CopyFromBuffer(buffer, pos, sizeof(size), &size);
    if (size > 0)
    {
        oChannelIds.resize(size);
        result = result && CopyFromBuffer(buffer, pos, size * sizeof(uint32_t), &oChannelIds[0]);
        pos += size;
    }

    return result;
}

void CInuSensorImp::SerializeDpeParams(
    std::string& oOutputStr,
    const CDpeFunctionParams& iParams
)
{
    uint32_t newSize = uint32_t(
        sizeof(uint32_t) +                                 //FuncName size
        iParams.FuncName.size() +
        sizeof(uint32_t) +                                 //Params map size
        sizeof(iParams.PathId));

    for (const auto &p : iParams.Params)
    {
        newSize +=  uint32_t(sizeof(uint32_t));                       // Params.first size
        newSize +=  uint32_t(p.first.size());
        newSize +=  uint32_t(sizeof(uint32_t));                       // Params.second size
        newSize +=  uint32_t(p.second.size());
    }

    const uint32_t oldSize = uint32_t(oOutputStr.size());
    oOutputStr.resize(oldSize + newSize);


    uint32_t size = uint32_t(iParams.FuncName.size());
    char* place = COPY_TO_PLACE(size, &oOutputStr[oldSize]);
    if (size > 0)
    {
        InuCommon::COsUtilities::memcpy(place, size, iParams.FuncName.c_str(), size);
        place += size;
    }

    place = COPY_TO_PLACE(iParams.PathId, place);

    size = uint32_t(iParams.Params.size());
    place = COPY_TO_PLACE(size, place);

    for (const auto &p : iParams.Params)
    {
        size = uint32_t(p.first.size());
        place = COPY_TO_PLACE(size, place);
        if (size > 0)
        {
            InuCommon::COsUtilities::memcpy(place, size, p.first.c_str(), size);
            place += size;
        }
        size = uint32_t(p.second.size());
        place = COPY_TO_PLACE(size, place);
        if (size > 0)
        {
            InuCommon::COsUtilities::memcpy(place, size, p.second.c_str(), size);
            place += size;
        }
    }
}

bool CInuSensorImp::DeserializeDpeParams(
    const std::vector<InuDev::byte>& iBuffer,
    CDpeFunctionParams& iParams
)
{
    size_t pos(0);
    uint32_t size(0);
    bool result = CopyFromBuffer(iBuffer, pos, sizeof(size), &size);
    if (!result)
    {
        return false;
    }
    
    if (size > 0 && (iBuffer.size() - pos + 1 > size))
    {
        iParams.FuncName = std::string((char*)(&iBuffer[pos]), size);
        pos += size;
    }

    result = CopyFromBuffer(iBuffer, pos, sizeof(iParams.PathId), &iParams.PathId);
    if (!result)
    {
        return false;
    }

    uint32_t mapSize(0);
    result = CopyFromBuffer(iBuffer, pos, sizeof(mapSize), &mapSize);
    if (!result)
    {
        return false;
    }

    for (uint32_t i = 0; i < mapSize; i++)
    {
        std::pair<std::string, std::string> pair;
        //first
        result = result && CopyFromBuffer(iBuffer, pos, sizeof(size), &size);
        if (!result)
        {
            return false;
        }
        
        if(size > 0 && (iBuffer.size() - pos + 1 > size))
        {
            pair.first = std::string((char*)(&iBuffer[pos]), size);
            pos += size;
        }

        //second
        result = result && CopyFromBuffer(iBuffer, pos, sizeof(size), &size);
        if (!result)
        {
            return false;
        }

        if (size > 0 && (iBuffer.size() - pos + 1 > size))
        {
            pair.second = std::string((char*)(&iBuffer[pos]), size);
            pos += size;
        }
        iParams.Params[pair.first] = pair.second;
    }

    return result;
}

CInuError CInuSensorImp::UpdateDpeParams(const CDpeFunctionParams& iParams)
{
    string tmpStr;
    SerializeDpeParams(tmpStr, iParams);
    shared_ptr<vector<unsigned char>> data(new vector<unsigned char>(tmpStr.begin(), tmpStr.end()));
    return InvokeServer(CIpcMessage::eSensor, CIpcMessage::eUpdateDpeParams, BASIC_TIMEOUT, data);
}

CIpcMessage::EServiceType CInuSensorImp::GetServiceType() const
{
    return CIpcMessage::eInuSensor; 
}

CInuSensor::ESensorState CInuSensorImp::GetState() const
{ 
    return mSensorState; 
}

CInuError CInuSensorImp::SetSensorRegister(unsigned int iAddress, unsigned int iData, unsigned int size, ESensorName SensorNumber) const
{
    return mSensorStream->SetRegister(iAddress, iData, size, SensorNumber);
}

CInuError CInuSensorImp::GetSensorRegister(unsigned int iAddress, unsigned int& iData, unsigned int size, ESensorName SensorNumber) const
{
    return mSensorStream->GetRegister(iAddress, iData, size, SensorNumber);
}

CInuError CInuSensorImp::SetI2CRegister(const CSensorI2CRegisterParams& iParams) const
{
    return mSensorStream->SetI2CRegister(iParams);
}

CInuError CInuSensorImp::GetI2CRegister(CSensorI2CRegisterParams& ioParams) const
{
    return mSensorStream->GetI2CRegister(ioParams);
}

CInuError CInuSensorImp::LoadSensorRegistersFromFile(const std::string& iFileName, bool iVerify) const
{
    return mSensorStream->LoadRegistersFromFile(iFileName, iVerify);
}

CInuError CInuSensorImp::LoadRegistersFromFile(const std::string& iFileName, bool iVerify) const
{
    return mControllerStream->LoadRegistersFromFile(iFileName, iVerify);
}

CInuError CInuSensorImp::SetSensorControlParams(const CSensorControlParams& iSensorsConrolParams, uint16_t iSensorId) const
{
    return mSensorStream->SetSensorControlParams(iSensorsConrolParams, iSensorId);
}

CInuError CInuSensorImp::GetSensorControlParams(std::map< uint16_t, CSensorControlParams >& oSensorsConrolParams) const
{
    return mSensorStream->GetSensorControlParams(oSensorsConrolParams);
}

CInuError CInuSensorImp::GetSensorControlParams(CSensorControlParams& oSensorsConrolParams, uint16_t iSensorId) const
{
    return mSensorStream->GetSensorControlParams(oSensorsConrolParams, iSensorId);
}

CInuError CInuSensorImp::GetEvCompensation(float& oEvCompensation, uint16_t iSensorId) const
{
    return mSensorStream->GetEvCompensation(oEvCompensation, iSensorId);
}

CInuError CInuSensorImp::SetEvCompensation(float iEvCompensation, uint16_t iSensorId)
{
    return mSensorStream->SetEvCompensation(iEvCompensation, iSensorId);
}

CInuError CInuSensorImp::SetSensorHistogramsROI(const std::vector<CROIParams>& iHistogramsROI, uint16_t iSensorId) const
{
    return mSensorStream->SetSensorHistogramsROI(iHistogramsROI, iSensorId);
}

CInuError CInuSensorImp::SetAlternateProjectorMode(
    bool		iAlternateModeEnable,
    uint32_t	iNumFramesPattern,
    uint32_t	iNumFramesFlood) const
{
    return mSensorStream->SetAlternateProjectorMode(iAlternateModeEnable, iNumFramesPattern, iNumFramesFlood);
}

CInuError CInuSensorImp::GetAlternateProjectorMode(
    bool& oAlternateModeEnable,
    uint32_t& oNumFramesPattern,
    uint32_t& oNumFramesFlood) const
{
    return mSensorStream->GetAlternateProjectorMode(oAlternateModeEnable, oNumFramesPattern, oNumFramesFlood);
}

CInuError CInuSensorImp::CalibrateImu(const std::string& iCsvPath/* = std::string()*/, const std::string& iYmlPath/* = std::string()*/)
{
    return mSensorStream->CalibrateImu(iCsvPath, iYmlPath);
}

CInuError CInuSensorImp::GetAutoExposureParams(CAutoExposureParams& oAutoExposureParams, uint16_t iSensorId, EProjectors iProjectorType/* = ePatterns*/) const
{
    return mSensorStream->GetAutoExposureParams(oAutoExposureParams, iSensorId, iProjectorType);
}

CInuError CInuSensorImp::SetAutoExposureParams(const CAutoExposureParams& iAutoExposureParams, uint16_t iSensorId, EProjectors iProjectorType/* = ePatterns*/)
{
    return mSensorStream->SetAutoExposureParams(iAutoExposureParams, iSensorId, iProjectorType);
}

CInuError CInuSensorImp::SetSensorPhaseRegister(unsigned int iAddress, unsigned int iData, EPhaseNumber iPhase, unsigned int iSize, ESensorName iSensorNumber) const
{
    return mSensorStream->SetSensorPhaseRegister(iAddress, iData, iPhase, iSize, iSensorNumber);
}

CInuError CInuSensorImp::StartNode(const std::string& iNodeName, bool iRecursive/* = false*/)
{
    return mSensorStream->StartNode(iNodeName, iRecursive);
}

CInuError CInuSensorImp::StopNode(const std::string& iNodeName, bool iRecursive/* = false*/)
{
    return mSensorStream->StopNode(iNodeName, iRecursive);
}

CInuError CInuSensorImp::StartComplex()
{
    return mSensorStream->StartComplex();
}

//////////////////////////////////////////////////////////////////////////
//Controller interface

CInuError CInuSensorImp::SetRegister(unsigned int iAddress, unsigned int iData) const
{
    return mControllerStream->SetRegister(iAddress, iData);
}

CInuError CInuSensorImp::SetPhaseRegister(unsigned int iAddress, unsigned int iData, EPhaseNumber iPhase) const
{
    return mControllerStream->SetPhaseRegister(iAddress, iData, iPhase);
}

CInuError CInuSensorImp::GetRegister(unsigned int iAddress, unsigned int& iData) const
{
    return mControllerStream->GetRegister(iAddress, iData);
}

CInuError CInuSensorImp::LoadControlRegistersFromFile(const std::string& iFileName, bool iVerify) const
{
    return mControllerStream->LoadRegistersFromFile(iFileName, iVerify);
}

CInuError CInuSensorImp::GetVersion(std::map<CEntityVersion::EEntitiesID, CEntityVersion>& version)
{
    return mControllerStream->GetTargetVersion(version);
}

CInuError CInuSensorImp::ReloadConfiguration(bool iClient, bool iServer)
{
    return mControllerStream->ReloadConfiguration(iClient, iServer);
}

CInuError CInuSensorImp::LoadRegistersConfigurationFile(std::string iFileName) const
{
    return mSensorStream->LoadRegistersConfigurationFile(iFileName);
}

CInuError CInuSensorImp::EnableODPCalibrationMode(bool iEnabled) const
{
    return eOK;
}

CInuError CInuSensorImp::ShowStatistics()
{
    return mControllerStream->ShowStatistics();
}

CInuError CInuSensorImp::FlashCalibration(const std::string& iCalibrationFolder, const std::string& iCode, uint32_t iFlashWaitTime/* = FLASH_WAIT_TIME*/) const
{
    return mControllerStream->FlashCalibration(iCalibrationFolder, iCode, iFlashWaitTime);
}

CInuError CInuSensorImp::EraseCalibration(const std::string& iCode) const
{
    return mControllerStream->EraseCalibration(iCode);
}

CInuError CInuSensorImp::GetCalibrationData(
    CCalibrationData& oOpticalData, uint32_t iChannelID/* = DEFAULT_CHANNEL_ID*/,
    int iTemperature/* = std::numeric_limits<int>::max()*/
) const
{
    return mSensorStream->GetCalibrationData(oOpticalData, iChannelID, iTemperature);
}

CInuError CInuSensorImp::GetCalibrationData(std::string& ioCalibrationDirName) const
{
    return mSensorStream->GetCalibrationData(ioCalibrationDirName);
}

uint32_t CInuSensorImp::GetFPS() const 
{
    return mFPS; 
}

CInuError CInuSensorImp::LoadCnnNetworks(const CCnnLoadParams& iLoadParams)
{
    return mSensorStream->LoadCnnNetworks(iLoadParams);
}

CInuError CInuSensorImp::ReleaseCnnNetworks(void)
{
    return mSensorStream->ReleaseCnnNetworks();
}

CInuError CInuSensorImp::StartFDK(const std::string& iFDKName) const
{
    CInuError ret = mSensorStream->StartFDK(iFDKName);
    return ret;
}

CInuError CInuSensorImp::StopFDK(const std::string& iFDKName) const
{
    CInuError ret = mSensorStream->StopFDK(iFDKName);
    return ret;
}

CInuError CInuSensorImp::ControlFDK(const unsigned char* iControlCommandBuffer, uint32_t iControlCommandBufferLen, const std::string& iFdkNodeName) const
{
    CInuError ret = mSensorStream->ControlFDK(iControlCommandBuffer, iControlCommandBufferLen, iFdkNodeName);
    return ret;
}

CInuError CInuSensorImp::SetChannelDimensions(uint32_t iChannelID, const CChannelDimensions& iChannelDimensions) const
{
    CInuError ret = mSensorStream->SetChannelDimensions(iChannelID, iChannelDimensions);
    return ret;
}

CInuError CInuSensorImp::GetDeviceTime(uint64_t& oTime) const
{
    return mSensorStream->GetDeviceTime(oTime);
}

CInuError CInuSensorImp::SetChannelCropping(uint32_t iChannelId, const CCropParams& iCropParams) const
{
    return mSensorStream->SetChannelCropping(iChannelId, iCropParams);
}
CInuError CInuSensorImp::SetInjectResolution(const std::string& iStreamerName, const CChannelSize& iChannelSize)
{
    return mSensorStream->SetInjectResolution(iStreamerName, iChannelSize);
}

CInuError CInuSensorImp::ConfigurePWM(uint32_t iPwmId, uint32_t iTriggersPerSecond, uint32_t iTriggerLengthUs)
{
    return mSensorStream->ConfigurePWM(iPwmId, iTriggersPerSecond, iTriggerLengthUs);
}

CInuError CInuSensorImp::StartPWM(uint32_t iPwmId)
{
    return mSensorStream->StartPWM(iPwmId);
}

CInuError CInuSensorImp::StopPWM(uint32_t iPwmId)
{
    return mSensorStream->StopPWM(iPwmId);
}

CInuError CInuSensorImp::ReadEeprom(std::vector<uint8_t>& oEepromData, uint32_t iSensorId)
{
    return mSensorStream->ReadEeprom(oEepromData, iSensorId);
}

CInuError CInuSensorImp::WriteEeprom(const std::vector<uint8_t>& iEepromData, uint32_t iSensorId)
{
    return mSensorStream->WriteEeprom(iEepromData, iSensorId);
}

CInuError CInuSensorImp::BindNodes(const std::string& iInputNodeName, const std::string& iOutputNodeName)
{
    return mSensorStream->BindNodes(iInputNodeName, iOutputNodeName);
}

CInuError CInuSensorImp::SetVisionProcParams(const CInuVisionProcParameterList& iProcParameterList, const std::string& iNodeName) const
{
    return mSensorStream->SetVisionProcParams(iProcParameterList, iNodeName);
}

CInuError CInuSensorImp::RegisterSuperFrame(
    CallbackSupperFrameFunction iCallback,
    const std::vector<std::shared_ptr<CBaseStream>>& iStreams,
    const CFramesSyncStrategy& iStrategy,
    uint32_t iTimeout/* = CBaseStream::FPS_BASED_TIMEOUT*/
)
{
    return mSuperFrameBuilder.RegisterSuperFrame(iCallback, iStreams, iStrategy, iTimeout);
}

CInuError CInuSensorImp::GetSupperFrame(
    std::shared_ptr<CSuperFrame>& oSupperFrame,
    const std::vector<std::shared_ptr<CBaseStream>>& iStreams,
    uint32_t iTimeout/* = CBaseStream::FPS_BASED_TIMEOUT*/
)
{
    return mSuperFrameBuilder.GetSupperFrame(oSupperFrame, iStreams, iTimeout);
}
