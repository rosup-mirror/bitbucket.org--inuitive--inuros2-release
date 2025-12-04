/*
* File - SlamStream.h
*
* This file is part of the Inuitive SDK
*
* Copyright (C) 2023 All rights reserved to Inuitive
*
*/

#pragma once

#include <array>

namespace InuDev
{
    namespace Slam
    {
        constexpr uint32_t TRANS_MATRIX_SIZE = 16;

        #define SlamStream_ECoordinateSystem_LIST(_x) \
            _x(CalibratedCameraUserTransformation, 0) /**< Calibrated cameras option. use CameraToModule, ModuleToBody, BodyToWorld transformations to user's coordinate system, ignoring virtual camera. - CALIBRATED_CAMERA_USER_TRANSFORMATION, */ \
            _x(VirtualCameraLeftCamera, 1)            /**< default: Virtual cameras option. use the left camera system, ignoring CameraToModule, ModuleToBody, BodyToWorld - VIRTUAL_CAMERA_LEFT_CAMERA */ \
            _x(VirtualCameraRightCamera, 2)           /**< Virtual cameras option. use the right camera system, ignoring CameraToModule, ModuleToBody, BodyToWorld - VIRTUAL_CAMERA_RIGHT_CAMERA */ \
            _x(VirtualCameraBaselineCenter, 3)        /**< Virtual cameras option. use the baseline center camera system, ignoring CameraToModule, ModuleToBody, BodyToWorld - VIRTUAL_CAMERA_BASELINE_CENTER */ \

#define SlamStream_ECoordinateSystem_DEF(_y,_n) e##_y = _n,

        /// \brief  Use coordinates transformations according to enumerator: calibrated or virtual coordinate system.
        ///
        enum ECoordinateSystem
        {
            SlamStream_ECoordinateSystem_LIST(SlamStream_ECoordinateSystem_DEF)
        };

#undef SlamStream_ECoordinateSystem_DEF

        #define SlamStream_ESetMode_LIST(_x) \
            _x(DatabaseReset,0)                 /**< Currently Deprecated. */ \
            _x(SetPoseFixed, 1)                 /**< Currently Deprecated. */ \
            _x(SetPoseFixedCorrectGraph,2)      /**< Currently Deprecated. */ \
            _x(SetPoseNotFixed,3)               /**< Currently Deprecated.  */ \
            _x(SetPoseNotFixedCorrectGraph,4)   /**< Currently Deprecated.  */ \
            _x(SetResetDatabaseMaintainPose,11) /**< This option resets the database and maintains tracking with the current pose,
                                                It is suitable for a user who may keep a small database (and usually doesn't need loop-closure).
                                                Keeping the database small helps achieve very fast re-localization and beneficial culling.
                                                The 'reset' operation should be performed by the tracking processor and should succed unless the subsequent frame after the 'reset' fails to track. In such a case, 
                                                we cannot reset the database due to relocalization use of the database
                                                The user can verify the success of the 'reset' operation by testing the 'internalState' status in the output buffer*/ \
            _x(SetResetDatabaseSetPose, 12)     /**< This option resets the database and establishes a new pose from the user,
                                                It is suitable for a user who has additional pose indication from an external resource
                                                The 'reset' operation should be executed by the tracking processor and should succeed unless the subsequent frame following the 'reset' fails to track. 
                                                In such a case, we cannot reset the database due to the relocalization use of the database.
                                                The user can verify the success of the 'reset' & 'set' operations by testing the output pose or by testing the 'internalState' status in the output buffer.
                                                In a different scenario, if the 'reset' & 'set' commands are sent during "Tracking lost," they should succeed unless the subsequent frame following the 'reset' doesn't contain enought pairs in the stereo matcher, 
                                                falling below the minimum criteria for a keyframe*/ \

#define SlamStream_ESetMode_DEF(_y,_n) e##_y = _n,

        /// \brief  ESetMode enumerator
        ///
        enum ESetMode
        {
            SlamStream_ESetMode_LIST(SlamStream_ESetMode_DEF)
        };

#undef SlamStream_ESetMode_DEF

        /// \brief    SLAM output transformation section
        ///
        struct CTransformationsParams
        {
            ECoordinateSystem CameraSystem = eVirtualCameraLeftCamera;

            /// \brief  CameraToModule array
            ///
            /// Transformation from the module system to physical module system.
            /// The transformation is from the left camera, in slam coordinate system, to the module.
            /// The transformation is a 4x4 matrix ([[R,t],[0,0,0,1]], R is 3x3 rotation), row-wise, as one row vector.
            /// (converted to 4x4)
            std::array<float, TRANS_MATRIX_SIZE> CameraToModule = { {1.0, 0.0, 0.0, 0.0, 0.0, 1.0, 0.0, 0.0, 0.0, 0.0, 1.0, 0.0, 0.0, 0.0, 0.0, 1.0 } };

            /// \brief  ModuleToBody array
            ///
            /// Transformation from the module system to the robot's body system (user specified).
            /// The transformation is a 4x4 matrix ([[R,t],[0,0,0,1]], R is 3x3 rotation), row-wise, as one row vector.
            /// (converted to 4x4)
            std::array<float, TRANS_MATRIX_SIZE> ModuleToBody = { { 1.0, 0.0, 0.0, 0.0, 0.0, 1.0, 0.0, 0.0, 0.0, 0.0, 1.0, 0.0, 0.0, 0.0, 0.0, 1.0 }};

            /// \brief  ModuleToBody array
            ///
            /// Ttransformation from the body system at frame 0 to world (user) system (stationary, fixed system).
            /// The transformation is a 4x4 matrix ([[R,t],[0,0,0,1]], R is 3x3 rotation), row-wise, as one row vector.
            /// (converted to 4x4)
            std::array<float, TRANS_MATRIX_SIZE> Body0ToWorld = { {1.0, 0.0, 0.0, 0.0, 0.0, 1.0, 0.0, 0.0, 0.0, 0.0, 1.0, 0.0, 0.0, 0.0, 0.0, 1.0 } };
        };

        /// \brief  CSetPose struct
        ///
        struct CSetPose
        {
            ESetMode Mode = Slam::eSetResetDatabaseMaintainPose;

            /// \brief  PoseBodyToWorld
            ///
            /// Transformation from the body system at current frame to world (user) system.
            /// The transformation is a 4x4 matrix ([[R,t],[0,0,0,1]], R is 3x3 rotation), row-wise, as one row vector
            /// (converted to 4x4)
            std::array<float, TRANS_MATRIX_SIZE> PoseBodyToWorld = { { 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0 } };
        };
    }
}
