/*
* File - ImageFrame.h
*
* This file is part of the Inuitive SDK
*
* Copyright (C) 2025 All rights reserved to Inuitive
*
*/

#ifndef __SUPPERFRAME_H__
#define __SUPPERFRAME_H__

#include <memory>
#include <map>

#include "InuError.h"

namespace InuDev
{
    class CBaseStream;
    class CBaseFrame;
    class CImageStream;
    class CImageFrame;
    class CStereoImageStream;
    class CStereoImageFrame;
    class CDepthStream;
    class CFeaturesTrackingStream;
    class CFeaturesTrackingFrame;
    class CCnnAppStream;
    class CCnnAppFrame;
    class CTemperaturesStream;
    class CTemperaturesFrame;
    class CImuStream;
    class CImuFrame;
    class CHistogramStream;
    class CHistogramFrame;
    class CCnnStream;
    class CCnnFrame;
    class CPointCloudFrame;
    class CPointCloudStream;
    class CSlamFrame;
    class CSlamStream;


    ////////////////////////////////////////////////////////////////////////
    /// \brief    Represents  number of images that is  provided  by InuDev streams
    ///
    /// Responsibilities:
    ///      1. 
    ///      2. 
    ///
    ////////////////////////////////////////////////////////////////////////
    class CSuperFrame
    {
     public:
        virtual ~CSuperFrame() {};

        virtual  CInuError GetFrame(std::shared_ptr<CImageStream> iStream, std::shared_ptr<const CImageFrame>& oFrame) const = 0;
        virtual  CInuError GetFrame(std::shared_ptr<CStereoImageStream> iStream, std::shared_ptr<const CStereoImageFrame>& oFrame) const = 0;
        virtual  CInuError GetFrame(std::shared_ptr<CDepthStream> iStream, std::shared_ptr<const CImageFrame>& oFrame) const = 0;
        //meantime closed 
        //virtual  CInuError GetFrame(std::shared_ptr<CFeaturesTrackingStream> iStream, std::shared_ptr<const CFeaturesTrackingFrame>& oFrame) const = 0;
        //virtual  CInuError GetFrame(std::shared_ptr<CSlamStream> iStream, std::shared_ptr<const CSlamFrame>& oFrame) const = 0;
        //virtual  CInuError GetFrame(std::shared_ptr<CPointCloudStream> iStream, std::shared_ptr<const CPointCloudFrame>& oFrame) const = 0;
        //virtual  CInuError GetFrame(std::shared_ptr<CCnnStream> iStream, std::shared_ptr<const CCnnFrame>& oFrame) const = 0;
        //virtual  CInuError GetFrame(std::shared_ptr<CCnnAppStream> iStream, std::shared_ptr<const CCnnAppFrame>& oFrame) const = 0;
        //virtual  CInuError GetFrame(std::shared_ptr<CHistogramStream> iStream, std::shared_ptr<const CHistogramFrame>& oFrame) const = 0;
        //virtual  CInuError GetFrame(std::shared_ptr<CImuStream> iStream, std::shared_ptr<const CImuFrame>& oFrame) const = 0;
        //virtual  CInuError GetFrame(std::shared_ptr<CTemperaturesStream> iStream, std::shared_ptr<const CTemperaturesFrame>& oFrame) const = 0;

        virtual  const std::map<std::shared_ptr<CBaseStream>, std::shared_ptr<const CBaseFrame>>& GetFrames() const = 0;
    };
}

#endif // __SUPPERFRAME_H__
