#ifndef __DEPTH_PROPERTIES_STREAMIMP_H__
#define __DEPTH_PROPERTIES_STREAMIMP_H__

#include "DepthStream.h"
#include "General/BaseStreamImp.h"

namespace InuDev
{
    ///////////////////////////////////////////////////////////////////////
    // \brief Depth stream implementation class
    //
    // Responsibilities:
    //      1. Implements the abstract methods of CDepthProperties
    //
    ///////////////////////////////////////////////////////////////////////

    class CDepthPropertiesImp : 
        public CDepthProperties, 
        public CBaseStreamImp
    {
    public:
        CDepthPropertiesImp(
            std::weak_ptr<CInuSensorImp> iSensor, 
            CIpcMessage::ChannelIDType iChannelID,
            CIpcMessage::EServiceType iServiceType
        );

        virtual ~CDepthPropertiesImp();

        using CBaseStreamImp::Deserialize;

        INUSTREAMS_API static void Serialize(std::vector<InuDev::byte>& oBuffer, const CDisparityParams& iParams, const uint32_t iVersionNumber);
        INUSTREAMS_API static bool Deserialize(const std::vector<InuDev::byte>& iBuffer, CDisparityParams& oParams, const uint32_t iVersionNumber);

        INUSTREAMS_API static void Serialize(std::vector<InuDev::byte>& oBuffer, const CTemporalFilterParams& iParams);
        INUSTREAMS_API static bool Deserialize(const std::vector<InuDev::byte>& iBuffer, CTemporalFilterParams& oParams);

        INUSTREAMS_API static void Serialize(std::vector<InuDev::byte>& oBuffer, const COutlierRemoveParams& iParams);
        INUSTREAMS_API static bool Deserialize(const std::vector<InuDev::byte>& iBuffer, COutlierRemoveParams& oParams);

        INUSTREAMS_API static void Serialize(std::vector<InuDev::byte>& oBuffer, const CHoleFillFilterParams& iParams);
        INUSTREAMS_API static bool Deserialize(const std::vector<InuDev::byte>& iBuffer, CHoleFillFilterParams& oParams);

        INUSTREAMS_API static void Serialize(std::vector<InuDev::byte>& oBuffer, const CStaticTemporalFilterParams& iParams);
        INUSTREAMS_API static bool Deserialize(const std::vector<InuDev::byte>& iBuffer, CStaticTemporalFilterParams& oParams);

        INUSTREAMS_API static void Serialize(std::vector<InuDev::byte>& oBuffer, const CBlobFilterParams& iParams, const uint32_t iVersionNumber);
        INUSTREAMS_API static bool Deserialize(const std::vector<InuDev::byte>& iBuffer, CBlobFilterParams& oParams, const uint32_t iVersionNumber);

        INUSTREAMS_API static void SerializePostProcessingMode(std::vector<InuDev::byte>& oBuffer, uint32_t iModes);
        INUSTREAMS_API static bool DeserializePostProcessingMode(const std::vector<InuDev::byte>& iBuffer, uint32_t& oDepthPostProcessingMode);
        INUSTREAMS_API static void SerializePostProcessingMode(std::vector<InuDev::byte>& oBuffer, const std::map<CDepthProperties::EPostProcessing, bool>& iModes);
        INUSTREAMS_API static bool DeserializePostProcessingMode(const std::vector<InuDev::byte>& iBuffer, std::map<CDepthProperties::EPostProcessing, bool>& oDepthPostProcessingMode);


        // Overwrite CDepthProperties abstract methods:
        // ----------------------------------------
        virtual CInuError GetDefaultPostProcessingMode(EPostProcessing& oPostProcessingMode) const override;
        virtual CInuError GetPostProcessingDepthMode(CDepthProperties::EPostProcessing& oVal) const override;
        virtual CInuError GetPostProcessingDepthMode(std::map<CDepthProperties::EPostProcessing, bool>& oPPModes) const override;

        virtual CInuError SetDisparityParams(const CDisparityParams& params) override;
        virtual CInuError GetDisparityParams(CDisparityParams& params) const override;

        virtual CInuError SetTemporalFilterParams(const CTemporalFilterParams& params) override;
        virtual CInuError GetTemporalFilterParams(CTemporalFilterParams& params) const override;

        virtual CInuError SetOutlierRemoveParams(const COutlierRemoveParams& params) override;
        virtual CInuError GetOutlierRemoveParams(COutlierRemoveParams& params) const override;

        virtual CInuError SetHoleFillParams(const CHoleFillFilterParams& params) override;
        virtual CInuError GetHoleFillParams(CHoleFillFilterParams& params) const override;

        virtual CInuError SetStaticTemporalFilterParams(const CStaticTemporalFilterParams& params) override;
        virtual CInuError GetStaticTemporalFilterParams(CStaticTemporalFilterParams& params) const override;

        virtual CInuError SetBlobFilterParams(const CBlobFilterParams& params) override;
        virtual CInuError GetBlobFilterParams(CBlobFilterParams& params) const override;

        CInuError GetSupportedPostProcessingMode(
            CIpcMessage::EServiceType iServiceType,
            EPostProcessing& oPostProcessingMode
        ) const;

    protected:

        // Overwrite CBaseStreamImp abstract methods:
        // ----------------------------------------
        virtual CIpcMessage::EServiceType GetServiceType() const override { return mServiceType; }

    private:

        CIpcMessage::EServiceType mServiceType;
    };
}
#endif //__DEPTH_PROPERTIES_STREAMIMP_H__
