/*
* File - ImageFrame.h
*
* This file is part of the Inuitive SDK
*
* Copyright (C) 2014-2025 All rights reserved to Inuitive
*
*/

#ifndef __IMAGEFRAME_H__
#define __IMAGEFRAME_H__

#include "StreamsExport.h"

#include "GeneralFrame.h"
#include "InuSensor.h"

#include <map>

namespace InuDev
{
    struct CImageFrameParams
    {
       uint16_t  frameStartX = 0;
       uint16_t  frameStartY = 0;
       uint16_t  frameWidth = 0;
       uint16_t  frameHeight = 0;
       EInterleaveMode InterleaveMode = eDefaultInterleaveMode;
    };

    ////////////////////////////////////////////////////////////////////////
    /// \brief    Represents  an image that is  provided  by InuDev streams
    ///
    /// Responsibilities:
    ///      1. Image attributes: format, scale, width, height and number of bytes per pixel.
    ///      2. Knows how to manage the image buffer.
    ///
    ////////////////////////////////////////////////////////////////////////
    class CImageFrame : public CGeneralFrame
    {

    public:

#define EAlgorithmSource_LIST(_x) \
            _x(NoAlgorithm,0)              /**< Registration is disabled         */ \
            _x(AlgorithmByHW,1)              /**< Registration running in the HW   */ \
            _x(AlgorithmBySDK,2)             /**< Registration running in the SDK  */ 

#define EAlgorithmSource_DEF(_y,_n) e##_y = _n,

        enum EAlgorithmSource
        {
            EAlgorithmSource_LIST(EAlgorithmSource_DEF)
        };

#undef EAlgorithmSource_DEF

        /// \brief    Constructs empty (zero size) frame
        INUSTREAMS_API CImageFrame();

        /// \brief    Constructor.
        /// \param[in] iWidth         Image width.       (full buffer width)
        /// \param[in] iHeight        Image height.
        /// \param[in] iImageWidth    Image width.       (real size of image inside the buffer)
        /// \param[in] iImageHeight   Image height.
        /// \param[in] iStartX        X offset inside the buffer
        /// \param[in] iStartY        Y offset inside the buffer
        /// \param[in] iFormat        Image format (which defines  the number of bytes  per pixel).
        /// \param[in] iMinDisparity
        /// \param[in] iMaxDisparity
        INUSTREAMS_API CImageFrame(unsigned int iWidth,
            unsigned int iHeight,
            unsigned int iImageWidth,
            unsigned int iImageHeight,
            unsigned short iStartX,
            unsigned short iStartY,
            unsigned int iFormat,
            unsigned int iMinDisparity = 0,
            unsigned int iMaxDisparity = 0);


        /// \brief    Constructor.
        /// \param[in] iData          Data buffer.
        /// \param[in] iWidth         Image width.      (full buffer width)
        /// \param[in] iHeight        Image height.
        /// \param[in] iImageWidth    Image width.      (real size of image inside the buffer)
        /// \param[in] iImageHeight   Image height.
        /// \param[in] iStartX        X offset inside the buffer
        /// \param[in] iStartY        Y offset inside the buffer
        /// \param[in] iFormat    Image format (which defines  the number of bytes  per pixel).
        /// \param[in] iOwnData    If this flag is true then this CImageFrame object is responsible for freeing the buffer
        INUSTREAMS_API CImageFrame(InuDev::byte*  iData,
            unsigned int iWidth,
            unsigned int iHeight,
            unsigned int iImageWidth,
            unsigned int iImageHeight,
            unsigned short iStartX,
            unsigned short iStartY,
            unsigned int iFormat,
            bool iOwnData = true);

        /// \brief    Destructor.
        INUSTREAMS_API virtual ~CImageFrame() {}

        /// \brief    Image Size - number of pixels
        unsigned int ImageSize() const { return mWidth * mHeight; }

        /// \brief    Image Size - number of pixels
        unsigned int BufferSize() const { return GetDataSize(); }

        /// \brief    Image width
        unsigned int Width() const { return mWidth; }

        /// \brief    Image height
        unsigned int Height() const { return mHeight; }

        /// \brief    Width of image that is cropped by depth engine, is relevant when the image padding is requested. CroppedImageWidth <=  Width
        unsigned int CroppedImageWidth() const { return mCroppedImageWidth; }

        /// \brief    Height of image  that is cropped by depth engine, is relevant when the image padding is requested. CroppedImageHeight <=  Height
        unsigned int CroppedImageHeight() const { return mCroppedImageHeight; }

        /// \brief    Top left width offset of cropped image, is relevant when the image padding is requested. CroppedImageTopLeftW >= 0
        unsigned short CroppedImageTopLeftW() const { return mCroppedImageTopLeftW; }

        /// \brief    Top left height offset of cropped image, is relevant when the image padding is requested. CroppedImageTopLeftH >= 0
        unsigned short CroppedImageTopLeftH() const { return mCroppedImageTopLeftH; }

        /// \brief    Image format
        unsigned int Format() const    { return mFormat; }

		/// \brief  Set width
		void SetFormat(unsigned int iFormat) { mFormat = iFormat; }

		/// \brief  Set width
		void SetWidth(unsigned int iWidth) { mWidth = iWidth; }

		/// \brief  Set width
		void SetHeight(unsigned int iHeight) { mHeight = iHeight; }

		/// \brief  Set CroppedImageWidth
		void SetCroppedImageWidth(unsigned int iCroppedImageWidth) { mCroppedImageWidth = iCroppedImageWidth; }

		/// \brief  Set CroppedImageHeight
		void SetCroppedImageHeight(unsigned int iCroppedImageHeight) { mCroppedImageHeight = iCroppedImageHeight; }

		void SetCroppedImageTopLeftW(unsigned int iCroppedImageTopLeftW) { mCroppedImageTopLeftW = iCroppedImageTopLeftW; }

		void SetCroppedImageTopLeftH(unsigned int iCroppedImageTopLeftH) { mCroppedImageTopLeftH = iCroppedImageTopLeftH; }


        /// \brief    Number of bytes that are used to represent each pixel.
        INUSTREAMS_API unsigned int BytesPerPixel() const;

        /// \brief    Exposure parameters while this image was grabbed. The key refers to the sensor ID.
        const std::map<uint16_t, CExposureParams>& GetSensorsExposureParams() const { return mExposureParams; }

        /// \brief    Returns read out time.
        const uint64_t GetReadoutTime() const { return mReadoutTime; }

        /// \brief    Number of invalid pixels received by depth calculation
        uint32_t GetNumOfInvalidDepthPixels() const { return  mNumOfInvalidDepthPixels; }

        /// \brief      Set depth scale value as 1mm/depthscale
        unsigned int  GetDepthScale() const { return mDepthScale; }

        /// \brief      Set Depth bit starting position(from iDepthPosition to MSB)
        unsigned int  GetDepthPosition() const { return mDepthPosition; }

        /// \brief      Get the Depth Registration execution source (none, SDK, or FW)
        EAlgorithmSource  GetDepthRegistrationType() const { return mDepthRegistrationType; }

        /// \brief      Get the Webcam undistortion execution source (none, SDK, or FW)
        EAlgorithmSource  GetUndistortionType() const { return mUndistortionType; }

    protected:

        /// \brief     Image width (full buffer width)
        unsigned int mWidth;

        /// \brief     Image height (full buffer height)
        unsigned int mHeight;

        /// \brief    Width of image that is cropped by depth engine, is relevant when the image padding is requested. CroppedImageWidth <= Width
        unsigned int mCroppedImageWidth;

        /// \brief    Height of image  that is cropped by depth engine, is relevant when the image padding is requested. CroppedImageHeight <= Height
        unsigned int mCroppedImageHeight;

        /// \brief    Top left width offset of cropped image, is relevant when the image padding is requested. CroppedImageTopLeftW >= 0
        unsigned short mCroppedImageTopLeftW;

        /// \brief    Top left height offset of cropped image, is relevant when the image padding is requested. CroppedImageTopLeftH >= 0
        unsigned short mCroppedImageTopLeftH;

        /// \brief     Image Format
        unsigned int mFormat;

        /// \brief    Holds the ET, digital and analog gain for one stream. The key refers to the sensor ID.
        std::map<uint16_t, CExposureParams> mExposureParams;

        /// \brief    Holds the read out time in nano seconds. Read out time is the time in which the pixels from the sensor starts to recieved in the chip
        uint64_t mReadoutTime;

        /// \brief    Number of invalid pixels received by depth calculation
        uint32_t  mNumOfInvalidDepthPixels;

        unsigned int mMinDisparity;

        unsigned int mMaxDisparity;

        /// \brief    Depth scale factor: 1mm/scalefactor as Z quantization resolution.
        unsigned int mDepthScale;

        /// \brief    Depth representation start from this bit to MSB.
        unsigned int mDepthPosition;

        /// \brief    Indication if and how the depth to webcam registration was executed 
        EAlgorithmSource mDepthRegistrationType;

        /// \brief    Indication of whether and how the depth to webcam undistortion was executed 
        EAlgorithmSource mUndistortionType;
    };
}

#endif // __IMAGEFRAME_H__
