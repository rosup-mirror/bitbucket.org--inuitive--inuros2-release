#include "TemperaturesStreamImp.h"

#include "SerializableImpl.h"
#include "General/StreamsConfigParams.h"

using namespace InuDev;
using namespace std;

CTemperaturesFrameImp::CTemperaturesFrameImp()
{
}

CBaseFrameImp* CTemperaturesFrameImp::Clone(bool iDeepCopy) const
{
    return new CTemperaturesFrameImp(*this);
}

CBaseFrameImp& CTemperaturesFrameImp::Assignment(const CBaseFrameImp& iInput)
{
    return CBaseFrameImp::operator=((const CTemperaturesFrameImp&)iInput);
}

InuDev::CTemperaturesStreamImp::CTemperaturesStreamImp(std::weak_ptr<CInuSensorImp> iSensor, CIpcMessage::ChannelIDType iChannelID)
    : CBaseStreamImp(iSensor, iChannelID)
    , mLockObject(new InuCommon::BLock())
{

    mEventBufferSize = CStreamsConfigParams::GetTheInstance().mTemperatures.mMemoryPoolSize;
}

CTemperaturesStreamImp::~CTemperaturesStreamImp()
{
    Stop();
    Terminate();
}

void CTemperaturesFrameImp::Serialize(std::vector<InuDev::byte>& oBuffer, ESerializationType iSerializationType, uint32_t iVersionNumber) const
{
    CBaseFrameImp::Serialize(oBuffer, *this, iVersionNumber);
    const size_t pos = oBuffer.size();
    size_t addSize(0);

    float chipTempEP(0), chipTempES1(0), chipTempES2(0);

    uint32_t temperatureTypes = 0;

    addSize += sizeof(uint32_t);



    if (Temperatures.find(CTemperaturesFrame::ESensorTemperatureType::ePVT) != Temperatures.end())
    {
        addSize += sizeof(float);
        temperatureTypes |= CTemperaturesFrame::ESensorTemperatureType::ePVT;
    }
    if (Temperatures.find(CTemperaturesFrame::ESensorTemperatureType::eSensorLeft) != Temperatures.end())
    {
        addSize += sizeof(float);
        temperatureTypes |= CTemperaturesFrame::ESensorTemperatureType::eSensorLeft;
    }
    if (Temperatures.find(CTemperaturesFrame::ESensorTemperatureType::eSensorRight) != Temperatures.end())
    {
        addSize += sizeof(float);
        temperatureTypes |= CTemperaturesFrame::ESensorTemperatureType::eSensorRight;
    }


    oBuffer.resize(pos + addSize);

    char* place = (char*)&oBuffer[pos];


    place = COPY_TO_PLACE(temperatureTypes, place);


    if (temperatureTypes & CTemperaturesFrame::ESensorTemperatureType::ePVT)
    {
        chipTempEP = Temperatures.at(CTemperaturesFrame::ESensorTemperatureType::ePVT);
        place = COPY_TO_PLACE(chipTempEP, place);
    }
    if (temperatureTypes & CTemperaturesFrame::ESensorTemperatureType::eSensorLeft)
    {
        chipTempES1 = Temperatures.at(CTemperaturesFrame::ESensorTemperatureType::eSensorLeft);
        place = COPY_TO_PLACE(chipTempES1, place);
    }
    if (temperatureTypes & CTemperaturesFrame::ESensorTemperatureType::eSensorRight)
    {
        chipTempES2 = Temperatures.at(CTemperaturesFrame::ESensorTemperatureType::eSensorRight);
        place = COPY_TO_PLACE(chipTempES2, place);
    }

}

size_t  CTemperaturesFrameImp::Deserialize(const std::vector<unsigned char>& iBuffer, CSerializationParams& iSerializationParams)
{

    bool result = true;
    size_t pos = CBaseFrameImp::Deserialize(iBuffer, *this);
    if (pos == 0 || !GetFrame().Valid)
    {
        return pos;
    }


    uint32_t temperatureTypes = 0;
    result = result && CopyFromBuffer(iBuffer, pos, sizeof(temperatureTypes), &temperatureTypes);

    float chipTempEP(0), chipTempES1(0), chipTempES2(0);

    if (temperatureTypes & CTemperaturesFrame::ESensorTemperatureType::ePVT) {
        result = result && CopyFromBuffer(iBuffer, pos, sizeof(chipTempEP), &chipTempEP);
        Temperatures[CTemperaturesFrame::ESensorTemperatureType::ePVT] = chipTempEP;
    }
    if (temperatureTypes & CTemperaturesFrame::ESensorTemperatureType::eSensorLeft) {
        result = result && CopyFromBuffer(iBuffer, pos, sizeof(chipTempES1), &chipTempES1);
        Temperatures[CTemperaturesFrame::ESensorTemperatureType::eSensorLeft] = chipTempES1;
    }
    if (temperatureTypes & CTemperaturesFrame::ESensorTemperatureType::eSensorRight) {
        result = result && CopyFromBuffer(iBuffer, pos, sizeof(chipTempES2), &chipTempES2);
        Temperatures[CTemperaturesFrame::ESensorTemperatureType::eSensorRight] = chipTempES2;
    }


    if (result == false)
    {
        GetFrame().Valid = false;
        pos = 0;
    }

    return pos;
}


CInuError CTemperaturesStreamImp::Init()
{
    mChannelID.OutputType = stoul(mChannelID.FWchannelID);
    mChannelID.FWchannelID = "0";
    CInuError ret = eStatusOK;
    ret = BaseInit();

    if (ret == eOK)
    {
        shared_ptr<CInuSensorImp> inuSensor = mSensor.lock();
    }

    return ret;
}


CInuError CTemperaturesStreamImp::Terminate()
{
    CInuError ret = eStatusOK;
    ret = BaseTerminate();
    return ret;
}

CInuError CTemperaturesStreamImp::Start()
{
    CInuError ret = eStatusOK;
    ret = BaseStart();

    return ret;
}

CInuError CTemperaturesStreamImp::Register(CallbackFunction  iCallback, unsigned int iTimeout)
{
    // The basic fps for temperature stream is 1
    return SetCallbackAndStartAquisition(iCallback, iTimeout == CBaseStream::FPS_BASED_TIMEOUT ? 1500 : iTimeout);
}

CInuError CTemperaturesStreamImp::Stop()
{
    CInuError ret = eStatusOK;
    ret = BaseStop();
    return ret;
}

CInuError CTemperaturesStreamImp::GetFrame(std::shared_ptr<const CTemperaturesFrame>& iFrame, unsigned int iTimeout)
{
    if (mState != eStarted)
    {
        return eStreamWrongState;
    }

    StartServiceAcquisition();

    shared_ptr<vector<unsigned char>>  data(new vector<unsigned char>(sizeof(EventPumpParams)));
    CInuError ret = InvokeServer(GetServiceType(), CIpcMessage::ePumpStream, iTimeout, data);
    if (ret == eOK)
    {
        CSerializationParams params(mMemoryMappedArea);

        CTemperaturesFrameImp* temp = new CTemperaturesFrameImp;
        temp->Deserialize(*data, params);
        iFrame = std::shared_ptr<CTemperaturesFrame>(temp, CBaseFrameImp::CBaseFramedeleter(shared_from_this()));
        if (!iFrame->Valid)
        {
            ret = eInvalidFrame;
        }
    }
    return ret;
}

CInuError CTemperaturesStreamImp::GetFrame(std::shared_ptr<const CBaseFrame>& oFrame, unsigned int iTimeout /*= CBaseStream::FPS_BASED_TIMEOUT*/)
{
    std::shared_ptr<const CTemperaturesFrame> frame;
    CInuError res = GetFrame(frame, iTimeout);
    {
        oFrame = frame;
    }
    return res;
}

CInuError CTemperaturesStreamImp::Register(CBaseStream::CallbackFunction iCallback, unsigned int iTimeout /*= CBaseStream::FPS_BASED_TIMEOUT*/)
{
    return SetCallbackAndStartAquisition(iCallback, iTimeout);
}

