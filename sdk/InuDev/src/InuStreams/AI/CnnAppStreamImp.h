#ifndef __CNNAPPSTREAMIMP_H__
#define __CNNAPPSTREAMIMP_H__

#include "CnnAppFrame.h"
#include "CnnAppStream.h"
#include "General/BaseGeneralFrameImp.h"
#include "General/BaseStreamImp.h"

namespace  InuDev
{
    ////////////////////////////////////////////////////////////////////////
    /// \brief    Detected Cnn app frames provided by CCnnAppStream
    ///
    /// Role: Implementation of CBaseFrameImp and CObjectsDetectionFrame interfaces
    ////////////////////////////////////////////////////////////////////////  
    struct CCnnAppFrameImp : public CCnnAppFrame, public CBaseGeneralFrameImp
    {
        friend class CObjectsDetectionFilter;
        friend class CClassificationFilter;
        friend class CSegmentationFilter;
        friend class CYolactFilter;
        friend class CPoseDetectionFilter;
        friend class CFaceRecognitionFilter;
        friend class CHandDetectionFilter;

        /// \brief    Constructs empty (zero size) frame
        INUSTREAMS_API CCnnAppFrameImp() : CCnnAppFrame() {}

        INUSTREAMS_API virtual ~CCnnAppFrameImp() {}

        /// \brief    Constructs frame with buffer with size iBufferSize
        INUSTREAMS_API CCnnAppFrameImp(uint32_t iBufferSize) : CCnnAppFrame(iBufferSize) {}

        INUSTREAMS_API virtual void Serialize(std::vector<byte>& oBuffer, ESerializationType iSerializationType, uint32_t iVersionNumber) const override;
        INUSTREAMS_API virtual size_t Deserialize(const std::vector<InuDev::byte>& iBuffer, CSerializationParams& iSerializationParams) override;

        INUSTREAMS_API virtual CBaseFrameImp* Clone(bool iDeepCopy=true) const override;
        INUSTREAMS_API virtual CBaseFrameImp& Assignment(const CBaseFrameImp& iInput) override;

        INUSTREAMS_API virtual const CBaseFrame& GetFrame() const override { return *this; }
        INUSTREAMS_API virtual CBaseFrame& GetFrame() override { return *this; }

        INUSTREAMS_API virtual void Clear() override;
    };

    ////////////////////////////////////////////////////////////////////////
    /// \brief    Objects Detection implemented by CNN
    ///
    /// Role: Finds all objects detected by executed CNN
    ///
    /// Responsibilities: 
    ///      1. Implementation of CBaseStreamImp interface
    ///      2. Implementation of CBaseStreamImp CObjectsDetectionStream interface
    ///
    ////////////////////////////////////////////////////////////////////////
    class CCnnAppStreamImp : public CBaseStreamImp, public CCnnAppStream
    {

    public:

        CCnnAppStreamImp(std::weak_ptr<CInuSensorImp> iSensor, CIpcMessage::ChannelIDType iChannelID);
        virtual ~CCnnAppStreamImp();

        virtual CInuError Init() override;

        virtual CInuError Init(CCnnAppFrame::EOutputType iType) override;

        virtual CInuError Terminate() override;

        virtual CInuError Start() override;

        /// \brief    Start with default params or provide network path(*.bin) and function name in graph(advanced users).
        virtual CInuError Start(std::string iNetworkPath, std::string iNetworkFunctionName = std::string()) override;

        virtual CInuError Stop() override;

        virtual CInuError GetChannel(uint32_t& oChannelID) override { return CBaseStreamImp::GetChannel(oChannelID); }
        virtual CInuError GetChannel(std::string& oChannelID) override { return CBaseStreamImp::GetChannel(oChannelID); }

        virtual CInuError Register(CallbackFunction iCallback, unsigned int iTimeout = CBaseStream::FPS_BASED_TIMEOUT) override;

        virtual CInuError GetFrame(std::shared_ptr<const CCnnAppFrame>& iCnnAppFrame, unsigned int iTimeout = CBaseStream::FPS_BASED_TIMEOUT) override;

        virtual EStreamState State() const override { return EStreamState(mState); }

        virtual void SetFrameTimeout(unsigned int iTimeout) override { mFrameTimeOut = iTimeout; }

        virtual const CBaseStream& GetStream() const override { return *this; }
        virtual CBaseStream& GetStream() override { return *this; }

        INUSTREAMS_API static CInuError DeserializeParams(std::string& iFirstParam, std::string& iSecondParam, const std::vector<InuDev::byte>& iBuffer);
        INUSTREAMS_API static CInuError SerializeParams(std::vector<InuDev::byte>& oBuffer, const std::string& oFirstParam, const std::string& oSecondParam);

        INUSTREAMS_API static CInuError DeserializeSegmentationLabels(std::map<uint32_t, std::string>& iSegmentationLabels, const std::vector<InuDev::byte>& iBuffer);
        INUSTREAMS_API static CInuError SerializeSegmentationLabels(std::vector<InuDev::byte>& oBuffer, const std::map<uint32_t, std::string>& oSegmentationLabels);

        INUSTREAMS_API static CInuError DeserializeFacesVector(std::vector<std::string>& oFacesVector, const std::vector<InuDev::byte>& iBuffer);
        INUSTREAMS_API static CInuError SerializeFacesVector(std::vector<InuDev::byte>& oBuffer, const std::vector<std::string>& oFacesVector);
        
        INUSTREAMS_API static CInuError DeserializeGetImageChannel(uint32_t& oChannelID, const std::vector<InuDev::byte>& iBuffer);
        INUSTREAMS_API static CInuError SerializeGetImageChannel(std::vector<InuDev::byte>& oBuffer, const uint32_t& oChannelID);

        virtual CInuError GetSegmentationLabels(std::map<uint32_t, std::string>& oSegmentationLabels) override;
        virtual CInuError EnrollPerson(const std::string& iName) override;
        virtual CInuError DeletePerson(const std::string& iName) override;
        virtual CInuError GetListOfFaces(std::vector<std::string>& oNames) override;
        virtual CInuError GetImageChannel(uint32_t& oChannelID) override;
        
        virtual CInuError GetFrame(std::shared_ptr<const CBaseFrame>& oFrame, unsigned int iTimeout = CBaseStream::FPS_BASED_TIMEOUT) override;
        virtual CInuError Register(CBaseStream::CallbackFunction iCallback, unsigned int iTimeout = CBaseStream::FPS_BASED_TIMEOUT)  override;

    protected:
        virtual CIpcMessage::EServiceType   GetServiceType() const override { 
            if (mChannelID.FWchannelID == "-1")
                return CIpcMessage::eCnnAppInjection;
            else
                return CIpcMessage::eCnnApp;
        }
    private:

        virtual CBaseFrameImp* CreateFrame() override { return new CCnnAppFrameImp; }
        
    };
}

#endif 

