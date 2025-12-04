
#ifndef __GENERALCNNFRAMEIMP_H__
#define __GENERALCNNFRAMEIMP_H__

#include "General/BaseGeneralFrameImp.h"
#include "CnnStream.h"

#include <string>
#include <stdint.h>

namespace InuDev
{

    ////////////////////////////////////////////////////////////////////////
    /// \brief    Represents  an cnn general frame implementation 
	///			  inherits from general frame imp
    ///
    /// Responsibilities: 
    ///      1. serialize/deserialize a cnn general buffer.
    ////////////////////////////////////////////////////////////////////////

    class CGeneralCnnFrameImp : public CGeneralFrame, public CBaseGeneralFrameImp
    {

    public:
		/// \brief    Constructs empty (zero size) frame
        INUSTREAMS_API CGeneralCnnFrameImp() : CGeneralFrame(), mCnnImageDescriptor() {}

		/// \brief    Constructs frame with buffer with size iBufferSize
		//INUSTREAMS_API CGeneralCnnFrameImp(uint32_t iBufferSize) : CBaseGeneralFrameImp(iBufferSize), mNumImages(0) {}
        INUSTREAMS_API CGeneralCnnFrameImp(uint32_t iBufferSize) : CGeneralFrame(iBufferSize), mCnnImageDescriptor() {}

          /// \brief    Copy constructor - deep Copy.
        INUSTREAMS_API CGeneralCnnFrameImp(const CGeneralCnnFrameImp& input) : CGeneralFrame(input) {}

        /// \brief    Move constructor. 
        INUSTREAMS_API CGeneralCnnFrameImp(CGeneralCnnFrameImp&& input) : CGeneralFrame(input) {}

        //move assignment operator
        INUSTREAMS_API CGeneralCnnFrameImp& operator=(CGeneralCnnFrameImp&& input);

        //move assignment operator
        INUSTREAMS_API CGeneralCnnFrameImp& operator=(const CGeneralCnnFrameImp& input);

        ///CBaseFrameImp methods
        INUSTREAMS_API virtual const CBaseFrame& GetFrame() const override { return *this;  }

        INUSTREAMS_API virtual CBaseFrame& GetFrame() override { return *this; }

        virtual CBaseFrameImp* Clone(bool iDeepCopy = true) const override;

        virtual CBaseFrameImp& Assignment(const CBaseFrameImp& iInput) override { return operator=((const CGeneralCnnFrameImp&)iInput); }

        INUSTREAMS_API virtual void Serialize(std::vector<byte>& oBuffer, ESerializationType iSerializationType, uint32_t iVersionNumber ) const override;

        INUSTREAMS_API virtual size_t Deserialize( const std::vector<byte>& iBuffer, CSerializationParams& iSerializationParams ) override;
		
        //INUSTREAMS_API void SetNetworkName(const std::string& iNetworkName) { mNetworkName = iNetworkName;  }

        //INUSTREAMS_API const std::string& GetNetworkName() const { return mNetworkName; }
		
		//INUSTREAMS_API void SetNumImages(unsigned int num)  { mNumImages = num; }
		
        //INUSTREAMS_API unsigned int GetNumImages() const { return mNumImages; }

        INUSTREAMS_API void SetStreamerName(const std::string& iStreamerName) { mStreamerName = iStreamerName; }

        INUSTREAMS_API const std::string& GetStreamerName() const { return mStreamerName; }

        INUSTREAMS_API void SetImageDescriptor(const CCnnImageDescriptor& iCnnImageDescriptor) { mCnnImageDescriptor = iCnnImageDescriptor; }

        INUSTREAMS_API void SetFrameId(uint32_t iFrameId) { mFrameId = iFrameId; }

        INUSTREAMS_API const CCnnImageDescriptor& GetCnnImageDescriptor() const { return mCnnImageDescriptor; }

        INUSTREAMS_API const uint32_t GetFrameId() const { return mFrameId; }

        /// \brief    Enbale access to SetBufferSize;
        using CGeneralFrame::SetBufferSize;
        void SetBufferSize(uint32_t iBufferSize) { CGeneralFrame::SetBufferSize(iBufferSize); }

	private:

        std::string             mStreamerName;
        CCnnImageDescriptor     mCnnImageDescriptor;
        uint32_t                mFrameId;
    };

    inline CGeneralCnnFrameImp& CGeneralCnnFrameImp::operator=(CGeneralCnnFrameImp&& input)
    {
        if (this == &input)
        {
            return *this;
        }

        CGeneralFrame::operator=(std::move(input));

        return *this;
    }

    //move assignment operator
    inline CGeneralCnnFrameImp& CGeneralCnnFrameImp::operator=(const CGeneralCnnFrameImp& input)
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
