#include <tuple>

#include "SlamStreamImp.h"
#include "OSUtilities.h"
#include "StereoImageStream.h"
#include "DepthStream.h"

#include "Logger.h"
#include "IAFExceptions.h"
#include "Sensor/SensorStreamImp.h"
#include "Sensor/InuSensorImp.h"
#include "SerializableImpl.h"
#include "Stereo/StereoImageStreamImp.h"
#include "SlamMapImp.h"

#include <boost/interprocess/managed_shared_memory.hpp>
#include <boost/interprocess/containers/map.hpp>
#include <boost/interprocess/allocators/allocator.hpp>
#include <boost/filesystem.hpp>

using namespace InuDev;
using namespace std;

std::map<int, std::string> CSlamFrameImp::sSlamStateMap;
std::map<int, std::string> CSlamFrameImp::sSlamInternalStateMap;

CSlamFrameImp::CSlamFrameImp()
{
}

CSlamFrameImp::CSlamFrameImp(uint32_t iBufferSize)
    : CSlamFrame(iBufferSize)
{
}

CBaseFrameImp* CSlamFrameImp::Clone(bool iDeepCopy) const
{
    return new CSlamFrameImp(*this);
}

CBaseFrameImp& CSlamFrameImp::Assignment(const CBaseFrameImp& iInput)
{
    return CBaseFrameImp::operator=((const CSlamFrameImp&)iInput);//Olga
}

void CSlamFrameImp::Serialize(
    std::vector<InuDev::byte>& oBuffer,
    ESerializationType iSerializationType,
    uint32_t iVersionNumber
) const
{
    CBaseGeneralFrameImp::Serialize(oBuffer, iSerializationType, iVersionNumber);
    size_t pos = oBuffer.size();
    const uint32_t sizeDebugTrace = uint32_t(mDebugTrace.size());

    if (iVersionNumber >= 41)
    {
        uint32_t newSize = uint32_t(pos +
            sizeof(mPose4x4BodyToWorld) +
            sizeof(mPose4x4WorldToBody) +
            sizeof(mSlamState) +
            sizeof(mSlamInternalState) +
            sizeof(sizeDebugTrace) +
            sizeDebugTrace * sizeof(byte)
        );

        oBuffer.resize(newSize);

        char* place = COPY_TO_PLACE(mSlamState, &oBuffer[pos]);
        place = COPY_TO_PLACE(mSlamInternalState, place);
        place = COPY_TO_PLACE(mPose4x4BodyToWorld, place);
        place = COPY_TO_PLACE(mPose4x4WorldToBody, place);

        place = COPY_TO_PLACE(sizeDebugTrace, place);
        for (const auto& dt : mDebugTrace)
        {
            place = COPY_TO_PLACE(dt, place);
        }
    }
}

size_t  CSlamFrameImp::Deserialize(
    const std::vector<InuDev::byte>& iBuffer,
    CSerializationParams& iSerializationParams
)
{
    bool result = true;
    size_t pos = CBaseGeneralFrameImp::Deserialize(iBuffer, iSerializationParams);
    if (pos == 0 || !GetFrame().Valid)
    {
        return pos;
    }

    result = CopyFromBuffer(iBuffer, pos, sizeof(mSlamState), &mSlamState);
    result = result && CopyFromBuffer(iBuffer, pos, sizeof(mSlamInternalState), &mSlamInternalState);
    result = result && CopyFromBuffer(iBuffer, pos, mPose4x4BodyToWorld.size() * sizeof(float), &mPose4x4BodyToWorld[0]);
    result = result && CopyFromBuffer(iBuffer, pos, mPose4x4WorldToBody.size() * sizeof(float), &mPose4x4WorldToBody[0]);
    //result = result && CopyFromBuffer(iBuffer, pos, sizeof(mSlamInternalState), &mSlamInternalState);
    uint32_t sizeDebugTrace(0);
    result = result && CopyFromBuffer(iBuffer, pos, sizeof(sizeDebugTrace), &sizeDebugTrace);
    for (uint32_t i = 0; i < sizeDebugTrace; i++)
    {
        byte val(0);
        result = result && CopyFromBuffer(iBuffer, pos, sizeof(val), &val);
        mDebugTrace.push_back(val);
    }
    
    //if (mSlamState)
    //{
    //    for (int i = 0; i < 100; i++)
    //    {
    //        int keyNumber = (1 << i);
    //        if (mSlamState & keyNumber && !sSlamStateMap[keyNumber].empty())
    //        {
    //            mSlamStateDescription[keyNumber] = sSlamStateMap[keyNumber];
    //        }
    //    }
    //}

    //if (mSlamInternalState)
    //{
    //    for (int i = 0; i < 100; i++)
    //    {
    //        uint32_t keyNumber = (1 << i);
    //        if (mSlamState & keyNumber && !sSlamInternalStateMap[keyNumber].empty())
    //        {
    //            mSlamInternalStateDescription[keyNumber] = sSlamInternalStateMap[keyNumber];
    //        }
    //    }
    //}

    return pos;
}

CInuError CSlamFrameImp::LoadSlamInfo()
{
    //boost::filesystem::path configPath = boost::filesystem::path(InuCommon::COsUtilities::GetCommonConfigPath()) / "Slam" / "SlamInfo.yaml";

    //// Open the YAML file for reading
    //cv::FileStorage fs(configPath.string(), cv::FileStorage::READ);
    //if (!fs.isOpened())
    //{
    //    RETURN_EXCEPT_STREAMS_ARGS(eFileOpenError, std::string("Failed in  open ") + configPath.string());
    //}

    //// Read SlamState
    //for (int i = 0; i < 100; i++)
    //{
    //    uint32_t keyNumber = (1 << i);
    //    std::string key = "SlamState." + std::to_string(keyNumber);
    //    std::string value = fs[key];
    //    if (!value.empty())
    //    {
    //        sSlamStateMap[keyNumber] = value;
    //    }
    //}

    //// Read SlamInternalState
    //for (int i = 0; i < 100; i++)
    //{
    //    uint32_t keyNumber = (1 << i);
    //    std::string key = "SlamInternalState." + std::to_string(keyNumber);
    //    std::string value = fs[key];
    //    if (!value.empty())
    //    {
    //        sSlamInternalStateMap[keyNumber] = value;
    //    }
    //}

    //// Release the file storage
    //fs.release();

    //// Print SlamState
    //std::cout << "SlamState:" << std::endl;
    //for (const auto& pair : sSlamStateMap)
    //{
    //    std::cout << pair.first << ": " << pair.second << std::endl;
    //}

    //// Print SlamInternalState
    //std::cout << "SlamInternalState:" << std::endl;
    //for (const auto& pair : sSlamInternalStateMap)
    //{
    //    std::cout << pair.first << ": " << pair.second << std::endl;
    //}

    return eOK;
}


/////////////////////////////////////////////////////////////////////////     CSlamStreamImp    /////////////////////////////////////////////////////////////////////////////


InuDev::CSlamStreamImp::CSlamStreamImp(std::weak_ptr<CInuSensorImp> iSensor, CIpcMessage::ChannelIDType iChannelID )
    : CBaseStreamImp(iSensor, iChannelID)
    , mUserCallback{ nullptr }
{
    mTrajectory.clear();
    mTrackingLostBetweenKeyFrames = false;
}

CSlamStreamImp::~CSlamStreamImp()
{
    Stop();
    Terminate();
}

CInuError CSlamStreamImp::Init()
{
    Slam::CTransformationsParams transformations;
    return Init(transformations);
}

CInuError CSlamStreamImp::Init(
    const Slam::CTransformationsParams& iTransformations,
    bool iExposeMap/* = false*/,
    EDebugTraceMode iDebugTrace/* = EDebugTraceMode::eDefault*/
)
{
    // DEGUG code
    //iTransformations.CameraSystem = Slam::eVirtualCameraLeftCamera;
    //iTransformations.CameraToModule = { { 1.0, 0.0, 0.0, 0.0, 0.0, 1.0, 0.0, 0.0, 0.0, 0.0, 1.0, 0.0, 0.0, 0.0, 0.0, 1.0 } };
    //iTransformations.ModuleToBody = { { 1.0, 0.0, 0.0, 0.0, 0.0, 1.0, 0.0, 0.0, 0.0, 0.0, 1.0, 0.0, 0.0, 0.0, 0.0, 1.0 } };
    //iTransformations.Body0ToWorld = { { 1.0, 0.0, 0.0, 0.0, 0.0, 1.0, 0.0, 0.0, 0.0, 0.0, 1.0, 0.0, 0.0, 0.0, 0.0, 1.0 } };
    //iExposeMap = true;
    //iDebugTrace = EDebugTraceMode::eEnable;

    shared_ptr<vector<unsigned char>>  serializedData = std::make_shared<vector<unsigned char>>();

    serializedData->push_back(byte(iDebugTrace));
    serializedData->push_back(iExposeMap);
    SerializeTransformationsParams(*serializedData, iTransformations);

    CInuError res = BaseInit(serializedData);
    if (res == eOK && iExposeMap == true)
    {
    	try
        {
            std::string sharedMemoryFileTempDir;

#if defined(BOOST_VERSION) && (BOOST_VERSION > 105500)
            boost::interprocess::ipcdetail::get_shared_dir(sharedMemoryFileTempDir);
#else
            boost::interprocess::ipcdetail::tmp_folder(sharedMemoryFileTempDir);
#endif

#if defined(__GNUC__) && !defined(__ANDROID__)
            sharedMemoryFileTempDir = "/dev/shm";
#endif
            boost::filesystem::path boostTempPath(sharedMemoryFileTempDir);
            boost::filesystem::path boostFileName(SLAM_MAP_FILE_NAME);
            boost::filesystem::path fullPath = boostTempPath / boostFileName;

            shared_ptr<CSlamMapImp> mapPoints = make_shared<CSlamMapImp>(fullPath.string(), SLAM_SHARED_MAP_NAME);

            mapPoints->mSegment = boost::interprocess::managed_mapped_file(boost::interprocess::open_only, fullPath.string().c_str());

            //Assign allocator 
            typedef boost::interprocess::allocator<CSlamMap::MapPointPair, boost::interprocess::managed_shared_memory::segment_manager> ShmemAllocator;

            //The map
            typedef boost::interprocess::map<CSlamMap::MapPointIndex, CSlamMap::MapPoint, std::less<CSlamMap::MapPointIndex>, ShmemAllocator> MySHMMap;

            //access the map in SHM through the offset ptr                                                         
            mapPoints->mMap = mapPoints->mSegment.find<MySHMMap>(SLAM_SHARED_MAP_NAME).first;

            mMapPoints = mapPoints;

            mMapPoints->GoToBegin();
        }
        catch (std::exception& e)
        {
            RETURN_EXCEPT_STREAMS_ARGS(eSharedMemoryException, std::string("Failed in CSlamStreamImp::Init shared map open ") + e.what());
        }
    }

    CSlamFrameImp::LoadSlamInfo();
    return res;
}

CInuError CSlamStreamImp::Terminate()
{
    return  BaseTerminate();
}

CInuError CSlamStreamImp::Start()
{
    return BaseStart();
}

void CSlamStreamImp::InternalCallback(std::shared_ptr<CSlamStream> stream, std::shared_ptr<const CSlamFrame> frame, CInuError rc)
{
    if (true
        && rc == InuDev::EErrorCode::eOK
        && frame->Valid
    )
    {
        if (!(frame->mSlamState & InuDev::CSlamFrame::ESlamState::eTrackOK))
        {
            mTrackingLostBetweenKeyFrames = true;
        }

        if (frame->mSlamInternalState & InuDev::CSlamFrame::ESlamInternalState::eKeyframe)
        {
            //std::cout << "key frame index = " << frame->FrameIndex << ", mSlamInternalState = " << frame->mSlamInternalState << std::endl;

            mTrajectory.emplace_back(frame->mPose4x4BodyToWorld, frame->mPose4x4WorldToBody, frame->FrameIndex, mTrackingLostBetweenKeyFrames);

            mTrackingLostBetweenKeyFrames = false;
        }
    }

    if (mUserCallback)
    {
        mUserCallback(stream, frame, rc);
    }
}

CInuError CSlamStreamImp::Register(
    CSlamStream::CallbackFunction  iCallback,
    unsigned int iTimeout
)
{
    mUserCallback = iCallback;

    if (iCallback)
    {
        auto callback = (CSlamStream::CallbackFunction)std::bind(&CSlamStreamImp::InternalCallback, this, std::placeholders::_1, std::placeholders::_2, std::placeholders::_3);

        return SetCallbackAndStartAquisition(callback, iTimeout);
    }

    mTrajectory.clear();

    return SetCallbackAndStartAquisition(iCallback, iTimeout);
}

CInuError CSlamStreamImp::Stop()
{
    return BaseStop();
}

CInuError CSlamStreamImp::GetFrame( std::shared_ptr<const CSlamFrame>& iFrame, unsigned int iTimeout)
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

        CSlamFrameImp* temp = new CSlamFrameImp();
        temp->Deserialize(*data, params);
        iFrame = std::shared_ptr<CSlamFrame>(temp, CBaseFrameImp::CBaseFramedeleter(shared_from_this()));
        if (!iFrame->Valid)
        {
            ret = eInvalidFrame;
        }

    }
    return ret;
}

CInuError CSlamStreamImp::GetTransformationsParams(
    Slam::CTransformationsParams& oParams
)
{
    shared_ptr<vector<unsigned char>>  data(new vector<unsigned char>());
    CInuError ret = InvokeServer(GetServiceType(), CIpcMessage::eGetTransformationsParams, BASIC_TIMEOUT * 3, data);
    if (ret == eOK)
    {
        if (DeserializeTransformationsParams(*data, oParams) == false)
        {
            ret = eSerializationException;
        }
    }
    return ret;
}

void CSlamStreamImp::SerializeTransformationsParams(
    std::vector<InuDev::byte>& oBuffer,
    const Slam::CTransformationsParams& iParams
)
{
    const size_t startBuff = oBuffer.size();
    const size_t newSize = startBuff +
        sizeof(Slam::ECoordinateSystem) +
        Slam::TRANS_MATRIX_SIZE * sizeof(float) +        // CameraToModule
        Slam::TRANS_MATRIX_SIZE * sizeof(float) +        // ModuleToBody
        Slam::TRANS_MATRIX_SIZE * sizeof(float);         // Body0ToWorld

    oBuffer.resize(startBuff + newSize);
    char* place = COPY_TO_PLACE(iParams.CameraSystem, &oBuffer[startBuff]);
    place = COPY_TO_PLACE(iParams.CameraToModule, place);
    place = COPY_TO_PLACE(iParams.ModuleToBody, place);
    place = COPY_TO_PLACE(iParams.Body0ToWorld, place);
}

size_t CSlamStreamImp::DeserializeTransformationsParams(
    const std::vector<InuDev::byte>& iBuffer,
    Slam::CTransformationsParams& oParams,
    const size_t iStartPos/* = 0*/
)
{
    size_t pos = iStartPos;
    bool result = CopyFromBuffer(iBuffer, pos, sizeof(oParams.CameraSystem), &oParams.CameraSystem);
    result = result && CopyFromBuffer(iBuffer, pos, sizeof(oParams.CameraToModule), &oParams.CameraToModule);
    result = result && CopyFromBuffer(iBuffer, pos, sizeof(oParams.ModuleToBody), &oParams.ModuleToBody);
    result = result && CopyFromBuffer(iBuffer, pos, sizeof(oParams.Body0ToWorld), &oParams.Body0ToWorld);

    return pos;
}

void CSlamStreamImp::SerializeSetPoseParams(
    std::vector<InuDev::byte>& oBuffer,
    const Slam::CSetPose& iParams
)
{
    const size_t startBuff = oBuffer.size();
    const size_t newSize = startBuff +
        sizeof(Slam::ESetMode) +
        Slam::TRANS_MATRIX_SIZE * sizeof(float);

    oBuffer.resize(startBuff + newSize);
    char* place = COPY_TO_PLACE(iParams.Mode, &oBuffer[startBuff]);
    place = COPY_TO_PLACE(iParams.PoseBodyToWorld, place);
}

size_t CSlamStreamImp::DeserializeSetPoseParams(
    const std::vector<InuDev::byte>& iBuffer,
    Slam::CSetPose& oParams,
    const size_t iStartPos/* = 0*/
)
{
    size_t pos = iStartPos;
    bool result = CopyFromBuffer(iBuffer, pos, sizeof(oParams.Mode), &oParams.Mode);
    result = result && CopyFromBuffer(iBuffer, pos, sizeof(oParams.PoseBodyToWorld), &oParams.PoseBodyToWorld);

    return pos;
}

CInuError CSlamStreamImp::SetSlamPose(
    const Slam::CSetPose& iPose
)
{
    shared_ptr<vector<unsigned char>>  data(new vector<unsigned char>());
    SerializeSetPoseParams(*data, iPose);
    return  InvokeServer(GetServiceType(), CIpcMessage::eSetSlamPose, BASIC_TIMEOUT * 3, data);
}

CInuError CSlamStreamImp::LoadSlamMap(
    const std::string& iPath    // string to the location of the saved map
)
{
    return eNotSupportedByChipRevision;
}

CInuError CSlamStreamImp::SaveSlamMap(
    const std::string& iPath    // string to the location of the saved map
)
{
    shared_ptr<vector<unsigned char>>  data(new vector<unsigned char>());
    SerializeMapInfo(*data, iPath);
    return  InvokeServer(GetServiceType(), CIpcMessage::eSaveSlamMap, BASIC_TIMEOUT * 3, data);
}

CInuError CSlamStreamImp::GetSlamMap(
    std::shared_ptr<CSlamMap>& oMapPoints
) 
{
    if (!mMapPoints)
    {
        RETURN_EXCEPT_STREAMS_ARGS(eServiceNotInitaliazed, std::string("Failed in CSlamStreamImp::GetSlamMap() Slam Map not initialized "));
    }
    oMapPoints = mMapPoints;

    return eOK;
}

CInuError CSlamStreamImp::GetSlamTrajectory(
    CSlamStream::Trajectory *& oSlamTrajectory,
    bool iClear
)
{
    if (iClear)
    {
        mTrajectory.clear();
    }

    oSlamTrajectory = &mTrajectory;

    return InuDev::EErrorCode::eOK;
}

void CSlamStreamImp::SerializeMapInfo(
    std::vector<InuDev::byte>& oBuffer, 
    const std::string& iMapFileName
)
{
    oBuffer.assign(iMapFileName.begin(), iMapFileName.end());
}

bool CSlamStreamImp::DerializeMapInfo(
    const std::vector<InuDev::byte>& iBuffer,
    std::string& oMapFileMane,
    const size_t iStartPos/* = 0*/
)
{
    oMapFileMane = std::string(iBuffer.begin(), iBuffer.end());
    return true;
}

CInuError CSlamStreamImp::GetFrame(std::shared_ptr<const CBaseFrame>& oFrame, unsigned int iTimeout/* = CBaseStream::FPS_BASED_TIMEOUT*/)
{
    std::shared_ptr<const CSlamFrame> frame;
    CInuError res = GetFrame(frame, iTimeout);
    {
        oFrame = frame;
    }
    return res;
}

CInuError CSlamStreamImp::Register(CBaseStream::CallbackFunction iCallback, unsigned int iTimeout/* = CBaseStream::FPS_BASED_TIMEOUT*/)
{
    return SetCallbackAndStartAquisition(iCallback, iTimeout);
}



struct CharacterType {
    std::string attribute1;
    std::string attribute2;
};





