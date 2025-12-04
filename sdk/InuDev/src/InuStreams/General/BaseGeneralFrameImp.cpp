#include "General/BaseGeneralFrameImp.h"

#include "GeneralFrame.h"
#include "SerializableImpl.h"
#include "OSUtilities.h"
#include "Logger.h"
#include "MemoryMapPool.h"

using namespace InuDev;

CBaseGeneralFrameImp::CBaseGeneralFrameImp()
{
}

void CBaseGeneralFrameImp::SetInternalBuffer(CSharedMemoryBlockContainer& iSmContainer)
{
    CGeneralFrame& frame = dynamic_cast<CGeneralFrame&>(GetFrame());
    if (frame.mReleaseData)
    {
        InuCommon::COsUtilities::FreeBuffer((char*)frame.mData, frame.mDataSize);
    }
    mSmContainer = iSmContainer;
    frame.mData = (InuDev::byte*)iSmContainer.mPtr + iSmContainer.mFwBufferOffset;
    LOG_INFO("CBaseGeneralFrameImp::SetInternalBuffer mFwBufferOffset: "+std::to_string(iSmContainer.mFwBufferOffset));
    frame.mReleaseData = false;
}

const CSharedMemoryBlockContainer& CBaseGeneralFrameImp::GetInternalBuffer() const
{
    return mSmContainer;
}


char* CBaseGeneralFrameImp::SerializeFullFrame(char* place, uint32_t bufferSize) const
{
    if (bufferSize > 0)
    {
        InuCommon::COsUtilities::memcpy((char*)place, bufferSize, (char*)(dynamic_cast<const CGeneralFrame&>(GetFrame()).GetData()), bufferSize);
        place += bufferSize;
    }

    return place;
}

char* CBaseGeneralFrameImp::SerializeSharedMemoryContainer(char* place, uint32_t nameSize, uint32_t iVersionNumber) const
{
    place = COPY_TO_PLACE(mSmContainer.mOffset, place);
    place = COPY_TO_PLACE(mSmContainer.mBlockCount, place);

    place = COPY_TO_PLACE(nameSize, place);
    InuCommon::COsUtilities::memcpy(place, nameSize, (char*)mSmContainer.mName.c_str(), nameSize);
    place = place + nameSize;

    if (iVersionNumber > 28)
    {
        place = COPY_TO_PLACE(mSmContainer.mFwBufferOffset, place);
    }

    return place;
}

void CBaseGeneralFrameImp::Serialize(std::vector<InuDev::byte>& oBuffer, ESerializationType iSerializationType, uint32_t iVersionNumber) const
{
    const CGeneralFrame& frame = dynamic_cast<const CGeneralFrame&>(GetFrame());

    CBaseFrameImp::Serialize(oBuffer, frame, iVersionNumber);

    size_t pos = oBuffer.size();

    uint32_t serializationType = iSerializationType;
    uint32_t nameSize = uint32_t(mSmContainer.mName.size() + 1);
    uint32_t bufferSize = frame.mDataSize;

    uint32_t parametersSize = sizeof(bufferSize) + sizeof(serializationType);

    if (iSerializationType == eSharedMemory)
    {
        // Block size is actually just 32 bit size.
        parametersSize += sizeof(mSmContainer.mOffset) + sizeof(mSmContainer.mBlockCount) + sizeof(nameSize) + nameSize;

        if (iVersionNumber > 28)
        {
            parametersSize += sizeof(mSmContainer.mFwBufferOffset);
        }

        oBuffer.resize(pos + parametersSize);
    }

    else if (iSerializationType == eFullSerialization)
    {
        oBuffer.resize(bufferSize + pos + parametersSize);
    }

    else if (iSerializationType == eDirectSerialization)
    {
        // Do nothing, will be implemented by the derived class
        return;
    }

    char* place = COPY_TO_PLACE(serializationType, &oBuffer[pos]);

    place = COPY_TO_PLACE(bufferSize, place);

    if (iSerializationType == eSharedMemory)
    {
        place = SerializeSharedMemoryContainer(place, nameSize, iVersionNumber);

    }
    else if (iSerializationType == eFullSerialization)
    {
        place = SerializeFullFrame(place, bufferSize);
    }
}

size_t  CBaseGeneralFrameImp::Deserialize(const std::vector<unsigned char>& iBuffer, CSerializationParams& iSerializationParams)
{
    try
    {
        CGeneralFrame& frame = dynamic_cast<CGeneralFrame&>(GetFrame());

        int oldFrameBufferSize = frame.mDataSize;

        size_t pos = CBaseFrameImp::Deserialize(iBuffer, frame);

        if (pos == 0 || !GetFrame().Valid)
        {
            return pos;
        }

        unsigned int serializationType = (unsigned int)eUninitializedSerialization;
        bool result = CopyFromBuffer(iBuffer, pos, sizeof(serializationType), &serializationType);
        iSerializationParams.mSerializationType = ESerializationType(serializationType);

        if (iSerializationParams.mSerializationType == eDirectSerialization)
        {
            // Do nothing, will be implemented by the derived class
            return  pos;
        }

        uint32_t bufferSize = 0;
        result = result && CopyFromBuffer(iBuffer, pos, sizeof(bufferSize), &bufferSize);
        frame.mDataSize = bufferSize;

        int newFrameBufferSize = frame.mDataSize;

        if ((ESerializationType)serializationType == eSharedMemory)
        {
            result = result && CopyFromBuffer(iBuffer, pos, sizeof(mSmContainer.mOffset), &mSmContainer.mOffset);
            result = result && CopyFromBuffer(iBuffer, pos, sizeof(mSmContainer.mBlockCount), &mSmContainer.mBlockCount);

            uint32_t nameSize;
            result = result && CopyFromBuffer(iBuffer, pos, sizeof(nameSize), &nameSize);
            if (!result || nameSize == 0 || (iBuffer.size() - pos < nameSize))
            {
                GetFrame().Valid = false;
                return  0;
            }

            mSmContainer.mName = std::string(&iBuffer[pos], &iBuffer[pos] + nameSize);
            pos += nameSize;

            result = result && CopyFromBuffer(iBuffer, pos, sizeof(mSmContainer.mFwBufferOffset), &mSmContainer.mFwBufferOffset);

            std::shared_ptr<CMemoryMappedArea>& memoryArea = iSerializationParams.mSharedMappedArea;
            if (!memoryArea || (iSerializationParams.mSharedMappedArea->mContainer.mName != mSmContainer.mName))
            {
                // In case of memory pool reallocation on service side
                memoryArea = CMemoryMapPool::Instance()->Get(mSmContainer.mName, iSerializationParams.mReadOnly);
                if (memoryArea == nullptr)
                {
                    LOG_WARNING_STREAMS("Shared memory is not initialized or reset, dropped frame " + std::to_string(frame.FrameIndex));
                    GetFrame().Valid = false;
                    return 0;
                }
            }

            void* SmPtr = (InuDev::byte*)memoryArea->mContainer.mPtr + mSmContainer.mOffset + SM_HEADER_SIZE;
            mSmContainer.mPtr = memoryArea->mContainer.mPtr;

            if (bufferSize > 0)
            {
                if (frame.mReleaseData)
                {
                    InuCommon::COsUtilities::FreeBuffer((char*)frame.mData, oldFrameBufferSize);
                }
                frame.mData = (unsigned char*)SmPtr + mSmContainer.mFwBufferOffset;
                frame.mReleaseData = false;
            }
        }
        else if ((ESerializationType)serializationType == eFullSerialization)
        {
            if (bufferSize > 0)
            {
                if (frame.mData == nullptr || (frame.mReleaseData && newFrameBufferSize != oldFrameBufferSize))
                {
                    InuCommon::COsUtilities::FreeBuffer((char*)frame.mData, oldFrameBufferSize);
                    frame.mData = (byte*)InuCommon::COsUtilities::AllocteBuffer(bufferSize);
                }
                frame.mReleaseData = true;

                if (iBuffer.size() - pos < bufferSize)
                {
                    GetFrame().Valid = false;
                    return  0;
                }
                InuCommon::COsUtilities::memcpy((char*)frame.mData, bufferSize, (char*)&iBuffer[pos], bufferSize);
                pos += bufferSize;
            }
        }

        // Deserialization error
        if (result == false || pos == 0)
        {
            GetFrame().Valid = false;
            return  0;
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

void CBaseGeneralFrameImp::HoldOnBuffer()
{
    CSharedMemoryPoolBlockData* headerData = (CSharedMemoryPoolBlockData*)((InuDev::byte*)mSmContainer.mPtr - mSmContainer.mOffset - SM_HEADER_SIZE);
    headerData->mPoolBlocksData[size_t(mSmContainer.mBlockCount)].mClientUsageCount += 1;
}


void CBaseGeneralFrameImp::ReleaseBuffer(const std::string& iSharedMemoryName)
{
    if (mSmContainer.mPtr == 0)
    {
        return;
    }

    if (mSmContainer.mName.empty() || (mSmContainer.mName != iSharedMemoryName))
    {
        return;
    }

    CSharedMemoryPoolBlockData* headerData = (CSharedMemoryPoolBlockData*)(mSmContainer.mPtr);

    if (headerData->mPoolBlocksData[size_t(mSmContainer.mBlockCount)].mClientUsageCount > 0)
    {
        headerData->mPoolBlocksData[size_t(mSmContainer.mBlockCount)].mClientUsageCount -= 1;
    }
}

/*
void CBaseGeneralFrameImp::SetFwBufferOffset(uint64_t iFwBufferOffset)
{
    mSmContainer.mFwBufferOffset = iFwBufferOffset;
}
*/
