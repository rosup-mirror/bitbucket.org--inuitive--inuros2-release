#include "General/BaseStreamImp.h"

#include "Logger.h"
#include "Sensor/InuSensorImp.h"
#include "SerializableImpl.h"

using namespace InuDev;
using namespace std;

//have a real-time event buffer of 1, for no latency
#define EVENT_BUFFER_LIMIT  1

#ifdef _DEBUG
unsigned int InuDev::CBaseStreamImp::BASIC_TIMEOUT = 10000;
#else
unsigned int InuDev::CBaseStreamImp::BASIC_TIMEOUT = 1000;
#endif
unsigned int InuDev::CBaseStreamImp::LONG_TIMEOUT = 20 * InuDev::CBaseStreamImp::BASIC_TIMEOUT;

const string InuDev::CBaseStreamImp::SM_NAME_PREFIX("SM_NAME");


//////////////////////////////////////////////////////////////////////
//                      CLASS IMPLEMENTATION                        //
//////////////////////////////////////////////////////////////////////

CBaseStreamImp::CBaseStreamImp(weak_ptr<CInuSensorImp> iSensor, CIpcMessage::ChannelIDType iChannelID) :
    mAcquisitionThread((pthread_t)NULL),
    mThreadIsReady(nullptr),
    mStopAcquisitionThread(false),
    mChannelID(iChannelID),
	mServiceChannelID(0),
    mState(eUninitialized),
    mSensor(iSensor),
    mSensorObjectID(0),
    mFrameTimeOut(CBaseStream::FPS_BASED_TIMEOUT),
    mIgnoreTimeout(false),
    mIsStreaming(false),
    mEventBufferSize(EVENT_BUFFER_LIMIT)
{
    mStreamID = CIpcMessage::StreamIDType(this),
    mAcquisitionThreadEvent.reset(InuCommon::COsUtilities::EventCreate(), InuCommon::COsUtilities::EventDestroy);
    shared_ptr<CInuSensorImp> sensorShared = mSensor.lock();
    if (sensorShared != nullptr)
    {
        mSensorObjectID = uint64_t(sensorShared.get());
    }
}

CBaseStreamImp::~CBaseStreamImp()
{
    if (mThreadIsReady != nullptr)
    {
        InuCommon::COsUtilities::EventDestroy(mThreadIsReady);
        mThreadIsReady = nullptr;
    }
}

bool CBaseStreamImp::IsTerminalError( CInuError res ) const
{
    bool isTerminal = false;
    if ((EErrorCode)res == eServiceFailure || (int)res == eServiceFailure)
    {
        isTerminal = true;
    }
    return isTerminal;
}

//Actual stream acquisition
void CBaseStreamImp::StreamAcquisitionImpl( CBaseStreamImp* iService )
{
    try
    {
        bool stopThread = false;
        CIpcMessage::EServiceType serviceType = CIpcMessage::eNoSink;

        weak_ptr<CBaseStreamImp>  service(iService->shared_from_this());
        weak_ptr<CIpcClient>  ipcClient(iService->mIpcClientHolder);

        uint64_t inuSensorID = 0;

        std::shared_ptr<EventCallBackNode> eventCallBackList;
        {
            shared_ptr<vector<unsigned char>>  data(new vector<unsigned char>(sizeof(EventPumpParams)));

            //Start event pumping
            shared_ptr<CBaseStreamImp> serviceShared=service.lock();
            if (!serviceShared)
            {
                THROW_EXCEPT_STREAMS_ARGS(eGeneralException, "StreamAcquisitionImpl failed to lock stream object");
            }
            inuSensorID = serviceShared->mSensorObjectID;
            // Keep it for log data
            serviceType = serviceShared->GetServiceType();

            std::shared_ptr<CIpcClient> ipcClientShared = ipcClient.lock();
            if (!ipcClientShared)
            {
                THROW_EXCEPT_STREAMS_ARGS(eGeneralException, "StreamAcquisitionImpl failed to lock ipc object");
            }

            EventPumpParams& params = *reinterpret_cast<EventPumpParams*>(data.get()->data());
            params.mEventBufferSize = serviceShared->mEventBufferSize;

            std::shared_ptr<CIpcMessage> temp;


            ipcClientShared->Send(serviceShared->GetServiceType(), CIpcMessage::ePumpEvent, data, serviceShared->mAcquisitionThreadEvent.get(), serviceShared, serviceShared->StreamID(), serviceShared->ChannelID(), inuSensorID, temp);

            ipcClientShared->GetEventListObject(eventCallBackList);
        }

        while (stopThread == false)
        {
            CInuError res = eStatusOK;
            std::list<std::shared_ptr<CIpcMessage>> messageList;
            {
                // This is must be a block in order to give a chance to release the service after the wait for messages
                shared_ptr<CBaseStreamImp> serviceShared=service.lock();
                if (serviceShared == nullptr)
                {
                    LOG_INFO_STREAMS("CBaseStreamImp(" + to_string(serviceType) + ")::StreamsAcquisitionThread - Stopping acquisition due to null object.");
                    break;
                }

                res = serviceShared->GetEventMessages(eventCallBackList, serviceShared->mFrameTimeOut, serviceShared->mAcquisitionThreadEvent, messageList);
                            }

            {
                // This is must be a block in order to give a chance to release the service after the callback invocation
                shared_ptr<CBaseStreamImp> serviceShared = service.lock();
                if (serviceShared == nullptr)
                {
                    break;
                }

                if (res == eTimeoutError)
                {
                    static shared_ptr<vector<unsigned char>> emptyMessage(new vector<unsigned char>());
                    // do not call to callback in case of stream state was change to eUninitialized Exclude eInuSensor
                    if (!serviceShared->mIgnoreTimeout)
                    {
                       res = InvokeCallback(serviceShared, serviceType, emptyMessage, eTimeoutError);
                        if (res != eOK)
                        {
                            break;
                        }
                    }
                }
                else
                {
                    while (!messageList.empty())
                    {
                        // This is must be a block in order to give a chance to release the service after the callback invocation
                        shared_ptr<CBaseStreamImp> serviceShared = service.lock();
                        if (serviceShared == nullptr)
                        {
                            break;
                        }

                        // Invoke callback
                        std::shared_ptr<CIpcMessage> message = messageList.front();
                        messageList.pop_front();
                        {
                            boost::unique_lock<boost::timed_mutex> rLock(serviceShared->mCallBackLock);

                            LOG_INFO_STREAMS("CBaseStreamImp(" + std::to_string(uint64_t(serviceShared->GetServiceType())) + ")::StreamsAcquisitionThread() - Got frame from service, Checking for callback");

                            //need to have a temporary object here , or else GCC will complain in the call for InvokeCallbackMethodSafe
                            decltype(message->GetSharedClientData()) messageSharedDataObject = message->GetSharedClientData();
                            CInuError messageError = message->ErrorCode();

                            res = InvokeCallback(serviceShared, serviceType, messageSharedDataObject, messageError);
                            if (res != eOK)
                            {
                                break;
                            }

                            // If service is disconnected then stop listening
                            if (int(messageError) == eServiceFailure)
                            {
                                serviceShared->ServiceIsDisconnected();
                                LOG_ERROR_STREAMS("CBaseStreamImp(" + to_string(serviceType) + ")::StreamsAcquisitionThread - Service is disconnected, stop listening.");
                                stopThread = true;
                                break;
                            }
                        }
                        message = nullptr;
                    }
                }
            }

            shared_ptr<CBaseStreamImp> serviceShared = service.lock();
            if (stopThread == false)
            {
                stopThread = ((serviceShared == nullptr) || serviceShared->mStopAcquisitionThread);
            }
            if ( (res != eOK) && !stopThread)
            {
                if (!serviceShared->mIgnoreTimeout)
                {
                    stringstream errorStr;
                    errorStr << "CBaseStreamImp(" << to_string(serviceType) << ")::StreamsAcquisitionThread - Get events failed. Error: " << std::hex << int(res);
                    LOG_WARNING_STREAMS(errorStr.str());
                }
                if (serviceShared->IsTerminalError(res))
                {
                    LOG_ERROR_STREAMS("CBaseStreamImp(" + to_string(serviceType) + ")::StreamsAcquisitionThread - Stopping acquisition due to failure.");
                    break;
                }
            }
        }

        //Remove event pumping
        std::shared_ptr<CIpcClient> ipcClientShared = ipcClient.lock();
        if (ipcClientShared)
        {
            ipcClientShared->RemoveEventListObject();
            ipcClientShared->RemoveLastRequest(inuSensorID);
        }
        else
        {
            LOG_WARNING_STREAMS("Undexpected empty IPC, WaitingMessages queue was cleared from current thread messages.");
        }
    }
    catch (exception& error)
    {
        LOG_ERROR_STREAMS(std::string("CBaseStreamImp::StreamsAcquisitionThread - Unexpeced exception: ") + error.what());
    }
}

//Wrap the callback call with __try-__except
bool CBaseStreamImp::SafeStreamsAcquisitionCall(CBaseStreamImp* service)
{
    bool result = true;
#ifdef _WIN32
    __try
#else
    try
#endif
    {
        CBaseStreamImp::StreamAcquisitionImpl(service);
    }
#ifdef _WIN32
    __except (EXCEPTION_EXECUTE_HANDLER)
    {
        result = false;
    }
#else
    catch (std::exception& ex)
    {
        LOG_ERROR("Exception was thrown in thread: " + std::to_string(InuCommon::COsUtilities::ThreadID()) + " error: " + std::string(ex.what()));
        result = false;
    }
    catch (...)
    {
        result = false;
    }
#endif
    return result;
}


ThreadFuncReturnType STD_FUNC_CALL      CBaseStreamImp::StreamsAcquisitionThread(void* iService)
    // Acquisition thread function
{
    CBaseStreamImp* service=(CBaseStreamImp*)iService;
    LOG_INFO_STREAMS("CBaseStreamImp(" + std::to_string((uint64_t)service->GetServiceType()) + ")::StreamsAcquisitionThread() - Starting async frame grabbing callback thread");
    weak_ptr<CBaseStreamImp>  weakService = service->shared_from_this();

    // Caller function can be released now
    InuCommon::COsUtilities::EventSet(service->mThreadIsReady);

    bool res =  SafeStreamsAcquisitionCall(service);
    if (res == false)
    {
        LOG_ERROR_STREAMS(std::string("CBaseStreamImp(" + std::to_string((uint64_t)service->GetServiceType()) + ")::StreamsAcquisitionThread - SSH exception in StreamsAcquisitionCall."));
    }

    // Service may be destructed when the acquistion ends
    shared_ptr<CBaseStreamImp>  shared_service = weakService.lock();
    if (shared_service != nullptr)
    {
        InuCommon::COsUtilities::EventSet(shared_service->mThreadFinishedEvent.get()); //signal end of thread
    }

    return 0;
}


CInuError CBaseStreamImp::GetEventMessages(std::shared_ptr<EventCallBackNode> iEventListObject,
    unsigned int iTimeout ,
    std::shared_ptr<void> iEvent,
    std::list<std::shared_ptr<CIpcMessage>>& messageList)
{
    CInuError ret=eStatusOK;
    if (IsServiceDisconnected())
    {
        unsigned int timeout = ((iTimeout ==  CBaseStream::FPS_BASED_TIMEOUT) || (iTimeout == INFINITE_TIMEOUT) ? BASIC_TIMEOUT : iTimeout);
        InuCommon::COsUtilities::EventWait(iEvent.get(), timeout);
        return eServiceFailure;
    }
    try
    {
#if (defined(_MSC_VER) && (_MSC_VER <1900)) //Visual studio version before MSVC++ 14.0
        LOG_INFO_STREAMS("CBaseStreamImp::GetEventMessages - Sending a  message to the service" + std::to_string(GetServiceType()));
#else
        LOG_INFO_STREAMS("CBaseStreamImp::GetEventMessages - Sending a  message to the service" + CIpcMessage::ServiceName(GetServiceType()));
#endif

        mIpcClientHolder->GetEventMessages(iEventListObject, messageList);

        if (messageList.empty())
        {
            {
                //Add event to active list
                InuCommon::WriteLock wLock(mEventsLock);
                mActiveEvents.push_back(iEvent);
            }

            // Polling
            unsigned int timeout=iTimeout;
            if (iTimeout ==  CBaseStream::FPS_BASED_TIMEOUT)
            {
                if (mFrameTimeOut !=  CBaseStream::FPS_BASED_TIMEOUT)
                {
                    // Getting here if timeout was overwritten by calling to SetFrameTimeout
                    timeout = mFrameTimeOut;
                }
                else
                {
                    shared_ptr<CInuSensorImp> tmp = mSensor.lock();
                    if (tmp != nullptr && (tmp->GetFPS() > 0) && (tmp->GetFPS() != CChannelControlParams::USE_DEFAULT_FPS) )
                    {
                        // double of current FPS (because FPS is not stable)
                        timeout = (unsigned int)(1000.0f / tmp->GetFPS() * 3.0f + 0.5f);
                    }
                    else
                    {
                        // That's code is temporary, until InuStreams will be able to get parameters from InuService
                        timeout = BASIC_TIMEOUT;
                    }
                    // const_cast<unsigned int&>(mFrameTimeOut) = timeout;
                }
            }

            InuCommon::COsUtilities::EWaitResults waitRes =InuCommon::COsUtilities::EventWait(iEvent.get(), timeout);
            //Remove event from active list
            {
                InuCommon::WriteLock wLock(mEventsLock);
                mActiveEvents.remove(iEvent);
            }

            if (waitRes != InuCommon::COsUtilities::eEvent) {

                if (waitRes == InuCommon::COsUtilities::eCancel)
                {
                    ret = eRequestCanceled;
                }
                else
                {
                    ret = eTimeoutError;
                }
            }
            else
            {
                // Get Response

                LOG_INFO_STREAMS("CBaseStreamImp(" + std::to_string(uint64_t(GetServiceType())) + ")::GetEventMessages() - Parsing response");

                mIpcClientHolder->GetEventMessages(iEventListObject, messageList);
            }

        }
    }
    catch (CInuException& error)
    {
        unsigned int timeout = ((iTimeout == CBaseStream::FPS_BASED_TIMEOUT) || (iTimeout == INFINITE_TIMEOUT) ? BASIC_TIMEOUT : iTimeout);
        InuCommon::COsUtilities::EventWait(iEvent.get(), timeout);
        ret = error.ErrorCode();
    }
    catch (exception& error)
    {
        LOG_ERROR_STREAMS(std::string("CBaseStreamImp(" + std::to_string(uint64_t(GetServiceType())) + ")::GetEventMessages - Unexpeced exception: ") + error.what());
        ret = eGeneralException;
        unsigned int timeout = ((iTimeout == CBaseStream::FPS_BASED_TIMEOUT) || (iTimeout == INFINITE_TIMEOUT) ? BASIC_TIMEOUT : iTimeout);
        InuCommon::COsUtilities::EventWait(iEvent.get(), timeout);
    }
    return ret;
}

CInuError CBaseStreamImp::InvokeServer(CIpcMessage::EServiceType iService, CIpcMessage::EOperationType iOperation,
    unsigned int iTimeout ,shared_ptr<vector<unsigned char>>& ioData, std::shared_ptr<void> iEvent) const
{
    CInuError ret=eGeneralException;

    if (IsServiceDisconnected())
    {
        return eServiceFailure;
    }

    try
    {
#if (defined(_MSC_VER) && (_MSC_VER <1900)) //Visual studio version before MSVC++ 14.0
        LOG_DEBUG_STREAMS(string("CBaseStreamImp(" + std::to_string(uint64_t(GetServiceType())) + ")::InvokeServer() - Sending a  message to the services: ") + " " + std::to_string(iService) + " " + std::to_string(iOperation));
#else
        LOG_DEBUG_STREAMS(string("CBaseStreamImp(" + std::to_string(uint64_t(GetServiceType())) + ")::InvokeServer() - Sending a  message to the services: ") + " " + CIpcMessage::ServiceName(iService) + " " + CIpcMessage::OperationName(iOperation));
#endif

       // Send message and wait on event for response, couple the message with an event
        if (!iEvent)
        {
            iEvent.reset(InuCommon::COsUtilities::EventCreate(), InuCommon::COsUtilities::EventDestroy);
        }

        {
            //Add event to active list
            InuCommon::WriteLock wLock(mEventsLock);
            mActiveEvents.push_back(iEvent);
        }
        std::shared_ptr<CIpcMessage> sentMessage;

        bool bSent = false;
        try
        {
            bSent = mIpcClientHolder->Send(iService, iOperation, ioData, iEvent.get(), std::weak_ptr<IReleaseShareMemeory>(), mStreamID, mChannelID, mSensorObjectID, sentMessage);
        }
        catch (exception& error)
        {
            LOG_ERROR_STREAMS("CBaseStreamImp(" + std::to_string(uint64_t(GetServiceType())) + ")::InvokeServer - Unexpeced exception: " + error.what() + " assuming that InuService isn't running. ");
        }
        catch (...)
        {
            LOG_ERROR_STREAMS("CBaseStreamImp(" + std::to_string(uint64_t(GetServiceType())) + ")::InvokeServer - exception while trying to send, assuming that InuService isn't running. ");
        }

        if(!bSent)
        {
            mIpcClientHolder->RemoveLastRequest(mSensorObjectID);
            if(!mIpcClientHolder->IsListening())
            {
                 InuCommon::CLogger::Write("IPC Client is not Listening.", InuCommon::CLogger::eWarning, INUSTREAMS_LOG_PREFIX);
                 return eIPCException;
            }
            else
            {
                RETURN_EXCEPT_STREAMS_ARGS(eIPCException,"CBaseStreamImp(" + std::to_string(uint64_t(GetServiceType())) + ")::InvokeServer() - Failed to send request through IPC");
            }

        }

        // Polling
        unsigned int timeout=iTimeout;
        if (iTimeout ==  CBaseStream::FPS_BASED_TIMEOUT)
        {
            if (mFrameTimeOut !=  CBaseStream::FPS_BASED_TIMEOUT)
            {
                // Getting here if timeout was overwritten by calling to SetFrameTimeout
                timeout = mFrameTimeOut;
            }
            else
            {
                shared_ptr<CInuSensorImp> tmp = mSensor.lock();
                if (tmp != nullptr && (tmp->GetFPS() > 0) && (tmp->GetFPS() != CChannelControlParams::USE_DEFAULT_FPS))
                {
                    // double of current FPS (because FPS is not stable)
                    timeout = (unsigned int)(1000.0f / tmp->GetFPS() * 3.0f + 0.5f);
                }
                else
                {
                    // That's code is temporary, until InuStreams will be able to get parameters from InuService
                    timeout = BASIC_TIMEOUT;
                }
                const_cast<unsigned int&>(mFrameTimeOut) = timeout;
            }
        }
        InuCommon::COsUtilities::EWaitResults waitRes =InuCommon::COsUtilities::EventWait(iEvent.get(), timeout);

        //Remove event from active list
        {
            InuCommon::WriteLock wLock(mEventsLock);
            mActiveEvents.remove(iEvent);
        }

        if (waitRes != InuCommon::COsUtilities::eEvent) {
            // Although data is ignored, this command should be invoked here in order to clear the messages queue
            if (!mIpcClientHolder->RemoveLastRequest(mSensorObjectID))
            {
                InuCommon::CLogger::Write("CBaseStreamImp(" + std::to_string(uint64_t(GetServiceType())) + ")::InvokeServer() - RemoveLastRequest didn't find a message to remove", InuCommon::CLogger::eError, INUSTREAMS_LOG_PREFIX);
            }
            if (waitRes == InuCommon::COsUtilities::eCancel)
            {
                ret = eRequestCanceled;
            }
            else
            {
                ret = eTimeoutError;
            }
        }
        else {
            // Get Response

            LOG_INFO_STREAMS("CBaseStreamImp(" + std::to_string(uint64_t(GetServiceType())) + ")::InvokeServer() - Parsing response");
            ioData = sentMessage->GetSharedClientData();
            ret = sentMessage->ErrorCode();
            sentMessage = nullptr;

            if ( ret != eOK) {
                if (int(ret) == eUSBDisconnect || (int(ret) == eServiceFailure) || (int(ret) == eModuleNotReady))
                {
                    mState = eSensorDisconnected;
                }
                std::stringstream str;
                str << "Error in server: 0x" << std::hex << int(ret) << " " << string(ret);
                InuCommon::CLogger::Write(str.str(), InuCommon::CLogger::eError, INUSTREAMS_LOG_PREFIX);
            }

            if (iOperation == CIpcMessage::ePumpStream)
            {
                LOG_INFO_STREAMS("CBaseStreamImp(" + std::to_string(uint64_t(GetServiceType())) + ")::InvokeServer() - Frame recieved from a pump request response");
            }

        }
    }
    catch (CInuException& error)
    {
        ret = error.ErrorCode();
    }
    catch (exception& error)
    {
        LOG_ERROR_STREAMS(std::string("CBaseStreamImp(" + std::to_string(uint64_t(GetServiceType())) + ")::InvokeServer - Unexpeced exception: ") + error.what());
    }
    return ret;
}

CInuError CBaseStreamImp::BaseInit()
{
    shared_ptr<vector<unsigned char>> data;
    return BaseInit(data);
}

CInuError CBaseStreamImp::BaseInit(shared_ptr<vector<unsigned char>>& iData)
{
    CInuError ret = eStatusOK;
    std::lock_guard<std::recursive_mutex> wLock(mStateLock);

    shared_ptr<CInuSensorImp>  lockedSensor = mSensor.lock();
    if (!InitStreamBeforeStartSensorAllowded() &&  (lockedSensor == nullptr || lockedSensor->GetState() != CInuSensor::eStarted))
    {
        return eModuleNotStarted;
    }

    if (IsServiceDisconnected())
    {
        return eServiceFailure;
    }

    if (IsUsbDisconnected())
    {
        return eUSBDisconnect;
    }

    // If state is not  eUninitialized and not Disconnected then there is nothing to do (stream is already initialized)
    if (mState != eStarted)
    {
        ret = InvokeServer(GetServiceType(), CIpcMessage::eInit, LONG_TIMEOUT, iData);
        if (ret == eOK)
        {
            mState = eInitialized;
            mIsStreaming = false;
            if (DeserializeChannelID(*iData, mStrChannelID))
            {
                if (mStrChannelID.find_first_not_of("0123456789") == std::string::npos)
                {
                    mServiceChannelID = std::stoul(mStrChannelID);
                }
            }
        }
    }

    return ret;
}

CInuError CBaseStreamImp::BaseStart()
{
    shared_ptr<vector<unsigned char>> data;
    CInuError tmp = BaseStart(data);
    if (tmp == eOK)
    {
        mStartCounter++;
    }
    return tmp;
}

CInuError CBaseStreamImp::BaseStart(shared_ptr<vector<unsigned char>>& iData)
{
    std::lock_guard<std::recursive_mutex> wLock(mStateLock);
    CInuError ret(eStatusOK);
    if (IsServiceDisconnected())
    {
        return eServiceFailure;
    }

    if (IsUsbDisconnected())
    {
        return eUSBDisconnect;
    }

    if (mState == eInitialized)
    {
        ret = InvokeServer(GetServiceType(), CIpcMessage::eStart, LONG_TIMEOUT, iData);
        if (ret == eOK)
        {
            if (iData->size() > SM_NAME_PREFIX.size() && mIpcClientHolder && mIpcClientHolder->SerializationType()  == eSharedMemory)
            {
                char* dataPtr = reinterpret_cast<char*>(iData->data());
                string  tmp;
                tmp.resize(SM_NAME_PREFIX.size());
                InuCommon::COsUtilities::memcpy(&tmp[0], SM_NAME_PREFIX.size(), dataPtr, SM_NAME_PREFIX.size());
                dataPtr += SM_NAME_PREFIX.size();
                if (tmp == SM_NAME_PREFIX)
                {
                    // Read the share memory name
                    uint32_t nameSize;
                    InuCommon::COsUtilities::memcpy((char*)&nameSize, sizeof(nameSize), dataPtr, sizeof(uint32_t));
                    dataPtr += sizeof(uint32_t);
                    std::string poolName(dataPtr, nameSize);
                    if (!mMemoryMappedArea || (mMemoryMappedArea->mContainer.mName != poolName))
                    {
                        // In case of memory pool reallocation on service side
                        mMemoryMappedArea = CMemoryMapPool::Instance()->Get(poolName, true);
                    }
                }
            }
            StartStreamAcquisition();
            mState = eStarted;
        }
        else
        {
            if ((int)ret == eUSBDisconnect)
            {
                mState = eSensorDisconnected;
                return ret;
            }
        }
    }
    else if (mState != eStarted)
    {
        // Need to initialize first
        ret = eStreamWrongState;
    }
    if (mState == eSensorDisconnected)
    {
        ret = eUSBDisconnect;
    }

    // after the state is started, check if there's a function pointer to start service streaming
    if (mFCallback)
    {
        StartServiceAcquisition();
    }

    return ret;
}

CInuError CBaseStreamImp::BaseStop(shared_ptr<vector<unsigned char>> iData)
{
    CInuError ret = eStatusOK;
    std::lock_guard<std::recursive_mutex> wLock(mStateLock);

    // If state is not  eStarted then there is nothing to do (stream is already stopped)
    // Also stop acquisition thread if sensor is disconnected
    if (mState == eStarted || mState == eSensorDisconnected)
    {
        // Stop streaming
        ret = UnSetCallback();
        if (int(ret) == eServiceFailure)
        {
            return ret;
        }

        // Clear the memory mapped area so no received frame will call it, 
        // should be called after stopping the streaming, otherwise the shared memory might be free while the callback is running
        mMemoryMappedArea = nullptr;

        if (int(ret) == eServiceFailure || int(ret) == eIPCException)
        {
            // Connection with InuService is lost. InuService stops the appropriate services when connection is lost
            mState = eUninitialized;
        }
        else
        {
            // Stop the service
            ret = InvokeServer(GetServiceType(), CIpcMessage::eStop, LONG_TIMEOUT, iData);
            if (int(ret) == eServiceFailure)
            {
                return ret;
            }

            if (int(ret) == eServiceFailure || int(ret) == eIPCException)
            {
                // Connection with InuService is lost. InuService stops the appropriate services when connection is lost
                mState = eUninitialized;
            }
            else if (ret == eOK)
            {
                mState = eInitialized;
            }
        }

        InuCommon::COsUtilities::sleep(5); // Let any new request of GetFrame (before state was changed to start waiting)
        InuCommon::ReadLock rLock(mEventsLock);
        FOR_EACH (auto& eventPtr , mActiveEvents)
        {
            InuCommon::COsUtilities::EventCancel(eventPtr.get());
        }
    }

    if (IsUsbDisconnected())
    {
        ret = eUSBDisconnect;
    }

    return ret;
}

CInuError InuDev::CBaseStreamImp::BaseTerminate(shared_ptr<vector<unsigned char>> iData)
{
    CInuError ret = eStatusOK;

    try
    {
        // At first try to stop the stream
        ret = BaseStop();

        // eFailedToCloseStream is received when the callback for the client application is stuck (wrong code of the client application)
        if ((ret == eOK) || (int(ret) == eFailedToCloseStream))
        {
            std::lock_guard<std::recursive_mutex> wLock(mStateLock);
            if (mState == eInitialized)
            {
                CInuError retTermiante = InvokeServer(GetServiceType(), CIpcMessage::eFinalize, LONG_TIMEOUT, iData);
                if (retTermiante == eOK || int(retTermiante) == eServiceFailure || int(retTermiante) == eIPCException || int(retTermiante) == eServiceFailure)
                {
                    // If connection with InuService is lost InuService stops the appropriate services
                    //mState = eUninitialized;
                }
                if (ret == eOK)
                {
                    ret = retTermiante;
                }
            }
        }
    }
    catch (...)
    {
        LOG_ERROR_STREAMS("Exception while trying to terminate stream " + to_string(mStreamID));
    }

    // In any case the stream is now uninitialized.
    mState = eUninitialized;

    return ret;
}

//overload to keep the current timeout
void InuDev::CBaseStreamImp::StartStreamAcquisition()
{
    StartStreamAcquisition(mFrameTimeOut);
}

CInuError InuDev::CBaseStreamImp::StartServiceAcquisition()
{
    CInuError ret = eStatusOK;
    if (mState == eStarted && !mIsStreaming)
    {
        shared_ptr<vector<unsigned char>>  data(new vector<unsigned char>());
        ret = InvokeServer(GetServiceType(), CIpcMessage::eStartStreaming, LONG_TIMEOUT, data);
        if( ret == eOK )
        {
            mIsStreaming = true;
        }
    }
    return ret;
}

CInuError InuDev::CBaseStreamImp::StartStreamAcquisition(unsigned int iTimeout)
{
    CInuError retCode = StartServiceAcquisition(); //start the acquisition in the service
    if ((retCode == eOK) && !mAcquisitionThread && mFCallback)
    {
        mStopAcquisitionThread = false;
        mFrameTimeOut = iTimeout;
        mThreadFinishedEvent.reset(InuCommon::COsUtilities::EventCreate(), InuCommon::COsUtilities::EventDestroy);
        if (mThreadIsReady != nullptr)
        {
            InuCommon::COsUtilities::EventDestroy(mThreadIsReady);
        }
        mThreadIsReady = InuCommon::COsUtilities::EventCreate();
        mAcquisitionThread = InuCommon::COsUtilities::CreateThread(CBaseStreamImp::StreamsAcquisitionThread, (void*)this);
        InuCommon::COsUtilities::EventWait(mThreadIsReady);
    }
    return retCode;
};

CInuError InuDev::CBaseStreamImp::StopStreamsAcquisitionThread()
{
    CInuError retCode = eStatusOK;

    mStopAcquisitionThread = true;

    //signal cancellation on the acquisition thread event object
   InuCommon::COsUtilities::EventCancel(mAcquisitionThreadEvent.get());

    if (mAcquisitionThread && !InuCommon::COsUtilities::ThreadsAreEqual(mAcquisitionThread))
    {
        if (!InuCommon::COsUtilities::WaitForEventOrThreadTermination(mAcquisitionThread, mThreadFinishedEvent.get()))
        {
            LOG_ERROR_STREAMS("StopStreamsAcquisitionThread: Failed to release acquisition thread");
            retCode = eFailedToCloseStream;
        }
        mAcquisitionThread = (pthread_t)NULL;
    }
    mThreadFinishedEvent = nullptr;
    CInuError tmp = StopServiceAcquisition();
    if (retCode == eOK)
    {
        retCode = tmp;
    }

    return retCode;
}

CInuError InuDev::CBaseStreamImp::StopServiceAcquisition()
{
    CInuError ret = eStatusOK;
    if (mIsStreaming)
    {
        shared_ptr<vector<unsigned char>>  data(new vector<unsigned char>());
        ret = InvokeServer(GetServiceType(), CIpcMessage::eStopStreaming, LONG_TIMEOUT, data);
        mIsStreaming = false;
    }
    return ret;
}

bool InuDev::CBaseStreamImp::IsServiceDisconnected() const
{
    shared_ptr<CInuSensorImp>  lockedSensor = mSensor.lock();
    if (lockedSensor != nullptr)
    {
        return (lockedSensor->GetConnectionState() == eServiceDisconnected);
    }

    const CInuSensorImp* sensorStream = dynamic_cast<const CInuSensorImp*>(this);
    if (sensorStream != nullptr)
    {
        return (sensorStream->GetConnectionState() == eServiceDisconnected);
    }

    LOG_WARNING_STREAMS("Unknown connection state: CInuSensor object can't be accessed");
    return false;
}


bool InuDev::CBaseStreamImp::IsUsbDisconnected() const
{
    shared_ptr<CInuSensorImp>  lockedSensor = mSensor.lock();
    if (lockedSensor != nullptr)
    {
        return ((lockedSensor->GetConnectionState() == eDisconnected) || (lockedSensor->GetConnectionState() == eServiceDisconnected));
    }

    const CInuSensorImp* sensorStream = dynamic_cast<const CInuSensorImp*>(this);
    if (sensorStream != nullptr)
    {
        return ((sensorStream->GetConnectionState() == eDisconnected) || (sensorStream->GetConnectionState() == eServiceDisconnected));
    }

    LOG_WARNING_STREAMS("Unknown connection state: CInuSensor object can't be accessed");
    return false;
}



void InuDev::CBaseStreamImp::ServiceIsDisconnected()
{
    shared_ptr<CInuSensorImp>  lockedSensor = mSensor.lock();
    if (lockedSensor != nullptr)
    {
        lockedSensor->ServiceIsDisconnected();
    }
    else
    {
        CInuSensorImp* sensorStream = dynamic_cast< CInuSensorImp*>(this);
        if (sensorStream != nullptr)
        {
            sensorStream->ServiceIsDisconnected();
        }
    }
}

InuDev::ESerializationType InuDev::CBaseStreamImp::SerializationType() const
{
    return mIpcClientHolder->SerializationType();
}

CBaseFrameImp* InuDev::CBaseStreamImp::Deserialize( const std::vector<InuDev::byte>& iBuffer )
{
    CSerializationParams params(mMemoryMappedArea);
    params.mCopyLocal = false;// remove copy
    CBaseFrameImp* newFrame = CreateFrame();
    newFrame->Deserialize(iBuffer, params);
    return newFrame;
}

InuDev::CInuError InuDev::CBaseStreamImp::SetEventBufferSize( uint32_t iBufferSize )
{
    if (iBufferSize == 0)
    {
        return eGeneralException;
    }
    mEventBufferSize = iBufferSize;
    if (mIpcClientHolder != nullptr)
    {
        mIpcClientHolder->SetEventBufferSize(this->StreamID(), iBufferSize);
    }
    else
    {
        return eIPCException;
    }
    return eStatusOK;
}

CInuError CBaseStreamImp::InvokeCallback(shared_ptr<CBaseStreamImp> iServiceShared, CIpcMessage::EServiceType iServiceType, shared_ptr<vector<unsigned char>> iMessage, CInuError iMessageResult)
{
    if (((iServiceShared->mFCallback != nullptr) && (iServiceShared->mState != eUninitialized)) || (iServiceShared->GetServiceType() == CIpcMessage::EServiceType::eInuSensor))
    {
        LOG_INFO_STREAMS("CBaseStreamImp(" + to_string(iServiceType) + ")::StreamsAcquisitionThread() - Got frame from service, sending to call back");

        // Before invoking the service make sure that there is a client that is waiting for this message
        // There were cases where disconnection message callback was sent after the calling object in OnHostRunner was deleted
        if (iServiceShared.use_count() > 1)
        {
            bool calledOK = iServiceShared->InvokeCallbackMethodSafe(iServiceShared->mFCallback, iServiceShared, iMessage, iMessageResult);
            if (!calledOK)
            {
                LOG_ERROR_STREAMS("CBaseStreamImp(" + to_string(iServiceType) + ")::StreamsAcquisitionThread - SEH exception when calling user callback function.  A callback might have been called on system closing without disposing the object correctly.");
                return eServiceFailure;
            }
        }
    }
    return eOK;
}

void CBaseStreamImp::InvokeCallbackMethod(std::function<void(std::shared_ptr<CBaseStreamImp>, std::shared_ptr<const CBaseFrame>, CInuError)>& icallBack, shared_ptr<CBaseStreamImp>& serviceShared, shared_ptr<vector<unsigned char>>& data, CInuError& res)
{
    std::shared_ptr<CBaseFrame> baseFrameSharePtr;
    {
        CBaseFrameImp*  actualFrameSharePtr = serviceShared->Deserialize(*data);
        baseFrameSharePtr = std::shared_ptr<CBaseFrame>(&actualFrameSharePtr->GetFrame(), CBaseFrameImp::CBaseFramedeleter(shared_from_this()));
        if ( (res == eOK) && ((baseFrameSharePtr == nullptr) || !baseFrameSharePtr->Valid))
        {
            res = eInvalidFrame;
        }
    }

    if (!mStopAcquisitionThread)
    {
        // Don't call the callback in a middle of stop sequence.
        // This check is nice to have and not must and it reduces the chance of invoking callback in the middle of the stop sequence
        (icallBack)(serviceShared, baseFrameSharePtr, res);

    }
}

//safely call the user's callback function
bool CBaseStreamImp::InvokeCallbackMethodSafe(std::function<void(std::shared_ptr<CBaseStreamImp>, std::shared_ptr<const CBaseFrame>, CInuError)>& icallBack, shared_ptr<CBaseStreamImp>& serviceShared, shared_ptr<vector<unsigned char>>& data, CInuError& res)
{
    bool result = true;
#ifdef _WIN32
    __try 
#else
    try
#endif
    {
        InvokeCallbackMethod(icallBack, serviceShared, data, res);
    }
#ifdef _WIN32
    __except (EXCEPTION_EXECUTE_HANDLER)
    {
        result = false;
    }
#else
    catch (std::exception& ex)
    {
        LOG_ERROR("Exception was thrown in callback function,  error: " + std::string(ex.what()));
        result = false;
    }
    catch (...)
    {
        result = false;
    }
#endif
    return result;
}

CInuError CBaseStreamImp::UnSetCallback()
{
    CInuError retCode = StopStreamsAcquisitionThread();

    if (retCode == eOK)
    {
        boost::unique_lock<boost::timed_mutex> lock(mCallBackLock, boost::defer_lock);
        if (!lock.try_lock_for(boost::chrono::milliseconds(InuCommon::COsUtilities::DEADLOCK_TIMEOUT)))
        {
            LOG_ERROR_STREAMS(CIpcMessage::ServiceName(GetServiceType()) + " Callback is stuck, can't release object");
            retCode = eFailedToUnregister;
        }
        mFCallback = nullptr;
    }

    CInuError tmp = StopServiceAcquisition();
    if (retCode == eOK)
    {
        retCode = tmp;
    }

    return retCode;
}

void CBaseStreamImp::SerializeCroppingROI(std::vector<InuDev::byte>& oBuffer, uint32_t iStartX, uint32_t iStartY, CCropParams::ECropType iCropType)
{
    oBuffer.resize(sizeof(uint32_t) * 3);

    char* place = COPY_TO_PLACE(iStartX, &oBuffer[0]);
    place = COPY_TO_PLACE(iStartY, place);
    uint32_t tmp(iCropType);
    place = COPY_TO_PLACE(tmp, place);
}

bool CBaseStreamImp::DeserializeCroppingROI(uint32_t iVersion, const std::vector<InuDev::byte>& iBuffer, uint32_t& oStartX, uint32_t& oStartY, CCropParams::ECropType& oCropType)
{
    bool result = true;
    size_t pos = 0;

    result = result && CopyFromBuffer(iBuffer, pos, sizeof(uint32_t), &oStartX);
    result = result && CopyFromBuffer(iBuffer, pos, sizeof(uint32_t), &oStartY);

    if (iVersion > 50)
    {
        uint32_t tmp = 0;
        result = result && CopyFromBuffer(iBuffer, pos, sizeof(uint32_t), &tmp);
        oCropType = CCropParams::ECropType(tmp);
    }

    return result;
}

uint32_t CBaseStreamImp::DetectDroppedFrames(unsigned int iCurrentIndex, unsigned int iPreviousIndex, unsigned int iDifferenceBetweenFrameIndex)
{
    if (iCurrentIndex - iPreviousIndex > iDifferenceBetweenFrameIndex)
    {
        InuCommon::CLogger::Write(std::string("CBaseStream::DetectDroppedFrames: dropped  frame detected."), InuCommon::CLogger::eWarning, INUSTREAMS_LOG_PREFIX);
        return (iCurrentIndex - iPreviousIndex - iDifferenceBetweenFrameIndex);
    }
    return 0;
}

void CBaseStreamImp::SerializeChannelID(
    std::vector<InuDev::byte>& oBuffer, 
    const std::string& iVal
)
{
    const uint32_t strSize = uint32_t(iVal.size());
    oBuffer.resize(oBuffer.size() + sizeof(uint32_t) + strSize);

    char* place = COPY_TO_PLACE(strSize, &oBuffer[0]);
    InuCommon::COsUtilities::memcpy(place, strSize, &iVal[0], strSize);
    place += strSize;
}

bool CBaseStreamImp::DeserializeChannelID(
    const std::vector<InuDev::byte>& iBuffer, 
    std::string& oVal
)
{
    if (iBuffer.size() < 4)
    {
        return false;
    }
    size_t pos = 0;
    uint32_t strSize = 0;
    bool result = CopyFromBuffer(iBuffer, pos, sizeof(strSize), &strSize);
    if (result && strSize > 0 && (iBuffer.size() - pos + 1 > strSize))
    {
       oVal = std::string((char*)(&iBuffer[pos]), strSize);
       return true;
    }
    return false;
}

CInuError CBaseStreamImp::GetChannel(uint32_t& oChannelID)
{
    if (mState == eInitialized || mState == eStarted)
    {
        oChannelID = mServiceChannelID;
        return eOK;
    }
    else return eInitError;
}

CInuError CBaseStreamImp::GetChannel(std::string& oChannelID)
{
    if (mState == eInitialized || mState == eStarted)
    {
        oChannelID = mStrChannelID;
        return eOK;
    }
    else return eInitError;
}