#include "IpcClientMessageQueueWindows.h"

#include "CommonDefs.h"
#include "Logger.h"

#include <vector>
#include <string>

#include "boost/lexical_cast.hpp"
#include <boost/filesystem.hpp>
#include <boost/interprocess/ipc/message_queue.hpp>
#include <boost/date_time/posix_time/posix_time.hpp>

using namespace InuDev;
using namespace std;

#undef max

#define STOP_TIMEOUT 200
#ifdef _DEBUG
static const unsigned int          BASIC_TIMEOUT = 10000;
#else
static const unsigned int          BASIC_TIMEOUT = 1000;
#endif
//static const unsigned int          LONG_TIMEOUT = 60*BASIC_TIMEOUT;

CIpcClientMessageQueueWindows::CIpcClientMessageQueueWindows(const std::string& instanceStr) :
    CIpcClientMessageQueue(instanceStr),
    mServiceMessageQueue(nullptr),
    mBlockingQueue(100)
{
    mSharedMemoryPool = CMemoryMapPool::Instance();
    mServiceMessageQueue = std::make_shared<BufferShmClient>(GetServiceQueueName().c_str(), IPC_SIZE);
}

bool  CIpcClientMessageQueueWindows::SendIpcMessage(const std::shared_ptr<CIpcMessage>& iMessage) const
{
    if (!mIsStarted)
    {
        return false;
    }

    vector<unsigned char> temp;
    iMessage->Serialize(temp);
    bool messageSent = true;
    try
    {
        boost::posix_time::ptime posixTimeout = boost::posix_time::ptime(boost::posix_time::microsec_clock::universal_time() + boost::posix_time::milliseconds(BOOST_INTERPROCESS_TIMEOUT_WHEN_LOCKING_DURATION_MS));
        if (mServiceMessageQueue == nullptr)
        {
            InuCommon::CLogger::Write(std::string("CIpcClientMessageQueueWindows::SendIpcMessage" + mInstanceStr + ": ServiceMessageQueue is null"), InuCommon::CLogger::eError, INUSTREAMS_LOG_PREFIX);
        }
        else
        {
           // cout << "Sending message" << endl;
            mServiceMessageQueue->write(&temp[0], (unsigned int)(temp.size()));
            if (!messageSent)
            {
                InuCommon::CLogger::Write(std::string("CIpcClientMessageQueueWindows::SendIpcMessage : timed_send() failed. Queue might be full"), InuCommon::CLogger::eError, INUSTREAMS_LOG_PREFIX);
            }
        }
    }
    catch(boost::interprocess::interprocess_exception ex)
    {
        InuCommon::CLogger::Write(std::string("CIpcClientMessageQueueWindows::SendIpcMessage : Exception while writing to message_queue (boost): ") + ex.what(), InuCommon::CLogger::eError, INUSTREAMS_LOG_PREFIX);
    }
    catch (std::exception ex)
    {
        InuCommon::CLogger::Write(std::string("CIpcClientMessageQueueWindows::SendIpcMessage : Exception while writing to message_queue : ") + ex.what(), InuCommon::CLogger::eError, INUSTREAMS_LOG_PREFIX);
    }
    return messageSent;
}

CIpcClient::EReciveMessageError  CIpcClientMessageQueueWindows::ReceiveIpcMessage(std::list<std::shared_ptr<CIpcMessage>>& oMessage, unsigned long iTimeOut)
{
    boost::posix_time::ptime posixTimeout = boost::posix_time::ptime(boost::posix_time::microsec_clock::universal_time() + boost::posix_time::milliseconds(iTimeOut));

    do
    {
        bool recieveSucceed = false;
        try
        {
            /*Blocks until received*/
            mBlockingQueue.pop(mMessageBuff);
            recieveSucceed = true;
            // if(recieveSucceed )
            //     std::cout << "Received message" << endl;
       
        }
        catch (boost::interprocess::interprocess_exception ex)
        {
            LOG_ERROR(std::string("CIpcServerMessageQueue::ReceiveIpcMessage : Exception while trying to recieve from message_queue (boost) : ") + ex.what());
            mConnectionFailureCounts++;
            continue;
        }
        catch (std::exception ex)
        {
            LOG_ERROR(std::string("CIpcClientMessageQueueWindows::ReceiveIpcMessage : Exception while trying to recieve from message_queue : ") + ex.what());
            // Maybe we should return here disconnection, should be checked before change
            mConnectionFailureCounts++;
            continue;
        }

        if (!recieveSucceed)
        {
            mConnectionFailureCounts++;
        }
        else
        {
            mConnectionFailureCounts = 0;

            bool gotMoreMessages = true;
            static size_t messageQueueStopSize = size_t(MESSAGE_QUEUE_SIZE*1.5 + 0.5); //Stop and handle the messages if we've already read more than a full queue;
            while (gotMoreMessages)
            {
                // Deserialize the message and add it to the output message list

                std::shared_ptr<CIpcMessage> newMessage = std::make_shared<CIpcMessage>(0, 1);

                newMessage->Deserialize(mMessageBuff);
                oMessage.push_back(newMessage);

                if (oMessage.size() == messageQueueStopSize)
                {
                    // Don't read more messages, queue is full
                    break;
                }

                try
                {
                    gotMoreMessages = mBlockingQueue.try_pop(mMessageBuff);
                }
                catch (boost::interprocess::interprocess_exception ex)
                {
                    InuCommon::CLogger::Write(std::string("CIpcServerMessageQueue::ReceiveIpcMessage : Exception while trying to recieve from message_queue (boost) : ") + ex.what(), InuCommon::CLogger::eError, INUSTREAMS_LOG_PREFIX);
                    break;
                }
                catch (std::exception ex)
                {
                    InuCommon::CLogger::Write(std::string("CIpcClientMessageQueueWindows::ReceiveIpcMessage : Exception while trying to recieve from message_queue : ") + ex.what(), InuCommon::CLogger::eError, INUSTREAMS_LOG_PREFIX);
                    break;
                }
            }

            // Message was received, no need to wait
            break; 
        } 

        // We don't send timeout in case of failure because even when the service is disconnected we receive timeout
        // The caller application will indicates 3 subsequent failures as service disconnected. 
        // This is the same logic as was before making this change. 
    } while (++mConnectionFailureCounts < CLEANUP_INTERVAL);

    if (mConnectionFailureCounts > 0)
    {
        mConnectionFailureCounts = 0;
        if (!IsAlive())
        {
            return eDisconnection;
        }
        return eUnknownFailure;
    }

    return eSuccess;
}


bool InuDev::CIpcClientMessageQueueWindows::StartListening()
{
    InuCommon::WriteLock wLock(sStateLock);
    if (mIsStarted )
    {
        return true;
    }

    mConnectionFailureCounts = 0;

    GetServiceProcessID(); // Get the pID of the current service we attached to
    if (mServicePid == std::numeric_limits<uint32_t>::max() ) //check if we found the service
    {
        InuCommon::CLogger::Write("CIPCClientMessageQueueWindows_"+  mInstanceStr + " Failed to connect to the service - Couldn't find process", InuCommon::CLogger::eError, INUSTREAMS_LOG_PREFIX);
        return false;
    }

    // Let the service start the IPC server (important when Service is started after the client)
    InuCommon::COsUtilities::sleep(100);
      
    for(int i = 0; i < NUMBER_IPC_ROUND_ROBIN_QUEUES; i++)
    {
        std::string clientQueueName = std::string(CLIENTS_QUEUE_NAME) + std::to_string(CIpcMessage::PID) + "_" + mInstanceStr + "_C" + std::to_string(i);
        auto IPC_Entry = std::make_shared< BufferShmServer>(clientQueueName.c_str(), IPC_SIZE, mBlockingQueue);
        this->mClientMessageQueue[i] =  IPC_Entry;
        //std::cout << "Creating IPC Client with name: " << clientQueueName << std::endl;
    } 

    mIsStarted = CIpcClient::StartListening();

    return mIsStarted;
}

bool InuDev::CIpcClientMessageQueueWindows::StopListening(uint64_t iHolderSensorID)
{
    bool ret(true);

    // Must be here in order to prevent deadlock
    std::lock_guard<std::recursive_mutex> wListenerLock(sConstructionLocker);

    InuCommon::WriteLock wLock(sStateLock);
    if (!mServiceMessageQueue)
    {
        return ret;
    }

    if (!NeedToStopListening(iHolderSensorID))
    {
        return ret;
    }

    std::shared_ptr<std::vector<unsigned char>> ioData(new std::vector<unsigned char>());
    std::shared_ptr<CIpcMessage> cleanProcessIPCMessage(0);
    std::shared_ptr<void> event(InuCommon::COsUtilities::EventCreate(), InuCommon::COsUtilities::EventDestroy);

	if (!Send(CIpcMessage::eInuSensor, CIpcMessage::eCleanUpProcess, ioData, event.get(), std::weak_ptr<IReleaseShareMemeory>(), 0, CIpcMessage::ChannelIDType(), iHolderSensorID, cleanProcessIPCMessage))
	{
	    LOG_ERROR_STREAMS("Could not send eCleanUpProcess message");
	}

    mIsStarted = false;

    ret = CIpcClient::StopListening(iHolderSensorID);

    std::string clientQueueName = std::string(CLIENTS_QUEUE_NAME) + std::to_string(CIpcMessage::PID) + "_" + mInstanceStr;
    interop_message_queue::remove(clientQueueName.c_str()); //Close the process message queue
    mServiceMessageQueue.reset(); //Close the services message queue

    mSharedMemoryPool->Clear();

    return true;
}
