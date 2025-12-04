/*
* File - PointCloudStream.h
*
* This file is part of the Inuitive SDK
*
* Copyright (C) 2019 All rights reserved to Inuitive
*
*/
#ifndef _POINT_CLOUD_STREAM_H__
#define _POINT_CLOUD_STREAM_H__

#include "PointCloudFrame.h"
#include "BasePointCloudStream.h"

namespace InuDev
{
    ////////////////////////////////////////////////////////////////////////
    /// \brief   Interface for PointCloud service.
    ///
    /// Role: Controls PointCloud images streaming service and provides PointCloud frames.
    ///
    /// Responsibilities:
    ///      1. Derives CBasePointCloudStream interface
    ///      2. Knows how to acquire one PointCloud frame (pull)
    ///      3. Knows how to provide a continuous stream of PointCloud image frames (push)
    ///
    ////////////////////////////////////////////////////////////////////////
    class CPointCloudStream : public CBasePointCloudStream
    {
    public:

        struct CVoxelFilterParams
        {
            uint32_t MaxDepth = 2000;       ///< The Max depth of the Voxel Boxes
            uint32_t VoxelLeafSizeX = 20;   ///< Voxel X Size in mm 
            uint32_t VoxelLeafSizeY = 20;   ///< Voxel Y Size in mm
            uint32_t VoxelLeafSizeZ = 20;   ///< Voxel Z Size in mm
        };

        /// \brief    Clustering of Voxels that can be applied if Voxel filter is running
        struct C3DSegmentationParams : public CVoxelFilterParams
        {
            uint32_t CalibrationFrameInterval = 4;  ///< The frames freuquncy in which the floor detection algorithm is running
            uint32_t GroundThreshold = 20;          ///< Threshold of the height which is a PCL is considered as floor [mm]
            bool AddFloorFlag = false;              ///< If true the floor is returned as a segment, otherwise it is removed
            uint32_t ClusteringMinNeighbors = 10;   ///< Minimum number of neighbour voxels that is considered as a cluster 
            float ClusteringEpsilon = 3.0f;         ///< 3D Distance between Voxels that considered as neighbours (in the same cluster)
            float ClusterMinPoints = 0.005f;        ///< Minimum points for cluster of the entire Voxel (a fraction and not a nominal value) 
        };

        /// \brief    Prototype of callback function which is used by the Register method.
        ///
        /// This function is invoked any time a frame is ready, or if an error occurs. The parameters of this function are:
        /// Caller stream object, received depth frame and result code.
        using CallbackFunction = std::function<void(std::shared_ptr<CPointCloudStream>, std::shared_ptr<const CPointCloudFrame>, CInuError)>;

        /// \brief    Derived interface, Init without initial parameters, ERegistationType::eNoneRegistation will be used
        using CBaseStream::Init;

        /// \brief    Service initialization.
        ///
        /// Shall be invoked once before starting frames acquisition.
        /// 
        /// \param[in] iPProcessing   Depth PostProcessing mode
        /// \return InuDev::CInuError    Error code, InDev::eOK if operation successfully completed.
        virtual CInuError   Init(
            InuDev::CDepthProperties::EPostProcessing iDepthPProcessing
        ) = 0;

        /// \brief    Service initialization.
        ///
        /// Shall be invoked once before starting frames acquisition.
        /// 
        /// \param[in] iColorChannel  channel id used for for color registration.
        /// \param[in] iPProcessing   Depth PostProcessing mode
        /// \return InuDev::CInuError    Error code, InDev::eOK if operation successfully completed.
        virtual CInuError   Init(
            uint32_t iColorChannel, 
            InuDev::CDepthProperties::EPostProcessing iDepthPProcessing = InuDev::CDepthProperties::EPostProcessing::eDefaultPP
        ) = 0;

        /// Shall be invoked once before starting frames acquisition.
        /// \param[in] iParams   inserting Voxel filter parameters.
        /// \return InuDev::CInuError    Error code, InDev::eOK if operation successfully completed.
        virtual CInuError   Init(
            const CVoxelFilterParams& iParams,
            InuDev::CDepthProperties::EPostProcessing iDepthPProcessing = InuDev::CDepthProperties::EPostProcessing::eDefaultPP
        ) = 0;

        /// \brief    Service initialization.
        ///
        /// Shall be invoked once before starting frames acquisition.
        /// \brief    Service initialization.
        ///
        /// Shall be invoked once before starting frames acquisition.
        /// \param[in] iParams   inserting 3D Segmentation parameters.
        /// \return InuDev::CInuError    Error code, InDev::eOK if operation successfully completed.
        virtual CInuError   Init(
            const C3DSegmentationParams& iParams,
            InuDev::CDepthProperties::EPostProcessing iDepthPProcessing = InuDev::CDepthProperties::EPostProcessing::eDefaultPP
        ) = 0;

        /// \brief    Retrieves new CPointCloudFrame frame (pull)
        ///
        /// This method returns when a new frame is ready (blocking) or if an input timeout has elapsed.
        /// It shall be called only after a Start() was is invoked but before any invocation of a Stop() is invoked.
        /// \param[out] oFrame    The returned PointCloud frame .
        /// \param[in] iTimeout    Function is returned if timeout has elapsed even if no new frame is ready.
        /// \return CInuError    Error code, InDev::eOK if operation successfully completed.
        virtual CInuError  GetFrame(std::shared_ptr<const CPointCloudFrame>& oFrame, unsigned int iTimeout = CBaseStream::FPS_BASED_TIMEOUT) = 0;

        /// \brief    Registration/De registration for receiving stream of CPointCloudFrame frames (push)
        ///
        /// The provided callback function is called when a new frame is ready (non-blocking).
        /// It shall be called only after a Start() was is invoked but before any invocation of a Stop() is invoked.
        /// \param[in] iCallback    Callback function which is invoked when a new frame is ready.
        ///                         Send nullptr to unregister for receiving frames.
        /// \param[in] iTimeout    Callback is invoked if a timeout has elapsed even if no new frame is ready.
        /// \return CInuError    Error code, InDev::eOK if operation successfully completed.
        virtual CInuError Register(CallbackFunction iCallback, unsigned int iTimeout = CBaseStream::FPS_BASED_TIMEOUT) = 0;

        /// \brief    get color channel ID
        ///
        /// Shall be invoked after initialization frames acquisition.
        /// \param[out] oColorChannelID     Color Channel ID
        /// \return InuDev::CInuError       Error code, InDev::eOK if operation successfully completed.
        virtual CInuError GetColorChannelID(uint32_t& oColorChannelID) = 0;
    };
}

#endif //_POINT_CLOUD_STREAM_H__
