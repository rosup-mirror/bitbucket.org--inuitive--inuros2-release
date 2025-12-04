#ifndef __IMUSTREAMIMP_H__
#define __IMUSTREAMIMP_H__

#include "General/BaseStreamImp.h"
#include "ImuStreamExt.h"

namespace InuDev 
{

    ////////////////////////////////////////////////////////////////////////
    /// \brief    IMU frame provided by CImuStream
    ///
    /// Role: Data of one IMU frame
    ////////////////////////////////////////////////////////////////////////  
    struct CImuFrameImp : public CBaseFrameImp, public CImuFrame
    {

        INUSTREAMS_API virtual void Serialize(std::vector<byte>& oBuffer, ESerializationType iSerializationType, uint32_t iVersionNumber) const override;
        INUSTREAMS_API virtual size_t Deserialize(const std::vector<InuDev::byte>& iBuffer, CSerializationParams& iSerializationParams) override;

        INUSTREAMS_API virtual CBaseFrameImp* Clone(bool iDeepCopy=true) const override;
        INUSTREAMS_API virtual CBaseFrameImp& Assignment(const CBaseFrameImp& iInput) override;

        INUSTREAMS_API virtual const CBaseFrame& GetFrame() const override { return *this; }
        INUSTREAMS_API virtual CBaseFrame& GetFrame() override { return *this; }



    };

    ///////////////////////////////////////////////////////////////////////
    // \brief Imu stream implementation class 
    // 
    // Role: Represents Imu orientation service of NU3000 Chip
    //
    // Responsibilities: 
    //      1. Implements the abstract methods of CImuStream
    //      
    ///////////////////////////////////////////////////////////////////////

    class CImuStreamImp :  public CBaseStreamImp, public CImuStreamExt
    {
    public:
        CImuStreamImp(std::weak_ptr<CInuSensorImp> iSensor, CIpcMessage::ChannelIDType iChannelID);
        virtual ~CImuStreamImp();

        INUSTREAMS_API static void Serialize(std::vector<byte>& oBuffer, const float& iParams);
        INUSTREAMS_API static bool Deserialize(const std::vector<InuDev::byte>& iBuffer, float& oParams);

        INUSTREAMS_API static void Serialize(std::vector<InuDev::byte>& oBuffer, const std::map<EImuType, std::pair<float, float>>& iParams);
        INUSTREAMS_API static bool Deserialize(const std::vector<InuDev::byte>& iBuffer, std::map<EImuType, std::pair<float, float>>& oParams);

        // Overwrite CImuStreamImp abstract methods:
        // ----------------------------------------
        // Acquire one video image stream
        virtual CInuError         GetFrame(std::shared_ptr<const CImuFrame>& iFrame, unsigned int iTimeout = CBaseStream::FPS_BASED_TIMEOUT) override;            // Cimu data

        // Init/Finalize the service
        virtual CInuError         Init() override;
        virtual CInuError         Terminate() override;

        // Start/Stop video images acquisition 
        virtual CInuError         Start() override;
		virtual CInuError		  Start(bool iActivateImuCalculationIntrinsics) override;
        virtual CInuError         Register(CallbackFunction iCallback, unsigned int iTimeout = CBaseStream::FPS_BASED_TIMEOUT) override;

        virtual CInuError         Stop() override;
        virtual CInuError         GetChannel(uint32_t& oChannelID) override { return eChannelIDInvalid; }
        virtual CInuError         GetChannel(std::string& oChannelID) override { return CBaseStreamImp::GetChannel(oChannelID); }

        virtual const CBaseStream& GetStream() const override { return *this; }
        virtual CBaseStream& GetStream() override { return *this; }
        virtual EStreamState State() const override { return EStreamState(mState); }

        virtual void              SetFrameTimeout(unsigned int iTimeout) override  { mFrameTimeOut = iTimeout; }

        virtual CInuError GetTemperature(float &oTemperature) override;

        virtual CInuError       SetImuParams(const std::map<EImuType, std::pair<float, float>>& ioParams) override;


		virtual CInuError       GetImuParams(std::map<EImuType, std::pair<float, float>>& oParamss) override;

        virtual CInuError OnTheFlyCompensation(bool iActivate)  override;

        virtual CInuError GetFrame(std::shared_ptr<const CBaseFrame>& oFrame, unsigned int iTimeout = CBaseStream::FPS_BASED_TIMEOUT) override;
        virtual CInuError Register(CBaseStream::CallbackFunction iCallback, unsigned int iTimeout = CBaseStream::FPS_BASED_TIMEOUT) override;

    protected:
        // Overwrite CBaseStreamImp abstract methods:
        // ----------------------------------------

        virtual CIpcMessage::EServiceType   GetServiceType() const override { return CIpcMessage::eImu; }

    private:
        virtual CBaseFrameImp* CreateFrame()  override{ return new CImuFrameImp; }

         CallbackFunction     mImuCallback;
        std::unique_ptr<InuCommon::BLock>  mLockObject;
    };
}
#endif 
