#include "IpcMessage.h"
#include "OSUtilities.h"
#include "IAFExceptions.h"
#include "SerializableImpl.h"

#include <cassert>
#include <algorithm>

using namespace InuDev;
using namespace std;

//////////////////////////////////////////////////////////////////////
//            CLASS IMPLEMENTATION                                  //
//////////////////////////////////////////////////////////////////////

const uint32_t  CIpcMessage::CURRENT_VERSION_NUMBER = 55; // Version 4.36.0000+
const uint32_t  CIpcMessage::VERSION_WITH_MESSAGE_SIZE = 14; // Version 2.08.00+

//Keep the PID statically, no need to check it all the time.
const uint32_t CIpcMessage::PID = InuCommon::COsUtilities::ProcessID();

#if (defined(_MSC_VER) && (_MSC_VER <1900)) //Visual studio version before MSVC++ 14.0
#else

std::map<CIpcMessage::EServiceType, std::string> CIpcMessage::sServiceTypeString = {
    { CIpcMessage::eDepth , "eDepth" },
    { CIpcMessage::eVideo , "eVideo" },
    { CIpcMessage::eController , "eController" },
    { CIpcMessage::eSensor , "eSensor" },
    { CIpcMessage::eImage , "eWebCam" },
    { CIpcMessage::eInuSensor , "eInuSensor" },
    { CIpcMessage::eVideoPlyRecorder , "eVideoPlyRecorder" },
    { CIpcMessage::eUserDefined , "eUserDefined" },
    { CIpcMessage::eFeaturesTracking , "eFeaturesTracking" },
    { CIpcMessage::eSensorControl , "eSensorControl" },
    { CIpcMessage::eSlam , "eSlam" },
    { CIpcMessage::eImu , "eImu" },
    { CIpcMessage::eCnn , "eCnn"},
    { CIpcMessage::ePointCloud , "ePointCloud" },
    { CIpcMessage::eInjection , "eInjection" },
    { CIpcMessage::eCnnApp , "eCnnApp" },
    { CIpcMessage::eCnnAppInjection , "eCnnAppInjection" },
    { CIpcMessage::eHistogram , "eHistogram" },
    { CIpcMessage::eTemperatures , "eTemperatures" },
    { CIpcMessage::eNoSink , "eNoSink" },
};

std::map<CIpcMessage::EOperationType, std::string> CIpcMessage::sOperationTypeString = {
    { CIpcMessage::eInit , "eInit" },
    { CIpcMessage::eFinalize , "eFinalize" },
    { CIpcMessage::eStart , "eStart" },
    { CIpcMessage::eStop , "eStop" },
    { CIpcMessage::ePumpStream , "ePumpStream" },
    { CIpcMessage::eRecord , "eRecord" },
    { CIpcMessage::eCleanUpProcess , "eCleanUpProcess" },
    { CIpcMessage::eSnapshot , "eSnapshot" },
    { CIpcMessage::eStartStreaming , "eStartStreaming" },
    { CIpcMessage::eStopStreaming , "eStopStreaming" },
    { CIpcMessage::ePumpEvent , "ePumpEvent" },
    { CIpcMessage::eDisconnectUSB, "eDisconnectUSB" },
    { CIpcMessage::eKeepAlive, "eKeepAlive" },

    //Controller operations
    { CIpcMessage::eSetRegister , "eSetRegister" },
    { CIpcMessage::eSetPhaseRegister , "eSetPhaseRegister" },
    { CIpcMessage::eSetPhaseSensorRegister , "eSetPhaseSensorRegister" },
    { CIpcMessage::eGetRegister , "eGetRegister" },
    { CIpcMessage::eSetSensorRegister , "eSetSensorRegister" },
    { CIpcMessage::eGetSensorRegister , "eGetSensorRegister" },
    { CIpcMessage::eSetI2CSensorRegister , "eSetI2CSensorRegister" },
    { CIpcMessage::eGetI2CSensorRegister , "eGetI2CSensorRegister" },
    { CIpcMessage::eGetTargetVersion , "eGetTargetVersion" },
    { CIpcMessage::eGetServicesVersion , "eGetServicesVersion" },
    { CIpcMessage::eLoadFromFile , "eLoadFromFile" },
    { CIpcMessage::eReloadConfiguration , "eReloadConfiguration" },
    { CIpcMessage::eLoadConfigIreg , "eLoadConfigIreg" },
    { CIpcMessage::eFWStatistics , "eFWStatistics" },
    { CIpcMessage::eODPCalibrationMode , "eODPCalibrationMode" },
    { CIpcMessage::eSetProjectorLevel , "eSetProjectorLevel" },
    { CIpcMessage::eSetAlternateProjectorMode , "eSetAlternateProjectorMode" },
    { CIpcMessage::eGetAlternateProjectorMode , "eGetAlternateProjectorMode" },

    //Depth operations
    { CIpcMessage::eGetDepthDisplayParams , "eGetDepthDisplayParams" },
    { CIpcMessage::eSetPointCloudFPS , "eSetPointCloudFPS" },
    { CIpcMessage::eGetProjectorLevel , "eGetProjectorLevel" },
    { CIpcMessage::eGetSensorTemperature , "eGetSensorTemperature" },
    { CIpcMessage::eSetDisparityParams , "eSetDisparityParams" },
    { CIpcMessage::eGetDisparityParams , "eGetDisparityParams" },
    { CIpcMessage::eSetTemporalFilterParams , "eSetTemporalFilterParams" },
    { CIpcMessage::eGetTemporalFilterParams , "eGetTemporalFilterParams" },
    { CIpcMessage::eSetOutlierRemoveParams , "eSetOutlierRemoveParams" },
    { CIpcMessage::eGetOutlierRemoveParams , "eGetOutlierRemoveParams" },
    { CIpcMessage::eSetHoleFillFilterParams , "eSetHoleFillFilterParams" },
    { CIpcMessage::eGetHoleFillFilterParams , "eGetHoleFillFilterParams" },
    { CIpcMessage::eSetStaticTemporalFilterParams , "eSetStaticTemporalFilterParams" },
    { CIpcMessage::eGetStaticTemporalFilterParams , "eGetStaticTemporalFilterParams" },
    { CIpcMessage::eSetBlobFilterParams, "eSetBlobFilterParams" },
    { CIpcMessage::eGetBlobFilterParams, "eGetBlobFilterParams" },
    { CIpcMessage::eGetDepthDefaultPostProcessingMode , "eGetDepthDefaultPostProcessingMode" },
    { CIpcMessage::eGetPostProcessingDepthMode, "eGetPostProcessingDepthMode" },
    { CIpcMessage::eGetPostProcessingDepthModeExt, "eGetPostProcessingDepthModeExt" },
    { CIpcMessage::eGetRegisteredChannelID, "eGetRegisteredChannelID" },
    { CIpcMessage::eGetColoredChannelID, "eGetColoredChannelID" },

    // Injection
    { CIpcMessage::eWrite , "eWrite" },
    { CIpcMessage::eSetInjectResolution, "eSetInjectResolution"},
    { CIpcMessage::eInjectData, "eInjectData"},
    { CIpcMessage::eGetFrame, "eGetFrame"},
    { CIpcMessage::eCreateMemoryPool, "eCreateMemoryPool"},

    // Sensor
    { CIpcMessage::eSensorControlGetParams , "eSensorControlGetParams" },
    { CIpcMessage::eSensorControlSetParames , "eSensorControlSetParames" },
    { CIpcMessage::eGetOpticalData , "eGetOpticalData" },
    { CIpcMessage::eReset , "eReset" },
    { CIpcMessage::eSensorStartFDK , "eSensorStartFDK" },
    { CIpcMessage::eSensorStopFDK , "eSensorStopFDK" },
    { CIpcMessage::eSensorControlFDK , "eSensorControlFDK" },
    { CIpcMessage::eSensorSetChannelDimensionsWithRatio , "eSensorSetChannelDimensionsWithRatio" },
    { CIpcMessage::eGetDeviceTime , "eGetDeviceTime" },
    { CIpcMessage::eSensorControlGetParamsMap , "eSensorControlGetParamsMap" },
    { CIpcMessage::eSensorSetChannelCropping , "eSensorSetChannelCropping" },
    { CIpcMessage::eStreamSetCroppingROI , "eStreamSetCroppingROI" },
    { CIpcMessage::eSetSensorHistogramsROI, "eSetSensorHistogramsROI"},
    { CIpcMessage::eConfigurePWM,"eConfigurePWM"},
    { CIpcMessage::eStartPWM,"eStartPWM"},
    { CIpcMessage::eStopPWM,"eStopPWM"},
    { CIpcMessage::eGetAutoExposureParams,"eGetAutoExposureParams"},
    { CIpcMessage::eSetAutoExposureParams,"eSetAutoExposureParams"},
    { CIpcMessage::eChangeActiveCalibration, "eChangeActiveCalibration"},
    { CIpcMessage::eImuCalibrate, "eImuCalibrate"},
    { CIpcMessage::eReadEeprom, "eReadEeprom"},
    { CIpcMessage::eSetVisionProcParams, "eSetVisionProcParams"},
    { CIpcMessage::eWriteEeprom, "eWriteEeprom"},
    { CIpcMessage::eStartNode, "eStartNode"},
    { CIpcMessage::eStopNode, "eStopNode"},
    { CIpcMessage::eBindNodes, "eBindNodes"},
    { CIpcMessage::eStartMipi, "eStartMipi"},
    { CIpcMessage::eStopMipi, "eStopMipi"},
    { CIpcMessage::eGetCalibrationDirName, "eGetCalibrationDirName"},
    { CIpcMessage::eStartComplex, "eStartComplex"},

    //Face Recognition
    { CIpcMessage::eEnrollFace , "eEnrollFace" },
    { CIpcMessage::eDeleteFace , "eDeleteFace" },
    { CIpcMessage::eGetListOfFaces , "eGetListOfFaces" },

    //InuSensor messages
    { CIpcMessage::eUSBConnect , "eUSBConnect" },
    { CIpcMessage::eUSBDisconnect , "eUSBDisconnect" },

    //WebCam
    { CIpcMessage::eLoadIspConfig, "eLoadIspConfig" },
    { CIpcMessage::eSetIspColorTemperature, "eSetIspColorTemperature" },
    { CIpcMessage::eGetIspColorTemperature, "eGetIspColorTemperature" },

    //Imu
    { CIpcMessage::eImuGetTemperature, "eImuGetTemperature" },
    { CIpcMessage::eImuGetImuParams, "eImuGetImuParams" },
    { CIpcMessage::eImuSetImuParams, "eImuSetImuParams" },
    { CIpcMessage::eImuSetOnTheFlyWindow, "eImuSetOnTheFlyWindow" },

    //CNNs
   { CIpcMessage::eLoadNetwork , "eLoadNetwork" },
   { CIpcMessage::eStartNetwork , "eStartNetwork" },
   { CIpcMessage::eStopNetwork , "eStopNetwork" },
   { CIpcMessage::eWriteData , "eWriteData" },
   { CIpcMessage::eReleaseNetworks , "eReleaseNetworks" },
   { CIpcMessage::eGetSegmentationLabels, "eGetSegmentationLabels" },
   { CIpcMessage::eGetImageChannel,"eGetImageChannel" },

   //User Define
   { CIpcMessage::eControl,"eControl" },

   //PointCloud
   { CIpcMessage::eSetDecimationFactor,"eSetDecimationFactor" },
   { CIpcMessage::eGetDecimationFactor,"eGetDecimationFactor" },

    //Slam
    { CIpcMessage::eGetTransformationsParams,   "eGetTransformationsParams" },
    { CIpcMessage::eSetSlamPose, "eSetSlamPose" },
    { CIpcMessage::eSaveSlamMap, "eSaveSlamMap" },
    { CIpcMessage::eLoadSlamMap, "eLoadSlamMap" }
};

#endif

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
//                                                  CIpcMessage::ChannelIDStruct Implementation

CIpcMessage::ChannelIDStruct::ChannelIDStruct()
{
}

CIpcMessage::ChannelIDStruct::ChannelIDStruct(uint32_t iFWchannelID)
    : FWchannelID(std::to_string(iFWchannelID))
{
}

CIpcMessage::ChannelIDStruct::ChannelIDStruct(
    const std::string& iFWchannelID,
    const std::string& iFWstreamID/* = std::string("0")*/,
    uint32_t iOutputType/* = 0*/,
    const std::string& iGraphName/* = std::string("")*/
)
    : FWstreamID(iFWstreamID)
    , FWchannelID(iFWchannelID)
    , OutputType(iOutputType)
    , GraphName(iGraphName)
{
}

CIpcMessage::ChannelIDStruct::operator std::string()  const
{
    return FWchannelID + GraphName;
}

bool CIpcMessage::ChannelIDStruct::operator==(const ChannelIDStruct& input) const
{
    bool res = FWstreamID == input.FWstreamID &&
        FWchannelID == input.FWchannelID &&
        GraphName == input.GraphName &&
        OutputType == input.OutputType;
    return  res;
}

bool CIpcMessage::ChannelIDStruct::operator < (const ChannelIDStruct& input) const
{
    if (FWchannelID + GraphName == input.FWchannelID + input.GraphName)
    {
        return OutputType < input.OutputType;
    }
    return FWchannelID + GraphName < input.FWchannelID + input.GraphName;
}

bool CIpcMessage::ChannelIDStruct::IsStreamerID() const
{
    return !FWchannelID.empty() && !std::all_of(FWchannelID.begin(), FWchannelID.end(), ::isdigit);
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
//                                                  CIpcMessage Implementation

CIpcMessage::CIpcMessage(CIpcMessage::EServiceType iService, CIpcMessage::EOperationType iOperation, void* iEvent, uint64_t iInuSensorID,
    StreamIDType iStreamID, ChannelIDType iChannelID, bool iRemoteClient) :
    mStreamID(iStreamID),
    mService(iService), mOperation(iOperation), mEvent(iEvent),
    mClientData(new std::vector<unsigned char>()),
    mMessageReturned(false),
    mVersionNumber(CURRENT_VERSION_NUMBER),
    mChannelID(iChannelID),
    mErrorCode(eOK),
    mThreadID(InuCommon::COsUtilities::ThreadID()),
    mClientID(PID, iInuSensorID),
    mServiceChannelID(),
    mRemoteClient(iRemoteClient)
{
    // 8 for deprecated 
    assert(eNumberOfServices == sServiceTypeString.size()  + 16 );
}


InuDev::CIpcMessage::CIpcMessage(uint64_t iInuSensorID, StreamIDType iStreamID, bool iRemoteClient) :
    mStreamID(iStreamID),
    mEvent(NULL),
    mClientData(new std::vector<unsigned char>()),
    mMessageReturned(false),
    mVersionNumber(CURRENT_VERSION_NUMBER),
    mChannelID(),
    mErrorCode(eOK),
    mThreadID(InuCommon::COsUtilities::ThreadID()),
    mClientID(PID, iInuSensorID),
    mServiceChannelID(),
    mRemoteClient(iRemoteClient),
    mService(CIpcMessage::eNoSink)
{
    // 8 for deprecated 
    assert(eNumberOfServices == sServiceTypeString.size() + 16);
}

void CIpcMessage::Serialize(std::vector<unsigned char>& oBuffer) const
{
    int32_t service = mService;
    int32_t operation = mOperation;
    const size_t headerSize = sizeof(mVersionNumber) + sizeof(mClientID) + sizeof(mThreadID) + sizeof(mStreamID) + sizeof(service) + sizeof(operation) + sizeof(mErrorCode);
    std::string errormessage = (mErrorCode.GetAdditionalInfo());
    const int32_t errorMessageSize = (int)(errormessage).size();

    oBuffer.resize(headerSize + errorMessageSize + mServicesData.size() + (*mClientData).size() + mChannelID.FWchannelID.size() + mChannelID.FWstreamID.size() + 5 * sizeof(uint32_t) + sizeof(SinkIDType) + sizeof(ChannelIDStruct));


    char* place = COPY_TO_PLACE(mVersionNumber, &oBuffer[0]);

    // The second integer is the size of the message.
    uint32_t messageSize = uint32_t(oBuffer.size());
    place = COPY_TO_PLACE(messageSize, place);

    place = COPY_TO_PLACE(mClientID, place);
    place = COPY_TO_PLACE(mThreadID, place);
    place = COPY_TO_PLACE(mStreamID, place);
    place = COPY_TO_PLACE(service, place);
    place = COPY_TO_PLACE(operation, place);

    int32_t actualErrorCode = (int32_t)mErrorCode;
    place = COPY_TO_PLACE(actualErrorCode, place);
    place = COPY_TO_PLACE(errorMessageSize, place);
    if (errorMessageSize > 0) {
        const char* errorPointer = errormessage.c_str();
        InuCommon::COsUtilities::memcpy(place, errormessage.size(), errorPointer, errormessage.size());
        place += errormessage.size();
    }

    int32_t sizeofServicesData = int32_t(mServicesData.size());
    int32_t sizeofClientData = int32_t((*mClientData).size());

    place = COPY_TO_PLACE(sizeofServicesData, place);
    place = COPY_TO_PLACE(sizeofClientData, place);

    if (mServicesData.size() > 0) {
        InuCommon::COsUtilities::memcpy(place, mServicesData.size(), (char*)&mServicesData[0], mServicesData.size());
        place += mServicesData.size();
    }
    if ((*mClientData).size() > 0) {
        InuCommon::COsUtilities::memcpy(place, (*mClientData).size(), (char*)&(*mClientData)[0], (*mClientData).size());
        place += (*mClientData).size();
    }

    place = COPY_TO_PLACE(mChannelID.OutputType, place);

    {
        int32_t stringChannelIdSize = int32_t(mChannelID.FWchannelID.size());
        place = COPY_TO_PLACE(stringChannelIdSize, place);

        if (stringChannelIdSize > 0)
        {
            const char* stringChannelIdPointer = mChannelID.FWchannelID.c_str();
            InuCommon::COsUtilities::memcpy(place, stringChannelIdSize, stringChannelIdPointer, stringChannelIdSize);
            place += stringChannelIdSize;
        }

    }

    if (mVersionNumber >= 22)
    {
        int32_t stringStreamIdSize = int32_t(mChannelID.FWstreamID.size());
        place = COPY_TO_PLACE(stringStreamIdSize, place);

        if (stringStreamIdSize > 0)
        {
            const char* stringSreamIdPointer = mChannelID.FWstreamID.c_str();
            InuCommon::COsUtilities::memcpy(place, stringStreamIdSize, stringSreamIdPointer, stringStreamIdSize);
            place += stringStreamIdSize;
        }
    }

    if (mVersionNumber >= 38)
    {
        const int32_t stringGraphNameSize = int32_t(mChannelID.GraphName.size());
        place = COPY_TO_PLACE(stringGraphNameSize, place);

        if (stringGraphNameSize > 0)
        {
            const char* stringGraphNamePointer = mChannelID.GraphName.c_str();
            InuCommon::COsUtilities::memcpy(place, stringGraphNameSize, stringGraphNamePointer, stringGraphNameSize);
            place += stringGraphNameSize;
        }
    }
}

size_t  CIpcMessage::Deserialize(const std::vector<unsigned char>& iBuffer)
{
    size_t pos = 0;

    try
    {
        int32_t sizeofServicesData(0), sizeofClientData(0);

        int32_t service = mService;
        int32_t operation = mOperation;

        bool result = true;

        result = result && CopyFromBuffer(iBuffer, pos, sizeof(mVersionNumber), &mVersionNumber);
        uint32_t messageSize(0);

        // The second integer is the size of the message.
        result = result && CopyFromBuffer(iBuffer, pos, sizeof(messageSize), &messageSize);

        result = result && CopyFromBuffer(iBuffer, pos, sizeof(mClientID), &mClientID);
        result = result && CopyFromBuffer(iBuffer, pos, sizeof(mThreadID), &mThreadID);
        result = result && CopyFromBuffer(iBuffer, pos, sizeof(mStreamID), &mStreamID);
        result = result && CopyFromBuffer(iBuffer, pos, sizeof(service), &service);
        mService = (decltype(mService))service;

        result = result && CopyFromBuffer(iBuffer, pos, sizeof(operation), &operation);
        mOperation = (decltype(mOperation))operation;

        int32_t actualErrorCode = (int32_t)mErrorCode;
        result = result && CopyFromBuffer(iBuffer, pos, sizeof(actualErrorCode), &actualErrorCode);
        int32_t errorMessageSize;
        result = result && CopyFromBuffer(iBuffer, pos, sizeof(errorMessageSize), &errorMessageSize);
        if (result && errorMessageSize > 0 && (iBuffer.size() - pos > (unsigned int)errorMessageSize))
        {
            mErrorCode = CInuError(EErrorCode(actualErrorCode), std::string(&iBuffer[pos], &iBuffer[pos + errorMessageSize]));
            pos += errorMessageSize;
        }
        else
        {
            mErrorCode = CInuError(EErrorCode(actualErrorCode));
        }

        result = result && CopyFromBuffer(iBuffer, pos, sizeof(sizeofServicesData), &sizeofServicesData);
        result = result && CopyFromBuffer(iBuffer, pos, sizeof(sizeofClientData), &sizeofClientData);

        if (result && sizeofServicesData > 0 && (iBuffer.size() - pos - 1 > (unsigned int)sizeofServicesData))
        {
            mServicesData.resize(sizeofServicesData);

            InuCommon::COsUtilities::memcpy((char*)&mServicesData[0], sizeofServicesData, &iBuffer[pos], sizeofServicesData);
            pos += sizeofServicesData;
        }

        if (!mClientData)
        {
            mClientData.reset(new std::vector<unsigned char>());
        }

        if (result && sizeofClientData > 0 && (iBuffer.size() - pos + 1 > (unsigned int)sizeofClientData))
        {
            (*mClientData).resize(sizeofClientData);
            InuCommon::COsUtilities::memcpy((char*)&(*mClientData)[0], sizeofClientData, &iBuffer[pos], sizeofClientData);
            pos += sizeofClientData;
        }

        result = result && CopyFromBuffer(iBuffer, pos, sizeof(mChannelID.OutputType), &mChannelID.OutputType);

        {
            uint32_t sizeofStringChannelID = 0;
            result = result && CopyFromBuffer(iBuffer, pos, sizeof(sizeofStringChannelID), &sizeofStringChannelID);
            if (result && sizeofStringChannelID > 0 && (iBuffer.size() - pos + 1 > sizeofStringChannelID))
            {
                mChannelID.FWchannelID = std::string((char*)(&iBuffer[pos]), sizeofStringChannelID);
            }
            pos += sizeofStringChannelID;
        }
       
        {
            uint32_t sizeofStringStreamID = 0;
            result = result && CopyFromBuffer(iBuffer, pos, sizeof(sizeofStringStreamID), &sizeofStringStreamID);
            if (result && sizeofStringStreamID > 0 && (iBuffer.size() - pos + 1 > sizeofStringStreamID))
            {
                mChannelID.FWstreamID = std::string((char*)(&iBuffer[pos]), sizeofStringStreamID);
            }
            pos += sizeofStringStreamID;
        }
/*
        uint32_t sizeofStringStreamID = 0;
        result = result && CopyFromBuffer(iBuffer, pos, sizeof(sizeofStringStreamID), &sizeofStringStreamID);
        if (result && sizeofStringStreamID > 0 && (iBuffer.size() - pos + 1 > sizeofStringStreamID))
        {
            uint32_t sizeofStringStreamID = 0;
            result = result && CopyFromBuffer(iBuffer, pos, sizeof(sizeofStringStreamID), &sizeofStringStreamID);
            if (result && sizeofStringStreamID > 0 && (iBuffer.size() - pos + 1 > sizeofStringStreamID))
            {
                mChannelID.FWstreamID = std::string((char*)(&iBuffer[pos]), sizeofStringStreamID);
            }
            pos += sizeofStringStreamID;
            uint32_t sizeofGraphName = 0;
            result = result && CopyFromBuffer(iBuffer, pos, sizeof(sizeofGraphName), &sizeofGraphName);
            if (result && sizeofGraphName > 0 && (iBuffer.size() - pos + 1 > sizeofGraphName))
            {
                mChannelID.GraphName = std::string((char*)(&iBuffer[pos]), sizeofGraphName);
            }
            pos += sizeofGraphName;
        }
*/
        if (mVersionNumber >= 38)
        {
            uint32_t sizeofGraphName = 0;
            result = result && CopyFromBuffer(iBuffer, pos, sizeof(sizeofGraphName), &sizeofGraphName);
            if (result && sizeofGraphName > 0 && (iBuffer.size() - pos + 1 > sizeofGraphName))
            {
                mChannelID.GraphName = std::string((char*)(&iBuffer[pos]), sizeofGraphName);
            }
            pos += sizeofGraphName;
        }
    }
    catch (...)
    {
#ifdef IAFSERVICES_EXPORTS
        THROW_EXCEPT_SERVICE(eSerializationException);
#else
        THROW_EXCEPT_STREAMS(eSerializationException);
#endif
        return 0;
    }

    return pos;
}

void CIpcMessage::GetClientData(const std::shared_ptr<CIpcMessage>& otherMessage)
{
    this->mClientData = otherMessage->mClientData;
    this->mErrorCode = otherMessage->mErrorCode;
}
