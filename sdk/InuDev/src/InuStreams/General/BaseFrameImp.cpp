#include "General/BaseFrameImp.h"
#include "General/BaseStreamImp.h"

#include "SerializableImpl.h"

#ifdef max
#undef max
#endif

#include <limits>

using namespace InuDev;

CBaseFrameImp::CBaseFrameImp() :
    mVersionNumber(CIpcMessage::CURRENT_VERSION_NUMBER),
    mFrameIndexForRecording(std::numeric_limits<uint64_t>::max())
{
}

void CBaseFrameImp::Serialize(std::vector<InuDev::byte>& oBuffer, const CBaseFrame& iBaseObject, uint32_t iVersionNumber) const
{
    uint32_t size = sizeof(mVersionNumber) + sizeof(iBaseObject.Timestamp) + sizeof(iBaseObject.FrameIndex) +
                    sizeof(iBaseObject.Score) + sizeof(iBaseObject.Valid);
    size += sizeof(iBaseObject.WasRecorded) + sizeof(iBaseObject.ServiceTimestamp) + sizeof(iBaseObject.StreamTimestamp);
    size += sizeof(iBaseObject.CalibrationTemperature);
	size += sizeof(iBaseObject.mProjectorLevel) + sizeof(iBaseObject.mProjectorType);

    if (iVersionNumber < 43)
    {
        // deprecated ActiveProjector
        size += sizeof(uint32_t);
    }

    size += sizeof(iBaseObject.ChunkIndex);

    oBuffer.resize(size);

    char* place = COPY_TO_PLACE(iVersionNumber, &oBuffer[0]);
    place = COPY_TO_PLACE(iBaseObject.Timestamp, place);
    place = COPY_TO_PLACE(iBaseObject.FrameIndex, place);
    place = COPY_TO_PLACE(iBaseObject.Score, place);
    place = COPY_TO_PLACE(iBaseObject.Valid, place);

    place = COPY_TO_PLACE(iBaseObject.WasRecorded, place);
    place = COPY_TO_PLACE(iBaseObject.ServiceTimestamp, place);
    place = COPY_TO_PLACE(iBaseObject.StreamTimestamp, place);

    place = COPY_TO_PLACE(iBaseObject.CalibrationTemperature, place);
    if (iVersionNumber < 43)
    {
        // Dummy value (deprecated)
        uint32_t deprecatedProjector = 0;
        place = COPY_TO_PLACE(deprecatedProjector, place);
    }

    place = COPY_TO_PLACE(iBaseObject.mProjectorLevel, place);
	place = COPY_TO_PLACE(iBaseObject.mProjectorType, place);

    place = COPY_TO_PLACE(iBaseObject.ChunkIndex, place);
}

size_t  CBaseFrameImp::Deserialize(const std::vector<unsigned char>& iBuffer, CBaseFrame& iBaseObject)
{
    size_t pos = 0;

    bool result = true;

    result = result && CopyFromBuffer(iBuffer, pos, sizeof(mVersionNumber), &mVersionNumber);
    result = result && CopyFromBuffer(iBuffer, pos, sizeof(iBaseObject.Timestamp), &iBaseObject.Timestamp);
    result = result && CopyFromBuffer(iBuffer, pos, sizeof(iBaseObject.FrameIndex), &iBaseObject.FrameIndex);

    result = result && CopyFromBuffer(iBuffer, pos, sizeof(iBaseObject.Score), &iBaseObject.Score);
    result = result && CopyFromBuffer(iBuffer, pos, sizeof(iBaseObject.Valid), &iBaseObject.Valid);

    result = result && CopyFromBuffer(iBuffer, pos, sizeof(iBaseObject.WasRecorded), &(iBaseObject.WasRecorded));
    result = result && CopyFromBuffer(iBuffer, pos, sizeof(iBaseObject.ServiceTimestamp), &(iBaseObject.ServiceTimestamp));
    result = result && CopyFromBuffer(iBuffer, pos, sizeof(iBaseObject.StreamTimestamp), &(iBaseObject.StreamTimestamp));
    iBaseObject.StreamTimestamp = InuCommon::COsUtilities::GetTimeHighRes();

    result = result && CopyFromBuffer(iBuffer, pos, sizeof(iBaseObject.CalibrationTemperature), &(iBaseObject.CalibrationTemperature));

    if (mVersionNumber < 43)
    {
        uint32_t deprecatedProjector = 0;
        result = result && CopyFromBuffer(iBuffer, pos, sizeof(deprecatedProjector), &deprecatedProjector);
    }

	result = result && CopyFromBuffer(iBuffer, pos, sizeof(iBaseObject.mProjectorLevel), &(iBaseObject.mProjectorLevel));
    result = result && CopyFromBuffer(iBuffer, pos, sizeof(iBaseObject.mProjectorType), &(iBaseObject.mProjectorType));

    result = result && CopyFromBuffer(iBuffer, pos, sizeof(iBaseObject.ChunkIndex), &iBaseObject.ChunkIndex);

    if (result == false)
    {
        GetFrame().Valid = false;
        pos = 0;
    }

    return pos;
}

CBaseFrameImp::CBaseFramedeleter::CBaseFramedeleter(std::shared_ptr<CBaseStreamImp> iParentStream) : mParentStream(iParentStream)
{
    mStreamStartCounter = iParentStream->GetStartCounter();
}

void CBaseFrameImp::CBaseFramedeleter::operator()(const CBaseFrame *p)
{
    if (std::shared_ptr<CBaseStreamImp> stream = mParentStream.lock())
    {
        if ( (stream->GetState() == eStarted) && (mStreamStartCounter == stream->GetStartCounter()) )
        {
            if (const CBaseFrameImp* frame = dynamic_cast<const CBaseFrameImp*>(p))
            {
                const_cast<CBaseFrameImp*>(frame)->ReleaseBuffer(stream->GetMemoryMappedName());
            }
        }
    }
    delete p;
}

bool CBaseFrameImp::GetProjectorParams(uint32_t iProjMode, EProjectorLevel& oLevel, EProjectors& oType)
{
	switch (iProjMode)
	{
	case 1://FWDefs::EProjMode::eProgPatternLow - INU_DEVICE_POJECTOR_PATTERN_LOW_E:
		oLevel = eLow;
		oType = ePatterns;
		break;
	case 2://FWDefs::EProjMode::eProgPatternHigh - INU_DEVICE_POJECTOR_PATTERN_HIGH_E:
		oLevel = eHigh;
		oType = ePatterns;
		break;
	case 3://FWDefs::EProjMode::eProgFloodLow - INU_DEVICE_POJECTOR_FLOOD_LOW_E:
		oLevel = eLow;
		oType = eFlood;
		break;
	case 4://FWDefs::EProjMode::eProgFloodHigh -INU_DEVICE_POJECTOR_FLOOD_HIGH_E:
		oLevel = eHigh;
		oType = eFlood;
		break;
	case 0://INU_DEVICE_POJECTOR_DISABLE_E:
		oLevel = eOff;
		oType = ePatterns;
	default:
		return false;
	}
	return true;
}


