#include "IAFExceptions.h"
#include "Logger.h"

#include <sstream>
#include <cstdio>
#include <stdarg.h>
#include "Locks.h"

using namespace InuDev;
using namespace std;

#ifdef _MSC_VER
#pragma warning(disable: 4996) //ignore _snprintf unsafe warning
#endif

std::string CInuException::sInuServiceLogPrefix = "InuDev-Service";

//////////////////////////////////////////////////////////////////////
//            CLASS CInuException IMPLEMENTATION                       //
//////////////////////////////////////////////////////////////////////

void CInuException::CreateMessageAndLog(
    int iErrorCodeExt,
    const std::string& iInternalErrorString,
    const std::string& iFilename,
    int iLine,
    const std::string& iMessagePrefix,
    const std::string& iAddionalMessageText)
{
    std::ostringstream  tmp;
    tmp << "---- Inu Error: (" << iInternalErrorString << " - 0x" << std::hex << iErrorCodeExt <<  ") was thrown in file: " << iFilename << " at line: " << std::dec << iLine << ". ";
    if (iAddionalMessageText.size() > 0)
        tmp << "Additional Log: \"" << iAddionalMessageText << "\"";
    mMsg = tmp.str();

    InuCommon::CLogger::Write(mMsg,InuCommon::CLogger::eError, iMessagePrefix);
}

static const size_t MAX_LOG_SIZE = 255;

CInuException::CInuException(int EErrorCode,  const string& internalErrorString, const string& filename, int line, const string& iMessagePrefix, const char* logFormatString, ...) :
exception() , mErrorCode(EErrorCode)
{
    char buffer[MAX_LOG_SIZE] = {0};

    va_list argp;
    va_start(argp, logFormatString);
    vsnprintf(buffer,MAX_LOG_SIZE-1,logFormatString,argp);
    va_end(argp);

    CreateMessageAndLog(EErrorCode, internalErrorString, filename, line, iMessagePrefix, buffer);
}

CInuException::CInuException(int EErrorCode,  const string& internalErrorString, const string& filename, int line, const string& iMessagePrefix, const std::string additionalInformation) :
exception() , mErrorCode(EErrorCode)
{
    CreateMessageAndLog(EErrorCode, internalErrorString, filename, line, iMessagePrefix, additionalInformation);
}

static InuCommon::BLock MapCreationLock;

std::shared_ptr<std::map<EErrorCode,std::string>> CInuException::GetErrorMap()
{
    static std::shared_ptr<std::map<EErrorCode,std::string>> errorMapInstance;
    static InuCommon::BLock creationLock;
    if (!errorMapInstance)
    {
        InuCommon::WriteLock wLock(creationLock);
        if (!errorMapInstance)
        {
            std::map<EErrorCode,std::string>* errorMap = new std::map<EErrorCode,std::string>();

            // API Error codes:
            (*errorMap)[eOK] = "Success"; // 0 is ok
            (*errorMap)[eInternalError] =             "InuService internal error";
            (*errorMap)[eInitError] =                  "Fail to initiate service";
            (*errorMap)[eTimeoutError] =               "Request has failed due to time out";
            (*errorMap)[eStateError] =                "Stream is in wrong state";
            (*errorMap)[eUnexpectedParameterValue] =   "Unexpected input value";

            (*errorMap)[eStatusOK] = "Success";

            (*errorMap)[eGeneralException ] = "Internal error";
            (*errorMap)[eSerializationException ] = "Internal error - failed to serialize message";
            (*errorMap)[eEventException ] = "Internal error in handling events";
            (*errorMap)[eSyncObjectException ] = "Internal error in handling synchronization object";
            (*errorMap)[eThreadException ] = "Internal error in handling threads";
            (*errorMap)[eSharedMemoryException ] = "Internal error in handling shared memory";
            (*errorMap)[eBufferAllocationException ] = "Internal error in allocating buffers";
            (*errorMap)[eServiceNotFound ] = "Service was not found, make sure the service was initiated";
            (*errorMap)[eIPCException ] = "Internal error - IPC exception";
            (*errorMap)[eFileOpenError] = "Internal error - IPC exception";
            (*errorMap)[eServiceFailure] = "InuService is not running";
            (*errorMap)[eServiceNotInitaliazed] = "Service should be initialized for requested operation";
            (*errorMap)[eUSBDisconnect] = "USB is disconnected - Make sure you connect the device";
            (*errorMap)[eUSBConnect] = "USB is connected";
            (*errorMap)[eChannelIDInvalid] = "Channel ID is invalid for this stream type";
            (*errorMap)[eNegativeDisparityOffset] = "Disparity to Depth can't be calculated in HW for this specific Sensor";
            (*errorMap)[eNoMatchingFormat] = "Couldn't find matching input/output graph filters";
            (*errorMap)[eUnexpectedInitParameter] = "Tried to call Init() with conflicting parameters";
            (*errorMap)[eWrongBootType] = "Wrong boot detected, please reconnect the sensor";
            (*errorMap)[eMessageUnhandled] = "Message operation wasn't handled by any filter";
            (*errorMap)[eModuleReady] = "Module ready to work";
            (*errorMap)[eModuleNotReady] = "Module not ready";
            (*errorMap)[eMismatchBufferSize] = "Mismatch Buffer Size";
            (*errorMap)[eFWGeneralError] = "FW error";
            (*errorMap)[ePasswordError] = "Incorrect password. Please try again";
            (*errorMap)[eMapNotEmptyError] = "Map should be empty. Please send an empty map";
            (*errorMap)[eModuleNotStarted] = "Trying to invoke stream while CInuSensor isn't started";
            (*errorMap)[eNotSupportedByChipRevision] = "The operation is not supported by this chip revision";
            (*errorMap)[eFailedToUnregister] = "Failed to unregister callback, check if the last invocation of callback is still running";
            (*errorMap)[eFailedToCloseStream] = "Failed to release stream, check if it is still held by the client application";
            (*errorMap)[eInvalidInterleavedType] = "Invalid interleaved type";
            (*errorMap)[eCropWidthShouldBe16multiplier] = "Channel cropping width should be a multiplier of 16";
            (*errorMap)[eInvalidFrame] = "Invalid frame was received from Service";
            (*errorMap)[eInvalidChannelFormat] = "Invalid Channel Format";
            (*errorMap)[eUnsupportedPlatform] = "Unsupported Operating System";
            (*errorMap)[eConfidenceUnsupported] = "Confidence not supported in this version";
            (*errorMap)[eForwardCompatibility] = "Forward compatibility issue, the client application was compiled with a newer InuStreams version than InuService version";
            (*errorMap)[eBackwardCompatibility] = "Backward compatibility issue, the InuService doesn't support this old InuStream version. Please recompile your application with the latest SDK";
            (*errorMap)[eSensorControlModeNotSupported] = "This sensor control mode is not support for the current service";
            (*errorMap)[eCnnAppAlreadyInitiated] = "Other cnn stream already initiated";
            (*errorMap)[eCnnRGBChannelAlreadyrunning] = "cnn input RGB Channel stream already running";
            (*errorMap)[eCropChannelIsMissing] = "Cropped channel was not found, please confirm that it was set by invoking CInuSensor::SetChannelCropping";
            (*errorMap)[eDualSensorIdentificationError] = "Sensor Identification Error, please check Master/Slave configuration";

            // Storage errors
            (*errorMap)[eMisssingStorageException ] = "Internal error in reading configuration data";
            (*errorMap)[eMisssingTableException] = "Internal error in reading configuration data";
            (*errorMap)[eMisssingKeyException] = "Internal error in reading configuration data";
            (*errorMap)[eSaveException ] = "Internal error in saving configuration data";

            // NU3000 Driver Errors
            (*errorMap)[eInitError ] = "Initialization process failed";
            (*errorMap)[eFinalizeException] = "Finalization process failed";
            (*errorMap)[eStartException ] = "Start process failed";
            (*errorMap)[eStopException] = "Stop process failed";
            (*errorMap)[eAcquisitionException ] = "eAcquisitionException ";
            (*errorMap)[eServiceStateException] = "Service is in the wrong state, can't process command";
            (*errorMap)[eWrongWorkMessageType] = "eWrongWorkMessageType";
            (*errorMap)[eFailedToLoadRegister] = "Failed to load Registers values from file";
            (*errorMap)[eCantGetInfoFromBothSensors] = "Can't read from both sensors";
            (*errorMap)[eFailedToWriteToSensorUVC] = "eFailedToWriteToSensorUVC";
            (*errorMap)[eFailedToLoadLUT] = "Failed to load calibration LUT to FW";
            (*errorMap)[eFaileToRetrieveSensorID] = "Sensor ID is not recognized";
            (*errorMap)[eCevaReadError] = "Error while reading CEVA files";
            (*errorMap)[eCevaLoadError] = "Error while loading CEVA code to FW";
            (*errorMap)[eSetFWParams] = "Failed to set FW parameter";
            (*errorMap)[eGetFWParams] = "Failed to get FW parameter";
            (*errorMap)[eStartFWAlgorithm] = "Failed to start FW algorithm";
            (*errorMap)[eReadRegister] = "Failed to read register value";
            (*errorMap)[eFPSMissMatchError] = "Invalid request. different FPS for Video and Webcam. ";
            (*errorMap)[eFailed2ConnectWithSensor] = "Service failed to connect with Sensor. Error received from FW. ";
            (*errorMap)[eFailedBindNods] = "Service failed to bind nodes.";
            (*errorMap)[eFailedStartComplex] = "Service failed to start complex graph.";
            (*errorMap)[eNotSupportedByCurrentModel] = "Function is not supported by this sensor model.";
            (*errorMap)[eWriteRegisterError] = "Failed to write register value.";
            (*errorMap)[eDpeFuncUpdateError] = "Failed to update DPE function values.";
            (*errorMap)[eIspError] = "The ISP command returned an error";

            // injection error
            (*errorMap)[eBadInjectionStream ] = "received bad injection stream ";
            (*errorMap)[eInjectionError ] = "general injection error ";
            (*errorMap)[eFailedWriteInjectionError ] = "failed to write injection stream, check that address is valid";

            //general stream errors
            (*errorMap)[eTimeoutError ] = "Call to InuService timed out ";
            (*errorMap)[eStreamWrongState ] = "Requested operation is prohibited for current state of this Stream";
            (*errorMap)[eRequestCanceled ] = "Requested operation was cancelled";

            (*errorMap)[eFailedToInitLibrary] = "Failed to load library";
            (*errorMap)[eEnrollProcess] = "Face Enrolment algorithm still processing";

            //Video errors
            (*errorMap)[eInterleaveMissMatch] = "Requested to initialize video stream with a miss matching interleave state";

            // Recording/Player
            (*errorMap)[eNoFilesToPlay] = "Missing files to play in simulation mode";
            (*errorMap)[eRcordingError] = "Failed to do recording";

             // Read/Write camera data from flash
            (*errorMap)[eReadFromFlash] = "Error while reading camera calibration data from Flash";
            (*errorMap)[eWriteToFlash] = "Error while writing camera calibration data to Flash";
            (*errorMap)[eCompressionError] = "Error while compressing camera calibration data";
            (*errorMap)[eDecompressionError] = "Error while decompressing camera calibration data to flash";
            (*errorMap)[eGetFlashSize] = "Failed to read size of Flash memory";
            (*errorMap)[eFlashNotEnoughSpace] = "Not enough free space on Flash memory to save calibration data";
            (*errorMap)[eCalibrationDataLoad] = "Failed to read sensor data, please verify that data is written on flash";
            (*errorMap)[eWrongModelName] = "Failed to write camera calibration data to Flash, unrecognized model";
            (*errorMap)[eChmodError] = "Failed to change temporary sensor directory permissions with chmod command";
            (*errorMap)[eFlashDynamicCalibPreCond] = "Flash dynamic calibration while FW service is running is forbidden";
            (*errorMap)[eEraseDynamicCalib] = "Failed to erase Dynamic Calibration data from falsh";
            (*errorMap)[eFlashDynamicCalib] = "Failed to flash Dynamic Calibration data";
            (*errorMap)[eFailedToGenerateCCD] = "Failed to generate chip calibration data";
            (*errorMap)[eFailedToLoadGeneratedCCD] = "Failed to load generated chip calibration data";
            (*errorMap)[eDepthRegistrationToIrIsNotSupportted] = "Depth registration to IR is not supported";
            (*errorMap)[eDepthPostProcessingModeNotSupported] = "Depth Post Processing mode is not supported";

            // Depth Errors
            (*errorMap)[eBadPointCloudFPS] = "Incorrect point cloud fps";
            (*errorMap)[eBlobNotSupported] = "Blob is not supported when depth received from FW";
            (*errorMap)[eTemporalFilterAlreadyStarted] = "Temporal filter already started";
            (*errorMap)[eTemporalFilterFailedToStartInFW] = "Temporal filter failed to start in FW";
            (*errorMap)[eFWFiltersFailedToStart] = "FW filter failed to start";
            (*errorMap)[eBlobFilterNotActive] = "Blob filter not active";
            (*errorMap)[eTemporalFilterNotActive] = "Temporal filter not active";

            // Sensor Configuration
            (*errorMap)[eNoSensorConfiguration] = "Couldn't find a matching sensor configuration";
            (*errorMap)[eNoWebCamOpticalData] = "Couldn't find WebCam optical data";
            (*errorMap)[eFailedLoadingInuModelsDB] = "Failed loading CInuModelsDb.csv file, file not found or version not compatible";
            (*errorMap)[eModelNameNotFound] = "Model data is missing for this model in file CInuModelsDb.csv";
            (*errorMap)[eGetSensorParamsError] = "Can't retrieve Sensor Parameters for all connected sensors, need to specify sensor type";
            (*errorMap)[eUnexpectedNegativeBaseline] = "Unexpected negative baseline, mismatch between EOM assembly and SoC graph";
            (*errorMap)[eInCalibrationModeCalibrationDataNotLoaded] = "Sensor in calibration mode calibration data not loaded";
            (*errorMap)[eInterleaveModeNotSupportedByChannel] = "Interleave Mode Not Supported ByChannel";
            (*errorMap)[eInvalidCalibrationSize] = "The frame size and the calibration image size are different";
            (*errorMap)[eSetROIIsNotAllowed] = "Setting Crop ROI is allowed for channels that SetChannelDimensions function was invoked for them.";

            (*errorMap)[eInitAILibraryFailed] = "Failed to initialize AI library";
            (*errorMap)[eFaceRecognitionAI] = "Error in AI library invocation for Faces Recognition";
            (*errorMap)[eObjectsDetectionAI] = "Error in AI library invocation for Objects Detection";
            (*errorMap)[eCnnAttributesSize] = "CNN Set Network Attributes failed buffer exceed max size";
            (*errorMap)[eCnnStartFailed] = "CNN Start Network ack failed";
            (*errorMap)[eCnnStopFailed] = "CNN Stop Network ack failed";
            (*errorMap)[eCnnReleaseNetworksFailed] = "CNN Release Networks ack failed";
            (*errorMap)[eCnnRemoveFaceFailed] = "CNN Remove Face Failed";

            //Projector
            (*errorMap)[eAlternateProjectorNotSupported] = "Alternate Projector Mode is not supported by this model";
            (*errorMap)[eAlternateProjectParameter] = "Illegal alternate frames ratio, each value must be positive and the sum must be less than 16";

			//Slam
			(*errorMap)[eSlamByAlgoRequiersInterleave] = "Slam By Algo Requires Interleave";
			(*errorMap)[eSlamSharedMemFileSizeExceededMaxLimit] = "Slam shared memory Map File has exceeded its max size limit.";

            //Image
            (*errorMap)[eCameraIsInImageOrientation] = "Depth is already registered to Image, opening Image registered to depth is not allowed";

            errorMapInstance.reset(errorMap);
        }
    }
    return errorMapInstance;
}
