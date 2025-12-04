#ifndef __IMAGESTREAMIMP_H__
#define __IMAGESTREAMIMP_H__

#include "ImageRegisteredStream.h"
#include "Image/ImageFrameImp.h"
#include "Depth/DepthPropertiesImp.h"

#include <functional>

namespace InuDev
{
    ///////////////////////////////////////////////////////////////////////
    // Class: CImageStreamImp
    // Role: Represents depth image service of NU3000 Chip
    // Inherits: CStereoImageStream - Abstract class of Video Image Service
    //           CBaseStreamImp - Common behavior of all Chip services
    // Responsibilities:
    //      1. Implements the abstract methods of CStereoImageStream
    // Comments:
    ///////////////////////////////////////////////////////////////////////
    class CImageStreamImp :  
        public CDepthPropertiesImp,
        public CImageRegisteredStream
    {
    public:
        CImageStreamImp(
            std::weak_ptr<CInuSensorImp> iSensor,
            CIpcMessage::ChannelIDType iChannelID
        );
        
        virtual ~CImageStreamImp();
        
        // Overwrite CStereoImageStream abstract methods:
        // ----------------------------------------
        // Acquire one video image stream
        virtual CInuError GetFrame(std::shared_ptr<const CImageFrame>& iFrame, unsigned int iTimeout = CBaseStream::FPS_BASED_TIMEOUT) override;

        // Init/Finalize the service
        virtual CInuError Init() override;

        virtual CInuError Init(EOutputFormat iFormat) override;

        virtual CInuError Init(CImageStream::EPostProcessing iValue)  override;

        virtual CInuError Init(
            EOutputFormat iFormat,
            InuDev::CImageStream::EPostProcessing iProcessing
        ) override;

        virtual CInuError Init(
            EOutputFormat iFormat,
            InuDev::CImageStream::EPostProcessing iProcessing,
            InuDev::CDepthProperties::EPostProcessing iDepthPProcessing
        ) override;

        virtual CInuError Terminate() override;

        // Start/Stop video images acquisition
        virtual CInuError Start() override;
        virtual CInuError Start(bool iStartSensorControl) override;
        
        virtual CInuError Register(CallbackFunction iCallback, unsigned int iTimeout = CBaseStream::FPS_BASED_TIMEOUT) override;

        virtual const CBaseStream& GetStream() const override { return *this; }
        virtual CBaseStream& GetStream() override { return *this; }

        virtual CInuError Stop() override;
        virtual CInuError GetChannel(uint32_t& oChannelID) override { return CBaseStreamImp::GetChannel(oChannelID); }
        virtual CInuError GetChannel(std::string& oChannelID) override { return CBaseStreamImp::GetChannel(oChannelID); }

        virtual EStreamState State() const override { return EStreamState(mState); }

        virtual void SetFrameTimeout(unsigned int iTimeout) override  { mFrameTimeOut = iTimeout; }

        // Sets the position of the cropped rectangle upper left corner
        virtual CInuError SetCroppingROI(uint32_t iStartX, uint32_t iStartY, CCropParams::ECropType iCropType = CCropParams::ECropType::eInternal) override;

        virtual void ReleaseSM(const std::shared_ptr<CIpcMessage> iMessage) override;

        virtual CInuError GetRegisteredChannelID(uint32_t& oRegisteredChannelID) override;

        virtual CInuError LoadIspConfig(const std::string& iJsonFileName) override;

        virtual CInuError SetIspColorTemperature(float iColorTemperature) override;

        virtual CInuError GetIspColorTemperature(float& oColorTemperature) override;

        void SetRegStreamChannelID(uint32_t iRegStreamChannelID);

        void SetPostProcessingMode(CImageStream::EPostProcessing iPostProcessingMode);

        virtual CInuError GetSupportedPostProcessingMode(CDepthProperties::EPostProcessing& oVal) const  override { return CDepthPropertiesImp::GetSupportedPostProcessingMode(CIpcMessage::eImage, oVal); }
        virtual CInuError GetDefaultPostProcessingMode(CDepthProperties::EPostProcessing& oVal) const override { return CDepthPropertiesImp::GetDefaultPostProcessingMode(oVal); }
        virtual CInuError GetPostProcessingDepthMode(CDepthProperties::EPostProcessing& oVal) const override { return CDepthPropertiesImp::GetPostProcessingDepthMode(oVal); }
        virtual CInuError GetPostProcessingDepthMode(std::map<CDepthProperties::EPostProcessing, bool>& oVal) const override { return CDepthPropertiesImp::GetPostProcessingDepthMode(oVal); }
        virtual CInuError SetDisparityParams(const CDisparityParams& params) override { return CDepthPropertiesImp::SetDisparityParams(params); }
        virtual CInuError GetDisparityParams(CDisparityParams& params) const override { return CDepthPropertiesImp::GetDisparityParams(params); }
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

        INUSTREAMS_API static void SerializeInitParams(
            std::vector<InuDev::byte>& oBuffer,
            EOutputFormat iFormat,
            CImageStream::EPostProcessing iProcessing,
            uint32_t iRegChannelID,
            InuDev::CDepthProperties::EPostProcessing iDepthPProcessing
        );

        INUSTREAMS_API static bool DeserializeInitParams(
            uint32_t iVersionNumber,
            const std::vector<InuDev::byte> iBuffer,
            EOutputFormat& oFormat,
            CImageStream::EPostProcessing& oProcessing,
            uint32_t& oRegChannelID,
            InuDev::CDepthProperties::EPostProcessing oDepthPProcessing
        );

        virtual CInuError GetFrame(std::shared_ptr<const CBaseFrame>& oFrame, unsigned int iTimeout = CBaseStream::FPS_BASED_TIMEOUT) override;
        virtual CInuError Register(CBaseStream::CallbackFunction iCallback, unsigned int iTimeout = CBaseStream::FPS_BASED_TIMEOUT)  override;

    private:

        CInuError Init(
            EOutputFormat iFormat, 
            InuDev::CDepthProperties::EPostProcessing iDepthPProcessing
        );

        virtual CBaseFrameImp* CreateFrame() override { return new CImageFrameImp; }

        uint32_t mRegStreamChannelID = DEFAULT_CHANNEL_ID;
        CImageStream::EPostProcessing mPostProcessingMode = CImageStream::eNone;
    };

    inline void CImageStreamImp::SetRegStreamChannelID(uint32_t iRegStreamChannelID)
    {
        mRegStreamChannelID = iRegStreamChannelID;
    }

    inline void CImageStreamImp::SetPostProcessingMode(CImageStream::EPostProcessing iPostProcessingMode)
    {
        mPostProcessingMode = iPostProcessingMode;
    }
}

#endif
