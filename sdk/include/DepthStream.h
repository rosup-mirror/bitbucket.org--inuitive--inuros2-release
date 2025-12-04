/*
* File - DepthStream.h
*
* This file is part of the Inuitive SDK
*
* Copyright (C) 2014-2025 All rights reserved to Inuitive
*
*/


#ifndef __DEPTHSTREAM_H__
#define __DEPTHSTREAM_H__

#include "ImageFrame.h"
#include "BaseOutputStream.h"
#include "DepthProperties.h"

#include <functional>

namespace InuDev
{
    struct CDepthFilterParams
    {
        enum InputTypes
        {
            eDepth = 0,
            eDisparityNoStretch = 1,
            eDisparityStretch = 2,
            eBasicOptions = 2,
            eLeftY = 3,
            eRightY = 4,
            eOption6 = 6,
            eOption7 = 7,
            eOption8 = 8,
            eOption9 = 9
        };

        enum ColorTypes
        {
            eColor = 0,
            eGray = 1
        };

        CDepthFilterParams() : filterType(eDepth), colorType(eColor) {}
        InputTypes filterType;
        ColorTypes colorType;
    };


    ////////////////////////////////////////////////////////////////////////
    /// \brief   Interface for Depth service.
    ///
    /// Role: Controls depth images streaming service and provides depth image frames.
    ///
    /// Responsibilities:
    ///      1. Derives CBaseStream interface
    ///      2. Knows how to acquire one depth image frame (pull)
    ///      3. Knows how to provide a continuous stream of depth image frames (push)
    ///
    ////////////////////////////////////////////////////////////////////////

    class CDepthStream : 
        public CBaseOutputStream, 
        virtual public CDepthProperties
    {
    public:

#define EOutputFormatDepth_LIST(_x) \
            _x(Default,0)   /**< Provides CImageFrame with CImageFormat::eDepth */ \
            _x(Raw,1)       /**< Provides CImageFrame with EImageFormat::eDepth or EImageFormat::eDisparity  as streamed by Inuitive's chip, no additional processing on Host */ \
            _x(BGRA,2)      /**< Provides CImageFrames of CImageFormat::eBGRA format */ \
            _x(RGBA,3)      /**< Provides CImageFrames of CImageFormat::eRGBA format */ \
            _x(Depth,4)     /**< Provides CImageFrames of CImageFormat::eDepth */ \
            _x(RGB,5)       /**< Provides CImageFrame with EImageFormat::eRGB colored Z-map, blue for high Z values and red for low Z values */ \

#define EOutputFormatDepth_DEF(_y,_n) e##_y = _n,

        /**
         * Define Depth Stream's Output formats
         */
        enum EOutputFormat
        {
            EOutputFormatDepth_LIST(EOutputFormatDepth_DEF)
        };

        /// \brief    Prototype of callback function which is used by the Register method.
        ///
        /// This function is invoked any time a frame is ready, or if an error occurs. The parameters of this function are:
        /// Caller stream object, received depth frame and result code.
        using CallbackFunction = std::function<void(std::shared_ptr<CDepthStream>, std::shared_ptr<const CImageFrame>, CInuError)>;

        virtual ~CDepthStream() {}

        /// \brief    Derived interface, Init without initial parameters, EOutputFormat::eDefault will be used
        using CBaseStream::Init;

        /// \brief    Service initialization.
        ///
        /// Shall be invoked once before starting frames acquisition.
        /// \param[in] iFormat    EOutputFormat of acquired frames.
        /// \param[in] iProcessing    Post Processing algorithms that should be invoked (bitwise of all EPostProcessing modes).
        /// \return InuDev::CInuError    Error code, InDev::eOK if operation successfully completed.
        virtual CInuError         Init(
            EOutputFormat iFormat, 
            InuDev::CDepthProperties::EPostProcessing iProcessing = EPostProcessing::eDefaultPP
        ) = 0;

        /// \brief    Derived interface, Start without initial parameters, 
        /// auto sensor control state will be defined by the value set inside InuModelDB
        using CBaseStream::Start;

        /// \brief    Service Start.
        ///
        /// Shall be invoked once before starting frames acquisition.
        /// \param[in] iStartSensorControl     Defines whether sensor control should be activate.
        /// \return InuDev::CInuError    Error code, InDev::eOK if operation successfully completed.
        virtual CInuError Start(bool iStartSensorControl) = 0;

        /// \brief    StartMipi.
        ///
        /// Shall be invoked once after a call to "Start" in order to start transmitting frames over Mipi.
        /// This functionality is applicable only when complex graph with mipi connectors are in used.
        /// If several streams should be transmitted over mipi then the order of activation should be:
        /// "Start" all streams then "StartMipi" of all streams
        /// \return InuDev::CInuError    Error code, InDev::eOK if operation successfully completed.
        virtual CInuError StartMipi() = 0;

        /// \brief    StopMipi.
        ///
        /// Shall be invoked once after "Stop" in order to stop transmitting frames over Mipi.
        /// This functionality is applicable only when complex graph with mipi connectors are in used.
        /// If several streams should stop transmitting over mipi then the order of activation should be:
        /// "Stop" all streams then "StopMipi" of all streams then "Terminate" all streams.
        /// \return InuDev::CInuError    Error code, InDev::eOK if operation successfully completed.
        virtual CInuError StopMipi()  = 0;

        /// \brief    Retrieves new depth image frame (pull)
        ///
        /// This method returns when a new frame is ready (blocking) or if an input timeout has elapsed.
        /// It shall be called only after a Start() was is invoked but before any invocation of a Stop() is invoked.
        /// \param[out] oDepthFrame    The returned depth frame (Z-buffer).
        /// \param[in] iTimeout    Function is returned if timeout has elapsed even if no new frame is ready.
        /// \return CInuError    Error code, InDev::eOK if operation successfully completed.
        virtual CInuError GetFrame(std::shared_ptr<const CImageFrame>& oDepthFrame, unsigned int iTimeout = CBaseStream::FPS_BASED_TIMEOUT) = 0;

        /// \brief    Registration/De registration for receiving stream of depth image frames (push)
        ///
        /// The provided callback function is called when a new frame is ready (non-blocking).
        /// It shall be called only after a Start() was is invoked but before any invocation of a Stop() is invoked.
        /// \param[in] iCallback    Callback function which is invoked when a new frame is ready.
        ///                         Send nullptr to unregister for receiving frames.
        /// \param[in] iTimeout    Callback is invoked if a timeout has elapsed even if no new frame is ready.
        /// \return CInuError    Error code, InDev::eOK if operation successfully completed.
        virtual CInuError Register(CallbackFunction iCallback, unsigned int iTimeout = CBaseStream::FPS_BASED_TIMEOUT) = 0;

        /// \brief    Moves the cropping region of interest in runtime
        ///
        /// Enables to move the region of interest rectangle that was set using the InuSensor::SetChannelCropping before starting the device.
        /// In case InuSensor::SetChannelCropping wasn't called the operation will fail.
        /// Moving the rectangle outside the bouderies of the viewable area will cause the image to freeze.
        /// \param[in] uint32_t iStartX, uint32_t iStartY: sets the position of the upper left corner of the rectangle
        /// \return CInuError
        virtual CInuError SetCroppingROI(uint32_t iStartX, uint32_t iStartY, CCropParams::ECropType iCropType = CCropParams::ECropType::eInternal) = 0;

        virtual CInuError SetDisplayParams(const CDepthFilterParams& params) = 0;
        virtual CInuError GetDisplayParams(CDepthFilterParams& params) = 0;
    };
}

#endif
