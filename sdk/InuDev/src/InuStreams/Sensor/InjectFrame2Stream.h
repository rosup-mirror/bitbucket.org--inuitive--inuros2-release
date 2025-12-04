/*
* File - InjectFrame2Depth.h
*
* This file is part of the Inuitive SDK
*
* Copyright (C) 2023 All rights reserved to Inuitive
*
*/

#ifndef __INJECTFRAME2DEPTH_H__
#define __INJECTFRAME2DEPTH_H__

#include "DepthStream.h"
#include "InjectionStream.h"
#include "StereoImageStream.h"
#include "FeaturesTrackingStream.h"
#include "ImageStream.h"
#include "SlamStream.h"

#include <mutex>
#include <condition_variable>

namespace InuDev
{
    class CInjectFrame2Stream
    {
    public:
        enum class EInjectType
        {
            eUnknown,
            eGeneralCamera,
            eTracking,
            eStereo,
            eDepth,
            eFeaturesTracking,
            eSlam
        };

        void SetEnable(bool iEnable);

        void Add(std::shared_ptr<CDepthStream> iStream);
        void Add(std::shared_ptr<CFeaturesTrackingStream> iStream);
        void Add(std::shared_ptr<CImageStream> iStream);
        void Add(std::shared_ptr<CStereoImageStream> iStream);
        void Add(std::shared_ptr<CInjectionStream> iStream);
        void Add(std::shared_ptr<CSlamStream> iStream);

        CInuError  InjectFrame2Depth(
            const std::string& iFramePath,
            std::shared_ptr<const CImageFrame>& oFrame
        );

        CInuError  InjectFrame2Stereo(
            const std::string& iFramePath,
            std::shared_ptr<const CStereoImageFrame>& oFrame
        );

        CInuError  InjectFrame2Tracking(
            const std::string& iFramePath,
            std::shared_ptr<const CImageFrame>& oFrame
        );

        CInuError  InjectFrame2FeaturesTrackingStream(
            const std::string& iFramePath,
            std::shared_ptr<const CFeaturesTrackingFrame>& oFrame
        );

        CInuError  InjectFrame2SlamStream(
            const std::string& iFramePath,
            std::shared_ptr<const CSlamFrame>& oFrame
        );

        CInuError  InjectFrame2Depth(
            uint32_t iWidth,
            uint32_t iHeight,
            uint32_t iBytesPerPixel,
            const unsigned char* iData,
            std::shared_ptr<const CImageFrame>& oFrame
        );

        CInuError  InjectFrame2Stereo(
            uint32_t iWidth,
            uint32_t iHeight,
            uint32_t iBytesPerPixel,
            const unsigned char* iData,
            std::shared_ptr<const CStereoImageFrame>& oFrame
        );

        CInuError  InjectFrame2Tracking(
            uint32_t iWidth,
            uint32_t iHeight,
            uint32_t iBytesPerPixel,
            const unsigned char* iData,
            std::shared_ptr<const CImageFrame>& oFrame
        );

        CInuError  InjectFrame2FeaturesTrackingStream(
            uint32_t iWidth,
            uint32_t iHeight,
            uint32_t iBytesPerPixel,
            const unsigned char* iData,
            std::shared_ptr<const CFeaturesTrackingFrame>& oFrame
        );

        CInuError  InjectFrame2SlamStream(
            uint32_t iWidth,
            uint32_t iHeight,
            uint32_t iBytesPerPixel,
            const unsigned char* iData,
            std::shared_ptr<const CSlamFrame>& oFrame
        );

        std::shared_ptr<CDepthStream> GetDepthStream();
        std::shared_ptr<CStereoImageStream> GetStereoImageStream();
        std::shared_ptr<CImageStream> GetTrackingStream();
        std::shared_ptr<CFeaturesTrackingStream> GetFeaturesTrackingStream();
        std::shared_ptr<CSlamStream> GetSlamStream();
        std::shared_ptr<CInjectionStream> GetInjectionStream();

    private:

        CInuError InjectFrame(
            const std::string& iFramePath,
            uint32_t& oFrameIndex
        );

        CInuError InjectFrame(
            std::shared_ptr<const CImageFrame> iFrame,
            uint32_t& oFrameIndex
        );

        CInuError InjectFrame(
            uint32_t iWidth,
            uint32_t iHeight,
            uint32_t iBytesPerPixel,
            const unsigned char* iData,
            uint32_t& oFrameIndex
        );

       void DepthCallBack(
            std::shared_ptr<CDepthStream> iStream,
            std::shared_ptr<const CImageFrame> iFrame,
            CInuError iError
        );

        void StereoCallBack(
            std::shared_ptr<CStereoImageStream> iStream,
            std::shared_ptr<const CStereoImageFrame> iFrame,
            CInuError iError
        );

        void FeaturesTrackingCallBack(
            std::shared_ptr<CFeaturesTrackingStream> iStream,
            std::shared_ptr<const CFeaturesTrackingFrame> iFrame,
            CInuError iError
        );

        void TrackingCallBack(
            std::shared_ptr<CImageStream> iStream,
            std::shared_ptr<const CImageFrame> iFrame,
            CInuError iError
        );

        void SlamCallBack(
            std::shared_ptr<CSlamStream> iStream,
            std::shared_ptr<const CSlamFrame> iFrame,
            CInuError iError
        );

    private:
        std::shared_ptr<CDepthStream> mDepthStream;
        std::shared_ptr<CStereoImageStream> mStereoImageStream;
        std::shared_ptr<CImageStream> mTrackingStream;
        std::shared_ptr<CFeaturesTrackingStream> mFeaturesTrackingStream;
        std::shared_ptr<CSlamStream> mSlamStream;
        std::shared_ptr<CInjectionStream> mInjectionStream;

        std::shared_ptr<const CImageFrame> mDepthImage;
        std::shared_ptr<const CStereoImageFrame> mStereoImageFrame;
        std::shared_ptr<const CImageFrame> mTrackingFrame;
        std::shared_ptr<const CFeaturesTrackingFrame> mFeaturesTrackingFrame;
        std::shared_ptr<const CSlamFrame> mSlamFrame;

        std::mutex mFrameMtx;
        std::condition_variable  mFrameCV;

        bool mRegistered = false;

        EInjectType mInjectionType = EInjectType::eUnknown;

        bool mInjectionEnable = false;

        uint32_t mIndexGap = 0;
    };

    inline std::shared_ptr<CDepthStream> CInjectFrame2Stream::GetDepthStream()
    {
        return mDepthStream;
    }

    inline std::shared_ptr<CStereoImageStream> CInjectFrame2Stream::GetStereoImageStream()
    {
        return mStereoImageStream;
    }

    inline std::shared_ptr<CImageStream> CInjectFrame2Stream::GetTrackingStream()
    {
        return mTrackingStream;
    }

    inline std::shared_ptr<CFeaturesTrackingStream> CInjectFrame2Stream::GetFeaturesTrackingStream()
    {
        return mFeaturesTrackingStream;
    }
    
    inline std::shared_ptr<CSlamStream> CInjectFrame2Stream::GetSlamStream()
    {
        return mSlamStream;
    }
    
    inline std::shared_ptr<CInjectionStream> CInjectFrame2Stream::GetInjectionStream()
    {
        return mInjectionStream;
    }
}
#endif // __INJECTFRAME2DEPTH_H__