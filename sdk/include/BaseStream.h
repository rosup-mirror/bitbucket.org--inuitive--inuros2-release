/*
* File - BaseStream.h
*
* This file is part of the Inuitive SDK
*
* Copyright (C) 2014-2025 All rights reserved to Inuitive
*
*/

#ifndef __BASESTREAM_H__
#define __BASESTREAM_H__

#include "BaseFrame.h"
#include <memory>
#include <functional>

namespace InuDev
{
    /// \brief    Stream's state is always one of EStreamState
    enum EStreamState
    {
        eUninitialized = 0,
        eInitialized,
        eStarted,
        eSensorDisconnected       /// Sensor is disconnected
    };

    ////////////////////////////////////////////////////////////////////////
    /// \brief   Common interface for all InuDev NUI streams.
    ///
    /// Role: Base class for all streams classes. It defines an interface that should be implemented by all derived classes.
    ///
    /// Responsibilities:
    ///      1. Knows how to control the service (Init, Terminate, Start and Stop)
    ///      2. Implements a state machine (more details in Reference Manual)
    ////////////////////////////////////////////////////////////////////////
    class CBaseStream
    {
    public:

        /// \brief    Default timeout for frames acquisition.
        ///
        /// Default is FPS based, which means that timeout is derived from the configured number of frames per second
        static const unsigned int FPS_BASED_TIMEOUT = 0;

        static const uint64_t RECORD_INFINITE = std::numeric_limits<uint64_t>::max();

        virtual ~CBaseStream() {}

        /// \brief    Prototype of callback function which is used by the Register method.
        ///
        /// This function is invoked any time a frame is ready, or if an error occurs. The parameters of this function are:
        /// Caller stream object, received depth frame and result code.
        using CallbackFunction = std::function<void(std::shared_ptr<CBaseStream>, std::shared_ptr<const CBaseFrame>, CInuError)>;

        /// \brief    Service initialization.
        ///
        /// Shall be invoked once before starting frames acquisition.
        /// \return CInuError    Operation status which indicates on success or failure.
        virtual CInuError Init() = 0;

        /// \brief    Service termination.
        ///
        /// Shall be invoked when the service is no longer in use and after frames acquisition has stopped.
        /// \return CInuError    Operation status which indicates success or failure.
        virtual CInuError Terminate() = 0;

        /// \brief    Start acquisition of frames.
        ///
        /// Shall be invoked only after the service is successfully initialized and before any request
        /// for new frame (push or pull).
        /// \return CInuError    Operation status.
        virtual CInuError Start() = 0;

        /// \brief    Stop acquisition of frames.
        ///
        /// Shall be invoked after requests for frames are no longer sent and before service termination
        /// (only if Start() was invoked).
        /// \brief    Stream state information.
        /// \return EStreamState    Stream's current state.
        virtual EStreamState State() const = 0;
        /// \return CInuError    Operation status which indicates success or failure.
        virtual CInuError Stop() = 0;


        /// \brief    Final stream channel ID as recieved from InuService.
        /// \return CInuError    returns error if the stream is not initialized 
		/// or if the channel is invalid, Otherwise returns eOK.
        virtual CInuError GetChannel(uint32_t& oChannelID) = 0;

        /// \brief    Final stream channel ID as recieved from InuService.
        /// \return CInuError    returns error if the stream is not initialized 
        /// or if the channel is invalid, Otherwise returns eOK.
        virtual CInuError GetChannel(std::string& oChannelID) = 0;

        /// \brief    Retrieves new depth image frame (pull)
        ///
        /// This method returns when a new frame is ready (blocking) or if an input timeout has elapsed.
        /// It shall be called only after a Start() was is invoked but before any invocation of a Stop() is invoked.
        /// \param[out] oFrame    The returned depth frame (Z-buffer).
        /// \param[in] iTimeout    Function is returned if timeout has elapsed even if no new frame is ready.
        /// \return CInuError    Error code, InDev::eOK if operation successfully completed.
        virtual CInuError GetFrame(std::shared_ptr<const CBaseFrame>& oFrame, unsigned int iTimeout = CBaseStream::FPS_BASED_TIMEOUT) = 0;

        /// \brief    Registration/De registration for receiving stream of base frames (push)
        ///
        /// The provided callback function is called when a new frame is ready (non-blocking).
        /// It shall be called only after a Start() was is invoked but before any invocation of a Stop() is invoked.
        /// \param[in] iCallback    Callback function which is invoked when a new frame is ready.
        ///                         Send nullptr to unregister for receiving frames.
        /// \param[in] iTimeout    Callback is invoked if a timeout has elapsed even if no new frame is ready.
        /// \return CInuError    Error code, InDev::eOK if operation successfully completed.
        virtual CInuError Register(CallbackFunction iCallback, unsigned int iTimeout = CBaseStream::FPS_BASED_TIMEOUT) = 0;
    };
}

#endif // __BASESTREAM_H__
