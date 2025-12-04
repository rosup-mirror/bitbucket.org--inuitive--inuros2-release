#ifndef __POINT_CLOUD_STREAM_IMP__
#define __POINT_CLOUD_STREAM_IMP__

#include "PointCloudStream.h"
#include "General/BaseStreamImp.h"
#include "Depth/DepthPropertiesImp.h"

namespace InuDev
{
    ///////////////////////////////////////////////////////////////////////
    // \brief PointCloud stream implementation class
    //
    // Role: Represents PointCloud image service of NU4000 Chip
    //
    // Responsibilities:
    //      1. Implements the abstract methods of CPointCloudStream
    //
    ///////////////////////////////////////////////////////////////////////

    class CPointCloudStreamImp : 
        public CDepthPropertiesImp, 
        public CPointCloudStream
    {
    public:

        CPointCloudStreamImp(std::weak_ptr<CInuSensorImp> iSensor, CIpcMessage::ChannelIDType iChannelID);
        virtual ~CPointCloudStreamImp();

        // Init/Finalize the service
        virtual CInuError Init() override;
        
        virtual CInuError Init(
            InuDev::CDepthProperties::EPostProcessing iDepthPProcessing
        ) override;
        
        virtual CInuError Init(
            uint32_t iColorChannel,
            InuDev::CDepthProperties::EPostProcessing iDepthPProcessing = InuDev::CDepthProperties::EPostProcessing::eDefaultPP
        ) override;
        
        virtual CInuError Init(
            const CVoxelFilterParams& iParams,
            InuDev::CDepthProperties::EPostProcessing iDepthPProcessing = InuDev::CDepthProperties::EPostProcessing::eDefaultPP
        ) override;

        virtual CInuError Init(
            const C3DSegmentationParams& iParams,
            InuDev::CDepthProperties::EPostProcessing iDepthPProcessing = InuDev::CDepthProperties::EPostProcessing::eDefaultPP
        ) override;

        virtual CInuError Terminate() override;

        virtual CInuError Start() override;
        virtual CInuError Stop() override;
        virtual CInuError GetChannel(uint32_t& oChannelID) override { return CBaseStreamImp::GetChannel(oChannelID); }
        virtual CInuError GetChannel(std::string& oChannelID) override { return CBaseStreamImp::GetChannel(oChannelID); }

        virtual CInuError  GetFrame(
            std::shared_ptr<const CPointCloudFrame>& oFrame,
            unsigned int iTimeout = CBaseStream::FPS_BASED_TIMEOUT
        ) override;

        using CBaseStreamImp::Deserialize;

        virtual const CBaseStream& GetStream() const override;
        virtual CBaseStream& GetStream() override;

        virtual CInuError SetDisparityParams(const CDisparityParams& params) override;
        virtual CInuError GetDisparityParams(CDisparityParams& params) const override;

        virtual void SetFrameTimeout(unsigned int iTimeout) override;

        virtual EStreamState State() const override;

        virtual CInuError SetPointCloudFPS(unsigned int iPointCoudFPS) override;

        virtual CInuError Register(CallbackFunction iCallback, unsigned int iTimeout = CBaseStream::FPS_BASED_TIMEOUT) override;

        virtual CInuError SetDecimationFactor(const std::pair<uint32_t, uint32_t>& iVal) override;
        virtual CInuError GetDecimationFactor(std::pair<uint32_t, uint32_t>& oVal) override;

        virtual CInuError GetColorChannelID(uint32_t& oColorChannelID) override;

        INUSTREAMS_API static void SerializeInitParams(
            std::vector<InuDev::byte>& oBuffer,
            uint32_t iColorChannel,
            uint32_t iPostProcessing,
            InuDev::CDepthProperties::EPostProcessing iPPType,
            const std::shared_ptr<CPointCloudStream::CVoxelFilterParams> iVoxelParams = nullptr,
            const std::shared_ptr<CPointCloudStream::C3DSegmentationParams> i3DSegmentationParams = nullptr
        );

        INUSTREAMS_API static bool DeserializeInitParams(
            const std::vector<InuDev::byte>& iBuffer,
            uint32_t& oColorChannel,
            uint32_t& oPostProcessing,
            InuDev::CDepthProperties::EPostProcessing& oPPType,
            std::shared_ptr<CPointCloudStream::CVoxelFilterParams>& oVoxelParams,
            std::shared_ptr<CPointCloudStream::C3DSegmentationParams>& o3DSegmentationParams,
            uint32_t iVersionNumber
        );

        INUSTREAMS_API static void SerializeDecimation(
            std::vector<InuDev::byte>& oBuffer,
            const std::pair<uint32_t,
            uint32_t>& iVal, uint32_t iVersionNum
        );
        INUSTREAMS_API static bool DeserializeDecimation(
            const std::vector<InuDev::byte>& oBuffer,
            std::pair<uint32_t, uint32_t>& oVal,
            uint32_t iVersionNum);

        INUSTREAMS_API static void SerializeVoxeFilterParams(
            std::vector<InuDev::byte>& oBuffer,
            const CPointCloudStream::CVoxelFilterParams& iParams
        );
        INUSTREAMS_API static bool DeserializeVoxeFilterParams(
            const std::vector<InuDev::byte>& iBuffer,
            CPointCloudStream::CVoxelFilterParams& oParams,
            const size_t iStartPos = 0
        );

        INUSTREAMS_API static void Serialize3DSegmentationParams(
            std::vector<InuDev::byte>& oBuffer,
            const CPointCloudStream::C3DSegmentationParams& iParams
        );

        INUSTREAMS_API static bool Deserialize3DSegmentationParams(
            const std::vector<InuDev::byte>& iBuffer,
            CPointCloudStream::C3DSegmentationParams& oParams,
            const size_t iStartPos =  0
        );

        virtual CInuError GetSupportedPostProcessingMode(CDepthProperties::EPostProcessing& oVal) const  override { return CDepthPropertiesImp::GetSupportedPostProcessingMode(CIpcMessage::ePointCloud,  oVal); }
        virtual CInuError GetDefaultPostProcessingMode(CDepthProperties::EPostProcessing& oVal) const override { return CDepthPropertiesImp::GetDefaultPostProcessingMode(oVal); }
        virtual CInuError GetPostProcessingDepthMode(CDepthProperties::EPostProcessing& oVal) const override { return CDepthPropertiesImp::GetPostProcessingDepthMode(oVal); }
        virtual CInuError GetPostProcessingDepthMode(std::map<CDepthProperties::EPostProcessing, bool>& oVal) const override { return CDepthPropertiesImp::GetPostProcessingDepthMode(oVal); }
        virtual CInuError SetTemporalFilterParams(const CTemporalFilterParams& params) override { return CDepthPropertiesImp::SetTemporalFilterParams(params); }
        virtual CInuError GetTemporalFilterParams(CTemporalFilterParams& params) const override { return CDepthPropertiesImp::GetTemporalFilterParams(params); }
        virtual CInuError SetOutlierRemoveParams(const COutlierRemoveParams& params) override { return CDepthPropertiesImp::SetOutlierRemoveParams(params); }
        virtual CInuError GetOutlierRemoveParams(COutlierRemoveParams& params) const override { return CDepthPropertiesImp::GetOutlierRemoveParams(params); }
        virtual CInuError SetHoleFillParams(const CHoleFillFilterParams& params) override { return CDepthPropertiesImp::SetHoleFillParams(params); }
        virtual CInuError GetHoleFillParams(CHoleFillFilterParams& params) const override { return CDepthPropertiesImp::GetHoleFillParams(params); }
        virtual CInuError SetStaticTemporalFilterParams(const CStaticTemporalFilterParams& params) override { return CDepthPropertiesImp::SetStaticTemporalFilterParams(params); }
        virtual CInuError GetStaticTemporalFilterParams(CStaticTemporalFilterParams& params) const override { return CDepthPropertiesImp::GetStaticTemporalFilterParams(params); }
        virtual CInuError SetBlobFilterParams(const CBlobFilterParams& params) override { return CDepthPropertiesImp::SetBlobFilterParams(params); }
        virtual CInuError GetBlobFilterParams(CBlobFilterParams& params) const override { return CDepthPropertiesImp::GetBlobFilterParams(params); }

        virtual CInuError GetFrame(std::shared_ptr<const CBaseFrame>& oFrame, unsigned int iTimeout = CBaseStream::FPS_BASED_TIMEOUT) override;
        virtual CInuError Register(CBaseStream::CallbackFunction iCallback, unsigned int iTimeout = CBaseStream::FPS_BASED_TIMEOUT) override;

    protected:

        CInuError  InternalInit();

    private:
        //-1 Channel disabled
        int mRegChannel = DEFAULT_CHANNEL_ID;
        uint32_t mPostProcessingType = 0;
        InuDev::CDepthProperties::EPostProcessing mDepthPostProcessingType = InuDev::CDepthProperties::EPostProcessing::eDefaultPP;
        std::shared_ptr<CVoxelFilterParams> mVoxelParams;
        std::shared_ptr<C3DSegmentationParams> m3DSegmentationParams;

        virtual CBaseFrameImp* CreateFrame() override;
    };

    /// inline methods
    /// /////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
    inline void CPointCloudStreamImp::SetFrameTimeout(unsigned int iTimeout)
    {
        mFrameTimeOut = iTimeout;
    }

    inline EStreamState CPointCloudStreamImp::State() const
    {
        return EStreamState(mState);
    }

    inline  const CBaseStream& CPointCloudStreamImp::GetStream() const
    {
        return *this;
    }

    inline  CBaseStream& CPointCloudStreamImp::GetStream()
    {
        return *this;
    }

    inline CInuError    CPointCloudStreamImp::Terminate()
    {
        return BaseTerminate();
    }

    inline CInuError    CPointCloudStreamImp::Start()
    {
        return BaseStart();
    }

    inline CInuError    CPointCloudStreamImp::Stop()
    {
        return BaseStop();
    }

    inline CInuError    CPointCloudStreamImp::Init()
    {
        return InternalInit();
    }
}

#endif //__POINT_CLOUD_STREAM_IMP__
