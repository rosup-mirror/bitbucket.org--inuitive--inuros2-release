/*
 * File - Provider.h
 *
 * This file is part of Inuitive API Framework  and it contains declaration of class CInuSensor.
 *
 */

#ifndef __PROVIDER_H__
#define __PROVIDER_H__

#include "InuSensorExt.h"
#include "ControllerStreamImp.h"
#include "SensorStreamImp.h"
#include "InjectFrame2Stream.h"
#include "SuperFrame/SuperFrameBuilder.h"

#include "IPC/IpcClient.h"
#include "Logger.h"

#include <string>
#include <map>
#include <memory>
#include <vector>
#include "General/BaseStreamImp.h"

#ifdef _MSC_VER
#pragma warning(disable: 4251)
#if (_MSC_VER < 1700)
 //Visual studio version before 2012
#pragma warning(disable:4482)
#endif
#endif

namespace InuDev
{
    class CDepthStream;
    class CStereoImageStream;
    class CFeaturesTrackingStream;
    class CSlamStream;
    class CFeaturesTrackingStream;
    class CInjectionStream;
    class CPointCloudStream;
    class CPointCloudFrame;

    enum EStructType 
    {
        eBase = 0,
        eExtended = 1,
    };

    //CDummy Frame
    class CDummy : public CBaseFrameImp, public CBaseFrame
    {
    public:
        virtual CBaseFrameImp* Clone(bool iDeepCopy=true) const override
        {
            return new CDummy(*this);
        }

        virtual CBaseFrameImp& Assignment( const CBaseFrameImp& iInput ) override
        {
            return operator=((const CDummy&)iInput);
        }

        virtual const CBaseFrame& GetFrame() const override { return *this; }
        virtual CBaseFrame& GetFrame() override { return *this; }

        virtual void Serialize( std::vector<InuDev::byte>& oBuffer, ESerializationType iSerializationType, uint32_t iVersionNumber) const override
        {

        }

        virtual size_t Deserialize( const std::vector<InuDev::byte>& iBuffer, CSerializationParams& iSerializationParams) override
        {
            return 0;
        }
    };
    /// ///////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
    /// </summary>

    struct CDeviceParamsImp : public CDeviceParamsExt
    {
        EStructType mStructType; //indicate whether it is in the longer or shorter version. 0 - base, 1 - extended

        CDeviceParamsImp() : CDeviceParamsExt(), mStructType(eBase) {}

        CDeviceParamsImp(CDeviceParams iSensorParams) : CDeviceParamsExt(iSensorParams), mStructType(eBase)
        {
            FPS = iSensorParams.FPS;
            SensorRes = iSensorParams.SensorRes;
            GraphXmlPath = iSensorParams.GraphXmlPath;
            ComplexGraphYamlPath = iSensorParams.ComplexGraphYamlPath;
            UartPortName = iSensorParams.UartPortName;
        }

        CDeviceParamsImp(CDeviceParamsExt iSensorParamsExt) : mStructType(eExtended)
        {
            mIsSimulationMode = iSensorParamsExt.mIsSimulationMode;
            mSimulationInputFolder = iSensorParamsExt.mSimulationInputFolder;
            mCalibrationDirName = iSensorParamsExt.mCalibrationDirName;
            mInjectionType = iSensorParamsExt.mInjectionType;
            mIsCalibrationMode = iSensorParamsExt.mIsCalibrationMode;
            mBootPath = iSensorParamsExt.mBootPath;
            mHwGraphXmlPath = iSensorParamsExt.mHwGraphXmlPath;
            mGenerateCCD = iSensorParamsExt.mGenerateCCD;

            FPS = iSensorParamsExt.FPS;
            SensorRes = iSensorParamsExt.SensorRes;
            GraphXmlPath = iSensorParamsExt.GraphXmlPath;
            ComplexGraphYamlPath = iSensorParamsExt.ComplexGraphYamlPath;
            UartPortName = iSensorParamsExt.UartPortName;
        }

        CDeviceParamsImp(const CDeviceParamsImp& iSensorParams)
        {
            mIsSimulationMode = iSensorParams.mIsSimulationMode;
            mSimulationInputFolder = iSensorParams.mSimulationInputFolder;
            mCalibrationDirName = iSensorParams.mCalibrationDirName;
            mInjectionType = iSensorParams.mInjectionType;
            mIsCalibrationMode = iSensorParams.mIsCalibrationMode;
            mBootPath = iSensorParams.mBootPath;

            FPS = iSensorParams.FPS;
            SensorRes = iSensorParams.SensorRes;
            GraphXmlPath = iSensorParams.GraphXmlPath;
            ComplexGraphYamlPath = iSensorParams.ComplexGraphYamlPath;
            UartPortName = iSensorParams.UartPortName;
            mHwGraphXmlPath = iSensorParams.mHwGraphXmlPath;
            mGenerateCCD = iSensorParams.mGenerateCCD;

            mStructType = iSensorParams.mStructType;
        }
    };

    ////////////////////////////////////////////////////////////////////////
    /// \brief    Creates and provides NUI streams objects.
    ///
    /// Role: Singleton object which generates NUI streams objects.
    ///
    /// Responsibilities:
    //      1. Implementation of Singleton design pattern
    //      2. Knows how to generate all kinds of IAF Streams
    ///
    ////////////////////////////////////////////////////////////////////////
    class CInuSensorImp : public CBaseStreamImp, public CInuSensorExt
    {
        friend class CDeleter;

    public:
        virtual ~CInuSensorImp();

        static std::shared_ptr<CInuSensorImp>  Create(const std::string& iServiceName = std::string(), const std::string& iIpAddress = std::string());

        virtual CInuError  Connect() override;
        virtual CInuError  Disconnect(bool iDisconnectUsb = false) override;

        //InuSensor
        virtual CInuError  Init() override;
        virtual CInuError  Init(CHwInformation& oHWInfo, const CDeviceParams& iParams = CDeviceParams(), const CCnnLoadParams& iCnnParams = CCnnLoadParams()) override;

        //InuSensorExt
        virtual CInuError  Init(CHwInformation& oHWInfo, const CDeviceParamsExt& iParams) override;
        virtual CInuError  Init(CHwInformation& oHWInfo, const CDeviceParamsExt& iSensorParams, const CCnnLoadParams& iCnnParams) override;
        virtual CInuError  Init(CHwInformation& oHWInfo, std::vector<CDpeParams>& oVecDpeParams, const CDeviceParamsExt& iParams = CDeviceParamsExt()) override;

        virtual CInuError  Start() override;
        virtual CInuError  Start(std::map<uint32_t, CChannelSize>& oChannelsSize, std::map<uint32_t, CChannelControlParams>& ioParams) override;
        virtual CInuError  Start(std::map<uint32_t, CChannelSize>& oChannelsSize, CStartDeviceParamsExt& ioStartDeviceParams) override;

        virtual CInuError  Stop() override;

        virtual CInuError  Terminate() override;

        virtual CInuError  Register(CallbackFunction iCallback) override;

        virtual CInuError  SetProjectorLevel(EProjectorLevel iLevel, EProjectors iProjector) const override;
        virtual CInuError  GetProjectorLevel(EProjectorLevel& oLevel, EProjectors iProjector) const override;

        virtual CIpcMessage::EServiceType   GetServiceType() const override;

        virtual ESensorState GetState() const override;

        virtual EConnectionState GetConnectionState() const override;

        virtual std::shared_ptr<CDepthStream> CreateDepthStream(uint32_t iChannelID = DEFAULT_CHANNEL_ID) override;
        virtual std::shared_ptr<CStereoImageStream> CreateStereoImageStream(uint32_t iChannelID = DEFAULT_CHANNEL_ID) override;
        virtual std::shared_ptr<CImageStream> CreateImageStream(uint32_t iChannelID = DEFAULT_CHANNEL_ID) override;
        virtual std::shared_ptr<CImuStream> CreateImuStream(uint32_t iChannelID = DEFAULT_CHANNEL_ID) override;
        virtual std::shared_ptr<CUserDefinedStream> CreateUserDefinedStream(const std::string& iChannelName = std::string()) override;
        virtual std::shared_ptr<CFeaturesTrackingStream> CreateFeaturesTrackingStream(uint32_t iChannelID = DEFAULT_CHANNEL_ID) override;
        virtual std::shared_ptr<CSlamStream> CreateSlamStream(uint32_t iChannelID = DEFAULT_CHANNEL_ID) override;
        virtual std::shared_ptr<CCnnAppStream> CreateCnnAppStream(uint32_t iChannelID = DEFAULT_CHANNEL_ID, const std::string& iStreamerOut = std::string()) override;
        virtual std::shared_ptr<CCnnAppStream> CreateCnnAppStream(const std::string& iStreamerOut) override;
        virtual std::shared_ptr<CCnnStream>  CreateCnnStream(const std::string& iStreamerName = std::string()) override;
        virtual std::shared_ptr<CImuStreamExt> CreateImuStreamExt(uint32_t iChannelID = DEFAULT_CHANNEL_ID) override;
        virtual std::shared_ptr<CPointCloudStream> CreatePointCloudStream(uint32_t iChannelID = DEFAULT_CHANNEL_ID) override;
        virtual std::shared_ptr<CInjectionStream> CreateInjectionStream(const std::string& iStreamerName)  override;
        virtual std::shared_ptr<CHistogramStream> CreateHistogramStream(uint32_t iSensorID)   override;
        virtual std::shared_ptr<CTemperaturesStream> CreateTemperaturesStream(uint32_t iSensorID)   override;
        virtual std::shared_ptr<CImageRegisteredStream> CreateImageRegisteredStream(
            uint32_t iImageStreamChannelID = DEFAULT_CHANNEL_ID, 
            uint32_t iRegStreamChannelID = DEFAULT_CHANNEL_ID
        ) override;

        virtual const CBaseStream& GetStream() const override { return mSensorStream->GetStream();}
        virtual CBaseStream& GetStream() override { return mSensorStream->GetStream();}

        //////////////////////////////////////////////////////////////////////////
        //Sensor interface

        virtual CInuError SetSensorRegister(unsigned int iAddress, unsigned int iData, unsigned int size, ESensorName SensorNumber) const  override;

        virtual CInuError GetSensorRegister(unsigned int iAddress, unsigned int& iData, unsigned int size, ESensorName SensorNumber) const  override;

        virtual CInuError SetI2CRegister(const CSensorI2CRegisterParams& iParams) const override;

        virtual CInuError GetI2CRegister(CSensorI2CRegisterParams& ioParams) const override;

        virtual CInuError LoadSensorRegistersFromFile(const std::string& iFileName, bool iVerify) const override;

        virtual CInuError LoadRegistersFromFile(const std::string& iFileName, bool iVerify) const override;

        virtual CInuError SetSensorControlParams(const CSensorControlParams& iSensorsConrolParams, uint16_t iSensorId) const override;

        virtual CInuError GetSensorControlParams(std::map< uint16_t, CSensorControlParams >& oSensorsConrolParams) const override;

        virtual CInuError GetSensorControlParams(CSensorControlParams& oSensorsConrolParams, uint16_t iSensorId) const override;

        virtual CInuError GetEvCompensation(float& oEvCompensation, uint16_t iSensorId) const override;

        virtual CInuError SetEvCompensation(float iEvCompensation, uint16_t iSensorId) override;

        virtual CInuError SetSensorHistogramsROI(const std::vector<CROIParams>& iHistogramsROI, uint16_t iSensorId) const override;

        virtual CInuError SetAlternateProjectorMode(
            bool		iAlternateModeEnable,
            uint32_t	iNumFramesPattern,
            uint32_t	iNumFramesFlood) const override;

        virtual CInuError GetAlternateProjectorMode(
            bool& oAlternateModeEnable,
            uint32_t& oNumFramesPattern,
            uint32_t& oNumFramesFlood) const override;

        virtual CInuError CalibrateImu(const std::string& iCsvPath = std::string(), const std::string& iYmlPath = std::string()) override;

        virtual CInuError GetAutoExposureParams(CAutoExposureParams& oAutoExposureParams, uint16_t iSensorId, EProjectors iProjectorType = ePatterns) const override;

        virtual CInuError SetAutoExposureParams(const CAutoExposureParams& iAutoExposureParams, uint16_t iSensorId, EProjectors iProjectorType = ePatterns) override;

        virtual CInuError  Reset(bool iOnlyStream = false) override;

        virtual CInuError SetSensorPhaseRegister(unsigned int iAddress, unsigned int iData, EPhaseNumber iPhase, unsigned int iSize, ESensorName iSensorNumber) const override;

        virtual CInuError StartNode(const std::string& iNodeName, bool iRecursive = false) override;

        virtual CInuError StopNode(const std::string& iNodeName, bool iRecursive = false) override;

        virtual CInuError StartComplex() override;

        //////////////////////////////////////////////////////////////////////////
        //Controller interface

        virtual CInuError SetRegister(unsigned int iAddress, unsigned int iData) const override;

        virtual CInuError SetPhaseRegister(unsigned int iAddress, unsigned int iData, EPhaseNumber iPhase) const override;

        virtual CInuError GetRegister(unsigned int iAddress, unsigned int& iData) const override;

        virtual CInuError LoadControlRegistersFromFile(const std::string& iFileName, bool iVerify) const override;

        virtual CInuError GetVersion(std::map<CEntityVersion::EEntitiesID, CEntityVersion>& version) override;

        virtual CInuError ReloadConfiguration(bool iClient, bool iServer) override;

        virtual CInuError LoadRegistersConfigurationFile(std::string iFileName) const override;

        virtual CInuError  EnableODPCalibrationMode(bool iEnabled) const;

        virtual CInuError ShowStatistics() override;

        virtual CInuError  Record(
            const std::string& iDestinationDirectory,
            const std::string& iTemplateName = std::string(),
            uint64_t iDuration = CBaseStream::RECORD_INFINITE,
            const std::vector<uint32_t>& iChannelIds = std::vector<uint32_t>(),
            bool iFlatRecordingFormat = false) const override;

        virtual CInuError  Snapshot(const std::string& iDestinationDirectory,
            const std::string& iTemplateName = std::string(),
            uint64_t iFileNameIndex = CBaseStream::RECORD_INFINITE,
            const std::vector<uint32_t>& iChannelIds = std::vector<uint32_t>(),
            bool iFlatRecordingFormat = false) const override;
  
        /// \brief    Serialize input recording data (pack it for IPC message)
        INUSTREAMS_API static void SerializeRecordInfo(
            std::string& oOutputStr,
            const std::string& iDestinationDirectory,
            const std::string& iTemplateName,
            uint64_t iDuration,
            uint64_t iSnapShotIndex,
            bool iFlatRecordingFormat,
            const std::vector<uint32_t>& iChannelIds
        );

        /// \brief    Deserialize input recording data (unpack it from IPC message)
        INUSTREAMS_API static bool DeserializeRecordInfo(
            int iVersion,
            const std::string& iInputStr,
            std::string& oDestinationDirectory,
            std::string& oTemplateName,
            uint64_t& oDuration,
            uint64_t& oSnapShotIndex,
            bool& oFlatRecordingFormat, 
            std::vector<uint32_t>& oChannelIds
        );

        INUSTREAMS_API static void SerializeDpeParams(
            std::string& oOutputStr,
            const CDpeFunctionParams& iParams
        );
        
        INUSTREAMS_API static bool DeserializeDpeParams(
            const std::vector<InuDev::byte>& iBuffer,
            CDpeFunctionParams& iParams
        );

        virtual CInuError FlashCalibration(const std::string& iCalibrationFolder, const std::string& iCode, uint32_t iFlashWaitTime = FLASH_WAIT_TIME) const override;

        virtual CInuError EraseCalibration(const std::string& iCode) const override;

        virtual CInuError GetCalibrationData(CCalibrationData& oOpticalData, uint32_t iChannelID = DEFAULT_CHANNEL_ID, int iTemperature = std::numeric_limits<int>::max()) const  override;

        virtual CInuError GetCalibrationData(std::string& ioCalibrationDirName) const  override;

        /// \brief    Returns CBaseStreamImp by Stream ID
        std::shared_ptr<CBaseStreamImp> GetSreamById(uint64_t iStreamId);

        /// \brief    Get current FPS
        /// \return unsigned int   0 if it has not been initialized yet
        uint32_t GetFPS() const;

        /// \brief    Load network from input file name.
        /// \param[in] iLoadParams    Loaded network parameters.
        /// \return InuDev::CInuError    Error code, InDev::eOK if operation successfully completed.
        virtual CInuError LoadCnnNetworks(const CCnnLoadParams& iLoadParams) override;

        /// \brief   Release all previously loaded CNN networks.
        /// \return InuDev::CInuError    Error code, InDev::eOK if operation successfully completed.
        virtual CInuError ReleaseCnnNetworks(void) override;

        virtual CInuError StartFDK(const std::string& iFDKName) const;

        virtual CInuError StopFDK(const std::string& iFDKName) const;

        virtual CInuError ControlFDK(const unsigned char* iControlCommandBuffer, uint32_t iControlCommandBufferLen, const std::string& iFdkNodeName) const override;

        virtual CInuError SetChannelDimensions(uint32_t iChannelID, const CChannelDimensions& iChannelDimensions) const override;

        /// \brief    GetDeviceTime
        ///
        /// Should be called only after the sensor had started.
        /// \param[out] oTime  The value generally represents the number of seconds since 00:00 hours, Jan 1, 1970 UTC (i.e., the current unix timestamp).
        /// \return CInuError    Error code, InDev::eOK if operation successfully completed.
        virtual CInuError GetDeviceTime(uint64_t& oTime) const  override;

        virtual CInuError SetChannelCropping(uint32_t iChannelId, const CCropParams& iCropParams) const  override;
        
        virtual CInuError SetInjectResolution(const std::string& iStreamerName, const CChannelSize& iChannelSize) override;

        virtual CInuError ConfigurePWM(uint32_t iPwmId, uint32_t iTriggersPerSecond, uint32_t iTriggerLengthUs) override;

        virtual CInuError StartPWM(uint32_t iPwmId) override;

        virtual CInuError StopPWM(uint32_t iPwmId) override;

        virtual void ServiceIsDisconnected() override;

        virtual CInuError ReadEeprom(std::vector<uint8_t>& oEepromData, uint32_t iSensorId) override;

        virtual CInuError WriteEeprom(const std::vector<uint8_t>& iEepromData, uint32_t iSensorId) override;

        virtual CInuError BindNodes(const std::string& iInputNodeName, const std::string& iOutputNodeName) override;

        /// \brief    SetVisionProcParams
        ///
        /// SetVisionProcParams
        /// \param[in] iProcParameterList - Process Parameters List
        /// \param[in opt] iNodeName - Node Name in grapth
        /// \return CInuError    Error code, InDev::eOK if operation successfully completed.
        virtual CInuError SetVisionProcParams(const CInuVisionProcParameterList& iProcParameterList, const std::string& iNodeName) const override;
        
        virtual CInuError InjectStereoImage2DepthStream(
            const std::string& iFramePath,
            std::shared_ptr<const CImageFrame>& oDepthFrame
        ) override;

        virtual CInuError  InjectStereoImage2StereoStream(
            const std::string& iFramePath,
            std::shared_ptr<const CStereoImageFrame>& oFrame
        ) override;

        virtual CInuError  InjectTrackingImage2TrackingStream(
            const std::string& iFramePath,
            std::shared_ptr<const CImageFrame>& oFrame
        ) override;

        virtual CInuError  InjectTrackingImage2FeaturesTrackingStream(
            const std::string& iFramePath,
            std::shared_ptr<const CFeaturesTrackingFrame>& oFrame
        ) override;

        virtual CInuError  InjectTrackingImage2SlamStream(
            const std::string& iFramePath,
            std::shared_ptr<const CSlamFrame>& oFrame
        ) override;

        virtual CInuError InjectStereoImage2DepthStream(
            uint32_t iWidth,
            uint32_t iHeight,
            uint32_t iBytesPerPixel,
            const unsigned char* iData,
            std::shared_ptr<const CImageFrame>& oDepthFrame
        ) override;

        virtual CInuError  InjectStereoImage2StereoStream(
            uint32_t iWidth,
            uint32_t iHeight,
            uint32_t iBytesPerPixel,
            const unsigned char* iData,
            std::shared_ptr<const CStereoImageFrame>& oFrame
        ) override;

        virtual CInuError  InjectTrackingImage2TrackingStream(
            uint32_t iWidth,
            uint32_t iHeight,
            uint32_t iBytesPerPixel,
            const unsigned char* iData,
            std::shared_ptr<const CImageFrame>& oFrame
        ) override;

        virtual CInuError  InjectTrackingImage2FeaturesTrackingStream(
            uint32_t iWidth,
            uint32_t iHeight,
            uint32_t iBytesPerPixel,
            const unsigned char* iData,
            std::shared_ptr<const CFeaturesTrackingFrame>& oFrame
        ) override;

        virtual CInuError  InjectTrackingImage2SlamStream(
            uint32_t iWidth,
            uint32_t iHeight,
            uint32_t iBytesPerPixel,
            const unsigned char* iData,
            std::shared_ptr<const CSlamFrame>& oSlamFrame
        ) override;

        virtual CInuError UpdateDpeParams(const CDpeFunctionParams& iParams) override;

        virtual CInuError RegisterSuperFrame(
            CallbackSupperFrameFunction iCallback,
            const std::vector<std::shared_ptr<CBaseStream>>& iStreams,
            const CFramesSyncStrategy& iStrategy,
            uint32_t iTimeout = CBaseStream::FPS_BASED_TIMEOUT
        ) override;

        virtual CInuError GetSupperFrame(
            std::shared_ptr<CSuperFrame>& oSupperFrame,
            const std::vector<std::shared_ptr<CBaseStream>>& iStreams,
            uint32_t iTimeout = CBaseStream::FPS_BASED_TIMEOUT
        );

    protected:
        // Preconditions for Streams functions, returns true if operation should be performed and false otherwise.
        // If false is returned then oError indicates it operation is allowed.
        CInuError virtual BaseInit() override;
        CInuError virtual BaseInit(std::shared_ptr<std::vector<unsigned char>>& iData)  override;
        CInuError virtual BaseStart() override;
        CInuError virtual BaseStart(std::shared_ptr<std::vector<unsigned char>>& iData) override;

        CInuError virtual BaseStop(std::shared_ptr<std::vector<unsigned char>> iData = nullptr)  override;
        CInuError virtual BaseTerminate(std::shared_ptr<std::vector<unsigned char>> iData = nullptr) override;

    private:

        struct CSensorDeleter
        {
            void operator()(CInuSensorImp* deletedSensor);
        };

        struct CStreamDeleter
        {
            CStreamDeleter(std::shared_ptr<CInuSensorImp> iMySensor);
            void operator()(CBaseStream* myStream);

            std::weak_ptr<CInuSensorImp> mMySensor;
        };

        friend CStreamDeleter;

        std::shared_ptr<CSensorStreamImp>       mSensorStream;
        std::shared_ptr<CControllerStreamImp>   mControllerStream;

        CInjectFrame2Stream mInjectFrame2Stream;

        static std::map<void*, std::weak_ptr<CInuSensorImp>>  sCreatedSensors;

        InuCommon::BLock                                        mStreamsLock;
        std::map<void*, std::weak_ptr<CBaseStreamImp>>  mCreatedStreams;

        CallbackFunction                    mConnectionCallback;
        ESensorState                        mSensorState;

        std::string mSensorObjectName;

        std::string  mTargetServiceId;

        std::string mIpAddress;

        // If connect is done implicitly then there is a need to disconnect in terminate
        bool mInternalConnect = false;

        /// \brief   Get current FPS (0 if it was Sensor has not been initialized yet)
        uint32_t mFPS;

        /// \brief    true if working in simulation  mode
        bool mIsSimulation;

        CSuperFrameBuilder mSuperFrameBuilder;

        CInuSensorImp(const std::string& iServiceName = std::string(), const std::string& iIpAddress = std::string());

        virtual CBaseFrameImp* CreateFrame() override { return new CDummy; }

        CInuError TerminateAllStreams();

        CInuError InternalRegister();

        void ConnectionCallback(std::shared_ptr<CInuSensorImp> iSensor, std::shared_ptr<const CDummy> iState,  CInuError iError);

        void SetStateAllStreams(EStreamState iNewState);

        CInuError  InitImp(CHwInformation& oHWInfo,
            const CDeviceParamsImp& iParams,
            bool useDefaultParams,
            const CCnnLoadParams& iCnnLoadParams = CCnnLoadParams(),
            std::vector<CDpeParams>* oVecDpeParams = nullptr);

        CInuError StartAndCheckUSB();
        
        CInuError ConnectImp(bool iInternal);

        template <class CStream, class CStreamImp, class ChannelID>
            std::shared_ptr<CStream> CreateStream(ChannelID iChannelID)
        {
            std::shared_ptr<CStreamImp>  ptr(
                new CStreamImp(std::static_pointer_cast<InuDev::CInuSensorImp>(this->shared_from_this()), iChannelID),
                CStreamDeleter(std::static_pointer_cast<InuDev::CInuSensorImp>(shared_from_this()))
            );

            InuCommon::WriteLock wLock(mStreamsLock);
            mCreatedStreams[ptr.get()] = ptr;
            ptr->SetIpcClient(mIpcClientHolder);

            return ptr;
        }

        CInuError SetSensorParams(const CDeviceParamsImp& iParams, ECameraName iChannel);
    };
}

#ifdef _MSC_VER
#pragma warning(default: 4251)
#endif

#endif
