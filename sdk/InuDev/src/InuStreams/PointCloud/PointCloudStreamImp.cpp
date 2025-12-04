#include "PointCloudStreamImp.h"
#include "PointCloudFrameImp.h"
#include "SerializableImpl.h"
#include "Depth/DepthStreamImp.h"
#include "General/StreamsConfigParams.h"

using namespace InuDev;
using namespace std;

CPointCloudStreamImp::CPointCloudStreamImp(
    std::weak_ptr<CInuSensorImp> iSensor,
    CIpcMessage::ChannelIDType iChannelID
)
    :   CDepthPropertiesImp(iSensor, iChannelID, CIpcMessage::EServiceType::ePointCloud)
    ,   mRegChannel(-1)
{
    mEventBufferSize = CStreamsConfigParams::GetTheInstance().mPointCloud.mMemoryPoolSize;
}

CPointCloudStreamImp::~CPointCloudStreamImp()
{
    Stop();
    Terminate();
}

CInuError   CPointCloudStreamImp::Init(
    const CVoxelFilterParams& iParams,
    InuDev::CDepthProperties::EPostProcessing iDepthPProcessing/* = InuDev::CDepthProperties::EPostProcessing::eDefaultPP*/
)
{
    mVoxelParams = std::make_shared<CVoxelFilterParams>(iParams);
    mDepthPostProcessingType = iDepthPProcessing;

    return InternalInit();
}

CInuError   CPointCloudStreamImp::Init(
    const C3DSegmentationParams& iParams,
    InuDev::CDepthProperties::EPostProcessing iDepthPProcessing/* = InuDev::CDepthProperties::EPostProcessing::eDefaultPP*/
)
{
    m3DSegmentationParams = std::make_shared<C3DSegmentationParams>(iParams);
    mDepthPostProcessingType = iDepthPProcessing;

    return InternalInit();
}

CInuError CPointCloudStreamImp::Init(
    InuDev::CDepthProperties::EPostProcessing iDepthPProcessing
)
{
    mDepthPostProcessingType = iDepthPProcessing;

    return InternalInit();
}

CInuError CPointCloudStreamImp::Init(
    uint32_t iColorChannel,
    InuDev::CDepthProperties::EPostProcessing iDepthPProcessing/* = InuDev::CDepthProperties::EPostProcessing::eDefaultPP*/
)
{
    mRegChannel = iColorChannel;
    mPostProcessingType = 4/*CPointCloudStream::eColored*/;
    mDepthPostProcessingType = iDepthPProcessing;

    return InternalInit();
}

void CPointCloudStreamImp::SerializeInitParams(
    std::vector<InuDev::byte>& oBuffer,
    uint32_t iColorChannel,
    uint32_t iPostProcessing,
    InuDev::CDepthProperties::EPostProcessing iPPType,
    const std::shared_ptr<CPointCloudStream::CVoxelFilterParams> iVoxelParams/* = nullptr*/,
    const std::shared_ptr<CPointCloudStream::C3DSegmentationParams> i3DSegmentationParams/* = nullptr*/
)
{
    uint32_t deprUInt(0);
    oBuffer.push_back('0'); //deprecated YUV input settings serializedData->push_back(iYuvInput ? '1' : '0'); in depth legasy
    oBuffer.push_back('0'); //RGB map (legacy before 2.01.00  in depth legacy
    oBuffer.push_back(deprUInt);
    oBuffer.push_back(deprUInt);
    oBuffer.push_back(iColorChannel);
    oBuffer.push_back(iPostProcessing);
    oBuffer.push_back(iPPType);

    if (i3DSegmentationParams)
    {
        Serialize3DSegmentationParams(oBuffer, *i3DSegmentationParams);
    }
    else if (iVoxelParams)
    {
        SerializeVoxeFilterParams(oBuffer, *iVoxelParams);
    }
}

bool CPointCloudStreamImp::DeserializeInitParams(
    const std::vector<InuDev::byte>& iBuffer,
    uint32_t& oColorChannel,
    uint32_t& oPostProcessing,
    InuDev::CDepthProperties::EPostProcessing& oPPType,
    std::shared_ptr<CPointCloudStream::CVoxelFilterParams>& oVoxelParams,
    std::shared_ptr<CPointCloudStream::C3DSegmentationParams>& o3DSegmentationParams,
    uint32_t iVersionNumber
)
{
    const uint32_t HEADER_SIZE = iVersionNumber >= 53 ? 7 : 6;
    if (iBuffer.size() < HEADER_SIZE)
    {
        return false;
    }

    oColorChannel = (iBuffer[4] == uint8_t(DEFAULT_CHANNEL_ID)) ? DEFAULT_CHANNEL_ID : uint32_t(iBuffer[4]);
    oPostProcessing = iBuffer[5];

    if (iBuffer.size() < 7)
    {
        return true;
    }

    oPPType = InuDev::CDepthProperties::EPostProcessing(iBuffer[6]);

    if (iBuffer.size() <= HEADER_SIZE)
    {
        return true;
    }

    //It's workaround. In this version doesn't exist backward compatibility for voxel and 3d Segmentation.
    if (iVersionNumber == 52)
    {
        return true;
    }

    if (iBuffer.size() == HEADER_SIZE + sizeof(CPointCloudStream::CVoxelFilterParams))
    {
        std::shared_ptr<CPointCloudStream::CVoxelFilterParams> voxelParams = std::make_shared<CPointCloudStream::CVoxelFilterParams>();
        bool res = CPointCloudStreamImp::DeserializeVoxeFilterParams(iBuffer, *voxelParams, HEADER_SIZE);
        if (!res)
        {
            return res;
        }

        if (iVersionNumber >= 53 || (voxelParams->VoxelLeafSizeX && voxelParams->VoxelLeafSizeY && voxelParams->VoxelLeafSizeZ))
        {
            oVoxelParams = voxelParams;
        }
    }
    else
    {
        std::shared_ptr<C3DSegmentationParams> segmentationParams = std::make_shared<CPointCloudStream::C3DSegmentationParams>();
        bool res =  Deserialize3DSegmentationParams(iBuffer, *segmentationParams, HEADER_SIZE);
        if (!res)
        {
            return res;
        }

        if (iVersionNumber >= 53 ||
            (segmentationParams->VoxelLeafSizeX && segmentationParams->VoxelLeafSizeY && segmentationParams->VoxelLeafSizeZ &&
            segmentationParams->CalibrationFrameInterval && segmentationParams->GroundThreshold))
        {
            o3DSegmentationParams = segmentationParams;
        }
    }

    return true;
}

CInuError  CPointCloudStreamImp::InternalInit()
{
    std::shared_ptr<vector<unsigned char>> data = std::make_shared<vector<unsigned char>>();
    SerializeInitParams(*data,
        mRegChannel,
        mPostProcessingType,
        mDepthPostProcessingType,
        mVoxelParams,
        m3DSegmentationParams);

    if (mPostProcessingType == uint32_t(CPointCloudStream::EPostProcessing::eNone))
    {
        mChannelID.OutputType = CPointCloudFrame::EFormat::e3DPoints;
    }
    else if (mPostProcessingType == uint32_t(4 /*CPointCloudStream::EPostProcessing::eColored*/))
    {
        mChannelID.OutputType = CPointCloudFrame::EFormat::e3DPointsRGB;
    }
    else
    {
        return eUnexpectedInitParameter;
    }

    return  BaseInit(data);
}

CBaseFrameImp* CPointCloudStreamImp::CreateFrame()
{
    return new CPointCloudFrameImp();
}

CInuError CPointCloudStreamImp::Register(CallbackFunction iCallback, unsigned int iTimeout)
{
    return SetCallbackAndStartAquisition(iCallback, iTimeout);
}

CInuError  CPointCloudStreamImp::GetFrame(std::shared_ptr<const CPointCloudFrame>& oFrame, unsigned int iTimeout/* = CBaseStream::FPS_BASED_TIMEOUT*/)
{
    if (mState != eStarted)
    {
        return eStreamWrongState;
    }

    StartServiceAcquisition();

    std::shared_ptr<std::vector<unsigned char>> data(new std::vector<unsigned char>());
    CInuError ret = InvokeServer(GetServiceType(), CIpcMessage::ePumpStream, iTimeout, data);
    if (ret == eOK)
    {
        CSerializationParams params(mMemoryMappedArea);

        CPointCloudFrameImp* temp = new CPointCloudFrameImp();
        temp->Deserialize(*data, params);
        oFrame = std::shared_ptr<CPointCloudFrameImp>(temp, CBaseFrameImp::CBaseFramedeleter(shared_from_this()));
    }
    return ret;
}

CInuError   CPointCloudStreamImp::SetDecimationFactor(const std::pair<uint32_t, uint32_t>& iVal)
{
	if (mState == eUninitialized)
	{
		return eStreamWrongState;
	}

	if (iVal.first < 1 || iVal.first > 10 || iVal.second < 1 || iVal.second > 10)
	{
		RETURN_EXCEPT_STREAMS_ARGS(eBadPointCloudDecimationFactor, "Failed to init CPointCloudStreamImp::SetDecimationFactor - Invalid Decimation Factor " + to_string(iVal.first) + "  " + to_string(iVal.second));
	}

	std::vector<InuDev::byte> buffer;
	SerializeDecimation(buffer, iVal, CIpcMessage::CURRENT_VERSION_NUMBER);
	shared_ptr<vector<unsigned char>> data(new vector<unsigned char>(buffer));

	return InvokeServer(GetServiceType(), CIpcMessage::eSetDecimationFactor, BASIC_TIMEOUT * 3, data);
}

CInuError CPointCloudStreamImp::GetDecimationFactor(std::pair<uint32_t, uint32_t>& oVal)
{
	shared_ptr<vector<unsigned char>>  data(new vector<unsigned char>());
	CInuError ret = InvokeServer(GetServiceType(), CIpcMessage::eGetDecimationFactor, BASIC_TIMEOUT * 3, data);
	if (ret == eOK)
	{
		DeserializeDecimation(*data, oVal, CIpcMessage::CURRENT_VERSION_NUMBER);
	}
	return ret;
}

CInuError    CPointCloudStreamImp::SetPointCloudFPS(unsigned int iPointCoudFPS)
{
	if (mState == eUninitialized)
	{
		return eStreamWrongState;
	}

	shared_ptr<vector<unsigned char>>  data(new vector<unsigned char>());
	data->push_back(iPointCoudFPS);
    return InvokeServer(GetServiceType(), CIpcMessage::eSetPointCloudFPS, BASIC_TIMEOUT * 3, data);
}

CInuError   CPointCloudStreamImp::SetDisparityParams(const CDisparityParams& params)
{
	if (mState == eUninitialized)
	{
		return eStreamWrongState;
	}

	shared_ptr<vector<unsigned char>>  data(new vector<unsigned char>());
	CDepthPropertiesImp::Serialize(*data, params, CIpcMessage::CURRENT_VERSION_NUMBER);

    return InvokeServer(GetServiceType(), CIpcMessage::eSetDisparityParams, BASIC_TIMEOUT * 3, data);
}

CInuError   CPointCloudStreamImp::GetDisparityParams(CDisparityParams& params) const
{
	shared_ptr<vector<unsigned char>>  data(new vector<unsigned char>());
	CInuError ret = InvokeServer(GetServiceType(), CIpcMessage::eGetDisparityParams, BASIC_TIMEOUT * 3, data);
	if (ret == eOK)
	{
		if (CDepthPropertiesImp::Deserialize(*data, params, CIpcMessage::CURRENT_VERSION_NUMBER) == false)
		{
			ret = eSerializationException;
		}
	}
	return ret;
}

void CPointCloudStreamImp::SerializeDecimation(std::vector<InuDev::byte>& oBuffer, const std::pair<uint32_t, uint32_t>& iVal, uint32_t iVersionNum)
{
    oBuffer.resize(oBuffer.size() + sizeof(uint32_t)*2);
    char* place = COPY_TO_PLACE(iVal.first, &oBuffer[0]);
    if (iVersionNum > 26)
    {
        place = COPY_TO_PLACE(iVal.second, place);
    }
}

bool CPointCloudStreamImp::DeserializeDecimation(const std::vector<InuDev::byte>& iBuffer, std::pair<uint32_t, uint32_t>& oVal, uint32_t iVersionNum)
{
    size_t pos(0);
    bool result = CopyFromBuffer(iBuffer, pos, sizeof(uint32_t), &oVal.first);
    if (result && iVersionNum > 26)
    {
        result = CopyFromBuffer(iBuffer, pos, sizeof(uint32_t), &oVal.second);
    }

    return result;
}
void CPointCloudStreamImp::SerializeVoxeFilterParams(
    std::vector<InuDev::byte>& oBuffer,
    const CPointCloudStream::CVoxelFilterParams& iParams
)
{
    const size_t startBuff = oBuffer.size();
    const size_t newSize =
        sizeof(uint32_t)    // mMaxDepth
        + sizeof(uint32_t)  // mVoxelLeafSizeX
        + sizeof(uint32_t)  // mVoxelLeafSizeY
        + sizeof(uint32_t); // mVoxelLeafSizeZ
    oBuffer.resize(startBuff + newSize);

    char* place = COPY_TO_PLACE(iParams.MaxDepth, &oBuffer[startBuff]);
    place = COPY_TO_PLACE(iParams.VoxelLeafSizeX, place);
    place = COPY_TO_PLACE(iParams.VoxelLeafSizeY, place);
    place = COPY_TO_PLACE(iParams.VoxelLeafSizeZ, place);
}

bool CPointCloudStreamImp::DeserializeVoxeFilterParams(
    const std::vector<InuDev::byte>& iBuffer,
    CPointCloudStream::CVoxelFilterParams& oParams,
    const size_t iStartPos/* = 0*/
)
{
    bool result = true;
    size_t pos = iStartPos;

    result = result && CopyFromBuffer(iBuffer, pos, sizeof(oParams.MaxDepth), &oParams.MaxDepth);
    result = result && CopyFromBuffer(iBuffer, pos, sizeof(oParams.VoxelLeafSizeX), &oParams.VoxelLeafSizeX);
    result = result && CopyFromBuffer(iBuffer, pos, sizeof(oParams.VoxelLeafSizeY), &oParams.VoxelLeafSizeY);
    result = result && CopyFromBuffer(iBuffer, pos, sizeof(oParams.VoxelLeafSizeZ), &oParams.VoxelLeafSizeZ);

    return result;
}

void CPointCloudStreamImp::Serialize3DSegmentationParams(
    std::vector<InuDev::byte>& oBuffer,
    const CPointCloudStream::C3DSegmentationParams& iParams
)
{
    const CVoxelFilterParams& VParams = iParams;

    SerializeVoxeFilterParams(oBuffer, VParams);
    const size_t startBuff = oBuffer.size();
    const size_t newSize =
        //sizeof(uint32_t)    // objectSegmentationEn
        sizeof(uint32_t)  // CalibrationFrameInterval
        + sizeof(uint32_t)  // GroundThreshold
        + sizeof(bool) // AddFloorFlag
        + sizeof(uint32_t)  // ClusteringMinNeighbors
        + sizeof(float)  // ClusteringEpsilon
        + sizeof(float); // ClusterMinPoints
    oBuffer.resize(startBuff + newSize);

    char* place = COPY_TO_PLACE(iParams.CalibrationFrameInterval, &oBuffer[startBuff]);
    place = COPY_TO_PLACE(iParams.GroundThreshold, place);
    place = COPY_TO_PLACE(iParams.AddFloorFlag, place);
    place = COPY_TO_PLACE(iParams.ClusteringMinNeighbors, place);
    place = COPY_TO_PLACE(iParams.ClusteringEpsilon, place);
    place = COPY_TO_PLACE(iParams.ClusterMinPoints, place);
}

bool CPointCloudStreamImp::Deserialize3DSegmentationParams(
    const std::vector<InuDev::byte>& iBuffer,
    CPointCloudStream::C3DSegmentationParams& oParams,
    const size_t iStartPos/* = 0*/
)
{
    CVoxelFilterParams VParams;
    DeserializeVoxeFilterParams(iBuffer, VParams, iStartPos);
    bool result = true;
    size_t pos = iStartPos + sizeof(CVoxelFilterParams);

    oParams.MaxDepth = VParams.MaxDepth;
    oParams.VoxelLeafSizeX = VParams.VoxelLeafSizeX;
    oParams.VoxelLeafSizeY = VParams.VoxelLeafSizeY;
    oParams.VoxelLeafSizeZ = VParams.VoxelLeafSizeZ;

    result = result && CopyFromBuffer(iBuffer, pos, sizeof(oParams.CalibrationFrameInterval), &oParams.CalibrationFrameInterval);
    result = result && CopyFromBuffer(iBuffer, pos, sizeof(oParams.GroundThreshold), &oParams.GroundThreshold);
    result = result && CopyFromBuffer(iBuffer, pos, sizeof(oParams.AddFloorFlag), &oParams.AddFloorFlag);
    result = result && CopyFromBuffer(iBuffer, pos, sizeof(oParams.ClusteringMinNeighbors), &oParams.ClusteringMinNeighbors);
    result = result && CopyFromBuffer(iBuffer, pos, sizeof(oParams.ClusteringEpsilon), &oParams.ClusteringEpsilon);
    result = result && CopyFromBuffer(iBuffer, pos, sizeof(oParams.ClusterMinPoints), &oParams.ClusterMinPoints);

    return result;
}

CInuError CPointCloudStreamImp::GetColorChannelID(uint32_t& oColorChannelID)
{
    if (mState != eInitialized && mState != eStarted)
    {
        return eStreamWrongState;
    }

    shared_ptr<vector<unsigned char>>  data(new vector<unsigned char>());
    CInuError ret = InvokeServer(GetServiceType(), CIpcMessage::eGetColoredChannelID, BASIC_TIMEOUT * 3, data);
    if (ret == eOK)
    {
        size_t pos = 0;
        if (!CopyFromBuffer(*data, pos, sizeof(uint32_t), &oColorChannelID))
        {
            ret = eSerializationException;
        }
    }
    return ret;
}


CInuError CPointCloudStreamImp::GetFrame(std::shared_ptr<const CBaseFrame>& oFrame, unsigned int iTimeout /*= CBaseStream::FPS_BASED_TIMEOUT*/)
{
    std::shared_ptr<const CPointCloudFrame> frame;
    CInuError res = GetFrame(frame, iTimeout);
    {
        oFrame = frame;
    }
    return res;
}

CInuError CPointCloudStreamImp::Register(CBaseStream::CallbackFunction iCallback, unsigned int iTimeout /*= CBaseStream::FPS_BASED_TIMEOUT*/)
{
    return SetCallbackAndStartAquisition(iCallback, iTimeout);
}


