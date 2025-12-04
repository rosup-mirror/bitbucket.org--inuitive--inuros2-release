#include "LocalSocketConnection.h"

#include "IpcClientLocalSocket.h"

#ifdef BOOST_ASIO_HAS_LOCAL_SOCKETS

#include <sstream>
#include "OSUtilities.h"
#include "Logger.h"
#ifdef __ANDROID__
#include "android/log.h"
#endif

#include <boost/filesystem/path.hpp>

std::string GetServerName(std::string instanceStr)
{
    std::string serviceQueueName(INUDEV_LOCAL_SOCKET_SERVER_ADD);
    if (!instanceStr.empty())
    {
        serviceQueueName += std::string("_")  + instanceStr;
    }
    return serviceQueueName;
}

std::string GetClientListenerName(std::string instanceStr, uint32_t processId)
{
    std::string clientQueueName = (std::string(INUDEV_LOCAL_SOCKET_CLIENTS_ADD) + std::to_string(processId));
    if (!instanceStr.empty())
    {
        clientQueueName += std::string("_")  +  instanceStr;
    }

    return clientQueueName;
}

std::string GetClientCommunicationName(std::string instanceStr, uint32_t processId)
{
    std::string clientQueueName = (std::string(INUDEV_LOCAL_SOCKET_CLIENTS_ADD) + std::to_string(processId)) + "Comm";
    if (!instanceStr.empty())
    {
        clientQueueName += std::string("_")  +  instanceStr;
    }

    return clientQueueName;
}


InuDev::CIpcClientLocalSocket::CIpcClientLocalSocket(std::string instanceStr) :
    CIpcClient(),
    mTcpListner(new InuCommon::CLocalSocketServerConnector(GetClientListenerName(instanceStr, InuCommon::COsUtilities::ProcessID()))),
    mTcpServerConnector(nullptr),
    mIsStarted(false)
{
    mInstanceStr = instanceStr;
}

InuDev::CIpcClientLocalSocket::~CIpcClientLocalSocket()
{

}

InuDev::CIpcClient::EReciveMessageError InuDev::CIpcClientLocalSocket::ReceiveIpcMessage(std::list<std::shared_ptr<CIpcMessage>>& oMessage, unsigned long iTimeOut)
{
    std::vector<unsigned char> readResult;
    int readSize = mTcpListner->Read(readResult);
    if (readSize <= 0)
    {
        InuCommon::COsUtilities::sleep(1);
        InuCommon::CLogger::Write("Get zero size in client", InuCommon::CLogger::eInfo, INUSTREAMS_LOG_PREFIX);
        return CIpcClient::eDisconnection;
    }

    // Parse multiple messages
    size_t pos = 0;
    while (readSize > int(pos))
    {
    	//Assuming whole packets
    	uint32_t messageSize = *(uint32_t*)&readResult[pos];

        if (readSize >= int(messageSize))  // get one full message
        {
            //Deserialize one message at a time and add to the message list
            pos += sizeof(uint32_t);
            std::shared_ptr<CIpcMessage> newMessage = std::make_shared<CIpcMessage>(0,1);
            newMessage->Deserialize(std::vector<unsigned char>(&readResult[pos], &readResult[pos + messageSize]));
            oMessage.push_back(newMessage);
            pos += messageSize;
        }
        else
        {
			//LOG_DEBUG_STREAMS("Got part of a message !!! ");
            InuCommon::CLogger::Write("got part of a message", InuCommon::CLogger::eInfo, INUSTREAMS_LOG_PREFIX);
            return CIpcClient::eTimeout;
        }
        
    }

    return CIpcClient::eSuccess;
}

bool InuDev::CIpcClientLocalSocket::SendIpcMessage(const std::shared_ptr<CIpcMessage>& iMessage) const
{
    std::vector<unsigned char> temp;
    iMessage->Serialize(temp);

    InuCommon::WriteLock wLock(mSendLock); //protect the socket from multiple writes
    uint32_t messageSize = temp.size(); //add message size as header
    temp.insert(temp.begin(), (unsigned char*)&messageSize, (unsigned char*)&messageSize + sizeof(uint32_t));

    if ((mTcpServerConnector == nullptr) || (mTcpServerConnector->Write(temp) != temp.size()) )
    {
    	return false;//Write to local socket failed
        InuCommon::CLogger::Write("Write to local socket failed", InuCommon::CLogger::eInfo, INUSTREAMS_LOG_PREFIX);

    }

    return true;
}

bool InuDev::CIpcClientLocalSocket::StopListening(uint64_t iHolderSensorID)
{
    std::lock_guard<std::recursive_mutex> wLock(sConstructionLocker);

    if (!NeedToStopListening(iHolderSensorID))
    {
    	return true;
    }

	mTcpListner->Stop();
    bool ret = CIpcClient::StopListening(iHolderSensorID);
    InuCommon::CLogger::Write("Client Stop Listening", InuCommon::CLogger::eInfo, INUSTREAMS_LOG_PREFIX);

    mTcpServerConnector = nullptr;
    mIsStarted = false;
    return ret;
}

bool InuDev::CIpcClientLocalSocket::StartListening()
{
	if (mIsStarted)
    {
        return true;
    }
 	LOG_DEBUG_STREAMS(std::string("LocalSocket Handshake [1] Start client listening: ") + GetClientListenerName(mInstanceStr, InuCommon::COsUtilities::ProcessID()));
	mTcpListner->Start();
    int processID = InuCommon::COsUtilities::ProcessID();
    std::string commName = GetClientCommunicationName(mInstanceStr, InuCommon::COsUtilities::ProcessID());
    std::string listenerName = GetClientListenerName(mInstanceStr, InuCommon::COsUtilities::ProcessID());
    std::vector<unsigned char> writeData(listenerName.size() + commName.size() + 2 + sizeof(int32_t));

    //serialize PID and 2 connection strings
    *(int32_t*)&writeData[0] = processID;
    char* textBuffer = (char*)writeData.data() + sizeof(int32_t);
    ::strcpy(textBuffer, commName.c_str());
    ::strcpy(textBuffer + commName.size() + 1, listenerName.c_str());


	std::unique_ptr<InuCommon::CLocalSocketClientConnector> serviceCommunication;
	try
	{
		LOG_DEBUG_STREAMS("LocalSocket Handshake [2] Create connector to service: " + std::string(GetServerName(mInstanceStr)));
		serviceCommunication.reset( new InuCommon::CLocalSocketClientConnector(GetServerName(mInstanceStr)));
	}
	catch (...)
	{
		InuCommon::CLogger::Write("CIpcClientLocalSocket_" + mInstanceStr + " Failed to connect to client local socket.", InuCommon::CLogger::eError, INUSTREAMS_LOG_PREFIX);
		return false;
	}

    try
    {
		LOG_DEBUG_STREAMS("LocalSocket Handshake [3] Write IPC information to service: " + commName + " " + listenerName);
        if  (serviceCommunication->Write(writeData) != writeData.size()) //send "my" name
        {
            InuCommon::CLogger::Write("CIpcClientLocalSocket_" + mInstanceStr + " Failed to connect to client local socket. Size sent: " + std::to_string(writeData.size()), InuCommon::CLogger::eError, INUSTREAMS_LOG_PREFIX);
            return false;
        }
    }
    catch (...)
    {
        InuCommon::CLogger::Write("CIpcClientLocalSocket_" + mInstanceStr + " Failed to connect to client local socket." , InuCommon::CLogger::eError, INUSTREAMS_LOG_PREFIX);
        return false;
    }

    std::vector<unsigned char> ackMessage;
    mTcpListner->AcceptConnection(); //wait for service ack
	LOG_DEBUG_STREAMS("LocalSocket Handshake [9] Waiting for ack" );

	std::list<std::shared_ptr<CIpcMessage>> messageList;
    while (ReceiveIpcMessage(messageList, -1) != CIpcClient::eSuccess) { } //wait for actual message

	LOG_DEBUG_STREAMS("LocalSocket Handshake [10] Got ack from service" );
    try
    {
		LOG_DEBUG_STREAMS("LocalSocket Handshake [11] Client opening local socket to service:" + commName );
        mTcpServerConnector.reset(new InuCommon::CLocalSocketClientConnector(commName)); //connect to service communication socket
    }
    catch (...)
    {
        InuCommon::CLogger::Write("CIpcClientLocalSocket_" + mInstanceStr + " Failed to connect the service's client specific channel: " + commName, InuCommon::CLogger::eError, INUSTREAMS_LOG_PREFIX);
        mTcpServerConnector = nullptr;
        return false;
    }
    mIsStarted = CIpcClient::StartListening();
    return mIsStarted;
}

bool InuDev::CIpcClientLocalSocket::IsAlive()
{
    bool isAlive = mTcpListner->IsAlive();

    if (!isAlive)
    {
        mIsStarted = false;
    }
    return isAlive;
}

#endif

