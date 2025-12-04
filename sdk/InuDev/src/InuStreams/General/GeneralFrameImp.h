
#ifndef __GENERALFRAMEIMP_H__
#define __GENERALFRAMEIMP_H__

#include "GeneralFrame.h"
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
    class CGeneralFrameImp : public CGeneralFrame, public CBaseGeneralFrameImp
    {

    public:

        /// \brief    Constructs empty (zero size) frame
        INUSTREAMS_API CGeneralFrameImp() : CGeneralFrame() {} 

        /// \brief    Constructs frame with buffer with size iBufferSize
        INUSTREAMS_API CGeneralFrameImp(uint32_t iBufferSize) : CGeneralFrame(iBufferSize) {}

        /// \brief    Copy constructor - deep Copy.
        INUSTREAMS_API CGeneralFrameImp(const CGeneralFrameImp& input) : CGeneralFrame(input) {}

        /// \brief    Move constructor. 
        INUSTREAMS_API CGeneralFrameImp(CGeneralFrameImp&& input) : CGeneralFrame(std::move(input)) {}

        //move assignment operator
        INUSTREAMS_API CGeneralFrameImp& operator=(CGeneralFrameImp&& input);

        //move assignment operator
        INUSTREAMS_API CGeneralFrameImp& operator=(const CGeneralFrameImp& input);

        ///CBaseFrameImp methods
        INUSTREAMS_API virtual const CBaseFrame& GetFrame() const override;

        INUSTREAMS_API virtual CBaseFrame& GetFrame() override;
  
        virtual CBaseFrameImp* Clone(bool iDeepCopy = true) const override;

        virtual CBaseFrameImp& Assignment( const CBaseFrameImp& iInput ) override { return operator=((const CGeneralFrameImp&)iInput); }

        INUSTREAMS_API virtual void Serialize( std::vector<byte>& oBuffer, ESerializationType iSerializationType, uint32_t iVersionNumber ) const override;

        INUSTREAMS_API virtual size_t Deserialize( const std::vector<byte>& iBuffer, CSerializationParams& iSerializationParams ) override;

        /// \brief    Enbale access to SetBufferSize;
        using CGeneralFrame::SetBufferSize;
        void SetBufferSize(uint32_t iBufferSize) { CGeneralFrame::SetBufferSize(iBufferSize); }

    };

    inline CGeneralFrameImp& CGeneralFrameImp::operator=(CGeneralFrameImp&& input)
    {
        if (this == &input)
        {
            return *this;
        }

        CGeneralFrame::operator=(std::move(input));

        return *this;
    }

    //move assignment operator
    inline CGeneralFrameImp& CGeneralFrameImp::operator=(const CGeneralFrameImp& input)
    {
        if (this == &input)
        {
            return *this;
        }

        CGeneralFrame::operator=(input);

        return *this;
    }
}

#endif
