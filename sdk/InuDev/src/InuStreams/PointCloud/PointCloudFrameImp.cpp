#include "PointCloudFrameImp.h"

#include "SerializableImpl.h"

using namespace InuDev;
using namespace std;


char*  CPointCloudFrameImp::SerializeExposureParams(char* place, uint32_t iVersion) const
{
    uint32_t paramsSize = uint32_t(mExposureParams.size());
    place = COPY_TO_PLACE(paramsSize, place);

    for (auto &elem : mExposureParams)
    {
        place = COPY_TO_PLACE(elem.first, place);
        place = COPY_TO_PLACE(elem.second.AnalogGain, place);
        place = COPY_TO_PLACE(elem.second.DigitalGain, place);
        place = COPY_TO_PLACE(elem.second.ExposureTime, place);
        if (iVersion > 51)
        {
            place = COPY_TO_PLACE(elem.second.IspGain, place);
        }
    }

    return place;
}

bool CPointCloudFrameImp::DeserializeExposureParams(const std::vector<InuDev::byte>& iBuffer, size_t& pos)
{
    bool result = true;
    uint32_t vecSize(0);
    result = result && CopyFromBuffer(iBuffer, pos, sizeof(uint32_t), &vecSize);
    uint16_t tmp;
    for (uint32_t i = 0; i < vecSize; i++)
    {
        InuDev::CExposureParams t;// = mExposureParams.at(i);
        
        result = result && CopyFromBuffer(iBuffer, pos, sizeof(tmp), &tmp);
        result = result && CopyFromBuffer(iBuffer, pos, sizeof(t.AnalogGain), &t.AnalogGain);
        result = result && CopyFromBuffer(iBuffer, pos, sizeof(t.DigitalGain), &t.DigitalGain);
        result = result && CopyFromBuffer(iBuffer, pos, sizeof(t.ExposureTime), &t.ExposureTime);
        if (mVersionNumber > 51)
        {
            result = result && CopyFromBuffer(iBuffer, pos, sizeof(t.IspGain), &t.IspGain);
        }

        mExposureParams.insert(std::make_pair(tmp, t));
    }

    return result;
}


void CPointCloudFrameImp::Serialize(std::vector<InuDev::byte>& oBuffer, ESerializationType iSerializationType, uint32_t iVersionNumber) const
{
    CBaseGeneralFrameImp::Serialize(oBuffer, iSerializationType, iVersionNumber);

    size_t pos = oBuffer.size();

    uint32_t serializationType = iSerializationType;
    size_t parametersSize = sizeof(mNumOfPoints) + sizeof(mFormat) +
		mExposureParams.size() * (sizeof(CExposureParams) + +sizeof(uint16_t)) + sizeof(uint32_t);

    if (iSerializationType == eDirectSerialization)
    {
        oBuffer.resize(pos + sizeof(serializationType) + sizeof(void*));

        //Direct serialization, hold a pointer to the frame.
        void* origPtr = (void*)this;

        char* place = COPY_TO_PLACE(serializationType, &oBuffer[pos]);
        place = COPY_TO_PLACE(origPtr, place);
        return;
    }

    oBuffer.resize(pos + parametersSize);

    char* place = COPY_TO_PLACE(mNumOfPoints, &oBuffer[pos]);
    place = COPY_TO_PLACE(mFormat, place);

    place = SerializeExposureParams(place, iVersionNumber);
    pos += parametersSize;

    if (Is3DSegements())
    {
        oBuffer.resize(pos + sizeof(uint32_t) + 2 * sizeof(uint32_t) * mSegments.size());

        uint32_t tmp = uint32_t(mSegments.size());
        char* place = COPY_TO_PLACE(tmp, &oBuffer[pos]);
        for (const auto& elem : mSegments)
        {
            place = COPY_TO_PLACE(elem.first, place);
            place = COPY_TO_PLACE(elem.second, place);
        }
    }
}

size_t CPointCloudFrameImp::Deserialize(const std::vector<InuDev::byte>& iBuffer, CSerializationParams& iSerializationParams)
{
    try
    {
        size_t pos = CBaseGeneralFrameImp::Deserialize(iBuffer, iSerializationParams);
        if (pos == 0 || !GetFrame().Valid)
        {
            return pos;
        }

        bool result = true;

        if (iSerializationParams.mSerializationType == eDirectSerialization)
        {
            //Direct serialization, hold a pointer to the frame.
            void* origPtr = nullptr;
            result = result && CopyFromBuffer(iBuffer, pos, sizeof(origPtr), &origPtr);
            *this = *reinterpret_cast<CPointCloudFrameImp*>(origPtr);
            return  iBuffer.size();
        }

        result = result && CopyFromBuffer(iBuffer, pos, sizeof(mNumOfPoints), &mNumOfPoints);
        result = result && CopyFromBuffer(iBuffer, pos, sizeof(mFormat), &mFormat);
        result = result && DeserializeExposureParams(iBuffer, pos);

        if (iBuffer.size() > pos)
        {
            uint32_t tmp = 0;
            result = result && CopyFromBuffer(iBuffer, pos, sizeof(tmp), &tmp);
            if (tmp > 0)
            {
                for (uint32_t i = 0; i < tmp; i++)
                {
                    std::pair<uint32_t, uint32_t> seg;
                    result = result && CopyFromBuffer(iBuffer, pos, sizeof(seg.first), &seg.first);
                    result = result && CopyFromBuffer(iBuffer, pos, sizeof(seg.second), &seg.second);
                    mSegments.push_back(seg);
                    if (result == false)
                    {
                        break;
                    }
                }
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

void CPointCloudFrameImp::Serialize(std::vector<InuDev::byte>& oBuffer, const CPointCloudFrameParams& iParams)
{
    const uint32_t headerSize = sizeof(iParams.ChannelId) + sizeof(iParams.FrameStart) + sizeof(iParams.FrameSize);
    oBuffer.resize(oBuffer.size() + headerSize);
    char* place = COPY_TO_PLACE(iParams.ChannelId, &oBuffer[0]);
    place = COPY_TO_PLACE(iParams.FrameStart, place);
    place = COPY_TO_PLACE(iParams.FrameSize, place);
}

bool CPointCloudFrameImp::Deserialize(const std::vector<InuDev::byte>& iBuffer, CPointCloudFrameParams& oParams, size_t& pos)
{
    bool result = true;

    result = result && CopyFromBuffer(iBuffer, pos, sizeof(oParams.ChannelId), &oParams.ChannelId);
    result = result && CopyFromBuffer(iBuffer, pos, sizeof(oParams.FrameStart), &oParams.FrameStart);
    result = result && CopyFromBuffer(iBuffer, pos, sizeof(oParams.FrameSize), &oParams.FrameSize);

    return result;
}

CBaseFrameImp* CPointCloudFrameImp::Clone(bool iDeepCopy) const
{
    if (iDeepCopy)
    {
        return new CPointCloudFrameImp(*this);
    }

    auto ret = new CPointCloudFrameImp;

    ret->CBaseFrame::operator=(*this);

    ret->mNumOfPoints = 0;
    ret->mFormat = mFormat;
    ret->mExposureParams = mExposureParams;

    ret->mData = nullptr;
    ret->mDataSize = mDataSize;
    ret->mReleaseData = false;

    return ret;
}
