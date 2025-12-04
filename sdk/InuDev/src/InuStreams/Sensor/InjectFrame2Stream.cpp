#include "InjectFrame2Stream.h"

#include "TiffFile.h"
#include "InuError.h"
#include "Logger.h"
#include "IAFExceptions.h"
#include "General/StreamsConfigParams.h"

using namespace InuDev;
using namespace std;

void CInjectFrame2Stream::Add(
    std::shared_ptr<CDepthStream> iDepthStream
    )
{
    if (mInjectionEnable)
    {
        mDepthStream = iDepthStream;
    }
}

void CInjectFrame2Stream::Add(
    std::shared_ptr<CFeaturesTrackingStream> iFeaturesTrackingStream
)
{
    if (mInjectionEnable)
    {
        mFeaturesTrackingStream = iFeaturesTrackingStream;
    }
}

void CInjectFrame2Stream::Add(
    std::shared_ptr<CImageStream> iTrackingStream
)
{
    if (mInjectionEnable)
    {
        mTrackingStream = iTrackingStream;
    }
}

void CInjectFrame2Stream::Add(
    std::shared_ptr<CStereoImageStream> iStereoImageStream
)
{
    if (mInjectionEnable)
    {
        mStereoImageStream = iStereoImageStream;
    }
}

void CInjectFrame2Stream::Add(
    std::shared_ptr<CInjectionStream> iInjectionStream
    )
{
    if (mInjectionEnable)
    {
        mInjectionStream = iInjectionStream;
    }
}

void CInjectFrame2Stream::Add(
    std::shared_ptr<CSlamStream> iSlamStream
)
{
    if (mInjectionEnable)
    {
        mSlamStream = iSlamStream;
    }
}

void CInjectFrame2Stream::DepthCallBack(
    std::shared_ptr<CDepthStream> iStream,
    std::shared_ptr<const CImageFrame> iFrame,
    CInuError iError
)
{
    if (iError == eOK)
    {
        std::lock_guard<std::mutex> L{ mFrameMtx };
        mDepthImage = iFrame;
        //{
        //    ostringstream			tmpFileName;
        //    std::string fileFormatPrefix = ((iFrame->Format() == (unsigned int)eDisparity) ?
        //        "Disparity_s_out" :
        //        "Depth_s_out");
        //    tmpFileName << "C:\\tmp" << InuCommon::COsUtilities::PATH_SEPARATOR << fileFormatPrefix;
        //    InuCommon::CTiffFile::CMetaData metaData;
        //    InuCommon::CTiffFile::Write(tmpFileName.str(), iFrame->GetData(), iFrame->Width(), iFrame->Height(), InuCommon::CTiffFile::ETiffFormat(iFrame->Format()), metaData, iFrame->FrameIndex);
        //}
        mFrameCV.notify_one();
        LOG_INFO_STREAMS(std::string("CInjectFrame2Stream::DepthCallBack Frame # ") + std::to_string(mDepthImage->FrameIndex));
    }
}

void CInjectFrame2Stream::StereoCallBack(
    std::shared_ptr<CStereoImageStream> iStream,
    std::shared_ptr<const CStereoImageFrame> iFrame,
    CInuError iError
)
{
    if (iError == eOK)
    {
        std::lock_guard<std::mutex> L{ mFrameMtx };
        mStereoImageFrame = iFrame;
        mFrameCV.notify_one();
        LOG_INFO_STREAMS(std::string("CInjectFrame2Stream::StereoCallBack Frame # ") + std::to_string(mStereoImageFrame->FrameIndex));
    }
}

void CInjectFrame2Stream::FeaturesTrackingCallBack(
    std::shared_ptr<CFeaturesTrackingStream> iStream,
    std::shared_ptr<const CFeaturesTrackingFrame> iFrame,
    CInuError iError
)
{
    if (iError == eOK)
    {
        std::lock_guard<std::mutex> L{ mFrameMtx };
        mFeaturesTrackingFrame = iFrame;
        mFrameCV.notify_one();
        LOG_INFO_STREAMS(std::string("CInjectFrame2Stream::FeaturesTrackingCallBack Frame # ") + std::to_string(mFeaturesTrackingFrame->FrameIndex));
    }
}

void CInjectFrame2Stream::TrackingCallBack(
    std::shared_ptr<CImageStream> iStream,
    std::shared_ptr<const CImageFrame> iFrame,
    CInuError iError
)
{
    if (iError == eOK)
    {
        std::lock_guard<std::mutex> L{ mFrameMtx };
        mTrackingFrame = iFrame;
        mFrameCV.notify_one();
        LOG_INFO_STREAMS(std::string("CInjectFrame2Stream::TrackingCallBack Frame # ") + std::to_string(mTrackingFrame->FrameIndex));
    }
}

void CInjectFrame2Stream::SlamCallBack(
    std::shared_ptr<CSlamStream> iStream,
    std::shared_ptr<const CSlamFrame> iFrame,
    CInuError iError
)
{
    if (iError == eOK)
    {
        std::lock_guard<std::mutex> L{ mFrameMtx };
        mSlamFrame = iFrame;
        mFrameCV.notify_one();
        LOG_INFO_STREAMS(std::string("CInjectFrame2Stream::SlamCallBack Frame # ") + std::to_string(mSlamFrame->FrameIndex));
    }
}

CInuError CInjectFrame2Stream::InjectFrame(
    const std::string& iFramePath,
    uint32_t& oFrameIndex
)
{
    if (!mInjectionStream)
    {
        RETURN_EXCEPT_STREAMS_ARGS(eFileOpenError, "CInjectFrame2Stream::InjectFrame failed - invalid InjectionStream");
    }

    struct InjectionData
    {
        std::shared_ptr<unsigned char> pBuffer;
        unsigned int Width = 0;
        unsigned int Height = 0;
        unsigned int BytesPerPixel = 0;
    } injectionData;

    InuCommon::CTiffFile::ETiffFormat format;
    InuCommon::CTiffFile::CMetaData MetaData;
    InuCommon::CTiffFile::EError err = InuCommon::CTiffFile::ReadHeader(
        iFramePath,
        injectionData.Width,
        injectionData.Height,
        injectionData.BytesPerPixel,
        format,
        MetaData);
    if (err != InuCommon::CTiffFile::eOK ||
        !injectionData.Width ||
        !injectionData.Height ||
        !injectionData.BytesPerPixel)
    {
        RETURN_EXCEPT_STREAMS_ARGS(eFileOpenError, "CInjectFrame2Stream::InjectFrame failed in err(%d) ReadHeader(%s, %d, %d, %d)",
            err, iFramePath.c_str(), injectionData.Width, injectionData.Height, injectionData.BytesPerPixel);
    }

    unsigned char* buffer = nullptr;
    err = InuCommon::CTiffFile::ReadData(
        iFramePath,
        buffer,
        injectionData.Width,
        injectionData.Height,
        injectionData.BytesPerPixel);
    injectionData.pBuffer.reset(buffer);
    if (err != InuCommon::CTiffFile::eOK)
    {
        RETURN_EXCEPT_STREAMS_ARGS(eFileOpenError, "CInjectFrame2Stream::InjectFrame failed in err(%d) ReadData(%s, %d, %d, %d, %d)",
            err, iFramePath.c_str(), buffer != nullptr, injectionData.Width, injectionData.Height, injectionData.BytesPerPixel);
    }

    const uint32_t nBufferSize = injectionData.Width * injectionData.Height * injectionData.BytesPerPixel;
    std::shared_ptr<CImageFrame>  frame;
    CInuError ret = mInjectionStream->AllocateFrame(frame);
    if (ret != eOK)
    {
        return ret;
    }
    frame->SetWidth(injectionData.Width);
    frame->SetHeight(injectionData.Height);
    frame->SetCroppedImageWidth(injectionData.Width);//Image With
    frame->SetCroppedImageHeight(injectionData.Height);
    frame->SetCroppedImageTopLeftW(0);//StartX
    frame->SetCroppedImageTopLeftH(0);//StartY
    frame->SetBufferSize(nBufferSize);
    std::copy(injectionData.pBuffer.get(), injectionData.pBuffer.get() + nBufferSize, frame->GetData());

    ret = mInjectionStream->InjectAllocatedFrame(frame);
    if (ret != eOK)
    {
        return ret;
    }
    oFrameIndex = frame->FrameIndex;

    return ret;
}

CInuError CInjectFrame2Stream::InjectFrame(
    std::shared_ptr<const CImageFrame> iFrame,
    uint32_t& oFrameIndex
)
{
    std::shared_ptr<CImageFrame>  frame;
    CInuError ret = mInjectionStream->AllocateFrame(frame);
    if (ret != eOK)
    {
        return ret;
    }

    frame->SetWidth(iFrame->Width());
    frame->SetHeight(iFrame->Height());
    frame->SetCroppedImageWidth(iFrame->Width());//Image With
    frame->SetCroppedImageHeight(iFrame->Height());
    frame->SetCroppedImageTopLeftW(0);//StartX
    frame->SetCroppedImageTopLeftH(0);//StartY
    const uint32_t bufferSize = iFrame->Width() * iFrame->Height() * iFrame->BytesPerPixel();
    frame->SetBufferSize(bufferSize);
    std::copy(iFrame->GetData(), iFrame->GetData() + bufferSize, frame->GetData());

    ret = mInjectionStream->InjectAllocatedFrame(frame);
    if (ret != eOK)
    {
        return ret;
    }

    return ret;
}

CInuError CInjectFrame2Stream::InjectFrame(
    uint32_t iWidth,
    uint32_t iHeight,
    uint32_t iBytesPerPixel,
    const unsigned char* iData,
    uint32_t& oFrameIndex
)
{
    if (!iWidth || !iHeight || !iBytesPerPixel || !iData)
    {
        RETURN_EXCEPT_STREAMS_ARGS(eGeneralException, "CInjectFrame2Stream::InjectFrame failed - Invalid arduments Width(%d) Height(%d) BytesPerPixel(%d) Data(%d)",
            iWidth, iHeight, iBytesPerPixel, iData == nullptr);
    }

    std::shared_ptr<CImageFrame>  frame;
    CInuError ret = mInjectionStream->AllocateFrame(frame);
    if (ret != eOK)
    {
        return ret;
    }

    frame->SetWidth(iWidth);
    frame->SetHeight(iHeight);
    frame->SetCroppedImageWidth(iWidth);//Image With
    frame->SetCroppedImageHeight(iHeight);
    frame->SetCroppedImageTopLeftW(0);//StartX
    frame->SetCroppedImageTopLeftH(0);//StartY
    const uint32_t bufferSize = iWidth * iHeight * iBytesPerPixel;
    frame->SetBufferSize(bufferSize);
    std::copy(iData, iData + bufferSize, frame->GetData());

    ret = mInjectionStream->InjectAllocatedFrame(frame);
    if (ret != eOK)
    {
        return ret;
    }
    oFrameIndex = frame->FrameIndex;
    return ret;
}

CInuError  CInjectFrame2Stream::InjectFrame2Depth(
    const std::string& iFramePath,
    std::shared_ptr<const CImageFrame>& oFrame
)
{
    if (!mDepthStream || !mInjectionStream || !mInjectionEnable)
    {
        RETURN_EXCEPT_STREAMS_ARGS(eServiceNotInitaliazed,
            "CInjectFrame2Stream::InjectFrame2Depth() failed - Streams need to be initializing first Depth(%d) Injection(%d) InjectionEnabled(%d)",
            mDepthStream != nullptr, mInjectionStream != nullptr, mInjectionEnable);
    }

    CInuError ret(eOK);
    if (!mRegistered)
    {
        auto callBack = std::bind(&CInjectFrame2Stream::DepthCallBack, this, std::placeholders::_1, std::placeholders::_2, std::placeholders::_3);
        ret = mDepthStream->Register(callBack);
        if (ret != eOK)
        {
            return ret;
        }
        mRegistered = true;
        mInjectionType = EInjectType::eDepth;
    }
    else if (mInjectionType != EInjectType::eDepth)
    {
        RETURN_EXCEPT_STREAMS_ARGS(eGeneralException, "CInjectFrame2Stream::InjectFrame2Depth() Invalid InjectionType(%d)", int(mInjectionType));
    }

    uint32_t index(0);
    ret = InjectFrame(iFramePath, index);
    if (ret != eOK)
    {
        return ret;
    }

    std::unique_lock<std::mutex> lk(mFrameMtx);
    if (cv_status::timeout == mFrameCV.wait_for(lk, std::chrono::seconds(CStreamsConfigParams::GetTheInstance().mInjection.mTimeoutWaitForFrame)))
    {
        RETURN_EXCEPT_STREAMS_ARGS(eGeneralException, "CInjectFrame2Stream::InjectFrame2Depth() failed in wait_for(%d)",
            CStreamsConfigParams::GetTheInstance().mInjection.mTimeoutWaitForFrame);
    }

    if (!mDepthImage)
    {
        RETURN_EXCEPT_STREAMS_ARGS(eGeneralException, "CInjectFrame2Stream::InjectFrame2Depth() Empty Frame ");
    }

    if (mDepthImage->FrameIndex != index + 1)
    {
        RETURN_EXCEPT_STREAMS_ARGS(eInvalidFrame, "CInjectFrame2Stream::InjectFrame2Depth () failed - Missed frame %d  FrameIndex(%d) ",
            index, mDepthImage->FrameIndex);
    }
    oFrame = mDepthImage;
    mDepthImage = nullptr;

    return ret;
}

CInuError CInjectFrame2Stream::InjectFrame2Depth(
    uint32_t iWidth,
    uint32_t iHeight,
    uint32_t iBytesPerPixel,
    const unsigned char* iData,
    std::shared_ptr<const CImageFrame>& oFrame
)
{
    if (!mDepthStream || !mInjectionStream || !mInjectionEnable)
    {
        RETURN_EXCEPT_STREAMS_ARGS(eServiceNotInitaliazed,
            "CInjectFrame2Stream::InjectFrame2Depth() failed - Streams need to be initializing first Depth(%d) Injection(%d) InjectionEnabled(%d)",
            mDepthStream != nullptr, mInjectionStream != nullptr, mInjectionEnable);
    }

    CInuError ret(eOK);
    if (!mRegistered)
    {
        auto callBack = std::bind(&CInjectFrame2Stream::DepthCallBack, this, std::placeholders::_1, std::placeholders::_2, std::placeholders::_3);
        ret = mDepthStream->Register(callBack);
        if (ret != eOK)
        {
            return ret;
        }
        mRegistered = true;
        mInjectionType = EInjectType::eDepth;
    }
    else if (mInjectionType != EInjectType::eDepth)
    {
        RETURN_EXCEPT_STREAMS_ARGS(eGeneralException, "CInjectFrame2Stream::InjectFrame2Depth() Invalid InjectionType(%d)", int(mInjectionType));
    }

    uint32_t frameIndex(0);
    ret = InjectFrame(iWidth, iHeight, iBytesPerPixel, iData, frameIndex);
    if (ret != eOK)
    {
        return ret;
    }

    std::unique_lock<std::mutex> lk(mFrameMtx);
    if (cv_status::timeout == mFrameCV.wait_for(lk, std::chrono::seconds(CStreamsConfigParams::GetTheInstance().mInjection.mTimeoutWaitForFrame)))
    {
        RETURN_EXCEPT_STREAMS_ARGS(eGeneralException, "CInjectFrame2Stream::InjectFrame2Depth() failed in wait_for(%d)", 
            CStreamsConfigParams::GetTheInstance().mInjection.mTimeoutWaitForFrame);
    }

    if (!mDepthImage)
    {
        RETURN_EXCEPT_STREAMS_ARGS(eGeneralException, "CInjectFrame2Stream::InjectFrame2Depth() Empty Frame ");
    }

    if (frameIndex == 0)
    {
        mIndexGap = mDepthImage->FrameIndex - frameIndex;
    }
   
    if (mDepthImage->FrameIndex != frameIndex + mIndexGap)
    {
        RETURN_EXCEPT_STREAMS_ARGS(eInvalidFrame, "CInjectFrame2Stream::InjectFrame2Depth() failed - Missed frame %d  FrameIndex(%d) ",
            frameIndex, mDepthImage->FrameIndex);
    }
    oFrame = mDepthImage;
    mDepthImage = nullptr;

    return ret;
}

CInuError  CInjectFrame2Stream::InjectFrame2Stereo(
    const std::string& iFramePath,
    std::shared_ptr<const CStereoImageFrame>& oFrame
)
{
    if (!mStereoImageStream || !mInjectionStream || !mInjectionEnable)
    {
        RETURN_EXCEPT_STREAMS_ARGS(eServiceNotInitaliazed,
            "CInjectFrame2Stream::InjectFrame2Stereo() failed - Streams need to be initializing first Stereo(%d) Injection(%d) InjectionEnabled(%d)",
            mStereoImageStream != nullptr, mInjectionStream != nullptr, mInjectionEnable);
    }

    CInuError ret(eOK);
    if (!mRegistered)
    {
        auto callBack = std::bind(&CInjectFrame2Stream::StereoCallBack, this, std::placeholders::_1, std::placeholders::_2, std::placeholders::_3);
        ret = mStereoImageStream->Register(callBack);
        if (ret != eOK)
        {
            return ret;
        }
        mRegistered = true;
        mInjectionType = EInjectType::eStereo;
    }
    else if (mInjectionType != EInjectType::eStereo)
    {
        RETURN_EXCEPT_STREAMS_ARGS(eGeneralException, "CInjectFrame2Stream::InjectFrame2Stereo() Invalid InjectionType(%d)", int(mInjectionType));
    }

    uint32_t frameIndex(0);
    ret = InjectFrame(iFramePath, frameIndex);
    if (ret != eOK)
    {
        return ret;
    }

    std::unique_lock<std::mutex> lk(mFrameMtx);
    if (cv_status::timeout == mFrameCV.wait_for(lk, std::chrono::seconds(CStreamsConfigParams::GetTheInstance().mInjection.mTimeoutWaitForFrame)))
    {
        RETURN_EXCEPT_STREAMS_ARGS(eGeneralException, "CInjectFrame2Stream::InjectFrame2Stereo() failed in wait_for(%d)", 
            CStreamsConfigParams::GetTheInstance().mInjection.mTimeoutWaitForFrame);
    }

    if (!mStereoImageFrame)
    {
        RETURN_EXCEPT_STREAMS_ARGS(eGeneralException, "CInjectFrame2Stream::InjectFrame2Stereo() Empty Frame ");
    }

    if (frameIndex == 0)
    {
        mIndexGap = mStereoImageFrame->FrameIndex - frameIndex;
    }

    if (mStereoImageFrame->FrameIndex != frameIndex + mIndexGap)
    {
        RETURN_EXCEPT_STREAMS_ARGS(eInvalidFrame, "CInjectFrame2Stream::InjectFrame2Stereo() failed - Missed frame %d  FrameIndex(%d) ",
            frameIndex, mStereoImageFrame->FrameIndex);
    }
    oFrame = mStereoImageFrame;
    mStereoImageFrame = nullptr;

    return ret;
}

CInuError  CInjectFrame2Stream::InjectFrame2Stereo(
    uint32_t iWidth,
    uint32_t iHeight,
    uint32_t iBytesPerPixel,
    const unsigned char* iData,
    std::shared_ptr<const CStereoImageFrame>& oFrame
)
{
    if (!mStereoImageStream || !mInjectionStream || !mInjectionEnable)
    {
        RETURN_EXCEPT_STREAMS_ARGS(eServiceNotInitaliazed,
            "CInjectFrame2Stream::InjectFrame2Stereo() failed - Streams need to be initializing first Stereo(%d) Injection(%d) InjectionEnabled(%d)",
            mStereoImageStream != nullptr, mInjectionStream != nullptr, mInjectionEnable);
    }

    CInuError ret(eOK);
    if (!mRegistered)
    {
        auto callBack = std::bind(&CInjectFrame2Stream::StereoCallBack, this, std::placeholders::_1, std::placeholders::_2, std::placeholders::_3);
        ret = mStereoImageStream->Register(callBack);
        if (ret != eOK)
        {
            return ret;
        }
        mRegistered = true;
        mInjectionType = EInjectType::eStereo;
    }
    else if (mInjectionType != EInjectType::eStereo)
    {
        RETURN_EXCEPT_STREAMS_ARGS(eGeneralException, "CInjectFrame2Stream::InjectFrame2Stereo() Invalid InjectionType(%d)", int(mInjectionType));
    }

    uint32_t frameIndex(0);
    ret = InjectFrame(iWidth, iHeight, iBytesPerPixel, iData, frameIndex);
    if (ret != eOK)
    {
        return ret;
    }

    std::unique_lock<std::mutex> lk(mFrameMtx);
    if (cv_status::timeout == mFrameCV.wait_for(lk, std::chrono::seconds(CStreamsConfigParams::GetTheInstance().mInjection.mTimeoutWaitForFrame)))
    {
        RETURN_EXCEPT_STREAMS_ARGS(eGeneralException, "CInjectFrame2Stream::InjectFrame2Stereo() failed in wait_for(%d)", 
            CStreamsConfigParams::GetTheInstance().mInjection.mTimeoutWaitForFrame);
    }

    if (!mStereoImageFrame)
    {
        RETURN_EXCEPT_STREAMS_ARGS(eGeneralException, "CInjectFrame2Stream::InjectFrame2Stereo() Empty Frame ");
    }

    if (frameIndex == 0)
    {
        mIndexGap = mStereoImageFrame->FrameIndex - frameIndex;
    }

    if (mStereoImageFrame->FrameIndex != frameIndex + mIndexGap)
    {
        RETURN_EXCEPT_STREAMS_ARGS(eInvalidFrame, "CInjectFrame2Stream::InjectFrame2Stereo() failed - Missed frame %d  FrameIndex(%d) ",
            frameIndex, mStereoImageFrame->FrameIndex);
    }
    oFrame = mStereoImageFrame;
    mStereoImageFrame = nullptr;

    return ret;
}

CInuError  CInjectFrame2Stream::InjectFrame2Tracking(
    const std::string& iFramePath,
    std::shared_ptr<const CImageFrame>& oFrame
)
{
    if (!mTrackingStream || !mInjectionStream || !mInjectionEnable)
    {
        RETURN_EXCEPT_STREAMS_ARGS(eServiceNotInitaliazed,
            "CInjectFrame2Stream::InjectFrame2Tracking() failed - Streams need to be initializing first Tracking(%d) Injection(%d) InjectionEnabled(%d)",
            mTrackingStream != nullptr, mInjectionStream != nullptr, mInjectionEnable);
    }

    CInuError ret(eOK);
    if (!mRegistered)
    {
        auto callBack = std::bind(&CInjectFrame2Stream::TrackingCallBack, this, std::placeholders::_1, std::placeholders::_2, std::placeholders::_3);
        ret = mTrackingStream->Register(callBack);
        if (ret != eOK)
        {
            return ret;
        }
        mRegistered = true;
        mInjectionType = EInjectType::eTracking;
    }
    else if (mInjectionType != EInjectType::eTracking)
    {
        RETURN_EXCEPT_STREAMS_ARGS(eGeneralException, "CInjectFrame2Stream::InjectFrame2Tracking() Invalid InjectionType(%d)", int(mInjectionType));
    }

    uint32_t frameIndex(0);
    ret = InjectFrame(iFramePath, frameIndex);
    if (ret != eOK)
    {
        return ret;
    }

    std::unique_lock<std::mutex> lk(mFrameMtx);
    if (cv_status::timeout == mFrameCV.wait_for(lk, std::chrono::seconds(CStreamsConfigParams::GetTheInstance().mInjection.mTimeoutWaitForFrame)))
    {
        RETURN_EXCEPT_STREAMS_ARGS(eGeneralException, "CInjectFrame2Stream::InjectFrame2Tracking() failed in wait_for(%d)", 
            CStreamsConfigParams::GetTheInstance().mInjection.mTimeoutWaitForFrame);
    }

    if (!mTrackingFrame)
    {
        RETURN_EXCEPT_STREAMS_ARGS(eGeneralException, "CInjectFrame2Stream::InjectFrame2Tracking() Empty Frame ");
    }

    if (frameIndex == 0)
    {
        mIndexGap = mTrackingFrame->FrameIndex - frameIndex;
    }

    if (mTrackingFrame->FrameIndex != frameIndex + mIndexGap)
    {
        RETURN_EXCEPT_STREAMS_ARGS(eInvalidFrame, "CInjectFrame2Stream::InjectFrame2Tracking() failed - Missed frame %d  FrameIndex(%d) ",
            frameIndex, mTrackingFrame->FrameIndex);
    }
    oFrame = mTrackingFrame;
    mTrackingFrame = nullptr;

    return ret;
}

CInuError  CInjectFrame2Stream::InjectFrame2Tracking(
    uint32_t iWidth,
    uint32_t iHeight,
    uint32_t iBytesPerPixel,
    const unsigned char* iData,
    std::shared_ptr<const CImageFrame>& oFrame
)
{
    if (!mTrackingStream || !mInjectionStream || !mInjectionEnable)
    {
        RETURN_EXCEPT_STREAMS_ARGS(eServiceNotInitaliazed,
            "CInjectFrame2Stream::InjectFrame2Tracking() failed - Streams need to be initializing first Tracking(%d) Injection(%d) InjectionEnabled(%d)",
            mTrackingStream != nullptr, mInjectionStream != nullptr, mInjectionEnable);
    }

    CInuError ret(eOK);
    if (!mRegistered)
    {
        auto callBack = std::bind(&CInjectFrame2Stream::TrackingCallBack, this, std::placeholders::_1, std::placeholders::_2, std::placeholders::_3);
        ret = mTrackingStream->Register(callBack);
        if (ret != eOK)
        {
            return ret;
        }
        mRegistered = true;
        mInjectionType = EInjectType::eTracking;
    }
    else if (mInjectionType != EInjectType::eTracking)
    {
        RETURN_EXCEPT_STREAMS_ARGS(eGeneralException, "CInjectFrame2Stream::InjectFrame2Tracking() Invalid InjectionType(%d)", int(mInjectionType));
    }

    uint32_t frameIndex(0);
    ret = InjectFrame(iWidth, iHeight, iBytesPerPixel, iData, frameIndex);
    if (ret != eOK)
    {
        return ret;
    }

    std::unique_lock<std::mutex> lk(mFrameMtx);
    if (cv_status::timeout == mFrameCV.wait_for(lk, std::chrono::seconds(CStreamsConfigParams::GetTheInstance().mInjection.mTimeoutWaitForFrame)))
    {
        RETURN_EXCEPT_STREAMS_ARGS(eGeneralException, "CInjectFrame2Stream::InjectFrame2Tracking() failed in wait_for(%d)", 
            CStreamsConfigParams::GetTheInstance().mInjection.mTimeoutWaitForFrame);
    }

    if (!mTrackingFrame)
    {
        RETURN_EXCEPT_STREAMS_ARGS(eGeneralException, "CInjectFrame2Stream::InjectFrame2Tracking() Empty Frame ");
    }

    if (frameIndex == 0)
    {
        mIndexGap = mTrackingFrame->FrameIndex - frameIndex;
    }

    if (mTrackingFrame->FrameIndex != frameIndex + mIndexGap)
    {
        RETURN_EXCEPT_STREAMS_ARGS(eInvalidFrame, "CInjectFrame2Stream::InjectFrame2Tracking() failed - Missed frame %d  FrameIndex(%d) ",
            frameIndex, mTrackingFrame->FrameIndex);
    }
    oFrame = mTrackingFrame;
    mTrackingFrame = nullptr;

    return ret;
}

CInuError  CInjectFrame2Stream::InjectFrame2FeaturesTrackingStream(
    const std::string& iFramePath,
    std::shared_ptr<const CFeaturesTrackingFrame>& oFrame
)
{
    if (!mFeaturesTrackingStream || !mInjectionStream || !mInjectionEnable)
    {
        RETURN_EXCEPT_STREAMS_ARGS(eServiceNotInitaliazed,
            "CInjectFrame2Stream::InjectFrame2FeaturesTrackingStream() failed - Streams need to be initializing first FeaturesTracking(%d) Injection(%d) InjectionEnabled(%d)",
            mFeaturesTrackingStream != nullptr, mInjectionStream != nullptr, mInjectionEnable);
    }

    CInuError ret(eOK);
    if (!mRegistered)
    {
        auto callBack = std::bind(&CInjectFrame2Stream::FeaturesTrackingCallBack, this, std::placeholders::_1, std::placeholders::_2, std::placeholders::_3);
        ret = mFeaturesTrackingStream->Register(callBack);
        if (ret != eOK)
        {
            return ret;
        }
        mRegistered = true;
        mInjectionType = EInjectType::eFeaturesTracking;
    }
    else if (mInjectionType != EInjectType::eFeaturesTracking)
    {
        RETURN_EXCEPT_STREAMS_ARGS(eGeneralException, "CInjectFrame2Stream::InjectFrame2FeaturesTrackingStream() Invalid InjectionType(%d)", int(mInjectionType));
    }

    uint32_t frameIndex(0);
    ret = InjectFrame(iFramePath, frameIndex);
    if (ret != eOK)
    {
        return ret;
    }

    std::unique_lock<std::mutex> lk(mFrameMtx);
    if (cv_status::timeout == mFrameCV.wait_for(lk, std::chrono::seconds(CStreamsConfigParams::GetTheInstance().mInjection.mTimeoutWaitForFrame)))
    {
        RETURN_EXCEPT_STREAMS_ARGS(eGeneralException, "CInjectFrame2Stream::InjectFrame2FeaturesTrackingStream() failed in wait_for(%d)", 
            CStreamsConfigParams::GetTheInstance().mInjection.mTimeoutWaitForFrame);
    }

    if (!mFeaturesTrackingFrame)
    {
        RETURN_EXCEPT_STREAMS_ARGS(eGeneralException, "CInjectFrame2Stream::InjectFrame2FeaturesTrackingStream() Empty Frame ");
    }

    if (frameIndex == 0)
    {
        mIndexGap = mFeaturesTrackingFrame->FrameIndex - frameIndex;
    }

    if (mFeaturesTrackingFrame->FrameIndex != frameIndex + mIndexGap)
    {
        RETURN_EXCEPT_STREAMS_ARGS(eInvalidFrame, "CInjectFrame2Stream::InjectFrame2Tracking() failed - Missed frame %d  FrameIndex(%d) ",
            frameIndex, mFeaturesTrackingFrame->FrameIndex);
    }
    oFrame = mFeaturesTrackingFrame;
    mFeaturesTrackingFrame = nullptr;

    return ret;
}

CInuError CInjectFrame2Stream::InjectFrame2FeaturesTrackingStream(
    uint32_t iWidth,
    uint32_t iHeight,
    uint32_t iBytesPerPixel,
    const unsigned char* iData,
    std::shared_ptr<const CFeaturesTrackingFrame>& oFrame
)
{
    if (!mFeaturesTrackingStream || !mInjectionStream || !mInjectionEnable)
    {
        RETURN_EXCEPT_STREAMS_ARGS(eServiceNotInitaliazed,
            "CInjectFrame2Stream::InjectFrame2FeaturesTrackingStream() failed - Streams need to be initializing first FeaturesTracking(%d) Injection(%d) InjectionEnabled(%d)",
            mFeaturesTrackingStream != nullptr, mInjectionStream != nullptr, mInjectionEnable);
    }

    CInuError ret(eOK);
    if (!mRegistered)
    {
        auto callBack = std::bind(&CInjectFrame2Stream::FeaturesTrackingCallBack, this, std::placeholders::_1, std::placeholders::_2, std::placeholders::_3);
        ret = mFeaturesTrackingStream->Register(callBack);
        if (ret != eOK)
        {
            return ret;
        }
        mRegistered = true;
        mInjectionType = EInjectType::eFeaturesTracking;
    }
    else if (mInjectionType != EInjectType::eFeaturesTracking)
    {
        RETURN_EXCEPT_STREAMS_ARGS(eGeneralException, "CInjectFrame2Stream::InjectFrame2FeaturesTrackingStream() Invalid InjectionType(%d)", int(mInjectionType));
    }

    uint32_t frameIndex(0);
    ret = InjectFrame(iWidth, iHeight, iBytesPerPixel,  iData, frameIndex);
    if (ret != eOK)
    {
        return ret;
    }

    std::unique_lock<std::mutex> lk(mFrameMtx);
    if (cv_status::timeout == mFrameCV.wait_for(lk, std::chrono::seconds(CStreamsConfigParams::GetTheInstance().mInjection.mTimeoutWaitForFrame)))
    {
        RETURN_EXCEPT_STREAMS_ARGS(eGeneralException, "CInjectFrame2Stream::InjectFrame2FeaturesTrackingStream() failed in wait_for(%d)", 
            CStreamsConfigParams::GetTheInstance().mInjection.mTimeoutWaitForFrame);
    }

    if (!mFeaturesTrackingFrame)
    {
        RETURN_EXCEPT_STREAMS_ARGS(eGeneralException, "CInjectFrame2Stream::InjectFrame2FeaturesTrackingStream() Empty Frame ");
    }

    if (frameIndex == 0)
    {
        mIndexGap = mFeaturesTrackingFrame->FrameIndex - frameIndex;
    }

    if (mFeaturesTrackingFrame->FrameIndex != frameIndex + mIndexGap)
    {
        RETURN_EXCEPT_STREAMS_ARGS(eInvalidFrame, "CInjectFrame2Stream::InjectFrame2Tracking() Failed - Missed frame %d  FrameIndex(%d) ",
            frameIndex, mFeaturesTrackingFrame->FrameIndex);
    }
    oFrame = mFeaturesTrackingFrame;
    mFeaturesTrackingFrame = nullptr;

    return ret;
}

CInuError  CInjectFrame2Stream::InjectFrame2SlamStream(
    const std::string& iFramePath,
    std::shared_ptr<const CSlamFrame>& oFrame
)
{
    if (!mSlamStream || !mInjectionStream || !mInjectionEnable)
    {
        RETURN_EXCEPT_STREAMS_ARGS(eServiceNotInitaliazed,
            "CInjectFrame2Stream::InjectFrame2SlamStream() failed - Streams need to be initializing first Slam(%d) Injection(%d) InjectionEnabled(%d)",
            mSlamStream != nullptr, mInjectionStream != nullptr, mInjectionEnable);
    }

    CInuError ret(eOK);
    if (!mRegistered)
    {
        auto callBack = std::bind(&CInjectFrame2Stream::SlamCallBack, this, std::placeholders::_1, std::placeholders::_2, std::placeholders::_3);
        ret = mSlamStream->Register(callBack);
        if (ret != eOK)
        {
            return ret;
        }
        mRegistered = true;
        mInjectionType = EInjectType::eSlam;
    }
    else if (mInjectionType != EInjectType::eSlam)
    {
        RETURN_EXCEPT_STREAMS_ARGS(eGeneralException, "CInjectFrame2Stream::InjectFrame2SlamStream() Invalid InjectionType(%d)", int(mInjectionType));
    }

    uint32_t frameIndex(0);
    ret = InjectFrame(iFramePath, frameIndex);
    if (ret != eOK)
    {
        return ret;
    }

    std::unique_lock<std::mutex> lk(mFrameMtx);
    if (cv_status::timeout == mFrameCV.wait_for(lk, std::chrono::seconds(CStreamsConfigParams::GetTheInstance().mInjection.mTimeoutWaitForFrame)))
    {
        RETURN_EXCEPT_STREAMS_ARGS(eGeneralException, "CInjectFrame2Stream::InjectFrame2SlamStream() failed in wait_for(%d)", 
            CStreamsConfigParams::GetTheInstance().mInjection.mTimeoutWaitForFrame);
    }

    if (!mSlamFrame)
    {
        RETURN_EXCEPT_STREAMS_ARGS(eGeneralException, "CInjectFrame2Stream::InjectFrame2SlamStream() Empty Frame ");
    }

    if (frameIndex == 0)
    {
        mIndexGap = mSlamFrame->FrameIndex - frameIndex;
    }

    if (mSlamFrame->FrameIndex != frameIndex + mIndexGap)
    {
        RETURN_EXCEPT_STREAMS_ARGS(eInvalidFrame, "CInjectFrame2Stream::InjectFrame2SlamStream() Failed - Missed frame %d  FrameIndex(%d) ",
            frameIndex, mSlamFrame->FrameIndex);
    }
    oFrame = mSlamFrame;
    mSlamFrame = nullptr;

    return ret;
}

CInuError CInjectFrame2Stream::InjectFrame2SlamStream(
    uint32_t iWidth,
    uint32_t iHeight,
    uint32_t iBytesPerPixel,
    const unsigned char* iData,
    std::shared_ptr<const CSlamFrame>& oFrame
)
{
    if (!mSlamStream || !mInjectionStream || !mInjectionEnable)
    {
        RETURN_EXCEPT_STREAMS_ARGS(eServiceNotInitaliazed, 
            "CInjectFrame2Stream::InjectFrame2SlamStream() failed - Streams need to be initializing first Slam(%d) Injection(%d) InjectionEnabled(%d)", 
            mSlamStream != nullptr, mInjectionStream != nullptr, mInjectionEnable);
    }

    CInuError ret(eOK);
    if (!mRegistered)
    {
        auto callBack = std::bind(&CInjectFrame2Stream::SlamCallBack, this, std::placeholders::_1, std::placeholders::_2, std::placeholders::_3);
        ret = mSlamStream->Register(callBack);
        if (ret != eOK)
        {
            return ret;
        }
        mRegistered = true;
        mInjectionType = EInjectType::eSlam;
    }
    else if (mInjectionType != EInjectType::eSlam)
    {
        RETURN_EXCEPT_STREAMS_ARGS(eGeneralException, "CInjectFrame2Stream::InjectFrame2SlamStream() Invalid InjectionType(%d)", int(mInjectionType));
    }

    uint32_t frameIndex(0);
    ret = InjectFrame(iWidth, iHeight, iBytesPerPixel, iData, frameIndex);
    if (ret != eOK)
    {
        return ret;
    }

    std::unique_lock<std::mutex> lk(mFrameMtx);
    if (cv_status::timeout == mFrameCV.wait_for(lk, std::chrono::seconds(CStreamsConfigParams::GetTheInstance().mInjection.mTimeoutWaitForFrame)))
    {
        RETURN_EXCEPT_STREAMS_ARGS(eGeneralException, "CInjectFrame2Stream::InjectFrame2SlamStream() failed in wait_for(%d)", 
            CStreamsConfigParams::GetTheInstance().mInjection.mTimeoutWaitForFrame);
    }

    if (!mSlamFrame)
    {
        RETURN_EXCEPT_STREAMS_ARGS(eGeneralException, "CInjectFrame2Stream::InjectFrame2SlamStream() Empty Frame ");
    }

    if (frameIndex == 0)
    {
        mIndexGap = mSlamFrame->FrameIndex - frameIndex;
    }

    if (mSlamFrame->FrameIndex != frameIndex + mIndexGap)
    {
        RETURN_EXCEPT_STREAMS_ARGS(eInvalidFrame, "CInjectFrame2Stream::InjectFrame2SlamStream() Failed - Missed frame %d  FrameIndex(%d) ",
            frameIndex, mSlamFrame->FrameIndex);
    }
    oFrame = mSlamFrame;
    mSlamFrame = nullptr;

    return ret;
}

void CInjectFrame2Stream::SetEnable(bool iEnable)
{
    mInjectionEnable = iEnable;
}