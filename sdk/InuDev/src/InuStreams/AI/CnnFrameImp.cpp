
#include "CnnFrameImp.h"
#include "OSUtilities.h"
#include "Logger.h"
#include "SerializableImpl.h"
#include "MemoryMapPool.h"

using namespace InuDev;
using namespace std;


//////////////////////////////////////////////////////////////////////
//                      CLASS CImageFrame IMPLEMENTATION            //
//////////////////////////////////////////////////////////////////////

void InuDev::CCnnFrameImp::Serialize(std::vector<byte>& oBuffer, ESerializationType iSerializationType, uint32_t iVersionNumber) const
{
    CBaseGeneralFrameImp::Serialize(oBuffer, iSerializationType, iVersionNumber);
    size_t pos = oBuffer.size();

    uint32_t serializationType = iSerializationType;

    if (iSerializationType == eDirectSerialization)
    {
        oBuffer.resize(pos + sizeof(serializationType) + sizeof(void*));
        //Direct serialization, hold a pointer to the frame.
        void* origPtr = (void*)this;

        char* place = COPY_TO_PLACE(serializationType, &oBuffer[pos]);
        place = COPY_TO_PLACE(origPtr, place);
        return;
    }

    oBuffer.resize(oBuffer.size() + sizeof(CCnnFrameHdr) + sizeof(CCnnLoadParams::ECnnNetworkEngineType));
    
    char* place = COPY_TO_PLACE((EngineType), &oBuffer[pos]);
    place = COPY_TO_PLACE((FrameHeader.TotalResultSize), place);
    place = COPY_TO_PLACE((FrameHeader.NumOfTails), place);
    place = COPY_TO_PLACE((FrameHeader.NetworkId), place);
    place = COPY_TO_PLACE((FrameHeader.FrameId), place);

    for (uint32_t iTails = 0; iTails < FrameHeader.NumOfTails; iTails++)
    {
        place = COPY_TO_PLACE(FrameHeader.TailHeader[iTails].ElementSize, place);
        place = COPY_TO_PLACE(FrameHeader.TailHeader[iTails].ElementCount, place);
        place = COPY_TO_PLACE(FrameHeader.TailHeader[iTails].Width, place);
        place = COPY_TO_PLACE(FrameHeader.TailHeader[iTails].Height, place);
        place = COPY_TO_PLACE(FrameHeader.TailHeader[iTails].Inputs, place);
        place = COPY_TO_PLACE(FrameHeader.TailHeader[iTails].CnnFields, place);
    }

    for (uint32_t iTails = 0; iTails < FrameHeader.NumOfTails; iTails++)
    {
        place = COPY_TO_PLACE(FrameHeader.OffsetToBlob[iTails], place);
    }
 }

size_t InuDev::CCnnFrameImp::Deserialize(const std::vector<byte>& iBuffer, CSerializationParams& iSerializationParams)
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
            *this = *reinterpret_cast<CCnnFrameImp*>(origPtr);
            return  iBuffer.size();
        }
       
        if (result == true && pos != 0)
        {
            result = result && CopyFromBuffer(iBuffer, pos, sizeof(EngineType), (char*)&(EngineType));
            result = result && CopyFromBuffer(iBuffer, pos, sizeof(FrameHeader.TotalResultSize), (char*)&(FrameHeader.TotalResultSize));
            result = result && CopyFromBuffer(iBuffer, pos, sizeof(FrameHeader.NumOfTails), (char*)&(FrameHeader.NumOfTails));
            result = result && CopyFromBuffer(iBuffer, pos, sizeof(FrameHeader.NetworkId), (char*)&(FrameHeader.NetworkId));
            result = result && CopyFromBuffer(iBuffer, pos, sizeof(FrameHeader.FrameId), (char*)&(FrameHeader.FrameId));

            for (uint32_t iTails = 0; iTails < FrameHeader.NumOfTails; iTails++)
            {
                result = result && CopyFromBuffer(iBuffer, pos, sizeof(FrameHeader.TailHeader[iTails].ElementSize), &FrameHeader.TailHeader[iTails].ElementSize);
                result = result && CopyFromBuffer(iBuffer, pos, sizeof(FrameHeader.TailHeader[iTails].ElementCount), &FrameHeader.TailHeader[iTails].ElementCount);
                result = result && CopyFromBuffer(iBuffer, pos, sizeof(FrameHeader.TailHeader[iTails].Width), &FrameHeader.TailHeader[iTails].Width);
                result = result && CopyFromBuffer(iBuffer, pos, sizeof(FrameHeader.TailHeader[iTails].Height), &FrameHeader.TailHeader[iTails].Height);
                result = result && CopyFromBuffer(iBuffer, pos, sizeof(FrameHeader.TailHeader[iTails].Inputs), &FrameHeader.TailHeader[iTails].Inputs);
                result = result && CopyFromBuffer(iBuffer, pos, sizeof(FrameHeader.TailHeader[iTails].CnnFields), &FrameHeader.TailHeader[iTails].CnnFields);
            }

            for (uint32_t iTails = 0; iTails < FrameHeader.NumOfTails; iTails++)
            {
                result = result && CopyFromBuffer(iBuffer, pos, sizeof(FrameHeader.OffsetToBlob[iTails]), &FrameHeader.OffsetToBlob[iTails]);
            }

        }

        if (result == false || pos == 0)
        {
            GetFrame().Valid = false;
            pos = 0;
        }

        return pos;
    }
    catch (...)
    {
        THROW_EXCEPT_STREAMS(eSerializationException);
        GetFrame().Valid = false;
    }
    return 0;
}

const CBaseFrame& InuDev::CCnnFrameImp::GetFrame() const
{
    return *this;
}

CBaseFrame& InuDev::CCnnFrameImp::GetFrame()
{
    return *this;
}


CBaseFrameImp* CCnnFrameImp::Clone(bool iDeepCopy) const 
{
    if (iDeepCopy)
    {
        return new CCnnFrameImp(*this);
    }

    auto ret = new CCnnFrameImp;

    ret->CBaseFrame::operator=(*this);

    ret->mData = nullptr;
    ret->mDataSize = mDataSize;
    ret->mReleaseData = false;

    return ret;
}

