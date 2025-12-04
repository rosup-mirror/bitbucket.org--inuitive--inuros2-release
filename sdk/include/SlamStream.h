/*
* File - SlamStream.h
*
* This file is part of the Inuitive SDK
*
* Copyright (C) 2014-2025 All rights reserved to Inuitive
*
*/

#ifndef __SLAMSTREAM_H__
#define __SLAMSTREAM_H__

#include "StreamsExport.h"

#include "BaseOutputStream.h"
#include "SlamFrame.h"
#include "SlamDefs.h"
#include "SlamMap.h"

#include <functional>

namespace InuDev
{
    ////////////////////////////////////////////////////////////////////////
    /// \brief   Interface for SLAM service.
    ///
    /// Role: Controls Slam streaming service and provides Slam frames.
    ///
    /// Responsibilities:
    ///      1. Derives CBaseStream interface
    ///      2. Knows how to acquire one Slam frame (pull)
    ///      3. Knows how to provide a continuous stream of Slam frames (push)
    ///
    ////////////////////////////////////////////////////////////////////////
    class CSlamStream : public CBaseOutputStream
    {
    public:

#define EDebugTraceMode_LIST(_x) \
    _x(Default,0)   /**< Default Slam trace debug mode - will take value from InuServiceParams.xml <Slam><DebugTrace>. */ \
    _x(Enable,1)    /**< Slam trace debug mode enabled.  */ \
    _x(Disable,2)   /**< Slam trace debug mode disabled. */ \

#define EDebugTraceMode_DEF(_y,_n) e##_y = _n,

        /// \brief    Slam debug trace mode
        enum class EDebugTraceMode
        {
            EDebugTraceMode_LIST(EDebugTraceMode_DEF)
        };

#undef EDebugTraceMode_DEF

        typedef std::vector<std::tuple<std::array<float, InuDev::Slam::TRANS_MATRIX_SIZE>, std::array<float, InuDev::Slam::TRANS_MATRIX_SIZE>, uint32_t, bool>> Trajectory;

        /// \brief    Derived interface, Init without initial parameters call
        /// 
		/// In this case CTransformationsParams with default params will used
        using CBaseStream::Init;

        /// \brief    Stream initialization.
        ///
        /// Shall be invoked once before starting frames acquisition.
        /// \param[in] iTransformations  Composing Transformations Params.
        /// \param[in] iExposeMap  Enable the output of the diffrences of the MAP database.
        /// \param[in] iDebugTrace  Enable the record information of SLAM's frame process.
        /// 
        /// \return CInuError    Operation status which indicates on success or failure.
        virtual CInuError Init(
            const InuDev::Slam::CTransformationsParams& iTransformations,
            bool iExposeMap = false,
            EDebugTraceMode iDebugTrace = EDebugTraceMode::eDefault
        ) = 0;

        /// \brief    GetTransformationsParams.
        ///
        /// Get Composing Transformations Params.
        /// \param[out] oParams  Composing Transformations Params.
        /// 
        /// \return CInuError    Operation status which indicates on success or failure.
        virtual CInuError GetTransformationsParams(
            Slam::CTransformationsParams& oParams
        ) = 0;

        /// \brief    Prototype of callback function which is used by the Register method.
        ///
        /// This function is invoked any time a frame is ready, or if an error occurs. The parameters of this function are:
        /// Caller stream object, received Slam frame and result code.
        using CallbackFunction = std::function<void(std::shared_ptr<CSlamStream>, std::shared_ptr<const CSlamFrame>,  CInuError)>;

        virtual ~CSlamStream() {}

        /// \brief    Retrieve one Slam frame (pull)
        ///
        /// This method returns when a new frame is ready (blocking) or if an input timeout has elapsed.
        /// It shall be called only after a Start() was is invoked but before any invocation of a Stop() is invoked.
        /// \param[out] oSlamFrame    The returned Slam frame.
        /// \param[in] iTimeout    Function is returned if timeout has elapsed even if no new frame is ready.
        /// \return CInuError    Error code, InDev::eOK if operation successfully completed.
        virtual CInuError GetFrame(
            std::shared_ptr<const CSlamFrame>& oSlamFrame, 
            unsigned int iTimeout = CBaseStream::FPS_BASED_TIMEOUT
        ) = 0;

        /// \brief    Registration/Unregistration for receiving Slam frames (push)
        ///
        /// The provided callback function is called when a new frame is ready (non-blocking).
        /// It shall be called only after a Start() was is invoked but before any invocation of a Stop() is invoked.
        /// \param[in] iCallback    Callback function which is invoked when a new frame is ready.
        ///                         Send nullptr to unregister for receiving frames.
        /// \param[in] iTimeout    Callback is invoked if a timeout has elapsed even if no new frame is ready.
        /// \return CInuError    Error code, InDev::eOK if operation successfully completed.
        virtual CInuError Register(CallbackFunction iCallback, unsigned int iTimeout = CBaseStream::FPS_BASED_TIMEOUT) = 0;

        /// \brief   SetSlamPose 
        /// 
        /// Slam pose can be set from the external application.
        /// The pose can be set at Init, can be set during trackingand reset the internal database(init from scratch), or set without resetting the internal database.
        /// Setting during execution is not yet supported.
        virtual CInuError SetSlamPose(
            const Slam::CSetPose& iPose
        )=0;

        /// \brief LoadSlamMap
        /// Load slam map.
        ///
        /// \param[in] String to the location of the saved map.
        /// \return CInuError    Error code, InDev::eOK if operation successfully completed.
        virtual CInuError LoadSlamMap(
            const std::string& iPath
        ) = 0;

        /// \brief SaveSlamMap
        /// Save slam map.
        ///
        /// \param[in] String to the location of the saved map.
        /// \return CInuError    Error code, InDev::eOK if operation successfully completed.
        virtual CInuError SaveSlamMap(
            const std::string& iPath
        ) = 0;

        /// \brief GetSlamMap
        /// Get slam map.
        ///
        /// \param[out] CSlamMap pointrer to Map Points Map
        /// \return CInuError    Error code, InDev::eOK if operation successfully completed.
        virtual CInuError GetSlamMap(
            std::shared_ptr<InuDev::CSlamMap>& oMapPoints
        ) = 0;

        virtual CInuError GetSlamTrajectory(
            CSlamStream::Trajectory *& oSlamTrajectory,
            bool ibClear = false
        ) = 0;
    };
}

#endif  //__SLAMSTREAM_H__
