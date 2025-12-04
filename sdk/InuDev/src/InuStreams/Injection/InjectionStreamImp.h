#ifndef __INPUTSTREAMIMP_H__
#define __INPUTSTREAMIMP_H__

#include "InjectionStream.h"

#include "General/BaseStreamImp.h"
#include "General/GeneralFrameImp.h"
#include "Image/ImageFrameImp.h"

#include <mutex>          // std::mutex, std::unique_lock

namespace InuDev
{
    ///////////////////////////////////////////////////////////////////////
    // \brief Input stream implementation class
    //
    // Role: Represents depth image service of NU4000 Chip
    //
    // Responsibilities:
    //      1. Implements the abstract methods of CInjectionStream
    //
    ///////////////////////////////////////////////////////////////////////

    class CInjectionStreamImp :  public CBaseStreamImp, public CInjectionStream
    {

    public:
        CInjectionStreamImp(std::weak_ptr<CInuSensorImp> iSensor, CIpcMessage::ChannelIDType& channelIDType); //const std::string& iStreamerName);

        virtual ~CInjectionStreamImp();

        // Overwrite CInjectionStream abstract methods:
        // ----------------------------------------

        // Init/Finalize the service
        virtual CInuError Init() override;
		virtual CInuError Init(unsigned int iBufferSize) override;

		virtual CInuError Terminate() override;
        virtual CInuError Start() override;
        virtual CInuError Stop()  override;

        virtual CInuError GetChannel(uint32_t& oChannelID) override { return eChannelIDInvalid; }
        virtual CInuError GetChannel(std::string& oChannelID) override { return CBaseStreamImp::GetChannel(oChannelID); }

        virtual CInuError WriteData(const unsigned char* iBuffer, unsigned int iBufferLen) override;

		virtual CInuError InjectFrame(std::shared_ptr<CImageFrame> iFrame) override;

		virtual CInuError AllocateFrame(std::shared_ptr<CImageFrame>& oFrame, unsigned int iBufferSize = DEFAULT_BUFF_SIZE) override;
		virtual CInuError InjectAllocatedFrame(std::shared_ptr<CImageFrame> iFrame) override;

        virtual const CBaseStream& GetStream() const override;
        virtual CBaseStream& GetStream() override;

        INUSTREAMS_API static void SerializeMetadata(
            std::vector<InuDev::byte>& oBuffer,
            uint64_t iTimestamp,
            uint64_t iDataIndex,
            uint32_t iChunkNum,
            uint32_t iVersionNumber);

        INUSTREAMS_API static bool DeserializeMetadata(
            const std::vector<InuDev::byte>& iBuffer,
            uint64_t& oTimestamp,
            uint64_t& oDataIndex,
            uint32_t& oChunkNum);

    protected:

        virtual CIpcMessage::EServiceType   GetServiceType() const override;

        virtual CInuError GetFrame(std::shared_ptr<const CBaseFrame>& oFrame, unsigned int iTimeout = CBaseStream::FPS_BASED_TIMEOUT) override;
        virtual CInuError Register(CBaseStream::CallbackFunction iCallback, unsigned int iTimeout = CBaseStream::FPS_BASED_TIMEOUT) override;

    private:
		CInuError AllocateFrame(std::shared_ptr<CImageFrame>& oFrame, std::shared_ptr<CImageFrame> iFrame);
		CInuError GetFrame(std::shared_ptr<CImageFrame> iFrame, std::shared_ptr<CImageFrame>& oFrame);
		CInuError InitMemoryPool(unsigned int iBufferSize);
	    CInuError CommitInjection(std::shared_ptr<CImageFrameImp> iFrame);

		virtual CBaseFrameImp* CreateFrame() override;

        // Overwrite CBaseStream abstract methods
        virtual EStreamState State() const override;

        unsigned int    mImagePoolFrameSize;
        std::mutex      mutexWrite;
    };

    inline CIpcMessage::EServiceType   CInjectionStreamImp::GetServiceType() const
    {
        return CIpcMessage::eInjection;
    }

    inline  CBaseFrameImp*  CInjectionStreamImp::CreateFrame()
    {
        return new CGeneralFrameImp;
    }

   inline  const CBaseStream& CInjectionStreamImp::GetStream() const
   {
       return *this;
   }

   inline  CBaseStream& CInjectionStreamImp::GetStream()
   {
       return *this;
   }

   inline EStreamState CInjectionStreamImp::State() const
   {
       return mState;
   }
}

#endif// __INPUTSTREAMIMP_H__
