/*
* File - CnnAppFrame.h
*
* This file is part of the Inuitive SDK
*
* Copyright (C) 2014-2025 All rights reserved to Inuitive
*
*/

#ifndef __CNNAPPFRAME_H__
#define __CNNAPPFRAME_H__

#include "ImageFrame.h"
#include "GeneralFrame.h"

#include <array>

namespace InuDev
{
    ////////////////////////////////////////////////////////////////////////
    /// \brief    Represents generic buffer that is provided by some of InuDev streams
    ///
    /// Responsibilities:
    ///      1. Buffer attributes: data and size.
    ///      2. Memory management control.
    ///
    /// Comment: The interpretation of provided buffers should be done by the caller application.
    ///          The caller application should be familiar with the internal format of
    ///          each provided frame.
    ////////////////////////////////////////////////////////////////////////

    class CCnnAppFrame : public CGeneralFrame
    {
    public:

#define ECnnAppOutputType_LIST(_x)                                                  \
        _x(ObjectDetection,0)   /**< Object detection SSD fast but less accurate */ \
        _x(Segmentation,1)                                                          \
        _x(Classification,2)                                                        \
        _x(FaceRecognition,3)                                                       \
        _x(ObjectDetectionYoloV3,4) /**< Similar behavior as eObjectDetection but a different network(YoloV3) slower & accurate. */ \
        _x(EnrollFace,5)                                                            \
        _x(Yolact,6)                                                                \
        _x(ObjectDetectionYoloV7,7)                                                 \
        _x(PoseDetection,11)                                                        \
        _x(HandDetection, 12)                                                       \

#define ECnnAppOutputType_DEF(_y,_n) e##_y = _n,

        /**
         * Define CnnApp Stream's Output formats
         */
        enum EOutputType
        {
            ECnnAppOutputType_LIST(ECnnAppOutputType_DEF)
        };

#undef ECnnAppOutputType_DEF

        struct CPoseKeyPoint
        {
            CPoint2D P;
            float Conf;
        };

        struct CDetectedObject
        {
            /// \brief      Classification identifier of this object
            std::string ClassID;

            /// \brief      Confidence score of this object
            float Confidence;

            /// \brief      Top Left coordinates of detected object.
            CPoint2D ClosedRectTopLeft;

            /// \brief      Size of recognized face.
            CPoint2D ClosedRectSize;

            /// \brief      Color of the object(if applicable - Yolact)
            double ObjectColor[4];
        };

        /**
         *
         * The 17 key points define a skeleton figure by connecting pairs of points representing
         * a human pose, each pair of points corresponds to a line segment connecting the points in
         * the given order:
         *
         *
         *
         * static int YoloV7Skeleton[][2] = {
         *     {15, 13},
         *     {13, 11},
         *     {16, 14},
         *     {14, 12},
         *     {11, 12},
         *     {5, 11},
         *     {6, 12},
         *     {5, 6},
         *     {5, 7},
         *     {6, 8},
         *     {7, 9},
         *     {8, 10},
         *     {0, 1},
         *     {0, 2},
         *     {1, 3},
         *     {2, 4},
         *     {3, 5},
         *     {4, 6}
         * };
         *
         */

        struct CDetectedPose : public CDetectedObject
        {
            static constexpr int KP_NUM_MAX_P = 18;

#if __cplusplus > 201402L
            const std::array<std::pair<unsigned int, unsigned int >, KP_NUM_MAX_P> YoloV7Skeleton = {
                std::make_pair(15, 13),
                std::make_pair(13, 11),
                std::make_pair(16, 14),
                std::make_pair(14, 12),
                std::make_pair(11, 12),
                std::make_pair(5, 11),
                std::make_pair(6, 12),
                std::make_pair(5, 6),
                std::make_pair(5, 7),
                std::make_pair(6, 8),
                std::make_pair(7, 9),
                std::make_pair(8, 10),
                std::make_pair(0, 1),
                std::make_pair(0, 2),
                std::make_pair(1, 3),
                std::make_pair(2, 4),
                std::make_pair(3, 5),
                std::make_pair(4, 6)
            };
#else
            const std::pair<unsigned int, unsigned int > YoloV7Skeleton[KP_NUM_MAX_P] = {
                { std::make_pair(15, 13)}, 
                { std::make_pair(13, 11)},
                { std::make_pair(16, 14)},
                { std::make_pair(14, 12)},
                { std::make_pair(11, 12)},
                { std::make_pair(5, 11)},
                { std::make_pair(6, 12)},
                { std::make_pair(5, 6)},
                { std::make_pair(5, 7)},
                { std::make_pair(6, 8)},
                { std::make_pair(7, 9)},
                { std::make_pair(8, 10)},
                { std::make_pair(0, 1)},
                { std::make_pair(0, 2)},
                { std::make_pair(1, 3)},
                { std::make_pair(2, 4)},
                { std::make_pair(3, 5)},
                { std::make_pair(4, 6)} 
            };
#endif
            uint32_t NumberOfKeyPoints;

            std::array<CPoseKeyPoint, KP_NUM_MAX_P> KeyPoints;
        };

        struct CClassificationData
        {
            /// \brief      Classification identifier of this object
            std::string ClassID;

            /// \brief      Confidence score of this object
            float Confidence;
        };

#define EFacePose_LIST(_x) \
            _x(None,0)      /**< Unrecognized position                      */ \
            _x(Left,1)      /**< Looking left (Horizontal                   */ \
            _x(Right,2)     /**< Looking right (Horizontal)                 */ \
            _x(Top,3)       /**< Looking top (Vertical)                     */ \
            _x(Bottom,4)    /**< Looking bottom (Vertical)                  */ \
            _x(Center,5)    /**< Looking to the center (Horizontal/Vertical */ \

#define EFacePose_DEF(_y,_n) e##_y = _n,

        /// \brief Face position
        enum EFacePose
        {
            EFacePose_LIST(EFacePose_DEF)
        };

#undef EFacePose_DEF

        struct CRecognizedFace
        {
            /// \brief  Classification identifier of this object
            std::string FaceID;

            /// \brief  Confidence score of this object
            float Confidence;

            /// \brief  Top Left coordinates of detected object.
            CPoint2D ClosedRectTopLeft;

            /// \brief  Size of recognized face.
            CPoint2D ClosedRectSize;

            /// \brief  Horizontal face position (Left/Right/Center)
            EFacePose PoseH;

            /// \brief  Vertical face position (Top/Bottom/Center)
            EFacePose PoseV;

            /// \brief  Number of landmark points
            static const int LANDMARKS_POINTS = 5;

            /// \brief  landmark points (eyes, nose, mouth)
            CPoint<2, uint32_t> Landmarks[LANDMARKS_POINTS];
        };

#define EHandGesture_LIST(_x) \
            _x(NoneHand,0) /**< No gesture detected */  \
            _x(OpenHand,1)                              \
            _x(CloseHand,2)                             \
            _x(PointRight,3)                            \
            _x(PointLeft,4)                             \
            _x(ThumbUp,5)                               \
            _x(One, 6)                                  \

#define EHandGesture_DEF(_y,_n) e##_y = _n,

        enum EHandGesture
        {
            EHandGesture_LIST(EHandGesture_DEF)
        };

#undef EHandGesture_DEF

#define EHandSide_LIST(_x)      \
        _x(RightHand,0)         \
        _x(LeftHand,1)          \

#define EHandSide_DEF(_y,_n) e##_y = _n,

        enum EHandSide
        {
            EHandSide_LIST(EHandSide_DEF)
        };
        
#undef EHandSide_DEF

        struct CDetectedHand
        {
            static const int HAND_LANDMARKS_POINTS = 21;

#if __cplusplus > 201402L
            const std::array<std::pair<unsigned int, unsigned int >, HAND_LANDMARKS_POINTS> HandConnectivitySkeleton = {
                std::make_pair(0, 1),
                std::make_pair(1, 2),
                std::make_pair(2, 3),
                std::make_pair(3, 4),
                std::make_pair(0, 5),
                std::make_pair(5, 6),
                std::make_pair(6, 7),
                std::make_pair(7, 8),
                std::make_pair(5, 9),
                std::make_pair(9, 10),
                std::make_pair(10, 11),
                std::make_pair(11, 12),
                std::make_pair(9, 13),
                std::make_pair(13, 14),
                std::make_pair(14, 15),
                std::make_pair(15, 16),
                std::make_pair(13, 17),
                std::make_pair(17, 18),
                std::make_pair(18, 19),
                std::make_pair(19, 20),
                std::make_pair(0, 17)
            };
#else
            const std::pair<unsigned int, unsigned int > HandConnectivitySkeleton[HAND_LANDMARKS_POINTS] = {
                { std::make_pair(0, 1)},
                { std::make_pair(1, 2)},
                { std::make_pair(2, 3)},
                { std::make_pair(3, 4)},
                { std::make_pair(0, 5)},
                { std::make_pair(5, 6)},
                { std::make_pair(6, 7)},
                { std::make_pair(7, 8)},
                { std::make_pair(5, 9)},
                { std::make_pair(9, 10)},
                { std::make_pair(10, 11)},
                { std::make_pair(11, 12)},
                { std::make_pair(9, 13)},
                { std::make_pair(13, 14)},
                { std::make_pair(14, 15)},
                { std::make_pair(15, 16)},
                { std::make_pair(13, 17)},
                { std::make_pair(17, 18)},
                { std::make_pair(18, 19)},
                { std::make_pair(19, 20)},
                { std::make_pair(0, 17)}
            };
#endif

            EHandGesture Gesture;
            EHandSide Side;
            std::array<CPoint<2, uint32_t>, HAND_LANDMARKS_POINTS> HandPoints;
        };

    public:

        /// \brief    Constructs empty (zero size) buffer
        INUSTREAMS_API CCnnAppFrame();

        /// \brief    Constructor.
        /// \param[in] bufferSize    generated buffer size.
        INUSTREAMS_API CCnnAppFrame(uint32_t iBufferSize) : CGeneralFrame(iBufferSize){}

        /// \brief    Destructor.
        INUSTREAMS_API virtual ~CCnnAppFrame() {}

        /// \brief    Getter for face recognition frame data
        INUSTREAMS_API std::shared_ptr<std::vector<CRecognizedFace>> GetFaceData() const;

        /// \brief    Getter for object detection frame data
        INUSTREAMS_API std::shared_ptr<std::vector<CDetectedObject>> GetObjectData() const;

        /// \brief    Getter for pose detection frame data
        INUSTREAMS_API std::shared_ptr<std::vector<CDetectedPose>> GetPoseData() const;

        /// \brief    Getter for classification frame data
        INUSTREAMS_API std::shared_ptr<CClassificationData>  GetClassificationData() const;

        /// \brief    Getter for segmentation frame data
        INUSTREAMS_API std::shared_ptr<CImageFrame>  GetSegmentationData() const;

        /// \brief    Getter for hand detection frame data
        INUSTREAMS_API std::shared_ptr<std::vector<CDetectedHand>> GetHandsData() const;

        /// \brief    Getter for CnnType
        INUSTREAMS_API EOutputType GetOutputType() const;

        /// \brief    Getter for enrollment status
        INUSTREAMS_API CInuError GetEnrollmentStatus() const;
        
        INUSTREAMS_API int GetWidth() const { return mWidth; }

        INUSTREAMS_API int GetHeight() const { return mHeight; }


    protected:

        /// \brief      CnnType - Object/Face/Segmentation/Classification
        EOutputType mOutputType;

        /// \brief      Collection of all detected objects
        std::shared_ptr<std::vector<CDetectedObject>> mDetectedObjects;

        /// \brief      Collection of all detected poses
        std::shared_ptr<std::vector<CDetectedPose>> mDetectedPoses;

        /// \brief      Collection of all detected faces
        std::shared_ptr<std::vector<CRecognizedFace>> mDetectedFaces;

        /// \brief      Collection of all detected hands
        std::shared_ptr<std::vector<CDetectedHand>> mDetectedHands;

        /// \brief      Classification data
        std::shared_ptr<CClassificationData> mClassificationData;

        /// \brief      Segmentation data 
        std::shared_ptr<CImageFrame> mSegmentationData;

        /// \brief      Error representing enrollment status
        int mEnrollmentStatus;


        int mWidth;

        int mHeight;

    private:

    };
}

#endif // __CNNAPPFRAME_H__
