#include "InjectionStreamImp.h"
#include "AI/GeneralCnnFrameImp.h"
#include "SerializableImpl.h"

using namespace InuDev;
using namespace std;

const unsigned int DEF_WIDTH = 2000;

CInjectionStreamImp::CInjectionStreamImp(std::weak_ptr<CInuSensorImp> iSensor, CIpcMessage::ChannelIDType& channelIDType)
	: CBaseStreamImp(iSensor, channelIDType)
	, mImagePoolFrameSize(0)
{
}

CInjectionStreamImp::~CInjectionStreamImp()
{
	Terminate();
}

CInuError CInjectionStreamImp::Init()
{
	return Init(DEFAULT_BUFF_SIZE);
}

CInuError CInjectionStreamImp::Init(unsigned int iBufferSize)
{
	CInuError  ret = BaseInit();
	if (ret != eOK)
	{
		return ret;
	}

	return InitMemoryPool(iBufferSize);
}

CInuError CInjectionStreamImp::Terminate()
{
	return BaseTerminate();
}

CInuError CInjectionStreamImp::Start()
{
	return BaseStart();
}

CInuError CInjectionStreamImp::Stop()
{
	return BaseStop();
}

CInuError CInjectionStreamImp::WriteData(const unsigned char* iBuffer, unsigned int iBufferLen)
{
	if (iBuffer == nullptr || iBufferLen == 0)
	{
		RETURN_EXCEPT_STREAMS(eGeneralException);
	}

	std::shared_ptr<CImageFrameImp> prototype = std::make_shared<CImageFrameImp>((InuDev::byte*)nullptr,
        DEF_WIDTH, iBufferLen / DEF_WIDTH, DEF_WIDTH, iBufferLen / DEF_WIDTH, 0, 0, eSegmentationImage, false);

	std::shared_ptr<CImageFrame> allocatedBuffer;
	CInuError ret = AllocateFrame(allocatedBuffer, prototype);
	if (ret != eOK)
	{
		return ret;
	}
	shared_ptr<CImageFrameImp> holder = dynamic_pointer_cast<CImageFrameImp>(allocatedBuffer);
	holder->Valid = true;

	//copy buffer data to shared memory
	InuCommon::COsUtilities::memcpy(holder->GetData(), iBufferLen, iBuffer, iBufferLen);
	//set members serialize the object
	shared_ptr<vector<unsigned char>>  data(new vector<unsigned char>());
	holder->SetBufferSize(iBufferLen);
	//Serialization depends on the IPC type.
	holder->Serialize(*data, SerializationType(), CIpcMessage::CURRENT_VERSION_NUMBER);

	return CommitInjection(holder);
}

CInuError CInjectionStreamImp::InjectFrame(shared_ptr<CImageFrame> iFrame)
{
	if (iFrame == nullptr)
	{
		RETURN_EXCEPT_STREAMS(eGeneralException);
	}

	std::shared_ptr<CImageFrame> allocatedBuffer;
	CInuError ret = AllocateFrame(allocatedBuffer, iFrame);
	if (ret != eOK)
	{
		return ret;
	}

	shared_ptr<CImageFrameImp> holder = dynamic_pointer_cast<CImageFrameImp>(allocatedBuffer);
	holder->Valid = true;
	//copy buffer data to shared memory
	InuCommon::COsUtilities::memcpy(holder->GetData(), mImagePoolFrameSize, iFrame->GetData(), iFrame->GetDataSize());
	holder->SetFormat(iFrame->Format());
	holder->SetWidth(iFrame->Width());
	holder->SetHeight(iFrame->Height());
	holder->SetCroppedImageWidth(iFrame->CroppedImageWidth());
	holder->SetCroppedImageHeight(iFrame->CroppedImageHeight());
	holder->SetCroppedImageTopLeftW(iFrame->CroppedImageTopLeftW());
	holder->SetCroppedImageTopLeftH(iFrame->CroppedImageTopLeftH());
	holder->SetBufferSize(iFrame->GetDataSize());

	return CommitInjection(holder);
}

CInuError CInjectionStreamImp::GetFrame(std::shared_ptr<CImageFrame> iFrame, std::shared_ptr<CImageFrame>& oFrame)
{
	shared_ptr<vector<unsigned char>> dataBuff(new vector<unsigned char>());
	if (iFrame != nullptr)
	{
		//		mImagePoolFrameSize = iFrame->Width()*iFrame->Height() * 2/*iFrame->BytesPerPixel()*/;
		mImagePoolFrameSize = iFrame->Width()*iFrame->Height() * iFrame->BytesPerPixel();
		if (!mImagePoolFrameSize)
		{
			RETURN_EXCEPT_SERVICE_ARGS(eGeneralException, " Unexpected null allocator");
		}

		dataBuff.get()->resize(sizeof(mImagePoolFrameSize));
		std::vector<InuDev::byte>& buffer = *dataBuff.get();
        COPY_TO_PLACE(mImagePoolFrameSize, &buffer[0]);
	}

	CInuError ret = InvokeServer(GetServiceType(), CIpcMessage::eGetFrame, LONG_TIMEOUT, dataBuff);
	if (ret == eOK)
	{
		CSerializationParams params(mMemoryMappedArea);

		CImageFrameImp* temp = new CImageFrameImp;
		temp->Deserialize(*dataBuff, params);
		oFrame = std::shared_ptr<CImageFrame>(temp, CBaseFrameImp::CBaseFramedeleter(shared_from_this()));
		if (!oFrame->Valid)
		{
			ret = eInvalidFrame;
		}
	}


	return ret;
}

CInuError  CInjectionStreamImp::InitMemoryPool(unsigned int iBufferSize)
{
	mImagePoolFrameSize = iBufferSize;
	if (!mImagePoolFrameSize)
	{
		RETURN_EXCEPT_SERVICE_ARGS(eGeneralException, " Unexpected null allocator");
	}

	shared_ptr<vector<unsigned char>> dataBuff(new vector<unsigned char>());
	dataBuff.get()->resize(sizeof(mImagePoolFrameSize));
	std::vector<InuDev::byte>& buffer = *dataBuff.get();
    COPY_TO_PLACE(mImagePoolFrameSize, &buffer[0]);

	return InvokeServer(GetServiceType(), CIpcMessage::eCreateMemoryPool, LONG_TIMEOUT, dataBuff);
}

CInuError CInjectionStreamImp::AllocateFrame(std::shared_ptr<CImageFrame>& oFrame, unsigned int iBufferSize/* = DEFAULT_BUFF_SIZE*/)
{
	std::shared_ptr<CImageFrameImp> prototype = std::make_shared<CImageFrameImp>((InuDev::byte*)nullptr,
        DEF_WIDTH, iBufferSize / DEF_WIDTH, DEF_WIDTH, iBufferSize / DEF_WIDTH, 0, 0, eSegmentationImage, false);

	return AllocateFrame(oFrame, prototype);
}

CInuError CInjectionStreamImp::AllocateFrame(std::shared_ptr<CImageFrame>& oFrame, std::shared_ptr<CImageFrame> iFrame)
{
	std::shared_ptr<CImageFrame> allocatedBuffer;
	{
		std::unique_lock<mutex> lock(mutexWrite);

		CInuError ret = GetFrame(iFrame, allocatedBuffer);
		if (ret != eOK)
		{
			return ret;
		}
		if (allocatedBuffer == nullptr)
		{
			RETURN_EXCEPT_STREAMS(eBufferAllocationException);
		}
	}
	oFrame = dynamic_pointer_cast<CImageFrameImp>(allocatedBuffer);

	return eStatusOK;
}

CInuError CInjectionStreamImp::InjectAllocatedFrame(std::shared_ptr<CImageFrame> iFrame)
{
	if (iFrame == nullptr)
	{
		RETURN_EXCEPT_STREAMS(eGeneralException);
	}

	std::shared_ptr<CImageFrameImp> frame = dynamic_pointer_cast<CImageFrameImp>(iFrame);
	if (frame == nullptr)
	{
		RETURN_EXCEPT_STREAMS(eGeneralException);
	}
	return CommitInjection(frame);
}

CInuError CInjectionStreamImp::CommitInjection(std::shared_ptr<CImageFrameImp> iFrame)
{
	if (iFrame == nullptr)
	{
		RETURN_EXCEPT_STREAMS(eGeneralException);
	}

	iFrame->Valid = true;
	//set members serialize the object
	std::shared_ptr<vector<unsigned char>>  data(new vector<unsigned char>());

	//Serialization depends on the IPC type.
	iFrame->Serialize(*data, SerializationType(), CIpcMessage::CURRENT_VERSION_NUMBER);
	// send(InvokeServer)
	CInuError ret =  InvokeServer(GetServiceType(), CIpcMessage::eInjectData, LONG_TIMEOUT, data);
	if (ret == eOK)
	{
		uint64_t timestamp(0);
		uint64_t frameIndex(0);
		uint32_t chunkIndex(0);
		DeserializeMetadata(*data, timestamp, frameIndex, chunkIndex);
		iFrame->Timestamp = timestamp;
		iFrame->FrameIndex = uint32_t(frameIndex);
		iFrame->ChunkIndex = chunkIndex;

		//cout << "CInjectionStreamImp::CommitInjection " << iFrame->FrameIndex << endl;
	}

	return ret;
}


void CInjectionStreamImp::SerializeMetadata(
	std::vector<InuDev::byte>& oBuffer,
	uint64_t iTimestamp,
	uint64_t iDataIndex,
	uint32_t iChunkNum,
	uint32_t iVersionNumber
)
{
	const uint32_t headerSize = sizeof(iTimestamp) + sizeof(iDataIndex) + sizeof(iChunkNum);
	oBuffer.resize(oBuffer.size() + headerSize);
	char* place = COPY_TO_PLACE(iTimestamp, &oBuffer[0]);
	place = COPY_TO_PLACE(iDataIndex, place);
	place = COPY_TO_PLACE(iChunkNum, place);
}

bool CInjectionStreamImp::DeserializeMetadata(
	const std::vector<InuDev::byte>& iBuffer,
	uint64_t& oTimestamp,
	uint64_t& oDataIndex,
	uint32_t& oChunkNum
)
{
	bool result = true;
	size_t pos = 0;
	result = result && CopyFromBuffer(iBuffer, pos, sizeof(oTimestamp), &oTimestamp);
	result = result && CopyFromBuffer(iBuffer, pos, sizeof(oDataIndex), &oDataIndex);
	result = result && CopyFromBuffer(iBuffer, pos, sizeof(oChunkNum), &oChunkNum);

	return result;
}

CInuError CInjectionStreamImp::GetFrame(std::shared_ptr<const CBaseFrame>& oFrame, unsigned int iTimeout/* = CBaseStream::FPS_BASED_TIMEOUT*/) 
{
	return eNotSupportedByCurrentModel;
}

CInuError CInjectionStreamImp::Register(CBaseStream::CallbackFunction iCallback, unsigned int iTimeout /*= CBaseStream::FPS_BASED_TIMEOUT*/)
{
	return eNotSupportedByCurrentModel;
}
