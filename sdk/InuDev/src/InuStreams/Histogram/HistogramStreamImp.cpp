#include "HistogramStreamImp.h"

#include "SerializableImpl.h"
#include "General/StreamsConfigParams.h"

using namespace InuDev;
using namespace std;

CHistogramFrameImp::CHistogramFrameImp()
{
}

CBaseFrameImp* CHistogramFrameImp::Clone(bool iDeepCopy) const
{
    return new CHistogramFrameImp(*this);
}

CBaseFrameImp& CHistogramFrameImp::Assignment(const CBaseFrameImp& iInput)
{
    return CBaseFrameImp::operator=((const CHistogramFrameImp&)iInput);//Olga
}

InuDev::CHistogramStreamImp::CHistogramStreamImp(std::weak_ptr<CInuSensorImp> iSensor, CIpcMessage::ChannelIDType iChannelID)
    : CBaseStreamImp(iSensor, iChannelID)
    , mLockObject(new InuCommon::BLock())
{
    mEventBufferSize = CStreamsConfigParams::GetTheInstance().mHistogram.mMemoryPoolSize;
}

CHistogramStreamImp::~CHistogramStreamImp()
{
    Stop();
    Terminate();
}

void CHistogramFrameImp::Serialize(std::vector<InuDev::byte>& oBuffer, ESerializationType iSerializationType, uint32_t iVersionNumber) const
{
    CBaseFrameImp::Serialize(oBuffer, *this, iVersionNumber);
    const size_t pos = oBuffer.size();
    size_t addSize(0);
    for (auto roi : mHistograms)
    {
        addSize += sizeof(uint32_t) + (sizeof(uint32_t)*4 + sizeof(roi.accumulator) + sizeof(uint32_t) + roi.histogram.size() * sizeof(uint32_t));
    }

    oBuffer.resize(pos + addSize);

    char* place = (char*)&oBuffer[pos];

    uint32_t roiSize = (uint32_t)mHistograms.size();
    place = COPY_TO_PLACE(roiSize, place);
    for (auto roi : mHistograms)
    {
        place = COPY_TO_PLACE(roi.accumulator, place);
        uint32_t val = roi.topLeft.X();
        place = COPY_TO_PLACE(val, place);
        val = roi.topLeft.Y();
        place = COPY_TO_PLACE(val, place);
        val = roi.bottomRight.X();
        place = COPY_TO_PLACE(val, place);
        val = roi.bottomRight.Y();
        place = COPY_TO_PLACE(val, place);
        uint32_t histSize = (uint32_t)roi.histogram.size();
        place = COPY_TO_PLACE(histSize, place);

        for (auto hist : roi.histogram)
        {
            place = COPY_TO_PLACE(hist, place);
        }
    }
}

size_t  CHistogramFrameImp::Deserialize(const std::vector<unsigned char>& iBuffer, CSerializationParams& iSerializationParams)
{
    bool result = true;
    size_t pos = CBaseFrameImp::Deserialize(iBuffer, *this);
    if (pos == 0 || !GetFrame().Valid)
    {
        return pos;
    }

    uint32_t X(0), Y(0), roiSize(0);
    result = result && CopyFromBuffer(iBuffer, pos, sizeof(roiSize), &roiSize);
    for (uint32_t roi = 0; roi < roiSize; roi++)
    {
        histogramROI histROI;
        result = result && CopyFromBuffer(iBuffer, pos, sizeof(histROI.accumulator), &histROI.accumulator);
        result = result && CopyFromBuffer(iBuffer, pos, sizeof(X), &X);
        result = result && CopyFromBuffer(iBuffer, pos, sizeof(Y), &Y);
        histROI.topLeft = CPoint<2, uint16_t>(X, Y);
        result = result && CopyFromBuffer(iBuffer, pos, sizeof(X), &X);
        result = result && CopyFromBuffer(iBuffer, pos, sizeof(Y), &Y);
        histROI.bottomRight = CPoint<2, uint16_t>(X, Y);
        uint32_t histSize = 0;
        result = result && CopyFromBuffer(iBuffer, pos, sizeof(histSize), &histSize);

        for (uint32_t i = 0; i < histSize; i++)
        {
            uint32_t val(0);
            result = result && CopyFromBuffer(iBuffer, pos, sizeof(val), &val);
            histROI.histogram.push_back(val);
        }
        mHistograms.push_back(histROI);
    }

    if (result == false)
    {
        GetFrame().Valid = false;
        pos = 0;
    }

    return pos;
}

CInuError CHistogramStreamImp::Init()
{
    CInuError ret=eStatusOK;
    ret = BaseInit();

    if (ret == eOK)
    {
        shared_ptr<CInuSensorImp> inuSensor = mSensor.lock();

    }
    return ret;
}

CInuError CHistogramStreamImp::Terminate()
{
    CInuError ret=eStatusOK;
    ret = BaseTerminate();
    return ret;
}

CInuError CHistogramStreamImp::Start()
{
    CInuError ret=eStatusOK;
    ret = BaseStart();

    return ret;
}

CInuError CHistogramStreamImp::Register(CallbackFunction  iCallback, unsigned int iTimeout)
{
    return SetCallbackAndStartAquisition(iCallback, iTimeout);
}

CInuError CHistogramStreamImp::Stop()
{
    CInuError ret=eStatusOK;
    ret = BaseStop();
    return ret;
}

CInuError CHistogramStreamImp::GetFrame(std::shared_ptr<const CHistogramFrame>& iFrame, unsigned int iTimeout)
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

        CHistogramFrameImp* temp = new CHistogramFrameImp;
        temp->Deserialize(*data, params);
        iFrame = std::shared_ptr<CHistogramFrame>(temp, CBaseFrameImp::CBaseFramedeleter(shared_from_this()));
        if (!iFrame->Valid)
        {
            ret = eInvalidFrame;
        }
    }
    return ret;
}

CInuError CHistogramStreamImp::GetFrame(std::shared_ptr<const CBaseFrame>& oFrame, unsigned int iTimeout /*= CBaseStream::FPS_BASED_TIMEOUT*/)
{
    std::shared_ptr<const CHistogramFrame> frame;
    CInuError res = GetFrame(frame, iTimeout);
    {
        oFrame = frame;
    }
    return res;
}

CInuError CHistogramStreamImp::Register(CBaseStream::CallbackFunction iCallback, unsigned int iTimeout/* = CBaseStream::FPS_BASED_TIMEOUT*/)
{
    return SetCallbackAndStartAquisition(iCallback, iTimeout);
}

