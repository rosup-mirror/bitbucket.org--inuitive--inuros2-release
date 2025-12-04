#ifndef __ALGOD2D__
#define __ALGOD2D__

#include <cmath>

#include "OSUtilities.h"
#include "CommonAlgo.h"
#include "TiffFile.h"
#include "AlgoDepthOpticalData.h"

namespace  InuCommon
{
    //template class COMMONALGO_API std::shared_ptr<uint16_t>;

    ////////////////////////////////////////////////////////////////////////
    /// \brief    Utility class for basic algorithms
    ///
    /// Responsibilities:
    ///      1. Knows how to convert disparity image to depth map.
    ////////////////////////////////////////////////////////////////////////
    class COMMONALGO_API CAlgoD2D
    {
    public:

        static CAlgoD2D* Factory();

        CAlgoD2D() {}

        virtual ~CAlgoD2D() {}

        enum EErrorType
        {
            eOk = 0,
            eMaxMinDistanceMismatch = 1,    ///< MinDistance is greater than or equal to MaxDiatance
        };

        /// \brief Integer calculate depth from disparity 
        /// \param[In] disparity
        /// \param[In] disparityDivider
        /// \param[In] disparityOffset
        /// \param[In] opticalFactor
        /// \param[In] maxDisparity
        /// \param[In] disparityOffsetValue
        /// \param[In] nonValidDepthValue
        /// \param[In] iDepthScale
        /// \param[In] iDisparityScale
        static int CalcDepth(
            unsigned short  disparity,
            float           disparityDivider,
            float           disparityOffset,
            float           opticalFactor,
            unsigned short  maxDisparity,
            uint32_t        disparityOffsetValue,
            int             nonValidDepthValue,
            float           iDepthScale,
            float           iDisparityScale
        );

        /// \brief Calculate depth from disparity 
        /// \param[In] disparity
        /// \param[In] disparityDivider
        /// \param[In] disparityOffset
        /// \param[In] opticalFactor
        /// \param[In] disparityOffsetValue
        /// \param[In] iDepthScale
        /// \param[In] iDisparityScale
        static float CalcDepthF(
            int             disparity,
            float           disparityDivider,
            float           disparityOffset,
            float           opticalFactor,
            uint32_t        disparityOffsetValue,
            float           iDepthScale,
            float           iDisparityScale
        );

        /// <summary>
        /// Calculate disparity from depth
        /// </summary>
        /// \param[In] depthF
        /// \param[In] disparityDivider
        /// \param[In] disparityOffset
        /// \param[In] opticalFactor
        /// \param[In] disparityOffsetValue
        /// \param[In] iDepthScale
        /// \param[In] iDisparityScale
        static float CalcDisparityF(
            float           depthF,
            float           disparityDivider,
            float           disparityOffset,
            float           opticalFactor,
            uint32_t        disparityOffsetValue,
            float           iDepthScale,
            float           iDisparityScale
        );

        /// \brief Integer calculate disparity from float
        /// \param[in] depth
        /// \param[in] disparityDivider
        /// \param[in] disparityOffset
        /// \param[in] opticalFactor
        /// \param[in] maxDisparity
        /// \param[in] disparityOffsetValue
        /// \param[in] iDepthScale
        /// \param[in] iDisparityScale
        ///
        static int CalcDisparity(
            int             depth,
            float           disparityDivider,
            float           disparityOffset,
            float           opticalFactor,
            unsigned short  maxDisparity,
            uint32_t        disparityOffsetValue,
            float           iDepthScale,
            float           iDisparityScale
        );

        /// <summary>
        /// Disparity to Depth with confidence and disparity maps
        /// </summary>
        /// <param name="outputBuffer"></param>
        /// <param name="inputBuffer"></param>
        /// <param name="inputBufferSize"></param>
        /// <param name="opticalData"></param>
        /// <param name="nonValidDepthValue"></param>
        /// <param name="iHWModel"></param>
        /// <param name="iRequestedLevel"></param>
        /// <param name="iScale"></param>
        /// <param name="iDisparityShiftRight"></param>
        /// <param name="iDisparityMask"></param>
        /// <param name="iConfidenceShiftRight"></param>
        /// <param name="iConfidenceMask"></param>
        /// <param name="disparityFrameOffsetValue"></param>
        /// <param name="iWithConfidence"></param>
        /// <param name="iOpenMP"></param>
        /// <returns></returns>
        virtual void Disparity2Depth(
            unsigned short* outputBuffer,
            const unsigned short*       inputBuffer,
            unsigned int                inputBufferSize,
            const InuCommon::CDepthOpticalData&    opticalData,
            unsigned short              nonValidDepthValue,
            CTiffFile::EHWType          iHWModel,
            COsUtilities::EOptimizationLevel iRequestedLevel,
            float                       iDepthScale,
            float                       iDisparityScale,
            unsigned int                iDisparityShiftRight,
            unsigned int                iDisparityMask,
            unsigned int                iConfidenceShiftRight,
            unsigned int                iConfidenceMask,
            unsigned int                iDisparityMax,
            float                       iDisparityDivider,
            uint32_t                    disparityFrameOffsetValue = 0,
            bool                        iWithConfidence = false,
            bool                        iOpenMP = true // use OpenMP
        ) = 0;

        virtual void Depth2DistanceDepth(
            uint16_t*                   outBuffer,
            const uint16_t*             inBuffer,
            uint32_t                    iBufferSize,
            uint16_t                    iNonValidDepthValue,
            float                       iDepthScale,
            InuCommon::COsUtilities::EOptimizationLevel    iRequestedLevel,
            bool                        iOpenMP = true
        ) = 0;

        virtual EErrorType InitDistanceMap(
            uint32_t                    iHeight,
            uint32_t                    iWidth,
            uint32_t                    iMaxDistance,
            uint32_t                    iMinDistance,
            float                       iDepthScale,
            bool                        iWithconfidence,
            float                       iFocalLengthX,
            float                       iFocalLengthY
        ) = 0;

        virtual bool InitConfidenceAndDisparityMap(
            unsigned int                iHeight,
            unsigned int                iWidth,
            unsigned int                iConfidneceStartRegion2,
            unsigned int                iConfidneceEndRegion2,
            uint16_t                    iConfidenceThresholdRegion1,
            uint16_t                    iConfidenceThresholdRegion2,

            uint32_t                    iMaxDistance,
            uint32_t                    iMinDistance,
            float                       iDepthScale,
            float                       iDisparityScale,
            bool                        iWithconfidence,
            float                       iFocalLengthX,
            float                       iFocalLengthY,

            uint16_t                    confidenceMask,
            unsigned short              confidenceShift,
            uint16_t                    disparityMask,
            unsigned short              disparityShift,

            float                       opticalFactor,
            float                       disparityOffset,
            float                       disparityDivider,
            uint32_t                    disparityFrameOffsetValue
        ) = 0;

        virtual uint16_t* GetConfidenceAndMinDisparityMap() = 0;

        virtual uint16_t* GetmaxDistanceMap() = 0;
    };
}

#endif
