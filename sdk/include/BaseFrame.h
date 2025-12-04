/*
* File - BaseFrames.h
*
* This file is part of the Inuitive SDK
*
* Copyright (C) 2014-2025 All rights reserved to Inuitive
*
*/

#ifndef __BASEFRAME_H__
#define __BASEFRAME_H__

#include "StreamsExport.h"
#include "InuError.h"
#include "InuDefs.h"

#include <time.h>
#include <string>
#include <vector>
#include <limits>
#include <memory>
#include <stdint.h>
#ifdef max
#undef max
#endif

namespace InuDev
{
    ///////////////////////////////////////////////////////////////////////
    /// \brief    Projector intensity levels
    ///////////////////////////////////////////////////////////////////////

#define EProjectorLevel_LIST(_x)                        \
    _x(Off,0)       /**< Turn projector off          */ \
    _x(Low,1)       /**< Low Projector intensity     */ \
    _x(High,2)      /**< High Projector intensity    */ \

#define EProjectorLevel_DEF(_y,_n) e##_y = _n,

    enum EProjectorLevel
    {
        EProjectorLevel_LIST(EProjectorLevel_DEF)
    };

#undef EProjectorLevel_LIST

    ///////////////////////////////////////////////////////////////////////
    /// \brief    All projectors that can be assembled in InuSensor
    ///////////////////////////////////////////////////////////////////////

#define EProjectors_LIST(_x)                                       \
    _x(Patterns,0)   /**< Main projector, Projecting Patterns   */ \
    _x(Flood,1)     /**< Projecting Flood                       */ \
    _x(NumOfProjectors,2)                                          \

#define EProjectors_DEF(_y,_n) e##_y = _n,

    enum EProjectors
    {
        EProjectors_LIST(EProjectors_DEF)
    };

#undef EProjectors_DEF

    ////////////////////////////////////////////////////////////////////////
    /// \brief    Common behavior of all InuDev NUI frames.
    ///
    /// Role: Base class of all InuStreams' frames.
    ///
    /// Responsibilities:
    ///      1. Common members.
    ///      2. Construction is enabled only from derived classes.
    ///
    ////////////////////////////////////////////////////////////////////////
    class  CBaseFrame
    {
    public:
        // Upper and lower limits of Score
        static const unsigned int SCORE_MIN=0;
        static const unsigned int SCORE_MAX=100;

        /// \brief    Frame acquisition time in nanoseconds relates to host's system clock.
        ///           It should be used for frames synchronization.
        uint64_t Timestamp;

        /// \brief    Frame acquisition unique index, should be used for synchronization.
        uint32_t FrameIndex;

        /// \brief    The index of a chunk inside a frame, should be used for synchronization.
        uint32_t ChunkIndex;

        /// \brief    Indicates if this frame is valid data or not.
        bool Valid;

        /// \brief    Confidence of current frame; range is from SCORE_MIN up to SCORE_MAX.
        uint32_t Score;

        /// \brief    Time stamp which is set when frame is received from USB (used for statistics and analysis).
        uint64_t ServiceTimestamp;

        /// \brief    Time stamp which is set when frame is received from InuService (used for statistics and analysis).
        uint64_t StreamTimestamp;

        /// \brief    Calibration temperature which was applied while this frame was acquired. std::numeric_limits<int32_t>::max() if it is not valid.
        int32_t CalibrationTemperature;

        /// \brief    true if this frame was recorded by InuService
        bool WasRecorded;

        /// \brief    Projector level received by FW for this frame
        EProjectorLevel mProjectorLevel;

        /// \brief    Projector type by FW for this frame
        EProjectors mProjectorType;

            /// \brief    copy frame values from CBaseFrame to CBaseFrame
        void CopyFrameMetadata(const CBaseFrame& iOriginal)
        {
            Timestamp = iOriginal.Timestamp;
            ServiceTimestamp = iOriginal.ServiceTimestamp;
            StreamTimestamp = iOriginal.StreamTimestamp;
            FrameIndex = iOriginal.FrameIndex;
            ChunkIndex = iOriginal.ChunkIndex;
            Valid = iOriginal.Valid;
            WasRecorded = iOriginal.WasRecorded;
            CalibrationTemperature = iOriginal.CalibrationTemperature;
            mProjectorLevel = iOriginal.mProjectorLevel;
            mProjectorType = iOriginal.mProjectorType;
        }

        virtual ~CBaseFrame() {}

    protected:

        /// \brief    Constructor
        /// \param[in] iTime    Frame acquisition time.
        /// \param[in] iFrameIndex    Frame acquisition unique index.
        /// \param[in] iScore    Confidence.
        /// \param[in] iValid    Validity bit.
        /// \param[in] iUserID    Unique User ID.
        CBaseFrame(uint64_t iTime = 0,
            unsigned int iFrameIndex = 0,
            unsigned int iScore = SCORE_MAX,
            bool iValid = false,
            std::string iUserID = std::string()) :
            Timestamp(iTime),
            FrameIndex(iFrameIndex),
            ChunkIndex(0),
            Valid(iValid),
            Score(iScore),
            ServiceTimestamp(0),
            StreamTimestamp(0),
            CalibrationTemperature(std::numeric_limits<int32_t>::max()),
            WasRecorded(false),
            mProjectorLevel(eOff),
            mProjectorType(ePatterns)
        {
        }
    };
}

#endif // __BASEFRAME_H__
