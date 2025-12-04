#include "TCPConnection.h"
#include "IpcClientTcp.h"
#include <sstream>
#include "OSUtilities.h"
#include "Logger.h"
#include "CommonDefs.h"


InuDev::CIpcClientTCP::CIpcClientTCP(const std::string& iServerIP, unsigned int iServerID) :
	CIpcClient(), 
	mStarted(false),
	mTcpClientConnector(new InuCommon::CTcpClientConnector(iServerIP, std::to_string(INU_SERVER_PORT + iServerID))),
    mServerIP(iServerIP),
    mConnectionFailureCounts(0)
{
}

InuDev::CIpcClientTCP::~CIpcClientTCP()
{
    LOG_INFO_STREAMS("~CIpcClientTCP");
}

InuDev::CIpcClient::EReciveMessageError InuDev::CIpcClientTCP::ReceiveIpcMessage(std::list<std::shared_ptr<CIpcMessage>>& oMessage, unsigned long iTimeOut)
{
    std::vector<unsigned char> readResult;
    unsigned long senderIP;

	InuCommon::ReadLock rLock(mRecieveLock);
    do
    {
        int sent = mTcpClientConnector->Read(readResult, senderIP);
        if (sent > 0)
        {
            mConnectionFailureCounts = 0;
            break;
        }
		InuCommon::COsUtilities::sleep(1);
    } while (++mConnectionFailureCounts < CLEANUP_INTERVAL);

    if (mConnectionFailureCounts > 0)
    {
    	LOG_WARNING_STREAMS("Disconnection with counter: " + std::to_string(mConnectionFailureCounts));
        mConnectionFailureCounts = 0;
        return CIpcClient::eDisconnection;
    }

    std::shared_ptr<CIpcMessage> newMessage = std::make_shared<CIpcMessage>(0, 1, (mServerIP == "127.0.0.1"));

    newMessage->Deserialize(readResult);
    // For unknown reason, from day one, the process ID is not returned correctly from server
    // Need to check it
    newMessage->SetClientID(CIpcMessage::CClientID(InuCommon::COsUtilities::ProcessID(), newMessage->ClientID().InuSensorID));
    oMessage.push_back(newMessage);

    return CIpcClient::eSuccess;
}

bool InuDev::CIpcClientTCP::SendIpcMessage(const std::shared_ptr<CIpcMessage>& iMessage) const 
{
    std::vector<unsigned char> temp;
    iMessage->Serialize(temp);

    InuCommon::WriteLock wLock(mSendLock); //protect the socket from multiple writes
    mTcpClientConnector->Write(mServerIP,temp); //create a new tcp connector for this address

    return true;
}

bool InuDev::CIpcClientTCP::StartListening()
{
    InuCommon::WriteLock sLock(mStateLock);
	if (mStarted)
	{
		return true;
	}
    mConnectionFailureCounts = 0;
    mTcpClientConnector->Connect(mServerIP);
	mStarted = CIpcClient::StartListening();
	return mStarted;
}

InuDev::ESerializationType InuDev::CIpcClientTCP::SerializationType()
{
    if (mServerIP == "127.0.0.1")
    {
        // When both client and server are on same side then shared memory is used
        return eSharedMemory;
    }
    return eFullSerialization;
}

bool InuDev::CIpcClientTCP::StopListening(uint64_t iHolderSensorID)
{
    // Must be here in order to prevent deadlock
    std::lock_guard<std::recursive_mutex> wListenerLock(sConstructionLocker);
    if (NeedToStopListening(iHolderSensorID))
    {
	    // Need to stop listening before the answer from the service for the cleanup message, otherwise the listener might stuck
        mStopListenerThread = true;

        // Send clean up message so the server will close the TCP connection and the stop listening will succeed
        std::shared_ptr<std::vector<unsigned char>> ioData(new std::vector<unsigned char>());
        std::shared_ptr<CIpcMessage> cleanProcessIPCMessage(0);
        std::shared_ptr<void> event(InuCommon::COsUtilities::EventCreate(), InuCommon::COsUtilities::EventDestroy);

        if (!Send(CIpcMessage::eInuSensor, CIpcMessage::eCleanUpProcess, ioData, event.get(), std::weak_ptr<IReleaseShareMemeory>(), 0, CIpcMessage::ChannelIDType(), iHolderSensorID, cleanProcessIPCMessage))
        {
            LOG_ERROR_STREAMS("Could not send eCleanUpProcess message");
        }

        InuCommon::WriteLock sLock(mStateLock);

        mTcpClientConnector->Close();
        CIpcClient::StopListening(iHolderSensorID);
        mStarted = false;
    }
    return mStarted;
}




