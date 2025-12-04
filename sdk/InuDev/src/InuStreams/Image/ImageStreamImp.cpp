#include "ImageStreamImp.h"

#include "Depth/DepthStreamImp.h"
#include "General/StreamsConfigParams.h"
#include "SerializableImpl.h"

using namespace InuDev;
using namespace std;

//////////////////////////////////////////////////////////////////////
//                      CLASS IMPLEMENTATION                        //
//////////////////////////////////////////////////////////////////////
InuDev::CImageStreamImp::CImageStreamImp(
    std::weak_ptr<CInuSensorImp> iSensor,
    CIpcMessage::ChannelIDType iChannelID 
)
    : CDepthPropertiesImp(iSensor, iChannelID, CIpcMessage::EServiceType::eImage)
{
    mEventBufferSize = CStreamsConfigParams::GetTheInstance().mWebCam.mMemoryPoolSize;
}

CImageStreamImp::~CImageStreamImp()
{
    Stop();
    Terminate();
}

CInuError CImageStreamImp::Init()
{
    return Init(EOutputFormat::eDefault, InuDev::CDepthProperties::EPostProcessing::eDefaultPP);
}

CInuError   CImageStreamImp::Init(EOutputFormat iFormat)
{
    return Init(iFormat, InuDev::CDepthProperties::EPostProcessing::eDefaultPP);
}

CInuError CImageStreamImp::Init(CImageStream::EPostProcessing iProcessing)
{
    mPostProcessingMode = mPostProcessingMode | iProcessing;
    return Init(EOutputFormat::eDefault, InuDev::CDepthProperties::EPostProcessing::eDefaultPP);
}

CInuError CImageStreamImp::Init(
    EOutputFormat iFormat,
    CImageStream::EPostProcessing iProcessing,
    InuDev::CDepthProperties::EPostProcessing iDepthPProcessing
)
{
    mPostProcessingMode = mPostProcessingMode | iProcessing;
    return Init(iFormat, iDepthPProcessing);
}

CInuError CImageStreamImp::Init(
    EOutputFormat iFormat,
    CImageStream::EPostProcessing iProcessing
)
{
    mPostProcessingMode = mPostProcessingMode | iProcessing;
    return Init(iFormat, InuDev::CDepthProperties::EPostProcessing::eDefaultPP);
}

CInuError CImageStreamImp::Init(
    EOutputFormat iFormat, 
    InuDev::CDepthProperties::EPostProcessing iDepthPProcessing
)
{
    mChannelID.OutputType = iFormat;
    std::shared_ptr<vector<unsigned char>> data = std::make_shared<vector<unsigned char>>();
    SerializeInitParams(*data, iFormat, mPostProcessingMode, mRegStreamChannelID, iDepthPProcessing);
    return BaseInit(data);
}

void CImageStreamImp::SerializeInitParams(
    std::vector<InuDev::byte>& oBuffer,
    EOutputFormat iFormat,
    CImageStream::EPostProcessing iProcessing,
    uint32_t iRegChannelID,
    InuDev::CDepthProperties::EPostProcessing iDepthPProcessing
)
{
    uint32_t deprUInt(0);
    oBuffer.push_back(uint8_t(iRegChannelID));
    oBuffer.push_back(uint8_t(deprUInt));// iInterleaved
    oBuffer.push_back(uint8_t(iFormat));
    oBuffer.push_back(uint8_t(iProcessing));
    oBuffer.push_back(uint8_t(iDepthPProcessing));
}

bool CImageStreamImp::DeserializeInitParams(
    uint32_t iVersionNumber,
    const std::vector<InuDev::byte> iBuffer,
    EOutputFormat& oFormat,
    CImageStream::EPostProcessing& oProcessing,
    uint32_t& oRegChannelID,
    CDepthProperties::EPostProcessing oDepthPProcessing
)
{
    const uint32_t HEADER_SIZE = iVersionNumber > 52 ? 5 : 4;

    if (iBuffer.size() < HEADER_SIZE)
    {
        return false;
    }
    oRegChannelID = (iBuffer[0] == uint8_t(DEFAULT_CHANNEL_ID)) ? DEFAULT_CHANNEL_ID : uint32_t(iBuffer[0]);
    oFormat = CImageStream::EOutputFormat(iBuffer[2]);
    oProcessing = CImageStream::EPostProcessing(iBuffer[3]);
    if (iBuffer.size() >= 5)
    {
        oDepthPProcessing = CDepthProperties::EPostProcessing(iBuffer[4]);
    }

    return true;
}

CInuError CImageStreamImp::Terminate()
{
    CInuError ret=eStatusOK;
    ret = BaseTerminate();
    return ret;
}

CInuError CImageStreamImp::Start()
{
    CInuError ret=eStatusOK;
    ret = BaseStart();
    return ret;
}

CInuError CImageStreamImp::Start(bool iStartSensorControl)
{
    CInuError ret = eStatusOK;
    vector<unsigned char>* serializedData = new vector<unsigned char>();
    serializedData->push_back(uint8_t(iStartSensorControl));
    shared_ptr<vector<unsigned char>> data(serializedData);
    ret = BaseStart(data);
    return ret;
}

CInuError CImageStreamImp::Register(CallbackFunction iCallback, unsigned int iTimeout)
{
    return SetCallbackAndStartAquisition(iCallback, iTimeout);
}

CInuError CImageStreamImp::Stop()
{
    CInuError ret=eStatusOK;
    ret = BaseStop();
    return ret;
}

CInuError CImageStreamImp::GetFrame(std::shared_ptr<const CImageFrame>& iFrame, unsigned int iTimeout)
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

CInuError CImageStreamImp::SetCroppingROI(uint32_t iStartX, uint32_t iStartY, CCropParams::ECropType iCropType)
{
    if (mState != eStarted)
    {
        return eStreamWrongState;
    }

    shared_ptr<vector<unsigned char>>  data(new vector<unsigned char>());
    SerializeCroppingROI(*data, iStartX, iStartY, iCropType);

    CInuError ret = InvokeServer(GetServiceType(), CIpcMessage::eStreamSetCroppingROI, BASIC_TIMEOUT * 3, data);
    return ret;
}

void CImageStreamImp::ReleaseSM(const std::shared_ptr<CIpcMessage> iMessage)
{
    const std::vector<InuDev::byte>& iBuffer = *iMessage->GetSharedClientData();
    CBaseFrameImp*  actualFrameSharePtr = Deserialize(iBuffer);
    actualFrameSharePtr->ReleaseBuffer(GetMemoryMappedName());
    LOG_INFO("release after drop frame");
}

CInuError CImageStreamImp::GetRegisteredChannelID(uint32_t& oRegisteredChannelID)
{
    if (mState != eInitialized && mState != eStarted)
    {
        return eStreamWrongState;
    }

    shared_ptr<vector<unsigned char>>  data(new vector<unsigned char>());
    CInuError ret = InvokeServer(GetServiceType(), CIpcMessage::eGetRegisteredChannelID, BASIC_TIMEOUT * 3, data);
    if (ret == eOK)
    {
        size_t pos = 0;
        if (!CopyFromBuffer(*data, pos, sizeof(uint32_t), &oRegisteredChannelID))
        {
            ret = eSerializationException;
        }
    }
    return ret;
}

CInuError CImageStreamImp::LoadIspConfig(const std::string& iJsonFileName)
{
    if (mState != eStarted)
    {
        return eStreamWrongState;
    }

    shared_ptr<vector<InuDev::byte>>  data(new vector<unsigned char>());
    data->assign(iJsonFileName.begin(), iJsonFileName.end());
    return  InvokeServer(GetServiceType(), CIpcMessage::eLoadIspConfig, BASIC_TIMEOUT * 3, data);
}

CInuError CImageStreamImp::SetIspColorTemperature(float iColorTemperature)
{
    if (mState != eStarted)
    {
        return eStreamWrongState;
    }

    shared_ptr<vector<unsigned char>>  data(new vector<unsigned char>(sizeof(float)));
    vector<unsigned char>& buff = *data;
    char* place = COPY_TO_PLACE(iColorTemperature, &buff[0]);
    CInuError ret = InvokeServer(GetServiceType(), CIpcMessage::eSetIspColorTemperature, BASIC_TIMEOUT * 3, data);
    return ret;
}

CInuError CImageStreamImp::GetIspColorTemperature(float& oColorTemperature)
{
    if (mState != eInitialized && mState != eStarted)
    {
        return eStreamWrongState;
    }

    shared_ptr<vector<unsigned char>>  data(new vector<unsigned char>());
    CInuError ret = InvokeServer(GetServiceType(), CIpcMessage::eGetIspColorTemperature, BASIC_TIMEOUT * 3, data);
    if (ret == eOK)
    {
        size_t pos = 0;
        if (!CopyFromBuffer(*data, pos, sizeof(float), &oColorTemperature))
        {
            ret = eSerializationException;
        }
    }
    return ret;
}

CInuError CImageStreamImp::GetFrame(std::shared_ptr<const CBaseFrame>& oFrame, unsigned int iTimeout/* = CBaseStream::FPS_BASED_TIMEOUT*/)
{
    std::shared_ptr<const CImageFrame> frame;
    CInuError res = GetFrame(frame, iTimeout);
    {
        oFrame = frame;
    }
    return res;
}

CInuError CImageStreamImp::Register(CBaseStream::CallbackFunction iCallback, unsigned int iTimeout/* = CBaseStream::FPS_BASED_TIMEOUT*/)
{
    return SetCallbackAndStartAquisition(iCallback, iTimeout);
}

