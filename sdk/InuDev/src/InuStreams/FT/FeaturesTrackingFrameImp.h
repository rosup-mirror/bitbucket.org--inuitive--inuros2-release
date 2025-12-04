
#ifndef __FEATURESTRACKINGIMP_H__
#define __FEATURESTRACKINGIMP_H__

#include "IShMemoryContainer.h"
#include "General/BaseGeneralFrameImp.h"
#include "FeaturesTrackingFrame.h"


namespace InuDev
{
    static const int DEF_NUM_OF_KEYPOINTS = 6400;

    ////////////////////////////////////////////////////////////////////////
    /// \brief    Represents  an image that is  provided  by InuDev streams
    ///
    /// Responsibilities:
    //      1. Image attributes: format, scale, width, height and number of bytes per pixel.
    //      2. Knows how to manage the image buffer.
    ///
    ////////////////////////////////////////////////////////////////////////
    class CFeaturesTrackingFrameImp
        : public CFeaturesTrackingFrame
        , public CBaseGeneralFrameImp
    {
    public:

        /// \brief    Constructs empty (zero size) frame
        INUSTREAMS_API CFeaturesTrackingFrameImp();

        /// \brief    Constructs empty (zero size) frame
        INUSTREAMS_API CFeaturesTrackingFrameImp(uint32_t bufferSize);

        ///IShMemoryContainer methods
        ///CBaseFrameImp methods
        INUSTREAMS_API virtual const CBaseFrame& GetFrame() const override;

        INUSTREAMS_API virtual CBaseFrame& GetFrame() override;

        INUSTREAMS_API virtual CBaseFrameImp* Clone(bool iDeepCopy=true) const override;

        INUSTREAMS_API virtual CBaseFrameImp& Assignment( const CBaseFrameImp& iInput ) override { return operator=((const CFeaturesTrackingFrameImp&)iInput); }

        INUSTREAMS_API virtual void Serialize( std::vector<byte>& oBuffer, ESerializationType iSerializationType, uint32_t iVersionNumber ) const override;

        INUSTREAMS_API virtual size_t Deserialize( const std::vector<byte>& iBuffer, CSerializationParams& iSerializationParams ) override;

        INUSTREAMS_API virtual uint64_t GetFrameIndexForRecording() const;

        /// \brief    Setter for width
        INUSTREAMS_API void SetImageWidth(uint16_t val);

        /// \brief    Setter for height
        INUSTREAMS_API void SetImageHeight(uint16_t val);

        /// \brief    Setter for OutputType
        INUSTREAMS_API void SetOutputType(InuDev::FeaturesTracking::EOutputType val);

        /// \brief    Setter for Key Point Number
        INUSTREAMS_API void SetKeyPointNumber(uint32_t    val);

        /// \brief    Setter for BufferSize
        INUSTREAMS_API void SetBufferSize(uint32_t iBufferSize);

        INUSTREAMS_API void SetKPNumber(uint32_t input) { mKPNumber = input; };

        INUSTREAMS_API void SetKeyPointNumberRight(uint32_t iNewValue);

        INUSTREAMS_API void SetKeyPointNumberLeft(uint32_t iNewValue);
    };
}

#endif
