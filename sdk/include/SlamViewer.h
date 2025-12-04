#ifndef SLAM_VIEWER_H
#define SLAM_VIEWER_H

/*
* File - SlamViewer.h
*
* This file is part of the Inuitive SDK
*
* Copyright (C) 2023 All rights reserved to Inuitive
*
*/

#if _MSC_VER
    #define NOMINMAX
    #include <Windows.h>
#else
typedef void* HWND;
#endif

#include "InuDefs.h"
#include "SlamMap.h"
#include "SlamFrame.h"
#include "SlamStream.h"

#include<string>
#include<memory>
#include<map>

#ifdef SLAMVIEWER_EXPORTS
     #ifdef __GNUC__
        #ifndef __linux__
            #define SLAMVIEWER_API __attribute__ ((dllexport))
       #else
            #define SLAMVIEWER_API __attribute__ ((visibility ("default")))
       #endif
    #else
       #define SLAMVIEWER_API __declspec(dllexport)
    #endif
#else
    #ifdef __GNUC__
        #ifndef __linux__
            #define SLAMVIEWER_API __attribute__ ((dllimport))
        #else
            #define SLAMVIEWER_API __attribute__ ((visibility ("default")))
        #endif
    #else
        #define SLAMVIEWER_API __declspec(dllimport)
    #endif
#endif

namespace SlamViewer
{
    ////////////////////////////////////////////////////////////////////////
    /// \brief    Represents Inuitive's Slam Viewer
    ///
    /// Role: Enables presentation of Slam Transformation, Slam  Map Points, Key Point and Tracking Image 
    ///
    /// Responsibilities:
    ///      1. Creates 2 Views Windows  :  FrameDrawer - fisheye with features and cube drawn with lines (blue lines)
    ///                                     MapDrawer -  presents the key frames (blue envelops) map points and trajectory (path)
    ///
    ////////////////////////////////////////////////////////////////////////

    class SLAMVIEWER_API CSlamViewer
    {
    public:
        /// \brief    Access to the SlamViewer object
        /// \param[in] iParentWnd       Pointer to the parent window.
        /// \param[in] iFPS             Frame rate (number of frames per second)
        /// \param[in] iSettingsFile    Configuration file name
        /// 
        /// \return pointer to SlamViewer object.
        static CSlamViewer* GetInstance(
            HWND iParentWnd = nullptr,
            uint32_t iFPS = uint32_t(-1),
            const std::string& iSettingsFile = std::string()
        );
        /// \brief    Create the SlamViewer object
        /// \param[in] iParentWnd       Pointer to the parent window.
        /// \param[in] iFPS             Frame rate (number of frames per second)
        /// \param[in] iSettingsFile    Configuration file name
        /// 
        /// \return pointer to SlamViewer object.
        static std::shared_ptr<SlamViewer::CSlamViewer> Factory(
            HWND iParentWnd = nullptr,
            uint32_t iFPS = uint32_t(-1),
            const std::string& iSettingsFile = std::string(),
            const std::string& iViewSufix = std::string()
        );

        /// \brief    destructor
        virtual  ~CSlamViewer();

        /// \brief    Update SlamViewer object view
        /// 
        /// \param[in] iCameraTransform             Camera transform.
        /// \param[in] iSlamMap                     Pointer to Slam Map map.
        /// \param[in] iKeyPoints                   Key Points map.
        /// \param[in] iCubePoints                  Cube Points vector.
        /// \param[in] iImgBG                       Pointer to the Tracking Image buffer.
        /// \param[in] iImgWidth                    Tracking Image width.
        /// \param[in] iImgHeight                   Tracking Image height.
        /// \param[in] iFrameIndex                  Tracking Image bytes per pixel.
        /// \param[in] iBPP                         Slam Frame index.
        /// \param[in] iSlamStatus                  Slam current state.
        /// \param[in] iKeyframesPoseInverses       Keyframes Pose Inverses.
        /// \param[in] iCameraCenters                  Camera Centers.
        /// 
        /// \return true indicates that call to UpdateViewer was successfully
        virtual bool  UpdateViewer(
            const std::array<float, 16>& iCameraTransform,
            std::shared_ptr<InuDev::CSlamMap> iSlamMap,
            const std::map<int, InuDev::CPoint<2, float> >& iKeyPoints = std::map<int, InuDev::CPoint<2, float> >(),
            const std::vector<std::pair<std::array<int, 2>, std::array<int, 2>>>& iCubePoints = std::vector<std::pair<std::array<int, 2>, std::array<int, 2>>>(),
            uint8_t* iImgBG = nullptr,
            uint32_t iImgWidth = 0,
            uint32_t iImgHeight = 0,
            uint32_t iBPP = 0,
            uint32_t iFrameIndex = 0,
            InuDev::CSlamFrame::ESlamState iSlamStatus = InuDev::CSlamFrame::eNotSupportedState,
            const std::vector<std::array<float, 16>>&iKeyframesPoseInverses = std::vector<std::array<float, 16>>(),
            const std::vector<std::pair<std::array<float, 3>, std::vector<int>>>& iCameraCenters = std::vector<std::pair<std::array<float, 3>, std::vector<int>>>()
        ) = 0;

        /// \brief    Update SlamViewer object view
        /// 
        /// \param[in] iCameraTransform             Camera transform.
        /// \param[in] iSlamMap                     Pointer to Slam Map map.
        /// \param[in] iKeyPoints                   Key Points map.
        /// \param[in] iCubePoints                  Cube Points vector.
        /// \param[in] iImgBG                       Pointer to the Tracking Image buffer.
        /// \param[in] iImgWidth                    Tracking Image width.
        /// \param[in] iImgHeight                   Tracking Image height.
        /// \param[in] iFrameIndex                  Tracking Image bytes per pixel.
        /// \param[in] iBPP                         Slam Frame index.
        /// \param[in] iSlamStatus                  Slam current state.
        /// \param[in] iKeyframesPoseInverses       Keyframes Pose Inverses.
        /// \param[in] iTrajectory                  Camera Trajectory.
        /// 
        /// \return true indicates that call to UpdateViewer was successfully
        virtual bool  UpdateViewer(
            const std::array<float, 16>& iCameraTransform,
            std::shared_ptr<InuDev::CSlamMap> iSlamMap,
            const std::map<int, InuDev::CPoint<2, float> >& iKeyPoints = std::map<int, InuDev::CPoint<2, float> >(),
            const std::vector<std::pair<std::array<int, 2>, std::array<int, 2>>>& iCubePoints = std::vector<std::pair<std::array<int, 2>, std::array<int, 2>>>(),
            uint8_t* iImgBG = nullptr,
            uint32_t iImgWidth = 0,
            uint32_t iImgHeight = 0,
            uint32_t iBPP = 0,
            uint32_t iFrameIndex = 0,
            InuDev::CSlamFrame::ESlamState iSlamStatus = InuDev::CSlamFrame::eNotSupportedState,
            const std::vector<std::array<float, 16>>& iKeyframesPoseInverses = std::vector<std::array<float, 16>>(),
            const InuDev::CSlamStream::Trajectory* iTrajectory = nullptr
        ) = 0;

        /// \brief    Update SlamViewer object view
        /// 
        /// \param[in] iCameraTransform             Camera transform.
        /// \param[in] iSlamMap                     Pointer to Slam Map map.
        /// \param[in] iSlamStatus                  Slam current state.
        /// \param[in] iKeyframesPoseInverses       Keyframes Pose Inverses.
        /// \param[in] iCameraCenters               Camera Centers.
        /// 
        /// \return true indicates that call to UpdateViewer was successfully
        virtual bool  UpdateViewer(
            const std::array<float, 16>& iCameraTransform,
            std::shared_ptr<InuDev::CSlamMap> iSlamMap,
            InuDev::CSlamFrame::ESlamState iSlamStatus,
            const std::vector<std::array<float, 16>>& iKeyframesPoseInverses = std::vector<std::array<float, 16>>(),
            const std::vector<std::pair<std::array<float, 3>, std::vector<int>>>& iCameraCenters = std::vector<std::pair<std::array<float, 3>, std::vector<int>>>()
		)=0;


        /// \brief    Update SlamViewer object view
        /// 
        /// \param[in] iCameraTransform             Camera transform.
        /// \param[in] iSlamMap                     Pointer to Slam Map map.
        /// \param[in] iSlamStatus                  Slam current state.
        /// \param[in] iKeyframesPoseInverses       Keyframes Pose Inverses.
        /// \param[in] iTrajectory                  Camera Trajectory.
        /// 
        /// \return true indicates that call to UpdateViewer was successfully
        virtual bool  UpdateViewer(
            const std::array<float, 16>& iCameraTransform,
            std::shared_ptr<InuDev::CSlamMap> iSlamMap,
            InuDev::CSlamFrame::ESlamState iSlamStatus,
            const std::vector<std::array<float, 16>>& iKeyframesPoseInverses = std::vector<std::array<float, 16>>(),
            const InuDev::CSlamStream::Trajectory* iTrajectory = nullptr
        ) = 0;


        /// \brief    Update SlamViewer object view
        /// 
        /// \param[in] iShowPoints      Show Points on/off.
        /// \param[in] iShowFrames      Show Frames on/off.
        /// \param[in] iShowGraph       Show Graph on/off.
        /// \param[in] iFollowCamera    Follow Camera  on/off.
        /// 
        /// \return true indicates that call to UpdateViewer was successfully
        virtual void SetViewerFlags(
            bool iShowPoints,
            bool iShowFrames,
            bool iShowGraph,
            bool iFollowCamera
        ) = 0;

        enum EDimention
        {
            eX = 0x01,
            eY = 0x02,
            eZ = 0x04
        };

        /// \brief    SetDimention
        /// 
        /// \param[in] iVal      new dimention value.
        /// 
        /// \return true indicates that call to UpdateViewer was successfully
        virtual bool SetDimention(
            EDimention iVal
        ) = 0;

        /// \brief    GetDimention
        /// 
        /// \return Dimention value
        virtual EDimention GetDimention() const = 0;

        // \brief Specifiying if camera is to be locked in place.
        /// 
        /// \param[in] iLock     camera locking/unlocking 
        /// 
        /// \return Returns previous value.
        virtual bool LockCamera(
            bool iLock
        ) = 0;

        /// \brief    Set SlamViewer Colors.
        /// 
        /// \param[in] iBackground     Background color.
        /// \param[in] iCamera         Camera color.
        /// \param[in] iFrames         Frames color.
        /// \param[in] iGraph          Graph color.
        /// \param[in] iPoints         Points color.
        virtual void SetColors(
             uint32_t iBackground, 
             uint32_t iCamera,
             uint32_t iFrames,
             uint32_t iGraph,
             uint32_t iPoints
         ) = 0;
        
        /// \brief    Resize SlamViewer Viewer window.
        /// 
        /// \param[in] iWidth     Slam Viewer Width.
        /// \param[in] iHeight    Slam Viewer Height.
        virtual void Resize(
             uint32_t iWidth,
             uint32_t iHeight
         ) = 0;

    protected:
        /// \brief    constructor
        CSlamViewer();
    
    private:
        static CSlamViewer* sSlamViewer;
    };


    // \brief Set camera location, orientation and rotation.
/// 
/// \param[in] iCameraPos           Camera position and orientation.
///  were 
///  [1] fx (focal length in the x-direction): This is the scaling factor that converts the horizontal pixel units to real-world units. It represents the distance from the camera's optical center to the image plane in the x-direction.
///  [2] skew(usually 0.0) : This parameter accounts for any skew in the camera sensor.Normally, camera sensors have perpendicular axes, so this parameter is often zero.
///  [3] cx(principal point in the x - direction) : It represents the x - coordinate of the principal point, which is the point where the optical axis intersects the image plane.It is the center of projection in the x - direction.
///  [4] fy(focal length in the y - direction) : Similar to fx, this is the scaling factor for the vertical pixel units to real - world units.It represents the distance from the camera's optical center to the image plane in the y-direction.
///  [5] cy(principal point in the y - direction) : Similar to cx, it is the y - coordinate of the principal point, representing the center of projection in the y - direction.
///  [6] k1, k2, k3 : Radial distortion coefficients.These parameters correct for lens distortion, which is typically modeled as radial distortion.The k1, k2, and k3 parameters control the amount of radial distortion.
///  [7] p1, p2 : Tangential distortion coefficients.These parameters correct for any lens imperfections that cause the image to be skewed or tilted.They represent tangential distortion.
///  [8] focal length in the z - direction(usually 1.0) : This is a scaling factor for the depth values.It is often set to 1.0, assuming that the depth values are in the same units as the xand y coordinates.
/// 
/// \return Returns true if succeded.
//virtual bool SetCameraPosition(
//    const cv::Mat& iCameraPos 
//) = 0;

//virtual bool GetCameraPosition(
//    cv::Mat& oCameraPos
//) const = 0;

// \brief The function computes a matrix that performs a counterclockwise rotation of angle degrees about the vector from the origin through the point(x, y, z).
//
//  \param[in] iAngle   Rotation angle in degrees. 
//  \param[in] iX       x-coordinate of the axis of rotation. In this case, it's 1.0, indicating that the rotation is around the x-axis.
//  \param[in] iY       y-coordinate of the axis of rotation. In this case, it's 1.0, indicating that the rotation is around the x-axis.
//  \param[in] iZ       z-coordinate of the axis of rotation. In this case, it's 1.0, indicating that the rotation is around the x-axis.
//virtual bool SetCameraRotation(
//    float iAngle, 
//    float iX,
//    float iY,
//    float iZ
//) = 0;


}
#endif // SLAM_VIEWER_H
