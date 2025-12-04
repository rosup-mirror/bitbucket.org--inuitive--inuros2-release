
#ifndef __SENSORSTREAM_H__
#define __SENSORSTREAM_H__

#include "InuSensorExt.h"
#include "General/BaseStreamImp.h"
#include "ImageFrame.h"
#include "StreamsExport.h"

namespace InuDev
{
    class IMemoryPool;
    struct CControllerParams;
    struct CDeviceParamsImp;
    struct CSensorTemperatureParams;

    ////////////////////////////////////////////////////////////////////////
    /// \brief Extended stream which enables to inject buffers to NU3000 FW
    ///
    /// Role: Interface for buffers injection
    ///
    /// Responsibilities:
    ///      1. Knows how to forward requests to IAFSerivces that performs the operation.
    ///
    ////////////////////////////////////////////////////////////////////////
    class CSensorStreamImp : public CBaseStreamImp, public CBaseOutputStream
    {

    public:
        CSensorStreamImp(std::weak_ptr<CInuSensorImp> iSensor, CIpcMessage::ChannelIDType iChannelID)
            : CBaseStreamImp(iSensor, iChannelID)
        {}

        virtual ~CSensorStreamImp();

    public:

        virtual CInuError       Init() override;

        /// \brief Init() - Service initalization
        ///
        /// \param[in] params     parameters which are required in order to start the service
        ///
        /// \return InuDev::CInuError     one of Driver Errors (see in IAFExceptions.h)
        CInuError Init(CHwInformation& oHWInfo, const CDeviceParamsImp& iParams);
        virtual CInuError       Init(CHwInformation& oHWInfo,
            std::vector<CDpeParams>& oVecDpeParams,
            const CDeviceParamsImp& iParams,
            const CCnnLoadParams& iCnnLoadParams);
        virtual CInuError       Terminate() override;

        virtual CInuError       Start()  override;
        virtual CInuError       Start(std::map<uint32_t, CChannelControlParams>& ioParams, std::map<uint32_t, CChannelSize>& oChannelsSize);
        virtual CInuError		Start(std::map<uint32_t, CChannelSize>& oChannelsSize, CStartDeviceParamsExt& ioStartDeviceParams);

        virtual CInuError       Stop() override;
        virtual CInuError       GetChannel(uint32_t& oChannelID) override { return eChannelIDInvalid; }
        virtual CInuError       GetChannel(std::string& oChannelID) override { return eChannelIDInvalid; }

        /// \brief SetSensorRegister Sets a register value in a sensor
        ///
        /// \param[in]  iAddress register address
        /// \param[in]  iData new register value
        /// \param[in]  size data size
        /// \param[in]  SensorNumber sensor number numb
        /// \return CInuError
        virtual CInuError SetRegister(unsigned int iAddress, unsigned int iData, unsigned int size, ESensorName SensorNumber) const;

        /// \brief GetSensorRegister gets a register value from a sensor
        ///
        /// \param[in]  iAddress register address
        /// \param[out]  iData register value
        /// \param[in]  size data size
        /// \param[in]  SensorNumber sensor number numb
        /// \return CInuError
        virtual CInuError GetRegister(unsigned int iAddress, unsigned int &iData, unsigned int size, ESensorName SensorNumber) const;

        /// \brief SetSensorRegister Sets a register value in a sensor
        ///
        /// \param[in]  iAddress register address
        /// \param[in]  iData new register value
        /// \param[in]  size data size
        /// \param[in]  SensorNumber sensor number numb
        /// \return CInuError
        virtual CInuError SetI2CRegister(const CSensorI2CRegisterParams& iParams) const;

        /// \brief GetSensorRegister gets a register value from a sensor
        ///
        /// \param[in]  iAddress register address
        /// \param[out]  iData register value
        /// \param[in]  size data size
        /// \param[in]  SensorNumber sensor number numb
        /// \return CInuError
        virtual CInuError GetI2CRegister(CSensorI2CRegisterParams& ioParams) const;

        virtual CInuError SetSensorPhaseRegister(unsigned int iAddress, unsigned int iData, EPhaseNumber iPhase, unsigned int iSize, ESensorName iSensorNumber) const;

        /// \brief Sensor Load Registers from file
        ///
        /// \param[in]  iFileName file name containing registers values
        /// \param[in]  iVerify - if it is true then the function checks that load succeeds (by reading the value of each register) and
        ///                       then the loading time is increased.
        /// \return CInuError
        virtual CInuError LoadRegistersFromFile(const std::string &iFileName, bool iVerify) const;

        virtual CInuError Reset(bool iOnlyStream)  const;

        virtual CInuError GetSensorControlParams(std::map<uint16_t, CSensorControlParams>& ioParams) const;
        virtual CInuError GetSensorControlParams(CSensorControlParams& oParams, uint16_t iSensorID) const;
        virtual CInuError SetSensorControlParams(const CSensorControlParams& iParams, uint16_t iSensorID) const;
        virtual CInuError SetSensorHistogramsROI(const std::vector<CROIParams>& iHistogramsROI, uint16_t iSensorID) const;
        virtual CInuError GetAutoExposureParams(CAutoExposureParams& oAutoExposureParams, uint16_t iSensorId, EProjectors iProjectorType = ePatterns) const;
        virtual CInuError SetAutoExposureParams(const CAutoExposureParams& iAutoExposureParams, uint16_t iSensorId, EProjectors iProjectorType = ePatterns);
        virtual CInuError GetEvCompensation(float& oEvCompensation, uint16_t iSensorID) const;
        virtual CInuError SetEvCompensation(float iEvCompensation, uint16_t iSensorID);

        virtual CInuError SetAlternateProjectorMode(bool iAlternateModeEnable, uint32_t	iNumFramesPattern, uint32_t	iNumFramesFlood) const;
        virtual CInuError GetAlternateProjectorMode(bool& oAlternateModeEnable, uint32_t& oNumFramesPattern, uint32_t& oNumFramesFlood) const;
        virtual CInuError CalibrateImu(const std::string& iCsvPath, const std::string& iYmlPath);

        virtual CInuError ReadEeprom(std::vector<uint8_t>& oEepromData, uint32_t iSensorID) const;
        virtual CInuError WriteEeprom(const std::vector<uint8_t>& iEepromData, uint32_t iSensorID) const;

        virtual CInuError BindNodes(const std::string& iInputNodeName, const std::string& iOutputNodeName) const;

        virtual CInuError SetVisionProcParams(const CInuVisionProcParameterList& iProcParameterList, const std::string& iNodeName) const;
    
        virtual EStreamState State() const override { return EStreamState(mState); }

        virtual void              SetFrameTimeout(unsigned int iTimeout) override { mFrameTimeOut = iTimeout; }
        /// \brief    Loads a file containing target register settings
        /// \param[in] iFileName    file path.
        /// \return CInuError
        virtual CInuError LoadRegistersConfigurationFile(std::string iFileName) const;
        virtual CInuError GetCalibrationData(CCalibrationData& oOpticalData, uint32_t iChannleId, int iTemperature = std::numeric_limits<int>::max()) const;
        virtual CInuError GetCalibrationData(std::string& oCalibrationDirName) const;

        virtual CInuError StartFDK(const std::string& iFdkNodeName) const;
        virtual CInuError StopFDK(const std::string& iFdkNodeName) const;
        virtual CInuError ControlFDK(const unsigned char* iControlCommandBuffer, uint32_t iControlCommandBufferLen, const std::string& iFdkNodeName) const;

        virtual CInuError SetChannelDimensions(uint32_t iChannelID, const CChannelDimensions& iChannelDimensions) const;

        virtual bool InitStreamBeforeStartSensorAllowded() override { return true; }

        virtual CInuError GetFrame(std::shared_ptr<const CBaseFrame>& oFrame, unsigned int iTimeout = CBaseStream::FPS_BASED_TIMEOUT)
        {
            return eNotSupportedByCurrentModel;
        }

        virtual CInuError Register(CBaseStream::CallbackFunction iCallback, unsigned int iTimeout = CBaseStream::FPS_BASED_TIMEOUT)
        {
            return eNotSupportedByCurrentModel;
        }

        /// \brief    GetDeviceTime
        ///
        /// Should be called only after the sensor had started.
        /// \param[out] oTime  The value generally represents the number of seconds since 00:00 hours, Jan 1, 1970 UTC (i.e., the current unix timestamp).
        /// \return CInuError    Error code, InDev::eOK if operation successfully completed.
        virtual CInuError GetDeviceTime(uint64_t& oTime) const;

        /// \brief    SetInjectResolution
        ///
        /// Should be called only after the sensor had initialized and before it was started .
        /// \param[in] iStreamerName The Streamer Name on which the write operation will affect.
        /// \param[in] iChannelId
        /// \param[in] iChannelSize The size of the actual data inside the input image after writing.
        /// \return CInuError    Error code, InDev::eOK if operation successfully completed.
        virtual CInuError SetInjectResolution(const std::string& iStreamerName, const CChannelSize& iChannelSize);


        /// The position of the rectangle can be moved in runtime by calling the stream's API SetCroppingROI
        /// \param[in] iChannelId
        /// \param[in] iCropParams defines the size of the cropped rectangle and its position
        /// \return CInuError    Error code, InDev::eOK if operation successfully completed.
        virtual CInuError SetChannelCropping(uint32_t iChannelId, const CCropParams& iCropParams) const;

        // configure the trigger, can be called only before graph was finalize
        virtual CInuError ConfigurePWM(uint32_t iPwmId, uint32_t iTriggersPerSecond, uint32_t iTriggerLengthUs);

        // start/ stop pwm, can be called only after graph finalize & before graph delete
        virtual CInuError StartPWM(uint32_t iPwmId);
        virtual CInuError StopPWM(uint32_t iPwmId);

        virtual CInuError StartNode(const std::string& iNodeName, bool iRecursive = false);
        virtual CInuError StopNode(const std::string& iNodeName, bool iRecursive = false);

        virtual CInuError StartComplex();

        virtual const CBaseStream& GetStream() const override { return *this; }
        virtual CBaseStream& GetStream() override { return *this; }

        //CNN
        CInuError LoadCnnNetworks(const CCnnLoadParams& iLoadParams);
        CInuError ReleaseCnnNetworks(void);

        virtual CIpcMessage::EServiceType   GetServiceType() const override { return CIpcMessage::eSensor; }

        INUSTREAMS_API static CInuError SerializeInitParamsCommon(std::vector<InuDev::byte>& oBuffer, const CDeviceParamsImp& iParams, const CCnnLoadParams& iCnnLoadParams, ECameraName iSensorName, const uint32_t iVersionNumber, bool iRemote);
        INUSTREAMS_API static bool DeserializeInitParamsCommon(const std::vector<InuDev::byte>& iBuffer, InuDev::CDeviceParamsImp& oParams, CCnnLoadParams& oCnnLoadParams, ECameraName& iSensorName, const uint32_t iVersionNumber, const std::string& iSensorID, bool iRemote);

        INUSTREAMS_API static CInuError SerializeInitParamsExt(std::vector<byte>& oBuffer, const CDeviceParamsExt& iParams, const CCnnLoadParams& iCnnLoadParams, ECameraName iSensorName, const uint32_t iVersionNumber, bool iRemote);
        INUSTREAMS_API static bool DeserializeInitParamsExt(const std::vector<InuDev::byte>& iBuffer, CDeviceParamsExt& oParams, CCnnLoadParams& oCnnLoadParams, ECameraName& iSensorName, const uint32_t iVersionNumber, const std::string& iSensorID, bool iRemote);

        INUSTREAMS_API static void SerializeControllerParams(std::vector<byte>& oBuffer, const CControllerParams& iParams);
        INUSTREAMS_API static bool DeserializeControllerParams(const std::vector<InuDev::byte>& iBuffer, CControllerParams& oParams);

        // Deprecated - only for backward compatibility
        INUSTREAMS_API static void SerializeSensorTemperatureParams(std::vector<byte>& oBuffer, const CSensorTemperatureParams& iParams);
        INUSTREAMS_API static bool DeserializeSensorTemperatureParams(const std::vector<InuDev::byte>& iBuffer, CSensorTemperatureParams& oParams);

        INUSTREAMS_API static void SerializeSensorRegisterParams(std::vector<byte>& oBuffer, const CSensorRegisterParams& iParams);
        INUSTREAMS_API static bool DeserializeSensorRegisterParams(const std::vector<InuDev::byte>& iBuffer, CSensorRegisterParams& oParams);

        //Deprecate: these 2 functions should be remove when refactoring for removal of NU3000 will be done
        INUSTREAMS_API static CInuError SerializeInitParams(std::vector<byte>& oBuffer, const CDeviceParams& iParams, const CCnnLoadParams& iCnnLoadParams,ECameraName iSensorName, const uint32_t iVersionNumber, bool iRemote);
        INUSTREAMS_API static bool DeserializeInitParams(const std::vector<InuDev::byte>& iBuffer, CDeviceParams& oParams, CCnnLoadParams& oCnnLoadParams, ECameraName& iSensorName, const uint32_t iVersionNumber, const std::string& iSensorID, bool iRemote);

        INUSTREAMS_API static void SerializeSensorControlParams(std::vector<byte>& oBuffer, const CSensorControlParams& iParams, uint16_t& iSensorID, uint32_t iVersionNumber);
        INUSTREAMS_API static bool DeserializeSensorControlParams(const std::vector<InuDev::byte>& iBuffer, CSensorControlParams& oParams, uint16_t& iSensorID, uint32_t iVersionNumber);

        INUSTREAMS_API static void SerializeSensorControlParams(std::vector<InuDev::byte>& oBuffer, const std::map<uint16_t, CSensorControlParams>& iParams, uint32_t iVersionNumber);
        INUSTREAMS_API static bool DeserializeSensorControlParams(const std::vector<InuDev::byte>& iBuffer, std::map<uint16_t, CSensorControlParams>& ioParams, uint32_t iVersionNumber);

        INUSTREAMS_API static void SerializeROIParams(std::vector<InuDev::byte>& oBuffer, const std::vector<CROIParams>& iHistogramsROIs, uint16_t iSensorID, uint32_t iVersionNumber);
        INUSTREAMS_API static bool DeserializeROIParams(const std::vector<InuDev::byte>& iBuffer, std::vector<CROIParams>& oHistogramsROI, uint16_t& iSensorID, uint32_t iVersionNumber);

        INUSTREAMS_API static void SerializeAutoExposure(std::vector<byte>& oBuffer, const CAutoExposureParams& iParams,
            uint16_t  iSensorID, EProjectors iProjectorType, uint32_t iVersionNumber);
        INUSTREAMS_API static bool DeserializeAutoExposure(const std::vector<InuDev::byte>& iBuffer, CAutoExposureParams& oParams,
            uint16_t& oSensorID, EProjectors& oProjectorType, uint32_t iVersionNumber);

        INUSTREAMS_API static void SerializeCalibrationData(std::vector<byte>& oBuffer, const CCalibrationData& iParams, const uint32_t iVersionNumber);
        INUSTREAMS_API static bool DeserializeCalibrationData(const std::vector<InuDev::byte>& iBuffer, CCalibrationData& oParams, const uint32_t iVersionNumber);

        INUSTREAMS_API static void SerializeSensorI2CRegisterParams(std::vector<byte>& oBuffer, const CSensorI2CRegisterParams& iParams);
        INUSTREAMS_API static bool DeserializeSensorI2CRegisterParams(const std::vector<InuDev::byte>& iBuffer, CSensorI2CRegisterParams& oParams);

        INUSTREAMS_API static void SerializeInitParams(std::vector<InuDev::byte>& iBuffer, const std::map<uint32_t, CHwChannel>& iChannels, const std::map<uint32_t, CSensorParams>& iSensors, const std::map<std::string, CInjectorParams>& iInjectors, const std::vector<CDpeParams>& iVecDpeParams, uint32_t iVersionNumber);
        INUSTREAMS_API static bool DeserializeInitParams(const std::vector<InuDev::byte>& iBuffer, CHwInformation& iHWInfo, std::vector<CDpeParams>& oVecDpeParams, uint32_t iVersionNumber);

        INUSTREAMS_API static void SerializeHwInformation(std::vector<InuDev::byte>& oBuffer, const std::map<uint32_t, CHwChannel>& iChannels, const std::map<uint32_t, CSensorParams>& iSensors, const std::map<std::string, CInjectorParams>& iInjectors, uint32_t iVersionNumber);
        INUSTREAMS_API static bool DeserializeHwInformation(const std::vector<InuDev::byte>& iBuffer, size_t& iPos, CHwInformation& oHWInfo, uint32_t iVersionNumber);

        INUSTREAMS_API static void SerializeDpeParams(std::vector<InuDev::byte>& oBuffer, const std::vector<CDpeParams>& iVecDpeParams, const uint32_t iVersionNumber);
        INUSTREAMS_API static bool DeserializeDpeParams(const std::vector<InuDev::byte>& iBuffer, std::vector<CDpeParams>& oVecDpeParams, const uint32_t iVersionNumber);

        INUSTREAMS_API static void SerializeFdkControlCommandBuffer(std::vector<byte>& oBuffer, const unsigned char* iFdkControlCommandBuffer, uint32_t iFdkControlCommandBufferLen, const std::string& iFdkNodeName);
        INUSTREAMS_API static bool DeserializeFdkControlCommandBuffer(const std::vector<InuDev::byte>& iBuffer, std::vector<InuDev::byte>& oFdkControlCommandBuffer, std::string& oNodeFDK);

        INUSTREAMS_API static void SerializeChannelDimensions(std::vector<InuDev::byte>& oBuffer, uint32_t iChannelID, const CChannelDimensions& iParams);
        INUSTREAMS_API static bool DeserializeChannelDimensions(const std::vector<InuDev::byte>& iBuffer, uint32_t &oChannelID, CChannelDimensions& oParams);

        INUSTREAMS_API static void Serialize(std::vector<InuDev::byte>& oBuffer, uint32_t iChannelID, uint32_t iWidth, uint32_t iHeight, bool iKeepRatio);
        INUSTREAMS_API static bool Deserialize(const std::vector<InuDev::byte>& iBuffer, uint32_t &oChannelID, uint32_t& oWidth, uint32_t& oHeight, bool& oKeepRatio);

        INUSTREAMS_API static void SerializeTime(std::vector<InuDev::byte>& oBuffer, const uint64_t& iTime);
        INUSTREAMS_API static bool DeserializeTime(const std::vector<InuDev::byte>& iBuffer, uint64_t& oTime);

        INUSTREAMS_API static void SerializeChannelControlParams(std::vector<InuDev::byte>& oBuffer, const std::map<uint32_t, CChannelControlParams>& iParams, const uint32_t iVersionNumber);
        INUSTREAMS_API static bool DeserializeChannelControlParams(const std::vector<InuDev::byte>& iBuffer, std::map<uint32_t, CChannelControlParams>& iParams, const uint32_t iVersionNumber);

        INUSTREAMS_API static void SerializeStartDeviceParamsExt(std::vector<InuDev::byte>& oBuffer, const CStartDeviceParamsExt& iParams, const uint32_t iVersionNumber);
        INUSTREAMS_API static bool DeserializeStartDeviceParamsExt(const std::vector<InuDev::byte>& iBuffer, CStartDeviceParamsExt& oParams, const uint32_t iVersionNumber);

        INUSTREAMS_API static void SerializeChannelSize(std::vector<InuDev::byte>& oBuffer, const std::map<uint32_t, CChannelSize>& oChannelsSize);
        INUSTREAMS_API static bool DeserializeChannelSize(const std::vector<InuDev::byte>& iBuffer, std::map<uint32_t, CChannelSize>& oChannelsSize);

        INUSTREAMS_API static void SerializeInjectionChannelResolution(std::vector<InuDev::byte>& oBuffer, const std::map<std::string, CChannelSize>& oChannelsSize);
        INUSTREAMS_API static bool DeserializeInjectionChannelResolution(const std::vector<InuDev::byte>& iBuffer, std::map<std::string, CChannelSize>& oChannelsSize);

        INUSTREAMS_API static CInuError DeserializeLoadCnnNetworkParams(CCnnLoadParams& oParams, const std::vector<InuDev::byte>& iBuffer, size_t& iPos);
        INUSTREAMS_API static char* SerializeLoadCnnNetworkParams(std::vector<InuDev::byte>& oBuffer, const CCnnLoadParams& oParams, size_t iPos = 0);

        INUSTREAMS_API static CInuError DeserializeChangeActiveCalibrationPath(std::string& iCalibrationPath, const std::vector<InuDev::byte>& iBuffer, size_t& iPos);
        INUSTREAMS_API static bool SerializeChangeActiveCalibrationPath(std::vector<InuDev::byte>& oBuffer, std::string& oCalibrationPath, size_t iPos = 0);

        INUSTREAMS_API static void SerializeCropParams(std::vector<InuDev::byte>& oBuffer, uint32_t iChannelID, const CCropParams& iParams);
        INUSTREAMS_API static bool DeserializeCropParams(const std::vector<InuDev::byte>& iBuffer, uint32_t &oChannelID, CCropParams& oParams);

        INUSTREAMS_API static void SerializeConfigurePWM(std::vector<InuDev::byte>& oBuffer, uint32_t iPwmId, uint32_t iTriggersPerSecond, uint32_t iTriggerLengthUs);
        INUSTREAMS_API static bool DeserializeConfigurePWM(const std::vector<InuDev::byte>& iBuffer, uint32_t& oPwmId, uint32_t& oTriggersPerSecond, uint32_t& oTriggerLengthUs);

        INUSTREAMS_API static void SerializeStartPWM(std::vector<InuDev::byte>& oBuffer, uint32_t iPwmId);
        INUSTREAMS_API static bool DeserializeStartPWM(const std::vector<InuDev::byte>& iBuffer, uint32_t& oPwmId);

        INUSTREAMS_API static void SerializeStopPWM(std::vector<InuDev::byte>& oBuffer, uint32_t iPwmId);
        INUSTREAMS_API static bool DeserializeStopPWM(const std::vector<InuDev::byte>& iBuffer, uint32_t& oPwmId);

        INUSTREAMS_API static CInuError SerializeCalibrationDir(std::vector<unsigned char>& oSerialized, const std::string& iCalibrationDirName, bool iRemote);
        INUSTREAMS_API static CInuError DeSerializeCalibrationDir(
            std::string& ioCalibrationDirName, 
            const char* iBuffer, 
            uint32_t iBufferSize, 
            const std::string& iSensorID, 
            bool iRemote);

        INUSTREAMS_API static void SerializeAternateProjConfig(std::vector<InuDev::byte>& oBuffer,
            bool		iAlternateModeEnable,
            uint32_t	iNumFramesPattern,
            uint32_t	iNumFramesFlood,
            uint32_t	iVersionNumber);
        INUSTREAMS_API static bool DeserializeAternateProjConfig(const std::vector<InuDev::byte>& iBuffer,
            bool	& oAlternateModeEnable,
            uint32_t& oNumFramesPattern,
            uint32_t& oNumFramesFlood,
            uint32_t iVersionNumber);

        INUSTREAMS_API static void SerializeEepromData(
            std::vector<InuDev::byte>& iBuffer, 
            uint32_t iSensorId,
            const std::vector<uint8_t>& iEepromData
        );
        INUSTREAMS_API static bool DeserializeEepromData(
            const std::vector<InuDev::byte>& iBuffer,
            uint32_t& oSensorId,
            std::vector<uint8_t>& oEepromData
        );

        INUSTREAMS_API static void SerializeVisionProcParams(
            std::vector<InuDev::byte>& oBuffer,
            const CInuVisionProcParameterList& params,
            const std::string& iNodeName
        );
        INUSTREAMS_API static bool DeserializeVisionProcParams(
            const std::vector<InuDev::byte>& iBuffer,
            CInuVisionProcParameterList& params,
            std::string& iNodeName
        );

        INUSTREAMS_API static void SerializeNodes(
            std::vector<InuDev::byte>& oBuffer,
            const std::string& iInputNodeName,
            const std::string& iOutputNodeName
        );
        INUSTREAMS_API static bool DeserializeNodes(
            const std::vector<InuDev::byte>& iBuffer,
            std::string& iInputNodeName,
            std::string& iOutputNodeName
        );


        static bool DeserializeChannelControlParams(const std::vector<InuDev::byte>& iBuffer, size_t& ioPos, std::map<uint32_t, CChannelControlParams>& oParams, uint32_t iVersionNumber);
        static bool DeserializeDpeParams(const std::vector<InuDev::byte>& iBuffer, size_t& ioPos, std::vector<CDpeParams>& oVecDpeParams, uint32_t iVersionNumber);
        static bool DeserializeChannelSize(const std::vector<InuDev::byte>& oBuffer, size_t& ioPos, std::map<uint32_t, CChannelSize>& oChannelsSize);

        void UpdateChannelControlParams(CHwInformation& ioHwInfo, const std::map<uint32_t, CChannelControlParams>& iChannelControlParams);

    private:
        virtual CBaseFrameImp* CreateFrame() override { return nullptr; }
    };


    inline void CSensorStreamImp::UpdateChannelControlParams(CHwInformation& ioHwInfo, const std::map<uint32_t, CChannelControlParams>& iChannelControlParams)
    {
        for (const auto& ccp : iChannelControlParams)
        {
            ioHwInfo.mChannels[ccp.first].ChannelControlParams = ccp.second;
        }
    }
}

#endif // __SENSORSTREAM_H__

