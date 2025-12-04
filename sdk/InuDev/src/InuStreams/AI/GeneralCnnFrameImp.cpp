
#include "OSUtilities.h"
#include "SerializableImpl.h"
#include "MemoryMapPool.h"
#include "GeneralCnnFrameImp.h"

using namespace InuDev;

void CGeneralCnnFrameImp::Serialize(std::vector<InuDev::byte>& oBuffer, ESerializationType iSerializationType, uint32_t iVersionNumber) const
{
	//call general-frame serialize
    CBaseGeneralFrameImp::Serialize(oBuffer, iSerializationType, iVersionNumber);

	size_t pos = oBuffer.size();
   
    uint32_t  streamerNameSize = uint32_t(mStreamerName.size());
	
    oBuffer.resize(pos + streamerNameSize + sizeof(streamerNameSize) + sizeof(mCnnImageDescriptor) + sizeof(uint32_t) );
	
    char* place = COPY_TO_PLACE(mCnnImageDescriptor.width, &oBuffer[pos]);
    place = COPY_TO_PLACE(mCnnImageDescriptor.height, place);
    place = COPY_TO_PLACE(mCnnImageDescriptor.format, place);
    place = COPY_TO_PLACE(mCnnImageDescriptor.x, place);
    place = COPY_TO_PLACE(mCnnImageDescriptor.y, place);
    place = COPY_TO_PLACE(mCnnImageDescriptor.stride, place);
    place = COPY_TO_PLACE(mCnnImageDescriptor.bufferHeight, place);
    place = COPY_TO_PLACE(mCnnImageDescriptor.bitsPerPixel, place);
    place = COPY_TO_PLACE(mCnnImageDescriptor.realBitsMask, place);
    place = COPY_TO_PLACE(mCnnImageDescriptor.numInterleaveImages, place);
    place = COPY_TO_PLACE(mCnnImageDescriptor.interMode, place);

    place = COPY_TO_PLACE(mFrameId, place);

	place = COPY_TO_PLACE(streamerNameSize, place);
	if (streamerNameSize)
	{
		InuCommon::COsUtilities::memcpy(place, streamerNameSize, mStreamerName.c_str(), streamerNameSize);
	}
}



size_t CGeneralCnnFrameImp::Deserialize( const std::vector<InuDev::byte>& iBuffer, CSerializationParams& iSerializationParams )
{
	//call general-frame deserialize
	size_t pos = CBaseGeneralFrameImp::Deserialize(iBuffer, iSerializationParams);
	if (pos)
	{
        bool result = CopyFromBuffer(iBuffer, pos, sizeof(mCnnImageDescriptor.width), &mCnnImageDescriptor.width);
        result = result && CopyFromBuffer(iBuffer, pos, sizeof(mCnnImageDescriptor.height), &mCnnImageDescriptor.height);
        result = result && CopyFromBuffer(iBuffer, pos, sizeof(mCnnImageDescriptor.format), &mCnnImageDescriptor.format);
        result = result && CopyFromBuffer(iBuffer, pos, sizeof(mCnnImageDescriptor.x), &mCnnImageDescriptor.x);
        result = result && CopyFromBuffer(iBuffer, pos, sizeof(mCnnImageDescriptor.y), &mCnnImageDescriptor.y);
        result = result && CopyFromBuffer(iBuffer, pos, sizeof(mCnnImageDescriptor.stride), &mCnnImageDescriptor.stride);
        result = result && CopyFromBuffer(iBuffer, pos, sizeof(mCnnImageDescriptor.bufferHeight), &mCnnImageDescriptor.bufferHeight);
        result = result && CopyFromBuffer(iBuffer, pos, sizeof(mCnnImageDescriptor.bitsPerPixel), &mCnnImageDescriptor.bitsPerPixel);
        result = result && CopyFromBuffer(iBuffer, pos, sizeof(mCnnImageDescriptor.realBitsMask), &mCnnImageDescriptor.realBitsMask);
        result = result && CopyFromBuffer(iBuffer, pos, sizeof(mCnnImageDescriptor.numInterleaveImages), &mCnnImageDescriptor.numInterleaveImages);
        result = result && CopyFromBuffer(iBuffer, pos, sizeof(mCnnImageDescriptor.interMode), &mCnnImageDescriptor.interMode);
        
        result = result && CopyFromBuffer(iBuffer, pos, sizeof(mFrameId), &mFrameId);

        uint32_t streamerNameSize = 0;
        result = result && CopyFromBuffer(iBuffer, pos, sizeof(streamerNameSize), &streamerNameSize);
        if (streamerNameSize)
        {
            mStreamerName.resize(streamerNameSize);
            CopyFromBuffer(iBuffer, pos, streamerNameSize, &mStreamerName[0]);
            pos += streamerNameSize;
        }  
	}
	return pos;
}

CBaseFrameImp* CGeneralCnnFrameImp::Clone(bool iDeepCopy) const
{ 
    if (iDeepCopy)
    {
        return new CGeneralCnnFrameImp(*this);
    }

    auto ret = new CGeneralCnnFrameImp;

    ret->CBaseFrame::operator=(*this);

    ret->mData = nullptr;
    ret->mDataSize = mDataSize;
    ret->mReleaseData = false;

    return ret;
}


