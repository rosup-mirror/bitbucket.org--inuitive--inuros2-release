#ifndef __UserDefinedStreamIMP_H__
#define __UserDefinedStreamIMP_H__

#include "General/BaseStreamImp.h"
#include "UserDefinedStream.h"
#include "Image/ImageFrameImp.h"

#include <functional>
#include "General/GeneralFrameImp.h"

namespace InuDev
{
    class IMemoryPool;

    class CUserDefinedStreamImp :  public CBaseStreamImp, public CUserDefinedStream
    {
    public:
        CUserDefinedStreamImp(std::weak_ptr<CInuSensorImp> iSensor, CIpcMessage::ChannelIDType iChannelID);
        virtual ~CUserDefinedStreamImp();

        //  image stream
        virtual CInuError         GetFrame(std::shared_ptr<const CGeneralFrame>& iFrame, unsigned int iTimeout = CBaseStream::FPS_BASED_TIMEOUT) override;

        // Init/Finalize the service
        virtual CInuError         Init() override;

        virtual CInuError         Terminate() override;

        // Start/Stop images acquisition
        virtual CInuError         Start() override;
        virtual CInuError         Register(CallbackFunction iCallback, unsigned int iTimeout = CBaseStream::FPS_BASED_TIMEOUT) override;
        virtual CInuError         Write(const unsigned char* iBuffer, unsigned int iBufferLen)override;
        virtual CInuError         Control(const unsigned char* iBuffer, unsigned int iBufferLen)override;
        virtual CInuError         Stop() override;
        virtual CInuError         GetChannel(uint32_t& oChannelID) override { return eChannelIDInvalid; }
        virtual CInuError         GetChannel(std::string& oChannelID) override { return CBaseStreamImp::GetChannel(oChannelID); }

        virtual EStreamState State() const override { return EStreamState(mState); }

        virtual void              SetFrameTimeout(unsigned int iTimeout) override  { mFrameTimeOut = iTimeout; }

        virtual const CBaseStream& GetStream() const override { return *this; }
        virtual CBaseStream& GetStream() override { return *this; }

        virtual void ReleaseSM(const std::shared_ptr<CIpcMessage> iMessage) override;

        virtual CInuError WriteData(const std::string& iStreamer, const CImageDescriptor& iImageDescriptor, const unsigned char* iBuffer, unsigned int iBufferLen, int32_t iFrameId) override;

        virtual CInuError GetFrame(std::shared_ptr<const CBaseFrame>& oFrame, unsigned int iTimeout = CBaseStream::FPS_BASED_TIMEOUT) override;
        virtual CInuError Register(CBaseStream::CallbackFunction iCallback, unsigned int iTimeout = CBaseStream::FPS_BASED_TIMEOUT) override;

    protected:
        // Overwrite CBaseStreamImp abstract methods:
        // ----------------------------------------
        virtual CIpcMessage::EServiceType   GetServiceType() const override { return CIpcMessage::eUserDefined; }

        CInuError WriteGeneralUserDefinedFrame(const unsigned char* iBuffer, unsigned int iBufferLen, CIpcMessage::EOperationType msgCode, int32_t iFrameId = -1, const std::string& iStreamer = std::string(), const CImageDescriptor& iImageDescriptor = CImageDescriptor());

    private:

        //  void CopyGeneralFrameImp2AuxFrame(const CGeneralFrameImp& iGeneralStream, CAuxFrame& iFrame, size_t iSize) const;
        std::shared_ptr<IMemoryPool> mIPCMemoryPool;
        unsigned int mPoolSize;
        //  CallbackFunction        mActualCallback;

        void CastingCallbackFunction(std::shared_ptr<CUserDefinedStream>, std::shared_ptr<CGeneralFrameImp>, CInuError);
        virtual CBaseFrameImp* CreateFrame() override { return new CGeneralFrameImp; }

    };

}

#endif
