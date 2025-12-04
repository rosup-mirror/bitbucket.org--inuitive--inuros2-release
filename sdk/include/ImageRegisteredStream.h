/*
* File - ImageRegisteredStream.h
*
* This file is part of the Inuitive SDK
*
* Copyright (C) 2024 All rights reserved to Inuitive
*
*/
#ifndef __IMAGEREGISTERED_STREAM_H__
#define __IMAGEREGISTERED_STREAM_H__

#include "ImageStream.h"
#include "DepthProperties.h"

namespace InuDev
{
    ////////////////////////////////////////////////////////////////////////
    /// \brief Image stream that is registered with depth 
    ///
    ///
    /// Role: Adds depth registration feature to the ImageStream interface
    ///       Intended for internal use
    ///
    ///
    /// Responsibilities:
    ///      1. Add extended API interface
    ///
    /// Comments:
    ////////////////////////////////////////////////////////////////////////
    class CImageRegisteredStream : 
        public CImageStream, 
        virtual public CDepthProperties
    {
    public:
        virtual ~CImageRegisteredStream() {}

        /// \brief    Derived interface, Init without initial parameters, EOutputFormat::eDefault will be used
        using CBaseStream::Init;
        using CImageStream::Init;

        /// \brief    Service initialization.
        ///
        /// Shall be invoked once before starting frames acquisition.
        /// \param[in] iFormat    EOutputFormat of acquired frames.
        /// \param[in] iProcessing    Post Processing algorithms that should be invoked (bitwise of all EPostProcessing modes).
        /// \param[in] iPProcessing   Depth Post Processing algorithms Mode that should be invoked (bitwise of all modes).
        /// \return InuDev::CInuError    Error code, InDev::eOK if operation successfully completed.
        virtual CInuError Init(
            InuDev::CImageStream::EOutputFormat iFormat,
            InuDev::CImageStream::EPostProcessing iProcessing,
            InuDev::CDepthProperties::EPostProcessing iDepthProcessing
        ) = 0;

        /// \brief    get registered channel ID
        ///
        /// Shall be invoked after initialization frames acquisition.
        /// \param[out] oRegisteredChannelID    Registered Channel ID
        /// \return InuDev::CInuError           Error code, InDev::eOK if operation successfully completed.
        virtual CInuError GetRegisteredChannelID(uint32_t& oRegisteredChannelID) = 0;

    protected:
        CImageRegisteredStream() {}
    };
}

#endif // __IMAGESTREAM_REGISTERED_H__
