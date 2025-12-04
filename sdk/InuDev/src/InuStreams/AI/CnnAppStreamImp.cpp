#include "CnnAppStreamImp.h"

#include "Logger.h"
#include "IAFExceptions.h"
#include "SerializableImpl.h"
#include "Image/ImageFrameImp.h"
#include "General/StreamsConfigParams.h"

using namespace InuDev;
using namespace std;


CBaseFrameImp* CCnnAppFrameImp::Clone(bool iDeepCopy) const
{
    if (iDeepCopy)
    {
        return new CCnnAppFrameImp(*this);
    }

    auto ret = new CCnnAppFrameImp;

    ret->CBaseFrame::operator=(*this);

    ret->mOutputType = mOutputType;

    ret->mData = nullptr;
    ret->mDataSize = mDataSize;
    ret->mReleaseData = false;

    return ret;
}

CBaseFrameImp& CCnnAppFrameImp::Assignment(const CBaseFrameImp& iInput)
{
    return operator=((const CCnnAppFrameImp&)iInput);
}

void CCnnAppFrameImp::Serialize(std::vector<InuDev::byte>& oBuffer, ESerializationType iSerializationType, uint32_t iVersionNumber) const
{
    CBaseGeneralFrameImp::Serialize(oBuffer, iSerializationType, iVersionNumber);
    size_t pos = oBuffer.size();
    size_t length(pos + (3*sizeof(uint32_t)) + sizeof(CCnnAppFrame::mOutputType));
    oBuffer.resize(length);
    char* place;

    std::shared_ptr<std::vector<CDetectedObject>> tmpObjects = nullptr;
    length += sizeof(uint32_t);
    if (mDetectedObjects != nullptr)
    {
        tmpObjects = mDetectedObjects;
        for (auto it = tmpObjects->begin(); it != tmpObjects->end(); ++it)
        {
            length += it->ClassID.size() + sizeof(uint32_t);
            length += sizeof(CCnnAppFrame::CDetectedObject);
        }
    }

    std::shared_ptr<std::vector<CDetectedPose>> tmpPoses = nullptr;
    length += sizeof(uint32_t);
    if (mDetectedPoses != nullptr)
    {
        tmpPoses = mDetectedPoses;
        for (auto it = tmpPoses->begin(); it != tmpPoses->end(); ++it)
        {
            length += it->ClassID.size() + sizeof(uint32_t);
            length += sizeof(CCnnAppFrame::CDetectedPose);
        }
    }

    //length += (it->FaceID.size() + sizeof(uint32_t)) + sizeof(it->PoseH) + sizeof(it->PoseV)
        //+ sizeof(it->LANDMARKS_POINTS) + sizeof(it->LANDMARKS_POINTS * sizeof(it->Landmarks));
    std::shared_ptr<std::vector<CRecognizedFace>> tmpFaces = nullptr;
    length += sizeof(uint32_t);
    if (mDetectedFaces != nullptr)
    {
        tmpFaces = mDetectedFaces;
        for (auto it = tmpFaces->begin(); it != tmpFaces->end(); ++it)
        {
            length += it->FaceID.size() + sizeof(uint32_t);
            length += sizeof(CCnnAppFrame::CRecognizedFace) - 2*sizeof(CCnnAppFrame::EFacePose);
            length += sizeof(CCnnAppFrame::CRecognizedFace) + 2*sizeof(uint32_t);
        }
    }

    std::shared_ptr<std::vector<CDetectedHand>> tmpHands = nullptr;
    length += sizeof(uint32_t);
    if (mDetectedHands != nullptr)
    {
        tmpHands = mDetectedHands;
        for (auto it = tmpHands->begin(); it != tmpHands->end(); ++it)
        {
            length += sizeof(CCnnAppFrame::CDetectedHand) - sizeof(CCnnAppFrame::EHandSide) - sizeof(CCnnAppFrame::EHandGesture);
            length += sizeof(CCnnAppFrame::CDetectedHand) + 2*sizeof(uint32_t);
        }
    }

    length += sizeof(uint32_t);
    if (mClassificationData != nullptr)
    {
        length += sizeof(CCnnAppFrame::CClassificationData);
    }

    length += sizeof(uint32_t);
    if (mSegmentationData != nullptr)
    {
        length += sizeof(CImageFrame);
    }

    oBuffer.resize(length); // need to start copying only after size if final.
    place = COPY_TO_PLACE(mOutputType, &oBuffer[pos]);
    place = COPY_TO_PLACE(mEnrollmentStatus, place);

    if (tmpObjects != nullptr)
    {
        uint32_t numOfObjects(uint32_t(tmpObjects->size()));
        place = COPY_TO_PLACE(numOfObjects, place);
        for (std::vector<CCnnAppFrame::CDetectedObject>::iterator it = tmpObjects->begin(); it != tmpObjects->end(); ++it)
        {
            uint32_t strLen(uint32_t(it->ClassID.size()));
            place = COPY_TO_PLACE(strLen, place);
            InuCommon::COsUtilities::memcpy(place, strLen, &it->ClassID[0], strLen);
            place += strLen;
            place = COPY_TO_PLACE(it->Confidence, place);
            place = COPY_TO_PLACE(it->ClosedRectTopLeft, place);
            place = COPY_TO_PLACE(it->ClosedRectSize, place);
        }
    }
    else
    { // No objects data.
        uint32_t numOfObjects(0);
        place = COPY_TO_PLACE(numOfObjects, place);
    }


    if (tmpPoses != nullptr)
    {
        uint32_t numOfPoses(uint32_t(tmpPoses->size()));
        place = COPY_TO_PLACE(numOfPoses, place);
        for (std::vector<CCnnAppFrame::CDetectedPose>::iterator it = tmpPoses->begin(); it != tmpPoses->end(); ++it)
        {
            uint32_t strLen(uint32_t(it->ClassID.size()));
            place = COPY_TO_PLACE(strLen, place);
            InuCommon::COsUtilities::memcpy(place, strLen, &it->ClassID[0], strLen);
            place += strLen;
            place = COPY_TO_PLACE(it->Confidence, place);
            place = COPY_TO_PLACE(it->ClosedRectTopLeft, place);
            place = COPY_TO_PLACE(it->ClosedRectSize, place);
            //place = COPY_TO_PLACE(it->KP_NUM_MAX_P, place);
            place = COPY_TO_PLACE(it->NumberOfKeyPoints, place);
            place = COPY_TO_PLACE(it->KeyPoints, place);
        }
    }
    else
    { // No Poses data.
        uint32_t numOfPoses(0);
        place = COPY_TO_PLACE(numOfPoses, place);
    }


    if (tmpFaces != nullptr)
    {
        uint32_t numOfFaces(uint32_t(tmpFaces->size()));
        place = COPY_TO_PLACE(numOfFaces, place);
        for (std::vector<CCnnAppFrame::CRecognizedFace>::iterator it = tmpFaces->begin(); it != tmpFaces->end(); ++it)
        {
            uint32_t strLen(uint32_t(it->FaceID.size()));
            place = COPY_TO_PLACE(strLen, place);
            InuCommon::COsUtilities::memcpy(place, strLen, &it->FaceID[0], strLen);
            place += strLen;
            place = COPY_TO_PLACE(it->Confidence, place);
            place = COPY_TO_PLACE(it->ClosedRectTopLeft, place);
            place = COPY_TO_PLACE(it->ClosedRectSize, place);
            for (int i = 0 ; i < it->LANDMARKS_POINTS; i++)
            {
                place = COPY_TO_PLACE(it->Landmarks[i].X(), place);
                place = COPY_TO_PLACE(it->Landmarks[i].Y(), place);
            }
            place = COPY_TO_PLACE(it->PoseH, place);
            place = COPY_TO_PLACE(it->PoseV, place);
        }
    }
    else
    { // No objects or face data.
        uint32_t numOfFaces(0);
        place = COPY_TO_PLACE(numOfFaces, place);
    }

    if (tmpHands != nullptr)
    {
        uint32_t numOfHands(uint32_t(tmpHands->size()));
        place = COPY_TO_PLACE(numOfHands, place);
        for (std::vector<CCnnAppFrame::CDetectedHand>::iterator it = tmpHands->begin(); it != tmpHands->end(); ++it)
        {
            place = COPY_TO_PLACE(it->Gesture, place);
            place = COPY_TO_PLACE(it->Side, place);
            for (int i = 0; i < it->HAND_LANDMARKS_POINTS; i++)
            {
                place = COPY_TO_PLACE(it->HandPoints[i].X(), place);
                place = COPY_TO_PLACE(it->HandPoints[i].Y(), place);
            }
        }
    }
    else
    { // No objects or face data.
        uint32_t numOfHands(0);
        place = COPY_TO_PLACE(numOfHands, place);
    }

    uint32_t hasClassification(0);
    if (mClassificationData != nullptr)
    {
        hasClassification = 1;
        place = COPY_TO_PLACE(hasClassification, place);
        uint32_t strLen(uint32_t(mClassificationData->ClassID.size()));
        place = COPY_TO_PLACE(strLen, place);
        InuCommon::COsUtilities::memcpy(place, strLen, &mClassificationData->ClassID[0], strLen);
        place += strLen;
        place = COPY_TO_PLACE(mClassificationData->Confidence, place);
    }
    else
    {
        place = COPY_TO_PLACE(hasClassification, place);
    }
    uint32_t hasSegmentation(0);
    if (mSegmentationData != nullptr)
    {
        hasSegmentation = 1;
        place = COPY_TO_PLACE(hasSegmentation, place);
        unsigned int tmp = mSegmentationData->Width();
        place = COPY_TO_PLACE(tmp, place);
        tmp = mSegmentationData->Height();
        place = COPY_TO_PLACE(tmp, place);
        tmp = mSegmentationData->Format();
        place = COPY_TO_PLACE(tmp, place);
    }
    else
    {
        place = COPY_TO_PLACE(hasSegmentation, place);
    }
    unsigned int tmp = GetWidth();
    place = COPY_TO_PLACE(tmp, place);
    tmp = GetHeight();
    place = COPY_TO_PLACE(tmp, place);

}

size_t CCnnAppFrameImp::Deserialize(const std::vector<InuDev::byte>& iBuffer, CSerializationParams& iSerializationParams)
{
    bool result = true;

    size_t pos = CBaseGeneralFrameImp::Deserialize(iBuffer, iSerializationParams);
    if (pos == 0 || !GetFrame().Valid)
    {
        return pos;
    }

    Clear();
    //uint32_t outputType(0);
    result = result && CopyFromBuffer(iBuffer, pos, sizeof(mOutputType), &mOutputType);
    result = result && CopyFromBuffer(iBuffer, pos, sizeof(mEnrollmentStatus), &mEnrollmentStatus);

    uint32_t numOfObjects(0);
    result = result && CopyFromBuffer(iBuffer, pos, sizeof(numOfObjects), &numOfObjects);
    if (numOfObjects > 0)
    {
        mDetectedObjects = std::make_shared<std::vector<CDetectedObject>>();
    }

    for (size_t i = 0; i < numOfObjects; i++)
    {
        CDetectedObject obj;
        uint32_t strLen(0);
        result = result && CopyFromBuffer(iBuffer, pos, sizeof(strLen), &strLen);
        obj.ClassID.resize(strLen);
        result = result && CopyFromBuffer(iBuffer, pos, strLen, &(obj.ClassID[0]));

        result = result && CopyFromBuffer(iBuffer, pos, sizeof(obj.Confidence), &obj.Confidence);
        result = result && CopyFromBuffer(iBuffer, pos, sizeof(obj.ClosedRectTopLeft), &obj.ClosedRectTopLeft);
        result = result && CopyFromBuffer(iBuffer, pos, sizeof(obj.ClosedRectSize), &obj.ClosedRectSize);

        mDetectedObjects->push_back(obj);
    }


    uint32_t numOfPoses(0);
    result = result && CopyFromBuffer(iBuffer, pos, sizeof(numOfPoses), &numOfPoses);
    if (numOfPoses > 0)
    {
        mDetectedPoses = std::make_shared<std::vector<CDetectedPose>>();
    }

    for (size_t i = 0; i < numOfPoses; i++)
    {
        CDetectedPose obj;
        uint32_t strLen(0);
        result = result && CopyFromBuffer(iBuffer, pos, sizeof(strLen), &strLen);
        obj.ClassID.resize(strLen);
        result = result && CopyFromBuffer(iBuffer, pos, strLen, &(obj.ClassID[0]));

        result = result && CopyFromBuffer(iBuffer, pos, sizeof(obj.Confidence), &obj.Confidence);
        result = result && CopyFromBuffer(iBuffer, pos, sizeof(obj.ClosedRectTopLeft), &obj.ClosedRectTopLeft);
        result = result && CopyFromBuffer(iBuffer, pos, sizeof(obj.ClosedRectSize), &obj.ClosedRectSize);
        //pos += sizeof(obj.KP_NUM_MAX_P);
        result = result && CopyFromBuffer(iBuffer, pos, sizeof(obj.NumberOfKeyPoints), &obj.NumberOfKeyPoints);
        result = result && CopyFromBuffer(iBuffer, pos, sizeof(obj.KeyPoints), &obj.KeyPoints);

        mDetectedPoses->push_back(obj);
    }


    uint32_t numOfFaces(0);
    result = result && CopyFromBuffer(iBuffer, pos, sizeof(numOfFaces), &numOfFaces);
    if (numOfFaces > 0)
    {
        mDetectedFaces = std::make_shared<std::vector<CRecognizedFace>>();
    }

    for (size_t i = 0; i < numOfFaces; i++)
    {
        CRecognizedFace obj;
        uint32_t strLen(0);
        result = result && CopyFromBuffer(iBuffer, pos, sizeof(strLen), &strLen);
        obj.FaceID.resize(strLen);
        result = result && CopyFromBuffer(iBuffer, pos, strLen, &(obj.FaceID[0]));
        result = result && CopyFromBuffer(iBuffer, pos, sizeof(obj.Confidence), &obj.Confidence);
        result = result && CopyFromBuffer(iBuffer, pos, sizeof(obj.ClosedRectTopLeft), &obj.ClosedRectTopLeft);
        result = result && CopyFromBuffer(iBuffer, pos, sizeof(obj.ClosedRectSize), &obj.ClosedRectSize);
        for (int i = 0 ; i < obj.LANDMARKS_POINTS ; i++)
        {
            result = result && CopyFromBuffer(iBuffer, pos, sizeof(obj.Landmarks[i].X()), &obj.Landmarks[i].X());
            result = result && CopyFromBuffer(iBuffer, pos, sizeof(obj.Landmarks[i].Y()), &obj.Landmarks[i].Y());
        }
        result = result && CopyFromBuffer(iBuffer, pos, sizeof(uint32_t), &obj.PoseH);
        result = result && CopyFromBuffer(iBuffer, pos, sizeof(uint32_t), &obj.PoseV);

        mDetectedFaces->push_back(obj);
    }

    uint32_t numOfHands(0);
    result = result && CopyFromBuffer(iBuffer, pos, sizeof(numOfHands), &numOfHands);
    if (numOfHands > 0)
    {
        mDetectedHands = std::make_shared<std::vector<CDetectedHand>>();
    }

    for (size_t i = 0; i < numOfHands; i++)
    {
        CDetectedHand obj;
        result = result && CopyFromBuffer(iBuffer, pos, sizeof(uint32_t), &obj.Gesture);
        result = result && CopyFromBuffer(iBuffer, pos, sizeof(uint32_t), &obj.Side);
        for (int i = 0; i < obj.HAND_LANDMARKS_POINTS; i++)
        {
            result = result && CopyFromBuffer(iBuffer, pos, sizeof(obj.HandPoints[i].X()), &obj.HandPoints[i].X());
            result = result && CopyFromBuffer(iBuffer, pos, sizeof(obj.HandPoints[i].Y()), &obj.HandPoints[i].Y());
        }

        mDetectedHands->push_back(obj);
    }

    uint32_t hasClassification(0);
    result = result && CopyFromBuffer(iBuffer, pos, sizeof(hasClassification), &hasClassification);
    if (hasClassification)
    {
        if (hasClassification)
        {
            mClassificationData = std::make_shared<CClassificationData>();
        }
        uint32_t strLen(0);
        result = result && CopyFromBuffer(iBuffer, pos, sizeof(strLen), &strLen);
        mClassificationData->ClassID.resize(strLen);
        result = result && CopyFromBuffer(iBuffer, pos, strLen, &(mClassificationData->ClassID[0]));
        result = result && CopyFromBuffer(iBuffer, pos, sizeof(mClassificationData->Confidence), &mClassificationData->Confidence);
    }

    uint32_t hasSegmentation(0);
    result = result && CopyFromBuffer(iBuffer, pos, sizeof(hasSegmentation), &hasSegmentation);
    if (hasSegmentation)
    {
        unsigned int width(0);
        result = result && CopyFromBuffer(iBuffer, pos, sizeof(width), &width);
        unsigned int height(0);
        result = result && CopyFromBuffer(iBuffer, pos, sizeof(height), &height);
        unsigned int format(0);
        result = result && CopyFromBuffer(iBuffer, pos, sizeof(format), &format);
        std::shared_ptr<CImageFrame> temp = std::make_shared<CImageFrame>(this->GetData(),
            height,
            width,
            height,
            width,
            0, 0, format, true);
		
        mSegmentationData = temp;

    }

    result = result && CopyFromBuffer(iBuffer, pos, sizeof(mWidth), &mWidth);
    result = result && CopyFromBuffer(iBuffer, pos, sizeof(mHeight), &mHeight);

    if (result == false)
    {
        GetFrame().Valid = false;
        pos = 0;
    }

    return pos;
}


void CCnnAppFrameImp::Clear()
{
    switch (mOutputType)
    {
    case CCnnAppFrame::eFaceRecognition:
    {
        if (mDetectedFaces != nullptr)
        {
            mDetectedFaces->clear();
        }
    }
    break;
    case CCnnAppFrame::eObjectDetection:
    case CCnnAppFrame::eObjectDetectionYoloV3:
    case CCnnAppFrame::eObjectDetectionYoloV7:
    {
        if (mDetectedObjects != nullptr)
        {
            mDetectedObjects->clear();
        }
    }
    case CCnnAppFrame::eClassification:
    {
        if (mClassificationData != nullptr)
        {
            mClassificationData->ClassID = std::string();
            mClassificationData->Confidence = 0;
        }
    }
    case CCnnAppFrame::EOutputType::eSegmentation:
    {
    }
    break;
    case CCnnAppFrame::EOutputType::eYolact:
    {
        if (mDetectedObjects != nullptr)
        {
            mDetectedObjects->clear();
        }
    }
    case CCnnAppFrame::EOutputType::ePoseDetection:
    {
        if (mDetectedPoses != nullptr)
        {
            mDetectedPoses->clear();
        }
    }
    case CCnnAppFrame::EOutputType::eHandDetection:
    {
        if (mDetectedHands != nullptr)
        {
            mDetectedHands->clear();
        }
    }
    break;
    default:
        break;
    }
}


CCnnAppStreamImp::~CCnnAppStreamImp()
{
    Stop();
    Terminate();
}

CCnnAppStreamImp::CCnnAppStreamImp(std::weak_ptr<CInuSensorImp> iSensor, CIpcMessage::ChannelIDType iChannelID)
    : CBaseStreamImp(iSensor, iChannelID)
{
    mEventBufferSize = CStreamsConfigParams::GetTheInstance().mFeaturesTracking.mMemoryPoolSize;
}

CInuError CCnnAppStreamImp::Init()
{
    CInuError ret = eStatusOK;
    ret = BaseInit();
    return ret;
}

CInuError CCnnAppStreamImp::Init(CCnnAppFrame::EOutputType iType)
{
    CInuError ret = eStatusOK;
    mChannelID.OutputType = iType;
    ret = BaseInit();
    return ret;
}
CInuError CCnnAppStreamImp::Terminate()
{
    CInuError ret = eStatusOK;
    ret = BaseTerminate();
    return ret;
}


CInuError CCnnAppStreamImp::Start()
{
    CInuError ret = eStatusOK;
    ret = BaseStart();
    return ret;
}

CInuError CCnnAppStreamImp::Start(std::string iNetworkPath, std::string iNetworkFunctionName)
{
    CInuError ret = eStatusOK;

    std::vector<unsigned char> bytes;
    SerializeParams(bytes, iNetworkPath, iNetworkFunctionName);

    shared_ptr<vector<unsigned char>> data(new vector<unsigned char>(bytes));

    ret = BaseStart(data);
    return ret;
}

                     
CInuError CCnnAppStreamImp::DeserializeParams(std::string& iFirstParam, std::string& iSecondParam, const std::vector<InuDev::byte>& iBuffer)
{
    size_t pos(0);
    uint32_t versionNumber(0);
    if (iBuffer.empty())
    {
        return eOK;
    }

    bool result = CopyFromBuffer(iBuffer, pos, sizeof(versionNumber), &versionNumber);
    uint32_t strLen(0);
    result = result && CopyFromBuffer(iBuffer, pos, sizeof(strLen), &strLen);
    iFirstParam.resize(strLen);
    result = result && CopyFromBuffer(iBuffer, pos, strLen, &(iFirstParam[0]));
    result = result && CopyFromBuffer(iBuffer, pos, sizeof(strLen), &strLen);
    iSecondParam.resize(strLen);
    result = result && CopyFromBuffer(iBuffer, pos, strLen, &(iSecondParam[0]));
    return result ? eStatusOK : eSerializationException;
}

                            
CInuError CCnnAppStreamImp::SerializeParams(std::vector<InuDev::byte>& oBuffer, const std::string& oFirstParam, const std::string& oSecondParam)
{
    size_t pos = oBuffer.size();
    size_t length(pos +
        (2 * sizeof(uint32_t)) + // version number
        sizeof(uint32_t) + oFirstParam.size() + // Network ID
        sizeof(uint32_t) + oSecondParam.size()); // Network Node Name
    oBuffer.resize(length);
    char* place = COPY_TO_PLACE(CIpcMessage::CURRENT_VERSION_NUMBER, &oBuffer[pos]);
    uint32_t strLen(uint32_t(oFirstParam.size()));
    place = COPY_TO_PLACE(strLen, place);
    InuCommon::COsUtilities::memcpy(place, strLen, &oFirstParam[0], strLen);
    place += strLen;
    strLen = uint32_t(oSecondParam.size());
    place = COPY_TO_PLACE(strLen, place);
    InuCommon::COsUtilities::memcpy(place, strLen, &oSecondParam[0], strLen);
    place += strLen;
    return eStatusOK;
}


CInuError CCnnAppStreamImp::Register(CallbackFunction iCallback, unsigned int iTimeout)
{
    return SetCallbackAndStartAquisition(iCallback, iTimeout);
}

CInuError CCnnAppStreamImp::Stop()
{
    CInuError ret = eStatusOK;
    ret = BaseStop();
    return ret;
}

CInuError CCnnAppStreamImp::GetFrame(std::shared_ptr<const CCnnAppFrame>& iCnnAppFrame, unsigned int iTimeout)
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

        CCnnAppFrameImp* temp = new CCnnAppFrameImp;
        temp->Deserialize(*data, params);
        iCnnAppFrame = std::shared_ptr<CCnnAppFrame>(temp, CBaseFrameImp::CBaseFramedeleter(shared_from_this()));
    }
    return ret;
}

CInuError CCnnAppStreamImp::GetSegmentationLabels(std::map<uint32_t, std::string>& oSegmentationLabels)
{
    CInuError ret = eStatusOK;

    std::vector<unsigned char> bytes;

    shared_ptr<vector<unsigned char>> data(new vector<unsigned char>(bytes));
    ret = InvokeServer(GetServiceType(), CIpcMessage::eGetSegmentationLabels, LONG_TIMEOUT, data);
    if (ret == eOK)
    {
        CCnnAppStreamImp::DeserializeSegmentationLabels(oSegmentationLabels, *data.get());
    }

    return ret;
}

CInuError CCnnAppStreamImp::EnrollPerson(const std::string& iName)
{
    CInuError ret = eStatusOK;

    std::vector<unsigned char> bytes;

    shared_ptr<vector<unsigned char>> data(new vector<unsigned char>(bytes));

    CCnnAppStreamImp::SerializeParams(*data.get(), iName, "");

    ret = InvokeServer(GetServiceType(), CIpcMessage::eEnrollFace, LONG_TIMEOUT, data);

    return ret;
}

CInuError CCnnAppStreamImp::DeletePerson(const std::string& iName)
{
    CInuError ret = eStatusOK;

    std::vector<unsigned char> bytes;
    shared_ptr<vector<unsigned char>> data(new vector<unsigned char>(bytes));
    CCnnAppStreamImp::SerializeParams(*data.get(), iName, "");
    ret = InvokeServer(CIpcMessage::eSensor, CIpcMessage::eDeleteFace, LONG_TIMEOUT, data);
	
    return ret;
}

CInuError CCnnAppStreamImp::GetListOfFaces(std::vector<std::string>& oNames)
{
    CInuError ret = eStatusOK;

    std::vector<unsigned char> bytes;
    shared_ptr<vector<unsigned char>> data(new vector<unsigned char>(bytes));
    ret = InvokeServer(CIpcMessage::eSensor, CIpcMessage::eGetListOfFaces, LONG_TIMEOUT, data);
    if (ret == eOK)
    {
        CCnnAppStreamImp::DeserializeFacesVector(oNames, *data.get());
    }
    return ret;
}

CInuError CCnnAppStreamImp::GetImageChannel(uint32_t& oChannelID)
{
    if (mState != eStarted)
    {
        return eStreamWrongState;
    }
    CInuError ret = eStatusOK;

    std::vector<unsigned char> bytes;
    shared_ptr<vector<unsigned char>> data(new vector<unsigned char>(bytes));
    ret = InvokeServer(GetServiceType(), CIpcMessage::eGetImageChannel, LONG_TIMEOUT, data);
    if (ret == eOK)
    {
        CCnnAppStreamImp::DeserializeGetImageChannel(oChannelID, *data.get());
    }
    return ret;
}

CInuError CCnnAppStreamImp::DeserializeSegmentationLabels(std::map<uint32_t, std::string>& iSegmentationLabels, const std::vector<InuDev::byte>& iBuffer)
{
    bool result;
    size_t pos(0);

    size_t mapSize(0);
    result = CopyFromBuffer(iBuffer, pos, sizeof(mapSize), &mapSize);

    uint32_t tempID(0);
    std::string tempLabel;
    uint32_t strLen(0);
    for (uint32_t i = 0; i < mapSize; i++)
    {
        result = result && CopyFromBuffer(iBuffer, pos, sizeof(uint32_t), &tempID); // get label ID
        result = result && CopyFromBuffer(iBuffer, pos, sizeof(strLen), &strLen); // get string length
        tempLabel.resize(strLen);
        result = result && CopyFromBuffer(iBuffer, pos, strLen, &(tempLabel[0])); // get label string
        iSegmentationLabels.insert(std::make_pair(tempID, tempLabel));
    }

    return result ? eStatusOK : eSerializationException;
}
CInuError CCnnAppStreamImp::SerializeSegmentationLabels(std::vector<InuDev::byte>& oBuffer, const std::map<uint32_t, std::string>& oSegmentationLabels)
{

    size_t pos = oBuffer.size();
    size_t mapSize = oSegmentationLabels.size();
    size_t allStringsSize = 0;
    for (auto& elem : oSegmentationLabels)
    {
        allStringsSize += elem.second.length();
    }

    size_t length(pos +
        sizeof(uint32_t) + // map num of elements
        sizeof(oSegmentationLabels) + // actual size of map
        (mapSize * sizeof(uint32_t)) + // number of ints(ID)
        (mapSize * sizeof(uint32_t)) + // number of strings
        allStringsSize); // overall string size accumulated

    oBuffer.resize(length);
    char* place = COPY_TO_PLACE(mapSize, &oBuffer[pos]);

    for (auto& elem : oSegmentationLabels) // Copy map - ID and string label
    {
        uint32_t segID = elem.first;
        place = COPY_TO_PLACE(segID, place);
        std::string segLabel = elem.second;
        uint32_t strLen(uint32_t(segLabel.size()));
        place = COPY_TO_PLACE(strLen, place);
        InuCommon::COsUtilities::memcpy(place, strLen, &elem.second[0], strLen);
        place += strLen;
    }

    return eStatusOK;
}

CInuError CCnnAppStreamImp::DeserializeFacesVector(std::vector<std::string>& oFacesVector, const std::vector<InuDev::byte>& iBuffer)
{
    bool result;
    size_t pos(0);

    size_t vecSize(0);
    result = CopyFromBuffer(iBuffer, pos, sizeof(vecSize), &vecSize);

    std::string tempLabel;
    uint32_t strLen(0);
    for (uint32_t i = 0; i < vecSize; i++)
    {
        result = result && CopyFromBuffer(iBuffer, pos, sizeof(strLen), &strLen); // get string length
        tempLabel.resize(strLen);
        result = result && CopyFromBuffer(iBuffer, pos, strLen, &(tempLabel[0])); // get label string
        oFacesVector.push_back(tempLabel);
    }

    return result ? eStatusOK : eSerializationException;
}
CInuError CCnnAppStreamImp::SerializeFacesVector(std::vector<InuDev::byte>& oBuffer, const std::vector<std::string>& oFacesVector)
{
    size_t pos = oBuffer.size();
    size_t vecSize = oFacesVector.size();
    size_t allStringsSize = 0;
    for (auto& elem : oFacesVector)
    {
        allStringsSize += elem.length();
    }

    size_t length(pos +
        sizeof(uint32_t) + // map num of elements
        sizeof(oFacesVector) + // actual size of map
        (vecSize * sizeof(uint32_t)) + // number of strings
        allStringsSize); // overall string size accumulated

    oBuffer.resize(length);
    char* place = COPY_TO_PLACE(vecSize, &oBuffer[pos]);

    for (auto& elem : oFacesVector) // Copy map - ID and string label
    {
        std::string segLabel = elem;
        uint32_t strLen(uint32_t(segLabel.size()));
        place = COPY_TO_PLACE(strLen, place);
        InuCommon::COsUtilities::memcpy(place, strLen, &elem[0], strLen);
        place += strLen;
    }

    return eStatusOK;
}
CInuError CCnnAppStreamImp::DeserializeGetImageChannel(uint32_t& oChannelID, const std::vector<InuDev::byte>& iBuffer)
{
    bool result;
    uint32_t tempID(0);
    size_t pos(0);

    result = CopyFromBuffer(iBuffer, pos, sizeof(uint32_t), &tempID);
    oChannelID = tempID;

    return result ? eStatusOK : eSerializationException;
}

CInuError CCnnAppStreamImp::SerializeGetImageChannel(std::vector<InuDev::byte>& oBuffer, const uint32_t& oChannelID)
{
    size_t pos = oBuffer.size();

    size_t length(pos +
        sizeof(uint32_t));

    oBuffer.resize(length);
    COPY_TO_PLACE(oChannelID, &oBuffer[pos]);

    return eStatusOK;
}

CInuError CCnnAppStreamImp::GetFrame(std::shared_ptr<const CBaseFrame>& oFrame, unsigned int iTimeout /*= CBaseStream::FPS_BASED_TIMEOUT*/)
{
    std::shared_ptr<const CCnnAppFrame> frame;
    CInuError res = GetFrame(frame, iTimeout);
    {
        oFrame = frame;
    }
    return res;
}

CInuError CCnnAppStreamImp::Register(CBaseStream::CallbackFunction iCallback, unsigned int iTimeout /*= CBaseStream::FPS_BASED_TIMEOUT*/)
{
    return SetCallbackAndStartAquisition(iCallback, iTimeout);
}

