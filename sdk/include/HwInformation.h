/*
* File - HWInformation.h
*
* This file is part of the Inuitive SDK
*
* Copyright (C) 2014-2025 All rights reserved to Inuitive
*
*/

#ifndef __HWINFORMATIONH__
#define __HWINFORMATIONH__

#include "GeneralFrame.h"
#include "ImageFormats.h"

#include <string>
#include <map>

namespace InuDev
{
    ///////////////////////////////////////////////////////////////////////
    /// \brief    Sensor Models
    ///////////////////////////////////////////////////////////////////////
    enum ESensorModel
    {
        eSensorModel_None,                  //INU_DEFSG_SENSOR_MODEL_NONE_E = 0,
        eSensorModel_AR_130_E = 130,        //INU_DEFSG_SENSOR_MODEL_AR_130_E = 130,
        eSensorModel_AR_134_E = 134,        //INU_DEFSG_SENSOR_MODEL_AR_134_E = 134,
        eSensorModel_AR_135_E = 135,        //INU_DEFSG_SENSOR_MODEL_AR_135_E = 135,
        eSensorModel_AR_135X_E = 136,       //INU_DEFSG_SENSOR_MODEL_AR_135X_E = 136,
        eSensorModel_AR_430_E,              //INU_DEFSG_SENSOR_MODEL_AR_430_E = 430,
        eSensorModel_AR_0234_E,             //INU_DEFSG_SENSOR_MODEL_AR_0234_E = 234,
        eSensorModel_APTINA_1040_E = 1040,  //INU_DEFSG_SENSOR_MODEL_APTINA_1040_E = 1040,
        eSensorModel_OV_7251_E = 7251,      //INU_DEFSG_SENSOR_MODEL_OV_7251_E = 7251,
        eSensorModel_OV_2685_E = 2685,      //INU_DEFSG_SENSOR_MODEL_OV_2685_E = 2685,
        eSensorModel_GC_2145_E = 2145,      //INU_DEFSG_SENSOR_MODEL_GC_2145_E = 2145,
        eSensorModel_XC_9160_E = 9160,      //INU_DEFSG_SENSOR_MODEL_XC_9160_E = 9160,
        eSensorModel_OV_9282_E = 9282,      //INU_DEFSG_SENSOR_MODEL_OV_9282_E = 9282,
        eSensorModel_OV_5675_E = 5675,      //INU_DEFSG_SENSOR_MODEL_OV_5675_E = 5675,
        eSensorModel_OV_8856_E = 8856,      //INU_DEFSG_SENSOR_MODEL_OV_8856_E = 8856,
        eSensorModel_OV_4689_E = 4689,      //INU_DEFSG_SENSOR_MODEL_OV_4689_E = 4689,
        eSensorModel_CGS_132_E = 132,       //INU_DEFSG_SENSOR_MODEL_CGS_132_E = 132,
        eSensorModel_OV_9782_E = 9782,      //INU_DEFSG_SENSOR_MODEL_OV_9782_E = 9782,
        eSensorModel_CGS_031_E = 031,       //INU_DEFSG_SENSOR_MODEL_CGS_031_E = 031,
        eSensorModel_GENERIC_E = 9998,      //INU_DEFSG_SENSOR_MODEL_GENERIC_E = 9998,
        eSensorModel_AUTO_DETECT_E = 9999   //INU_DEFSG_SENSOR_MODEL_AUTO_DETECT_E = 9999
    };

    ///////////////////////////////////////////////////////////////////////
    /// \brief    Sensor Role
    ///////////////////////////////////////////////////////////////////////

#define ESensorRole_LIST(_x)                                        \
    _x(Left,0)      /**< INU_DEFSG_ROLE_LEFT_E = 0 */     \
    _x(Right,1)     /**< INU_DEFSG_ROLE_RIGHT_E = 1 */    \
    _x(Mono,2)      /**< INU_DEFSG_ROLE_COLOR_E = 2 */    \

#define ESensorRole_DEF(_y,_n) eSensorRole##_y = _n,

    enum ESensorRole
    {
        ESensorRole_LIST(ESensorRole_DEF)
    };

#undef ESensorRole_DEF

    ///////////////////////////////////////////////////////////////////////
    /// \brief    HW Channels Types
    ///////////////////////////////////////////////////////////////////////

#define EChannelType_LIST(_x)                                                                               \
    _x(UnknownChannelType,0)                                                                                \
    _x(GeneralCameraChannel,1)       /**< Output frames from the sensors that are not tracking nor IR.   */ \
    _x(TrackingChannel,2)            /**< Output frames from the sensors that are used by the chip to identify features. */ \
    _x(StereoChannel,3)              /**< Output frames from the IR sensors                              */ \
    _x(DepthChannel,4)               /**< Output depth from the chip                                     */ \
    _x(FeaturesTrackingChannel,5)    /**< Output features from the chip                                  */ \
    _x(DisparityChannel,6)           /**< Output Disparity from the chip                                 */ \
    _x(NumChannelTypes,7)                                                                                   \

#define EChannelType_DEF(_y,_n) e##_y = _n,

    enum EChannelType
    {
        EChannelType_LIST(EChannelType_DEF)
    };

#undef EChannelType_DEF

    ///////////////////////////////////////////////////////////////////////
    /// \brief    All resolutions supported by Inuitive Sensor
    ///////////////////////////////////////////////////////////////////////

#define ESensorResolution_LIST(_x) \
    _x(DefaultResolution,0)     /**< Sensor default resolutions                                    */   \
    _x(Binning,1)               /**< Sensor's binning mode (reduced resolution provided by sensor) */   \
    _x(VerticalBinning,2)       /**< Vertical binning resolution                                   */   \
    _x(Full,3)                  /**< Full sensor resolution                                        */   \

#define ESensorResolution_DEF(_y,_n) e##_y = _n,

    enum ESensorResolution
    {
        ESensorResolution_LIST(ESensorResolution_DEF)
    };

#undef ESensorResolution_DEF

#define EInterleaveMode_LIST(_x)                                \
    _x(NotSupported) /**< this value will be returned in InuSensor::Init CHwInfo for each channel which doesn't support interleave */ \
    _x(RightSensor)  /**< get data only from right sensor    */ \
    _x(LeftSensor)   /**< get data only from left sensor     */ \
    _x(Interleave)   /**< get data from both sensors         */ \
    _x(DefaultInterleaveMode) /**< when this value is provided the configuration will be taken from InuModelDB.csv */ \

#define EInterleaveMode_DEF(_y) e##_y,

    enum EInterleaveMode
    {
        EInterleaveMode_LIST(EInterleaveMode_DEF)
    };

#undef EInterleaveMode_DEF

    ///////////////////////////////////////////////////////////////////////////
    /// \brief    Channel Params
    ///////////////////////////////////////////////////////////////////////////
    struct CChannelControlParams
    {
        static constexpr uint32_t USE_DEFAULT_FPS = std::numeric_limits<uint32_t>::max();

        /// \brief    Sensor Resolution
        ESensorResolution SensorRes = eDefaultResolution;

        /// \brief    Frame rate (number of frames per second)
        uint32_t FPS = USE_DEFAULT_FPS;

        /// \brief    size of Chunk
        uint32_t ChunkSize = 0;

        /// \brief    Sets which sensors will send frames when stereo sensors are attached to channel.
        EInterleaveMode InterleaveMode = eDefaultInterleaveMode;

        /// \brief    channel format
        EImageFormat SelectedImageFormat = eDefaultFormat;

        /// \brief    format to which can be changed current format
        std::vector<EImageFormat> AvailableImageFormats;

        /// \brief 1 if RegisteredDepth is activated
        bool ActivateRegisteredDepth = false;

        /// \brief DEFAULT_CHANNEL_ID is the default value
        uint32_t RegisteredDepthChannelID = DEFAULT_CHANNEL_ID;

         /// \brief    Default constructor which defines the default FPS and resolution
        CChannelControlParams(
            ESensorResolution iResolution = eDefaultResolution,
            uint32_t iFPS = (uint32_t)USE_DEFAULT_FPS,
            uint32_t iChunkSize = 0, 
            bool iActivateRegisteredDepth = 0, 
            uint32_t iRegisteredDepthChannelID = DEFAULT_CHANNEL_ID
        )
            : SensorRes(iResolution)
            , FPS(iFPS)
            , ChunkSize(iChunkSize)
            , ActivateRegisteredDepth(iActivateRegisteredDepth)
            , RegisteredDepthChannelID(iRegisteredDepthChannelID)
        {}
    };

    ///////////////////////////////////////////////////////////////////////////
    /// \brief   Sensor's info
    ///////////////////////////////////////////////////////////////////////////
    struct CSensorParams
    {
        uint32_t Id = 0;
        int32_t LensType = -1;
        ESensorModel Model = eSensorModel_None;
        ESensorRole  Role = eSensorRoleMono;
        bool		 SupportHistogram = true;
        std::vector<uint32_t> ConnectedChannels;

        CSensorParams(uint32_t iSensorId = 0,
            int32_t iLensType = -1,
            ESensorModel iSensorModel = eSensorModel_None,
            ESensorRole iRole = eSensorRoleMono,
            bool iSupportHistogram = true)
            : Id(iSensorId)
            , LensType(iLensType)
            , Model(iSensorModel)
            , Role(iRole)
            , SupportHistogram(iSupportHistogram)
        {}
    };

    ///////////////////////////////////////////////////////////////////////////
    /// \brief   Injector's info
    ///////////////////////////////////////////////////////////////////////////
    struct CInjectorParams
    {
        std::string StreamerName;
        std::vector<uint32_t> ConnectedChannels;
        uint32_t Id = DEFAULT_CHANNEL_ID;
    };

    ///////////////////////////////////////////////////////////////////////////
    /// \brief    HW Channel from which frames are streamed to the application
    ///////////////////////////////////////////////////////////////////////////
    struct CHwChannel
    {
        EChannelType			ChannelType = eUnknownChannelType;
        uint32_t				ChannelId = 0;
        CChannelControlParams	ChannelControlParams;

        /// \brief    a vector of the sensors which feeds the channel, maps between sensor id to the SensorParams
        std::vector<uint32_t>   ChannelSensorsID;

        /// \brief    a vector of injectors which feeds the channel, maps between injector id to the CInjectorParams
        std::vector<std::string>  ChannelInjectorsID;

        /// \brief    States whether this channel is foveation channel
        bool IsFoveationChannel = false;


        CHwChannel(EChannelType iChannelType = eUnknownChannelType,
            uint32_t iChannelId = 0)
            : ChannelType(iChannelType)
            , ChannelId(iChannelId)
        {}
    };

    class CHwInformation
    {
        friend class CSensorStreamImp;

    private:

        /// \brief Channels Map. Key: Channel ID - Value: CHwChannel
        std::map<uint32_t, CHwChannel> mChannels;

        /// \brief Sensors Map. Key: Sensor ID - Value: SensorParams
        std::map<uint32_t, CSensorParams> mSensors;

        /// \brief Injectors map. Key: Streamer name - Value: Injector params
        std::map<std::string, CInjectorParams> mInjectors;

    public:
        ///////////////////////////////////////////////////////////////////////////
        /// \brief    Service functions
        ///////////////////////////////////////////////////////////////////////////

        /// \brief    Get active channels
        ///
        /// \return   std::map<uint32_t, CHwChannel>& map of active channels.
        INUSTREAMS_API const std::map<uint32_t, CHwChannel>& GetChannels() const { return mChannels; }
           
        /// \brief    Get active sensors
        ///
        /// \return   std::map<uint32_t, CSensorParams>& map of active sensors.
        INUSTREAMS_API const std::map<uint32_t, CSensorParams>& GetSensors() const { return mSensors; }

        /// \brief    Get active injectors
        ///
        /// \return   std::map<std::string, CInjectorParams>& map of active injectors.
        INUSTREAMS_API const std::map<std::string, CInjectorParams>& GetInjectors() const { return mInjectors; }

        /// \brief    Get Injectors for a given channel
        ///
        /// \param[in] iChannelID    Input channel ID.
        /// \param[out] oInjectors channel's injectors
        /// \return CInuError    Error code, InDev::eOK if operation successfully completed.
        INUSTREAMS_API CInuError GetInjectorsPerChannel(uint32_t iChannelID, std::map<std::string, CInjectorParams>& oInjectors) const;

        /// \brief    Get Injectors for a given channel
        ///
        /// \param[in] iChannelID Input channel ID.
        /// \return channel's injectors.
        INUSTREAMS_API std::map<std::string, CInjectorParams> GetInjectorsPerChannel(uint32_t iChannelID) const;

        /// \brief    Get Sensors for a given channel
        ///
        /// \param[in] iChannelID    Input channel ID.
        /// \param[out] oSensorParams Returns channel's sensors
        /// \return CInuError    Error code, InDev::eOK if operation successfully completed.
        INUSTREAMS_API CInuError GetSensorsPerChannel(uint32_t iChannelID, std::map<uint32_t, CSensorParams>& oSensorParams) const;

        /// \brief    Get Sensors for a given channel
        ///
        /// \param[in] iChannelID    Input channel ID.
        /// \return CInuError    Returns channel's sensors.
        INUSTREAMS_API std::map<uint32_t, CSensorParams> GetSensorsPerChannel(uint32_t iChannelID) const;

        /// \brief    Get channel for a given sensorID
        ///
        /// \param[in] iSensorID    Input sensor ID.
        /// \param[out] oChannels Returns a map of (ChannelID, CHWChannel) Of the channels related to the sensor
        /// \return CInuError    Error code, InDev::eOK if operation successfully completed.
        INUSTREAMS_API CInuError GetChannelsPerSensor(uint32_t iSensorID, std::map<uint32_t, CHwChannel>& oChannels) const;

        /// \brief    Get channel for a given sensorID
        ///
        /// \param[in] iSensorID    Input sensor ID.
        /// \return CInuError    Returns a map of (ChannelID, CHWChannel) Of the channels related to the sensor.
        INUSTREAMS_API std::map<uint32_t, CHwChannel> GetChannelsPerSensor(uint32_t iSensorID) const;

        /// \brief    Get channel ID of a given sensorID of specific ChannelType
        ///
        /// \param[in] iChannelType Channel Type
        /// \return std::vector<uint32_t> Returns a vector of Channel ID of  type and empty vector if they don't found.
        INUSTREAMS_API std::vector<uint32_t> GetChannelsPerType(EChannelType iType) const;
    };
}

#endif // __HWINFORMATIONH__
