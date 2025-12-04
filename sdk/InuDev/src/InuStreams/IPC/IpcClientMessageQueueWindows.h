
#pragma once
#include "MessageQueueDefinitions.h"
#include "IPC/IpcClientMessageQueue.h"
#include "MemoryMapPool.h"
#include "MessageQueueWindows.h"
namespace InuDev
{

    ////////////////////////////////////////////////////////////////////////
    /// \brief    Brief description, ends with empty line 
    ///
    /// Role: 
    /// TODO: write role 
    ///
    /// Responsibilities: 
    ///      1. 
    ///      2. 
    ///
    /// Comments: 
    ///
    ////////////////////////////////////////////////////////////////////////
    class CIpcClientMessageQueueWindows : public CIpcClientMessageQueue
    {

    public:
        CIpcClientMessageQueueWindows(const std::string& instanceStr);
        virtual ~CIpcClientMessageQueueWindows() {} 

        // Implementation of abstract methods defined by CIpcServer
        virtual bool            SendIpcMessage(const std::shared_ptr<CIpcMessage>& iMessage) const override; 
        virtual EReciveMessageError ReceiveIpcMessage(std::list<std::shared_ptr<CIpcMessage>>& oMessage, unsigned long iTimeOut) override;


        virtual bool StartListening() override;
        virtual bool StopListening(uint64_t iHolderSensorID) override;

    private:
        mutable std::shared_ptr<BufferShmClient> mServiceMessageQueue; // service queue
        std::map<uint32_t , std::shared_ptr<BufferShmServer>> mClientMessageQueue; // local response queue

        blocking_queue<queueDT> mBlockingQueue;
    };
}



