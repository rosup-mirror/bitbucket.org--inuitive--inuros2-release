#include "ImageFrameImp.h"

#include "SerializableImpl.h"
#include "IpcMessage.h"

using namespace InuDev;
using namespace std;

//////////////////////////////////////////////////////////////////////
//                      CLASS CImageFrame IMPLEMENTATION                 //
//////////////////////////////////////////////////////////////////////

CImageFrameImp::CImageFrameImp(unsigned int iWidth, unsigned int iHeight,unsigned int iImageWidth, unsigned int iImageHeight, unsigned short iStartX, unsigned short iStartY, unsigned int iFormat) :
    CImageFrame (iWidth, iHeight, iImageWidth, iImageHeight,  iStartX, iStartY, iFormat), 
    mDisparityOffsetValue(0),
    mNumInterleavedImages(1),
    mExposureParamMutex(new InuCommon::BLock)
{
}

CImageFrameImp::CImageFrameImp(InuDev::byte* iData, unsigned int iWidth, unsigned int iHeight, unsigned int iImageWidth, unsigned int iImageHeight, unsigned short iStartX, unsigned short iStartY, unsigned int iFormat, bool iOwnData /*= true*/) :
    CImageFrame(iData, iWidth, iHeight, iImageWidth, iImageHeight, iStartX, iStartY, iFormat, iOwnData),
    mNumInterleavedImages(1),
    mExposureParamMutex(new InuCommon::BLock)
{
}

CImageFrameImp::CImageFrameImp(const CImageFrameImp& input) :
    CImageFrame(input),
    CBaseGeneralFrameImp(input),
    mExposureParamMutex(new InuCommon::BLock)
{   
    CopyImageValues(input, false, true);
}

CImageFrameImp::~CImageFrameImp()
{
    delete mExposureParamMutex;
}

CImageFrameImp& CImageFrameImp::operator=(const CImageFrameImp& input)
{ 
    if (this == &input)
    {
        return *this;
    }

    
    CImageFrame::operator=(input);
    CBaseGeneralFrameImp::operator=(input);

    mExposureParamMutex = new InuCommon::BLock;
    CopyImageValues(input, false, true);

    return *this; 
}

char*  CImageFrameImp::SerializeExposureParams(char* place, uint32_t iVersionNumber) const
{
    uint32_t paramsSize = uint32_t(mExposureParams.size());
    place = COPY_TO_PLACE(paramsSize, place);

    for (auto& elem : mExposureParams)
    {
        place = COPY_TO_PLACE(elem.first, place);
        place = COPY_TO_PLACE(elem.second.AnalogGain, place);
        place = COPY_TO_PLACE(elem.second.DigitalGain, place);
        place = COPY_TO_PLACE(elem.second.ExposureTime, place);

        if (iVersionNumber > 45)
        {
            place = COPY_TO_PLACE(elem.second.IspGain, place);
        }
    }

    return place;
}

void InuDev::CImageFrameImp::CopyImageValues(const CImageFrameImp& iOriginal, bool iOnlyMetaData, bool iCopyFormat)
{
	CBaseFrame::CopyFrameMetadata(iOriginal);

	// Image data
    mDisparityOffsetValue = iOriginal.mDisparityOffsetValue;
    {
        InuCommon::WriteLock lockThis(*mExposureParamMutex);
        InuCommon::ReadLock lock(*const_cast<CImageFrameImp&>(iOriginal).mExposureParamMutex);
        mExposureParams = iOriginal.mExposureParams;
    }
    mMinDisparity  = iOriginal.mMinDisparity;
    mNumOfInvalidDepthPixels = iOriginal.mNumOfInvalidDepthPixels;
    mFrameIndexForRecording = iOriginal.mFrameIndexForRecording;
    mDepthScale = iOriginal.mDepthScale;
    mDepthPosition = iOriginal.mDepthPosition;
    mReadoutTime = iOriginal.mReadoutTime;
    mDepthRegistrationType = iOriginal.mDepthRegistrationType;
    mUndistortionType = iOriginal.mUndistortionType;

    if (!iOnlyMetaData)
    {
        mWidth = iOriginal.mWidth;
        mHeight = iOriginal.mHeight;
        mCroppedImageWidth = iOriginal.mCroppedImageWidth;
        mCroppedImageHeight = iOriginal.mCroppedImageHeight,
        mCroppedImageTopLeftW = iOriginal.mCroppedImageTopLeftW;
        mCroppedImageTopLeftH = iOriginal.mCroppedImageTopLeftH;
    }

    if (iCopyFormat)
    {
        mFormat = iOriginal.mFormat;
    }
}

void CImageFrameImp::Serialize(std::vector<InuDev::byte>& oBuffer, ESerializationType iSerializationType, uint32_t iVersionNumber) const
{
    CBaseGeneralFrameImp::Serialize(oBuffer, iSerializationType, iVersionNumber);
    size_t pos = oBuffer.size();

    uint32_t serializationType = iSerializationType;

    InuCommon::ReadLock lock(*const_cast<CImageFrameImp*>(this)->mExposureParamMutex);
    uint32_t parametersSize = uint32_t(sizeof(mWidth) + sizeof(mHeight)
        + sizeof(mFormat) + sizeof(mMinDisparity) + sizeof(mMaxDisparity)
        + sizeof(WasRecorded) + (2 * sizeof(uint32_t)) + sizeof(mCroppedImageWidth)
        + sizeof(mCroppedImageHeight) + sizeof(mCroppedImageTopLeftW) +
        sizeof(mCroppedImageTopLeftH) + mExposureParams.size() * (sizeof(CExposureParams) + sizeof(uint16_t)) +
        sizeof(mNumOfInvalidDepthPixels) + sizeof(mDepthPosition) + sizeof(mDepthScale));


    parametersSize += sizeof(mReadoutTime);
    if (iVersionNumber > 42)
    {
        parametersSize += sizeof(mDepthRegistrationType);
    }
    if (iVersionNumber > 44)
    {
        parametersSize += sizeof(mUndistortionType);
    }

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

    char* place = COPY_TO_PLACE(mWidth, &oBuffer[pos]);
    place = COPY_TO_PLACE(mHeight, place);
    place = COPY_TO_PLACE(mFormat, place);
    place = COPY_TO_PLACE(mMinDisparity, place);
    place = COPY_TO_PLACE(mMaxDisparity, place);

    place = COPY_TO_PLACE(mCroppedImageWidth, place);
    place = COPY_TO_PLACE(mCroppedImageHeight, place);
    place = COPY_TO_PLACE(mCroppedImageTopLeftW, place);
    place = COPY_TO_PLACE(mCroppedImageTopLeftH, place);

    place = SerializeExposureParams(place, iVersionNumber);

    place = COPY_TO_PLACE(mNumOfInvalidDepthPixels, place);
    place = COPY_TO_PLACE(mDepthScale, place);
    place = COPY_TO_PLACE(mDepthPosition, place);

    if (iVersionNumber > 28)
    {
        place = COPY_TO_PLACE(mReadoutTime, place);
    }
    if (iVersionNumber > 42)
    {
        place = COPY_TO_PLACE(mDepthRegistrationType, place);
    }
    if (iVersionNumber > 44)
    {
        place = COPY_TO_PLACE(mUndistortionType, place);
    }
}

size_t  CImageFrameImp::Deserialize(const std::vector<unsigned char>& iBuffer, CSerializationParams& iSerializationParams)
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
            *this = *reinterpret_cast<CImageFrameImp*>(origPtr);
            return  iBuffer.size();
        }

        result = result && CopyFromBuffer(iBuffer, pos, sizeof(mWidth), &mWidth);
        result = result && CopyFromBuffer(iBuffer, pos, sizeof(mHeight), &mHeight);
        result = result && CopyFromBuffer(iBuffer, pos, sizeof(mFormat), &mFormat);
        result = result && CopyFromBuffer(iBuffer, pos, sizeof(mMinDisparity), &mMinDisparity);
        result = result && CopyFromBuffer(iBuffer, pos, sizeof(mMaxDisparity), &mMaxDisparity);

        result = result && CopyFromBuffer(iBuffer, pos, sizeof(mCroppedImageWidth), &mCroppedImageWidth);
        result = result && CopyFromBuffer(iBuffer, pos, sizeof(mCroppedImageHeight), &mCroppedImageHeight);
        result = result && CopyFromBuffer(iBuffer, pos, sizeof(mCroppedImageTopLeftW), &mCroppedImageTopLeftW);
        result = result && CopyFromBuffer(iBuffer, pos, sizeof(mCroppedImageTopLeftH), &mCroppedImageTopLeftH);

        result = result && DeserializeExposureParams(iBuffer, pos, CIpcMessage::CURRENT_VERSION_NUMBER);

        result = result && CopyFromBuffer(iBuffer, pos, sizeof(mNumOfInvalidDepthPixels), &mNumOfInvalidDepthPixels);
        result = result && CopyFromBuffer(iBuffer, pos, sizeof(mDepthScale), &mDepthScale);
        result = result && CopyFromBuffer(iBuffer, pos, sizeof(mDepthPosition), &mDepthPosition);
        result = result && CopyFromBuffer(iBuffer, pos, sizeof(mReadoutTime), &mReadoutTime);
        result = result && CopyFromBuffer(iBuffer, pos, sizeof(mDepthRegistrationType), &mDepthRegistrationType);
        result = result && CopyFromBuffer(iBuffer, pos, sizeof(mUndistortionType), &mUndistortionType);

        // Deserialization error
        if (result == false || pos == 0)
        {
            GetFrame().Valid = false;
            return  0;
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

bool  CImageFrameImp::DeserializeExposureParams(const std::vector<InuDev::byte>& iBuffer,size_t& pos, uint32_t iVersionNumber)
 {
     bool result = true;
     uint32_t vecSize(0);
     result = result && CopyFromBuffer(iBuffer, pos, sizeof(uint32_t), &vecSize);
     uint16_t tmp;

     InuCommon::WriteLock lock(*mExposureParamMutex);
     for (uint32_t i = 0 ; i < vecSize ; i++)
     {
         InuDev::CExposureParams t;// = mExposureParams.at(i);

         result = result && CopyFromBuffer(iBuffer, pos, sizeof(tmp), &tmp);
         result = result && CopyFromBuffer(iBuffer, pos, sizeof(t.AnalogGain), &t.AnalogGain);
         result = result && CopyFromBuffer(iBuffer, pos, sizeof(t.DigitalGain), &t.DigitalGain);
         result = result && CopyFromBuffer(iBuffer, pos, sizeof(t.ExposureTime), &t.ExposureTime);

         if (iVersionNumber > 45)
         {
             result = result && CopyFromBuffer(iBuffer, pos, sizeof(t.IspGain), &t.IspGain);
         }

         mExposureParams.insert(make_pair(tmp, t));
     }

     return result;
 }

CBaseFrameImp* CImageFrameImp::Clone(bool iDeepCopy) const
{ 
    if (iDeepCopy)
    {
        return new CImageFrameImp(*this);
    }

    auto ret = new CImageFrameImp(nullptr, mWidth, mHeight, mCroppedImageWidth, mCroppedImageHeight, mCroppedImageTopLeftW, mCroppedImageTopLeftH, mFormat, false);

    ret->CopyImageValues(*this);

    ret->mDataSize = mDataSize;

    return ret;
}

