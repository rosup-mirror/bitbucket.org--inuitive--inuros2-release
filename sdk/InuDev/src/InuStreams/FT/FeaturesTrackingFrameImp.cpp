
#include "FeaturesTrackingFrameImp.h"
#include "OSUtilities.h"
#include "Logger.h"
#include "SerializableImpl.h"
#include "MemoryMapPool.h"

using namespace InuDev;
using namespace std;

//////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
//                      CLASS CFeaturesTrackingFrameImp IMPLEMENTATION
//////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

CFeaturesTrackingFrameImp::CFeaturesTrackingFrameImp()
{
}

CFeaturesTrackingFrameImp::CFeaturesTrackingFrameImp(uint32_t iBufferSize)
    : CFeaturesTrackingFrame(iBufferSize)
{
}

void InuDev::CFeaturesTrackingFrameImp::Serialize( std::vector<byte>& oBuffer,
    ESerializationType iSerializationType,
    uint32_t iVersionNumber ) const
{
    CBaseGeneralFrameImp::Serialize(oBuffer, iSerializationType, iVersionNumber);
    size_t pos = oBuffer.size();

    unsigned int serializationType = iSerializationType;

    char* place = nullptr;
    if (iSerializationType == eDirectSerialization)
    {
        oBuffer.resize(pos + sizeof(serializationType) + sizeof(void*)) ;
        //Direct serialization, hold a pointer to the frame.
        void* origPtr = (void*)this;
        place = COPY_TO_PLACE(origPtr, place);
    }
    else
    {
        size_t  newSize = pos +
            sizeof(mOutputType) +
            sizeof(mImageWidth) +
            sizeof(mImageHeight) +
            sizeof(mKPNumber);
        
        if (iVersionNumber > 35)
        {
            newSize = newSize +
                sizeof(mKPNumberRight) +
                sizeof(mKPNumberLeft);
        }

        oBuffer.resize(newSize);

        place = COPY_TO_PLACE(mOutputType, &oBuffer[pos]);
        place = COPY_TO_PLACE(mImageWidth, place);
        place = COPY_TO_PLACE(mImageHeight, place);
        place = COPY_TO_PLACE(mKPNumber, place);

        if (iVersionNumber > 35)
        {
            place = COPY_TO_PLACE(mKPNumberRight, place);
            place = COPY_TO_PLACE(mKPNumberLeft, place);
        }
    }
}

size_t InuDev::CFeaturesTrackingFrameImp::Deserialize(const std::vector<byte>& iBuffer,
    CSerializationParams& iSerializationParams)
{
    try
    {
        bool result = true;

        size_t pos = CBaseGeneralFrameImp::Deserialize(iBuffer, iSerializationParams);
        if (pos == 0 || !GetFrame().Valid)
        {
            return pos;
        }

        if ((ESerializationType)iSerializationParams.mSerializationType == eDirectSerialization)
        {
            //Direct serialization, hold a pointer to the frame.
            void* origPtr = nullptr;
            result = result && CopyFromBuffer(iBuffer, pos, sizeof(origPtr), &origPtr);
            *this = *reinterpret_cast<CFeaturesTrackingFrameImp*>(origPtr);
            return  iBuffer.size();
        }

        result = result && CopyFromBuffer(iBuffer, pos, sizeof(mOutputType),    &mOutputType);
        result = result && CopyFromBuffer(iBuffer, pos, sizeof(mImageWidth),    &mImageWidth);
        result = result && CopyFromBuffer(iBuffer, pos, sizeof(mImageHeight),   &mImageHeight);
        result = result && CopyFromBuffer(iBuffer, pos, sizeof(mKPNumber),      &mKPNumber);

        if (mVersionNumber > 35)
        {
            result = result && CopyFromBuffer(iBuffer, pos, sizeof(mKPNumberRight), &mKPNumberRight);
            result = result && CopyFromBuffer(iBuffer, pos, sizeof(mKPNumberLeft), &mKPNumberLeft);
        }

        if (result == false || pos == 0)
        {
            GetFrame().Valid = false;
            pos = 0;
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

const CBaseFrame& InuDev::CFeaturesTrackingFrameImp::GetFrame() const
{
     return *this;
}

CBaseFrame& InuDev::CFeaturesTrackingFrameImp::GetFrame()
{
     return *this;
}

void CFeaturesTrackingFrameImp::SetImageWidth(uint16_t val)
{
    mImageWidth = val;
}

void CFeaturesTrackingFrameImp::SetImageHeight(uint16_t val)
{
    mImageHeight = val;
}

void CFeaturesTrackingFrameImp::SetOutputType(InuDev::FeaturesTracking::EOutputType val)
{
    mOutputType = val;
}

void CFeaturesTrackingFrameImp::SetKeyPointNumber(uint32_t    val)
{
    mKPNumber = val;
}

CBaseFrameImp* CFeaturesTrackingFrameImp::Clone(bool iDeepCopy) const
{
    if (iDeepCopy)
    {
        return new CFeaturesTrackingFrameImp(*this);
    }

    auto ret = new CFeaturesTrackingFrameImp;

    ret->mOutputType = mOutputType;
    ret->mImageWidth = mImageWidth;
    ret->mImageHeight = mImageHeight;

    // Don't copy the data
    ret->mKPNumber = 0;
    ret->mKPNumberRight = 0;
    ret->mKPNumberLeft = 0;

    ret->mData = nullptr;
    ret->mDataSize = mDataSize;
    ret->mReleaseData = false;

    return ret;
}

void CFeaturesTrackingFrameImp::SetBufferSize(uint32_t iBufferSize)
{
    CGeneralFrame::SetBufferSize(iBufferSize);
}

uint64_t InuDev::CFeaturesTrackingFrameImp::GetFrameIndexForRecording() const
{
    return CBaseFrameImp::GetFrameIndexForRecording();
}

void CFeaturesTrackingFrameImp::SetKeyPointNumberRight(uint32_t iNewValue)
{
    mKPNumberRight = iNewValue;
}

void CFeaturesTrackingFrameImp::SetKeyPointNumberLeft(uint32_t iNewValue)
{
    mKPNumberLeft = iNewValue;
}