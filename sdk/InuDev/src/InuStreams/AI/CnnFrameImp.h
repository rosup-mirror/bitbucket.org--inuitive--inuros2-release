
#ifndef __CNNFRAMEIMP_H__
#define __CNNFRAMEIMP_H__

#include "CnnStream.h"
#include "IShMemoryContainer.h"
#include "General/BaseGeneralFrameImp.h"


namespace InuDev
{

    ////////////////////////////////////////////////////////////////////////
    /// \brief    Represents  an image that is  provided  by InuDev streams 
    ///
    /// Responsibilities: 
    //      1. Image attributes: format, scale, width, height and number of bytes per pixel.
    //      2. Knows how to manage the image buffer.
    ///
    ////////////////////////////////////////////////////////////////////////
    class CCnnFrameImp : public CCnnFrame, public CBaseGeneralFrameImp
    {

    public:

        /// \brief    Constructs empty (zero size) frame
        INUSTREAMS_API CCnnFrameImp() : CCnnFrame() {} 

        /// \brief    Constructs frame with buffer with size iBufferSize
        INUSTREAMS_API CCnnFrameImp(uint32_t iBufferSize) : CCnnFrame(iBufferSize) {}

        ///CBaseFrameImp methods
        INUSTREAMS_API virtual const CBaseFrame& GetFrame() const override;

        INUSTREAMS_API virtual CBaseFrame& GetFrame() override;

        virtual CBaseFrameImp* Clone(bool iDeepCopy = true) const override;

        virtual CBaseFrameImp& Assignment(const CBaseFrameImp& iInput) override { return operator=((const CCnnFrameImp&)iInput); }

        INUSTREAMS_API virtual void Serialize(std::vector<byte>& oBuffer, ESerializationType iSerializationType, uint32_t iVersionNumber) const override;

        INUSTREAMS_API virtual size_t Deserialize(const std::vector<byte>& iBuffer, CSerializationParams& iSerializationParams) override;

        /// \brief    Enbale access to SetBufferSize;
        using CGeneralFrame::SetBufferSize;
        void SetBufferSize(uint32_t iBufferSize) { CGeneralFrame::SetBufferSize(iBufferSize); }

    };
}

#endif

