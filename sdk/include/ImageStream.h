/*
* File - ImageStream.h
*
* This file is part of the Inuitive SDK
*
* Copyright (C) 2014-2025 All rights reserved to Inuitive
*
*/

#ifndef __IMAGESTREAM_H__
#define __IMAGESTREAM_H__

#include "StreamsExport.h"
#include "ImageFrame.h"

#include <functional>

namespace InuDev
{
    ////////////////////////////////////////////////////////////////////////
    /// \brief   Interface for Web cam service.
    ///
    /// Role: Controls web cam images streaming service and provides web cam image frames.
    ///
    /// Responsibilities:
    ///      1. Derives CBaseStream interface
    ///      2. Knows how to acquire one web cam image frame (pull)
    ///      3. Knows how to provide a continuous stream of web cam image frames (push)
    ///
    ////////////////////////////////////////////////////////////////////////
    class CImageStream : public CBaseOutputStream
    {
    public:

#define EOutputFormatImage_LIST(_x) \
        _x(Default,0)   /**< Provides CImageFrames with CImageFormat::eBGRA, on Android CImageFormat::eRGBA         */ \
        _x(Raw,1)       /**< Provides CImageFrames as streamed by Inuitive chip, no additional processing on Host   */ \
        _x(BGRA,2)      /**< Provides CImageFrames of CImageFormat::eBGRA format                                    */ \
        _x(RGBA,3)      /**< Provides CImageFrames of CImageFormat::eRGBA format                                    */ \
        _x(BGR,4)       /**< Provides CImageFrame of CImageFormat::eBGR format                                      */ \

#define  EOutputFormatImage_DEF(_x,_y) e##_x = _y,

        enum EOutputFormat
        {
            EOutputFormatImage_LIST(EOutputFormatImage_DEF)
        };

#undef EOutputFormatImage_DEF


#define EPostProcessingImage_LIST(_x) \
        _x(None,0)              /**< Without post processing                                                            */ \
        _x(GammaCorrect,4)      /**< GammaCorrected image, format is similar to eDefault                                */ \

#define EPostProcessingImage_DEF(_x,_y) e##_x = _y,

        enum EPostProcessing
        {
            EPostProcessingImage_LIST(EPostProcessingImage_DEF)
        };

#undef EPostProcessingImage_DEF

        /// \brief    Prototype of callback function which is used by the Register method.
        ///
        /// This function is invoked any time a frame is ready, or if an error occurs. The parameters of this function are:
        /// Caller stream object, received web cam frame and result code.
        using CallbackFunction = std::function<void(std::shared_ptr<CImageStream>, std::shared_ptr<const CImageFrame>,  CInuError)>;

        virtual ~CImageStream() {}

        /// \brief    Retrieves new web cam image frame (pull)
        ///
        /// This method returns when a new frame is ready (blocking) or if an input timeout has elapsed.
        /// It shall be called only after a Start() was is invoked but before any invocation of a Stop() is invoked.
        /// \param[out] oImageFrame    The returned web cam frame (Z-buffer).
        /// \param[in] iTimeout    Function is returned if timeout has elapsed even if no new frame is ready.
        /// \return CInuError    Error code, InDev::eOK if operation successfully completed.
        virtual CInuError GetFrame(std::shared_ptr<const CImageFrame>& oImageFrame, unsigned int iTimeout = CBaseStream::FPS_BASED_TIMEOUT) = 0;

        /// \brief    Registration/De registration for receiving stream of web cam image frames (push)
        ///
        /// The provided callback function is called when a new frame is ready (non-blocking).
        /// It shall be called only after a Start() was is invoked but before any invocation of a Stop() is invoked.
        /// \param[in] iCallback    Callback function which is invoked when a new frame is ready.
        ///                         Send nullptr to unregister for receiving frames.
        /// \param[in] iTimeout    Callback is invoked if a timeout has elapsed even if no new frame is ready.
        /// \return CInuError    Error code, InDev::eOK if operation successfully completed.
        virtual CInuError Register(CallbackFunction iCallback, unsigned int iTimeout = CBaseStream::FPS_BASED_TIMEOUT) = 0;

        /// \brief    Derived interface, Init without initial parameters, EOutputFormat::eDefault will be used
        using CBaseStream::Init;

        /// \brief    Overwrite the default Initialization method
        ///
        /// \param[in] iFormat    - Output format of acquired frames.
        /// \return CInuError
        virtual CInuError Init(EOutputFormat iFormat) = 0;

        /// \brief    Overwrite the default Initialization method
        ///
        /// \param[in] iValue   - EPostProcessing With /Withou GammaCorrect
        /// \return CInuError
        virtual CInuError  Init(EPostProcessing iValue) = 0;

        /// \brief    Overwrite the default Initialization method
        ///
        /// \param[in] iFormat     - Output format of acquired frames.
        /// \param[in] iProcessing - EPostProcessing With/Without GammaCorrect
        /// \return CInuError
        virtual CInuError  Init(EOutputFormat iFormat, EPostProcessing iProcessing) = 0;

        /// \brief    Derived interface, Start without initial parameters, 
        /// auto sensor control state will be defined by the value set inside InuModelDB
        using CBaseStream::Start;

        /// \brief    Service Start.
        ///
        /// Shall be invoked once before starting frames acquisition.
        /// \param[in] iStartSensorControl     Defines whether sensor control should be activate.
        /// \return InuDev::CInuError    Error code, InDev::eOK if operation successfully completed.
        virtual CInuError Start(bool iStartSensorControl) = 0;

        /// \brief    Moves the cropping region of interest in runtime
        ///
        /// Enables to move the region of interest rectangle that was set using the InuSensor::SetChannelCropping before starting the device.
        /// In case InuSensor::SetChannelCropping wasn't called the operation will fail.
        /// Moving the rectangle outside the bouldering of the viewable area will cause the image to freeze.
        /// \param[in] uint32_t iStartX, uint32_t iStartY: sets the position of the upper left corner of the rectangle
        /// \return CInuError
        virtual CInuError SetCroppingROI(uint32_t iStartX, uint32_t iStartY, CCropParams::ECropType iCropType = CCropParams::ECropType::eInternal) = 0;

        /// \brief    LoadIspConfig
        ///
        /// Configures the selected ISP channel according to the parameters in the json file
        /// Using this API will only work in case the ISP stream was already started. 
        /// \param[in] iJsonFileName provides a path to json  file. (i.e “C:\Temp\config.json”)
        /// \return CInuError    Error code, InDev::eOK if operation successfully completed.
        virtual CInuError LoadIspConfig(const std::string& iJsonFileName) = 0;

        /// \brief    SetIspColorTemperature
        ///
        /// Configures the selected ISP channel according to the color temperature provided
        /// Using this API will only work in case the ISP stream was already started.
        /// \param[in] iColorTemperature provides the value of the color temperature.
        /// \return CInuError    Error code, InDev::eOK if operation successfully completed.
        virtual CInuError SetIspColorTemperature(float iColorTemperature) = 0;

        /// \brief    GetIspColorTemperature
        ///
        /// Retrieves the selected ISP channel color temperature
        /// Using this API will only work in case the ISP stream was already started.
        /// \param[out] iColorTemperature provides the value of the color temperature.
        /// \return CInuError    Error code, InDev::eOK if operation successfully completed.
        virtual CInuError GetIspColorTemperature(float& oColorTemperature) = 0;
    };

    inline CImageStream::EPostProcessing operator|(CImageStream::EPostProcessing iLeft, CImageStream::EPostProcessing iRight)
    {
        return static_cast<CImageStream::EPostProcessing>(static_cast<int>(iLeft) | static_cast<int>(iRight));
    }

    inline bool operator &(CImageStream::EPostProcessing iLeft, CImageStream::EPostProcessing iRight)
    {
        return static_cast<CImageStream::EPostProcessing>(static_cast<int>(iLeft) & static_cast<int>(iRight));
    }
}

#endif
