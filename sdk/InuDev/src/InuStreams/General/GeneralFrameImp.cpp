#include "General/GeneralFrameImp.h"

#include "SerializableImpl.h"

using namespace InuDev;
using namespace std;


//////////////////////////////////////////////////////////////////////
//                      CLASS CImageFrame IMPLEMENTATION            //
//////////////////////////////////////////////////////////////////////

void InuDev::CGeneralFrameImp::Serialize( std::vector<byte>& oBuffer, ESerializationType iSerializationType, uint32_t iVersionNumber ) const
{
    CBaseGeneralFrameImp::Serialize(oBuffer, iSerializationType, iVersionNumber);
    size_t pos = oBuffer.size();

    unsigned int serializationType = iSerializationType;
    if (iSerializationType == eDirectSerialization)
    {
        oBuffer.resize(pos + sizeof(serializationType) + sizeof(void*)) ;
        //Direct serialization, hold a pointer to the frame.
        void* origPtr = (void*)this;

        char* place = COPY_TO_PLACE(serializationType, &oBuffer[pos]);
        place = COPY_TO_PLACE(origPtr, place);
        return;
    }
}

size_t InuDev::CGeneralFrameImp::Deserialize( const std::vector<byte>& iBuffer, CSerializationParams& iSerializationParams )
{
    try
    {
        bool result = true;

        size_t pos = CBaseGeneralFrameImp::Deserialize(iBuffer, iSerializationParams);
        if (pos == 0 || !GetFrame().Valid)
        {
            return pos;
        }

        if (iSerializationParams.mSerializationType == eDirectSerialization)
        {
            //Direct serialization, hold a pointer to the frame.
            void* origPtr = nullptr;
            result = result && CopyFromBuffer(iBuffer, pos, sizeof(origPtr), &origPtr);
            *this = *reinterpret_cast<CGeneralFrameImp*>(origPtr);
            return  iBuffer.size();
        }

        return pos;
    }
    catch(...)
    {
        THROW_EXCEPT_STREAMS(eSerializationException);
        GetFrame().Valid = false;
    }
    return 0;
}

const CBaseFrame& InuDev::CGeneralFrameImp::GetFrame() const
{
     return *this;
}

CBaseFrame& InuDev::CGeneralFrameImp::GetFrame()
{
     return *this;
}

CBaseFrameImp* CGeneralFrameImp::Clone(bool iDeepCopy) const
{
    if (iDeepCopy)
    {
        return new CGeneralFrameImp(*this);
    }

    auto ret = new CGeneralFrameImp;
    
    ret->CBaseFrame::operator=(*this);

    ret->mData = nullptr;
    ret->mDataSize = mDataSize;
    ret->mReleaseData = false;

    return ret;
}



