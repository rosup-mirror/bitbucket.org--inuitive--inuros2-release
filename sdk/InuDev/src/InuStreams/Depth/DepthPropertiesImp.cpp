#include "DepthStreamImp.h"

#include "Image/ImageFrameImp.h"
#include "General/StreamsConfigParams.h"
#include "SerializableImpl.h"

using namespace InuDev;
using namespace std;

//////////////////////////////////////////////////////////////////////
//                      CLASS IMPLEMENTATION                        //
//////////////////////////////////////////////////////////////////////

CDepthPropertiesImp::CDepthPropertiesImp(
    std::weak_ptr<CInuSensorImp> iSensor,
    CIpcMessage::ChannelIDType iChannelID,
    CIpcMessage::EServiceType iServiceType
    )
    : CBaseStreamImp(iSensor, iChannelID)
    , mServiceType(iServiceType)
{
    mEventBufferSize = CStreamsConfigParams::GetTheInstance().mDepth.mMemoryPoolSize;
}

CDepthPropertiesImp::~CDepthPropertiesImp()
{
}

CInuError   CDepthPropertiesImp::SetDisparityParams(const CDisparityParams& params)
{
    if (mState != eInitialized && mState != eStarted)
    {
        return eStreamWrongState;
    }

    shared_ptr<vector<unsigned char>>  data(new vector<unsigned char>());
    Serialize(*data, params, CIpcMessage::CURRENT_VERSION_NUMBER);

    return InvokeServer(GetServiceType(), CIpcMessage::eSetDisparityParams, BASIC_TIMEOUT * 3, data);
}

CInuError CDepthPropertiesImp::GetDisparityParams(CDisparityParams& params) const
{
    if (mState != eInitialized && mState != eStarted)
    {
        return eStreamWrongState;
    }

    shared_ptr<vector<unsigned char>>  data(new vector<unsigned char>());
    CInuError ret = InvokeServer(GetServiceType(), CIpcMessage::eGetDisparityParams, BASIC_TIMEOUT * 3, data);
    if (ret == eOK)
    {
        if (Deserialize(*data, params, CIpcMessage::CURRENT_VERSION_NUMBER) == false)
        {
            ret = eSerializationException;
        }
    }
    return ret;
}

void CDepthPropertiesImp::Serialize(std::vector<InuDev::byte>& oBuffer, const CDisparityParams& iParams, const uint32_t iVersionNumber)
{
    const uint32_t headerSize = sizeof(CDisparityParams);

    uint32_t currBuffSize = uint32_t(oBuffer.size());

    oBuffer.resize(currBuffSize + headerSize);
    char* place = COPY_TO_PLACE(iParams.ConfidenceThresholdRegion1, &oBuffer[currBuffSize]);
    place = COPY_TO_PLACE(iParams.ConfidenceThresholdRegion2, place);
    place = COPY_TO_PLACE(iParams.DepthScale, place);
    place = COPY_TO_PLACE(iParams.MaxDistance, place);
    place = COPY_TO_PLACE(iParams.PointCloudScale, place);
	if(iVersionNumber >= 40)
	{
    	place = COPY_TO_PLACE(iParams.MinDistance, place);
	}

}

bool CDepthPropertiesImp::Deserialize(const std::vector<InuDev::byte>& iBuffer, CDisparityParams& oParams, const uint32_t iVersionNumber)
{
    size_t pos = 0;
   
    bool result = true;
    result = result && CopyFromBuffer(iBuffer, pos, sizeof(oParams.ConfidenceThresholdRegion1), &oParams.ConfidenceThresholdRegion1);
    result = result && CopyFromBuffer(iBuffer, pos, sizeof(oParams.ConfidenceThresholdRegion2), &oParams.ConfidenceThresholdRegion2);
    result = result && CopyFromBuffer(iBuffer, pos, sizeof(oParams.DepthScale), &oParams.DepthScale);
    result = result && CopyFromBuffer(iBuffer, pos, sizeof(oParams.MaxDistance), &oParams.MaxDistance);
    result = result && CopyFromBuffer(iBuffer, pos, sizeof(oParams.PointCloudScale), &oParams.PointCloudScale);
    oParams.MinDistance = 0;

    if (iVersionNumber >= 40 )
    {
        result = result && CopyFromBuffer(iBuffer, pos, sizeof(oParams.MinDistance), &oParams.MinDistance);
    }

    return result;
}

CInuError InuDev::CDepthPropertiesImp::SetTemporalFilterParams(const CTemporalFilterParams& params)
{
    if (mState != eInitialized && mState != eStarted)
    {
        return eStreamWrongState;
    }

    shared_ptr<vector<unsigned char>>  data(new vector<unsigned char>());
    Serialize(*data, params);

    return InvokeServer(GetServiceType(), CIpcMessage::eSetTemporalFilterParams, BASIC_TIMEOUT * 3, data);
}

CInuError InuDev::CDepthPropertiesImp::GetTemporalFilterParams(CTemporalFilterParams& params) const
{
    if (mState != eInitialized && mState != eStarted)
    {
        return eStreamWrongState;
    }

    shared_ptr<vector<unsigned char>>  data(new vector<unsigned char>());
    CInuError ret = InvokeServer(GetServiceType(), CIpcMessage::eGetTemporalFilterParams, BASIC_TIMEOUT * 3, data);
    if (ret == eOK)
    {
        if (Deserialize(*data, params) == false)
        {
            ret = eSerializationException;
        }
    }
  
    return ret;
}

void CDepthPropertiesImp::Serialize(std::vector<InuDev::byte>& oBuffer, const CTemporalFilterParams& iParams)
{
    const uint32_t headerSize = sizeof(CTemporalFilterParams);

    uint32_t currBuffSize = uint32_t(oBuffer.size());

    oBuffer.resize(currBuffSize + headerSize);
    COPY_TO_PLACE(iParams, &oBuffer[currBuffSize]);
}

bool CDepthPropertiesImp::Deserialize(const std::vector<InuDev::byte>& iBuffer, CTemporalFilterParams& oParams)
{
    size_t pos = 0;
    return CopyFromBuffer(iBuffer, pos, sizeof(CTemporalFilterParams), &oParams);
}

CInuError InuDev::CDepthPropertiesImp::SetOutlierRemoveParams(const COutlierRemoveParams& params)
{
    if (mState != eInitialized && mState != eStarted)
    {
        return eStreamWrongState;
    }

    shared_ptr<vector<unsigned char>>  data(new vector<unsigned char>());
    Serialize(*data, params);

    return InvokeServer(GetServiceType(), CIpcMessage::eSetOutlierRemoveParams, BASIC_TIMEOUT * 3, data);
}

CInuError InuDev::CDepthPropertiesImp::GetOutlierRemoveParams(COutlierRemoveParams& params) const
{
    if (mState != eInitialized && mState != eStarted)
    {
        return eStreamWrongState;
    }

    shared_ptr<vector<unsigned char>>  data(new vector<unsigned char>());
    CInuError ret = InvokeServer(GetServiceType(), CIpcMessage::eGetOutlierRemoveParams, BASIC_TIMEOUT * 3, data);
    if (ret == eOK)
    {
        if (Deserialize(*data, params) == false)
        {
            ret = eSerializationException;
        }
    }
    return ret;
}

INUSTREAMS_API void InuDev::CDepthPropertiesImp::Serialize(std::vector<InuDev::byte>& oBuffer, const COutlierRemoveParams& iParams)
{
    const uint32_t headerSize = sizeof(COutlierRemoveParams);

    uint32_t currBuffSize = uint32_t(oBuffer.size());

    oBuffer.resize(currBuffSize + headerSize);
    COPY_TO_PLACE(iParams, &oBuffer[currBuffSize]);
}

INUSTREAMS_API bool InuDev::CDepthPropertiesImp::Deserialize(const std::vector<InuDev::byte>& iBuffer, COutlierRemoveParams& oParams)
{
    size_t pos = 0;
    return CopyFromBuffer(iBuffer, pos, sizeof(COutlierRemoveParams), &oParams);
}

CInuError InuDev::CDepthPropertiesImp::SetHoleFillParams(const CHoleFillFilterParams& params)
{
    if (mState != eInitialized && mState != eStarted)
    {
        return eStreamWrongState;
    }

    shared_ptr<vector<unsigned char>>  data(new vector<unsigned char>());
    Serialize(*data, params);

    return InvokeServer(GetServiceType(), CIpcMessage::eSetHoleFillFilterParams, BASIC_TIMEOUT * 3, data);
}

CInuError InuDev::CDepthPropertiesImp::GetHoleFillParams(CHoleFillFilterParams& params) const
{
    if (mState != eInitialized && mState != eStarted)
    {
        return eStreamWrongState;
    }

    shared_ptr<vector<unsigned char>>  data(new vector<unsigned char>());
    CInuError ret = InvokeServer(GetServiceType(), CIpcMessage::eGetHoleFillFilterParams, BASIC_TIMEOUT * 3, data);
    if (ret == eOK)
    {
        if (Deserialize(*data, params) == false)
        {
            ret = eSerializationException;
        }
    }
    return ret;
}

INUSTREAMS_API void InuDev::CDepthPropertiesImp::Serialize(std::vector<InuDev::byte>& oBuffer, const CHoleFillFilterParams& iParams)
{
    const uint32_t headerSize = sizeof(CHoleFillFilterParams);

    uint32_t currBuffSize = uint32_t(oBuffer.size());

    oBuffer.resize(currBuffSize + headerSize);
    COPY_TO_PLACE(iParams, &oBuffer[currBuffSize]);
}

INUSTREAMS_API bool InuDev::CDepthPropertiesImp::Deserialize(const std::vector<InuDev::byte>& iBuffer, CHoleFillFilterParams& oParams)
{
    size_t pos = 0;
    return CopyFromBuffer(iBuffer, pos, sizeof(CHoleFillFilterParams), &oParams);
}

CInuError InuDev::CDepthPropertiesImp::SetStaticTemporalFilterParams(const CStaticTemporalFilterParams& params)
{
    if (mState != eInitialized)
    {
        return eStreamWrongState;
    }

    shared_ptr<vector<unsigned char>>  data(new vector<unsigned char>());
    Serialize(*data, params);

    return InvokeServer(GetServiceType(), CIpcMessage::eSetStaticTemporalFilterParams, BASIC_TIMEOUT * 3, data);
}

CInuError InuDev::CDepthPropertiesImp::GetStaticTemporalFilterParams(CStaticTemporalFilterParams& params) const
{
    if (mState != eInitialized && mState != eStarted)
    {
        return eStreamWrongState;
    }

    shared_ptr<vector<unsigned char>>  data(new vector<unsigned char>());
    CInuError ret = InvokeServer(GetServiceType(), CIpcMessage::eGetStaticTemporalFilterParams, BASIC_TIMEOUT * 3, data);
    if (ret == eOK)
    {
        if (Deserialize(*data, params) == false)
        {
            ret = eSerializationException;
        }
    }
    return ret;
}

INUSTREAMS_API void InuDev::CDepthPropertiesImp::Serialize(std::vector<InuDev::byte>& oBuffer, const CStaticTemporalFilterParams& iParams)
{
    const uint32_t headerSize = sizeof(CStaticTemporalFilterParams);

    uint32_t currBuffSize = uint32_t(oBuffer.size());

    oBuffer.resize(currBuffSize + headerSize);
    COPY_TO_PLACE(iParams, &oBuffer[currBuffSize]);
}

INUSTREAMS_API bool InuDev::CDepthPropertiesImp::Deserialize(const std::vector<InuDev::byte>& iBuffer, CStaticTemporalFilterParams& oParams)
{
    size_t pos = 0;
    return CopyFromBuffer(iBuffer, pos, sizeof(CStaticTemporalFilterParams), &oParams);
}

CInuError InuDev::CDepthPropertiesImp::SetBlobFilterParams(const CBlobFilterParams& params)
{
    if (mState != eInitialized && mState != eStarted)
    {
        return eStreamWrongState;
    }

    shared_ptr<vector<unsigned char>>  data(new vector<unsigned char>());
    Serialize(*data, params, CIpcMessage::CURRENT_VERSION_NUMBER);

    return InvokeServer(GetServiceType(), CIpcMessage::eSetBlobFilterParams, BASIC_TIMEOUT * 3, data);
}

CInuError InuDev::CDepthPropertiesImp::GetBlobFilterParams(CBlobFilterParams& params) const
{
    if (mState != eInitialized && mState != eStarted)
    {
        return eStreamWrongState;
    }

    shared_ptr<vector<unsigned char>>  data(new vector<unsigned char>());
    CInuError ret = InvokeServer(GetServiceType(), CIpcMessage::eGetBlobFilterParams, BASIC_TIMEOUT * 3, data);
    if (ret == eOK)
    {
        if (Deserialize(*data, params, CIpcMessage::CURRENT_VERSION_NUMBER) == false)
        {
            ret = eSerializationException;
        }
    }
    return ret;
}

INUSTREAMS_API void InuDev::CDepthPropertiesImp::Serialize(
    std::vector<InuDev::byte>& oBuffer,
    const CBlobFilterParams& iParams,
    const uint32_t iVersionNumber
)
{
    const uint32_t headerSize = sizeof(CBlobFilterParams);

    uint32_t currBuffSize = uint32_t(oBuffer.size());

    oBuffer.resize(currBuffSize + headerSize);

    char* place = COPY_TO_PLACE(iParams.BlobMode, &oBuffer[currBuffSize]);
    place = COPY_TO_PLACE(iParams.BlobMaxSize, place);
    place = COPY_TO_PLACE(iParams.BlobMaxHeight, place);
    place = COPY_TO_PLACE(iParams.BlobDisparityThreshold, place);
    place = COPY_TO_PLACE(iParams.BlobDispDiffSameBlob, place);

    if (iVersionNumber >= 47)
    {
        place = COPY_TO_PLACE(iParams.ScaleX, place);
        place = COPY_TO_PLACE(iParams.ScaleY, place);
        place = COPY_TO_PLACE(iParams.BlobConfidenceThresholdRegion1, place);
    }
}

INUSTREAMS_API bool InuDev::CDepthPropertiesImp::Deserialize(
    const std::vector<InuDev::byte>& iBuffer, 
    CBlobFilterParams& oParams,
    const uint32_t iVersionNumber
)
{
    size_t pos = 0;
    bool result = true;
    result = result && CopyFromBuffer(iBuffer, pos, sizeof(oParams.BlobMode), &oParams.BlobMode);
    result = result && CopyFromBuffer(iBuffer, pos, sizeof(oParams.BlobMaxSize), &oParams.BlobMaxSize);
    result = result && CopyFromBuffer(iBuffer, pos, sizeof(oParams.BlobMaxHeight), &oParams.BlobMaxHeight);
    result = result && CopyFromBuffer(iBuffer, pos, sizeof(oParams.BlobDisparityThreshold), &oParams.BlobDisparityThreshold);
    result = result && CopyFromBuffer(iBuffer, pos, sizeof(oParams.BlobDispDiffSameBlob), &oParams.BlobDispDiffSameBlob);

    if (iVersionNumber >= 47)
    {
        result = result && CopyFromBuffer(iBuffer, pos, sizeof(oParams.ScaleX), &oParams.ScaleX);
        result = result && CopyFromBuffer(iBuffer, pos, sizeof(oParams.ScaleY), &oParams.ScaleY);
        result = result && CopyFromBuffer(iBuffer, pos, sizeof(oParams.BlobConfidenceThresholdRegion1), &oParams.BlobConfidenceThresholdRegion1);
    }

    return result;
}

void CDepthPropertiesImp::SerializePostProcessingMode(std::vector<InuDev::byte>& oBuffer, uint32_t iMode)
{
    uint32_t currBuffSize = uint32_t(oBuffer.size());
    oBuffer.resize(currBuffSize + sizeof(uint32_t));
    COPY_TO_PLACE(iMode, &oBuffer[currBuffSize]);
}

void CDepthPropertiesImp::SerializePostProcessingMode(std::vector<InuDev::byte>& oBuffer, const std::map<CDepthStream::EPostProcessing, bool>& iModes)
{
    uint32_t currBuffSize = uint32_t(oBuffer.size());
    oBuffer.resize(currBuffSize + sizeof(uint32_t) + iModes.size() * (sizeof(uint32_t) + sizeof(bool)) );

    uint32_t mapSize = uint32_t(iModes.size());
    char* place = COPY_TO_PLACE(mapSize, &oBuffer[currBuffSize]);
    for (auto elem : iModes)
    {
        place = COPY_TO_PLACE(elem.first, place);
        place = COPY_TO_PLACE(elem.second, place);
    }
}

bool CDepthPropertiesImp::DeserializePostProcessingMode(const std::vector<InuDev::byte>& iBuffer, uint32_t& oDepthPostProcessingMode)
{
    size_t pos = 0;
    return CopyFromBuffer(iBuffer, pos, sizeof(oDepthPostProcessingMode), &oDepthPostProcessingMode);
}

bool CDepthPropertiesImp::DeserializePostProcessingMode(const std::vector<InuDev::byte>& iBuffer, std::map<CDepthProperties::EPostProcessing, bool>& oDepthPostProcessingMode)
{
    size_t pos = 0;
    uint32_t mapSize = 0;

    bool res = CopyFromBuffer(iBuffer, pos, sizeof(mapSize), &mapSize);

    oDepthPostProcessingMode.clear();
    for (uint32_t i=0; i < mapSize; i++ && res)
    {
        uint32_t key;
        res |= CopyFromBuffer(iBuffer, pos, sizeof(key), &key);
        bool value;
        res |= CopyFromBuffer(iBuffer, pos, sizeof(value), &value);
        oDepthPostProcessingMode[CDepthProperties::EPostProcessing(key)] = value;
    }

    return res;
}

CInuError CDepthPropertiesImp::GetPostProcessingDepthMode(CDepthProperties::EPostProcessing& oVal) const
{
    if (mState != eInitialized && mState != eStarted)
    {
        return eStreamWrongState;
    }

    shared_ptr<vector<unsigned char>>  data(new vector<unsigned char>());
    CInuError ret = InvokeServer(GetServiceType(), CIpcMessage::eGetPostProcessingDepthMode, BASIC_TIMEOUT * 3, data);
    if (ret == eOK)
    {
        uint32_t val(0);
        DeserializePostProcessingMode(*data, val);
        oVal = CDepthProperties::EPostProcessing(val);
    }

    return ret;
}

CInuError CDepthPropertiesImp::GetPostProcessingDepthMode(std::map<CDepthProperties::EPostProcessing, bool>& oPPModes) const
{
    if (mState != eInitialized && mState != eStarted)
    {
        return eStreamWrongState;
    }

    shared_ptr<vector<unsigned char>>  data(new vector<unsigned char>());

    CInuError ret = InvokeServer(GetServiceType(), CIpcMessage::eGetPostProcessingDepthModeExt, BASIC_TIMEOUT * 3, data);
    if (ret == eOK)
    {
        DeserializePostProcessingMode(*data, oPPModes);
    }

    return ret;
}

CInuError CDepthPropertiesImp::GetDefaultPostProcessingMode(CDepthProperties::EPostProcessing& oPostProcessingModeDefault) const
{

    shared_ptr<vector<unsigned char>>  data(new vector<unsigned char>());

    data->resize(sizeof(uint32_t) + mChannelID.FWchannelID.length());
    uint32_t channelIdLength = (uint32_t)mChannelID.FWchannelID.length();

    char* place = COPY_TO_PLACE(channelIdLength, &(*data)[0]);
    InuCommon::COsUtilities::memcpy(place, channelIdLength, mChannelID.FWchannelID.c_str(), channelIdLength);

    CInuError ret = InvokeServer(CIpcMessage::eSensor, CIpcMessage::eGetDepthDefaultPostProcessingMode, BASIC_TIMEOUT * 3, data);
    if (ret == eOK)
    {
        uint32_t val;
        DeserializePostProcessingMode(*data, val);
        oPostProcessingModeDefault = CDepthProperties::EPostProcessing(val);
    }

    return ret;
}

CInuError CDepthPropertiesImp::GetSupportedPostProcessingMode(
    CIpcMessage::EServiceType iServiceType,
    EPostProcessing& oPostProcessingMode
) const
{
    shared_ptr<vector<unsigned char>>  data(new vector<unsigned char>());
    data->resize(sizeof(uint32_t));
    /*char* place =*/ COPY_TO_PLACE((uint32_t&)iServiceType, &(*data)[0]);

    CInuError ret = InvokeServer(CIpcMessage::eSensor, CIpcMessage::eGetSupportedDepthPostProcessingMode, BASIC_TIMEOUT * 3, data);
    if (ret == eOK)
    {
        uint32_t postProcessingMode(0);
        DeserializePostProcessingMode(*data, postProcessingMode);
        oPostProcessingMode = EPostProcessing(postProcessingMode);
    }

    return ret;
}
