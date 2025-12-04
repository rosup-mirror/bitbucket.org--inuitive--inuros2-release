#include "StereoImageStreamImp.h"

#include "SerializableImpl.h"
#include "General/StreamsConfigParams.h"
#include "InuSensorExt.h"

using namespace InuDev;
using namespace std;

CStereoImageFrameImp::CStereoImageFrameImp(unsigned int iWidth, unsigned int iHeight,unsigned int iImageWidth, unsigned int iImageHeight, unsigned short iStartX, unsigned short iStartY, unsigned int  iFormat, int iMasterSide) :
    CStereoImageFrame(iWidth, iHeight, iImageWidth, iImageHeight, iStartX, iStartY, iFormat)
{
    mMasterSide = iMasterSide;
}

CStereoImageFrameImp::CStereoImageFrameImp() :
    CStereoImageFrame()
{

}

CStereoImageFrameImp::~CStereoImageFrameImp()
{
}

CBaseFrameImp* CStereoImageFrameImp::Clone(bool iDeepCopy) const
{
    return new CStereoImageFrameImp(*this);
}

CBaseFrameImp& CStereoImageFrameImp::Assignment(const CBaseFrameImp& iInput)
{
    return operator=((const CStereoImageFrameImp&)iInput);
}

void CStereoImageFrameImp::Serialize(std::vector<unsigned char>& oBuffer, ESerializationType iSerializationType, uint32_t iVersionNumber) const
{
    CBaseFrameImp::Serialize(oBuffer, *this, iVersionNumber);
    size_t pos = oBuffer.size();

    unsigned int serializationType = iSerializationType;
    uint32_t nameSize  = (uint32_t)mSmContainer.mName.size() + 1;
    CImageFrame* image = mLeftFrame ? mLeftFrame : mRightFrame;
    unsigned int width = image->Width();
    unsigned int height = image->Height();
    unsigned int format = image->Format();
    unsigned int imageWidth = image->CroppedImageWidth();
    unsigned int imageHeight = image->CroppedImageHeight();
    unsigned short startX = image->CroppedImageTopLeftW();
    unsigned short startY = image->CroppedImageTopLeftH();

    int leftSize = mLeftFrame ? mLeftFrame->GetDataSize() : 0;
    int rightSize = mRightFrame ? mRightFrame->GetDataSize() : 0;

    uint32_t headerSize = sizeof(mSmContainer.mOffset) + sizeof(mSmContainer.mBlockCount) + sizeof(nameSize) + sizeof(width) + sizeof(height) + sizeof(format) + sizeof(leftSize) + sizeof(rightSize) + sizeof(WasRecorded) + sizeof(serializationType) + sizeof(imageWidth) + sizeof(imageHeight) + sizeof(startX) + sizeof(startY);

    if (iVersionNumber > 28)
    {
        headerSize += sizeof(mMasterSide);
        headerSize += sizeof(mSmContainer.mFwBufferOffset);
    }

    if (mLeftFrame)
    {
        headerSize += uint32_t(sizeof(uint32_t) + mLeftFrame->GetSensorsExposureParams().size() * (sizeof(CExposureParams) + +sizeof(uint16_t)));
        if (iVersionNumber > 28)
        {
            headerSize += sizeof(uint64_t); // additional image frame parameter mReadoutTime
        }
    }
    if (mRightFrame)
    {
        headerSize += uint32_t(sizeof(uint32_t) + mRightFrame->GetSensorsExposureParams().size() * (sizeof(CExposureParams) + +sizeof(uint16_t)));
        if (iVersionNumber > 28)
        {
            headerSize += sizeof(uint64_t); // additional image frame parameter mReadoutTime
        }
    }

    if (iSerializationType == eSharedMemory)
    {
        oBuffer.resize(pos + headerSize + nameSize);
    }
    else if (iSerializationType == eFullSerialization)
    {
        oBuffer.resize(pos + headerSize + nameSize + leftSize + rightSize);
    }
    else if (iSerializationType == eDirectSerialization)
    {
        oBuffer.resize(pos + sizeof(serializationType) + sizeof(void*)) ;
        //Direct serialization, hold a pointer to the frame.
        void* origPtr = (void*)this;

        char* place = COPY_TO_PLACE(serializationType, &oBuffer[pos]);
        place = COPY_TO_PLACE(origPtr, place);
        return;
    }

    char* place = COPY_TO_PLACE(serializationType, &oBuffer[pos]);
    place = COPY_TO_PLACE(width, place);
    place = COPY_TO_PLACE(height, place);
    place = COPY_TO_PLACE(format, place);

    place = COPY_TO_PLACE(leftSize,place);
    place = COPY_TO_PLACE(rightSize,place);
    if (iVersionNumber < 8)
    {
        place = COPY_TO_PLACE(WasRecorded,place);
    }
    //odeded
    if (iVersionNumber > 28)
    {
        place = COPY_TO_PLACE(mMasterSide, place);
    }

    if (iSerializationType == eSharedMemory)
    {
        place = SerializeSharedMemoryContainer(place, nameSize, iVersionNumber);
    }
    else if (iSerializationType == eFullSerialization)
    {
        place = SerializeFullFrame(place, leftSize, rightSize);
    }

    place = COPY_TO_PLACE(imageWidth, place);
    place = COPY_TO_PLACE(imageHeight, place);

    place = COPY_TO_PLACE(startX, place);
    place = COPY_TO_PLACE(startY, place);

    if(iVersionNumber > 8)
    {
        CImageFrameImp* leftFramePtr = ((CImageFrameImp*)mLeftFrame);
        CImageFrameImp* rightFramePtr = ((CImageFrameImp*)mRightFrame);
        if (leftFramePtr != nullptr)
        {
            place = leftFramePtr->SerializeExposureParams(place, iVersionNumber);

        }
        if (rightFramePtr != nullptr)
        {
            place = rightFramePtr->SerializeExposureParams(place, iVersionNumber);
        }
    }

    if (iVersionNumber > 28)
    {
        CImageFrameImp* leftFramePtr = ((CImageFrameImp*)mLeftFrame);
        CImageFrameImp* rightFramePtr = ((CImageFrameImp*)mRightFrame);
        if (leftFramePtr != nullptr)
        {
            uint64_t readoutTime = leftFramePtr->GetReadoutTime();
            place = COPY_TO_PLACE(readoutTime, place);
        }
        if (rightFramePtr != nullptr)
        {
            uint64_t readoutTime = rightFramePtr->GetReadoutTime();
            place = COPY_TO_PLACE(readoutTime, place);
        }
    }
}

char* CStereoImageFrameImp::SerializeFullFrame(char* place, int leftSize, int rightSize) const
{
    if (leftSize > 0)
    {
        InuCommon::COsUtilities::memcpy( (char*)place,leftSize, (char*)mLeftFrame->GetData(),leftSize);
        place += leftSize;
    }
    if (rightSize > 0)
    {
        InuCommon::COsUtilities::memcpy( (char*)place,rightSize, (char*)mRightFrame->GetData(),rightSize);
        place += rightSize;
    }

    return place;
}

char* CStereoImageFrameImp::SerializeSharedMemoryContainer(char* place, uint32_t nameSize, uint32_t iVersionNumber) const
{
    place = COPY_TO_PLACE(mSmContainer.mOffset, place);
    place = COPY_TO_PLACE(mSmContainer.mBlockCount, place);

    if (iVersionNumber > 28)
    {
        place = COPY_TO_PLACE(mSmContainer.mFwBufferOffset, place);
    }

    //write shared memory name
    place = COPY_TO_PLACE(nameSize,place);
    InuCommon::COsUtilities::memcpy(place,nameSize , (char*)mSmContainer.mName.c_str(), nameSize);
    return place + nameSize;
}

size_t  CStereoImageFrameImp::Deserialize(const std::vector<InuDev::byte>& iBuffer, CSerializationParams& iSerializationParams)
{
    try
    {
        delete mLeftFrame;
        delete mRightFrame;

        mLeftFrame = nullptr;
        mRightFrame = nullptr;

        unsigned int serializationType = eUninitializedSerialization;
        unsigned int width = 0;
        unsigned int height = 0;
        unsigned int imageWidth = 0;
        unsigned int imageHeight = 0;
        unsigned short startX = 0;
        unsigned short startY = 0;

        unsigned int format = eEmpty;

        bool result = true;

        size_t pos = CBaseFrameImp::Deserialize(iBuffer, *this);
        if (pos == 0 || !GetFrame().Valid)
        {
            return pos;
        }

        result = result && CopyFromBuffer(iBuffer, pos, sizeof(serializationType), &serializationType);
        if ((ESerializationType)serializationType == eDirectSerialization)
        {
            //Direct serialization, hold a pointer to the frame.
            void* origPtr = nullptr;
            result = result && CopyFromBuffer(iBuffer, pos, sizeof(origPtr), &origPtr);
            *this = *reinterpret_cast<CStereoImageFrameImp*>(origPtr);
            return  iBuffer.size();
        }

        result = result && CopyFromBuffer(iBuffer, pos, sizeof(width), &width);
        result = result && CopyFromBuffer(iBuffer, pos, sizeof(height), &height);
        result = result && CopyFromBuffer(iBuffer, pos, sizeof(format), &format);

        int leftSize(0), rightSize(0);
        result = result && CopyFromBuffer(iBuffer, pos, sizeof(leftSize), &leftSize);
        result = result && CopyFromBuffer(iBuffer, pos, sizeof(rightSize), &rightSize);
        if (mVersionNumber < 8)
        {
            result = result && CopyFromBuffer(iBuffer, pos, sizeof(WasRecorded), &WasRecorded);
        }

        if (mVersionNumber > 28)
        {
            result = result && CopyFromBuffer(iBuffer, pos, sizeof(mMasterSide), &mMasterSide);
        }

        if ((ESerializationType)serializationType == eSharedMemory)
        {
            pos = DeserializeFromSharedMemory(iBuffer, pos, leftSize, width, height, width, height, 0, 0, format, rightSize, iSerializationParams);
        }
        else if ((ESerializationType)serializationType == eFullSerialization)
        {
            pos = DeserializeFull(leftSize, iBuffer, pos, width, height, width, height, 0, 0, format, rightSize);
        }


        if (mVersionNumber >= 7)
        {
            result = result && CopyFromBuffer(iBuffer, pos, sizeof(imageWidth), &imageWidth);
            result = result && CopyFromBuffer(iBuffer, pos, sizeof(imageHeight), &imageHeight);
            result = result && CopyFromBuffer(iBuffer, pos, sizeof(startX), &startX);
            result = result && CopyFromBuffer(iBuffer, pos, sizeof(startY), &startY);


            CImageFrameImp* leftFramePtr = ((CImageFrameImp*)mLeftFrame);
            CImageFrameImp* rightFramePtr = ((CImageFrameImp*)mRightFrame);
            if (leftFramePtr != nullptr)
            {
                leftFramePtr->mCroppedImageWidth  = imageWidth;
                leftFramePtr->mCroppedImageHeight = imageHeight;
                leftFramePtr->mCroppedImageTopLeftW = startX;
                leftFramePtr->mCroppedImageTopLeftH = startY;
            }
            if (rightFramePtr != nullptr)
            {
                rightFramePtr->mCroppedImageWidth  = imageWidth;
                rightFramePtr->mCroppedImageHeight = imageHeight;
                rightFramePtr->mCroppedImageTopLeftW = startX;
                rightFramePtr->mCroppedImageTopLeftH = startY;
            }
        }
        else
        {
            CImageFrameImp* leftFramePtr = ((CImageFrameImp*)mLeftFrame);
            CImageFrameImp* rightFramePtr = ((CImageFrameImp*)mRightFrame);
            if (leftFramePtr != nullptr)
            {
                leftFramePtr->mCroppedImageWidth  = width;
                leftFramePtr->mCroppedImageHeight = height;
                leftFramePtr->mCroppedImageTopLeftW = 0;
                leftFramePtr->mCroppedImageTopLeftH = 0;
            }
            if (rightFramePtr != nullptr)
            {
                rightFramePtr->mCroppedImageWidth  = width;
                rightFramePtr->mCroppedImageHeight = height;
                rightFramePtr->mCroppedImageTopLeftW = 0;
                rightFramePtr->mCroppedImageTopLeftH = 0;
            }
        }
        if(mVersionNumber > 8)
        {
            CImageFrameImp* leftFramePtr = ((CImageFrameImp*)mLeftFrame);
            CImageFrameImp* rightFramePtr = ((CImageFrameImp*)mRightFrame);
            if (leftFramePtr != nullptr)
            {
                result = result && leftFramePtr->DeserializeExposureParams(iBuffer,pos, mVersionNumber);
            }
            if (rightFramePtr != nullptr)
            {
                result = result && rightFramePtr->DeserializeExposureParams(iBuffer,pos, mVersionNumber);

            }
        }

        if (mVersionNumber > 28)
        {
            CImageFrameImp* leftFramePtr = ((CImageFrameImp*)mLeftFrame);
            CImageFrameImp* rightFramePtr = ((CImageFrameImp*)mRightFrame);
            if (leftFramePtr != nullptr)
            {
                uint64_t readoutTime = 0;
                result = result && CopyFromBuffer(iBuffer, pos, sizeof(readoutTime), &readoutTime);
                leftFramePtr->SetReadoutTime(readoutTime);
            }
            if (rightFramePtr != nullptr)
            {
                uint64_t readoutTime = 0;
                result = result && CopyFromBuffer(iBuffer, pos, sizeof(readoutTime), &readoutTime);
                rightFramePtr->SetReadoutTime(readoutTime);
            }
        }

        if (mLeftFrame)
        {
            mLeftFrame->mProjectorLevel = mProjectorLevel;
            mLeftFrame->mProjectorType = mProjectorType;
        }
        if (mRightFrame)
        {
            mRightFrame->mProjectorLevel = mProjectorLevel;
            mRightFrame->mProjectorType = mProjectorType;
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


size_t InuDev::CStereoImageFrameImp::DeserializeFromSharedMemory(const std::vector<InuDev::byte>& iBuffer, size_t pos, int leftSize, unsigned int width, unsigned int height, unsigned int imageWidth, unsigned int imageHeight, unsigned short iStartX, unsigned short iStartY, unsigned int format, int rightSize, CSerializationParams& iSerializationParams)
{
    bool result = true;

    result = result && CopyFromBuffer(iBuffer, pos, sizeof(mSmContainer.mOffset), &mSmContainer.mOffset);
    result = result && CopyFromBuffer(iBuffer, pos, sizeof(mSmContainer.mBlockCount), &mSmContainer.mBlockCount);

    if (mVersionNumber > 28)
    {
        result = result && CopyFromBuffer(iBuffer, pos, sizeof(mSmContainer.mFwBufferOffset), &mSmContainer.mFwBufferOffset);
    }

    uint32_t nameSize;
    result = result && CopyFromBuffer(iBuffer, pos, sizeof(nameSize), & nameSize);

    if (result == false)
    {
        GetFrame().Valid = false;
        return  0;
    }

    mSmContainer.mName = std::string(&iBuffer[pos], &iBuffer[pos] + nameSize);
    pos += nameSize;

    std::shared_ptr<CMemoryMappedArea>& memoryArea = iSerializationParams.mSharedMappedArea;
    if (!memoryArea || (iSerializationParams.mSharedMappedArea->mContainer.mName != mSmContainer.mName))
    {
        // In case of memory pool reallocation on service side
        memoryArea = CMemoryMapPool::Instance()->Get(mSmContainer.mName, iSerializationParams.mReadOnly);
        if (memoryArea == nullptr)
        {
            LOG_WARNING_STREAMS("Shared memory is not initialized or reset, dropped frame " + std::to_string(FrameIndex));
            GetFrame().Valid = false;
            return 0;
        }
    }

    void* SmPtr = (InuDev::byte*)memoryArea->mContainer.mPtr + mSmContainer.mOffset + SM_HEADER_SIZE;
    mSmContainer.mPtr = memoryArea->mContainer.mPtr;

    if (mSmContainer.mFwBufferOffset == 0)
    {
        if (leftSize > 0)
        {
            PopulateFrameFromSerialize(mLeftFrame, (unsigned char*)SmPtr, width, height, imageWidth, imageHeight, iStartX, iStartY, format, false);
        }
        if (rightSize > 0)
        {
            PopulateFrameFromSerialize(mRightFrame, (unsigned char*)SmPtr + rightSize, width, height, imageWidth, imageHeight, iStartX, iStartY, format, false);
        }
    }
    else
    {
        if (leftSize > 0)
        {
            PopulateFrameFromSerialize(mLeftFrame, (unsigned char*)SmPtr + mSmContainer.mFwBufferOffset, width, height, imageWidth, imageHeight, iStartX, iStartY, format, false);
        }
        if (rightSize > 0)
        {
            PopulateFrameFromSerialize(mRightFrame, (unsigned char*)SmPtr /*+ rightSize*/ + mSmContainer.mFwBufferOffset, width, height, imageWidth, imageHeight, iStartX, iStartY, format, false);
        }
    }
    return pos;
}

size_t InuDev::CStereoImageFrameImp::DeserializeFull(int leftSize, const std::vector<InuDev::byte>& iBuffer, size_t pos, unsigned int width, unsigned int height, unsigned int imageWidth, unsigned int imageHeight,unsigned short iStartX, unsigned short iStartY, unsigned int format, int rightSize)
{
    if (leftSize > 0)
    {
        unsigned char* tempData = (unsigned char*)InuCommon::COsUtilities::AllocteBuffer(leftSize);

        if (iBuffer.size() - pos < (unsigned int)leftSize)
        {
            GetFrame().Valid = false;
            return  0;
        }
        InuCommon::COsUtilities::memcpy( (char*)tempData,leftSize, (char*) &iBuffer[pos],leftSize);
        pos += leftSize;

        PopulateFrameFromSerialize(mLeftFrame, tempData, width, height, imageWidth, imageHeight,iStartX,iStartY, format);
    }
    if (rightSize > 0)
    {
        unsigned char* tempData = (unsigned char*)InuCommon::COsUtilities::AllocteBuffer(rightSize);

        if (iBuffer.size() - pos < (unsigned int)rightSize)
        {
            GetFrame().Valid = false;
            return  0;
        }
        //assuming rightSize = leftSize or leftSize = 0 .... Both frames of the same size
        InuCommon::COsUtilities::memcpy((char*)tempData,rightSize, (char*) &iBuffer[pos], rightSize);
        pos += rightSize;

        PopulateFrameFromSerialize(mRightFrame, tempData, width, height, imageWidth, imageHeight, iStartX, iStartY, format);
    }
    return pos;
}


void InuDev::CStereoImageFrameImp::SetInternalBuffer(CSharedMemoryBlockContainer& iSmContainer)
{
    mSmContainer = iSmContainer;
    unsigned int width          = mLeftFrame->Width();
    unsigned int height         = mLeftFrame->Height();
    unsigned int imageWidth     = mLeftFrame->CroppedImageWidth();
    unsigned int imageHeight    = mLeftFrame->CroppedImageHeight();
    unsigned short stratX       = mLeftFrame->CroppedImageTopLeftW();
    unsigned short stratY       = mLeftFrame->CroppedImageTopLeftH();

    unsigned int  format  = mLeftFrame->Format();
    time_t       timestamp      = mLeftFrame->Timestamp;
    unsigned int bufferSize     = mLeftFrame->BufferSize();

    delete mLeftFrame;
    delete mRightFrame;

    if (!iSmContainer.mFwBufferOffset)
    {
        mLeftFrame = new CImageFrameImp((InuDev::byte*)mSmContainer.mPtr, width, height, imageWidth, imageHeight, stratX, stratY, format, false);
        mRightFrame = new CImageFrameImp((InuDev::byte*)mSmContainer.mPtr + bufferSize, width, height, imageWidth, imageHeight, stratX, stratY, format, false);
        mLeftFrame->Timestamp = mRightFrame->Timestamp = timestamp;
    }
    else
    {
        if (mMasterSide == eLeft)
        {
            mLeftFrame = new CImageFrameImp((InuDev::byte*)mSmContainer.mPtr + iSmContainer.mFwBufferOffset, width, height, imageWidth, imageHeight, stratX, stratY, format, false);
            mRightFrame = nullptr;
        }
        else
        {
            mRightFrame = new CImageFrameImp((InuDev::byte*)mSmContainer.mPtr + iSmContainer.mFwBufferOffset, width, height, imageWidth, imageHeight, stratX, stratY, format, false);
            mLeftFrame = nullptr;
        }
    }
}

void CStereoImageFrameImp::ReleaseBuffer(const std::string& iSharedMemoryName)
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

void InuDev::CStereoImageFrameImp::PopulateFrameFromSerialize(CImageFrame*& frame, unsigned char* tempData, unsigned int width, unsigned int height, unsigned int imagewidth, unsigned int imageHeight, unsigned short iStartX, unsigned short iStartY, unsigned int format, bool iOwnData)
{
    frame = new CImageFrameImp(tempData, width,height,imagewidth,imageHeight,iStartX,iStartY,(unsigned int) (format), iOwnData);
    frame->Timestamp = CBaseFrame::Timestamp;
    frame->FrameIndex = CBaseFrame::FrameIndex;
    frame->ChunkIndex = CBaseFrame::ChunkIndex;
    frame->Valid = CBaseFrame::Valid;
    frame->Score = CBaseFrame::Score;
}

const CSharedMemoryBlockContainer& CStereoImageFrameImp::GetInternalBuffer() const
{
    return mSmContainer;
}

void CStereoImageFrameImp::SetLeftFrame( CImageFrameImp* input )
{
    if (mSmContainer.mPtr)
    {
        delete mLeftFrame;
    }
    mLeftFrame = input;
}

void CStereoImageFrameImp::SetRightFrame( CImageFrameImp* input )
{
    if (mSmContainer.mPtr)
    {
        delete mRightFrame;
    }
    mRightFrame = input;
}

CStereoImageFrame& CStereoImageFrame::operator=( const CStereoImageFrame& input )
{
    delete mLeftFrame;
    delete mRightFrame;
    CBaseFrame::operator=(input);
    if (input.mLeftFrame)
    {
        mLeftFrame = new CImageFrameImp(*static_cast<const CImageFrameImp*>(input.GetLeftFrame()));
    }
    else
    {
        mLeftFrame = nullptr;
    }

    if (input.mRightFrame)
    {
        mRightFrame = new CImageFrameImp(*static_cast<const CImageFrameImp*>(input.GetRightFrame()));
    }
    else
    {
        mRightFrame = nullptr;
    }


    return *this;
}

CStereoImageFrame& CStereoImageFrame::operator=(const CStereoImageFrame&& input )
{
    delete mLeftFrame;
    delete mRightFrame;
    CBaseFrame::operator=(std::move(input));

    if (input.mLeftFrame)
    {
        mLeftFrame = new CImageFrameImp(std::move(*static_cast<CImageFrameImp*>(input.mLeftFrame)));
    }
    else
    {
        mLeftFrame = nullptr;
    }

    if (input.mRightFrame)
    {
        mRightFrame = new CImageFrameImp(std::move(*static_cast<CImageFrameImp*>(input.mRightFrame)));
    }
    else
    {
        mRightFrame = nullptr;
    }


    return *this;
}
CStereoImageFrame::~CStereoImageFrame()
{
    delete mLeftFrame;
    delete mRightFrame;
}

CStereoImageFrame::CStereoImageFrame(const CStereoImageFrame&& input ) :
    CBaseFrame(input),
    mLeftFrame(input.mLeftFrame == nullptr ? nullptr : new CImageFrameImp(std::move(*static_cast<const CImageFrameImp*>(input.GetLeftFrame())))),
    mRightFrame(input.mRightFrame == nullptr ? nullptr : new CImageFrameImp(std::move(*static_cast<const CImageFrameImp*>(input.GetRightFrame()))))
{

}

CStereoImageFrame::CStereoImageFrame( const CStereoImageFrame& input ) :
    CBaseFrame(input),
    mLeftFrame(input.mLeftFrame == nullptr ? nullptr : new CImageFrameImp(*static_cast<const CImageFrameImp*>(input.GetLeftFrame()))),
    mRightFrame(input.mRightFrame == nullptr ? nullptr : new CImageFrameImp(*static_cast<const CImageFrameImp*>(input.GetRightFrame())))
{

}

CStereoImageFrame::CStereoImageFrame(unsigned int iWidth, unsigned int iHeight, unsigned int iImageWidth, unsigned int iImageHeight, unsigned short iStartX, unsigned short iStartY, unsigned int  iFormat) :
    CBaseFrame(),
    mLeftFrame(new CImageFrameImp(iWidth, iHeight, iImageWidth, iImageHeight, iStartX, iStartY, iFormat)),
    mRightFrame(new CImageFrameImp(iWidth, iHeight, iImageWidth, iImageHeight, iStartX, iStartY, iFormat))
{

}

CStereoImageFrame::CStereoImageFrame() :
    CBaseFrame(),
    mLeftFrame(new CImageFrameImp()),
    mRightFrame(new CImageFrameImp())
{

}

InuDev::CStereoImageStreamImp::CStereoImageStreamImp( std::weak_ptr<CInuSensorImp> iSensor, CIpcMessage::ChannelIDType iChannelID ) : CBaseStreamImp(iSensor, iChannelID), CStereoImageStream()
{
    mEventBufferSize = CStreamsConfigParams::GetTheInstance().mVideo.mMemoryPoolSize;
}

CStereoImageStreamImp::~CStereoImageStreamImp()
{
    Stop();
    Terminate();
}

CInuError CStereoImageStreamImp::Init()
{
    CInuError ret = eStatusOK;
    vector<unsigned char>*  serializedData = new vector<unsigned char>();
    serializedData->push_back('0'); // Deprecated input type (unsigned char)('0');
    serializedData->push_back('0');// setting non interleaved by default
    std::shared_ptr< vector<unsigned char>> data(serializedData);
    return  BaseInit(data);
}

CInuError  CStereoImageStreamImp::Init(EOutputFormat iOutputType)
{
    mChannelID.OutputType = iOutputType;
    return Init();
}

CInuError CStereoImageStreamImp::Terminate()
{
    CInuError ret=eStatusOK;
    ret = BaseTerminate();
    return ret;
}

CInuError CStereoImageStreamImp::Start()
{
    CInuError ret=eStatusOK;
    ret = BaseStart();
    return ret;
}

CInuError CStereoImageStreamImp::Start(bool iStartSensorControl)
{
    CInuError ret = eStatusOK;
    vector<unsigned char>* serializedData = new vector<unsigned char>();
    serializedData->push_back(uint8_t(iStartSensorControl));
    shared_ptr<vector<unsigned char>> data(serializedData);
    ret = BaseStart(data);
    return ret;
}

CInuError CStereoImageStreamImp::StartMipi()
{
    shared_ptr<vector<unsigned char>>  data(new vector<unsigned char>());
    CInuError ret = InvokeServer(GetServiceType(), CIpcMessage::eStartMipi, BASIC_TIMEOUT * 3, data);
    
    return ret;
}

CInuError CStereoImageStreamImp::StopMipi()
{
    shared_ptr<vector<unsigned char>>  data(new vector<unsigned char>());
    CInuError ret = InvokeServer(GetServiceType(), CIpcMessage::eStopMipi, BASIC_TIMEOUT * 3, data);

    return ret;
}


CInuError CStereoImageStreamImp::Register(CallbackFunction iCallback, unsigned int iTimeout)
{
    return SetCallbackAndStartAquisition(iCallback, iTimeout);
}

CInuError CStereoImageStreamImp::Stop()
{
    CInuError ret=eStatusOK;
    ret = BaseStop();

    return ret;
}

CInuError CStereoImageStreamImp::GetFrame(std::shared_ptr<const CStereoImageFrame>& iFrame, unsigned int iTimeout)
{
    if (mState != eStarted)
    {
        return eStreamWrongState;
    }

    StartServiceAcquisition();

    shared_ptr<vector<unsigned char>>  data(new vector<unsigned char>());
    CInuError ret=InvokeServer(GetServiceType(), CIpcMessage::ePumpStream, iTimeout, data);
    if (ret == eOK)
    {
        CSerializationParams params(mMemoryMappedArea);

        CStereoImageFrameImp* temp = new CStereoImageFrameImp;
        temp->Deserialize(*data, params);
        iFrame = std::shared_ptr<CStereoImageFrame>(temp, CBaseFrameImp::CBaseFramedeleter(shared_from_this()));
        if (!iFrame->Valid)
        {
            ret = eInvalidFrame;
        }
    }
    return ret;
}

CInuError CStereoImageFrameImp::CopyImageValuesToInterleave(const CStereoImageFrameImp& iOriginal, uint32_t iLeftSensorID, uint32_t iRightSensorID)
{
    CImageFrameImp* leftFramePtr = ((CImageFrameImp*)mLeftFrame);
    CImageFrameImp* rightFramePtr = ((CImageFrameImp*)mRightFrame);
    if (leftFramePtr == nullptr || rightFramePtr == nullptr)
    {
        return eGeneralException;
    }

    leftFramePtr->CopyImageValues(*(CImageFrameImp*)(iOriginal.GetRightFrame()));
    std::map<uint32_t, CExposureParams> newExposureParams;
    if (leftFramePtr->GetSensorsExposureParams().size())// size can be zero when working in injection mode
    {
        auto iter = leftFramePtr->GetSensorsExposureParams().find(iLeftSensorID);
        if(iter != leftFramePtr->GetSensorsExposureParams().end())
        {
			newExposureParams.insert(std::make_pair(iLeftSensorID, iter->second));
			leftFramePtr->SetExposureParams(newExposureParams);
			newExposureParams.clear();
        }
		else
		{
			LOG_WARNING("CStereoImageFrameImp::CopyImageValuesToInterleave Missing exposure information");
		}
    }

    rightFramePtr->CopyImageValues(*(CImageFrameImp*)(iOriginal.GetRightFrame()));
    if (rightFramePtr->GetSensorsExposureParams().size())// size can be zero when working in injection mode
    {
        auto iter = rightFramePtr->GetSensorsExposureParams().find(iRightSensorID);
        if (iter != rightFramePtr->GetSensorsExposureParams().end())
        {
			newExposureParams.insert(std::make_pair(iRightSensorID, iter->second));
			rightFramePtr->SetExposureParams(newExposureParams);
        }
		else
		{
			LOG_WARNING("CStereoImageFrameImp::CopyImageValuesToInterleave Missing exposure information");
		}
    }

    CopyFrameMetadata(iOriginal);

    return eStatusOK;
}

void CStereoImageFrameImp::CopyImageValues(const CStereoImageFrameImp& iOriginal )
{

    CImageFrameImp* leftFramePtr = ((CImageFrameImp*)mLeftFrame);
    CImageFrameImp* rightFramePtr = ((CImageFrameImp*)mRightFrame);

    if (leftFramePtr != nullptr && iOriginal.GetLeftFrame() != nullptr)
    {
        leftFramePtr->CopyImageValues(*(CImageFrameImp*)(iOriginal.GetLeftFrame()));
    }
    if (rightFramePtr != nullptr && iOriginal.GetRightFrame() != nullptr)
    {
        rightFramePtr->CopyImageValues(*(CImageFrameImp*)(iOriginal.GetRightFrame()));
    }

    CopyFrameMetadata(iOriginal);
}

void CStereoImageStreamImp::ReleaseSM(const std::shared_ptr<CIpcMessage> iMessage)
{
    const std::vector<InuDev::byte>& iBuffer = *iMessage->GetSharedClientData();
    CBaseFrameImp*  actualFrameSharePtr = Deserialize(iBuffer);
    actualFrameSharePtr->ReleaseBuffer(GetMemoryMappedName());
    LOG_INFO("release after drop frame");
}

CInuError CStereoImageStreamImp::SetCroppingROI(uint32_t iStartX, uint32_t iStartY, CCropParams::ECropType iCropType)
{
    if (mState != eStarted)
    {
        return eStreamWrongState;
    }

    shared_ptr<vector<unsigned char>>  data(new vector<unsigned char>());
    SerializeCroppingROI(*data, iStartX, iStartY, iCropType);

    CInuError ret = InvokeServer(GetServiceType(), CIpcMessage::eStreamSetCroppingROI, BASIC_TIMEOUT * 3, data);
    return ret;
}

CInuError CStereoImageStreamImp::GetFrame(std::shared_ptr<const CBaseFrame>& oFrame, unsigned int iTimeout /*= CBaseStream::FPS_BASED_TIMEOUT*/)
{
    std::shared_ptr<const CStereoImageFrame> frame;
    CInuError res = GetFrame(frame, iTimeout);
    {
        oFrame = frame;
    }
    return res;
}

CInuError CStereoImageStreamImp::Register(CBaseStream::CallbackFunction iCallback, unsigned int iTimeout /*= CBaseStream::FPS_BASED_TIMEOUT*/)
{
    return SetCallbackAndStartAquisition(iCallback, iTimeout);
}

