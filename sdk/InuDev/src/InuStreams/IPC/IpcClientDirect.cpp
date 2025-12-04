#include "IpcClientDirect.h"
#include "Logger.h"
#include "IAFExceptions.h"

using namespace InuDev;
using namespace std;

//Naive implementation, hold pointer to Ipc Client. Should be only one...

std::shared_ptr<CIpcClientDirect>  CIpcClientDirect::sTheInstance = nullptr;

CIpcClientDirect::CIpcClientDirect():
CIpcClient(),
mMessagesEvent(NULL)
#ifdef _WIN32
,mStopFuncPtr(nullptr),
mStartFuncPtr(nullptr)
#endif
{
}

CIpcClientDirect::~CIpcClientDirect()
{
    try
    {
        InuCommon::COsUtilities::EventCancel(mMessagesEvent);
        StopListening(0);
        InuCommon::COsUtilities::EventDestroy(mMessagesEvent);
    }            
    catch (CInuException&) { 
    } 
    catch (std::exception& error) { 
        InuCommon::CLogger::Write(std::string("~CIpcClientDirect") + " : " + error.what(), InuCommon::CLogger::eWarning, INUSTREAMS_LOG_PREFIX); 
    } 
    catch (...) { 
        InuCommon::CLogger::Write("~CIpcClientDirect" , InuCommon::CLogger::eWarning, INUSTREAMS_LOG_PREFIX); 
    }
}

bool  CIpcClientDirect::SendIpcMessage(const std::shared_ptr<CIpcMessage>& iMessage) const
{
      
    mServerFuncPtr(reinterpret_cast<unsigned char*>(const_cast<std::shared_ptr<CIpcMessage>*>(&iMessage)), 0);
    return true;
}

CIpcClient::EReciveMessageError  CIpcClientDirect::ReceiveIpcMessage(std::list<std::shared_ptr<CIpcMessage>>& oMessage, unsigned long iTimeOut)
{
//     PopMessage(oMessage);
//     if (oMessage.size() == 0)
//     {
//         InuCommon::COsUtilities::EventWait(mMessagesEvent);
//         return false;
//     }

    return CIpcClient::eSuccess;
}

void InuDev::CIpcClientDirect::PushMessage(std::shared_ptr<CIpcMessage>& iMessage )
{
    list<std::shared_ptr<CIpcMessage>> localQueue;

    localQueue.push_back(iMessage);
  

    ProcessQueue(localQueue);

//     InuCommon::WriteLock wLocker(mMessagesLocker);
// 
//     //remove old ePumpStream messages if queue is too big
//     if (mMessages.size() > MAX_QUEUE_SIZE && iMessage->Operation() == CIpcMessage::ePumpStream)
//     {
//         assert(("IPC dropping frames due to queue size being to big!",false));
//         for (auto oldMessage = mMessages.begin(); oldMessage != mMessages.end(); oldMessage++)
//         {
//             if ((*oldMessage)->Operation() == CIpcMessage::ePumpStream)
//             {
//                 delete *oldMessage;
//                 mMessages.erase(oldMessage);
//                 break;
//             }
//         }
//     }
// 
//     //create a copy of the message
//     mMessages.push_back( new CIpcMessage(*iMessage)) ;
//     InuCommon::COsUtilities::EventSet(mMessagesEvent);
}

void InuDev::CIpcClientDirect::PopMessage(std::list<std::shared_ptr<CIpcMessage>>& oMessage )
{
    InuCommon::WriteLock wLocker(mMessagesLocker);
    oMessage.swap(mMessages);
}

bool InuDev::CIpcClientDirect::StartListening()
{
#ifdef _WIN32
    void* servicesLibrary = InuCommon::COsUtilities::LoadTheLibrary("InuService.dll");
#else
    void* servicesLibrary = InuCommon::COsUtilities::LoadTheLibrary("libInuService.so");
#endif

    if (servicesLibrary == nullptr)
    {
        return false;
    }

    mStartFuncPtr = (DllServerStart)InuCommon::COsUtilities::GetFunctionEntryPoint(servicesLibrary, "StartRunning");
    mStopFuncPtr = (DllServerStop)InuCommon::COsUtilities::GetFunctionEntryPoint(servicesLibrary, "StopRunning");
	if (mStartFuncPtr == nullptr)
    {
        return false;
    }
    
    mStartFuncPtr(0,nullptr,false);

    mServerFuncPtr = (ServerReceive)InuCommon::COsUtilities::GetFunctionEntryPoint(servicesLibrary, "ReceiveMessageFromClient");
    mMessagesEvent = InuCommon::COsUtilities::EventCreate();
    sTheInstance = std::dynamic_pointer_cast<CIpcClientDirect>(shared_from_this());

    mIsListening = true;
    return true;
}

bool InuDev::CIpcClientDirect::StopListening(uint64_t iHolderSensorID)
{
    std::lock_guard<std::recursive_mutex> wLock(sConstructionLocker);

#ifndef __ANDROID__
    if (mStopFuncPtr != nullptr)
    {
        mStopFuncPtr();
        mStopFuncPtr = nullptr;
    }
#endif

    bool result = true;
    if (mIsListening)
    {
        mIsListening = false;
        InuCommon::COsUtilities::EventCancel(mMessagesEvent);
        result = CIpcClient::StopListening(iHolderSensorID);

        // clear the client holder
        sTheInstance = nullptr;
    }

    return result;
}
