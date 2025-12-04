#ifndef __POINT_CLOUD_FRAME_IMP__
#define __POINT_CLOUD_FRAME_IMP__

#include "StreamsExport.h"

#include "PointCloudFrame.h"
#include "General/BaseGeneralFrameImp.h"

#include "SerializableImpl.h"

#include <map>

namespace InuDev
{
    ///////////////////////////////////////////////////////////////////////
    // Class: CPointCloudFrameImp
    // Role: Represents PointCloud (Frame) which is used internally by IAF
    // Inherits:
    //      CPointCloudStream - Stream which represents image and exported by IAF API
    //      CBaseGeneralFrameImp - Interface for serialization of IAF stream
    //      IShMemoryContainer - Interface for Shared memory management
    // Responsibilities:
    //      1. Knows the Point Cloud format
    // Comments:
    ///////////////////////////////////////////////////////////////////////


    class CPointCloudFrameImp :
        public CPointCloudFrame,
        public CBaseGeneralFrameImp
    {

    public:
        struct CPointCloudFrameParams
        {
            CPointCloudFrameParams()
                : ChannelId(0)
                , FrameStart(0)
                , FrameSize(0)
            {}

            unsigned short  ChannelId;
            unsigned short  FrameStart;
            unsigned short  FrameSize;
        };


        // Constructors
        // ------------
        CPointCloudFrameImp(){}

        CPointCloudFrameImp(
            unsigned int iNumOfPoints,
            CPointCloudFrame::EFormat iFormat)
            : CPointCloudFrame(iNumOfPoints, iFormat) {}

        /// \brief    Destructor.
        virtual ~CPointCloudFrameImp(){}

        using CPointCloudFrame::GetNumOfPoints;

        INUSTREAMS_API virtual void Serialize(std::vector<InuDev::byte>& oBuffer, ESerializationType iSerializationType, uint32_t iVersionNumber) const override;
        INUSTREAMS_API virtual size_t Deserialize(const std::vector<InuDev::byte>& iBuffer, CSerializationParams& iSerializationParams) override;

        INUSTREAMS_API virtual CBaseFrameImp*    Clone(bool iDeepCopy=true) const override;
        virtual CBaseFrameImp&    Assignment(const CBaseFrameImp& iInput) override;

        virtual const CBaseFrame& GetFrame() const  override;
        virtual CBaseFrame& GetFrame() override;

        void SetNumOfPoints(unsigned int iNumOfPoints);
        void SetFormat(CPointCloudFrame::EFormat iFormat);

        void SetExposureParams(std::map<uint32_t, CExposureParams>& iExposureParams);
        void SetExposureParams(const std::map<uint16_t, CExposureParams>& iExposureParams);

        void ReplaceExposureParams(const std::map<uint16_t, CExposureParams>&  iExposureParams);

        void AddExposureParams(const std::map<uint16_t, CExposureParams>& oExposureParams);

        std::vector<std::pair<uint32_t, uint32_t>>& GetTheSegements() { return mSegments; }

        static void Serialize(std::vector<InuDev::byte>& oBuffer, const CPointCloudFrameParams& iParams);
        static bool Deserialize(const std::vector<InuDev::byte>& iBuffer, CPointCloudFrameParams& oParams, size_t& pos);

    protected:
        using CPointCloudFrame::mFormat;;
        using CPointCloudFrame::mNumOfPoints;
        using CPointCloudFrame::mExposureParams;

        bool  DeserializeExposureParams(const std::vector<InuDev::byte>& iBuffer, size_t& pos);
        char* SerializeExposureParams(char* place, uint32_t iVersion) const;
    };

    inline void CPointCloudFrameImp::AddExposureParams(const std::map<uint16_t, CExposureParams>& oExposureParams)
    {
        mExposureParams = oExposureParams;
    }

    inline void CPointCloudFrameImp::SetExposureParams(std::map<uint32_t, CExposureParams>& iExposureParams)
    {
        mExposureParams.clear();
        for (auto &elem : iExposureParams)
        {
            std::pair<uint16_t, CExposureParams> tempPair = std::make_pair(elem.first, elem.second);
            mExposureParams.insert(tempPair);
        }
    }

    inline void CPointCloudFrameImp::SetExposureParams(const std::map<uint16_t, CExposureParams>& iExposureParams)
    {
        mExposureParams.clear();
        for (auto &elem : iExposureParams)
        {
            std::pair<uint16_t, CExposureParams> tempPair = std::make_pair(elem.first, elem.second);
            mExposureParams.insert(tempPair);
        }
    }


    inline void CPointCloudFrameImp::ReplaceExposureParams(const std::map<uint16_t, CExposureParams>& iExposureParams)
    {
        mExposureParams = iExposureParams;
    }

    inline const CBaseFrame& CPointCloudFrameImp::GetFrame() const
    {
        return *this;
    }

    inline CBaseFrame& CPointCloudFrameImp::GetFrame()
    {
        return *this;
    }

    inline void CPointCloudFrameImp::SetNumOfPoints(unsigned int iNumOfPoints)
    {
        mNumOfPoints = iNumOfPoints;
    }

    inline void CPointCloudFrameImp::SetFormat(CPointCloudFrame::EFormat iFormat)
    {
        mFormat = iFormat;
    }

    inline CBaseFrameImp&  CPointCloudFrameImp::Assignment(const CBaseFrameImp& iInput)
    {
        return CPointCloudFrameImp::operator=((const CPointCloudFrameImp&)iInput);
    }
}
#endif
