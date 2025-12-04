
#ifndef _IPCCLIENTLOCALSOCKET_H__
#define _IPCCLIENTLOCALSOCKET_H__


#ifdef BOOST_ASIO_HAS_LOCAL_SOCKETS

#include "IPC/IpcClient.h"
#include "Locks.h"
#include <list>
#include <map>

namespace InuCommon {
	class CLocalSocketServerConnector;
    class CLocalSocketClientConnector;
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
    class CIpcClientLocalSocket : public CIpcClient
    {
    public:

        // C-tor & D-tor
    	CIpcClientLocalSocket(std::string serverIP);

        virtual ~CIpcClientLocalSocket();

        // Implementation of abstract methods defined by CIpcServer
        virtual bool            SendIpcMessage(const std::shared_ptr<CIpcMessage>& iMessage) const override; 
        virtual EReciveMessageError ReceiveIpcMessage(std::list<std::shared_ptr<CIpcMessage>>& oMessage, unsigned long iTimeOut) override;

        virtual bool StopListening(uint64_t iHolderSensorID) override;
        virtual bool StartListening() override;

		virtual bool IsAlive() override;


        virtual ESerializationType  SerializationType() override { return eSharedMemory; } //Frame serialization type

    private:

        // It is a pointer in order to eliminate code pollution and boost warnings
		std::unique_ptr<InuCommon::CLocalSocketServerConnector>    mTcpListner; //one listener
        std::unique_ptr<InuCommon::CLocalSocketClientConnector>    mTcpServerConnector;

        std::string             mInstanceStr;
        mutable InuCommon::BLock           mSendLock;
        bool                    mIsStarted;
    };

}
#endif

#endif
