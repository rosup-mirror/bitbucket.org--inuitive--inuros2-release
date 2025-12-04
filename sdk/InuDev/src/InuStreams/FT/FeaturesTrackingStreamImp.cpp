#include "FeaturesTrackingStreamImp.h"
#include "Logger.h"
#include "MemoryAllocators.h"
#include "General/StreamsConfigParams.h"
#include "Sensor/SensorStreamImp.h"

#if (defined(_MSC_VER) && (_MSC_VER <1700)) //Visual studio version before 2012
#pragma warning(disable:4482)
#endif

using namespace InuDev;
using namespace std;


//////////////////////////////////////////////////////////////////////
//                      CLASS IMPLEMENTATION                        //
//////////////////////////////////////////////////////////////////////

CFeaturesTrackingStreamImp::CFeaturesTrackingStreamImp(std::weak_ptr<CInuSensorImp> iSensor, CIpcMessage::ChannelIDType iChannelID)
    :   CBaseStreamImp(iSensor, iChannelID)
    ,   mPoolSize(0)
{
    mEventBufferSize = CStreamsConfigParams::GetTheInstance().mFeaturesTracking.mMemoryPoolSize;
}

CFeaturesTrackingStreamImp::~CFeaturesTrackingStreamImp()
{
    Stop();
    Terminate();
}

CInuError CFeaturesTrackingStreamImp::Init()
{
    return Init(InuDev::FeaturesTracking::eParsed);
}

CInuError CFeaturesTrackingStreamImp::Init(InuDev::FeaturesTracking::EOutputType iOutputType)
{
    vector<unsigned char>* serializedData = new vector<unsigned char>();
    serializedData->push_back(iOutputType);
    shared_ptr<vector<unsigned char>> data(serializedData);

    mChannelID.OutputType = iOutputType;
    return  BaseInit(data);
}

CInuError CFeaturesTrackingStreamImp::Terminate()
{
    CInuError ret=eStatusOK;
    ret = BaseTerminate();
    return ret;
}


CInuError CFeaturesTrackingStreamImp::Start()
{
    CInuError ret=eStatusOK;
    ret = BaseStart();
    return ret;
}

CInuError CFeaturesTrackingStreamImp::Register(CallbackFunction iCallback, unsigned int iTimeout)
{
    return SetCallbackAndStartAquisition(iCallback, iTimeout);
}

CInuError CFeaturesTrackingStreamImp::Stop()
{
    return   BaseStop();
}

CInuError CFeaturesTrackingStreamImp::GetFrame(std::shared_ptr<const CFeaturesTrackingFrame>& iFrame, unsigned int iTimeout)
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

        CFeaturesTrackingFrameImp* temp = new CFeaturesTrackingFrameImp;
        temp->Deserialize(*data, params);
        iFrame = std::shared_ptr<const CFeaturesTrackingFrame>(temp, CBaseFrameImp::CBaseFramedeleter(shared_from_this()));
        if (!iFrame->Valid)
        {
            ret = eInvalidFrame;
        }
    }
    return ret;
}

void CFeaturesTrackingStreamImp::ReleaseSM(const std::shared_ptr<CIpcMessage> iMessage)
{
    const std::vector<InuDev::byte>& iBuffer = *iMessage->GetSharedClientData();
    CBaseFrameImp*  actualFrameSharePtr = Deserialize(iBuffer);
    actualFrameSharePtr->ReleaseBuffer(GetMemoryMappedName());
    LOG_INFO("release after drop frame");
}

CInuError CFeaturesTrackingStreamImp::SetCroppingROI(uint32_t iStartX, uint32_t iStartY, CCropParams::ECropType iCropType)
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

CInuError CFeaturesTrackingStreamImp::GetFrame(std::shared_ptr<const CBaseFrame>& oFrame, unsigned int iTimeout/* = CBaseStream::FPS_BASED_TIMEOUT*/)
{
    std::shared_ptr<const CFeaturesTrackingFrame> frame;
    CInuError res = GetFrame(frame, iTimeout);
    {
        oFrame = frame;
    }
    return res;
}

CInuError CFeaturesTrackingStreamImp::Register(CBaseStream::CallbackFunction iCallback, unsigned int iTimeout /*= CBaseStream::FPS_BASED_TIMEOUT*/)
{
    return SetCallbackAndStartAquisition(iCallback, iTimeout);
}


