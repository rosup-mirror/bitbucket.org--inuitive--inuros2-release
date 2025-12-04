
#ifndef __IPCMESSAGE_H__
#define __IPCMESSAGE_H__

#include "IAFExceptions.h"
#include "OSUtilities.h"

#include <string>
#include <memory>
#include <vector>
#include <stdint.h>

namespace InuDev
{
#define INUDEV_LOCAL_SOCKET_SERVER_ADD  "INUDEV_LOCAL_SOCKET_SERVER"
#define INUDEV_LOCAL_SOCKET_CLIENTS_ADD "INUDEV_LOCAL_SOCKET_CLIENTS"

    ///////////////////////////////////////////////////////////////////////
    // Class: CIpcMessage
    // Role: Represent a message that transmit between IPC Client and Server
    // Inherits: ISerializable - message can be serialized
    // Responsibilities:
    //      1. Holds parameters which are transfered between client and server
    //      2. Knows if 2 messages are invoked by the same client
    // Comments:
    ///////////////////////////////////////////////////////////////////////
    class CIpcMessage
    {
    public:

        static const uint32_t  CURRENT_VERSION_NUMBER;  // Current IPC message version 
        static const uint32_t  VERSION_WITH_MESSAGE_SIZE; // Version 14

        static const uint32_t  PID;

        // Enumerators:
        // ------------
        // IPC approaches which can be implemented
        enum EIpcApproach
        {
            eBoostMessageQueue = 1 ,
            eTCP = 2,
            eDirect = 4,
            eTCPLocal = 8,
            eLocalSockets = 16,
            eWindowsNativeMessageQueue = 32,
        };


        // All Service that can transmit messages
        enum EServiceType {
            eDepth,                         // 0
            eGaze_deprecated,               // 1
            eNumOfGaze_deprecated,          // 2
            eVideo ,                        // 3
            eHead_deprecated,               // 4
            eHands_deprecated,              // 5
            eSpeechRecognition_deprecated,  // 6
            eGazeCalibration_deprecated ,   // 7
            eController,                    // 8
            eSensor,                        // 9
            eFaceRecognition_deprecated,    // 10
            eFaceEnrollment_deprecated,     // 11
            eFaceExpressions_deprecated,    // 12
            eImage,                         // 13
            eInuSensor,                     // 14
            eAGC_deprecated,                // 15
            eVideoPlyRecorder,              // 16
            eAux_deprecated,                // 17
            eUserDefined,                   // 18
            eFeaturesTracking,              // 19
            eAlgService_deprecated,         // 20
            eSensorControl,                 // 21
            eAudio_deprecated,              // 22
            eSlam,                          // 23
            eObjectsDetection_deprecated,   // 24
            eImu,                           // 25
            eCnn,                           // 26
            eFdk_deprecated,                // 27
            ePointCloud,                    // 28
            eInjection,                     // 29
            eCnnApp,                        // 30
            eCnnAppInjection,               // 31
            eDepthWithBlob_deprecated,      // 32
            eHistogram,                     // 33
            eVoxels_deprecated,             // 34
            eTemperatures,                  // 35
            eNumberOfServices,
            eNoSink = 1000
        };

        // Operations that this message can be used for
        enum EOperationType {
            eInit = 0,
            eFinalize = 1,        // 1
            eStart = 2,           // 2
            eStop = 3,            // 3
            ePumpStream = 4,
            eRecord = 5,
            eCleanUpProcess = 6,  // Clean up all process application request (by process ID)
            eSnapshot = 7,
            eStartStreaming = 8,  // Starts streaming from the USB
            eStopStreaming = 9,
            ePumpEvent = 10,
            eDisconnectUSB = 11,
            eKeepAlive = 12,

            //eController operations
            eSetRegister = 1000,
            eSetPhaseRegister,
            eSetPhaseSensorRegister,
            eActivatePhase_deprecated,
            eClearPhase_deprecated,
            eGetRegister,
            eSetSensorRegister,
            eGetSensorRegister,
            eSetI2CSensorRegister,
            eGetI2CSensorRegister,
            eSetSensorConfiguration_deprecated,
            eGetTargetVersion,
            eGetServicesVersion,
            eLoadFromFile,
            eReloadConfiguration,
            eLoadConfigIreg,
            eMemoryScan_deprecated,
            eBufferRead_deprecated,
            eBufferWrite_deprecated,
            eFWStatistics,
            eODPCalibrationMode,
            eWriteCameraData_deprecated,
            eSetProjectorLevel,
            eSetAlternateProjectorMode,
            eGetAlternateProjectorMode,
            eFlashDynamicCalibraiton,
            eEraseDynamicCalibrtion,

            //Depth operations
            eSetDepthFilterParams_deprecated,
            eSetDepthDisplayParams,

            eSetVideoFilterParams_deprecated,
            eSetPostProcess_deprecated,
            eGetDepthFilterParams_deprecated,
            eGetDepthDisplayParams,
            eGetVideoFilterParams_deprecated,
            eSetPointCloudFPS,
            eSetFeaturesTrackFPS_deprecated,
            eGetProjectorLevel,
            eSetBootMode_deprecated,
            eGetSensorTemperature,
            eSetDisparityParams,
            eGetDisparityParams,
            eSetTemporalFilterParams,
            eGetTemporalFilterParams,
            eSetOutlierRemoveParams,
            eGetOutlierRemoveParams,
            eSetHoleFillFilterParams,
            eGetHoleFillFilterParams,
            eSetStaticTemporalFilterParams,
            eGetStaticTemporalFilterParams,
            eSetBlobFilterParams,
            eGetBlobFilterParams,
            eGetDepthDefaultPostProcessingMode,
            eGetPostProcessingDepthMode,
            eSetPostProcessingDepthMode, // deprecated
            eGetPostProcessingDepthModeExt, // This extended function, returns also where each algorithm is exectuted
            eGetRegisteredChannelID, 
            eGetColoredChannelID,
            eGetSupportedDepthPostProcessingMode,

            // Injection
            eWrite = 2100,
            eSetInjectResolution,
            eInjectData,
            eGetFrame,
            eCreateMemoryPool,

            // Sensor
            eAGCSetParames_deprecated = 2200,
            eAGCGetParames_deprecated,
            eStartCalibrationProcess_deprecated,
            eCalibrationStatus_deprecated,
            eAGCTuneRegisters_deprecated,
            eSensorControlGetParams,
            eSensorControlSetParames,
            eGetOpticalData,
            eReset,
            eSensorStartFDK,
            eSensorStopFDK,
            eSensorControlFDK,
            eSensorSetChannelDimensions,
            eSensorSetChannelDimensionsWithRatio,
            eGetDeviceTime,
            eSensorControlGetParamsMap,
            eSensorSetChannelCropping,
            eStreamSetCroppingROI,
            eSetSensorHistogramsROI,
            eConfigurePWM,
            eStartPWM,
            eStopPWM,
            eGetAutoExposureParams,
            eSetAutoExposureParams,
            eChangeActiveCalibration,
            eImuCalibrate,
            eReadEeprom,
            eSetVisionProcParams, 
            eWriteEeprom,
            eStartNode,
            eStopNode,
            eBindNodes,
            eStartMipi,
            eStopMipi,			
            eGetCalibrationDirName,
            eStartComplex,
            eGetEvCompensation,
            eSetEvCompensation,
            eUpdateDpeParams,

            // Head
            eHeadCalibration_deprecated = 2300,

            //Face Recognition
            eEnrollFace = 2400,
            eDeleteFace,
            eGetListOfFaces,

            //Face Expressions
            eSetParams_deprecated = 2500,

            //InuSensor messages
            eUSBConnect = 2600,
            eUSBDisconnect,
            eServiceDisconnect_deprecated,

            //WebCam
            eSetWebCamParams_deprecated = 2700, //deprecated
            eLoadIspConfig,
            eSetIspColorTemperature,
            eGetIspColorTemperature,

            //Gaze
            eStartGazeCalibration_deprecated = 2800,

            //Imu
            eImuGetTemperature = 2900,
            eImuGetImuParams,
            eImuSetImuParams,
            eImuSetOnTheFlyWindow,

            //CNNs
            eLoadNetwork = 3000,
            eStartNetwork,
            eStopNetwork,
            eWriteData,
            eSetNetworkAttributes_deprecated,
            eReleaseNetworks,
            eStartCnnApp_deprecated,
            eWriteDataToCnn_deprecated,
            eGetSegmentationLabels,
            eGetImageChannel,

            //User Define
            eControl,

            //PointCloud
            eSetDecimationFactor = 3100,
            eGetDecimationFactor,

            //Voxels
            eSetVoxelsParams_deprecated = 3200,
            eGetVoxelsParams_deprecated,

            //Slam
            eGetTransformationsParams = 3300,
            eSetSlamPose,
            eSaveSlamMap,
            eLoadSlamMap
        };

        struct ChannelIDStruct
        {
            std::string FWstreamID = "0";
            std::string FWchannelID;
            uint32_t OutputType = 0;
            std::string GraphName;

            ChannelIDStruct();
            ChannelIDStruct(uint32_t iFWchannelID);
            ChannelIDStruct(
                const std::string& iFWchannelID,
                const std::string& iFWstreamID = std::string("0"),
                uint32_t iOutputType = 0,
                const std::string& iGraphName = std::string("")
            );

            operator std::string()  const;

            bool operator==(const ChannelIDStruct& input) const;

            bool operator < (const ChannelIDStruct& input) const;

            bool IsStreamerID() const;
        } ;

        struct SinkIDStruct
        {
            uint32_t ServiceID = 0;
            ChannelIDStruct Channel;

            SinkIDStruct()
            {
            }

            SinkIDStruct(uint32_t iServiceID, ChannelIDStruct iChannel)
                : ServiceID(iServiceID)
                , Channel(iChannel)
            {
            }

            bool operator==(const SinkIDStruct& input) const
            {
                return ServiceID == input.ServiceID && Channel == input.Channel;
            }

            bool operator<(const SinkIDStruct& input) const
            {
                if (ServiceID == input.ServiceID)
                {
                    return Channel < input.Channel;
                }
                return ServiceID < input.ServiceID;
            }
        };

        struct  CClientID
        {
            friend bool operator<(const CClientID& first, const CClientID& second);

            static const uint64_t DEFAULT_INUSENSOR_ID = 0;

            uint32_t ProcessID = 0;
            uint64_t InuSensorID = DEFAULT_INUSENSOR_ID;

            CClientID(){}
            CClientID(uint32_t iProcessID, uint64_t iInuSensorID)
                : ProcessID(iProcessID)
                , InuSensorID(iInuSensorID)
            {}

            bool operator==(const CClientID& input) const {
                return (ProcessID == input.ProcessID &&
                        ( (InuSensorID == input.InuSensorID) ||
                          (InuSensorID == DEFAULT_INUSENSOR_ID) ||
                          (DEFAULT_INUSENSOR_ID == input.InuSensorID) ) );
            }

            operator std::string()  const { return  std::to_string(InuSensorID) + "_" + std::to_string(ProcessID); }
        };

        typedef uint64_t            StreamIDType;
        typedef ChannelIDStruct     ChannelIDType;
        typedef SinkIDStruct        SinkIDType;

        // Ctor & Dtor:
        // ------------
        CIpcMessage(
            CIpcMessage::EServiceType iService, 
            CIpcMessage::EOperationType iOperation, 
            void* iEvent, 
            uint64_t iInuSensorID, 
            StreamIDType iStreamID, 
            ChannelIDType iChannelID,
            bool iRemoteClient = false);

        CIpcMessage(uint64_t iInuSensorID, StreamIDType iStreamID, bool iRemoteClient = false);
        virtual ~CIpcMessage() {}

        // Implementation of ISerializable interface
        virtual void                Serialize(std::vector<unsigned char>& oBuffer) const;
        virtual size_t              Deserialize(const std::vector<unsigned char>& iBuffer);

        // 2 Messages are equal if they were created by the same thread (and process) and are used for the same service and operation
        bool operator== (const CIpcMessage& input);

        // Access to private data
        // ------------
        void*                       GetEvent() const
        {
            return mEvent;
        }

        CClientID ClientID() const { return mClientID; }
        void  SetClientID(CClientID input) { mClientID = input; }

        uint32_t	                ThreadID() const { return mThreadID; }
        StreamIDType                StreamID() const { return mStreamID; }

        const ChannelIDType&        ChannelID() const { return mChannelID; }
        uint32_t                    OutputType() const { return mChannelID.OutputType; }

        const ChannelIDType&        ServiceChannelID() const { return mServiceChannelID; }
        void                        SetServiceChannelID(const ChannelIDType& iChannelID) { mServiceChannelID = iChannelID;}

        EServiceType                Service() const { return mService; }
        void		                SetService(EServiceType iService)  {  mService = iService; }

        EOperationType              Operation() const { return mOperation; }
        void                        SetOperation(EOperationType input) {  mOperation = input; }

        bool                        MessageReturned() const { return mMessageReturned; }
        void                        MessageReturned(bool input)  { mMessageReturned = input; }
        const std::vector<unsigned char>&   SerializedServiceData() const { return mServicesData; }
        std::vector<unsigned char>&         SerializedServiceData() { return mServicesData; }

        const std::vector<unsigned char>&   SerializedClientData() const { return *mClientData; }
        std::vector<unsigned char>&         SerializedClientData() { return *mClientData; }

        std::shared_ptr<std::vector<unsigned char>> GetSharedClientData() {return mClientData;}

        uint32_t                    VersionNumber() const { return mVersionNumber; }

        bool  IsRemoteClient() const { return mRemoteClient;  }

        /// \brief GetClientData() - Copies important data from another message
        ///
        /// Detailed description:
        /// Copies informational data (Client Data, Error message) only.
        ///
        /// \param[in] otherMessage     Message to copy from
        ///
        void GetClientData(const std::shared_ptr<CIpcMessage>& otherMessage);

        CInuError                   ErrorCode() const { return mErrorCode; }

        void                        ErrorCode(const CInuError& iErrorCode)  { mErrorCode = iErrorCode; }

        static const std::string& ServiceName(EServiceType iService)  { return sServiceTypeString.at(iService); }
        static const std::string& OperationName(EOperationType iOperation);

        //static const std::string& VEServiceName(EVEServiceType iService) { return sVEServiceTypeString[iService]; }
        // static const std::string& VEOperationName(EVEOperationType iOperation) { return sVEOperationTypeString[iOperation]; }

        /// \brief CheckServiceCompatibility() - Check if current message version is compatible with the Service's current version
        CInuError CheckServiceCompatibility() const;

    private:



        CClientID mClientID;         // Client application unique ID
        uint32_t mThreadID;          // Thread which created this message
        StreamIDType mStreamID;      // ID of the requesting stream

        EServiceType mService;           // The Service that this message is used for
        EOperationType mOperation;         // The Operation that this message is used for

        void* mEvent;             // Event that should be triggered when this message arrived from client/server

        std::vector<unsigned char>  mServicesData;    // Data which is transfered by this message to the service
        std::shared_ptr<std::vector<unsigned char>>  mClientData;    // Data which is transfered by this message to the client, Allow shared data to use for multiple services

        bool                        mMessageReturned;  //true if it was returned from the server

        uint32_t                    mVersionNumber;    // is used for backward compatibility

        ChannelIDType               mChannelID;    // stream channel ID

        // This channel ID is the real FW ID and it is used internally by InuService. It's not used by InuStreams
        ChannelIDType               mServiceChannelID;    // stream channel ID

        CInuError mErrorCode;

        // True if the client is on remote computer (TCP)
        bool mRemoteClient;

        static std::map<EServiceType, std::string> sServiceTypeString;

        static std::map<EOperationType, std::string> sOperationTypeString;

        //static std::map<EVEServiceType, std::string> sVEServiceTypeString;

        //static std::map<EVEOperationType, std::string> sVEOperationTypeString;
    };



    //////////////////////////////////////////////////////////////////////
    //                      INLINE FUNCTIONS                            //
    //////////////////////////////////////////////////////////////////////

    inline bool CIpcMessage::operator== (const CIpcMessage& input)
    {
        bool equal = (mStreamID == input.mStreamID) && (mService == input.mService) && (mClientID == input.mClientID);
        if (equal)
        {
            if ( !(mServiceChannelID == ChannelIDStruct()) || !(input.mServiceChannelID == ChannelIDStruct()) )
            {
                // Not default - needs to compare the service channel ID (which is the real FW channel ID)
                equal = (mServiceChannelID == input.mServiceChannelID);
            }
            else
            {
                equal = (mChannelID == input.mChannelID);
            }
        }

        if (mOperation == ePumpStream || mOperation == ePumpEvent)
        {
            //pump stream events don't need thread ID, they are broadcasted to all threads
            equal = equal && (input.Operation() == ePumpStream || input.Operation() == ePumpEvent);
        }
        else
        {
            equal = equal && (mThreadID == input.mThreadID) && (mOperation == input.mOperation);
        }
        return equal;
    }

    inline CInuError CIpcMessage::CheckServiceCompatibility() const
    {
        if (mVersionNumber > CURRENT_VERSION_NUMBER)
        {
            return eForwardCompatibility;
        }
        /* Will be defined by the serialization of the message itself
        else if (mVersionNumber < 41)
        {
            return eBackwardCompatibility;
        }
        */

        return eOK;
    }

    inline bool operator<(const CIpcMessage::CClientID& first, const CIpcMessage::CClientID& second)
    {
        return (first.ProcessID < second.ProcessID ||
                ( (first.ProcessID == second.ProcessID) &&
                  (first.InuSensorID < second.InuSensorID) &&
                  (first.InuSensorID != CIpcMessage::CClientID::DEFAULT_INUSENSOR_ID) &&
                  (second.InuSensorID != CIpcMessage::CClientID::DEFAULT_INUSENSOR_ID) ));
    }

    inline const std::string& CIpcMessage::OperationName(EOperationType iOperation)  
    {
        return sOperationTypeString.find(iOperation) != sOperationTypeString.end() ? 
            sOperationTypeString.at(iOperation) : 
            sOperationTypeString[iOperation] = std::to_string(iOperation);
    }
}

#endif
