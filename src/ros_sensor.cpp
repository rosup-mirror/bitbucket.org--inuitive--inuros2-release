/*
 * File - ros_sensor.cpp
 *
 * This file is part of the Inuitive SDK
 *
 * Copyright (C) 2014-2020 Inuitive All Rights Reserved
 *
 */

 /**
  * \cond INTERNAL
  */

  //#include "config.h"

#include <limits>

//#include <nodelet/nodelet.h>
//#include <rclcpp::rate.h>
#include "rclcpp/rclcpp.hpp"

/**
 * \endcond
 */

 //#include "ros_publisher.h"
#include "ros_sensor.h"
#include "ros_imu_publisher.h"
#include "ros_video_publisher.h"
#include "ros_webcam_publisher.h"
//#include "ros_disparity_publisher.h"
#include "ros_pointcloud_publisher.h"
#include "ros_depth_publisher.h"
#include "ros_fisheye_publisher.h"
#include "ros_slam_publisher.h"
#include "ros_objectdetection_publisher.h"
#include "ros_features_publisher.h"

/**
 * \file ros_sensor.cpp
 *
 * \brief CRosSensor
 */

using namespace std;


#define myABS(X,Y) (X >= Y) ? (X -Y) : (Y - X)
namespace __INUROS__NAMESPACE__
{
    CRosSensor::CRosSensor(rclcpp::Node::SharedPtr _node, int fps, const std::string _str)
        : CRosPublisherBookkeeping(_str)
        , mLastKnownTemperature(std::numeric_limits<int>::max())
        , node(_node)
        , mTimestampWeb(0)
        , logger(_node->get_logger())
        , restarting(false)
    {
        RCLCPP_INFO_STREAM(logger, __INUROS_FUNCTION_NAME__ << ": " << getName());
    }

    bool CRosSensor::connected(void)
    {
        return state == InuDev::CInuSensor::ESensorState::eStarted;
    }

    int CRosSensor::connect(void)
    {
        InuDev::CInuError err = StartStream();
        if (err == InuDev::EErrorCode::eOK) {
            connectionStateTimer = node->create_wall_timer(std::chrono::milliseconds(1000), std::bind(&CRosSensor::connectionCheckCallback, this));

            return 0;
        }

        return -1;
    }

    int CRosSensor::start_publish(void)
    {
        if (callback_handle_) {
            RCLCPP_WARN_STREAM(logger, "CRosSensor is already started.");
            return -1;
        }


        if (publisherList.empty())
        {
            RCLCPP_WARN_STREAM(logger, "Using default topic names. If needed, use topic remapping to change topic name.");


            publisherList.push_back(std::make_shared<CRosWebcamPublisher>(node, this));
            publisherList.push_back(std::make_shared<CRosVideoPublisher>(node, this));
            publisherList.push_back(std::make_shared<CRosDepthPublisher>(node, this));
            //publisherList.push_back(std::make_shared<CRosDisparityPublisher>(node, this));
            publisherList.push_back(std::make_shared<CRosPointcloudPublisher>(node, this));
            publisherList.push_back(std::make_shared<CRosFisheyePublisher>(node, this));
            publisherList.push_back(std::make_shared<CRosSlamPublisher>(node, this));
            publisherList.push_back(std::make_shared<CRosImuPublisher>(node, this));
            publisherList.push_back(std::make_shared<CRosObjectDetectionPublisher>(node, this));
            publisherList.push_back(std::make_shared<CRosFeaturesPublisher>(node, this));
        }

        callback_handle_ = node->add_on_set_parameters_callback(std::bind(&CRosSensor::parametersCallback, this, std::placeholders::_1));


#if defined(USE_LIFECYCLE_MANAGEMENT)
        spin_prom = std::promise<int>();
        spin_th = std::thread([this](void) {rclcpp::spin_until_future_complete(node, spin_prom.get_future()); });
#else        
        timer = node->create_wall_timer(std::chrono::milliseconds(4000), std::bind(&CRosSensor::timerCallback, this));
        //start spinning
        rclcpp::spin(node);
#endif  

        return 0;
    }

    void CRosSensor::disconnect(void)
    {
        if (connectionStateTimer) {
            connectionStateTimer.reset();
            StopStream();
        }
    }

    void CRosSensor::stop_publish(void)
    {
        if (!callback_handle_) {
            RCLCPP_WARN_STREAM(logger, "CRosSensor is not publishing.");
            return;
        }
#if defined(USE_LIFECYCLE_MANAGEMENT)        
        //stop spinning
        spin_prom.set_value(1);
        spin_th.join();
        callback_handle_.reset();
        //timer.reset();
        // we must call StopStream for each publisher explicitly before destruct them
        for (auto const& it : publisherList)
        {
            it->StopStream();
        }
#endif
        publisherList.clear();
    }


    std::shared_ptr<InuDev::CInuSensorExt> CRosSensor::getSensor()
    {
        return sensor;
    }

    std::string CRosSensor::getSerialNumber()
    {
        return version[InuDev::CEntityVersion::EEntitiesID::eSerialNumber].VersionName;
    }

    void CRosSensor::InsertWebImage(const cv::Mat& img, uint64_t ts)
    {
        unique_lock<mutex> lock(mMutexWeb);
        mMatWeb = img.clone();
        mTimestampWeb = ts;
    }

    uint64_t CRosSensor::GetWebImage(cv::Mat& img, uint64_t ts)
    {
        unique_lock<mutex> lock(mMutexWeb);
        if (mMatWeb.empty())
        {
            return 0;
        }
        uint64_t dif = myABS(ts, mTimestampWeb);
        if (dif > 1e9)
        {
            return 0;
        }
        img = mMatWeb.clone();
        return mTimestampWeb;
    }

    InuDev::CInuError CRosSensor::StartStream()
    {
        int count = 8;
        InuDev::CInuError err = InuDev::EErrorCode::eStateError;
        if (sensor)
            return InuDev::EErrorCode::eOK;
        while (err != InuDev::EErrorCode::eOK && count--)
        {
            err = InitialzeSensor();
            if (err == InuDev::EErrorCode::eOK)
            {
                state = sensor->GetState();
                RCLCPP_WARN_STREAM(logger, "*** ROSSensor Init succeed ***: ");
                break;
            }
            //sleep for a short while and try again
            rclcpp::sleep_for(std::chrono::seconds(1));
        }
        return err;
    }

    InuDev::CInuError CRosSensor::InitialzeSensor()
    {
        RCLCPP_INFO_STREAM(logger, __INUROS_FUNCTION_NAME__ << ": " << getName());

        if (sensor)
        {
            // Already created (in constructor)
            return InuDev::EErrorCode::eOK;
        }

        InitializeParams();

        RCLCPP_INFO_STREAM(logger, __INUROS_FUNCTION_NAME__ << ": mServiceID = " << mServiceID);

        if (mServiceID != "")
        {
            RCLCPP_WARN_STREAM(logger, " Starting sensor with ID: " << mServiceID);
            sensor = InuDev::CInuSensorExt::Create(mServiceID);
        }
        else
        {
            sensor = InuDev::CInuSensorExt::Create();
        }

        if (!sensor)
        {
            RCLCPP_ERROR_STREAM(logger, __INUROS_FUNCTION_NAME__ << ": sensor is null!!");
            return InuDev::EErrorCode::eInitError;
        }

        RCLCPP_WARN_STREAM(logger, "Starting sensor with FPS: " << mDeviceParams.FPS << " Resolution: " << mDeviceParams.SensorRes);
        InuDev::CInuError err = InuDev::EErrorCode::eOK;

        if (mDeviceParams.SensorRes == 0 && mDeviceParams.FPS == -1)
        {
            err = sensor->Init(mHwInfo, mVecDpeParams);
        }
        else
        {
            err = sensor->Init(mHwInfo, mVecDpeParams, mDeviceParams);
        }
        if (mDeviceParams.FPS == -1)
        {
            mDeviceParams.FPS = std::numeric_limits<uint32_t>::max();
        }

        if (err != InuDev::EErrorCode::eOK)
        {
            RCLCPP_ERROR_STREAM(logger, __INUROS_FUNCTION_NAME__ << ": InuSensor failed to Init: 0x" << std::hex << std::setw(8) << std::setfill('0') << int(err) << std::string(err));
            sensor->Terminate();
            sensor.reset();
            return err;
        }

        mChannels = mHwInfo.GetChannels();

        InuDev::CInuSensor::CallbackFunction callback = std::bind(&CRosSensor::SensorCallback, this, std::placeholders::_1, std::placeholders::_2, std::placeholders::_3);
        err = sensor->Register(callback);

        if (err != InuDev::EErrorCode::eOK)
        {
            RCLCPP_ERROR_STREAM(logger, __INUROS_FUNCTION_NAME__ << ": InuSensor failed register Callback: 0x" << std::hex << std::setw(8) << std::setfill('0') << int(err));
            sensor->Terminate();
            sensor.reset();
            return err;
        }

        std::map<uint32_t, InuDev::CChannelControlParams> mapChannelParams;
        std::map<uint32_t, InuDev::CChannelSize> channelsSize;
        uint32_t videoChannel;
        bool foundVideoChannel = false;

        for (auto channel : mChannels)
        {
            if (channel.second.ChannelType == InuDev::eStereoChannel)
            {
                videoChannel = channel.first;
                foundVideoChannel = true;
            }

            if (channel.second.ChannelType == InuDev::eGeneralCameraChannel || channel.second.ChannelType == InuDev::eDepthChannel)
            {
                if (channel.second.ChannelType == InuDev::eGeneralCameraChannel)
                {
                    mapChannelParams.insert(std::make_pair(channel.first, InuDev::CChannelControlParams(InuDev::ESensorResolution(mRGBResolution), mDeviceParams.FPS)));
                }
                else
                {
                    int activateDepthRegistration = 0;
                    int depthRegistrationChannel = -1;

                    InuDev::CChannelControlParams channelParams;
                    channelParams.InterleaveMode = InuDev::eNotSupported;
                    channelParams.SensorRes = InuDev::ESensorResolution(mDepthResolution);
                    channelParams.FPS = mDeviceParams.FPS;
                    if (dynamicParams.find("DepthRegistarionActive") != dynamicParams.end())
                    {
                        mActivateDepthRegistration = (bool)dynamicParams.find("DepthRegistarionActive")->second.as_int();
                    }

                    if (dynamicParams.find("DepthRegistarionChannel") != dynamicParams.end())
                    {
                        mDepthRegistrationChannel = dynamicParams.find("DepthRegistarionChannel")->second.as_int();
                    }

                    channelParams.ActivateRegisteredDepth = mActivateDepthRegistration;
                    channelParams.RegisteredDepthChannelID = mDepthRegistrationChannel;
                    mapChannelParams.insert(std::make_pair(channel.first, channelParams));
                }
            }
            else if (channel.second.ChannelType == InuDev::eTrackingChannel)
            {
                InuDev::CChannelControlParams channelParams;
                channelParams.InterleaveMode = InuDev::eInterleave;

                if (dynamicParams.find("TrackingCameraInterleaveMode") != dynamicParams.end())
                {
                    int interleaveMode = dynamicParams.find("TrackingCameraInterleaveMode")->second.as_int();

                    if (interleaveMode == 1 || interleaveMode == 2)
                    {
                        channelParams.InterleaveMode = (InuDev::EInterleaveMode)interleaveMode;
                    }

                }

                channelParams.SensorRes = InuDev::eFull;
                channelParams.FPS = mDeviceParams.FPS;

                mapChannelParams.insert(std::make_pair(channel.first, channelParams));
            }
        }

        if (foundVideoChannel)
        {
            InuDev::CChannelControlParams channelParams;
            channelParams.InterleaveMode = InuDev::eInterleave;
            channelParams.SensorRes = InuDev::ESensorResolution(mDepthResolution);;
            channelParams.FPS = mDeviceParams.FPS;

            mapChannelParams.insert(std::make_pair(videoChannel, channelParams));

            err = sensor->Start(channelsSize, mapChannelParams);

        }
        else
        {
            err = sensor->Start();
        }

        if (err != InuDev::EErrorCode::eOK)
        {
            RCLCPP_ERROR_STREAM(logger, __INUROS_FUNCTION_NAME__ << ": InuSensor failed to Start: 0x" << std::hex << std::setw(8) << std::setfill('0') << int(err));
            sensor->Terminate();
            sensor.reset();
            return err;
        }

        err = sensor->GetVersion(version);

        if (err != InuDev::EErrorCode::eOK)
        {
            RCLCPP_ERROR_STREAM(logger, __INUROS_FUNCTION_NAME__ << ": Failed to get Sensor version: 0x" << std::hex << std::setw(8) << std::setfill('0') << int(err));
            sensor->Terminate();
            sensor.reset();
            return err;
        }

        auto it = version.find(InuDev::CEntityVersion::EEntitiesID::eSerialNumber);

        if (it == version.end())
        {
            RCLCPP_ERROR_STREAM(logger, __INUROS_FUNCTION_NAME__ << ": Failed to get Sensor's serial number: 0x" << std::hex << std::setw(8) << std::setfill('0') << int(err));
            sensor->Terminate();
            sensor.reset();
            return InuDev::EErrorCode::eInternalError;
        }

        RCLCPP_INFO_STREAM(logger, __INUROS_FUNCTION_NAME__ << ": Serial number: " << it->second.VersionName);

        auto calibrationData = std::make_shared<InuDev::CCalibrationData>();

        err = sensor->GetCalibrationData(*calibrationData.get());

        if (err != InuDev::EErrorCode::eOK)
        {
            RCLCPP_ERROR_STREAM(logger, __INUROS_FUNCTION_NAME__ << ": Failed to retreive calibration data: 0x" << std::hex << std::setw(8) << std::setfill('0') << int(err));
            sensor->Terminate();
            sensor.reset();
            return err;
        }

        mCalibrationData = calibrationData; // shared_ptr assignemt

        RCLCPP_INFO_STREAM(logger, __INUROS_FUNCTION_NAME__ << ": Started " << getName());

        return InuDev::EErrorCode::eOK;
    }

    InuDev::CInuError CRosSensor::StopStream()
    {
        RCLCPP_INFO_STREAM(logger, __INUROS_FUNCTION_NAME__ << ": " << getName());

        if (!sensor)
        {
            return InuDev::EErrorCode::eOK;
        }


        InuDev::CInuError err = sensor->Register(nullptr);

        if (err != InuDev::EErrorCode::eOK)
        {
            RCLCPP_ERROR_STREAM(logger, __INUROS_FUNCTION_NAME__ << ": Unregister: 0x" << std::hex << std::setw(8) << std::setfill('0') << int(err));
        }

        err = sensor->Stop();

        if (err != InuDev::EErrorCode::eOK)
        {
            RCLCPP_ERROR_STREAM(logger, __INUROS_FUNCTION_NAME__ << ": Stop: 0x" << std::hex << std::setw(8) << std::setfill('0') << int(err));
        }

        err = sensor->Terminate();

        if (err != InuDev::EErrorCode::eOK)
        {
            RCLCPP_ERROR_STREAM(logger, __INUROS_FUNCTION_NAME__ << ": Terminate: 0x" << std::hex << std::setw(8) << std::setfill('0') << int(err));
        }

        state = sensor->GetState();

        sensor = nullptr;

        return err;
    }

    void CRosSensor::MiddleUpdate()
    {
        // start/stop individual streams

        for (auto const& it : publisherList)
        {
            it->UpdatePublisher();
        }
    }

    CRosSensor::~CRosSensor()
    {
        stop_publish();
        disconnect();
    }

    InuDev::CInuError CRosSensor::SensorCallback(std::shared_ptr<InuDev::CInuSensor> iStream, InuDev::EConnectionState iConnectionState, InuDev::CInuError iError)
    {
        RCLCPP_DEBUG_STREAM(logger, __INUROS_FUNCTION_NAME__ << ": " << getName());

        if (iError == InuDev::EErrorCode::eOK)
        {
            RCLCPP_INFO_STREAM(logger, __INUROS_FUNCTION_NAME__ << ": connection state = " << iConnectionState);
        }
        else
        {
            RCLCPP_ERROR_STREAM(logger, __INUROS_FUNCTION_NAME__ << ": connection state = " << iConnectionState << ", error = 0x" << std::hex << std::setw(8) << std::setfill('0') << int(iError));
        }

        switch (int(iError))
        {
        case InuDev::EErrorCodeExt::eUSBDisconnect:

            RCLCPP_ERROR_STREAM(logger, __INUROS_FUNCTION_NAME__ << ": Target disconnected");
            return InuDev::EErrorCode::eOK;
            break;

        case InuDev::EErrorCodeExt::eUSBConnect:

            RCLCPP_ERROR_STREAM(logger, __INUROS_FUNCTION_NAME__ << ": Target re-connected");
            return InuDev::EErrorCode::eOK;
            break;
        }

        return InuDev::EErrorCode::eOK;
    }

    int CRosSensor::GetNumSubscribers()
    {
        int n = 0;
        for (auto const& it : publisherList)
        {
            n += it->GetNumSubscribers();
        }

        publisherPrev = publisherCurr;
        publisherCurr = n;

        return publisherCurr;
    }

    void CRosSensor::timerCallback()
    {

        GetNumSubscribers();

        UpdatePublisher();

        if (sensor && !mLastKnownTemperature.compare_exchange_strong(mCurrentTemperature, mCurrentTemperature))
        {
            RCLCPP_INFO_STREAM(logger, __INUROS_FUNCTION_NAME__ << ": new sensor temperature: " << mLastKnownTemperature);
            RCLCPP_INFO_STREAM(logger, __INUROS_FUNCTION_NAME__ << ": Getting Calibration Data for " << getName());

            auto calibrationData = std::make_shared<InuDev::CCalibrationData>();
            InuDev::EErrorCode err = sensor->GetCalibrationData(*calibrationData.get());

            if (err == InuDev::EErrorCode::eOK)
            {
                mCalibrationData = calibrationData; // shared_ptr assigment
            }
            else
            {
                RCLCPP_ERROR_STREAM(logger, __INUROS_FUNCTION_NAME__ << ": Failed to retreive calibration data: 0x" << std::hex << std::setw(8) << std::setfill('0') << int(err));
            }
        }



    }

    std::vector<int> CRosSensor::GetSensors(uint32_t channel)
    {
        std::vector<int> sensors;

        sensors.clear();

        if (mChannels.find(channel) != mChannels.end())
        {

            auto hwc = mChannels[channel].ChannelSensorsID;

            for (auto& elem : hwc)
            {
                sensors.push_back(int(elem));
            }
        }

        return sensors;
    }

    std::shared_ptr<InuDev::CCalibrationData> CRosSensor::GetCalibrationData(int currTemp, int iChannelID)
    {
        mCurrentTemperature = currTemp;

        auto calibrationData = std::make_shared<InuDev::CCalibrationData>();
        sensor->GetCalibrationData(*calibrationData.get(), iChannelID, mCurrentTemperature);

        mCalibrationData = calibrationData; // shared_ptr assignemt

        return mCalibrationData;
    }

    void CRosSensor::InitializeParams()
    {
        rclcpp::Parameter param;
        getParam("ServiceID", "", param, false, "Device ID support for multiple sensors. empty is default. 1 or 2 can be used for multiple sensors");
        mServiceID = param.as_string();
        getParam("FPS", 15, param, true, "General FPS, Default: -1 (can be overriden for specific channels)");
        mDeviceParams.FPS = param.as_int();
        getParam("Resolution", 1, param, true, "0 - Default (Full), 1 - Binning, 2 - VerticalBInning, 3 - Full");
        mDeviceParams.SensorRes = (InuDev::ESensorResolution)param.as_int();
        getParam("RGBResolution", 1, param, true, "0 - Default (Full), 1 - Binning, 2 - VerticalBInning, 3 - Full");
        mRGBResolution = (InuDev::ESensorResolution)param.as_int();
        getParam("DepthResolution", 1, param, true, "0 - Default (Full), 1 - Binning, 2 - VerticalBInning, 3 - Full");
        mDepthResolution = (InuDev::ESensorResolution)param.as_int();

        // dynamic params which can be used from other classes
        getParam("RGBChannel", -1, param, true, "-1 - Default, usually 4 or 7");
        getParam("RGBOutputFormat", 3, param, true, "0 - eDefault (eBGRA, or eRGBA on Android), 1 - eRaw , 2 - eBGRA, 3- eRGBA, 4 - eBGR");
        getParam("RGBPostProcessing", 0, param, true, "0 - None, 1 - eRegistered, 4 - eGammaCorrect");
        getParam("RGBRegistrationChannel", -1, param, true, "Depth channel to register, Default: -1 (verify that output format is registered)");
        getParam("TrackingCameraInterleaveMode", -1, param, true, "Tracking camera interleave mode: -1 - interleaved, 0 - right, 1 - left");
        getParam("DepthChannel", -1, param, true, "-1 - Default");
        getParam("DepthOutputFormat", 0, param, true, "0 - Default (Depth), 1 - Raw , 2 - BGRA, 3- RGBA, 4 - Depth, 5- RGB");
        getParam("DepthPostProcessing", 255, param, true, "0 - none, 2 - blob , 4 - temporal, 8 - outlier removal, 16 - hole fill, 32 - static temporal, 255 - default as defined by the host");
        getParam("DepthRegistarionActive", 0, param, true, "Enable depth registration, Default: 0 (to activate depth registration set to 1)");
        mActivateDepthRegistration = (bool)param.as_int();
        getParam("DepthRegistarionChannel", -1, param, true, "RGB channel to register, Default: -1");
        mDepthRegistrationChannel = param.as_int();
        getParam("Show_Color", false, param, true, "Show RGB image in depth output");
        getParam("PointCloudFormat", 0, param, true, "0 - Default(XYZ) ; 1 - XYZRGBa (with registration)");
        getParam("PointCloudRegistrationChannel", -1, param, true, "RGB channel to register, -1 - default");
        getParam("ConvertPointCloudShortToFloat", true, param, true);
        getParam("ObjectDetectionType", "SSD", param, true, "SSD or YOLOV3");
        getParam("AutoExposure", true, param, true, "Auto Exposure flag On or Off");
        getParam("SensorID", 0, param, true, "Auto Exposure sensor ID");
        getParam("ExposureControl", 3500, param, true, "Exposure value (if AutoExposure is off)");
        getParam("Gain", 25, param, true, "Gain value (if AutoExposure is off)");
        getParam("UseROI", false, param, true, "Use ROI in Auto Exposure");
        getParam("ROITopLeftX", 0, param, true);
        getParam("ROITopLeftY", 0, param, true);
        getParam("ROIBottomRightX", 0, param, true);
        getParam("ROIBottomRightY", 0, param, true);
        getParam("SLAMPathSize", -1, param, true);

        getParam("Simplify_2", true, param, true, "Simplify 2");

        // Temporal_Filter
        getParam("Temporal_Filter_ROS", false, param, true);
        getParam("Temporal_Filter_SDK", false, param, true);
        // Hole_Fill_Filter
        getParam("Hole_Fill_Filter_ROS", false, param, true);
        getParam("Hole_Fill_Filter_SDK", false, param, true);
        // Passthrough_Filter
        getParam("Passthrough_Filter_ROS", false, param, true);
        getParam("Passthrough_Filter_SDK", false, param, true);

        // Outlier_Remove_Fitler
        getParam("Outlier_Remove_Fitler_ROS", false, param, true);
        getParam("Outlier_Remove_Fitler_SDK", false, param, true);

        getParam("Temporal_BufferFrames", 6, param, true);
        getParam("Temporal_ProcessAllPixel", false, param, true);
        getParam("Temporal_Threads", 1, param, true);

        // PT_zmin
        getParam("PT_zmin", 40, param, true);
        getParam("PT_zmax", 1000, param, true);
        getParam("PT_xmin", -1, param, true);
        getParam("PT_xmax", -1, param, true);
        getParam("PT_ymin", -1, param, true);
        getParam("PT_ymax", -1, param, true);

        // OR_percent
        getParam("OR_percent", 10, param, true);
        getParam("OR_min_dist", 35, param, true);
        getParam("HF_maxradius", 25, param, true);

        // PCOrder
        getParam("PC_ordered", false, param, true);
        getParam("PC_scale", 1, param, true);

        // ativate depth 2 point cloud
        getParam("Dept2PcSupportted", false, param, false);
    }

    template<typename T> void CRosSensor::getParam(std::string iParamName, T iDefaultValue, rclcpp::Parameter& oValue, bool iIsDynamic, std::string iDescription)
    {
        rcl_interfaces::msg::ParameterDescriptor descriptor;
        descriptor.read_only = !iIsDynamic;
        descriptor.description = iDescription;
        if (dynamicParams.find(iParamName) == dynamicParams.end())
        {
            node->declare_parameter(iParamName, rclcpp::ParameterValue(iDefaultValue), descriptor);
            if (node->get_parameter(iParamName, oValue))
            {
                RCLCPP_INFO_STREAM(logger, " ====== : " << iParamName << " = " << oValue);
                dynamicParams.insert(std::make_pair(iParamName, oValue));
            }
            else
            {
                RCLCPP_WARN_STREAM(logger, "Failed to load param: " << iParamName);
            }
        }
        else
        {
            oValue = dynamicParams.find(iParamName)->second;
        }

    }

    rcl_interfaces::msg::SetParametersResult CRosSensor::parametersCallback(const std::vector<rclcpp::Parameter>& parameters)
    {
        rcl_interfaces::msg::SetParametersResult result;
        result.successful = true;
        result.reason = "success";
        for (const auto& param : parameters)
        {
            RCLCPP_INFO_STREAM(logger, "Trying to find param name: " << param.get_name().c_str());

            if (dynamicParams.find(param.get_name().c_str()) != dynamicParams.end())
            {
                RCLCPP_INFO_STREAM(logger, "Recieved parameter name: " << param.get_name().c_str());
                RCLCPP_INFO_STREAM(logger, "Recieved parameter type: " << param.get_type_name().c_str());
                RCLCPP_INFO_STREAM(logger, "Recieved parameter value: " << param.value_to_string().c_str());
                dynamicParams.insert_or_assign(param.get_name(), param);
            }
            else
            {
                RCLCPP_INFO_STREAM(logger, "Can't find param with name: " << param.get_name().c_str());
            }
        }
        return result;
    }

    void CRosSensor::ReStart(bool fromThread)   //restart sensor
    {
        if (!sensor)
        {
            return;
        }

        restarting = true;
        // Log restart sensor
        InuDev::CInuError error = StopStream();
        error = StartStream();
        if (error == InuDev::EErrorCode::eOK)
        {
            RCLCPP_INFO_STREAM(logger, "Sensor started");
        }

        restarting = false;

        for (auto const& it : publisherList)
        {
            it->UpdatePublisherRecover();
        }
    }

    void CRosSensor::connectionCheckCallback()
    {
        if (sensor && !restarting)
        {
            InuDev::CInuSensor::ESensorState newState = sensor->GetState();
            RCLCPP_INFO_STREAM(logger, "InuSensor  state  ****** new state =  " << int(newState));

            if (newState == InuDev::CInuSensor::ESensorState::eUninitialized ||
                newState == InuDev::CInuSensor::ESensorState::eServiceNotConnected)
                ReStart(true);
            else
                state = newState;
        }

        timerCallback();
    }
}
