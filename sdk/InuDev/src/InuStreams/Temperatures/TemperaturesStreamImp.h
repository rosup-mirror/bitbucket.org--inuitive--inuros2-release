#ifndef __TEMPERATURE_STREAMIMP_H__
#define __TEMPERATURE_STREAMIMP_H__

#include "General/BaseFrameImp.h"
#include "General/BaseStreamImp.h"
#include "TemperaturesStream.h"

namespace InuDev
{

    ////////////////////////////////////////////////////////////////////////
    /// \brief    Temperature frame provided by CTemperaturesStream
    ///
    /// Role: Data of temperature sensors
    ////////////////////////////////////////////////////////////////////////
    struct CTemperaturesFrameImp
        : public CBaseFrameImp
        , public CTemperaturesFrame
    {
        /// \brief    Constructs empty (zero size) frame
        INUSTREAMS_API CTemperaturesFrameImp();
        INUSTREAMS_API virtual CInuError Init(CTemperaturesFrame::ESensorTemperatureType iType) { return eOK; };

        INUSTREAMS_API virtual void Serialize(std::vector<byte>& oBuffer, ESerializationType iSerializationType, uint32_t iVersionNumber) const override;
        INUSTREAMS_API virtual size_t Deserialize(const std::vector<InuDev::byte>& iBuffer, CSerializationParams& iSerializationParams) override;

        INUSTREAMS_API virtual CBaseFrameImp* Clone(bool iDeepCopy = true) const override;
        INUSTREAMS_API virtual CBaseFrameImp& Assignment(const CBaseFrameImp& iInput) override;

        INUSTREAMS_API virtual const CBaseFrame& GetFrame() const override { return (CBaseFrame&)*this; }
        INUSTREAMS_API virtual CBaseFrame& GetFrame() override { return (CBaseFrame&)*this; }
    };

    ///////////////////////////////////////////////////////////////////////
    // \brief Temperature stream implementation class
    //
    // Responsibilities:
    //      1. Implements the abstract methods of CTemperaturesStream
    //
    ///////////////////////////////////////////////////////////////////////

    class CTemperaturesStreamImp : public CBaseStreamImp, public CTemperaturesStream
    {
    public:
        CTemperaturesStreamImp(std::weak_ptr<CInuSensorImp> iSensor, CIpcMessage::ChannelIDType iChannelID);
        virtual ~CTemperaturesStreamImp();

        INUSTREAMS_API static void Serialize(std::vector<byte>& oBuffer, const float& iParams);
        INUSTREAMS_API static bool Deserialize(const std::vector<InuDev::byte>& iBuffer, float& oParams);

        // Overwrite CTemperaturesStreamImp abstract methods:
        // ----------------------------------------
        // Acquire temperatures frame
        virtual CInuError         GetFrame(std::shared_ptr<const CTemperaturesFrame>& iFrame, unsigned int iTimeout = CBaseStream::FPS_BASED_TIMEOUT) override;

        // Init/Finalize the service
        virtual CInuError         Init() override;
        virtual CInuError         Terminate() override;

        // Start/Stop temperatures acquisition
        virtual CInuError         Start() override;
        virtual CInuError         Register(CallbackFunction iCallback, unsigned int iTimeout = CBaseStream::FPS_BASED_TIMEOUT) override;

        virtual CInuError         Stop() override;
        virtual CInuError         GetChannel(uint32_t& oChannelID) override { return eChannelIDInvalid; }
        virtual CInuError         GetChannel(std::string& oChannelID) override { return CBaseStreamImp::GetChannel(oChannelID); }

        virtual const CBaseStream& GetStream() const override { return *this; }
        virtual CBaseStream& GetStream() override { return *this; }
        virtual EStreamState State() const override { return EStreamState(mState); }

        virtual void              SetFrameTimeout(unsigned int iTimeout) override { mFrameTimeOut = iTimeout; }

        virtual CInuError GetFrame(std::shared_ptr<const CBaseFrame>& oFrame, unsigned int iTimeout = CBaseStream::FPS_BASED_TIMEOUT) override;
        virtual CInuError Register(CBaseStream::CallbackFunction iCallback, unsigned int iTimeout = CBaseStream::FPS_BASED_TIMEOUT) override;
    protected:
        // Overwrite CBaseStreamImp abstract methods:
        // ----------------------------------------

        virtual CIpcMessage::EServiceType   GetServiceType() const override { return CIpcMessage::eTemperatures; }

    private:
        virtual CBaseFrameImp* CreateFrame()  override { return (CBaseFrameImp*)(new CTemperaturesFrameImp()); }

        CallbackFunction		mTemperatureCallback;

        std::unique_ptr<InuCommon::BLock>  mLockObject;
    };
}
#endif
