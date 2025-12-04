#include "UserDefinedStreamImp.h"
#include "General/GeneralFrameImp.h"
#include "Logger.h"
#include "MemoryAllocators.h"
#include "General/StreamsConfigParams.h"
#include "AI/GeneralCnnFrameImp.h"


#if (defined(_MSC_VER) && (_MSC_VER <1700)) //Visual studio version before 2012
#pragma warning(disable:4482)
#endif

using namespace InuDev;
using namespace std;


//////////////////////////////////////////////////////////////////////
//                      CLASS IMPLEMENTATION                        //
//////////////////////////////////////////////////////////////////////

CUserDefinedStreamImp::CUserDefinedStreamImp(std::weak_ptr<CInuSensorImp> iSensor, CIpcMessage::ChannelIDType iChannelID) :
    CBaseStreamImp(iSensor, iChannelID),
    CUserDefinedStream(),
    mPoolSize(0)
{
    mEventBufferSize = CStreamsConfigParams::GetTheInstance().mUserDefined.mMemoryPoolSize;
}

CUserDefinedStreamImp::~CUserDefinedStreamImp()
{
    Stop();
    Terminate();
}

CInuError CUserDefinedStreamImp::Init()
{
    CInuError ret=eStatusOK;
    mPoolSize=0;
    ret = BaseInit();
    return ret;
}

CInuError CUserDefinedStreamImp::Terminate()
{
    CInuError ret=eStatusOK;
    ret = BaseTerminate();
    return ret;
}


CInuError CUserDefinedStreamImp::Start()
{
    CInuError ret=eStatusOK;
    ret = BaseStart();
    return ret;
}



CInuError CUserDefinedStreamImp::Register(CallbackFunction iCallback, unsigned int iTimeout)
{
    return SetCallbackAndStartAquisition(iCallback, iTimeout);
}

CInuError CUserDefinedStreamImp::Stop()
{
    CInuError ret=eStatusOK;
    ret = BaseStop();
    return ret;
}

CInuError CUserDefinedStreamImp::Write(const unsigned char* iBuffer, unsigned int iBufferLen)
{
    if (mPoolSize < iBufferLen)
    {
        mPoolSize = iBufferLen;
        CGeneralFrameImp  generlprototype(iBufferLen);

        EPoolMemoryType memoryType = SerializationType() == ESerializationType::eSharedMemory ? eSharedMemoryPool : eHeapMemoryPool;
        EAllocationStrategies allocationStrategies = EAllocationStrategies::eReuseOldestBuffer;
        if (CStreamsConfigParams::GetTheInstance().mGeneral.mAllocationType)
        {
            allocationStrategies = EAllocationStrategies::eDropFrames;
        }

        //create a new memory pool with a unique ID (could be multiple CUserDefinedStream instances)
        //May cause race conditions on the user side when trying to write from multiple instances and threads
        mIPCMemoryPool = nullptr; //destroy the old pool before creating a new one.
        mIPCMemoryPool = GetMemoryPool<CGeneralFrameImp>(memoryType, allocationStrategies,
			"InuDev_UserDefinedStream" + std::to_string(uint64_t(this)) + std::to_string(uint64_t(mPoolSize)) + "_" +
			std::to_string(uint64_t(InuCommon::COsUtilities::ProcessID())),
            CStreamsConfigParams::GetTheInstance().mUserDefined.mMemoryPoolSize, iBufferLen);
        mIPCMemoryPool->Init(&generlprototype);
    }
    std::shared_ptr<CBaseFrameImp> oOuputStream = mIPCMemoryPool->Allocate();
    if (oOuputStream == nullptr)
    {
        RETURN_EXCEPT_STREAMS(eBufferAllocationException);
    }
    shared_ptr<CGeneralFrameImp> holder = static_pointer_cast<CGeneralFrameImp>(oOuputStream);
    holder->Valid=true;
    InuCommon::COsUtilities::memcpy(holder->GetData(),iBufferLen,iBuffer,iBufferLen); //copy buffer data to shared memory
    shared_ptr<vector<unsigned char>>  data(new vector<unsigned char>());
    holder->SetBufferSize(iBufferLen);
    holder->Serialize(*data, SerializationType(), CIpcMessage::CURRENT_VERSION_NUMBER); //Serialization depends on the IPC type.
    holder->HoldOnBuffer();
    CInuError ret = InvokeServer(GetServiceType(), CIpcMessage::eWrite, LONG_TIMEOUT, data);
    return ret;
}


CInuError CUserDefinedStreamImp::Control(const unsigned char* iBuffer, unsigned int iBufferLen)
{
    return WriteGeneralUserDefinedFrame(iBuffer, iBufferLen, CIpcMessage::eControl);
}


CInuError CUserDefinedStreamImp::GetFrame(std::shared_ptr<const CGeneralFrame>& iFrame, unsigned int iTimeout)
{
    if (mState != eStarted)
    {
        return eStreamWrongState;
    }

    StartServiceAcquisition();

    shared_ptr<vector<unsigned char>>  data(new vector<unsigned char>(sizeof(EventPumpParams)));
    CInuError ret=InvokeServer(GetServiceType(), CIpcMessage::ePumpStream, iTimeout, data);
    if (ret == eOK)
    {
        CSerializationParams params(mMemoryMappedArea);

        CGeneralFrameImp* temp = new CGeneralFrameImp;
        temp->Deserialize(*data, params);
        iFrame = std::shared_ptr<CGeneralFrame>(temp, CBaseFrameImp::CBaseFramedeleter(shared_from_this()));
        if (!iFrame->Valid)
        {
            ret = eInvalidFrame;
        }
    }
    return ret;
}

void CUserDefinedStreamImp::ReleaseSM(const std::shared_ptr<CIpcMessage> iMessage)
{
    const std::vector<InuDev::byte>& iBuffer = *iMessage->GetSharedClientData();
    CBaseFrameImp*  actualFrameSharePtr = Deserialize(iBuffer);
    actualFrameSharePtr->ReleaseBuffer(GetMemoryMappedName());
    LOG_INFO("release after drop frame");
}

CInuError CUserDefinedStreamImp::WriteData(const std::string& iStreamer, const CCnnImageDescriptor& iImageDescriptor, const unsigned char* iBuffer, unsigned int iBufferLen, int32_t iFrameId)
{
    return WriteGeneralUserDefinedFrame(iBuffer, iBufferLen, CIpcMessage::eWriteData, iFrameId, iStreamer, iImageDescriptor);
}


CInuError CUserDefinedStreamImp::WriteGeneralUserDefinedFrame(const unsigned char* iBuffer, unsigned int iBufferLen, CIpcMessage::EOperationType msgCode, int32_t iFrameId, const std::string& iStreamer, const CImageDescriptor& iImageDescriptor)
{
    //create/recreate the memory pool
    if (mPoolSize < iBufferLen)
    {
        mPoolSize = iBufferLen;
        CGeneralCnnFrameImp  generlprototype(iBufferLen);

        EPoolMemoryType memoryType = SerializationType() == ESerializationType::eSharedMemory ? eSharedMemoryPool : eHeapMemoryPool;
        EAllocationStrategies allocationStrategies = EAllocationStrategies::eReuseOldestBuffer;
        if (CStreamsConfigParams::GetTheInstance().mGeneral.mAllocationType)
        {
            allocationStrategies = EAllocationStrategies::eDropFrames;
        }

        mIPCMemoryPool = nullptr; //destroy the old pool before creating a new one.
        mIPCMemoryPool = GetMemoryPool<CGeneralCnnFrameImp>(memoryType, allocationStrategies,
            "InuDev_UserDefinedStream" + std::to_string(uint64_t(this)) + std::to_string(uint64_t(mPoolSize)) + "_" +
            std::to_string(uint64_t(InuCommon::COsUtilities::ProcessID())),
            CStreamsConfigParams::GetTheInstance().mCNN.mMemoryPoolSize, iBufferLen);
        mIPCMemoryPool->Init(&generlprototype);
    }

    //allocate a frame
    std::shared_ptr<CBaseFrameImp> allocatedBuffer = mIPCMemoryPool->Allocate();
    if (allocatedBuffer == nullptr)
    {
        RETURN_EXCEPT_STREAMS(eBufferAllocationException);
    }
    shared_ptr<CGeneralCnnFrameImp> holder = dynamic_pointer_cast<CGeneralCnnFrameImp>(allocatedBuffer);
    holder->Valid = true;
    InuCommon::COsUtilities::memcpy(holder->GetData(), iBufferLen, iBuffer, iBufferLen); //copy buffer data to shared memory

    //set members serialize the object and send (InvokeServer)
    shared_ptr<vector<unsigned char>>  data(new vector<unsigned char>());
    holder->SetBufferSize(iBufferLen);
    holder->SetImageDescriptor(iImageDescriptor);
    holder->SetFrameId(iFrameId);
    holder->SetStreamerName(iStreamer);
    holder->Serialize(*data, SerializationType(), CIpcMessage::CURRENT_VERSION_NUMBER); //Serialization depends on the IPC type.
    holder->HoldOnBuffer();
    CInuError ret = InvokeServer(GetServiceType(), msgCode, LONG_TIMEOUT, data);

    return ret;
}

CInuError CUserDefinedStreamImp::GetFrame(std::shared_ptr<const CBaseFrame>& oFrame, unsigned int iTimeout /*= CBaseStream::FPS_BASED_TIMEOUT*/)
{
    std::shared_ptr<const CGeneralFrame> frame;
    CInuError res = GetFrame(frame, iTimeout);
    {
        oFrame = frame;
    }
    return res;
}

CInuError CUserDefinedStreamImp::Register(CBaseStream::CallbackFunction iCallback, unsigned int iTimeout/* = CBaseStream::FPS_BASED_TIMEOUT*/)
{
    return SetCallbackAndStartAquisition(iCallback, iTimeout);
}

