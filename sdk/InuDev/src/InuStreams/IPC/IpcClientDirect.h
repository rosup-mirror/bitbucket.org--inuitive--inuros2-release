#ifndef __IPCCLIENTDIRECT_H__
#define __IPCCLIENTDIRECT_H__

#include "StreamsExport.h"

#include "IPC/IpcClient.h"

#include <list>

// extern "C"
// {
//     void INUSTREAMS_API ReceiveMessageFromServer(unsigned char* iMessage, unsigned int iSize);
// }

#define MAX_QUEUE_SIZE 40

namespace InuDev 
{
    ///////////////////////////////////////////////////////////////////////
    // Class: CIpcClientDirect
    // Role: Dll communication 
    // Inherits: CIpcClient - Abstract class for IPC
    // Responsibilities: 
    //      1. Knows how to send and receive messages from client
    //      2. Manage a queue of incoming messages
    // Comments: 
    ///////////////////////////////////////////////////////////////////////
    class CIpcClientDirect : public CIpcClient
    {
    public:

        // C-tor & D-tor
        CIpcClientDirect();
        virtual ~CIpcClientDirect();

        INUSTREAMS_API static std::shared_ptr<CIpcClientDirect> GetTheInstance() {  return sTheInstance; }

        // Implementation of abstract methods defined by CIpcServer
        virtual bool            SendIpcMessage(const std::shared_ptr<CIpcMessage>& iMessage) const override; 
        virtual EReciveMessageError            ReceiveIpcMessage(std::list<std::shared_ptr<CIpcMessage>>& oMessage, unsigned long iTimeOut) override;
        virtual bool            StartListening() override;
        virtual bool            StopListening(uint64_t iHolderSensorID) override; 

        // Manage queue of incoming messages. Each message received from client is inserted into queue
        // and the Listener of CIpcServer pops it.
        INUSTREAMS_API void     PushMessage(std::shared_ptr<CIpcMessage>& iMessage);
        void                    PopMessage(std::list<std::shared_ptr<CIpcMessage>>& oMessage);

        virtual bool IsAlive() override { return true; }

        virtual ESerializationType  SerializationType() override { return eDirectSerialization; } //Frame serialization type

    private:

        // Pointer to server's function which enables to send messages to server
        typedef void (*ServerReceive)(unsigned char*, unsigned int size);
        typedef int(*DllServerStart)(int argc, char* argv[], bool);
        typedef int(*DllServerStop)(void);
        ServerReceive               mServerFuncPtr;

        DllServerStart				mStartFuncPtr;
        DllServerStop				mStopFuncPtr;


        INUSTREAMS_API static std::shared_ptr<CIpcClientDirect> sTheInstance;

        // Incoming messages queue (pushed by server and popped by Listener of CIpcCLient) 
        std::list<std::shared_ptr<CIpcMessage>>    mMessages;
        InuCommon::BLock                      mMessagesLocker;

        // Event which is triggered when a new message is pushed into queue
        void*                       mMessagesEvent;
    };
}

#endif
