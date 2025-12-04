#include "CnnAppFrame.h"
#include "OSUtilities.h"
#include <cstring>


InuDev::CCnnAppFrame::CCnnAppFrame()
    : CGeneralFrame()
    , mOutputType(eObjectDetection)
	, mDetectedObjects(nullptr)
    , mDetectedPoses(nullptr)
	, mDetectedFaces(nullptr)
    , mDetectedHands(nullptr)
	, mClassificationData(nullptr)
	, mSegmentationData(nullptr)
	, mEnrollmentStatus(0)
{
}

std::shared_ptr<InuDev::CImageFrame> InuDev::CCnnAppFrame::GetSegmentationData() const
{
    return mSegmentationData;
}

std::shared_ptr<std::vector<InuDev::CCnnAppFrame::CRecognizedFace>> InuDev::CCnnAppFrame::GetFaceData() const
{
    return mDetectedFaces;
}

std::shared_ptr<std::vector<InuDev::CCnnAppFrame::CDetectedObject>> InuDev::CCnnAppFrame::GetObjectData() const
{
    return mDetectedObjects;
}

std::shared_ptr<std::vector<InuDev::CCnnAppFrame::CDetectedPose>> InuDev::CCnnAppFrame::GetPoseData() const
{
    return mDetectedPoses;
}

std::shared_ptr<InuDev::CCnnAppFrame::CClassificationData> InuDev::CCnnAppFrame::GetClassificationData() const
{
    return mClassificationData;
}

std::shared_ptr<std::vector<InuDev::CCnnAppFrame::CDetectedHand>> InuDev::CCnnAppFrame::GetHandsData() const
{
    return mDetectedHands;
}

InuDev::CCnnAppFrame::EOutputType InuDev::CCnnAppFrame::GetOutputType() const
{
    return mOutputType;
}

InuDev::CInuError InuDev::CCnnAppFrame::GetEnrollmentStatus() const
{
    return mEnrollmentStatus;
}
