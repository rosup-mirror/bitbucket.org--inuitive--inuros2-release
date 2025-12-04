
#ifndef __IPCCLIENTMESSAGEQUEUE_H__
#define __IPCCLIENTMESSAGEQUEUE_H__

#include "MessageQueueDefinitions.h"
#include "IPC/IpcClient.h"
#include "MemoryMapPool.h"
#include "Logger.h"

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
    class CIpcClientMessageQueue : public CIpcClient
    {

    public:
        CIpcClientMessageQueue(const std::string& instanceStr);
        virtual ~CIpcClientMessageQueue();

        // Implementation of abstract methods defined by CIpcServer
        virtual bool            SendIpcMessage(const std::shared_ptr<CIpcMessage>& iMessage) const override; 
        virtual EReciveMessageError ReceiveIpcMessage(std::list<std::shared_ptr<CIpcMessage>>& oMessage, unsigned long iTimeOut) override;
        virtual bool            IsAlive() override;

        virtual ESerializationType  SerializationType() override { return eSharedMemory; } //Frame serialization type

        virtual bool StartListening() override;
        virtual bool StopListening(uint64_t iHolderSensorID) override;

    protected:
        static const unsigned int DISCONNECTION_COUNT = 5;
        
        mutable std::shared_ptr<interop_message_queue> mServiceMessageQueue; // service queue
        std::shared_ptr<interop_message_queue> mClientMessageQueue; // local response queue

        std::vector<unsigned char> mMessageBuff;
        std::shared_ptr<CMemoryMapPool> mSharedMemoryPool;

        static InuCommon::BLock sStateLock;  

        bool           mIsStarted;
        std::string    mInstanceStr;
        uint32_t       mServicePid;

        unsigned int mConnectionFailureCounts;

        // The time of the last keep alive message that was sent
        uint64_t mLastKeepAliveTime = 0;

        void GetServiceProcessID();

        std::string GetServiceQueueName() const;
    };

    inline std::string CIpcClientMessageQueue::GetServiceQueueName() const
    {
        std::string serviceQueueName(SERVICES_QUEUE_NAME);
        if (!mInstanceStr.empty())
        {
            serviceQueueName += std::string(std::string("_") + mInstanceStr);
        }
        LOG_STATUS("Client StartListening instance : " + serviceQueueName);
        return serviceQueueName;
    }
}

#endif // __IPCCLIENTMESSAGEQUEUE_H__

