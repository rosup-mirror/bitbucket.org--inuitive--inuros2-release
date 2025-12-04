/*
* File - InuSensorExt.h
*
* This file is part of the Inuitive SDK
*
* Copyright (C) 2014-2025 All rights reserved to Inuitive
*
*/

#ifndef __PROVIDEREXT_H__
#define __PROVIDEREXT_H__

#include "StreamsExport.h"
#include "InuSensor.h"

#include <limits>
#include <vector>

#if (defined(_MSC_VER) && (_MSC_VER <1700)) //Visual studio version before 2012
#pragma warning(disable:4482)
#endif

#ifndef MAX_PATH
#define MAX_PATH 260
#endif

namespace InuDev
{
    enum EPhaseNumber
    {
        ePhase0 = 0,
        ePhase1 = 1,
        ePhase2 = 2,
        ePhaseA = 0xA,
        ePhaseB = 0xB,
        ePhaseC = 0xC,
        ePhaseD = 0xD,
        ePhaseE = 0xE,
        ePhaseF = 0xF
    };

    enum ESensorName
    {
        eBoth = 2,
        eLeft = 3,
        eRight = 4
    };
    ///////////////////////////////////////////////////////////////////////
    /// \brief    All Projecting Modes
    ///////////////////////////////////////////////////////////////////////
    enum EProjectorMode
    {
        eDefault = 0,
        ePatternsProjecting = 1,
        eFloodProjecting = 2,
        eAlternateProjecting = 3
    };

    ////////////////////////////////////////////////////////////////////////////////////////////////////
    /// \brief  The Injection Types
    ////////////////////////////////////////////////////////////////////////////////////////////////////
    enum EInjectionType
    {
        eInjectionNone = 0,
        eInjectionUserDefine = 1,
        eInjection2IDVE = 2
    };

    ////////////////////////////////////////////////////////////////////////////////////////////////////
    /// \brief  Generate CCD (Chip Calibration Data) modes
    ////////////////////////////////////////////////////////////////////////////////////////////////////
    enum EGenerateCCD
    {
        eDefaultCCD = 0,   ///<  If CCD version was changed then new files will be created
        eForceCCD = 1,     ///<  Generate CCD files even if CCD version was not changed
        eIgnoreCCD = 2     ///<  Don't generate new CCD files
    };

    ///////////////////////////////////////////////////////////////////////
    /// \brief    CDpeParams parameters
    ///////////////////////////////////////////////////////////////////////
    struct CDpeParams
    {
        std::string fileName;
        uint32_t frameNum = -1;
    };

    ///////////////////////////////////////////////////////////////////////
    /// \brief    Device Start params
    ///////////////////////////////////////////////////////////////////////
    struct CStartDeviceParamsExt
    {
        /// \brief    The DPE parameters
        std::vector<CDpeParams> VecDpeParams;

        /// \brief    The Channel Control Params
        std::map<uint32_t, CChannelControlParams> ChannelControlParam;
    };

    struct CDeviceParamsExt : public CDeviceParams
    {
        bool                mIsSimulationMode = false;
        std::string         mSimulationInputFolder;

        /// \brief    if it is not empty then calibration data is loaded from this directory
        std::string         mCalibrationDirName;

        /// \brief     Injection type
        EInjectionType      mInjectionType = eInjectionNone;

        bool                mIsCalibrationMode = false;

        /// \brief    Boot path for bypass mode(Calibration).
        std::string         mBootPath;

        /// \brief    The path to FW's "hardware graph"
        std::string         mHwGraphXmlPath;

        /// \brief    Generate CCD (Chip Calibration Data) mode
        EGenerateCCD        mGenerateCCD = eDefaultCCD;

        CDeviceParamsExt(const CDeviceParams& iParams=CDeviceParams()) 
            : CDeviceParams(iParams)
        {
            // Empty
        }
    };

    typedef unsigned char byte;

    struct CSensorRegisterParams
    {
        ESensorName mSensorNumber;
        unsigned int mAddress;
        unsigned int mData;
        unsigned int mSize;
        bool mVerify;               // "true" - verify that the load operation succeeds (performance overhead)
        std::string mFileName;
    };

    struct CSensorI2CRegisterParams
    {
        unsigned int mI2CNumber;
        unsigned int mDeviceAddress;
        unsigned int mData;
        unsigned int mDataSize;
        unsigned int mRegAddress;
        unsigned int mRegAddressSize;

        CSensorI2CRegisterParams() :
            mI2CNumber(0), mDeviceAddress(0), mData(0), mDataSize(0), mRegAddress(0), mRegAddressSize(0) {}

        CSensorI2CRegisterParams(unsigned int iI2CNumber, unsigned int iDeviceAddress,
                                 unsigned int iData, unsigned int iDataSize,
                                 unsigned int iRegAddress, unsigned int iRegAddressSize) :
            mI2CNumber(iI2CNumber), mDeviceAddress(iDeviceAddress), mData(iData), mDataSize(iDataSize), mRegAddress(iRegAddress),mRegAddressSize(iRegAddressSize) {}
    };

    //////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
    ///                                                 VISION PROC DEFINITIONS

    /*VISION_PROCG_visionProcAlgTypeE*/
    enum EVisionProcAlgType
    {
        eBokeh,
        eBackgroundRemoval,
        eLowLightIsp,
        eAutoFraming,
        eFaceRec,
        eHandFig,
        eDepthEnhancer
    };

    /*VISION_PROCG_visionProcResolutionE*/
    enum EVisionProcResolution
    {
        e1080P,
        e4K
    };

    /*VISION_PROCG_visionProcCameraE*/
    enum EVisionProcCamera
    {
        eSingleCamera,
        eDualCamera
    };

    /*inu_vision_proc__parameter_list_t*/
    struct CInuVisionProcParameterList
    {
        EVisionProcAlgType algType;
        /*VISION_PROCG_bokehParamsT*/
        struct CVisionProcBokehParams
        {
            EVisionProcResolution visionProcResolution = e1080P;
            EVisionProcCamera visionProcCamera = eSingleCamera;
            float blurLevel = 0.0;
            bool depthOutput = 0.0;
            bool faceBoxDraw = false;// � If to draw the face box. Default false
            float faceSmoothFactor = float(0.1);// � Default 0.1
            uint32_t noFaceFramesToKeepBlur = 1000; // <- default to 1000
            bool multiFaceMode = false; // � default false. Indicates that the bokeh will be in multiface mode. (Future feature).
        } bokehParams;

        /*VISION_PROCG_backgroundRemovalParamsT*/
        struct CBackgroundRemovalParams
        {
            EVisionProcResolution visionProcResolution = e1080P;
            bool backgroundImage = false;
        }  backgroundRemovalParams;

        /*VISION_PROCG_lowLightIspParamsT*/
        struct CLowLightIspParams
        {
            EVisionProcResolution visionProcResolution = e1080P;
            int stride = 0;
        } lowLightIspParams;

        /*VISION_PROCG_autoFramingParamsT*/
        struct CAutoFramingParams
        {
            EVisionProcResolution visionProcResolution = e1080P;
            uint32_t maxZoom = 0;
            uint32_t trackingSpeed = 0;
            bool multiplePersonDetection = false;
        } autoFramingParams;
    };
    
    class CInjectionStream;
    class CImuStreamExt;
    class CSlamStreamExt;

    class CImageFrame;
    class CStereoImageFrame;
    class CFeaturesTrackingFrame;
    class CSlamFrame;

    ///////////////////////////////////////////////////////////////////////
    // Class: CInuSensorExt
    // Role: Creation of IAF Services which provide NU3000 extended data streams
    // Inherits:
    // Responsibilities:
    //      1. Implementation of Singleton design pattern
    //      2. Knows how to generate all kinds of IAF Services
    // Comments:
    ///////////////////////////////////////////////////////////////////////
    class CInuSensorExt  : public CInuSensor
    {

    public:
        virtual ~CInuSensorExt() {}

        /// \brief    Access to the Sensor object
        /// \param[in] iSensorID    InuService name to be connected
        /// \param[in] iIpAddress   IP address of the machine that executes InuService (in case of remote session)
        INUSTREAMS_API static std::shared_ptr<CInuSensorExt>  Create(
            const std::string& iServiceName = std::string(),
            const std::string& iIpAddress = std::string());

        // IAF Services
        virtual std::shared_ptr<CImuStreamExt>		CreateImuStreamExt(uint32_t iChannelID = DEFAULT_CHANNEL_ID) = 0;
        virtual std::shared_ptr<CInjectionStream>	CreateInjectionStream(const std::string& iStreamerName = std::string()) = 0;

        using CInuSensor::Start;

        using CInuSensor::Init;

        /// \brief    Service initialization.
        ///
        /// Invoked once before initialization of any other InuDev stream.
        /// After invoking Init method the sensor is still in low power consumption.
        /// This function will provide a map with all available HW channels on which a client application can receive streams of frames
        /// \param[out] oHWInfo    Developer should call the function with a new CHwInformation class and will recieved data upn the function return.
        /// \param[in] iParams    Initialized the sensor with these input parameters. It will be set to all assembled cameras.
        /// \return CInuError    Operation status which indicates on success or failure.
        virtual CInuError Init(CHwInformation& oHWInfo, const CDeviceParamsExt& iParams) = 0;

        /// \brief    Service initialization.
        ///
        /// Invoked once before initialization of any other InuDev stream.
        /// After invoking Init method the sensor is still in low power consumption.
        /// This function will provide a map with all available HW channels on which a client application can receive streams of frames
        /// \param[out] oHWInfo    Developer should call the function with a new CHwInformation class and will recieved data upn the function return.
        /// \param[out] oVecDpeParams	vector of DPE Params
        /// \param[in] iParams			Initialized the sensor with these input parameters. It will be set to all assembled cameras.
        /// \return CInuError			Operation status which indicates on success or failure.
        virtual CInuError Init(CHwInformation& oHWInfo,
            std::vector<CDpeParams>& oVecDpeParams,
            const CDeviceParamsExt& iParams = CDeviceParamsExt()) = 0;

        /// \brief    Service initialization.
        ///
        /// Invoked once before initialization of any other InuDev stream.
        /// After invoking Init method the sensor is still in low power consumption.
        /// This function will provide a map with all available HW channels on which a client application can receive streams of frames
        /// \param[out] oHWInfo    Developer should call the function with a new CHwInformation class and will recieved data upn the function return.
        /// \param[in] iParams    Initialized the sensor with these input parameters. It will be set to all assembled cameras.
        /// \param[in] iCnnParams  CNN network. The service will load the specified CNN network in parallel while InuSensor is Initialized & Startarted to reduce CNN loading time.
        /// \return CInuError    Operation status which indicates on success or failure.
        virtual CInuError Init(CHwInformation& oHWInfo, const CDeviceParamsExt& iParams, const CCnnLoadParams& iCnnParams) = 0;

        /// \brief    Start acquisition of frames.
        ///
        /// Shall be invoked only after the service is successfully initialized and before any request
        /// \param[in out] iStartParams    Initialized the sensor with these ChannelsParams per channel and DPE params, and return real params from the server.
        /// \param[out] oChannelsSize    - Image size that is provided by the this sensor [Width,Height] according to channelID.
        /// \return CInuError    Operation status.
        virtual CInuError Start(std::map<uint32_t, CChannelSize>& oChannelsSize, CStartDeviceParamsExt& ioStartParams) = 0;

        //Allow setting individual camera settings.

        /// \brief SetSensorRegister Sets a register value in a sensor
        ///
        /// \param[in]  iAddress register address
        /// \param[in]  iData new register value
        /// \param[in]  size data size
        /// \param[in]  SensorNumber sensor number numb
        /// \return CInuError
        virtual CInuError SetSensorRegister(unsigned int iAddress, unsigned int iData, unsigned int size, ESensorName SensorNumber) const  = 0;

        /// \brief GetSensorRegister gets a register value from a sensor
        ///
        /// \param[in]  iAddress register address
        /// \param[out]  iData register value
        /// \param[in]  size data size
        /// \param[in]  SensorNumber sensor number numb
        /// \return CInuError
        virtual CInuError GetSensorRegister(unsigned int iAddress, unsigned int &iData, unsigned int size, ESensorName SensorNumber) const  = 0;

        /// \brief SetI2CRegister Sets a register value in the firmware
        /// \param[in]  iAddress register address
        /// \return CInuError
        virtual CInuError SetI2CRegister(const CSensorI2CRegisterParams& iParams) const  = 0;

        /// \brief GetI2CRegister Gets a register value from the firmware
        /// \param[in,out]  iAddress register address
        /// \return CInuError
        virtual CInuError GetI2CRegister(CSensorI2CRegisterParams& ioParams) const  = 0;

        /// \brief Sensor Load Registers from file
        ///
        /// \param[in]  iFileName file name containing registers values
        /// \param[in]  iVerify - if it is true then the function checks that load succeeds (by reading the value of each register) and
        ///                       then the loading time is increased.
        /// \return CInuError
        virtual CInuError LoadSensorRegistersFromFile(const std::string &iFileName, bool iVerify) const  = 0;

        virtual CInuError LoadRegistersFromFile(const std::string &iFileName, bool iVerify) const = 0;

        virtual CInuError SetPhaseRegister(unsigned int iAddress, unsigned int iData, EPhaseNumber iPhase) const = 0;
        virtual CInuError SetSensorPhaseRegister(unsigned int iAddress, unsigned int iData, EPhaseNumber iPhase, unsigned int iSize, ESensorName iSensorNumber) const = 0;

        /// \brief SetRegister Sets a register value in the firmware
        /// \param[in]  iAddress register address
        /// \param[in]  iData new register value
        /// \return CInuError
        virtual CInuError SetRegister(unsigned int iAddress, unsigned int iData) const  = 0;

        /// \brief GetRegister Gets a register value from the firmware
        /// \param[in,out]  iAddress register address
        /// \param[out]  iData register value
        /// \return CInuError
        virtual CInuError GetRegister(unsigned int iAddress, unsigned int &iData) const  = 0;

        /// \brief Load Registers from file
        /// \param[in]  iFileName file name containing registers values
        /// \param[in]  iVerify - if it is true then the function checks that load succeeds (by reading the value of each register) and
        ///                       then the loading time is increased.
        /// \return CInuError
        virtual CInuError LoadControlRegistersFromFile(const std::string &iFileName, bool iVerify) const = 0;

        /// \brief    Reload persistent configurable parameters
        /// \param[in] iClient    reload for client (IAFClient).
        /// \param[in] iServer    reload for server (IAFServer).
        /// \return CInuError
        virtual CInuError ReloadConfiguration(bool iClient, bool iServer) = 0;

        /// \brief    Show (in log file) statistics data which is collected by the FW
        /// \return CInuError
        virtual CInuError ShowStatistics() = 0;

        /// \brief    Returns extended state of CBaseStream which is special to CInuSensorExt object
        virtual ESensorState GetState() const = 0;

        /// \brief    Write buffer to General Purpose service.
        ///
        /// This function is used to "Control" FDK function node.
        /// The caller application should know how to pack the data so it will be successfully interpreted by the service.
        /// \param[in] iBuffer    Transfered data.
        /// \param[in,out] iBufferLen    Transferred buffer length.
        /// \param[in,out] iFdkNodeName  Transferred FDK node name.
        /// \return InuDev::CInuError     Error code, InDev::eOK if operation successfully completed.
        virtual CInuError ControlFDK(const unsigned char* iControlCommandBuffer, uint32_t iControlCommandBufferLen, const std::string& iFdkNodeName) const = 0;

        /// \brief    SetInjectResolution
        ///
        /// Should be called only after the sensor had initialized and before it was started.
        /// \param[in] iStreamerName The Streamer Name on which the write operation will affect.
        /// \param[in] iChannelSize The size of the actual data inside the input image after writing.
        /// \return CInuError    Error code, InDev::eOK if operation successfully completed.
        virtual CInuError SetInjectResolution(const std::string& iStreamerName,	const CChannelSize& iChannelSize) = 0;

        /// \brief    ConfigurePWM
        ///
        /// Should be called only after the sensor had initialized and before it was started.
        /// \param[in] iPwmId the pwm component id.
        /// \param[in] iTriggersPerSecond number of triggers per second.
        /// \param[in] iTriggerLengthUs the trigger length in microseconds.
        /// \return CInuError    Error code, InDev::eOK if operation successfully completed.
        virtual CInuError ConfigurePWM(uint32_t iPwmId, uint32_t iTriggersPerSecond, uint32_t iTriggerLengthUs) = 0;

        /// \brief    StartPWM
        ///
        /// Should be called only after the sensor had started.
        /// \param[in] iPwmId the pwm component id.
        /// \return CInuError    Error code, InDev::eOK if operation successfully completed.
        virtual CInuError StartPWM(uint32_t iPwmId) = 0;

        /// \brief    StopPWM
        ///
        /// Should be called only after the sensor had started.
        /// \param[in] iPwmId the pwm component id.
        /// \return CInuError    Error code, InDev::eOK if operation successfully completed.
        virtual CInuError StopPWM(uint32_t iPwmId) = 0;

        /// \brief    SetVisionProcParams
        ///
        /// SetVisionProcParams
        /// \param[in] iProcParameterList - Process Parameters List
        /// \param[in opt] iNodeName - Node Name in grapth
        /// \return CInuError    Error code, InDev::eOK if operation successfully completed.
        virtual CInuError SetVisionProcParams(const CInuVisionProcParameterList& iProcParameterList, const std::string& iNodeName) const = 0;

        /// \brief    ReadEeprom
        ///
        /// Reads from EEPROM
        /// \param[out] oEepromData will be populated with the data that was read from the EEPROM
        /// \return CInuError    Error code, InDev::eOK if operation successfully completed.
        virtual CInuError ReadEeprom(std::vector<uint8_t>& oEepromData, uint32_t iSensorId) = 0;

        /// \brief    WriteEeprom
        ///
        /// Reads from EEPROM
        /// \param[in] iEepromData will set the data that was write to the EEPROM
        /// \return CInuError    Error code, InDev::eOK if operation successfully completed.
        virtual CInuError WriteEeprom(const std::vector<uint8_t>& iEepromData, uint32_t iSensorId) = 0;

        /// \brief    BindNodes
        ///
        /// Bind 2 nodes 
        /// \param[in] iInputNodeName - Input node name
        /// \param[in] iOutputNodeName - Ouput node name
        /// \return CInuError    Error code, InDev::eOK if operation successfully completed.
        virtual CInuError BindNodes(const std::string& iInputNodeName, const std::string& iOutputNodeName) = 0;

        /// \brief    InjectStereoImage2DepthStream
        ///
        /// Inject Stereo ImageFrame file to Depth stream
        /// \param[in] iFramePath - Stereo Image Frame path
        /// \param[out] oDepthFrame - Depth frame
        /// \return CInuError    Error code, InDev::eOK if operation successfully completed.
        virtual CInuError InjectStereoImage2DepthStream(
            const std::string& iFramePath,
            std::shared_ptr<const CImageFrame>& oDepthFrame
        ) = 0;

        /// \brief    InjectStereoImage2StereoStream
        ///
        /// Inject Stereo ImageFrame file to Stereo stream
        /// \param[in] iFramePath - Stereo Image Frame path
        /// \param[out] oStereoFrame - Stereo frame
        /// \return CInuError    Error code, InDev::eOK if operation successfully completed.
        virtual CInuError  InjectStereoImage2StereoStream(
            const std::string& iFramePath,
            std::shared_ptr<const CStereoImageFrame>& oStereoFrame
        ) = 0;

        /// \brief    InjectTrackingImage2TrackingStream
        ///
        /// Inject Tracking ImageFrame file to Tracking stream
        /// \param[in] iFramePath - Tracking Image Frame path
        /// \param[out] oTracingFrame - Tracking Image frame
        /// \return CInuError    Error code, InDev::eOK if operation successfully completed.
        virtual CInuError  InjectTrackingImage2TrackingStream(
            const std::string& iFramePath,
            std::shared_ptr<const CImageFrame>& oTracingFrame
        ) = 0;

        /// \brief    InjectTrackingImage2FeaturesTrackingStream
        ///
        /// Inject Tracking ImageFrame file to Features Tracking stream
        /// \param[in] iFramePath - Tracking Image Frame path
        /// \param[out] oFeaturesTrackingFrame - Features Tracking frame
        /// \return CInuError    Error code, InDev::eOK if operation successfully completed.
        virtual CInuError  InjectTrackingImage2FeaturesTrackingStream(
            const std::string& iFramePath,
            std::shared_ptr<const CFeaturesTrackingFrame>& oFeaturesTrackingFrame
        ) = 0;

        /// \brief    InjectTrackingImage2SlamStream
        ///
        /// Inject Tracking ImageFrame file to Slam stream
        /// \param[in] iFramePath - Tracking Image Frame path
        /// \param[out] oSlamFrame - Slam frame
        /// \return CInuError    Error code, InDev::eOK if operation successfully completed.
        virtual CInuError  InjectTrackingImage2SlamStream(
            const std::string& iFramePath,
            std::shared_ptr<const CSlamFrame>& oSlamFrame
        ) = 0;

        /// \brief    InjectStereImage2DepthStream
        ///
        /// Inject Stereo Image Frame file to Depth stream
        /// \param[in] iWidth - frame width
        /// \param[in] iHeight - frame height
        /// \param[in] iBytesPerPixel - bytes per pixel
        /// \param[in] iData - poiner to data buffer
        /// \param[out] oDepthFrame - Depth frame
        /// \return CInuError    Error code, InDev::eOK if operation successfully completed.
        virtual CInuError InjectStereoImage2DepthStream(
            uint32_t iWidth,
            uint32_t iHeight,
            uint32_t iBytesPerPixel,
            const unsigned char* iData,
            std::shared_ptr<const CImageFrame>& oDepthFrame
        ) = 0;

        /// \brief    InjectStereoImage2StereoStream
        ///
        /// Inject Stereo Image Frame file to Stereo stream
        /// \param[in] iWidth - frame width
        /// \param[in] iHeight - frame height
        /// \param[in] iBytesPerPixel - bytes per pixel
        /// \param[in] iData - poiner to data buffer
        /// \param[out] oStereoFrame - Stereo Image frame
        /// \return CInuError    Error code, InDev::eOK if operation successfully completed.
        virtual CInuError  InjectStereoImage2StereoStream(
            uint32_t iWidth,
            uint32_t iHeight,
            uint32_t iBytesPerPixel,
            const unsigned char* iData,
            std::shared_ptr<const CStereoImageFrame>& oStereoFrame
        ) = 0;

        /// \brief    InjectTrackingImage2TrackingStream
        ///
        /// Inject Tracking Image Frame file to Stereo stream
        /// \param[in] iWidth - frame width
        /// \param[in] iHeight - frame height
        /// \param[in] iBytesPerPixel - bytes per pixel
        /// \param[in] iData - poiner to data buffer
        /// \param[out] oTrackingFrame - Tracking Image  frame
        /// \return CInuError    Error code, InDev::eOK if operation successfully completed.
        virtual CInuError  InjectTrackingImage2TrackingStream(
            uint32_t iWidth,
            uint32_t iHeight,
            uint32_t iBytesPerPixel,
            const unsigned char* iData,
            std::shared_ptr<const CImageFrame>& oTrackingFrame
        ) = 0;

        /// \brief    InjectTrackingImage2FeaturesTrackingStream
        ///
        /// Inject Tracking Image Frame file to Stereo stream
        /// \param[in] iWidth - frame width
        /// \param[in] iHeight - frame height
        /// \param[in] iBytesPerPixel - bytes per pixel
        /// \param[in] iData - poiner to data buffer
        /// \param[out] oFeaturesTrackingFrame - Tracking Image  frame
        /// \return CInuError    Error code, InDev::eOK if operation successfully completed.
        virtual CInuError  InjectTrackingImage2FeaturesTrackingStream(
            uint32_t iWidth,
            uint32_t iHeight,
            uint32_t iBytesPerPixel,
            const unsigned char* iData,
            std::shared_ptr<const CFeaturesTrackingFrame>& oFeaturesTrackingFrame
        ) = 0;

        /// \brief    InjectTrackingImage2SlamStream
        ///
        /// Inject Tracking Image Frame file to Stereo stream
        /// \param[in] iWidth - frame width
        /// \param[in] iHeight - frame height
        /// \param[in] iBytesPerPixel - bytes per pixel
        /// \param[in] iData - poiner to data buffer
        /// \param[out] oSlamFrame - Slam  frame
        /// \return CInuError    Error code, InDev::eOK if operation successfully completed.
        virtual CInuError  InjectTrackingImage2SlamStream(
            uint32_t iWidth,
            uint32_t iHeight,
            uint32_t iBytesPerPixel,
            const unsigned char* iData,
            std::shared_ptr<const CSlamFrame>& oSlamFrame
        ) = 0;

        /// \brief    Flash Dynamic Calibration data 
        ///
        /// Flash calibration data that is generated dynamically and not in production process
        /// \param[in] iCalibrationFolder - Path to the calibration folder
        /// \param[in] iCode - Private code that protect this function from wrong invocation. 
        /// \param[in] iFlashWaitTime - Timeout in seconds. 
        /// \return CInuError    Error code, InDev::eOK if operation successfully completed.
        virtual CInuError  FlashCalibration(const std::string& iCalibrationFolder, const std::string& iCode, uint32_t iFlashWaitTime = FLASH_WAIT_TIME) const = 0;

        /// \brief    Erase Dynamic Calibration data 
        ///
        /// Erase calibration data that is stored on flash
        /// \param[in] iCode - Private code that protect this function from wrong invocation. 
        /// \return CInuError    Error code, InDev::eOK if operation successfully completed.
        virtual CInuError  EraseCalibration(const std::string& iCode) const = 0;

    protected:
        CInuSensorExt() {}
    };

}

#endif // __PROVIDEREXT_H__
