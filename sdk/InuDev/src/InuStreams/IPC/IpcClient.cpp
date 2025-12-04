#include "IpcClientTcp.h"
#include "IpcClient.h"
#include "IpcClientDirect.h"

#include <boost/version.hpp>

#if defined(BOOST_VERSION) && (BOOST_VERSION < 107000)
#include "IpcClientLocalSocket.h"
#endif
#include "IpcClientMessageQueue.h"
#ifdef _MSC_VER
#include "IpcClientMessageQueueWindows.h"
#endif


#include "Sensor/InuSensorImp.h"
#include "General/StreamsConfigParams.h"
#include "Logger.h"
#include "IAFExceptions.h"

#include <vector>
#include <regex>

using namespace InuDev;
using namespace std;

std::recursive_mutex CIpcClient::sConstructionLocker;

std::map<std::string, std::weak_ptr<CIpcClient>>  CIpcClient::sInstances;

std::shared_ptr<CIpcClient> CIpcClient::Create(std::shared_ptr<CInuSensorImp> iHolder, const std::string& iTargetServiceId, const std::string& iIpAddress)
{
    // Need this boolean in order not to be in deadlock in case of instance is deleted if the connection failed.
    bool instanceIsCreated = true;
    shared_ptr<CIpcClient> instance = nullptr;
    {
        std::lock_guard<std::recursive_mutex> wLock(sConstructionLocker);
	
        bool needToStartConnection = false;

	    // This statement is required when more than one thread tries to create the object at the same time
	    instance = sInstances[iTargetServiceId].lock();
	
	    // !!! The second condition was added because of a bug in Android where the CTcpIPCListener::ReciveIPCMessage never ends when 
	    //     the connection is closed. Should be removed after fixing this bug !!!
	    if ( (instance == nullptr) || instance->mHolderInuSensors.empty() )
	    {
	        needToStartConnection = true;

            if (!iIpAddress.empty())
            {
                const std::regex e("\\d{1,3}\\.\\d{1,3}\\.\\d{1,3}\\.\\d{1,3}");
                bool isIPv4 = std::regex_match(iIpAddress, e);
                if (isIPv4)
                {
                    uint32_t  serviceID = (iTargetServiceId.empty() || iTargetServiceId.find_first_not_of("0123456789") != std::string::npos) ?
                        0 : std::stoul(iTargetServiceId);
                    instance = std::shared_ptr<CIpcClientTCP>(new CIpcClientTCP(iIpAddress, serviceID));
                }
                else
                {
                    LOG_ERROR_STREAMS("Illegal IP Address: " + iIpAddress);
                    instanceIsCreated = false;
                }
            }
            else
	        {
                if (iTargetServiceId == "Direct" || CStreamsConfigParams::GetTheInstance().mGeneral.mIpcApproach & CIpcMessage::eDirect)
                {
                    instance = std::shared_ptr<CIpcClientDirect>(new CIpcClientDirect());
                }
                else if (CStreamsConfigParams::GetTheInstance().mGeneral.mIpcApproach & CIpcMessage::eBoostMessageQueue)
	            {
	                instance = std::shared_ptr<CIpcClientMessageQueue>(new CIpcClientMessageQueue(iTargetServiceId));
	                LOG_INFO_STREAMS("Use IPCApproach MessageQueue");
	            }
#ifdef _MSC_VER
                else if (CStreamsConfigParams::GetTheInstance().mGeneral.mIpcApproach & CIpcMessage::eWindowsNativeMessageQueue)
                {
                    instance = std::shared_ptr<CIpcClientMessageQueueWindows>(new CIpcClientMessageQueueWindows(iTargetServiceId));
                    LOG_INFO_STREAMS("Use IPCApproach MessageQueue");
                }
#endif
                else if (CStreamsConfigParams::GetTheInstance().mGeneral.mIpcApproach & CIpcMessage::eLocalSockets)
	            {
	#if defined(BOOST_ASIO_HAS_LOCAL_SOCKETS) && defined(BOOST_VERSION) && (BOOST_VERSION < 107000)
	            	instance = std::shared_ptr<CIpcClientLocalSocket>(new CIpcClientLocalSocket(std::string()));
	                LOG_INFO_STREAMS("Use IPCApproach LocalSocket");
	#else
	                LOG_ERROR_STREAMS("Unix domain sockets not supported. Can't open eLocalSockets IPC type");
	#endif
	            }
	            else if (CStreamsConfigParams::GetTheInstance().mGeneral.mIpcApproach & CIpcMessage::eTCPLocal)
	            {
                    uint32_t  serviceID = (iTargetServiceId.empty() || iTargetServiceId.find_first_not_of("0123456789") != std::string::npos) ?
                            0 : std::stoul(iTargetServiceId);
                    instance = std::shared_ptr<CIpcClientTCP>(new CIpcClientTCP("127.0.0.1", serviceID));
	            }
	            else
	            {
	                LOG_ERROR_STREAMS("Unexpected communication parameters");
	                instanceIsCreated = false;
	            }
	        }

            if (instanceIsCreated)
            {
                instance->mHolderInuSensors[uint64_t(iHolder.get())] = iHolder;
                sInstances[iTargetServiceId] = instance;
            }
            else
            {
                needToStartConnection = false;
            }
	    }
	    else
	    {
	        needToStartConnection = instance->mHolderInuSensors.empty();
	        instance->mHolderInuSensors[uint64_t(iHolder.get())] = iHolder;
	    }
	
	    if (needToStartConnection)
	    {
		    try
		    {
		        // Establish connection to server
		        if (instance->StartListening() != true)
		        {
		            LOG_ERROR_STREAMS("Connection with server failed");
                    instance->mHolderInuSensors.erase(uint64_t(iHolder.get()));
                    instanceIsCreated = false;
	            }
		    }
		    catch (...)
		    {
		        LOG_ERROR_STREAMS("Connection with server threw an exception");
	            instanceIsCreated = false;
	        }
	    }

        if (false == instanceIsCreated)
        {
            // Release the object not in the lock scope because Lock can't be called twice from the same threa in Windows
            sInstances[iTargetServiceId] = instance = nullptr;
        }
    }

    return instance;
}

CIpcClient::CIpcClient() :
    mListenerThread((pthread_t)nullptr),
    mStopListenerThread(false),
    mIsListening(false),
    mWaitingMessages(),
    mProcessingThread((pthread_t)nullptr)
{
}

CIpcClient::~CIpcClient()
{
    // Stop Listener thread
    StopListening(0);

    try
    {
        InuCommon::WriteLock locker(mMessagesLock);
        for (auto it = mWaitingMessages.begin(); it != mWaitingMessages.end(); it++)
        {
            *it = nullptr;
        }
        mWaitingMessages.clear();
    }
    catch (CInuException&) {
    }
    catch (std::exception& error) {
        InuCommon::CLogger::Write(std::string("~CIpcClient") + " : " + error.what(), InuCommon::CLogger::eWarning, INUSTREAMS_LOG_PREFIX);
    }
    catch (...) {
        InuCommon::CLogger::Write("~CIpcClient", InuCommon::CLogger::eWarning, INUSTREAMS_LOG_PREFIX);
    }
}


bool InuDev::CIpcClient::NeedToStopListening(uint64_t iHolderSensorID)
{
    if (iHolderSensorID == 0)
    {
        // Need to stop listening for all InuSensor objects
        mHolderInuSensors.clear();
    }
    else
    {
        if (mHolderInuSensors.find(iHolderSensorID) != mHolderInuSensors.end())
        {
            mHolderInuSensors.erase(iHolderSensorID);
        }
    }

    return mHolderInuSensors.empty();
}

bool CIpcClient::StopListening(uint64_t iHolderSensorID)
{
    std::lock_guard<std::recursive_mutex> wLock(sConstructionLocker);

    if (!NeedToStopListening(iHolderSensorID))
    {
        return true;
    }

    bool result = true;

    // Stop Listener thread, use interlock for single stopping
    mStopListenerThread = true;

    // Wait until both Listener and Processing threads are finished
    if (mListenerThread && (!InuCommon::COsUtilities::ThreadsAreEqual(mListenerThread)))
    {
        if (!InuCommon::COsUtilities::WaitForEventOrThreadTermination(mListenerThread, mListenerThreadFinishedEvent.get(), InuCommon::COsUtilities::DEADLOCK_TIMEOUT))
        {
            LOG_ERROR_STREAMS("CIpcClient: Failed to release listener thread");
        }
    }
    mListenerThread = (pthread_t)nullptr;

    if (mProcessingThread && !InuCommon::COsUtilities::ThreadsAreEqual(mProcessingThread))
    {
        if (!InuCommon::COsUtilities::WaitForEventOrThreadTermination(mProcessingThread, mProcessingThreadFinishedEvent.get(), InuCommon::COsUtilities::DEADLOCK_TIMEOUT))
        {
            LOG_ERROR_STREAMS("CIpcClient: Failed to release processing thread");
        }
    }
    mProcessingThread = (pthread_t)nullptr;

    mIsListening = false;

    InuCommon::WriteLock locker(mMessagesLock);
    // Clear all waiting messages
    mWaitingMessages.clear();

    return result;
}

bool   CIpcClient::Send(
    CIpcMessage::EServiceType iService, 
    CIpcMessage::EOperationType iOperation, 
    std::shared_ptr<vector<unsigned char>>& iData,
    void* iEvent, 
    std::weak_ptr<IReleaseShareMemeory> ReleasePtr, 
    CIpcMessage::StreamIDType iStreamID, 
    const CIpcMessage::ChannelIDType& iChannelID, 
    uint64_t iSensorID,
    std::shared_ptr<CIpcMessage>& oSentMessage)
{
    // Build a message and send it
    std::shared_ptr<CIpcMessage> message = std::make_shared<CIpcMessage>(iService, iOperation, iEvent, iSensorID, iStreamID, iChannelID);

    return SendImpl(message, iOperation, iData, ReleasePtr, oSentMessage);
}


//bool   CIpcClient::Send(CIpcMessage::EServiceType iService, CIpcMessage::EOperationType iOperation, std::shared_ptr<vector<unsigned char>>& iData, void* iEvent, std::shared_ptr<IReleaseShareMemeory> ReleasePtr, CIpcMessage::StreamIDType iStreamID, std::string iChannelID, std::shared_ptr<CIpcMessage>& oSentMessage)
//{
//    // Build a message and send it
//    std::shared_ptr<CIpcMessage> message = std::make_shared<CIpcMessage>(iService, iOperation, iEvent, iStreamID, iChannelID);
//
//    return Send(message,iOperation,iData,ReleasePtr, oSentMessage);
//}

bool   CIpcClient::SendImpl(std::shared_ptr<CIpcMessage> iMessage, CIpcMessage::EOperationType iOperation, std::shared_ptr<vector<unsigned char>>& iData, std::weak_ptr<IReleaseShareMemeory> ReleasePtr, std::shared_ptr<CIpcMessage>& oSentMessage)
{
    bool ipcSendSuccess = true;

    if (iData)
    {
        iMessage->SerializedServiceData().swap(*iData);
    }
    {
        if (iOperation == CIpcMessage::ePumpEvent)
        {
            EventPumpParams& params = *reinterpret_cast<EventPumpParams*>(iMessage->SerializedServiceData().data());

            //creates an element for this threadID in the map
            InuCommon::WriteLock wLock(mEventCallBackMessagesLock);
            std::shared_ptr<EventCallBackNode> eventNode = make_shared<EventCallBackNode>();
            eventNode->eventList = make_shared<std::list<std::shared_ptr<CIpcMessage>>>();
            eventNode->eventBufferLimit = params.mEventBufferSize;
            eventNode->mReleaseShareMemeory = ReleasePtr;
            mEventCallBackMessages[iMessage->ThreadID()] = eventNode;
        }

        if (!mIsListening)  // case found at exist state do not send any msg
        {
            return false;
        }


        InuCommon::WriteLock locker(mMessagesLock);
#if (defined(_MSC_VER) && (_MSC_VER <1900)) //Visual studio version before MSVC++ 14.0
        LOG_INFO_STREAMS("Push Message - Service Type:" + std::to_string(iMessage->Service()) + " " + std::to_string(iMessage->Operation()));
#else
        LOG_INFO_STREAMS("Push Message - Service Type:" + string(iMessage->ClientID()) + " " + CIpcMessage::ServiceName(iMessage->Service()) + " " + CIpcMessage::OperationName(iMessage->Operation()));
#endif
        mWaitingMessages.push_back(iMessage);
    }
    // In current implementation there is no need to send PumpStream message. Streams are sent to client
    // by the server when they are ready.
    if (iOperation != CIpcMessage::ePumpStream && iOperation != CIpcMessage::ePumpEvent)
    {
        ipcSendSuccess = SendIpcMessage(iMessage);
    }
    oSentMessage = iMessage;
    return ipcSendSuccess;
}

bool    CIpcClient::RemoveLastRequest(uint64_t iInuSensorID)
{
    bool messageFound = false;

    InuCommon::WriteLock locker(mMessagesLock);
    CIpcMessage::CClientID clientID = CIpcMessage::CClientID(CIpcMessage::PID, iInuSensorID);
    unsigned long threadID=InuCommon::COsUtilities::ThreadID();
    CInuError ret = eStatusOK;
    for (auto it= mWaitingMessages.begin(); it != mWaitingMessages.end() ; it++)
    {
        if ( ((*it)->ClientID() == clientID ) && (*it)->ThreadID() == threadID )
        {
            LOG_INFO_STREAMS("Erase Message - " + std::to_string(uint64_t((*it)->Service())) + " " + std::to_string(uint64_t((*it)->Operation())));
            mWaitingMessages.erase(it);
            messageFound = true;
            break;

        }
    }
    return messageFound;

}


// Thread functions:
// Endless loop which accept incoming message and analyze it

ThreadFuncReturnType STD_FUNC_CALL 	CIpcClient::Listener(void* ipcClient)
{
    CIpcClient* theClient=(CIpcClient*)ipcClient;
    weak_ptr<CIpcClient> weakClient = theClient->shared_from_this();
    void* threadStartedEvent = theClient->mThreadStartedEvent.get();
    InuCommon::COsUtilities::EventSet(threadStartedEvent);
    try
    {
        while (!theClient->mStopListenerThread)
        {
            shared_ptr<CIpcClient> sharedClient = weakClient.lock();
            if (!sharedClient)
            {
                break;
            }

            list<std::shared_ptr<CIpcMessage>> localQueue;
            
            // Need a timeout, in order to be able to terminate the thread on shut down

            EReciveMessageError error = sharedClient->ReceiveIpcMessage(localQueue, InuCommon::COsUtilities::DEADLOCK_TIMEOUT / 2);
            if (eDisconnection == error)
            {
                LOG_WARNING_STREAMS("Thread CIpcClient::Listener Disconnection");
                // This condition is must, since if it was already stopped by other thread then there is noting to do.
                if (!sharedClient->mStopListenerThread)
                {
                    LOG_ERROR_STREAMS("Thread CIpcClient::Listener Disconnection - stop listening");
                    sharedClient->CloseAllRequests(eServiceFailure);
                    sharedClient->CIpcClient::StopListening(0); // call the base implementation to stop the base functionality
                }
            }
            else if ( (eSuccess == error) && !localQueue.empty())
            {
			    // Add the messages to the received messages list and trigger the processing thread event
                InuCommon::WriteLock lock(sharedClient->mReceivedMessagesLock);
                sharedClient->mReceivedMessagesQueue.insert(sharedClient->mReceivedMessagesQueue.end(), localQueue.begin(), localQueue.end());
                InuCommon::COsUtilities::EventSet(sharedClient->mProcessingEvent.get());
            }
        }
    }
    catch (...)
    {
        LOG_ERROR_STREAMS("Thread CIpcClient::Listener abnormally terminated");
    }

    shared_ptr<CIpcClient> sharedClient = weakClient.lock();
    if (sharedClient != nullptr)
    {
        LOG_INFO_STREAMS("Thread CIpcClient::Listener release events");
        // Release the process event Q
        InuCommon::COsUtilities::EventSet(sharedClient->mProcessingEvent.get());

        InuCommon::COsUtilities::EventSet(theClient->mListenerThreadFinishedEvent.get());
    }

    LOG_INFO_STREAMS("Thread CIpcClient::Listener exit");

    return 0;
}


ThreadFuncReturnType STD_FUNC_CALL 	CIpcClient::ProcessMessages(void* ipcClient)
{
    CIpcClient* theClient = (CIpcClient*)ipcClient;
    weak_ptr<CIpcClient> weakClient = theClient->shared_from_this();
    std::shared_ptr<void> messagesEvent = theClient->mProcessingEvent;

    try
    {
        while (!theClient->mStopListenerThread)
        {
            InuCommon::COsUtilities::EWaitResults res = InuCommon::COsUtilities::EventWait(messagesEvent.get(), InuCommon::COsUtilities::DEADLOCK_TIMEOUT / 2);
            if (res != InuCommon::COsUtilities::eEvent)
            {
                continue;;
            }

            shared_ptr<CIpcClient> sharedClient = weakClient.lock();
            if (!sharedClient)
            {
                break;
            }

            list<std::shared_ptr<CIpcMessage>> localQueue;
            {
                InuCommon::WriteLock lock(sharedClient->mReceivedMessagesLock);
                localQueue = sharedClient->mReceivedMessagesQueue;
                sharedClient->mReceivedMessagesQueue.clear();
            }

            if (sharedClient->ProcessQueue(localQueue) == false)
            {
                // No need to continue listening, no more message are expected
                LOG_INFO("Thread CIpcClient::Listener normally terminated");
                break;
            }
        }
    }
    catch (...)
    {
        LOG_ERROR_STREAMS("Thread CIpcClient::Processing abnormally terminated");
    }

    shared_ptr<CIpcClient> sharedClient = weakClient.lock();
    if (sharedClient != nullptr)
    {
        void* threadFinishedEvent = theClient->mProcessingThreadFinishedEvent.get();
        InuCommon::COsUtilities::EventSet(threadFinishedEvent);
    }

    return 0;
}

void CIpcClient::CloseAllRequests( EErrorCode closeCode )
{
    mIsListening = false;

    InuCommon::WriteLock locker(mMessagesLock);
    bool found = false;
    for (auto it= mWaitingMessages.begin(); it != mWaitingMessages.end(); /*no incrementation*/)
    {
        std::shared_ptr<CIpcMessage> failureMessage = std::make_shared<CIpcMessage>((*it)->ClientID().InuSensorID, 0);
        failureMessage->ErrorCode(CInuException(closeCode));

        // Move received data and set the event that match to this message
        if ((*it)->GetEvent() != NULL)
        {
            if (SetMessage(found,it, this, failureMessage))
            {
                it++; //increment iterator only if SenMessage didn't move it wit .erase()
            }
        }
        else
        {
            it++; //increment iterator
        }
    }
    if (found)
    {
        stringstream str;
        str << "Client detected Service is not alive. Closed waiting messages.";
        InuCommon::CLogger::Write(str.str(), InuCommon::CLogger::eError, INUSTREAMS_LOG_PREFIX);
    }
}

bool InuDev::CIpcClient::StartListening()
{
    mStopListenerThread = false;
    mIsListening =true;

    mThreadStartedEvent.reset(InuCommon::COsUtilities::EventCreate(), InuCommon::COsUtilities::EventDestroy);
    mListenerThreadFinishedEvent.reset(InuCommon::COsUtilities::EventCreate(), InuCommon::COsUtilities::EventDestroy);
    mProcessingThreadFinishedEvent.reset(InuCommon::COsUtilities::EventCreate(), InuCommon::COsUtilities::EventDestroy);
    mListenerThread = InuCommon::COsUtilities::CreateThread(Listener, this);

    mProcessingEvent.reset(InuCommon::COsUtilities::EventCreate(), InuCommon::COsUtilities::EventDestroy);
    mProcessingThread = InuCommon::COsUtilities::CreateThread(ProcessMessages, this);

    // Wait until listener thread is started
    InuCommon::COsUtilities::EWaitResults res = InuCommon::COsUtilities::EventWait(mThreadStartedEvent.get(), InuCommon::COsUtilities::DEADLOCK_TIMEOUT);
    if (res != InuCommon::COsUtilities::eEvent)
    {
        LOG_ERROR_STREAMS("Failed to start IPC listenter thread");
        return false;
    }

    return mListenerThread != (pthread_t)nullptr && mProcessingThread != (pthread_t)nullptr;
}

void InuDev::CIpcClient::GetEventMessages(std::shared_ptr<EventCallBackNode> iEventListObject, std::list<std::shared_ptr<CIpcMessage>>& oSentMessage )
{
    InuCommon::WriteLock rListLock(iEventListObject->listLock);
    iEventListObject->eventList->swap(oSentMessage);
}

void InuDev::CIpcClient::GetEventListObject( std::shared_ptr<EventCallBackNode>& oEventListObject )
{
    InuCommon::ReadLock rLock(mEventCallBackMessagesLock);
    oEventListObject =  mEventCallBackMessages[InuCommon::COsUtilities::ThreadID()];
}

void InuDev::CIpcClient::RemoveEventListObject()
{
    InuCommon::WriteLock rLock(mEventCallBackMessagesLock);
    auto iter = mEventCallBackMessages.find(InuCommon::COsUtilities::ThreadID());
    if (iter != mEventCallBackMessages.end())
    {
        mEventCallBackMessages.erase(iter);
    }
}

void InuDev::CIpcClient::SetEventBufferSize( CIpcMessage::StreamIDType iStreamId, uint32_t iBufferSize )
{
    InuCommon::WriteLock locker(mMessagesLock);
    for (auto it= mWaitingMessages.begin(); it != mWaitingMessages.end() ; it++)
    {
        if ((*it)->StreamID() == iStreamId)
        {
            if ((*it)->Operation() == CIpcMessage::ePumpEvent)
            {
                // Add to thread message lists
                std::shared_ptr<EventCallBackNode> callbackNode;
                {
                    InuCommon::WriteLock wLock(mEventCallBackMessagesLock);
                    mEventCallBackMessages[(*it)->ThreadID()]->eventBufferLimit = iBufferSize;
                }
            }
        }
    }
}

bool InuDev::CIpcClient::SetMessage( bool &found, std::list<std::shared_ptr<CIpcMessage>>::iterator &it,
    CIpcClient* theClient, std::shared_ptr<CIpcMessage>& message )
{
    found = true;
    if ((*it)->Operation() == CIpcMessage::ePumpEvent)
    {
        // Add to thread message lists
        std::shared_ptr<EventCallBackNode> callbackNode;
        {
            InuCommon::WriteLock wLock(theClient->mEventCallBackMessagesLock);
            auto nodeIterator = theClient->mEventCallBackMessages.find((*it)->ThreadID());
            if (nodeIterator == theClient->mEventCallBackMessages.end())
            {
                return true;
            }
            callbackNode = nodeIterator->second;
        }
        {
            InuCommon::WriteLock wListLock(callbackNode->listLock);
            if (callbackNode->eventList->size() >= callbackNode->eventBufferLimit)
            {
                std::shared_ptr<CIpcMessage> droppedMessage = callbackNode->eventList->front();
                callbackNode->eventList->pop_front();
				std::shared_ptr<IReleaseShareMemeory>  sharedReleasePtr = callbackNode->mReleaseShareMemeory.lock();
				if (sharedReleasePtr != nullptr)
				{
					sharedReleasePtr->ReleaseSM(droppedMessage);
				}

#if (defined(_MSC_VER) && (_MSC_VER <1900)) //Visual studio version before MSVC++ 14.0
                LOG_WARNING_STREAMS("Client received a message ,event message queue is full. Dropped oldest frame. " + std::to_string(message->Service()) + " ");
#else
                LOG_WARNING_STREAMS("Client received a message ,event message queue is full. Dropped oldest frame. " + CIpcMessage::ServiceName(message->Service()) + " ");
#endif
            }
            std::shared_ptr<CIpcMessage> localMessage = std::make_shared<CIpcMessage>(*message.get());

            callbackNode->eventList->push_back(localMessage);
        }
        InuCommon::COsUtilities::EventSet((*it)->GetEvent());
    }
    else
    {

        //Move received data and set the event that match to this message
        if ((*it)->GetEvent() != NULL)
        {
            //Share the same client data (for multiple waiting streams)
            (*it)->GetClientData(message);
            (*it)->MessageReturned(true);
            InuCommon::COsUtilities::EventSet((*it)->GetEvent());
#if (defined(_MSC_VER) && (_MSC_VER <1900)) //Visual studio version before MSVC++ 14.0
            LOG_INFO_STREAMS("Erase Message - Service Type:" + std::to_string((*it)->Service()) + " " + std::to_string((*it)->Operation()));
#else
            LOG_INFO_STREAMS("Erase Message - Service Type:" + CIpcMessage::ServiceName((*it)->Service()) + " " + CIpcMessage::OperationName((*it)->Operation()));
#endif
            it = theClient->mWaitingMessages.erase(it);
            return false;
        }
    }
    return true;
}

bool InuDev::CIpcClient::ProcessQueue(list<std::shared_ptr<CIpcMessage>>& localQueue)
{
    bool result = true;
    while (!localQueue.empty())
    {
        std::shared_ptr<CIpcMessage> message= localQueue.front();
        localQueue.pop_front();
#if (defined(_MSC_VER) && (_MSC_VER <1900)) //Visual studio version before MSVC++ 14.0
        LOG_INFO_STREAMS("Client process Message : Queue size = " + std::to_string(uint64_t(localQueue.size())) + " " + std::to_string(message->Service()) + " " + std::to_string(message->Operation()));
#else
        LOG_INFO_STREAMS("Client process Message : Queue size = " + std::to_string(uint64_t(localQueue.size())) + " " + CIpcMessage::ServiceName(message->Service()) + " " + CIpcMessage::OperationName(message->Operation()));
#endif

        InuCommon::WriteLock locker(mMessagesLock);
        bool found(false);
        for (auto it= mWaitingMessages.begin(); it != mWaitingMessages.end(); /*no incrementation*/)
        {
            if (!(*it)->MessageReturned() && *((*it).get()) == *message.get())
            {
                if (SetMessage(found, it, this, message))
                {
                    it++; //increment iterator only if SenMessage didn't move it wit .erase()
                }
            }
            else
            {
                it++; //increment iterator
            }
        }
        if (!found && (mHolderInuSensors.find(message->ClientID().InuSensorID) != mHolderInuSensors.end()) )
        {
            std::shared_ptr<CInuSensorImp> iInuSensor = mHolderInuSensors[message->ClientID().InuSensorID].lock();
            if (iInuSensor != nullptr)
            {
                if (std::shared_ptr<CBaseStreamImp> spStream = iInuSensor->GetSreamById(message->StreamID()))
                {
                    spStream->ReleaseSM(message);
                    LOG_INFO_STREAMS("Client received a message , but holder InuSensor was deleted. Dropped Frame. Stream: " +
                        std::to_string(uint64_t(message->Service())) + " Operation: " + std::to_string(uint64_t(message->Operation())));
                }
                else
                {
                    LOG_ERROR_STREAMS("Client received a message , but there are no active listeners. Frame was dropped  but not released Stream: " +
                        std::to_string(uint64_t(message->Service())) + " Operation: " + std::to_string(uint64_t(message->Operation())));
                }
            }
            else
            {
                LOG_ERROR_STREAMS("Client received a message , but there are no active listeners. Frame was dropped  but not released Stream: " +
                    std::to_string(uint64_t(message->Service())) + " Operation: " + std::to_string(uint64_t(message->Operation())));
            }
        }

//         if ((message->Service() == CIpcMessage::eInuSensor) && (message->Operation() == CIpcMessage::eFinalize))
//         {
//             // This combination is received only when client disconnects from service
//             result = false;
// 			break;
//         }

        message = nullptr;
    }

    return result;
}

