#include "IpcClientMessageQueue.h"

#include "CommonDefs.h"
#include "Logger.h"

#include "General/BaseStreamImp.h"

#include <vector>
#include <string>

#include "boost/lexical_cast.hpp"
#include <boost/filesystem.hpp>
#include <boost/interprocess/ipc/message_queue.hpp>
#include <boost/thread/locks.hpp>


using namespace InuDev;
using namespace std;

#undef max

#define STOP_TIMEOUT 200

InuCommon::BLock CIpcClientMessageQueue::sStateLock;

CIpcClientMessageQueue::CIpcClientMessageQueue(const std::string& instanceStr) :
    CIpcClient(),
    mMessageBuff(MESSAGE_BUFFER_SIZE) ,
    mIsStarted(false),
    mInstanceStr(instanceStr),
    mConnectionFailureCounts(0)
{
    mSharedMemoryPool = CMemoryMapPool::Instance();
}


CIpcClientMessageQueue::~CIpcClientMessageQueue()
{
    StopListening(0);
}


bool  CIpcClientMessageQueue::SendIpcMessage(const std::shared_ptr<CIpcMessage>& iMessage) const
{
    if (!mIsStarted)
    {
        return false;
    }

    vector<unsigned char> temp;
    iMessage->Serialize(temp);
    bool messageSent = false;
    try
    {
        boost::posix_time::ptime posixTimeout = boost::posix_time::ptime(boost::posix_time::microsec_clock::universal_time() + boost::posix_time::milliseconds(BOOST_INTERPROCESS_TIMEOUT_WHEN_LOCKING_DURATION_MS));
        if (mServiceMessageQueue == nullptr)
        {
            InuCommon::CLogger::Write(std::string("CIpcClientMessageQueue::SendIpcMessage" + mInstanceStr + ": ServiceMessageQueue is null"), InuCommon::CLogger::eError, INUSTREAMS_LOG_PREFIX);
        }
        else
        {
            messageSent = mServiceMessageQueue->timed_send(&temp[0], (unsigned int)(temp.size()), 0, posixTimeout);
            if (!messageSent)
            {
                InuCommon::CLogger::Write(std::string("CIpcClientMessageQueue::SendIpcMessage : timed_send() failed. Queue might be full"), InuCommon::CLogger::eError, INUSTREAMS_LOG_PREFIX);
            }
        }
    }
    catch(boost::interprocess::interprocess_exception& ex)
    {
        InuCommon::CLogger::Write(std::string("CIpcClientMessageQueue::SendIpcMessage : Exception while writing to message_queue (boost): ") + ex.what(), InuCommon::CLogger::eError, INUSTREAMS_LOG_PREFIX);
    }
    catch (std::exception& ex)
    {
        InuCommon::CLogger::Write(std::string("CIpcClientMessageQueue::SendIpcMessage : Exception while writing to message_queue : ") + ex.what(), InuCommon::CLogger::eError, INUSTREAMS_LOG_PREFIX);
    }
    return messageSent;
}

CIpcClient::EReciveMessageError  CIpcClientMessageQueue::ReceiveIpcMessage(std::list<std::shared_ptr<CIpcMessage>>& oMessage, unsigned long iTimeOut)
{
    auto curTime = InuCommon::COsUtilities::GetTimeHighRes(InuCommon::COsUtilities::eMilli);
    if ((curTime - mLastKeepAliveTime) > (CBaseStreamImp::BASIC_TIMEOUT / 2))
    {
        // At first, send keep alive message to the service
        std::shared_ptr<CIpcMessage> message = make_shared< CIpcMessage>(CIpcMessage::eController, CIpcMessage::eKeepAlive, nullptr, 0, 0, 0);
        if (!SendIpcMessage(message))
        {
            LOG_ERROR("Failed to send keep alive message");
        }
        mLastKeepAliveTime = curTime;
    }

    interop_message_queue::size_type recvdSize;
    unsigned int msgPriority;
    boost::posix_time::ptime posixTimeout = boost::posix_time::ptime(boost::posix_time::microsec_clock::universal_time() + boost::posix_time::milliseconds(iTimeOut));

    unsigned int recieveFailureCounter = 0;
    do
    {
        bool recieveSucceed = false;
        try
        {
            recieveSucceed = mClientMessageQueue->timed_receive(&mMessageBuff[0], MESSAGE_BUFFER_SIZE, recvdSize, msgPriority, posixTimeout);
        }
        catch (boost::interprocess::interprocess_exception& ex)
        {
            LOG_ERROR(std::string("CIpcServerMessageQueue::ReceiveIpcMessage : Exception while trying to recieve from message_queue (boost) : ") + ex.what());
            mConnectionFailureCounts++;
            continue;
        }
        catch (std::exception& ex)
        {
            LOG_ERROR(std::string("CIpcClientMessageQueue::ReceiveIpcMessage : Exception while trying to recieve from message_queue : ") + ex.what());
            // Maybe we should return here disconnection, should be checked before change
            mConnectionFailureCounts++;
            continue;
        }

        if (!recieveSucceed)
        {
            recieveFailureCounter++;
        }
        else
        {
            mConnectionFailureCounts = recieveFailureCounter = 0;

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
                    gotMoreMessages = mClientMessageQueue->try_receive(&mMessageBuff[0], MESSAGE_BUFFER_SIZE, recvdSize, msgPriority);
                }
                catch (boost::interprocess::interprocess_exception& ex)
                {
                    InuCommon::CLogger::Write(std::string("CIpcServerMessageQueue::ReceiveIpcMessage : Exception while trying to recieve from message_queue (boost) : ") + ex.what(), InuCommon::CLogger::eError, INUSTREAMS_LOG_PREFIX);
                    break;
                }
                catch (std::exception& ex)
                {
                    InuCommon::CLogger::Write(std::string("CIpcClientMessageQueue::ReceiveIpcMessage : Exception while trying to recieve from message_queue : ") + ex.what(), InuCommon::CLogger::eError, INUSTREAMS_LOG_PREFIX);
                    break;
                }
            }

            // Message was received, no need to wait
            break; 
        } 

        // We don't send timeout in case of failure because even when the service is disconnected we receive timeout
        // The caller application will indicates 3 subsequent failures as service disconnected. 
        // This is the same logic as was before making this change. 
    } while (recieveFailureCounter < CLEANUP_INTERVAL);

    if (mConnectionFailureCounts > DISCONNECTION_COUNT)
    {
        mConnectionFailureCounts = 0;
        return eUnknownFailure;
    }

    if (recieveFailureCounter > 0)
    {
        if (!IsAlive())
        {
            return eDisconnection;
        }
        return eUnknownFailure;
    }

    return eSuccess;
}

bool CIpcClientMessageQueue::IsAlive()
{
    bool isAlive = InuCommon::COsUtilities::IsProcessRunning(mServicePid);

    if (!isAlive)
    {
        mIsStarted = false;
    }

    return isAlive;
}

bool InuDev::CIpcClientMessageQueue::StartListening()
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
        InuCommon::CLogger::Write("CIpcClientMessageQueue_"+  mInstanceStr + " Failed to connect to the service - Couldn't find process", InuCommon::CLogger::eError, INUSTREAMS_LOG_PREFIX);
        return false;
    }

    // Let the service start the IPC server (important when Service is started after the client)
    InuCommon::COsUtilities::sleep(100);

    std::string flagName = std::string(SERVICES_QUEUE_NAME) + "." + std::to_string((long long)mServicePid);

#ifdef _WIN32
    std::string sharedMemoryFileTempDir;
#if defined(BOOST_VERSION) && (BOOST_VERSION > 105500)
    boost::interprocess::ipcdetail::get_shared_dir(sharedMemoryFileTempDir);
#else
    boost::interprocess::ipcdetail::tmp_folder(sharedMemoryFileTempDir);
#endif
    boost::filesystem::path checkFlag = sharedMemoryFileTempDir;
    checkFlag /= flagName;
    if (!boost::filesystem::exists(checkFlag))//check if the service is ready (checkflag file exists)
    {
        InuCommon::CLogger::Write("CIpcClientMessageQueue_"+  mInstanceStr + " Failed to connect to the service - Flag not ready yet", InuCommon::CLogger::eError, INUSTREAMS_LOG_PREFIX);
        return false;
    }
#else

    try
    {
        boost::interprocess::shared_memory_object testFlag(boost::interprocess::open_only, flagName.c_str(), boost::interprocess::read_only);
    }
    catch(...)
    {
        InuCommon::CLogger::Write("CIpcClientMessageQueue_"+  mInstanceStr + " Failed to connect to the service - Flag not ready yet", InuCommon::CLogger::eError, INUSTREAMS_LOG_PREFIX);
        return false;
    }
#endif
    try
    {
        mServiceMessageQueue = std::make_shared<interop_message_queue>(boost::interprocess::open_only, GetServiceQueueName().c_str());
    }
    catch(boost::interprocess::interprocess_exception& ex)
    {
        InuCommon::CLogger::Write("CIpcClientMessageQueue_"+  mInstanceStr + " Failed to connect to service message queue. interprocess_exception:" + ex.what(), InuCommon::CLogger::eError, INUSTREAMS_LOG_PREFIX);
        return false;
    }
    catch(std::exception& ex)
    {
        InuCommon::CLogger::Write("CIpcClientMessageQueue_"+  mInstanceStr + " Failed to connect to service message queue." + ex.what(), InuCommon::CLogger::eError, INUSTREAMS_LOG_PREFIX);
        return false;
    }

    std::string clientQueueName = std::string(CLIENTS_QUEUE_NAME) + std::to_string(CIpcMessage::PID);
    interop_message_queue::remove(clientQueueName.c_str()); //Clean queue if needed;
    boost::interprocess::permissions perm;
    perm.set_unrestricted();

    try
    {
        mClientMessageQueue = std::make_shared<interop_message_queue>(boost::interprocess::create_only, clientQueueName.c_str(), MESSAGE_QUEUE_SIZE, MESSAGE_BUFFER_SIZE, perm);
        if (mClientMessageQueue == nullptr)
        {
            mServiceMessageQueue = nullptr;
            InuCommon::CLogger::Write("CIpcClientMessageQueue_"+  mInstanceStr + " Failed to create client message queue. " , InuCommon::CLogger::eError, INUSTREAMS_LOG_PREFIX);
            return false;
        }
    }
    catch(boost::interprocess::interprocess_exception& ex)
    {
        InuCommon::CLogger::Write("CIpcClientMessageQueue_"+  mInstanceStr + " Failed to connect to client message queue. interprocess_exception:" + ex.what(), InuCommon::CLogger::eError, INUSTREAMS_LOG_PREFIX);
        mServiceMessageQueue = nullptr;
        return false;
    }
    catch(std::exception& ex)
    {
        InuCommon::CLogger::Write("CIpcClientMessageQueue_"+  mInstanceStr + " Failed to connect to client message queue." + ex.what(), InuCommon::CLogger::eError, INUSTREAMS_LOG_PREFIX);
        mServiceMessageQueue = nullptr;
        return false;
    }

    mIsStarted = CIpcClient::StartListening();

    return mIsStarted;
}

bool InuDev::CIpcClientMessageQueue::StopListening(uint64_t iHolderSensorID)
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

    std::string clientQueueName = std::string(CLIENTS_QUEUE_NAME) + std::to_string(CIpcMessage::PID);
    interop_message_queue::remove(clientQueueName.c_str()); //Close the process message queue
    mServiceMessageQueue.reset(); //Close the services message queue

    mSharedMemoryPool->Clear();

    return true;
}

void InuDev::CIpcClientMessageQueue::GetServiceProcessID()
{
#ifdef _WIN32
    std::string processName(DEFAULT_SERVICE_NAME + mInstanceStr + ".exe");
    std::string oldProcessName("IAFServices.exe");
    mServicePid = InuCommon::COsUtilities::IsProcessRunning(processName)  ? InuCommon::COsUtilities::GetProcessID(processName) : InuCommon::COsUtilities::GetProcessID(oldProcessName);

#elif __ANDROID__
    std::string processName(DEFAULT_SERVICE_NAME);
    std::string androidService("com.inuitive.InuService");
    androidService += mInstanceStr;

    mServicePid = InuCommon::COsUtilities::IsProcessRunning(androidService)  ? InuCommon::COsUtilities::GetProcessID(androidService) : InuCommon::COsUtilities::GetProcessID(processName);
#else

    std::string processName(DEFAULT_SERVICE_NAME + mInstanceStr);
    mServicePid = InuCommon::COsUtilities::GetProcessID(processName);
#endif
}

