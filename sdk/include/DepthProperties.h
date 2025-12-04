
/*
* File - DepthProperties.h
*
* This file is part of the Inuitive SDK
*
* Copyright (C) 2014-2025 All rights reserved to Inuitive
*
*/
#ifndef __DEPTH_PARAMS_H__
#define __DEPTH_PARAMS_H__

#include <map>

namespace InuDev
{
    struct CDisparityParams
    {
        ///<  All pixels in the Region 1 area with lower confidence value should be set to invalid, should be used in Host disparity2depth algorithm.
        uint8_t     ConfidenceThresholdRegion1 = 0;
        ///< All pixels in the Region 2 area with lower conf value should be set to invalid, should be used in Host disparity2depth algorithm.  If  ConfidneceStartRegion2==ConfidneceEndRegion2==0 than this values will not be used
        uint8_t     ConfidenceThresholdRegion2 = 0;
        ///< Maximum depth in mm, depth above this value will be invalidated
        uint32_t    MaxDistance = 0xFFFFFFFF;
        ///< Minimum depth in mm, depth under this value will be invalidated
        uint32_t    MinDistance = 0;
        ///< Depth scaling factor, 1.0f is to get depth in mm (default).
        float DepthScale = 1.0f;
        ///< Point cloud scaling factor, 0.001f is to get point cloud in meters (default).
        float PointCloudScale = 0.001f;
    };

    struct CTemporalFilterParams
    {
        /// <Temporal Filter stable threshold.
        uint32_t    StableThreshold = 50;
        /// <Temporal Filter rapid threshold
        uint32_t    RapidThreshold = 500;
    };

    struct CStaticTemporalFilterParams
    {
        /// <Static Temporal Filter FilterLength.
        uint32_t    FilterLength = 8;
        /// <Static Temporal Filter BAll.
        bool        BAll = false;
        /// <Static Temporal Filter Num Thread.
        uint32_t    ThreadNum = 1;
    };

    struct COutlierRemoveParams
    {
        /// <OutlierRewmove Filter max percent.
        float    MaxPercent = 0.05f;
        /// <OutlierRewmove Filter min dist.
        uint32_t    MinDist = 50;
    };

    struct CHoleFillFilterParams
    {
        /// <Hole Fill Max Radius
        uint32_t    MaxRadius = 25;
    };

    struct CBlobFilterParams
    {
        // Blob algorithm mode : 2 - Blob1, 3 - Blob2, 4 - Blob 1 + 2
        // Blob mode 2 �remove small patches
        // Blob mode 3 � fill small patches
        // Blob mode 4 � both mode 2 and mode 3
        uint32_t BlobMode = 4;
        // Maximum number of pixels which be considered as Blob.
        // Less than this number will be a candidate to filtering, larger than this value will be not a candidate to be blob for filtering.
        uint32_t BlobMaxSize = 2500;
        // The maximum number of rows which be considered as Blob.
        // Less than this number will be a candidate to filtering, larger than this value will be not a candidate to be blob for filtering.
        uint32_t BlobMaxHeight = 300;
        // Blob algorithm : disparity threshold, will be executed as pre - process
        uint32_t BlobDisparityThreshold = 0;
        // This parameter represents the max difference for pixels disparity to be considered as the same Blob.
        // As this parameter is bigger more pixels will labeled as the same blob.
        float BlobDispDiffSameBlob = 1;
        // Blob scaler, used for the division of max size
        uint32_t ScaleX = 2;
        // lob hight scaler, used for the division of max hightand max size
        uint32_t ScaleY = 1;
        // Blob confidence threshold region 1
        uint32_t BlobConfidenceThresholdRegion1 = 0;
    };

    class CDepthProperties
    {
    public:

#undef EOutputFormatDepth_DEF

#define EPostProcessingDepth_LIST(_x) \
            _x(None,0)                  /**< No algorithm is running                    */ \
            _x(Blob,0x2)                /**< Remove/Fill Holes                          */ \
            _x(Temporal,0x4)            /**< Apply TemporalFilter to depth data         */ \
            _x(OutlierRemove,0x8)       /**< Remove Outliers/Blobs by size              */ \
            _x(HoleFill,0x10)           /**< Fill Holes by radius                       */ \
            _x(StaticTemporal,0x20)     /**< Static Temporal filter                     */ \
            _x(DefaultPP,0x80)          /**< Default, defined by host                   */ \

#define EPostProcessing_DEF(_y,_n) e##_y = _n,

        enum EPostProcessing
        {
            EPostProcessingDepth_LIST(EPostProcessing_DEF)
        };

#undef EPostProcessing_DEF

        virtual ~CDepthProperties() {}

        /// \brief GetDefaultPostProcessingMode()
        ///
        /// Get Default PostProcessingMode.
        /// It's possible to use this function before or without starting the stream.
        ///   Multiple returned values can be provided using bitwise operation, values are defined by CDepthStream::EPostProcessing. 
        ///   More than one value can be provided using bitwise operation.   
        /// \param[out] oPostProcessingModeDefault   Default Post Processing Depth.
        /// \return InuDev::CInuError    Return error if InvokeServer fails, otherwise, it is ok.
        virtual CInuError GetDefaultPostProcessingMode(EPostProcessing& oPostProcessingModeDefault) const = 0;

        virtual CInuError GetDefaultPostProcessingMode(uint32_t& oPostProcessingModeDefault) const     //deprecate 
        {
            return GetDefaultPostProcessingMode((EPostProcessing&)oPostProcessingModeDefault);
        }

        /// \brief GetSupportedPostProcessingMode()
        ///
        /// Get Supported PostProcessing Mode.
        ///   Multiple returned values can be provided using bitwise operation, values are defined by CDepthStream::EPostProcessing. 
        ///   More than one value can be provided using bitwise operation.   
        /// It's possible to use this function before or without starting the stream.
        /// \param[out] oSupportedProcessingMode   Supported Post Processing Depth.
        /// \return InuDev::CInuError    Return error if InvokeServer fails, otherwise, it is ok.
        /// 
        virtual CInuError GetSupportedPostProcessingMode(EPostProcessing& oSupportedProcessingMode) const = 0;

        /// \brief GetPostProcessingDepthMode() 
        ///
        /// Shall be invoked only after the stream is successfully initialized.
        /// Get Current Post Processing Depth.
        ///   Multiple returned values can be provided using bitwise operation, values are defined by CDepthStream::EPostProcessing. 
        ///   More than one value can be provided using bitwise operation.   
        /// \param[out] oVal  The current Post Processing Depth.
        /// \return InuDev::CInuError  Return error if current Post Processing Dept are invalid, otherwise, it is ok.
        virtual CInuError GetPostProcessingDepthMode(EPostProcessing& oVal) const = 0;

        virtual CInuError GetPostProcessingDepthMode(uint32_t& oVal) const     //deprecate 
        {
            return GetPostProcessingDepthMode((EPostProcessing&)oVal);
        }

        /// \brief GetPostProcessingDepth()
        ///
        /// Shall be invoked only after the stream is successfully initialized.
        /// Get the Post Processing Dept. By default is set from InuModelDB.csv
        /// \param[out] oPPModes  The current Post Processing Depth. List of all modes and boolean value 
        ///                       List of all modes and indication if it is executed by FW (otherwise by Host)  
        /// \return InuDev::CInuError Return error if current Post Processing Dept are invalid, otherwise, it is ok.
        virtual CInuError GetPostProcessingDepthMode(std::map<EPostProcessing, bool>& oPPModes) const = 0;

        /// \brief SetDisparityParams()
        ///
        /// Shall be invoked only after the stream is successfully initialized.
        /// Send the DisparityParams to Diatarity2Depth filter. By default is set from InuServiceParams.xml
        /// \param[in] iParams  The new Disparity Params
        /// \return InuDev::CInuError  Return error if user sets the invalid value or error throw during dispatity maps calculation otherwise, it is ok.
        virtual CInuError   SetDisparityParams(const CDisparityParams& iParams) = 0;
        
        /// \brief GetPointCloudRatio()
        ///
        /// Shall be invoked only after the stream is successfully initialized.
        /// Get current DisparityParams.
        /// \param[out] oParams  The current DisparityParams.
        /// \return InuDev::CInuError  Return error if current DisparityParams are invalid, otherwise, it is ok.
        virtual CInuError   GetDisparityParams(CDisparityParams& oParams) const = 0;

        /// \brief SetTemporalFilterParams()
        ///
        /// Shall be invoked only after the stream is successfully initialized.
        /// Send the TemporalFilterParams to temporal filter. By default is set from InuServiceParams.xml
        /// \param[in] iParams The new Temporal Filter Params
        /// \return InuDev::CInuError Return error if user sets the invalid value or error throw during dispatity maps calculation otherwise, it is ok.
        virtual CInuError   SetTemporalFilterParams(const CTemporalFilterParams& iParams) = 0;

        /// \brief GetTemporalFilterParams()
        ///
        /// Shall be invoked only after the stream is successfully initialized.
        /// Get current TemporalFilterParams.
        /// \param[out] oParams   The current TemporalFilterParams.
        /// \return InuDev::CInuError   Return error if current TemporalFilterParams are invalid, otherwise, it is ok.
        virtual CInuError   GetTemporalFilterParams(CTemporalFilterParams& oParams) const = 0;

        /// \brief SetOutlierRemoveParams()
        ///
        /// Shall be invoked only after the stream is successfully initialized.
        /// Send the OutlierRemoveParams to OutlierRemove filter. By default is set from InuServiceParams.xml
        /// \param[in] iParams   The new OutlierRemove filter Params
        /// \return InuDev::CInuError  Return error if user sets the invalid value or error throw during dispatity maps calculation otherwise, it is ok.
        virtual CInuError   SetOutlierRemoveParams(const COutlierRemoveParams& iParams) = 0;

        /// \brief GetOutlierRemoveParams()
        ///
        /// Shall be invoked only after the stream is successfully initialized.
        /// Get current OutlierRemoveParams.
        /// \param[out] oParams   The current OutlierRemoveParams.
        /// \return InuDev::CInuError Return error if current OutlierRemoveParams are invalid, otherwise, it is ok.
        virtual CInuError   GetOutlierRemoveParams(COutlierRemoveParams& oParams) const = 0;

        /// \brief SetHoleFillParams()
        ///
        /// Shall be invoked only after the stream is successfully initialized.
        /// Send the HoleFillParams to HoleFill filter. By default is set from InuServiceParams.xml
        /// \param[in] iParams   The new HoleFill filter Params
        /// \return InuDev::CInuError   Return error if user sets the invalid value or error throw during dispatity maps calculation otherwise, it is ok.
        virtual CInuError   SetHoleFillParams(const CHoleFillFilterParams& iParams) = 0;

        /// \brief GetHoleFillParams()
        ///
        /// Shall be invoked only after the stream is successfully initialized.
        /// Get current HoleFillParams.
        /// \param[out] oParams   The current HoleFillParams.
        /// \return InuDev::CInuError   Return error if current HoleFillParams are invalid, otherwise, it is ok.
        virtual CInuError   GetHoleFillParams(CHoleFillFilterParams& oParams) const = 0;

        /// \brief SetStaticTemporalFilterParams()
        ///
        /// Shall be invoked only after the stream is successfully initialized.
        /// Send the StaticTemporalFilterParams to StaticTemporal filter. By default is set from InuServiceParams.xml
        /// \param[in] iParams   The new StaticTemporal filter Params
        /// \return InuDev::CInuError   Return error if user sets the invalid value or error throw during dispatity maps calculation otherwise, it is ok.
        virtual CInuError   SetStaticTemporalFilterParams(const CStaticTemporalFilterParams& iParams) = 0;

        /// \brief GetStaticTemporalFilterParams()
        ///
        /// Shall be invoked only after the stream is successfully initialized.
        /// Get current StaticTemporalFilterParams.
        /// \param[out] oParams   The current StaticTemporalFilterParams.
        /// \return InuDev::CInuError   Return error if current StaticTemporalFilterParams are invalid, otherwise, it is ok.
        virtual CInuError   GetStaticTemporalFilterParams(CStaticTemporalFilterParams& oParams) const = 0;

        /// \brief SetBlobFilterParams()
        ///
        /// Shall be invoked only after the stream is successfully initialized.
        /// Send the CBlobFilterParams to Blob filter. By default is set from blob_filter.ini
        /// \param[in] iParams   The new CBlobFilterParams
        /// \return InuDev::CInuError   Return error if user sets the invalid value otherwise, it is ok.
        virtual CInuError   SetBlobFilterParams(const CBlobFilterParams& iParams) = 0;

        /// \brief GetBlobFilterParams()
        ///
        /// Shall be invoked only after the stream is successfully initialized.
        /// Get current BlobFilterParams.
        /// \param[out] oParams           The current BlobFilterParams.
        /// \return InuDev::CInuError    Return error if current BlobFilterParams are invalid, otherwise, it is ok.
        virtual CInuError   GetBlobFilterParams(CBlobFilterParams& oParams) const = 0;

    protected:

        CDepthProperties() {};
    };

    inline CDepthProperties::EPostProcessing operator | (CDepthProperties::EPostProcessing iLeft, CDepthProperties::EPostProcessing iRight)
    {
        return static_cast<CDepthProperties::EPostProcessing>(static_cast<int>(iLeft) | static_cast<int>(iRight));
    }

    inline bool operator & (CDepthProperties::EPostProcessing iLeft, CDepthProperties::EPostProcessing iRight)
    {
        return static_cast<int>(iLeft) & static_cast<int>(iRight);
    }
}
#endif // __DEPTH_PARAMS_H__

