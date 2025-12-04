#ifndef __STEREOIMAGESTREAMIMP_H__
#define __STEREOIMAGESTREAMIMP_H__

#include "IShMemoryContainer.h"
#include "General/BaseStreamImp.h"
#include "StereoImageStream.h"
#include "Image/ImageFrameImp.h"

#include <functional>

namespace InuDev
{
    ////////////////////////////////////////////////////////////////////////
    /// \brief    Head frame provided by CHeadStream
    ///
    /// Role: Data of one head frame
    ////////////////////////////////////////////////////////////////////////
    struct CStereoImageFrameImp : public CBaseFrameImp, public CStereoImageFrame,  public IShMemoryContainer
    {
        INUSTREAMS_API CStereoImageFrameImp(unsigned int iWidth, unsigned int iHeight,unsigned int iImageWidth, unsigned int iImageHeight, unsigned short iStartX, unsigned short iStartY, unsigned int  iFormat, int iMasterSide = -1);
        INUSTREAMS_API CStereoImageFrameImp();

        INUSTREAMS_API virtual ~CStereoImageFrameImp();


#ifndef _MSC_VER
        CStereoImageFrameImp& operator=(const CStereoImageFrameImp&) = default;
#endif
        INUSTREAMS_API virtual void Serialize(std::vector<byte>& oBuffer, ESerializationType iSerializationType, uint32_t iVersionNumber) const override;

        INUSTREAMS_API virtual size_t Deserialize(const std::vector<InuDev::byte>& iBuffer, CSerializationParams& iSerializationParams) override;


        INUSTREAMS_API virtual CBaseFrameImp* Clone(bool iDeepCopy=true) const override;
        INUSTREAMS_API virtual CBaseFrameImp& Assignment(const CBaseFrameImp& iInput) override;

        INUSTREAMS_API void SetLeftFrame(CImageFrameImp* input);
        INUSTREAMS_API void SetRightFrame(CImageFrameImp* input);

        INUSTREAMS_API const CImageFrameImp*   GetLeftFrameImp() const;
        INUSTREAMS_API CImageFrameImp*   GetLeftFrameImp();
        INUSTREAMS_API const CImageFrameImp*   GetRightFrameImp() const;
        INUSTREAMS_API CImageFrameImp*   GetRightFrameImp();

        INUSTREAMS_API virtual void SetInternalBuffer(CSharedMemoryBlockContainer& iSmContainer) override;

        INUSTREAMS_API virtual const CSharedMemoryBlockContainer& GetInternalBuffer() const override;

        INUSTREAMS_API virtual const CBaseFrame& GetFrame() const override { return *this; }
        INUSTREAMS_API virtual CBaseFrame& GetFrame() override { return *this; }

        INUSTREAMS_API virtual  void CopyImageValues(const CStereoImageFrameImp& iOriginal);
        INUSTREAMS_API virtual  CInuError CopyImageValuesToInterleave(const CStereoImageFrameImp& iOriginal, uint32_t iLeftSensorID, uint32_t iRightSensorID);

        CSharedMemoryBlockContainer mSmContainer;

        INUSTREAMS_API virtual void ReleaseBuffer(const std::string& iSharedMemoryName) override;

        virtual void HoldOnBuffer() override
        {
            CSharedMemoryPoolBlockData* headerData = (CSharedMemoryPoolBlockData*)((InuDev::byte*)mSmContainer.mPtr - mSmContainer.mOffset - SM_HEADER_SIZE);
            headerData->mPoolBlocksData[size_t(mSmContainer.mBlockCount)].mClientUsageCount += 1;
        }

        std::string  GetSharedMemoryName() const { return mSmContainer.mName; }

    protected:
        /// \brief    Identifies the master sensor either left or right or -1 if not defined.
        int32_t mMasterSide;

        char* SerializeSharedMemoryContainer(char* place, uint32_t nameSize, uint32_t iVersionNumber) const;
        char* SerializeFullFrame(char* place, int leftSize, int rightSize) const;
        size_t DeserializeFull(int leftSize, const std::vector<InuDev::byte>& iBuffer, size_t pos, unsigned int width, unsigned int height, unsigned int imageWidth, unsigned int imageHeight, unsigned short startX,unsigned short startY, unsigned int format, int rightSize);

        size_t DeserializeFromSharedMemory(const std::vector<InuDev::byte>& iBuffer, size_t pos, int leftSize, unsigned int width, unsigned int height, unsigned int imageWidth, unsigned int imageHeight, unsigned short startX,unsigned short startY, unsigned int format, int rightSize, CSerializationParams& iSerializationParams);

        void PopulateFrameFromSerialize(CImageFrame*& frame, unsigned char* tempData, unsigned int width, unsigned int height,unsigned int imageWidth, unsigned int imageHeight, unsigned short iStartX, unsigned short iStartY, unsigned int format, bool iOwnData = true);

    private:

        virtual std::shared_ptr<CBaseFrameImp> CreateFrame()  { return nullptr; }

    };

    ///////////////////////////////////////////////////////////////////////
    // Class: CStereoImageStreamImp
    // Role: Represents depth image service of NU3000 Chip
    // Inherits: CStereoImageStream - Abstract class of Video Image Service
    //           CBaseStreamImp - Common behavior of all Chip services
    // Responsibilities:
    //      1. Implements the abstract methods of CStereoImageStream
    // Comments:
    ///////////////////////////////////////////////////////////////////////
    class CStereoImageStreamImp :  public CBaseStreamImp, public CStereoImageStream
    {
    public:
        CStereoImageStreamImp(std::weak_ptr<CInuSensorImp> iSensor, CIpcMessage::ChannelIDType iChannelID);
        virtual ~CStereoImageStreamImp();
        // Overwrite CStereoImageStream abstract methods:
        // ----------------------------------------
        // Acquire one video image stream
        virtual CInuError         GetFrame(std::shared_ptr<const CStereoImageFrame>& iFrame, unsigned int iTimeout = CBaseStream::FPS_BASED_TIMEOUT) override;

        // Init/Finalize the service
        virtual CInuError         Init() override;
        virtual CInuError         Init(EOutputFormat iOutputType) override;

        virtual CInuError         Terminate() override;

        // Start/Stop video images acquisition
        virtual CInuError         Start() override;
        virtual CInuError         Start(bool iStartSensorControl) override;
        virtual CInuError         StartMipi() override;
        virtual CInuError         StopMipi() override;
        virtual CInuError         Register(CallbackFunction iCallback, unsigned int iTimeout = CBaseStream::FPS_BASED_TIMEOUT) override;

        virtual CInuError         Stop() override;
        virtual CInuError         GetChannel(uint32_t& oChannelID) override { return CBaseStreamImp::GetChannel(oChannelID); }
        virtual CInuError         GetChannel(std::string& oChannelID) override { return CBaseStreamImp::GetChannel(oChannelID); }

        using CBaseStreamImp::Deserialize;

        virtual const CBaseStream& GetStream() const override { return *this; }
        virtual CBaseStream& GetStream() override { return *this; }

        virtual EStreamState State() const override { return EStreamState(mState); }

        virtual void              SetFrameTimeout(unsigned int iTimeout) override  { mFrameTimeOut = iTimeout; }

        virtual void ReleaseSM(const std::shared_ptr<CIpcMessage> iMessage) override;

        // Sets the position of the cropped rectangle upper left corner
        virtual CInuError SetCroppingROI(uint32_t iStartX, uint32_t iStartY, CCropParams::ECropType iCropType = CCropParams::ECropType::eInternal) override;

        virtual CInuError GetFrame(std::shared_ptr<const CBaseFrame>& oFrame, unsigned int iTimeout = CBaseStream::FPS_BASED_TIMEOUT) override;
        virtual CInuError Register(CBaseStream::CallbackFunction iCallback, unsigned int iTimeout = CBaseStream::FPS_BASED_TIMEOUT) override;

    protected:
        // Overwrite CBaseStreamImp abstract methods:
        // ----------------------------------------
        virtual CIpcMessage::EServiceType   GetServiceType() const override { return CIpcMessage::eVideo; }

    private:

        virtual CBaseFrameImp* CreateFrame() override { return new CStereoImageFrameImp;}


    };

    inline const CImageFrameImp* CStereoImageFrameImp::GetLeftFrameImp() const
    {
#ifdef __clang__
        // Unexpected behavior in Android API 27- the dynamic_cast fails
        return reinterpret_cast<const CImageFrameImp*>(mLeftFrame);
#else
        return dynamic_cast<const CImageFrameImp*>(mLeftFrame);
#endif
    }

    inline CImageFrameImp* CStereoImageFrameImp::GetLeftFrameImp()
    {
#ifdef __clang__
        // Unexpected behavior in Android API 27- the dynamic_cast fails
        return reinterpret_cast<CImageFrameImp*>(mLeftFrame);
#else
        return dynamic_cast<CImageFrameImp*>(mLeftFrame);
#endif
    }

    inline const CImageFrameImp* CStereoImageFrameImp::GetRightFrameImp() const
    {
#ifdef __clang__
        // Unexpected behavior in Android API 27- the dynamic_cast fails
        return reinterpret_cast<const CImageFrameImp*>(mRightFrame);
#else
        return dynamic_cast<const CImageFrameImp*>(mRightFrame);
#endif
    }

    inline CImageFrameImp* CStereoImageFrameImp::GetRightFrameImp()
    {
#ifdef __clang__
        // Unexpected behavior in Android API 27- the dynamic_cast fails
        return reinterpret_cast<CImageFrameImp*>(mRightFrame);
#else
        return dynamic_cast<CImageFrameImp*>(mRightFrame);
#endif
    }

}

#endif
