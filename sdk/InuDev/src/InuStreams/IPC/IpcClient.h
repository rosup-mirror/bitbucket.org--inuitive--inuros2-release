#ifndef __IPCCLIENT_H__
#define __IPCCLIENT_H__

#include "Locks.h"
#include "OSUtilities.h"
#include "IpcMessage.h"
#include "General/BaseFrameImp.h"

#include <list>
#include <memory>
#include <queue>
#include <mutex>

namespace InuDev
{
    class IReleaseShareMemeory
    {
    public:
       virtual void ReleaseSM(const std::shared_ptr<CIpcMessage> iMessage) = 0;
    };

    class EventPumpParams
    {
    public:
        uint32_t mEventBufferSize;
    };

    struct EventCallBackNode
    {
        InuCommon::BLock listLock;
        uint32_t eventBufferLimit;
        std::shared_ptr<std::list<std::shared_ptr<CIpcMessage>>> eventList;
        std::weak_ptr<IReleaseShareMemeory>   mReleaseShareMemeory;
    };

    class CInuSensorImp;

    ///////////////////////////////////////////////////////////////////////
    // Class: CIpcClient
    // Role: Abstract base class for communication with InuService over IPC (Interprocess Communication)
    // Responsibilities:
    //      1. Singleton
    //      2. Knows Listen to the one and only InuService process for answers
    //      3. Knows how to send request to InuService (server)
    // Comments:
    ///////////////////////////////////////////////////////////////////////
    class CIpcClient : public std::enable_shared_from_this<CIpcClient>
    {
    public:

        // Create the singleton object (this function comes to eliminate code pollution).
        static std::shared_ptr<CIpcClient>  Create(std::shared_ptr<CInuSensorImp> iHolder, const std::string& iServiceID, const std::string& iIpAddress = std::string());

        // Destructor
        virtual ~CIpcClient();

        // Send request to InuService
        bool                   Send(CIpcMessage::EServiceType iService,            // Requested service
            CIpcMessage::EOperationType iOperation,        // Requested operation that should be performed by the service
            std::shared_ptr<std::vector<unsigned char>>& iData,       // Message  data
            void* iEvent,                                           // Event to set when answer from server is ready
            std::weak_ptr<IReleaseShareMemeory> ReleasePtr,
            CIpcMessage::StreamIDType iStreamID,
            const CIpcMessage::ChannelIDType& iChannelID,
            uint64_t iSensorID,
            std::shared_ptr<CIpcMessage>& oSentMessage
            );

        // Get resulted data which was sent from server
        bool                        RemoveLastRequest(uint64_t iInuSensorID);
        virtual bool                IsAlive() = 0;
        virtual ESerializationType  SerializationType() = 0; //Frame serialization type

        // If the iHolderSensorID is 0 then it stops listening for all holder InuSensor objects
       virtual bool StopListening(uint64_t iHolderSensorID);

       virtual bool StartListening();

       bool IsListening() {return mIsListening;};
       void GetEventMessages(std::shared_ptr<EventCallBackNode> iEventListObject, std::list<std::shared_ptr<CIpcMessage>>& oSentMessage );

       void GetEventListObject(std::shared_ptr<EventCallBackNode>& oEventListObject );
       void RemoveEventListObject();

       void SetEventBufferSize(CIpcMessage::StreamIDType iStreamId, uint32_t iBufferSize );

       virtual bool IsRemoteClient() const { return false; }

    protected:

        static const unsigned int CLEANUP_INTERVAL = 2;

        enum EReciveMessageError
        {
            eSuccess,
            eTimeout,
            eDisconnection,
            eUnknownFailure
        };

        // Event that is triggered after the Listener thread is finished
        std::shared_ptr<void>   mListenerThreadFinishedEvent;

        // Pointer to the thread the receives all messages from server 
        pthread_t  mListenerThread;

        bool  mStopListenerThread;

        // Indicates that listener thread is running
        bool mIsListening;

        // Synchronize construction and destruction
        static std::recursive_mutex sConstructionLocker;

        // Can be constructed only by derived objects
        CIpcClient();

        // If it returns false then the connection is closed and there is no need to continue listening 
        bool ProcessQueue( std::list<std::shared_ptr<CIpcMessage>>& localQueue);

        // Returns true if there is a need to stop listening to service
        bool NeedToStopListening(uint64_t iHolderSensorID);

    private:

        /// \brief    map of instances
        static std::map<std::string, std::weak_ptr<CIpcClient>>  sInstances;

        // All Holder InuSensor objects
        std::map<uint64_t, std::weak_ptr<CInuSensorImp> >  mHolderInuSensors;

        // Container of all messages that have been sent to InuService and should be answered
        std::list<std::shared_ptr<CIpcMessage>> mWaitingMessages;

        // Container of all events that should be triggered when a specific message is received from server
        std::map<uint32_t, std::shared_ptr<EventCallBackNode>> mEventCallBackMessages;

        InuCommon::BLock mMessagesLock;
        InuCommon::BLock mEventCallBackMessagesLock;

        // Queue that holds all the messages that are received from server and haven't been processed yet
        InuCommon::BLock mReceivedMessagesLock;
        std::list<std::shared_ptr<CIpcMessage>> mReceivedMessagesQueue;

        // Event that is triggered after the Listener thread is started
        std::shared_ptr<void>   mThreadStartedEvent;

        // Synchronize between Listener and Processing threads
        // The event is set when new messages are received from server and held in 
        std::shared_ptr<void>   mProcessingEvent;

        // Event that is triggered after the Processing thread is finished
        std::shared_ptr<void>   mProcessingThreadFinishedEvent;

        // Pointer to the thread the process the messages 
        pthread_t               mProcessingThread;

        // Listener Thread function - listen to all messages that are received from server
        static ThreadFuncReturnType STD_FUNC_CALL Listener(void* ipcClient);

        // Process all messages that are received from server (which are held in mReceivedMessagesQueue)
        static ThreadFuncReturnType STD_FUNC_CALL ProcessMessages(void* ipcClient);

        static bool SetMessage( bool &found, std::list<std::shared_ptr<CIpcMessage>>::iterator &it, CIpcClient* theClient, std::shared_ptr<CIpcMessage>& message );

        // Abstract method which should be implemented by derived classes which
        // send and receive messages over specific IPC channel
        virtual bool            SendIpcMessage(const std::shared_ptr<CIpcMessage>& iMessage) const = 0;
        virtual EReciveMessageError  ReceiveIpcMessage(std::list<std::shared_ptr<CIpcMessage>>& oMessage, unsigned long iTimeOut) = 0;

        //Sends a message to all waiting streams that
        void CloseAllRequests(EErrorCode closeCode);

        bool  SendImpl(std::shared_ptr<CIpcMessage> iMessage,CIpcMessage::EOperationType iOperation, std::shared_ptr<std::vector<unsigned char>>& iData, std::weak_ptr<IReleaseShareMemeory> ReleasePtr, std::shared_ptr<CIpcMessage>& oSentMessage);
    };

    struct CIpcClientDeleter
    {
        void operator()(CIpcClient* obj)
        {
            obj->StopListening(0);
            delete obj;
        }
    };
}

#endif
