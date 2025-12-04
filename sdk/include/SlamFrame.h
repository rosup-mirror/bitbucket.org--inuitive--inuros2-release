/*
* File - SlamFrame.h
*
* This file is part of the Inuitive SDK
*
* Copyright (C) 2014-2025 All rights reserved to Inuitive
*
*/

#ifndef __SLAMFRAME_H__
#define __SLAMFRAME_H__

#include "GeneralFrame.h"
#include "SlamDefs.h"

#include <array>
#include <map>

namespace InuDev
{
    ////////////////////////////////////////////////////////////////////////
    /// \brief  Represents frames that are provided by CSlamStream
    ////////////////////////////////////////////////////////////////////////
    class CSlamFrame : public CGeneralFrame
    {
    public:

        /// \brief    Constructs empty (zero size) frame
        INUSTREAMS_API CSlamFrame() {}

        /// \brief    Constructor.
        /// 
        /// \param[in] iBufferSize    Frame size.       (full buffer size)
        INUSTREAMS_API CSlamFrame(
            uint32_t iBufferSize
        ) : CGeneralFrame(iBufferSize){}

        /// \brief    Destructor.
        INUSTREAMS_API virtual ~CSlamFrame() {}

    public:

#define SlamFrame_ESlamState_LIST(_x) \
    _x(NotSupportedState,0) \
    _x(TrackOK,(1<<0))                  /**< Tracking is OK.*/ \
    _x(TrackLostNoReloc,(1<<1))         /**< Track lost, relocation flag is off.*/ \
    _x(TrackLostNumFeatures,(1<<2))     /**< Track lost, due to low number of features in the fisheye camera.*/ \
    _x(TrackLostNumStereoPairs,(1<<3))  /**< Track lost, due to low number of stereo pairs - matches between L and R images.*/ \
    _x(TrackLostNumMatcher,(1<<4))      /**< Track lost, due to low number of current-previous pairs.*/ \
    _x(TrackLostNumInliners1,(1<<5))    /**< Track lost, due to low number of inliers in the first optimization.*/ \
    _x(TrackLostNumInliners2,(1<<6))    /**< Track  lost, due to low number of inliers in the second optimization.*/ \
    _x(TrackLost,(1<<7))                /**< Track lost - general message, usually after re-localization failure.*/ \
    _x(RelocalizationSucceeded,(1<<8))  /**< Re-localization success after track lost.*/ \
    _x(LoopClosed,(1<<9))               /**< Loop closure detection.*/ \
    _x(ImuNoVisual, (1 << 10))          /**< Tracking direction according to IMU, no visual slam. */ \
    _x(SlamMapPointNotSync,(1<<30))     /**< According to Host request for place holder bit in this status.*/ \
    _x(FrameUnexpectedError,(1<<31))    /**< General unexpected error.*/ \

#define SlamFrame_ESlamState_DEF(_y,_n) e##_y = _n,

        /// \brief States reported to the application
        ///
        enum ESlamState
        {
            SlamFrame_ESlamState_LIST(SlamFrame_ESlamState_DEF)
        };

#undef SlamFrame_ESlamState_DEF

#define SlamFrame_ESlamInternalState_LIST(_x) \
    _x(NotSupportedInternalState,0) \
    _x(Keyframe,1<<0)                              /**< Current frame is keyframe.*/ \
    _x(InTrack,1<<1)                               /**< Current frame state "in tracking".*/ \
    _x(InRelocalization,1<<2)                      /**< Current frame in 'relocalization' process.*/ \
    _x(InLoopClosing,1<<3)                         /**< Current frame in Loop-Closure.*/ \
    _x(InLBA,1<<4)                                 /**< Current frame in LBA.*/ \
    _x(InSetPose,1<<5)                             /**< Current frame in "set pose".*/ \
    _x(InResetDataBase,1<<6)                       /**< Current frame in "reset database".*/ \
    _x(UnexpectedInternalError,1<<31)              /**< General unexpected error.*/ \


#define SlamFrame_ESlamInternalState_DEF(_y,_n) e##_y = (_n),

        /// \brief states used for SLAM development
        ///
        enum ESlamInternalState
        {
            SlamFrame_ESlamInternalState_LIST(SlamFrame_ESlamInternalState_DEF)
        };

#undef SlamFrame_ESlamInternalState_DEF

        /// \brief Current Slam state reported to the application
        ///
        ESlamState mSlamState = eNotSupportedState;

        /// \brief Current Internal Slam state reported to the application
        ///
        ESlamInternalState mSlamInternalState = eUnexpectedInternalError;

        /// \brief  The transformation matrix describing how the body moves in the World coordinate
        ///         system (used to display the trajectory in 3D in the World coordinate system)
        std::array<float, InuDev::Slam::TRANS_MATRIX_SIZE> mPose4x4BodyToWorld = { { 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0 } };
        
        /// \brief  The transformation matrix describing how objects in the World coordinate system 
        ///         move relatively to a fixed coordinate system at the body of the robot (used 
        ///         for graphical display to overlay object over the camera image)
        std::array<float, InuDev::Slam::TRANS_MATRIX_SIZE> mPose4x4WorldToBody = { { 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0 } };

        /// \brief   The record information of SLAM's frame process
        std::vector<int8_t>  mDebugTrace;

    public:

        /// \brief Converts a pose in the OPEN_GL coordinate system into SLAM  coordinate system.
        static INUSTREAMS_API void ConvertPoseSlamToOpenGLCoordSystem(
            const std::array<float, 16>& iSlamPose,
            std::array<float, 16>& oOpenGLPose
        );
        
        /// \brief Converts a 3D point in the SLAM coordinate sytem into a 3D point in the OPEN GL coordinate system.
        static INUSTREAMS_API void ConvertMapPointSlamToOpenGLCoordSystem(
            const std::array<float, 3>& iSlamMap,
            std::array<float, 3>& oOpenGLMap
        );
        
        /// \brief Converts a pose in the SLAM coordinate system into OPEN GL coordinate system.
        static INUSTREAMS_API void ConvertPoseOpenGLToSlamCoordSystem(
            const std::array<float, 16>& oOpenGLPose,
            std::array<float, 16>& iSlamPose
        );
        
        /// \brief Converts a 3D point in the OPEN GL coordinate sytem into a 3D point in the SLAM coordinate system.
        static INUSTREAMS_API void ConvertMapPointOpenGLToSlamCoordSystem(
            const std::array<float, 3>& iOpenGLMap,
            std::array<float, 3>& oSlamMap
        );
        
        /// \brief Trasforms the a 4x4 pose matrix into 4 elements quaternion and 3 elements translation.
        static INUSTREAMS_API void ConvertPose4x4ToQuaternionTranslation(
            const std::array<float, InuDev::Slam::TRANS_MATRIX_SIZE>& iPose4x4,
            std::array<float, 4>& oQuaternion,
            std::array<float, 3>& oTranslation
        );
        
        /// \brief Trasforms 4 elements quaternion and 3 elements translationa to 4x4 pose matrix info.
        static INUSTREAMS_API void ConvertQuaternionTranslationToPose4x4(
            const std::array<float, 4>& iQuaternion,
            const std::array<float, 3>& iTranslation,
            std::array<float, InuDev::Slam::TRANS_MATRIX_SIZE>& oPose4x4
        );
    };
}

#endif  //__SLAMFRAME_H__
