#include "DepthStreamImp.h"

#include "Image/ImageFrameImp.h"
#include "General/StreamsConfigParams.h"
#include "SerializableImpl.h"

using namespace InuDev;
using namespace std;

//////////////////////////////////////////////////////////////////////
//                      CLASS IMPLEMENTATION                        //
//////////////////////////////////////////////////////////////////////

InuDev::CDepthStreamImp::CDepthStreamImp(
    std::weak_ptr<CInuSensorImp> iSensor,
    CIpcMessage::ChannelIDType iChannelID
)
    : CDepthPropertiesImp(iSensor, iChannelID, CIpcMessage::EServiceType::eDepth)
{
    mEventBufferSize = CStreamsConfigParams::GetTheInstance().mDepth.mMemoryPoolSize;
}

CDepthStreamImp::~CDepthStreamImp()
{
    Stop();
    Terminate();
}

CInuError CDepthStreamImp::Init()
{
    return Init(EOutputFormat::eDefault, eDefaultPP, DEFAULT_CHANNEL_ID);
}

CInuError CDepthStreamImp::Start(bool iStartSensorControl)
{
    CInuError ret = eStatusOK;
    vector<unsigned char>* serializedData = new vector<unsigned char>();
    serializedData->push_back(uint8_t(iStartSensorControl));
    shared_ptr<vector<unsigned char>> data(serializedData);
    ret = BaseStart(data);
    return ret;
}

CInuError CDepthStreamImp::StartMipi()
{
    shared_ptr<vector<unsigned char>>  data(new vector<unsigned char>());
    CInuError ret = InvokeServer(GetServiceType(), CIpcMessage::eStartMipi, BASIC_TIMEOUT * 3, data);

    return ret;
}

CInuError CDepthStreamImp::StopMipi()
{
    shared_ptr<vector<unsigned char>>  data(new vector<unsigned char>());
    CInuError ret = InvokeServer(GetServiceType(), CIpcMessage::eStopMipi, BASIC_TIMEOUT * 3, data);

    return ret;
}

CInuError CDepthStreamImp::Terminate()
{
    CInuError ret=eStatusOK;
    ret = BaseTerminate();
    return ret;
}

CInuError CDepthStreamImp::Start()
{
    CInuError ret=eStatusOK;
    ret = BaseStart();
    return ret;
}

CInuError CDepthStreamImp::Register(CallbackFunction iCallback, unsigned int iTimeout)
{
    return SetCallbackAndStartAquisition(iCallback, iTimeout);
}

CInuError CDepthStreamImp::Stop()
{
    CInuError ret=eStatusOK;
    ret = BaseStop();
    return ret;
}

CInuError CDepthStreamImp::GetFrame(std::shared_ptr<const CImageFrame>& iFrame, unsigned int iTimeout)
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

        CImageFrameImp* temp = new CImageFrameImp;
        temp->Deserialize(*data, params);
        iFrame = std::shared_ptr<CImageFrame>(temp, CBaseFrameImp::CBaseFramedeleter(shared_from_this()));
        if (!iFrame->Valid)
        {
            ret = eInvalidFrame;
        }
    }
    return ret;
}

void CDepthStreamImp::SerializeInitParams(
    std::vector<InuDev::byte>& oBuffer,
    CDepthStream::EOutputFormat iFormat,
    CDepthProperties::EPostProcessing iProcessing,
    uint32_t iRegChannelID
)
{
    uint32_t deprUInt(0);
    oBuffer.push_back(deprUInt);            //deprecated YUV input settings serializedData->push_back(iYuvInput ? '1' : '0');
    oBuffer.push_back((uint32_t)iFormat ==  /*EOutputFormat::eRGB*/2 ? '1' : '0'); //RGB map (legacy before 2.01.00
    oBuffer.push_back(deprUInt);            // deprecated iWithConfidence
    oBuffer.push_back(deprUInt);            // OldProcessing
    oBuffer.push_back(iRegChannelID);       // iRegChannelID
    oBuffer.push_back((uint32_t)iFormat);   // iFormat
    oBuffer.push_back(iProcessing);         // NewProcessing
}

bool CDepthStreamImp::DeserializeInitParams(
    const std::vector<InuDev::byte>& iBuffer,
    CDepthStream::EOutputFormat& oFormat,
    CDepthProperties::EPostProcessing& oProcessing,
    uint32_t& oRegChannelID,
    bool& oYUVformat,
    bool& oOutputWithConfidence,
    uint32_t iVersion
    )
{
    const uint32_t HEADER_SIZE =  7 ;

    if (iBuffer.size() < HEADER_SIZE)
    {
        return false;
    }

    oYUVformat = iBuffer[0];
    oOutputWithConfidence = iBuffer[2];
    oFormat = CDepthStream::EOutputFormat(iBuffer[5]);
    oProcessing = CDepthProperties::EPostProcessing(iBuffer[6]);

    if (iVersion < 43 && oProcessing & 1)
    {
        oRegChannelID = iBuffer[4];
    }

    return true;
}

CInuError CDepthStreamImp::Init(
    EOutputFormat iFormat,
    EPostProcessing iProcessing,
    unsigned int iRegChannelID/* = InuDev::DEFAULT_CHANNEL_ID*/
)
{
    std::shared_ptr<vector<unsigned char>> data = std::make_shared<vector<unsigned char>>();
    CDepthStreamImp::SerializeInitParams(*data, iFormat, iProcessing, iRegChannelID);
    mChannelID.OutputType = iFormat;

    return  BaseInit(data);
}

CInuError   CDepthStreamImp::Init(
    EOutputFormat iFormat,
    EPostProcessing iProcessing
)
{
    return Init(iFormat, iProcessing, InuDev::DEFAULT_CHANNEL_ID);
}

CInuError  CDepthStreamImp::SetDisplayParams(const CDepthFilterParams& params)
{
    shared_ptr<vector<unsigned char>>  data(new vector<unsigned char>());
    Serialize(*data,params);
    return  InvokeServer(GetServiceType(), CIpcMessage::eSetDepthDisplayParams, BASIC_TIMEOUT * 3, data);
}

 CInuError   CDepthStreamImp::GetDisplayParams(CDepthFilterParams& params)
 {
     shared_ptr<vector<unsigned char>>  data(new vector<unsigned char>());
     CInuError ret = InvokeServer(GetServiceType(), CIpcMessage::eGetDepthDisplayParams, BASIC_TIMEOUT * 3, data);
     if (ret == eOK)
     {
         Deserialize(*data, params);
     }

     return ret;
 }

void CDepthStreamImp::Serialize(std::vector<InuDev::byte>& oBuffer, const CDepthFilterParams& iParams)
{
    const uint32_t headerSize = sizeof(CDepthFilterParams::InputTypes) + sizeof(CDepthFilterParams::ColorTypes) + sizeof(uint32_t);

    oBuffer.resize(oBuffer.size() + headerSize);
    char* place = COPY_TO_PLACE(iParams.filterType, &oBuffer[0]);
    place = COPY_TO_PLACE(iParams.colorType, place);
}

bool CDepthStreamImp::Deserialize(const std::vector<InuDev::byte>& iBuffer, CDepthFilterParams& oParams)
{
    bool result = true;
    size_t pos = 0;

    result = result && CopyFromBuffer(iBuffer, pos, sizeof(oParams.filterType), &oParams.filterType);
    result = result && CopyFromBuffer(iBuffer, pos, sizeof(oParams.colorType), &oParams.colorType);

    return result;
}

void CDepthStreamImp::ReleaseSM(const std::shared_ptr<CIpcMessage> iMessage)
{
    const std::vector<InuDev::byte>& iBuffer = *iMessage->GetSharedClientData();
    CBaseFrameImp*  actualFrameSharePtr = Deserialize(iBuffer);
    actualFrameSharePtr->ReleaseBuffer(GetMemoryMappedName());
    delete actualFrameSharePtr;
    LOG_INFO("release after drop frame");
}

CInuError CDepthStreamImp::SetCroppingROI(uint32_t iStartX, uint32_t iStartY, CCropParams::ECropType iCropType)
{
    if (mState != eStarted)
    {
        return eStreamWrongState;
    }

    shared_ptr<vector<unsigned char>>  data(new vector<unsigned char>());
    SerializeCroppingROI(*data, iStartX, iStartY, iCropType);

    return InvokeServer(GetServiceType(), CIpcMessage::eStreamSetCroppingROI, BASIC_TIMEOUT * 3, data);
}

CBaseFrameImp* CDepthStreamImp::CreateFrame()
{
    return new CImageFrameImp;
}

CInuError CDepthStreamImp::GetFrame(std::shared_ptr<const CBaseFrame>& oFrame, unsigned int iTimeout /*= CBaseStream::FPS_BASED_TIMEOUT*/)
{
    std::shared_ptr<const CImageFrame> frame;
    CInuError res = GetFrame(frame, iTimeout);
    {
        oFrame = frame;
    }
    return res;
}

CInuError CDepthStreamImp::Register(CBaseStream::CallbackFunction iCallback, unsigned int iTimeout /*= CBaseStream::FPS_BASED_TIMEOUT*/)
{
    return SetCallbackAndStartAquisition(iCallback, iTimeout);
}


