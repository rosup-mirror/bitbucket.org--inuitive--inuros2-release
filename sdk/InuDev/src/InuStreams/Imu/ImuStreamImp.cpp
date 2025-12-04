#include "ImuStreamImp.h"

#include "SerializableImpl.h"
#include "General/StreamsConfigParams.h"


using namespace InuDev;
using namespace std;

CBaseFrameImp* CImuFrameImp::Clone(bool iDeepCopy) const
{
    return new CImuFrameImp(*this);
}

CBaseFrameImp& CImuFrameImp::Assignment(const CBaseFrameImp& iInput)
{
    return CBaseFrameImp::operator=((const CImuFrameImp&)iInput);//Olga
}

InuDev::CImuStreamImp::CImuStreamImp(std::weak_ptr<CInuSensorImp> iSensor, CIpcMessage::ChannelIDType iChannelID) : CBaseStreamImp(iSensor, iChannelID),
CImuStreamExt(), mLockObject(new InuCommon::BLock())
{
    mEventBufferSize = CStreamsConfigParams::GetTheInstance().mImu.mMemoryPoolSize;
}

CImuStreamImp::~CImuStreamImp()
{
    Stop();
    Terminate();
}

void CImuFrameImp::Serialize(std::vector<InuDev::byte>& oBuffer, ESerializationType iSerializationType, uint32_t iVersionNumber) const
{
    CBaseFrameImp::Serialize(oBuffer, *this, iVersionNumber);
    size_t pos = oBuffer.size();
    uint32_t SensorsDataSize = uint32_t(SensorsData.size());

    size_t bufferSize = pos
        + sizeof(SubIndexFrame)
        + sizeof(SensorsDataSize)
        + SensorsData.size() *
        (0
#if _MSC_VER >= 1900
            + sizeof(decltype(SensorsData)::key_type)
            + sizeof(decltype(SensorsData)::mapped_type)
#else
            + sizeof(EImuType)
            + sizeof(CPoint3D)
#endif
            );

    if (iVersionNumber > 16)
    {
        bufferSize += sizeof(Temperature);
    }
    oBuffer.resize(bufferSize);

    char *place = COPY_TO_PLACE(SubIndexFrame, &oBuffer[pos]);
    place = COPY_TO_PLACE(SensorsDataSize, place);

    for (auto it = SensorsData.begin(); it != SensorsData.end(); ++it)
    {
        uint32_t type = uint32_t(it->first);
        place = COPY_TO_PLACE(type, place);
        place = COPY_TO_PLACE(it->second, place);
    }

    if (iVersionNumber > 16)
    {
        place = COPY_TO_PLACE(Temperature, place);
    }
}

size_t  CImuFrameImp::Deserialize(const std::vector<unsigned char>& iBuffer, CSerializationParams& iSerializationParams)
{
    bool result = true;
    uint32_t SensorsDataSize = 0;
    SensorsData.clear();

    size_t pos = CBaseFrameImp::Deserialize(iBuffer, *this);
    if (pos == 0 || !GetFrame().Valid)
    {
        return pos;
    }

    result = result && CopyFromBuffer(iBuffer, pos, sizeof(SubIndexFrame), &SubIndexFrame);
    result = result && CopyFromBuffer(iBuffer, pos, sizeof(SensorsDataSize), &SensorsDataSize);
    for (uint32_t i = 0; i < SensorsDataSize; i++)
    {
        EImuType type(eAccelerometer);
        result = result && CopyFromBuffer(iBuffer, pos, sizeof(type), &type);
        CPoint3D data;
        result = result && CopyFromBuffer(iBuffer, pos, sizeof(data), &data);

        SensorsData[type] = data;
    }

    if (mVersionNumber > 16)
    {
        result = result && CopyFromBuffer(iBuffer, pos, sizeof(Temperature), &Temperature);
    }

    if (result == false)
    {
        GetFrame().Valid = false;
        pos = 0;
    }
    return pos;
}

void CImuStreamImp::Serialize(std::vector<InuDev::byte>& oBuffer, const std::map<EImuType, std::pair<float, float>>& iParams)
{
    const uint32_t headerSize = int(sizeof(size_t) + iParams.size() * sizeof(uint32_t) + 2 * iParams.size() * sizeof(float));
    oBuffer.resize(oBuffer.size() + headerSize);

    size_t ii = iParams.size();
    char* place = COPY_TO_PLACE(ii, &oBuffer[0]);

    std::map<EImuType, std::pair<float, float>>::const_iterator itr;

    for (itr = iParams.begin(); itr != iParams.end(); ++itr)
    {
        uint32_t key = uint32_t(itr->first);
        place = COPY_TO_PLACE(key, place);
        place = COPY_TO_PLACE(itr->second.first, place);
        place = COPY_TO_PLACE(itr->second.second, place);

    }
 }

bool CImuStreamImp::Deserialize(const std::vector<InuDev::byte>& iBuffer, std::map<EImuType, std::pair<float, float>>& oParams)
{
    bool result = true;
    size_t pos(0), mapSize(0);

    oParams.clear();

    result = result && CopyFromBuffer(iBuffer, pos, sizeof(mapSize), &mapSize);

    for (int i = 0; i < int(mapSize); i++)
    {
        int type(0);
        float ord(0), scale(0);
        result = result && CopyFromBuffer(iBuffer, pos, sizeof(type), &type);
        result = result && CopyFromBuffer(iBuffer, pos, sizeof(ord), &ord);
        result = result && CopyFromBuffer(iBuffer, pos, sizeof(scale), &scale);
        oParams.insert(std::pair<EImuType, std::pair <float, float>>(EImuType(type), std::make_pair(ord, scale)));
    }

    return result;

 }




CInuError CImuStreamImp::Init()
{
    CInuError ret=eStatusOK;
    ret = BaseInit();

    if (ret == eOK)
    {
        shared_ptr<CInuSensorImp> inuSensor = mSensor.lock();

    }
    return ret;
}

CInuError CImuStreamImp::Terminate()
{
    CInuError ret=eStatusOK;
    ret = BaseTerminate();
    return ret;
}

CInuError CImuStreamImp::Start()
{
    CInuError ret=eStatusOK;
    ret = BaseStart();

    return ret;
}

CInuError CImuStreamImp::Start(bool iActivateImuCalculationIntrinsics)
{
	CInuError ret = eStatusOK;
	vector<unsigned char>*  serializedData = new vector<unsigned char>();
	serializedData->push_back(iActivateImuCalculationIntrinsics ? '1' : '0'); 
	shared_ptr<vector<unsigned char>> data(serializedData);
	
	ret = BaseStart(data);

	return ret;
}

CInuError CImuStreamImp::Register(CallbackFunction  iCallback, unsigned int iTimeout)
{
    return SetCallbackAndStartAquisition(iCallback, iTimeout);
}

CInuError CImuStreamImp::Stop()
{
    CInuError ret=eStatusOK;
    ret = BaseStop();
    return ret;
}

CInuError CImuStreamImp::GetFrame(std::shared_ptr<const CImuFrame>& iFrame, unsigned int iTimeout)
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

        CImuFrameImp* temp = new CImuFrameImp;
        temp->Deserialize(*data, params);
        iFrame = std::shared_ptr<CImuFrame>(temp, CBaseFrameImp::CBaseFramedeleter(shared_from_this()));
        if (!iFrame->Valid)
        {
            ret = eInvalidFrame;
        }
    }
    return ret;
}

CInuError CImuStreamImp::GetTemperature(float &oTemperature)
{
    if (mState == eUninitialized)
    {
        RETURN_EXCEPT_STREAMS_ARGS(eServiceStateException, "Tried to load configuration when service is started");
    }

    CInuError ret = eStatusOK;
    oTemperature = 0;

    shared_ptr<vector<unsigned char>>  data(new vector<unsigned char>());

    ret = InvokeServer(GetServiceType(), CIpcMessage::eImuGetTemperature, BASIC_TIMEOUT * 3, data);
    if ( (ret == eOK) && (data != nullptr) && (data->size() >= sizeof(float)) )
    {
        oTemperature = *((float*)(&(data.get()->operator[](0))));
    }

    return ret;
}

 CInuError CImuStreamImp::SetImuParams(const std::map<EImuType, std::pair<float, float>>& ioParams)
{
    shared_ptr<vector<unsigned char>>  data(new vector<unsigned char>());
    Serialize(*data, ioParams);

    CInuError ret = InvokeServer(GetServiceType(), CIpcMessage::eImuSetImuParams, BASIC_TIMEOUT * 3, data);


    return ret;
}
 CInuError CImuStreamImp::GetImuParams(std::map<EImuType, std::pair<float, float>>& oParams)
 {
	 shared_ptr<vector<unsigned char>>  data(new vector<unsigned char>());
	 Serialize(*data, oParams);

	 CInuError ret = InvokeServer(GetServiceType(), CIpcMessage::eImuGetImuParams, BASIC_TIMEOUT * 3, data);
	 if (ret == eOK)
	 {
		 Deserialize(*data, oParams);
	 }


	 return ret;
 }

 CInuError CImuStreamImp::OnTheFlyCompensation(bool iActivate)
 {
     vector<unsigned char> tmp;
     tmp.push_back(iActivate ? '1' : '0');

     shared_ptr<vector<unsigned char>> data(new vector<unsigned char>(tmp));

     CInuError ret = InvokeServer(GetServiceType(), CIpcMessage::eImuSetOnTheFlyWindow, BASIC_TIMEOUT * 3, data);

     return ret;
 }

 CInuError CImuStreamImp::GetFrame(std::shared_ptr<const CBaseFrame>& oFrame, unsigned int iTimeout /*= CBaseStream::FPS_BASED_TIMEOUT*/)
 {
     std::shared_ptr<const CImuFrame> frame;
     CInuError res = GetFrame(frame, iTimeout);
     {
         oFrame = frame;
     }
     return res;
 }

 CInuError CImuStreamImp::Register(CBaseStream::CallbackFunction iCallback, unsigned int iTimeout /*= CBaseStream::FPS_BASED_TIMEOUT*/)
 {
     return SetCallbackAndStartAquisition(iCallback, iTimeout);
 }
