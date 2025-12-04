/*
* File - ImageFrame.h
*
* This file is part of the Inuitive SDK
*
* Copyright (C) 2025 All rights reserved to Inuitive
*
*/

#ifndef __SUPPERFRAME_IMP_H__
#define __SUPPERFRAME_IMP_H__

#include "StreamsExport.h"
#include "SuperFrame.h"

#include <map>

namespace InuDev
{
    ////////////////////////////////////////////////////////////////////////
    /// \brief    Represents  number of images that is  provided  by InuDev streams
    ///
    /// Responsibilities:
    ///      1. 
    ///      2. 
    ///
    ////////////////////////////////////////////////////////////////////////

    class CSuperFrameImp : public CSuperFrame
    {
     public:
        friend class CSuperFrameBuilder;

        INUSTREAMS_API CSuperFrameImp() {};
        INUSTREAMS_API virtual ~CSuperFrameImp() {};

        INUSTREAMS_API CInuError GetFrame(std::shared_ptr<CImageStream> iStream, std::shared_ptr<const CImageFrame>& oFrame) const override;
        INUSTREAMS_API CInuError GetFrame(std::shared_ptr<CStereoImageStream> iStream, std::shared_ptr<const CStereoImageFrame>& oFrame) const override;
        INUSTREAMS_API CInuError GetFrame(std::shared_ptr<CDepthStream> iStream, std::shared_ptr<const CImageFrame>& oFrame) const override;
        INUSTREAMS_API CInuError GetFrame(std::shared_ptr<CFeaturesTrackingStream> iStream, std::shared_ptr<const CFeaturesTrackingFrame>& oFrame) const;
        INUSTREAMS_API CInuError GetFrame(std::shared_ptr<CSlamStream> iStream, std::shared_ptr<const CSlamFrame>& oFrame) const;
        INUSTREAMS_API CInuError GetFrame(std::shared_ptr<CPointCloudStream> iStream, std::shared_ptr<const CPointCloudFrame>& oFrame) const;
        INUSTREAMS_API CInuError GetFrame(std::shared_ptr<CCnnStream> iStream, std::shared_ptr<const CCnnFrame>& oFrame) const;
        INUSTREAMS_API CInuError GetFrame(std::shared_ptr<CCnnAppStream> iStream, std::shared_ptr<const CCnnAppFrame>& oFrame) const;
        INUSTREAMS_API CInuError GetFrame(std::shared_ptr<CHistogramStream> iStream, std::shared_ptr<const CHistogramFrame>& oFrame) const;
        INUSTREAMS_API CInuError GetFrame(std::shared_ptr<CImuStream> iStream, std::shared_ptr<const CImuFrame>& oFrame) const;
        INUSTREAMS_API CInuError GetFrame(std::shared_ptr<CTemperaturesStream> iStream, std::shared_ptr<const CTemperaturesFrame>& oFrame) const;

        INUSTREAMS_API const std::map<std::shared_ptr<CBaseStream>, std::shared_ptr<const CBaseFrame>>& GetFrames() const override;

    private:

        std::map<std::shared_ptr<CBaseStream>, std::shared_ptr<const CBaseFrame>> mFrames;
    };
}

#endif // __SUPPERFRAME_IMP_H__
