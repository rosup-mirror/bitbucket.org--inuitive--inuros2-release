/*
* File - BaseOutputStream.h
*
* This file is part of the Inuitive SDK
*
* Copyright (C) 2019 All rights reserved to Inuitive
*
*/

#ifndef __BASE_OUTPUT_STREAM_H__
#define __BASE_OUTPUT_STREAM_H__

#include "BaseStream.h"

namespace InuDev
{

    ////////////////////////////////////////////////////////////////////////
    /// \brief   Common interface for all InuDev NUI output streams.
    ///
    /// Role: Base class for all output streams classes.
    /// It defines an interface that should be implemented by all derived classes.
    ///
    /// Responsibilities:
    ///      1. Knows how to control the service
    ///      2. Controls the frame acquisition time out
    ////////////////////////////////////////////////////////////////////////
    class CBaseOutputStream : public CBaseStream
    {
    public:
        virtual ~CBaseOutputStream() {}

        /// \brief    brief Set the default timeout for frames acquisition.
        ///
        /// If this timeout is elapsed then the frame acquisition method returns with timeout error
        /// \param[in] iTimeout    requested timeout.
        /// \return void    description.
        virtual void SetFrameTimeout(unsigned int iTimeout) = 0;
    };
}

#endif // __BASE_OUTPUT_STREAM_H__
