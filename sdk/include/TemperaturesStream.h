/*
* File - TemperaturesStream.h
*
* This file is part of the Inuitive SDK
*
* Copyright (C) 2014-2025 All rights reserved to Inuitive
*
*/

#ifndef __TEMPSTREAM_H__
#define __TEMPSTREAM_H__

#include <functional>
#include <vector>
#include <map>

#include "BaseOutputStream.h"
#include "BaseFrame.h"

namespace InuDev
{
    ////////////////////////////////////////////////////////////////////////
    /// \brief   CTemperaturesFrame.
    ///
    /// Role: Provides the temperatures information that was read from the various temperatures sensors
    ///       embedded in the device.
    ////////////////////////////////////////////////////////////////////////
    class CTemperaturesFrame : public CBaseFrame
    {
    public:
        /// \brief   Represents the various temperature sensors.
        ///          The values will be used with bitwise operands in CTemperaturesStream::Init function
        enum ESensorTemperatureType
        {
            eSensorLeft = 1,       ///<  The first IR sensor
            eSensorRight = 2,       ///<  The second  IR sensor - not supported in 4.5 sensors
            ePVT = 4,           ///<  Temperature sensor on the NU4000 chip
            eAll = eSensorLeft | eSensorRight | ePVT   ///<  All Temperature sensors   
        };


        /// \brief    Constructs empty (zero size) buffer
        INUSTREAMS_API CTemperaturesFrame() {}

        /// \brief   Retrieve temperature value from specified temperature sensor
        const CInuError GetTemperature(ESensorTemperatureType iSensorTemperatureType, float& oTemperature) const
        {
            CInuError eStatus = eOK;
            if (Temperatures.find(iSensorTemperatureType) == Temperatures.end())
            {
                return eInternalError;
            }

            oTemperature = Temperatures.at(iSensorTemperatureType);
            return eStatus;
        }


        std::map<ESensorTemperatureType, float> Temperatures;
    };

    ////////////////////////////////////////////////////////////////////////
    /// \brief   Interface for Temperatures Stream.
    ///
    /// Role: Enables to receive temperature from various temperature sensors embeded in the device.
    ///       The caller application should be familiar with provided frames and should know how to interpret them.
    ///
    /// Responsibilities:
    ///      1. Derives CBaseOutputStream interface
    ///      2. Knows how to acquire one temperature frame (pull)
    ///      3. Knows how to provide a continuous stream of temperatures frames (push)
    ///
    ////////////////////////////////////////////////////////////////////////
    class CTemperaturesStream : public CBaseOutputStream
    {
    public:

        /// \brief    Prototype of callback function which is used by the Register method.
        ///
        /// This function is invoked any time a frame is ready, or if an error occurs. The parameters of this function are:
        /// Caller stream object, received Temperatures frame and result code.
        using CallbackFunction = std::function<void(std::shared_ptr<CTemperaturesStream>, std::shared_ptr<const CTemperaturesFrame>, CInuError)>;



        virtual ~CTemperaturesStream() {}

        using CBaseStream::Init;

        /// \brief    Service initialization.
        ///
        /// Shall be invoked once before starting frames acquisition.
        /// \return InuDev::CInuError    Error code, InDev::eOK if operation successfully completed.
        virtual CInuError         Init() = 0;

        /// \brief    Retrieves CTemperaturesStream frame (pull)
        ///
        /// This method returns when a new CTemperaturesFrame is ready (blocking) or if an input timeout has elapsed.
        /// It shall be called only after a Start() was is invoked and but before any invocation of a Stop() is invoked.
        /// \param[out] oTemperatureFrame    Array of CTemperaturesFrame sensor values.
        /// \param[in] iTimeout    Function is returned if timeout has elapsed even if no new frame is ready.
        /// \return CInuError    Error code, InDev::eOK if operation successfully completed.
        virtual CInuError GetFrame(std::shared_ptr<const CTemperaturesFrame>& oTemperatureFrame, unsigned int iTimeout = CBaseStream::FPS_BASED_TIMEOUT) = 0;

        /// \brief    Registration/Unregistration for receiving stream of general frames (push)
        ///
        /// The provided callback function is called when a new frame is ready (non-blocking).
        /// It shall be called only after a Start() was is invoked and but before any invocation of a Stop() is invoked.
        /// \param[in] iCallback    Callback function which is invoked when a new frame is ready.
        ///                         Send nullptr to unregister for receiving frames.
        /// \param[in] iTimeout    Callback is invoked if a timeout has elapsed even if no new frame is ready.
        /// \return CInuError    Error code, InDev::eOK if operation successfully completed.
        virtual CInuError Register(CallbackFunction iCallback, unsigned int iTimeout = CBaseStream::FPS_BASED_TIMEOUT) = 0;
    };
}

#endif
