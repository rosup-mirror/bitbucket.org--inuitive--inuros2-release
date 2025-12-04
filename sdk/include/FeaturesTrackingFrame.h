/*
* File - CFeaturesTrackingFrame.h
*
* This file is part of the Inuitive SDK
*
* Copyright (C) 2014-2025 All rights reserved to Inuitive
*
*/

#ifndef __FEATURESTRACKINGFRAME_H__
#define __FEATURESTRACKINGFRAME_H__

#include "GeneralFrame.h"
#include "FeaturesTrackingData.h"

namespace InuDev
{
    class CFeaturesTrackingFrame : public CGeneralFrame
    {
    public:

        /// \brief    Constructs empty (zero size) buffer
        INUSTREAMS_API CFeaturesTrackingFrame();

        /// \brief    Constructor.
        /// \param[in] bufferSize    generated buffer size.
        INUSTREAMS_API CFeaturesTrackingFrame(uint32_t iBufferSize);

        /// \brief    Destructor.
        INUSTREAMS_API virtual ~CFeaturesTrackingFrame();

        /// \brief    Getter for frame data
        INUSTREAMS_API const InuDev::byte* GetRawData() const;

        /// \brief    Getter for frame data
        INUSTREAMS_API InuDev::FeaturesTracking::CParsedData* GetParsedData() const;

        /// \brief    Getter for frame data
        INUSTREAMS_API InuDev::FeaturesTracking::CProcessedData*  GetProcessedData() const;

        /// \brief    Getter for Image Width
        INUSTREAMS_API uint16_t GetImageWidth() const;

        /// \brief    Getter for Image Height
        INUSTREAMS_API uint16_t GetImageHeight() const;

        /// \brief    Getter for OutputType
        INUSTREAMS_API InuDev::FeaturesTracking::EOutputType GetOutputType() const;

        /// \brief    Getter for OutputType
        INUSTREAMS_API uint32_t GetKeyPointNumber() const;

        /// \brief    Getter for Key Point Number Right Image
        INUSTREAMS_API virtual uint32_t GetKeyPointNumberRight() const;

        /// \brief    Getter for Key Point Number Left Image
        INUSTREAMS_API virtual uint32_t GetKeyPointNumberLeft() const;

        /// \brief    Getter for Descriptor
        INUSTREAMS_API const uint32_t* GetDescriptor() const;

        /// \brief    Getter for Descriptor Size
        INUSTREAMS_API uint32_t GetDescriptorSize() const;

        /// \brief    Getter Frame Index For Recording
        INUSTREAMS_API uint64_t GetFrameIndexForRecording() const
        {
            return 0;
        }

    protected:

        /// \brief    OutputType - maybe  eRaw eParsed or eProcessed
        InuDev::FeaturesTracking::EOutputType mOutputType = InuDev::FeaturesTracking::eRaw;

        /// \brief  Processed  Image dimensions
        uint16_t    mImageWidth = 0;
        uint16_t    mImageHeight = 0;

        /// \brief  Number of Key Points in the Processed Image
        uint32_t    mKPNumber = 0;

        /// \brief  Number of Key Points in the Processed Right Image
        uint32_t    mKPNumberRight = 0;

        /// \brief  Number of Key Points in the Processed Left Image
        uint32_t    mKPNumberLeft = 0;
    };
}

#endif // __FEATURESTRACKINGFRAME_H__
