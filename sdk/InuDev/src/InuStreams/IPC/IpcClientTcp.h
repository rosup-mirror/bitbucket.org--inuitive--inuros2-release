
#ifndef _IPCCLIENTTCP_H__
#define _IPCCLIENTTCP_H__

#include "IPC/IpcClient.h"
#include "Locks.h"
#include <list>
#include <map>

namespace InuCommon {
    class CTcpClientConnector;
}

namespace InuDev 
{

    ///////////////////////////////////////////////////////////////////////
    // Class: CIpcServerDirect
    // Role: Dll communication 
    // Inherits: CIpcServer - Abstract class for IPC
    // Responsibilities: 
    //      1. Knows how to send and receive messages from client
    //      2. Manage a queue of incoming messages
    // Comments: This IPC approach supports only one client at a time.
    ///////////////////////////////////////////////////////////////////////
    class CIpcClientTCP : public CIpcClient
    {
    public:

        // C-tor & D-tor
        CIpcClientTCP(const std::string& iServerIP, unsigned int iServerID);

        virtual ~CIpcClientTCP();

        // Implementation of abstract methods defined by CIpcServer
        virtual bool            SendIpcMessage(const std::shared_ptr<CIpcMessage>& iMessage) const override; 
        virtual EReciveMessageError ReceiveIpcMessage(std::list<std::shared_ptr<CIpcMessage>>& oMessage, unsigned long iTimeOut) override;

        virtual bool IsAlive() override { return true; }
        virtual bool StopListening(uint64_t iHolderSensorID) override;
		virtual bool StartListening() override;
        virtual ESerializationType  SerializationType() override; //Frame serialization type

        virtual bool IsRemoteClient() const override { return mServerIP != "127.0.0.1"; }

    private:
		bool					mStarted;

        // It is a pointer in order to eliminate code pollution and boost warnings
        std::unique_ptr<InuCommon::CTcpClientConnector>   mTcpClientConnector;

        std::string             mServerIP;
        mutable InuCommon::BLock           mSendLock;
		mutable InuCommon::BLock			mRecieveLock;
		mutable	InuCommon::BLock			mStateLock;

        unsigned int mConnectionFailureCounts;
    };

}

#endif
