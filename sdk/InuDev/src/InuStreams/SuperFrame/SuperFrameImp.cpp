#include "SuperFrameImp.h"

#include "DepthStream.h"
#include "FeaturesTrackingStream.h"
#include "SlamStream.h"
#include "PointCloudStream.h"
#include "ImageStream.h"
#include "ImageFrame.h"
#include "StereoImageStream.h"
#include "CnnAppStream.h"
#include "TemperaturesStream.h"
#include "ImuStream.h"
#include "HistogramStream.h"
#include "CnnStream.h"
#include "SlamFrame.h"


using namespace InuDev;
using namespace std;

//////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
//                                              CSuperFrameImp implementation

template<class TStream, class TFrame>
CInuError ConvertFrame(const std::map<std::shared_ptr<CBaseStream>, std::shared_ptr<const CBaseFrame>>& iFrames, std::shared_ptr<CBaseStream> iStream, std::shared_ptr<TFrame>& oFrame)
{
    for (const auto& fr : iFrames)
    {
        uint32_t inChannelId(DEFAULT_CHANNEL_ID);
        iStream->GetChannel(inChannelId);
        if (auto stream = std::dynamic_pointer_cast<TStream>(fr.first))
        {
            uint32_t channelId(DEFAULT_CHANNEL_ID);
            stream->GetChannel(channelId);
            if (channelId == inChannelId)
            {
                oFrame = std::dynamic_pointer_cast<TFrame>(fr.second);
                return eOK;
            }
        }
    }

    return eUnsupportedPlatform;
}

CInuError CSuperFrameImp::GetFrame(std::shared_ptr<CImageStream> iStream, std::shared_ptr<const CImageFrame>& oFrame) const
{
    return ConvertFrame<CImageStream, const CImageFrame>(GetFrames(), iStream, oFrame);
}

CInuError CSuperFrameImp::GetFrame(std::shared_ptr<CStereoImageStream> iStream, std::shared_ptr<const CStereoImageFrame>& oFrame) const
{
    return ConvertFrame<CStereoImageStream,  const CStereoImageFrame>(GetFrames(), iStream, oFrame);
}

CInuError CSuperFrameImp::GetFrame(std::shared_ptr<CDepthStream> iStream, std::shared_ptr<const CImageFrame>& oFrame) const
{
    return ConvertFrame<CDepthStream,  const CImageFrame>(GetFrames(), iStream, oFrame);
}

CInuError CSuperFrameImp::GetFrame(std::shared_ptr<CFeaturesTrackingStream> iStream, std::shared_ptr<const CFeaturesTrackingFrame>& oFrame) const
{
    return ConvertFrame<CFeaturesTrackingStream,  const CFeaturesTrackingFrame>(GetFrames(), iStream, oFrame);
}

CInuError CSuperFrameImp::GetFrame(std::shared_ptr<CSlamStream> iStream, std::shared_ptr<const CSlamFrame>& oFrame) const
{
    return ConvertFrame<CSlamStream,  const CSlamFrame>(GetFrames(), iStream, oFrame);
}

CInuError CSuperFrameImp::GetFrame(std::shared_ptr<CPointCloudStream> iStream, std::shared_ptr<const CPointCloudFrame>& oFrame) const
{
    return ConvertFrame<CPointCloudStream, const CPointCloudFrame>(GetFrames(), iStream, oFrame);
}

CInuError CSuperFrameImp::GetFrame(std::shared_ptr<CCnnStream> iStream, std::shared_ptr<const CCnnFrame>& oFrame) const
{
    return ConvertFrame<CCnnStream, const CCnnFrame>(GetFrames(), iStream, oFrame);
}

CInuError CSuperFrameImp::GetFrame(std::shared_ptr<CCnnAppStream> iStream, std::shared_ptr<const CCnnAppFrame>& oFrame) const
{
    return ConvertFrame<CCnnAppStream, const CCnnAppFrame>(GetFrames(), iStream, oFrame);
}

CInuError CSuperFrameImp::GetFrame(std::shared_ptr<CHistogramStream> iStream, std::shared_ptr<const CHistogramFrame>& oFrame) const
{
    return ConvertFrame<CHistogramStream, const CHistogramFrame>(GetFrames(),iStream, oFrame);
}

CInuError CSuperFrameImp::GetFrame(std::shared_ptr<CImuStream> iStream, std::shared_ptr<const CImuFrame>& oFrame) const
{
    return ConvertFrame<CImuStream, const CImuFrame>(GetFrames(),iStream, oFrame);
}

CInuError CSuperFrameImp::GetFrame(std::shared_ptr<CTemperaturesStream> iStream, std::shared_ptr<const CTemperaturesFrame>& oFrame) const
{
    return ConvertFrame<CTemperaturesStream, const CTemperaturesFrame>(GetFrames(),iStream, oFrame);
}

inline const std::map<std::shared_ptr<CBaseStream>, std::shared_ptr<const CBaseFrame>>& CSuperFrameImp::GetFrames() const
{
    return mFrames;
}

