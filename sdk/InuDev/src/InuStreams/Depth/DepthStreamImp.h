#ifndef __DEPTHSTREAMIMP_H__
#define __DEPTHSTREAMIMP_H__

#include "DepthStream.h"
#include "DepthPropertiesImp.h"

namespace InuDev
{
    ///////////////////////////////////////////////////////////////////////
    // \brief Depth stream implementation class
    //
    // Role: Represents depth image service of NU3000 Chip
    //
    // Responsibilities:
    //      1. Implements the abstract methods of CDepthStream
    //
    ///////////////////////////////////////////////////////////////////////
    class CDepthStreamImp :  
        public CDepthStream,
        public CDepthPropertiesImp
    {
    public:
        CDepthStreamImp(std::weak_ptr<CInuSensorImp> iSensor, CIpcMessage::ChannelIDType iChannelID);

        virtual ~CDepthStreamImp();
        // Overwrite CDepthStream abstract methods:
        // ----------------------------------------
        // Acquire one depth image stream
        virtual CInuError GetFrame(std::shared_ptr<const CImageFrame>& iFrame, unsigned int iTimeout = CBaseStream::FPS_BASED_TIMEOUT) override;

        // Init/Finalize the service
        virtual CInuError Init() override;
        virtual CInuError Start(bool iStartSensorControl) override;
        virtual CInuError StartMipi() override;
        virtual CInuError StopMipi() override;
        virtual CInuError Terminate() override;

        // Start/Stop depth images acquisition
        virtual CInuError Start() override;
        virtual CInuError Register(CallbackFunction iCallback, unsigned int iTimeout = CBaseStream::FPS_BASED_TIMEOUT) override;

        virtual CInuError Stop() override ;
        virtual CInuError GetChannel(uint32_t& oChannelID) override { return CBaseStreamImp::GetChannel(oChannelID); }
        virtual CInuError GetChannel(std::string& oChannelID) override { return CBaseStreamImp::GetChannel(oChannelID); }

        virtual void SetFrameTimeout(unsigned int iTimeout) override  { mFrameTimeOut = iTimeout; }

        //Extended methods
        // --------------
        /// \brief    Service initialization.
        ///
        /// Shall be invoked once before starting frames acquisition.
        /// \param[in] iProcessing    PostProcessing algorithms that should be invoked.
        /// \param[in] iRegChannelID     Register Channel ID - in the case of  eRegisteredImage only
        /// \return InuDev::CInuError    Error code, InDev::eOK if operation successfully completed.
        virtual CInuError Init(EOutputFormat iFormat, 
            EPostProcessing iProcessing,
            unsigned int iRegChannelID
        ) ;
        virtual CInuError Init(
            EOutputFormat iFormat,
            EPostProcessing iProcessing = EPostProcessing::eDefaultPP
        ) override;

        //Sets parameters for the filters
        virtual CInuError  SetDisplayParams(const CDepthFilterParams& params) override;
        virtual CInuError  GetDisplayParams(CDepthFilterParams& params) override;

        using CBaseStreamImp::Deserialize;

        INUSTREAMS_API static void Serialize(std::vector<InuDev::byte>& oBuffer, const CDepthFilterParams& iParams);
        INUSTREAMS_API static bool Deserialize(const std::vector<InuDev::byte>& iBuffer, CDepthFilterParams& oParams);

        virtual const CBaseStream& GetStream() const override { return *this; }
        virtual CBaseStream& GetStream() override { return *this; }

        virtual void ReleaseSM(const std::shared_ptr<CIpcMessage> iMessage) override;

        virtual EStreamState State() const override { return EStreamState(mState); }

		/// \brief  ServiceAcquisition state information
		/// \return true if IsStreaming on.
     	virtual bool IsStreaming() const  override { return mIsStreaming; };

       /// \brief    Moves the cropping region of interest in runtime
        ///
        /// Enables to move the region of interest rectangle that was set using the InuSensor::SetChannelCropping before starting the device.
        /// In case InuSensor::SetChannelCropping wasn't called the operation will fail.
        /// Moving the rectangle outside the bouderies of the viewable area will cause the image to freeze.
        /// \param[in] uint32_t iStartX, uint32_t iStartY: sets the position of the upper left corner of the rectangle
        /// \return CInuError
        virtual CInuError SetCroppingROI(uint32_t iStartX, uint32_t iStartY, CCropParams::ECropType iCropType = CCropParams::ECropType::eInternal) override;

        INUSTREAMS_API static void SerializeInitParams(
            std::vector<InuDev::byte>& oBuffer,
            CDepthStream::EOutputFormat iFormat,
            CDepthProperties::EPostProcessing iProcessing,
            uint32_t iRegChannelID
        );

        INUSTREAMS_API static bool DeserializeInitParams(
            const std::vector<InuDev::byte>& iBuffer,
            CDepthStream::EOutputFormat& oFormat,
            CDepthProperties::EPostProcessing& oProcessing,
            uint32_t& oRegChannelID,
            bool& oYUVformat,
            bool& oOutputWithConfidence,
            uint32_t iVersion
        );
        
        virtual CInuError GetSupportedPostProcessingMode(CDepthProperties::EPostProcessing& oVal) const  override { return CDepthPropertiesImp::GetSupportedPostProcessingMode(CIpcMessage::eDepth, oVal); }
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

        virtual CInuError GetFrame(std::shared_ptr<const CBaseFrame>& oFrame, unsigned int iTimeout = CBaseStream::FPS_BASED_TIMEOUT) override;
        virtual CInuError Register(CBaseStream::CallbackFunction iCallback, unsigned int iTimeout = CBaseStream::FPS_BASED_TIMEOUT) override;

    private:

        virtual CBaseFrameImp* CreateFrame() override;
    };
}
#endif
