#ifndef __ALGODISPARITYSCALE__
#define __ALGODISPARITYSCALE__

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
    ///      1. Knows how to scale disparity
    ////////////////////////////////////////////////////////////////////////
    class COMMONALGO_API CAlgoDisparityScale
    {
        bool                mInitialized;
        uint16_t            mInvalidValue;
        uint16_t            mDisparityMask;
        unsigned int        mDisparityShiftRight;
        unsigned int        mDisparityMax;
        uint16_t            mConfMask;

    public:

        static CAlgoDisparityScale* Factory();

        void Init(
            uint16_t        iInvalidValue,
            uint16_t        iDisparityMask,
            unsigned int    iDisparityShiftRight,
            unsigned int    iDisparityMax,
            uint16_t        iConfMask
        );

        CAlgoDisparityScale();

        enum EErrorType
        {
            eOk = 0,
            eGeneralError,    ///< General Error
            eNotSupported
        };

        EErrorType CalcDisparityScale(
            uint16_t*       ioBbuffer,
            unsigned int    iImageSize,
            float           iScaleWidth,
            COsUtilities::EOptimizationLevel iRequestedLevel,
            bool            iOpenMP = true // use OpenMP
        );

        bool Success(EErrorType err)
        {
            return err == EErrorType::eOk;
        }
    };
}

#endif
