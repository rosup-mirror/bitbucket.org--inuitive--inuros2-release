/*
 * File - InuSensor.h
 *
 * This file is part of the Inuitive SDK
 *
 * Copyright (C) 2014-2025 All rights reserved to Inuitive
 *
 */

#ifndef __INUSENSOR_H__
#define __INUSENSOR_H__

#include "StreamsExport.h"
#include "InuError.h"
#include "BaseOutputStream.h"
#include "InuDefs.h"
#include "CalibrationData.h"
#include "HwInformation.h"
#include "CNNDefs.h"
#include "SensorControlDefs.h"
#include "ImageFormats.h"

#include <map>
#include <functional>
#include <stdint.h>

namespace InuDev
{
    // Forward decelerations
    class CDepthStream;
    class CStereoImageStream;
    class CImageStream;
    class CImageRegisteredStream;
    class CImuStream;
    class CUserDefinedStream;
    class CAudioStream;
    class CFeaturesTrackingStream;
    class CSlamStream;
    class CCnnStream;
    class CFaceRecognitionStream;
    class CPointCloudStream;
    class CInjectionStream;
    class CCnnAppStream;
    class CHistogramStream;
    class CTemperaturesStream;
    class CHwInformation;
    class CSuperFrame;

    ///////////////////////////////////////////////////////////////////////
    // 
    ///////////////////////////////////////////////////////////////////////
    /// \brief    The frames synchronization strategy - used in CSuperFrame 
    ///////////////////////////////////////////////////////////////////////
    struct CFramesSyncStrategy
    {
        /// \brief    Each SuperFrame strategy entity has a unique identification number
        enum class EStrategy
        {
            eAuto,          ///< Based on the provided streams decide on the best frames synch algorithm.
            eFrameIndex,    ///< Using algoritm based on Frameindex.
            eTimestamp      ///< Using algoritm based on Timestamp
        };

        EStrategy StrategyType = EStrategy::eAuto;  ///< SuperFrame StrategyType
        uint32_t MaxThreshold = 30;                 ///< In milliseconds*1000000 nanoseconds
    };

    ///////////////////////////////////////////////////////////////////////
    // 
    ///////////////////////////////////////////////////////////////////////
    /// \brief    Information about SW and HW versions
    ///////////////////////////////////////////////////////////////////////
    struct CEntityVersion
    {
        /// \brief    Each version entity has a unique identification number
        enum EEntitiesID
        {
            eSerialNumber,			///<  Device Serial Number
            eModelNumber,			///<  Device Model Number
            ePartNumber,			///<  Device Part Number
            eRevisionNumber,		///<  Device Revision Number
            eMasterID,				///<  Master sensor ID
            eSlaveID,				///<  Slave sensor ID
            eFWVersion,				///<  Firmware
            eHWVersion,				///<  Hardware version, returned values are defined by EHWVersion enumerator
            eStreams,				///<  InuStreams.dll
            eServices,				///<  InuService.exe
            eHWRevision,			///<  Hardware revision (0x3000 for NU3000 or 0x4000 for NU4000)
            eLastBurnTime,          ///<  Time of the last burn of flash
            eBootfixTimestamp,		///<  Boot fix time stamp
            eBootfixVersion,		///<  Boot fix Version
            eBootID,				///<  ID of boot that is in use
            eDualSensorsMaster,		///<  Indication if this is the Master of Dual Sensors configuration
            eISPVersion,            ///<  ISP version
            eCalibrationTemperature,///<  Temperature of current calibration that is in use (or std::numeric_limits<int>::max() if temperature isn't defined)
            eTriggerMode,           ///<  True if system is working in trigger mode where the image acquisition is done according to external trigger
            eCalibrationVersion,    ///<  InuCalibration version which was used to generate the calibration data
            eUSBSpeed,              ///<  USB Speed (0-Unknown, 1-USB1, 2-USB2, and so forth)
            eAudioFreq,             ///<  Audio Freq
            eCpuFreq,               ///<  Cpu Freq
            eDdrFreq,               ///<  Ddr Freq
            eDspFreq,               ///<  Dsp Freq
            eSysFreq,               ///<  Sys Freq
            eUsb2Freq,              ///<  Usb2 Freq
            eUsb3Freq,              ///<  Usb3 Freq
            eAtTinyVersion,         ///<  AT-Tiny SW version number
            eAtTinyChipId,          ///<  AT-Tiny Chip ID
        };

        /// \brief    Version Entity ID
        EEntitiesID ID;

        /// \brief    Name of this entity
        std::string Name;

        /// \brief    Version number
        uint32_t VersionNum = 0;

        /// \brief    Version description
        std::string VersionName;
    };

    ///////////////////////////////////////////////////////////////////////
    /// \brief    HW revisions (provided by CEntityVersion::eHWRevision)
    ///////////////////////////////////////////////////////////////////////

    enum EHWVersion
    {
        eA0  = 0,          ///<  First chip generation
        eB0 = 1,           ///<  Second chip generation
        eUnknown
    };

    ///////////////////////////////////////////////////////////////////////
    /// \brief    All types of cameras that can be assembled in InuSensor
    ///////////////////////////////////////////////////////////////////////
    enum ECameraName
    {
        eVideo = 0,				///<  Stereo camera which is used for Depth calculation
        eWebCam = 2,			///<  RGB or Fisheye camera
        eAllCameras = 100       ///<  limited to 255
    };

    /// \brief    All possible states of connection with Sensor
    ///////////////////////////////////////////////////////////////////////
    enum EConnectionState
    {
        eUnknownConnectionState = 0,	///<  Initial state, connection has not been established
        eConnected = 1,					///<  Sensor is connected
        eDisconnected = 5,				///<  No Sensor is connected
        eServiceDisconnected = 4,		///<  Can't communicate with InuService
    };
    ///////////////////////////////////////////////////////////////////////
    /// \brief    Image size that is provided by the this sensor [Width,Height] according to channelID.
    ///////////////////////////////////////////////////////////////////////
    typedef CPoint < 2, uint32_t> CChannelSize;

    ///////////////////////////////////////////////////////////////////////
    /// \brief    Sensor parameters
    ///////////////////////////////////////////////////////////////////////
    struct CDeviceParams
    {
        /// \brief    The path to FW's "software graph"
        std::string GraphXmlPath;

         /// \brief    Sensor Resolution
        ESensorResolution SensorRes = eDefaultResolution;

        /// \brief    Frame rate (number of frames per second)
        uint32_t FPS = CChannelControlParams::USE_DEFAULT_FPS;

        /// \brief    The path to Yaml file
        std::string ComplexGraphYamlPath;
        
        /// \brief 	  Uart port name convention(if not provided, default value taken from InuServiceParams.xml)
        /// \brief    If provided, UART sync mode used will be PllLockUart.
        std::string UartPortName;
    };

    /////////////////////////////////////////////////////////////////////////////////////////////////////////////
    /// \brief    Defines the the region of interest (ROI) of acquired stream
    /////////////////////////////////////////////////////////////////////////////////////////////////////////////
    struct CCropParams
    {
        /// \brief   Defines where to execute the cropping 
        enum ECropType
        {
            eInternal = 0,      ///<  By the Inuitive's chip (this is the default)
            eSensor = 1,        ///<  By the connected sensor 
            eISP = 2,           ///<  By the ISP
        };

        /// \brief    Cropped Window width 
        uint32_t Width = 0;

        /// \brief    Cropped Window height 
        uint32_t Height = 0;

        /// \brief    Cropped Window top pixel coordinate (refers to the full image size) 
        uint32_t StartX = 0;

        /// \brief    Cropped Window left pixel (refers to the full image size) 
        uint32_t StartY = 0;
    };

    ///////////////////////////////////////////////////////////////////////
    /// \brief    ROI (region of interest) for histogram
    ///////////////////////////////////////////////////////////////////////
    struct CROIParams
    {
        /// \brief    Top left corner of ROI
        CPoint<2, unsigned int> ROITopLeft = {0, 0};

        /// \brief    Bottom right corner of ROI
        CPoint<2, unsigned int> ROIBottomRight = {0, 0};
    };

    ///////////////////////////////////////////////////////////////////////
    /// \brief    Defines the dimension of the resized image
    ///////////////////////////////////////////////////////////////////////
    struct CChannelDimensions
    {
        ///<  Width of the output image from the channel after scaling by the chip (ScaleX factor = BufferWidth / Sensor Width)
        uint32_t BufferWidth = 0; 

        ///<  Height of the output image from the channel after scaling by the chip (ScaleX factor = BufferWidth / Sensor Width)
        uint32_t BufferHeight = 0; 

        ///<  Left coerdinate of the cropped window
        uint32_t FrameStartX = 0;   // the top left X location of the data inside the output image

        ///<  Top coerdinate of the cropped window
        uint32_t FrameStartY = 0;   // the top left Y location of the data inside the output image

        ///<  Cropped window width
        uint32_t FrameWidth = 0;     // the width of the data inside the output image

        ///<  Cropped window height
        uint32_t FrameHeight = 0;     
    };

    ///////////////////////////////////////////////////////////////////////
    /// \brief    Defines the Pathes in the DPE.
    ///////////////////////////////////////////////////////////////////////
    enum class EDpePath
    {           
        eP0 = 0x1,              /**< Registers for P0 path in the DPE.              */
        eP1 = 0x2,              /**< Registers for P1 path in the DPE.              */
        eDefault = eP0 | eP1   /**< Default registers for both in the DPE.         */
    };

    inline EDpePath operator | (EDpePath iLeft, EDpePath iRight)
    {
        return static_cast<EDpePath>(static_cast<int>(iLeft) | static_cast<int>(iRight));
    }

    inline bool operator & (EDpePath iLeft, EDpePath iRight)
    {
        return static_cast<int>(iLeft) & static_cast<int>(iRight);
    }

    //////////////////////////////////////////////////////////////////////////////////////////
    /// \brief  CDpeFunctionParams defines a set of DPE parameters that can be set in runtime.
    //
    /////////////////////////////////////////////////////////////////////////////////////////
    struct CDpeFunctionParams
    {
        std::string FuncName;                       /// \brief The DPE function name.
        EDpePath PathId = EDpePath::eDefault;       /// \brief The DPE Path Id .
        std::map<std::string, std::string> Params;  /// \brief Map of paramets (string map of string values) which need to be updated.
    };

    ////////////////////////////////////////////////////////////////////////
    /// \brief    Represents Inuitive's Sensor
    ///
    /// Role: Enables control of the sensor and generates all kinds of InuDev streams
    ///
    /// Responsibilities:
    ///      1. Singleton object
    ///      2. Derives CBaseStream interface
    ///      3. Creates all kinds of InuDev streams
    ///      4. Provides information about InuSensor connection state
    ///      5. Sensor control
    ///      5. Get and Set different features of InuSensor
    ///
    ////////////////////////////////////////////////////////////////////////
    class CInuSensor
    {

    public:

        enum  ESensorState
        {
            eUninitialized=0,
            eInitialized,
            eStarted,
            eSensorDisconnected,       /// Sensor is disconnected
            eServiceNotConnected
        };

        /// \brief    Prototype of callback function which is used by the Register method.
        ///Ini
        /// This function is invoked any time a frame is ready, or if an error occurs. It provides information about InuSensor connection state
        /// The callback function arguments are: caller sensor object, received Sensor state frame and result code.
        using CallbackFunction = std::function<void(std::shared_ptr<CInuSensor>, EConnectionState,  CInuError)>;

        virtual ~CInuSensor() {}

        /// \brief    Access to the Sensor object
        /// \param[in] iSensorID    InuService name to be connected
        /// \param[in] iIpAddress   IP address of the machine that executes InuService (in case of remote session)
        INUSTREAMS_API static std::shared_ptr<CInuSensor>  Create(
            const std::string& iServiceName = std::string(), 
            const std::string& iIpAddress = std::string());

        // Generate all kinds of InuDev streams
        virtual std::shared_ptr<CDepthStream> CreateDepthStream(uint32_t iChannelID = DEFAULT_CHANNEL_ID) = 0;
        virtual std::shared_ptr<CStereoImageStream> CreateStereoImageStream(uint32_t iChannelID = DEFAULT_CHANNEL_ID) = 0;
        virtual std::shared_ptr<CImageStream> CreateImageStream(uint32_t iChannelID = DEFAULT_CHANNEL_ID) = 0;
        virtual std::shared_ptr<CImuStream> CreateImuStream(uint32_t iChannelID = DEFAULT_CHANNEL_ID) = 0;
        virtual std::shared_ptr<CSlamStream> CreateSlamStream(uint32_t iChannelID = DEFAULT_CHANNEL_ID) = 0;
        virtual std::shared_ptr<CPointCloudStream> CreatePointCloudStream(uint32_t iChannelID = DEFAULT_CHANNEL_ID) = 0;
        virtual std::shared_ptr<CFeaturesTrackingStream> CreateFeaturesTrackingStream(uint32_t iChannelID = DEFAULT_CHANNEL_ID) = 0;
        virtual std::shared_ptr<CHistogramStream> CreateHistogramStream(uint32_t iSensorID) = 0;

        virtual std::shared_ptr<CUserDefinedStream>CreateUserDefinedStream(const std::string& iChannelName = std::string()) = 0;
        virtual std::shared_ptr<CImageRegisteredStream> CreateImageRegisteredStream(
            uint32_t iImageStreamChannelID = DEFAULT_CHANNEL_ID,
            uint32_t iRegStreamChannelID = DEFAULT_CHANNEL_ID
        ) = 0;
        virtual std::shared_ptr<CCnnStream> CreateCnnStream(const std::string& iStreamerName = std::string()) = 0;
        virtual std::shared_ptr<CCnnAppStream> CreateCnnAppStream(uint32_t iInputChannelID = DEFAULT_CHANNEL_ID, const std::string& iCnnStreamerOut = std::string()) = 0;
        virtual std::shared_ptr<CCnnAppStream> CreateCnnAppStream(const std::string& iCnnStreamerOut) = 0;
        /// \param[in] iSensorTemperatureType   this parameter indicates from which sensors the temperature should be read.
        ///            The value of the parameters should be generated with bitwise operands using CTemperaturesFrame::ESensorTemperatureType 
        virtual std::shared_ptr<CTemperaturesStream> CreateTemperaturesStream(uint32_t iSensorTemperatureType) = 0;

        /// \brief    Service initialization.
        ///
        /// Invoked once before initialization of any other InuDev stream.
        /// After invoking Init method the Device is still in low power consumption.
        /// This function will initialize the Device with its default configurations.
        /// \return CInuError    Operation status which indicates on success or failure.
        virtual CInuError Init() = 0;

        /// \brief    Service initialization.
        ///
        /// Invoked once before initialization of any other InuDev stream.
        /// After invoking Init method the Device is still in low power consumption.
        /// This function will provide a map with all available HW channels on which a client application can receive streams of frames
        /// \param[out] oHWInfo    Developer should call the function with a CHwInformation class and will recieved the Device HW configuration.
        /// \param[in] iParams    Initialized the Device with these input parameters. It will be set to all assembled cameras.
        /// \param[in] iCnnParams  CNN network. The service will load the specified CNN network in parallel while InuSensor is Initialized & Startarted to reduce CNN loading time.
        /// \return CInuError    Operation status which indicates on success or failure.
        virtual CInuError Init(CHwInformation& oHWInfo, const CDeviceParams& iParams = CDeviceParams(), const CCnnLoadParams& iCnnParams = CCnnLoadParams()) = 0;

        /// \brief    Start acquisition of frames.
        ///
        /// Shall be invoked only after the service is successfully initialized and before any request
        /// \param[in out] iParams		- Initialized the Device with these ChannelsParams per channel and return real params with which the server works.
        /// \param[out] oChannelsSize   - Image size that is provided by the Device [Width,Height] according to channelID.
        /// \return CInuError    Operation status.
        virtual CInuError Start(std::map<uint32_t, CChannelSize>& oChannelsSize, std::map<uint32_t, CChannelControlParams>& ioParams) = 0;
        virtual CInuError Start() = 0;

        /// \brief    Service termination.
        ///
        /// Shall be invoked when the service is no longer in use and after frames acquisition has stopped.
        /// \return CInuError    Operation status which indicates success or failure.
        virtual CInuError Terminate() = 0;

        /// \brief    Stop acquisition of frames.
        ///
        /// Shall be invoked after requests for frames are no longer sent and before service termination
        /// (only if Start() was invoked).
        /// \return CInuError    Operation status which indicates success or failure.
        virtual CInuError Stop() = 0;

        /// \brief    Try to connect to Inuitive Sensor.
        ///
        /// Communicate with InuService and try to connect to Inuitive Sensor.
        /// \return CInuError    Error description when connection fails.
        virtual CInuError Connect() = 0;

        /// \brief    Try to disconnect from Inuitive Sensor.
        ///
        /// Stop Communicate to InuService.
        /// \param[in] iDisconnectUsb - Disconnect Usb flag.
        /// \return CInuError    Error description when disconnection fails.
        virtual CInuError Disconnect(bool iDisconnectUsb = false) = 0;

        /// \brief    Get the connection state of the sensor.
        /// \return EConnectionState
        virtual EConnectionState GetConnectionState() const = 0;

        /// \brief    Get the Sensor state.
        /// \return ESensorState
        virtual ESensorState GetState() const = 0;

        /// \brief    Registration for receiving InuSensor state notifications (push).
        ///
        /// The provided callback function is called only when the Device state is changed.
        /// \param[in] iCallback    Callback function which is invoked whenever the sensor state is changed.
        /// \return CInuError    Error code, InDev::eOK if operation successfully completed.
        virtual CInuError Register(CallbackFunction iCallback) = 0;

        /// \brief		SW reset of InuSensor, it resets both SW and HW.
        /// \param[in] iOnlyStream   If input is true then only reset of all open streams 
        /// \return CInuError If failed to reset the sensor
        virtual CInuError Reset(bool iOnlyStream = false) = 0;

        /// \brief    Get information about the SW and HW components.
        /// \param[out] oVersion    Version description of each component.
        /// \return CInuError    Error code, InDev::eOK if operation successfully completed.
        virtual CInuError GetVersion(std::map<CEntityVersion::EEntitiesID, CEntityVersion>& oVersion) = 0;

        /// \brief    Get Sensor Control (AGC) data.
        ///
        /// It should be called only if after any related stream (e.g. StereoImage, Webcam, etc.) was initiated.
        /// An empty map should be provided, in case the map is not empty the service will clear the map.
        /// \param[out] oSensorsConrolParams, will return with the sensor's control params per sensor.
        /// \param[in]  iProjectorType,  specify the requested projector type by default - ePatterns.
        /// \return CInuError    Error code, InDev::eOK if operation successfully completed.
        virtual CInuError GetSensorControlParams(std::map< uint16_t, CSensorControlParams > & oSensorsConrolParams) const = 0;

        /// \brief    Get Sensor Control (AGC) data.
        ///
        /// It should be called only if after any related stream (e.g. StereoImage, Webcam, etc.) was initiated.
        /// Will return provide CSensorControlParams for specific sensor.
        /// \param[out] oSensorsConrolParams    , will return with the sensor control params for the requested sensor.
        /// \param[in]  iSensorId , specify the requested sensor - in case of stereo - using the first sensor is sufficient.
        /// \param[in]  iProjectorType,  specify the requested projector type by default - ePatterns.
        /// \return CInuError    Error code, InDev::eOK if operation successfully completed.
        virtual CInuError GetSensorControlParams(CSensorControlParams& oSensorsConrolParams, uint16_t iSensorId) const = 0;
        
        /// \brief    Set Sensor Control (AGC) data.
        ///
        /// It should be called only if after any related stream (e.g. StereoImage, Webcam, etc.) was initiated.
        /// Sets Device control params for specific sensor.
        /// \param[in] iSensorsConrolParams    New Sensor Control parameters.
        /// \param[in] iSensorId    The sensor id.
        /// \param[in] iProjectorType,  specify the requested projector type by default - ePatterns.
        /// \return CInuError    Error code, InDev::eOK if operation successfully completed.
        virtual CInuError SetSensorControlParams(const CSensorControlParams& iSensorsConrolParams, uint16_t iSensorId) const = 0;

        /// \brief    Get Sensor Control Auto Exposure data.
        ///
        /// It should be called only if after any related stream (e.g. StereoImage, Webcam, etc.) was initiated.
        /// Gets Auto Exposure params for specific sensor.
        /// \param[out] oSensorsConrolParams     Auto Exposure parameters.
        /// \param[in] iSensorId    The sensor id.
        /// \param[in] iProjectorType,  specify the requested projector type by default - ePatterns.
        /// \return CInuError    Error code, InDev::eOK if operation successfully completed.
        virtual CInuError GetAutoExposureParams(CAutoExposureParams& oAutoExposureParams, uint16_t iSensorId, EProjectors iProjectorType = ePatterns) const = 0;

        /// \brief    Set Sensor Control Auto Exposure configuration.
        ///
        /// It should be called only if after any related stream (e.g. StereoImage, Webcam, etc.) was initiated.
        /// Sets Auto Exposure params for specific sensor.
        /// \param[in] iAutoExposureParams    New Auto Exposure parameters.
        /// \param[in] iSensorId    The sensor id.
        /// \param[in] iProjectorType,  specify the requested projector type by default - ePatterns.
        /// \return CInuError    Error code, InDev::eOK if operation successfully completed.
        virtual CInuError SetAutoExposureParams(const CAutoExposureParams& iAutoExposureParams, uint16_t iSensorId, EProjectors iProjectorType = ePatterns) = 0;

        /// \brief    Get EV (exposure value) compensation value range is between 2.0 to -2.0.
        ///
        /// It should be called only if after any related stream (e.g. StereoImage, Webcam, etc.) was initiated?
        /// This function will work only for specific sensors if the sensor doesn't support this functionality 
        /// a relevant error will be returned (what is this error code?).
        /// \param[in] iEvCompensation    compensation value range is between 2.0 to -2.0? ++ explanation
        /// \param[in] iSensorId    The sensor id.
        /// \return CInuError    Error code, InDev::eOK if operation successfully completed.
        virtual CInuError GetEvCompensation(float& oEvCompensation, uint16_t iSensorId) const = 0;
        
        /// \brief    Set EV (exposure value) compensation value range is between 2.0 to -2.0.
        ///
        /// It should be called only if after any related stream (e.g. StereoImage, Webcam, etc.) was initiated?
        /// This function will work only for specific sensors if the sensor doesn't support this functionality 
        /// a relevant error will be returned (what is this error code?).
        /// \param[in] iEvCompensation    compensation value range is between 2.0 to -2.0? ++ explanation
        /// \param[in] iSensorId    The sensor id.
        /// \return CInuError    Error code, InDev::eOK if operation successfully completed.
        virtual CInuError SetEvCompensation(float iEvCompensation, uint16_t iSensorId) = 0;

        /// \brief    Load Registers from input file.
        ///
        /// It should be called only if after the Device was initiated.
        /// The file format should be provided by Inuitive technical staff.
        /// \param[in] iFileName    Input file name provided by Inuitive.
        /// \return CInuError    Error code, InDev::eOK if operation successfully completed.
        virtual CInuError LoadRegistersConfigurationFile(std::string iFileName) const = 0;

        /// \brief		Get Calibration data information
        /// \param[out]  oOpticalData   Output optical data information
        /// \param[int  iCameraName   Optical data of which camera
        /// \param[int  iTemperature  Optical data of which temperature, in case of default the optical data of active calibration is returned
        /// \return CInuError   If InuSensor isn't initialized then eStateError is returned
        virtual CInuError GetCalibrationData(
            CCalibrationData& oOpticalData,
            uint32_t iChannelID = DEFAULT_CHANNEL_ID,
            int iTemperature = std::numeric_limits<int>::max()) const  = 0;

        /// \brief		Get Calibration folder name 
        /// \param[in, out]  ioCalibrationFolder   In case it is not empty then the clibration folder will be located at this path 
        /// \return CInuError   If InuSensor isn't initialized then eStateError is returned
        virtual CInuError GetCalibrationData(std::string& ioCalibrationDirName) const = 0;

        /// \brief		Set one of the assembled projectors' state
        ///
        /// \param[in]  iLevel : High - high power, Low low power, Off - projector off
        /// \param[in]  EProjectors - Projector name, eNumOfProjectors is illegal value
        /// \return CInuError
        virtual CInuError SetProjectorLevel(EProjectorLevel iLevel, EProjectors iProjectorID) const = 0;

        /// \brief		Get one of the assembled projectors' state
        ///
        /// \param[out]  iLevel : High - high power, Low low power, Off - projector off
        /// \param[out]  EProjectors - Projector name, eNumOfProjectors is illegal value
        /// \return CInuError
        virtual CInuError GetProjectorLevel(EProjectorLevel& oLevel, EProjectors iProjectorID) const = 0;

        /// \brief Record all frames that are delivered by the FW to the SDK
        /// 
        /// \param[in]  iDestinationDirectory - Destination directory for recording output. Send empty string to stop recording.
        /// \param[in]  iTemplateName - string which will be concatenate to output file name.
        /// \param[in]  iDuration - recording time in ms.
        /// \param[in]  iChannelIds - list of channels to be recorded, if the list is empty then all open channels will be recorded
        /// \param[in]  iFlatRecordingFormat - the structure of all recorded frames in file system. If false then each stream will have it's own folder.
        /// \return CInuError eOK indicates that request was successfully processed but it doesn't indicate that recording is completed
        virtual CInuError  Record(
            const std::string& iDestinationDirectory,
            const std::string& iTemplateName = std::string(),
            uint64_t iDuration = CBaseStream::RECORD_INFINITE,
            const std::vector<uint32_t>& iChannelIds = std::vector<uint32_t>(),
            bool iFlatRecordingFormat = false
        ) const = 0;
    
        /// \brief Record one frame that are delivered by the FW to the SDK 
        /// 
        /// \param[in]  iDestinationDirectory Destination directory for recording output. Send empty string to stop recording.
        /// \param[in]  iTemplateName string which will be concatenate to output file name.
        /// \param[in]  iFileNameIndex - File name index.
        /// \param[in]  iChannelIds - list of channels to be recorded, if the list is empty then all open channels will be recorded
        /// \param[in]  iFlatRecordingFormat - the structure of all recorded frames in file system. If false then each stream will have it's own folder.
        /// \return CInuError eOK indicates that request was successfully processed but it doesn't indicate that recording is completed
        virtual CInuError  Snapshot(
            const std::string& iDestinationDirectory,
            const std::string& iTemplateName = std::string(),
            uint64_t iFileNameIndex = CBaseStream::RECORD_INFINITE,
            const std::vector<uint32_t>& iChannelIds = std::vector<uint32_t>(),
            bool iFlatRecordingFormat = true ) const = 0;

        /// \brief    Load network from input file name.
        /// \param[in] iLoadParams    Loaded network parameters.
        /// \return InuDev::CInuError    Error code, InDev::eOK if operation successfully completed.
        virtual CInuError LoadCnnNetworks(const CCnnLoadParams& iLoadParams) = 0;

        /// \brief   Release all previously loaded CNN networks.
        /// \return InuDev::CInuError    Error code, InDev::eOK if operation successfully completed.
        virtual CInuError ReleaseCnnNetworks(void) = 0;

        /// \brief    GetDeviceTime
        ///
        /// Should be called only after the Device had initiated.
        /// \param[out] oTime  The value generally represents the number of seconds since 00:00 hours, Jan 1, 1970 UTC (i.e., the current unix timestamp).
        /// \return CInuError    Error code, InDev::eOK if operation successfully completed.
        virtual CInuError GetDeviceTime(uint64_t& oTime) const = 0;

        /// \brief    SetChannelCropping
        ///
        /// Set channel as "croppable" & define the cropping rectangle size and position.
        /// The position of the rectangle can be moved in runtime by calling the stream's API SetCroppingROI
        /// \param[in] iChannelId
        /// \param[in] iCropParams defines the size of the cropped rectangle and its position
        /// \return CInuError    Error code, InDev::eOK if operation successfully completed.
        virtual CInuError SetChannelCropping(uint32_t iChannelId, const CCropParams& iCropParams) const = 0;

        /// \brief    SetChannelDimensions
        ///
        /// Enables to change channel dimensions (not all channels supports this operation).
        /// Should be called only between Init() and Start() sensor.
        /// Dimensions width and height must be *16 
        /// \param[in] iChannelID The id of the output channel on which the scaling operation will affect.
        /// \param[in] iChannelDimensions The dimension of the actual data inside the output image after scaling.
        /// \return CInuError    Error code, InDev::eOK if operation successfully completed.
        virtual CInuError SetChannelDimensions(uint32_t iChannelID, const CChannelDimensions& iChannelDimensions) const = 0;

        /// \brief    Set Sensor Histograms ROI (AGC) data.
        ///
        /// It should be called only after the Device was started.
        /// Sets the sensor's histogram's ROIs.
        /// Each sensor has 3 histograms the first histogram in the vector will be used for Automatic Sensor Control
        /// At least one ROI should be provided
        /// \param[in] vector of histograms
        /// \param[in] iSensorId    The sensor id.
        /// \return CInuError    Error code, InDev::eOK if operation successfully completed.
        virtual CInuError SetSensorHistogramsROI(const std::vector<CROIParams>& iHistogramsROI, uint16_t iSensorId) const = 0;

        /// \brief    SetAlternateProjectorMode
        ///
        /// Specific API for projector toggle
        /// Should be called after the sensor had started, and before the IR/DEPTH channel is started after the sensor had started.
        /// \param[in] iAlternateModeEnable	AlternateMode Enable/Disable
        /// \param[in] iNumFramesPattern	Number of frames per Pattern mode
        /// \param[in] iNumFramesFlood		Number of frames per Flood mode
        /// \return CInuError    Error code, InDev::eOK if operation successfully completed.
        virtual CInuError SetAlternateProjectorMode(bool iAlternateModeEnable, uint32_t	iNumFramesPattern,  uint32_t	iNumFramesFlood) const = 0;

        /// \brief    GetAlternateProjectorMode
        ///
        /// Get specific API for projector toggle
        /// \param[out] oAlternateModeEnable	AlternateMode Enable/Disable
        /// \param[out] oNumFramesPattern		Number of frames per Pattern mode
        /// \param[out] oNumFramesFlood			Number of frames per Flood mode
        /// \return CInuError    Error code, InDev::eOK if operation successfully completed.
        virtual CInuError GetAlternateProjectorMode(bool& oAlternateModeEnable, uint32_t&	oNumFramesPattern, 	uint32_t&	oNumFramesFlood) const = 0;

        /// \brief    CalibrateImu
        ///
        /// Runs the process of IMU calibration based on recorded IMU data and updates configuration accordingly
        /// \param[in] iCsvPath	path for the file with the recorded IMU data
        /// if not provided the file will be searched and taken from the last recording directory
        /// \param[in] iYmlPath	path for the file with the IMU calibration
        /// if not provided the file will be taken from the connected sensor
        /// the calculated bias values will be saved to the provided YML if provided, if not it will be saved to the calibration directory
        /// \return CInuError    Error code, InDev::eOK if operation successfully completed.
        virtual CInuError CalibrateImu(const std::string& iCsvPath = std::string(), const std::string& iYmlPath = std::string()) = 0;
        
        /// \brief    StartNode
        ///
        /// Starts a HW Node
        /// \param[in] iNodeName The noded name
        /// \param[in] iRecursive True if all connected nodes should be started as well
        /// \return CInuError    Error code, InDev::eOK if operation successfully completed.
        virtual CInuError StartNode(const std::string& iNodeName, bool iRecursive = false) = 0;

        /// \brief    StopNode
        ///
        /// Stops a HW Node
        /// \param[in] iNodeName The noded name
        /// \param[in] iRecursive True if all connected nodes should be stoped as well
        /// \return CInuError    Error code, InDev::eOK if operation successfully completed.
        virtual CInuError StopNode(const std::string& iNodeName, bool iRecursive = false) = 0;

        /// \brief    Start Complex 
        ///
        /// This functions should be invoked after all streams are started in case of Complex graph
        /// \return CInuError    Error code, InDev::eOK if operation successfully completed.
        virtual CInuError StartComplex() = 0;

        /// \brief    Update Dpe parametrs
        ///
        /// \param[in] iParams  CDpeFunctionParams params
        /// \return CInuError   Error code, InDev::eOK if operation successfully completed.
        virtual CInuError UpdateDpeParams(const CDpeFunctionParams& iParams) = 0;

        /// \brief    Prototype of SupperFrame callback function which is used by the RegisterSuperFrame method.
        ///
        /// This function is invoked any time a supper frame is ready, or if an error occurs. 
        /// The callback function arguments are: received Supper frame and result code.
        using CallbackSupperFrameFunction = std::function<void(std::shared_ptr<CSuperFrame>, CInuError)>;

        /// \brief    Registration/De registration for receiving stream of Supper Frame (push)
        ///
        /// The provided callback function is called when a new supper frame is ready (non-blocking).
        /// It shall be called only after a Start() all streams participated in Supper Frame was is invoked but before any invocation of a Stop() 
        /// is invoked.
        /// \param[in] iCallback    Callback function which is invoked when a new supper frame is ready.
        ///                         Send nullptr to unregister for receiving frames.
        /// \param[in] iStreams  Streams vector participate in current SupperFrame.
        /// \param[in] iStrategy The frames synchronization strategy struct.
        /// \param[in] iTimeout  Callback is invoked if a timeout has elapsed even if no new frame is ready.
        /// \return CInuError    Error code, InDev::eOK if operation successfully completed.
        virtual CInuError RegisterSuperFrame(
            CallbackSupperFrameFunction iCallback,
            const std::vector<std::shared_ptr<CBaseStream>>& iStreams,
            const CFramesSyncStrategy& iStrategy,
            uint32_t iTimeout = CBaseStream::FPS_BASED_TIMEOUT
            ) = 0;

public:

    CInuSensor() {}
    };
}

#endif  // __INUSENSOR_H__
