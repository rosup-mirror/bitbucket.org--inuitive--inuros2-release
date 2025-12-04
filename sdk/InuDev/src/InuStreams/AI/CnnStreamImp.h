#ifndef __CNNSTREAMIMP_H__
#define __CNNSTREAMIMP_H__

#include "CnnStream.h"
#include "General/BaseStreamImp.h"
#include "CnnFrameImp.h"
namespace  InuDev
{

    ////////////////////////////////////////////////////////////////////////
    /// \brief   General CNN
    ///
    /// Role: execute CNN on target
    ///
    /// Responsibilities:
    ///      1. Implementation of CBaseStreamImp interface
    ///      2. Implementation of CBaseStreamImp CCnnStream interface
    ///
    ////////////////////////////////////////////////////////////////////////
    class CCnnStreamImp : public CBaseStreamImp, public CCnnStream
    {

    public:

        CCnnStreamImp(std::weak_ptr<CInuSensorImp> iSensor, const std::string& iChannelID) :
            CBaseStreamImp(iSensor, iChannelID), CCnnStream(), mPoolSize(0) {}

        virtual ~CCnnStreamImp();

        virtual CInuError Init() override;

        virtual CInuError Terminate() override;

        virtual CInuError Start() override;

        virtual CInuError Stop() override;

        virtual CInuError GetChannel(uint32_t& oChannelID) override { return CBaseStreamImp::GetChannel(oChannelID); }
        virtual CInuError GetChannel(std::string& oChannelID) override { return CBaseStreamImp::GetChannel(oChannelID); }

        virtual CInuError Register(CallbackFunction iCallback, unsigned int iTimeout = CBaseStream::FPS_BASED_TIMEOUT) override;

        virtual CInuError GetFrame(std::shared_ptr<const CCnnFrame>& iObjectsDetectionFrame, unsigned int iTimeout = CBaseStream::FPS_BASED_TIMEOUT) override;

        virtual EStreamState State() const override { return EStreamState(mState); }

        virtual void SetFrameTimeout(unsigned int iTimeout) override  { mFrameTimeOut = iTimeout; }

        virtual void ReleaseSM(const std::shared_ptr<CIpcMessage> iMessage) override;

        virtual const CBaseStream& GetStream() const override { return *this; }
        virtual CBaseStream& GetStream() override { return *this; }

        virtual CInuError StartNetwork(const std::string& iNetworkID, const std::string& iNetworkNodeName) override;

        virtual CInuError StopNetwork() override;

        virtual CInuError WriteData(const std::string& iStreamer, const CCnnImageDescriptor& iImageDescriptor, const unsigned char* iBuffer, unsigned int iBufferLen, int32_t iFrameId) override;

        INUSTREAMS_API static CInuError DeserializeStartParams(std::string& iNetworkID, std::string& iNetworkNodeName, const std::vector<InuDev::byte>& iBuffer);
        INUSTREAMS_API static CInuError SerializeStartParams(std::vector<InuDev::byte>& oBuffer, const std::string& iNetworkID, const std::string& iNetworkNodeName);

        virtual CInuError GetFrame(std::shared_ptr<const CBaseFrame>& oFrame, unsigned int iTimeout = CBaseStream::FPS_BASED_TIMEOUT) override;
        virtual CInuError Register(CBaseStream::CallbackFunction iCallback, unsigned int iTimeout = CBaseStream::FPS_BASED_TIMEOUT) override;

    protected:

        CInuError WriteGeneralCnnFrame(const std::string& iStreamer, const CCnnImageDescriptor& iImageDescriptor, const unsigned char* iBuffer,
            unsigned int iBufferLen, CIpcMessage::EOperationType msgCode, int32_t iFrameId);
        virtual CIpcMessage::EServiceType   GetServiceType() const override { return CIpcMessage::eCnn; }

    private:
        virtual CBaseFrameImp* CreateFrame() override { return new CCnnFrameImp; }
        std::shared_ptr<IMemoryPool> mIPCMemoryPool;
        unsigned int mPoolSize;

    };

}

#endif
