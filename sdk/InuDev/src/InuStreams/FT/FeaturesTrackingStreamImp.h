#ifndef __FEATURETRACKINGSTREAMIMP__
#define __FEATURETRACKINGSTREAMIMP__

#include "General/BaseStreamImp.h"
#include "FeaturesTrackingStream.h"
#include "Image/ImageFrameImp.h"

#include <functional>
#include "FeaturesTrackingFrameImp.h"

namespace InuDev
{

    class IMemoryPool;

    class CFeaturesTrackingStreamImp :  public CBaseStreamImp, public CFeaturesTrackingStream
    {
    public:
        CFeaturesTrackingStreamImp(std::weak_ptr<CInuSensorImp> iSensor, CIpcMessage::ChannelIDType iChannelID);
        virtual ~CFeaturesTrackingStreamImp();

        //  image stream
        virtual CInuError         GetFrame(std::shared_ptr<const CFeaturesTrackingFrame>& iFrame, unsigned int iTimeout = CBaseStream::FPS_BASED_TIMEOUT) override;

        // Init/Finalize the service
        virtual CInuError         Init() override;
        virtual CInuError         Init(InuDev::FeaturesTracking::EOutputType iOutputType) override;

        virtual CInuError         Terminate() override;

        // Start/Stop images acquisition
        virtual CInuError         Start() override;
        virtual CInuError         Register(CallbackFunction iCallback, unsigned int iTimeout = CBaseStream::FPS_BASED_TIMEOUT) override;
        virtual CInuError         Stop() override;
        virtual CInuError         GetChannel(uint32_t& oChannelID) override { return CBaseStreamImp::GetChannel(oChannelID); }
        virtual CInuError         GetChannel(std::string& oChannelID) override { return CBaseStreamImp::GetChannel(oChannelID); }

        virtual EStreamState State() const override { return EStreamState(mState); }
        virtual void ReleaseSM(const std::shared_ptr<CIpcMessage> iMessage) override;

        virtual void              SetFrameTimeout(unsigned int iTimeout) override  { mFrameTimeOut = iTimeout; }

        virtual const CBaseStream& GetStream() const override { return *this; }
        virtual CBaseStream& GetStream() override { return *this; }


        // Sets the position of the cropped rectangle upper left corner 
        virtual CInuError SetCroppingROI(uint32_t iStartX, uint32_t iStartY, CCropParams::ECropType iCropType = CCropParams::ECropType::eInternal) override;

        virtual CInuError GetFrame(std::shared_ptr<const CBaseFrame>& oFrame, unsigned int iTimeout = CBaseStream::FPS_BASED_TIMEOUT) override;
        virtual CInuError Register(CBaseStream::CallbackFunction iCallback, unsigned int iTimeout = CBaseStream::FPS_BASED_TIMEOUT) override;

    protected:
        // Overwrite CBaseStreamImp abstract methods:
        // ----------------------------------------
        virtual CIpcMessage::EServiceType   GetServiceType() const override { return CIpcMessage::eFeaturesTracking; }

    private:
        std::shared_ptr<IMemoryPool> mIPCMemoryPool;
        unsigned int mPoolSize;

        void CastingCallbackFunction(std::shared_ptr<CFeaturesTrackingStream> , std::shared_ptr<CFeaturesTrackingFrameImp>,  CInuError);
        virtual CBaseFrameImp* CreateFrame() override { return new CFeaturesTrackingFrameImp; }
    };
}

#endif
