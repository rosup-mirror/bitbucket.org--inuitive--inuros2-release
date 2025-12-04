#include "CnnStreamImp.h"
#include "GeneralCnnFrameImp.h"
#include "CnnFrameImp.h"
#include "Logger.h"
#include "IAFExceptions.h"
#include "SerializableImpl.h"
#include "General/StreamsConfigParams.h"

using namespace InuDev;
using namespace std;

//
// CCnnStreamImp
//
//////////////////////////////////////////////////////////////////////////////

CCnnStreamImp::~CCnnStreamImp()
{
    Stop();
    Terminate();
}

CInuError CCnnStreamImp::Init()
{
    CInuError ret=eStatusOK;
    mPoolSize = 0;
    ret = BaseInit();
    return ret;
}

CInuError CCnnStreamImp::Terminate()
{
    CInuError ret=eStatusOK;
    ret = BaseTerminate();
    return ret;
}

CInuError CCnnStreamImp::Start()
{
    CInuError ret=eStatusOK;
    ret = BaseStart();
    return ret;
}

CInuError CCnnStreamImp::StartNetwork(const std::string& iNetworkID, const std::string& iNetworkNodeName)
{
    CInuError ret = eStatusOK;

    std::vector<unsigned char> bytes;
    //SerializeStartParams(bytes, iStartParams);
    SerializeStartParams(bytes, iNetworkID, iNetworkNodeName);

    shared_ptr<vector<unsigned char>> data(new vector<unsigned char>(bytes));
    ret = InvokeServer(GetServiceType(), CIpcMessage::eStartNetwork, LONG_TIMEOUT, data);

    return ret;
}


CInuError CCnnStreamImp::StopNetwork()
{
    CInuError ret = eStatusOK;

    //shared_ptr<vector<unsigned char>> data(new vector<unsigned char>(bytes);
    shared_ptr<vector<unsigned char>> data;
    ret = InvokeServer(GetServiceType(), CIpcMessage::eStopNetwork, LONG_TIMEOUT, data);

    return ret;
}

CInuError CCnnStreamImp::Register(CallbackFunction iCallback, unsigned int iTimeout)
{
    return SetCallbackAndStartAquisition(iCallback, iTimeout);
}

CInuError CCnnStreamImp::Stop()
{
    CInuError ret=eStatusOK;
    ret = BaseStop();
    return ret;
}

CInuError CCnnStreamImp::GetFrame(std::shared_ptr<const CCnnFrame>& iCnnFrame, unsigned int iTimeout)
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

        CCnnFrameImp* temp = new CCnnFrameImp;
        temp->Deserialize(*data, params);
        iCnnFrame = std::shared_ptr<CCnnFrame>(temp, CBaseFrameImp::CBaseFramedeleter(shared_from_this()));
    }

    return ret;
}


CInuError CCnnStreamImp::WriteGeneralCnnFrame(const std::string& iStreamer, const CCnnImageDescriptor& iImageDescriptor, const unsigned char* iBuffer,
    unsigned int iBufferLen, CIpcMessage::EOperationType msgCode, int32_t iFrameId)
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
            "InuDev_CCnnStream" + std::to_string(uint64_t(this)) + std::to_string(uint64_t(mPoolSize)) + "_" +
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

CInuError CCnnStreamImp::WriteData(const std::string& iStreamer, const CCnnImageDescriptor& iImageDescriptor, const unsigned char* iBuffer, unsigned int iBufferLen, int32_t iFrameId)
{
    return WriteGeneralCnnFrame(iStreamer, iImageDescriptor, iBuffer, iBufferLen, CIpcMessage::eWriteData, iFrameId);
}


CInuError CCnnStreamImp::DeserializeStartParams(std::string& iNetworkID, std::string& iNetworkNodeName, const std::vector<InuDev::byte>& iBuffer)
{
    size_t pos(0);

    uint32_t versionNumber(0);
    bool result = CopyFromBuffer(iBuffer, pos, sizeof(versionNumber), &versionNumber);

    uint32_t strLen(0);
    result = result && CopyFromBuffer(iBuffer, pos, sizeof(strLen), &strLen);
    iNetworkID.resize(strLen);
    result = result && CopyFromBuffer(iBuffer, pos, strLen, &(iNetworkID[0]));

    result = result && CopyFromBuffer(iBuffer, pos, sizeof(strLen), &strLen);
    iNetworkNodeName.resize(strLen);
    result = result && CopyFromBuffer(iBuffer, pos, strLen, &(iNetworkNodeName[0]));

    return result ? eStatusOK : eSerializationException;
}

CInuError CCnnStreamImp::SerializeStartParams(std::vector<InuDev::byte>& oBuffer, const std::string& iNetworkID, const std::string& iNetworkNodeName)
{
    size_t pos = oBuffer.size();

    size_t length(pos +
        sizeof(uint32_t) + // version number
        sizeof(uint32_t) + iNetworkID.size() + // Network ID
        sizeof(uint32_t) + iNetworkNodeName.size()); // Network Node Name

    oBuffer.resize(length);

    char* place = COPY_TO_PLACE(CIpcMessage::CURRENT_VERSION_NUMBER, &oBuffer[pos]);

    uint32_t strLen(uint32_t(iNetworkID.size()));
    place = COPY_TO_PLACE(strLen, place);
    InuCommon::COsUtilities::memcpy(place, strLen, &iNetworkID[0], strLen);
    place += strLen;

    strLen = uint32_t(iNetworkNodeName.size());
    place = COPY_TO_PLACE(strLen, place);
    InuCommon::COsUtilities::memcpy(place, strLen, &iNetworkNodeName[0], strLen);
    place += strLen;

    return eStatusOK;
}

void CCnnStreamImp::ReleaseSM(const std::shared_ptr<CIpcMessage> iMessage)
{
    const std::vector<InuDev::byte>& iBuffer = *iMessage->GetSharedClientData();
    CBaseFrameImp*  actualFrameSharePtr = Deserialize(iBuffer);
    actualFrameSharePtr->ReleaseBuffer(GetMemoryMappedName());
    LOG_INFO("release after drop frame");
}

CInuError CCnnStreamImp::GetFrame(std::shared_ptr<const CBaseFrame>& oFrame, unsigned int iTimeout /*= CBaseStream::FPS_BASED_TIMEOUT*/)
{
    std::shared_ptr<const CCnnFrame> frame;
    CInuError res = GetFrame(frame, iTimeout);
    {
        oFrame = frame;
    }
    return res;
}

CInuError CCnnStreamImp::Register(CBaseStream::CallbackFunction iCallback, unsigned int iTimeout /*= CBaseStream::FPS_BASED_TIMEOUT*/)
{
    return SetCallbackAndStartAquisition(iCallback, iTimeout);
}