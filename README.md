
<h1 align="center">
   <img src="https://www.inuitive-tech.com/wp-content/uploads/2017/11/logo.svg" alt="Inuitive�" title="Inuitive�" />
</h1>

<p align="center">
  ROS Wrapper for Inuitive Cameras<br>
</p>

<hr>

## Table of Contents
* [ROS1 and ROS2 Legacy](#ros1-and-ros2-legacy)
* [Installation on Ubuntu](#installation-on-ubuntu)
  * [Step 1: Install ROS2 Humble](#step-1-install-ros2-humble)
  * [Step 2: Install Inuitive's SDK](#step-2-install-inuitives-sdk)
  * [Step 3: Install Inuitive ROS2 wrapper (InuROS)](#step-3-install-inuitive-ros2-wrapper-inuros)
* [Usage](#usage)
  * [Ensure the Inuitive service is running](#ensure-the-inuitive-service-is-running)
  * [Connect Inuitive camera](#connect-inuitive-camera)
  * [Execute InuROS (Inuitive's ROS wrapper)](#execute-inuros-inuitives-ros-wrapper)
* [InuROS Topics](#inuros-topics)
  * [All](#all)
  * [IR](#ir)
  * [Depth](#depth)
  * [Point Cloud](#point-cloud)
  * [RGB](#rgb)
  * [Fisheye (Wide FOV)](#fisheye-wide-fov)
  * [Features](#features)
  * [SLAM](#slam)
  * [IMU](#imu)
  * [CNN](#cnn)
* [InuROS Configurations](#inuros-configurations)
  * [Static configurations (requires restart)](#static-configurations-when-changed-requires-restarting-of-inuros)
  * [Runtime configurations](#runtime-configurations)
    * [RGB Configurations](#1-rgb-configurations)
    * [Depth Configurations](#2-depth-configurations)
    * [Depth Filters Configurations](#3-depth-filters-configurations)
    * [Point Cloud Configurations](#4-point-cloud-configurations)
    * [Object Detection Configurations](#5-object-detection-configurations)
    * [Auto Exposure Control Configurations](#6-auto-exposure-control-configurations)
    * [SLAM Configurations](#7-slam-configurations)

<hr>

# ROS1 and ROS2 Legacy 

**Inuitive ROS1 Support**  

  Inuitive supports ROS1 Melodic & Noetic for linux with AMDx64 and ARMx64 CPU architecture.
  For more info contact us:  info@inuitive-tech.com


**Inuitive ROS2 Support**  

Inuitive supports ROS2 Galactic & Humble for linux with AMDx64 and ARMx64 CPU architecture.
This document is referencing ROS2 Humble, for more info about using inuitive camera with ROS2 Galactic contact us: info@inuitive-tech.com  

    

# Installation on Ubuntu
  

## Step 1: Install ROS2 Humble 
  
- #### Ubuntu 22.04:  
  [ROS2 Humble](https://docs.ros.org/en/humble/Installation/Ubuntu-Install-Debians.html)

  
## Step 2: Install Inuitive's SDK
  

### APT Repository Configuration and Usage Guide

This guide provides instructions on how to configure and use the APT repository hosted on Amazon S3. This repository contains our custom Debian packages that can be installed and managed using the APT package manager.

#### Configuring your APT sources

To use the APT repository, you need to add it to your list of source repositories on any Debian or Ubuntu system. Follow these steps:

##### 1. Add the GPG Key:
   Import the GPG key used to sign our packages. This ensures the authenticity of the packages you download and install.

   ```bash
   wget -O - https://inu-debian-repo-test.s3.ap-south-1.amazonaws.com/public.key | sudo apt-key add -
   ```

This command downloads and adds the key to your system. This enables APT to verify the integrity and authenticity of packages from our repository.

##### 2. Add the Repository:
Next, add our repository to your APT sources:

```bash
    echo "deb [trusted=yes] https://inu-debian-repo-test.s3.ap-south-1.amazonaws.com/" focal main | sudo tee -a /etc/apt/sources.list.d/inu-debian-repo-test.list
```

  This command creates a new source file in apt's sources.list.d directory and adds our repository URL. It automatically detects your distribution's codename using lsb_release -cs. If this doesn't work or you want to target a different distribution, replace $(lsb_release -cs) with the appropriate codename.

##### 3. Update APT Index:
   To ensure your package lists are up to date, run:

```bash
    sudo apt update
```
    
   This command fetches the latest index of packages available from all configured sources, including our newly added repository.

##### 4. Install the SDK:  

   With the repository configured, you can install the SDK as follows:
  
```bash
    sudo apt install inudev
```  



## Step 3: Install Inuitive ROS2 wrapper (InuROS)

  
### Install dependencies
```bash 
sudo apt update
sudo apt install ros-humble-vision-msgs
``` 
  
### Option 1: Install using APT  



  With the repository configured, you can install the SDK as follows:  

*Configuring APT repository is decribed in "Step 2: Install Inuitive SDK"

```bash
sudo apt install ros-humble-inuros2
```
  
  
  
  
### Option 2: Install from source  
  
Before installing from source you should first "Install using apt" as described in the section above, then follow these steps:
#####  1. Create a ROS2 workspace  
```bash
      mkdir -p ~/ros2_ws/src
      cd ~/ros2_ws/src/
```
  
#####  2. Clone Inuitive ROS2 code  

```bash
      cd ~/ros2_ws/src
      git clone git@bitbucket.org:inuitive/inuros2.git
```

#####  3.  Source environment  
```bash
      source /opt/ros/humble/setup.bash
      cd ~/ros2_ws
```
#####  4. Build  
```bash
      cd ~/ros2_ws
      colcon build
```


# Usage


## Ensure the Inuitive service is running  
   

  - Installing the Inuitive SDK also installs the Inuitive service
  - To verify the service is running:  
```bash
  systemctl list-units --type=service --state=running | grep inu
```
  - If the service is running you should get this: 
```bash
  inuservice.service          loaded active running Inuitive Service
```
  - To stop the service: 
```bash
  service inuservice stop
```
  - To start the service: 
```bash
  service inuservice start
```
  - To view the service log: 
```bash
  cd /var/log
  sudo tail -f syslog
```
  - To view the service log you can also execute the service from command line:
```bash
  service inuservice stop
  cd /opt/Inuitive/InuDev/bin
  sudo ./InuService console 1
```


## Connect Inuitive camera


  - Inuitive camera uses USB3 (if you are using virtual machine make sure your USB is configured to support USB 3.1)
  - Open the service log or execute the service from command line
  - Connect the camera
  - Look for this message in the log **"Module is ready to work"** it will indicates that the camera is connected and ready to work



## Execute InuROS (Inuitive's ROS wrapper)


### From installation

- #### Source environment:
```bash
  source /opt/ros/humble/setup.bash
  ros2 launch inuros2 Inuros2.launch.py
```

### From build

- #### Source environment:
```bash
  cd ~/ros2_ws
source install/setup.bash
ros2 launch inuros2 Inuros2.launch.py
```  

# InuROS Topics

- ### All

```bash
> ros2 topic list

/camera/aligned_depth_to_color/image_raw
/camera/color/camera_info
/camera/color/image_raw
/camera/fisheye/features
/sensor/PointCloud2
/sensor_msgs/Image/Fisheye
/sensor_msgs/Image/Video/left/camera_info
/sensor_msgs/Image/Video/left/image
/sensor_msgs/Image/Video/right/camera_info
/sensor_msgs/Image/Video/right/image
/sensor_msgs/Image/camera_info
/sensor_msgs/Imu
/sensor_msgs/Path
/vision_msgs/Detections

```



- ### IR

Retrieves frames from the left or right IR (stereo) cameras

```bash
/sensor_msgs/Image/Video/right/image
/sensor_msgs/Image/Video/left/image
```
Retrieves IR cameras calibration info
```bash
/sensor_msgs/Image/Video/right/camera_info
/sensor_msgs/Image/Video/left/camera_info
```

- ### Depth
  

Retrieves depth frames generated from stereo IR cameras
```bash
/camera/aligned_depth_to_color/image_raw
```

- ### Point Cloud

Retrieves Point Cloud frames generated from depth
```bash
/sensor/PointCloud2
```

-  ### RGB

Retrieves frames from RGB camera
```bash
/camera/color/image_raw
```
Retrieves RGB camera calibration info
```bash
/camera/color/camera_info
```

- ### Fisheye (Wide FOV)


Retrieves frames from Fisheye cameras
```bash
/sensor_msgs/Image/Fisheye
```  

- ### Features

Retrieves features frames from the Fisheye cameras
```bash
/camera/fisheye/features
```

- ### SLAM


Retrieves SLAM frames from that were generated from the Fisheye cameras
```bash
/sensor_msgs/Path
```

- ### IMU
  

Retrieves IMU data from the Accelerometer and Gyroscope
```bash
/sensor_msgs/Imu
```

- ### CNN


Retrieves object detection info, to support this capability CNN should be installed as part of the SDK installation
```bash
/vision_msgs/Detections
```  

# InuROS Configurations
To configure the camera behaviour you can either update the values in the params.yaml located under /opt/ros/humble/share/inuros2/config file or launch RQT
  
```bash
ros2 run rqt_reconfigure rqt_reconfigure
```
Some of the values will require restarting ROS to take affect while others can be changed in run time 


## Static configurations (when changed, requires restarting of InuROS)

- #### FPS

General FPS, Default: -1, in this case the FPS value will be taken from the SDK configurations

- #### Resolution

Configures the resolution for all channels:   
0 - Default (Full), 1 - Binning, 2 - VerticalBinning, 3 - Full  
Note: The value can be override by the per channel type using RGBResolution & DepthResolution  

- #### RGBResolution  

0 - Default (Full), 1 - Binning, 2 - VerticalBinning, 3 - Full
- #### DepthResolution  

0 - Default (Full), 1 - Binning, 2 - VerticalBinning, 3 - Full  

- #### TrackingCameraInterleaveMode  

Tracking camera interleave mode: -1 - default interleaved, 1 - right camera, 2 - left camera  

- #### DepthRegistrationActive  

Enable depth registration, Default: 0 (to activate depth registration set to 1)  

- #### DepthRegistrationChannel  

RGB channel to register, Default: -1



## Runtime configurations

### 1. RGB Configurations:

- ##### RGBChannel  

RGBChannel: -1  

- ##### RGBOutputFormat  

eDefault - 0        Provides CImageFrames with CImageFormat::eBGRA, on Android CImageFormat::eRGBA  
      
eRaw     - 1        Provides CImageFrames as streamed by Inuitive chip, no additional processing on Host    

eBGRA    - 2        Provides CImageFrames of CImageFormat::eBGRA format    

eRGBA    - 3        Provides CImageFrames of CImageFormat::eRGBA format    

eBGR     - 4        Provides CImageFrame of CImageFormat::eBGR format   

- ##### RGBPostProcessing  

1 - eRegistered, 4 - eGammaCorrect 

- ##### RGBRegistrationChannel  

Depth channel to register, Default: -1

### 2. Depth Configurations:

- ##### DepthOutputFormat  

0 - Default (Depth), 1 - Raw , 2 - BGRA, 3- RGBA, 4 - Depth, 5- RGB  

- ##### DepthPostProcessing  

Bitwise value, enabling to activate one or more filters, the default value "255" will activate the recommended filters defined in the Inuitive SDK configuration:  
0 - none, 2 - blob , 4 - temporal, 8 - outlier removal, 16 - hole fill, 32 - static temporal, 255 - default  

- ##### Show_Color  

Show Depth with Color true/false flag

### 3. Depth Filters Configurations:
The depth filters are depth post processing algorithms intended to improve Inuitive's cameras depth quality.  
The depth filters introduced in InuROS configuration file are:  

- ***Temporal (Static)***
- ***Outliers Removal***
- ***Hole fill***    

These are legacy filters, and their use is discouraged as they may degrade Depth stream performance.  

Instead there are two newer filters which are better in performance and quality, and which are executed on Inuitive's camera chip:  

- ***Temporal***  
- ***Blob***  

These filters are executed by default on most of Inuitive's cameras, so if the default value of "255" is set to "DepthPostProcessing" configuration, these filters will be active.   
Note: "255" is the default value of "DepthPostProcessing" so it is advisable not to change it.  
The upcoming versions of InuROS will enable to configure these filters.  

- ***Passthrough*** 

Sets a value of invalid to any pixel exceeding the defined threshold. Unlike the previous filters (Static Temporal, Outliers Removal, Hole Filling) is ok to use and should not impact the performance of the depth stream, however it is recommended to activate this filter in the SDK. 


#### 3.1. Static Temporal configurations:


Note:  It is not recommended to activate this filter.

This filter take care of the outliers which appears due to temporal noise. 
This filter uses information from consecutive frames.

- #### Temporal_Filter_ROS

Enabling this activates the filter in the InuROS code, meaning it runs on the ROS side instead of Inuitive's service.

- #### Temporal_Filter_SDK

Enabling to activate the filter inside Inuitive's service side.

The parameters of the filter can only be changed before the depth stream was activated (while the depth stream is active it is not possible to update the filter parameters).

- #### Temporal_BufferFrames

The number of consecutives frames to consider 

- #### Temporal_ProcessAllPixel

Defines whether to calculate pixel value by the algorithm if it has a valid value 

- #### Temporal_Threads

The number of threads to use for the filter execution


#### 3.2. Outlier Removal Configurations:</b>

Removes blob from the depth image  

- #### Outlier_Remove_Filter_ROS  

Enabling this activates the filter in the InuROS code, meaning it runs on the ROS side instead of Inuitive's service.

- #### Outlier_Remove_Filter_SDK  

Enabling to activate the filter inside Inuitive's service side.  

You can change the filter parameters while the depth stream is active.  

- #### OR_percent 

When identified component is less than max component * OR_percent the component will be removed.  

- #### OR_min_dist  

Z min dist in mm between components.


#### 3.3. Hole Fill Configurations:

The hole fill filter looks for small holes and fill these holes based on depth values taken from close pixels.
- #### Hole_Fill_Filter_ROS
Enabling this activates the filter in the InuROS code, meaning it runs on the ROS side instead of Inuitive's service.

- #### Hole_Fill_Filter_SDK  

Enabling to activate the filter inside Inuitive's service side.  
The parameters of the filter can be changed while the depth stream is active.  

- #### HF_maxradius  

Defines the radius threshold were each  hole with bigger radius than the defined will not be filled.  The value is in mm.



#### 3.4. Passthrough Configurations:
  
The pass through filter sets a value of invalid to any pixel exceeding the defined threshold.

- #### Passthrough_Filter_ROS

Enabling this activates the filter in the InuROS code, meaning it runs on the ROS side instead of Inuitive's service.

- #### Passthrough_Filter_SDK

Enabling to activate the filter inside Inuitive's service side.  
In case the filter is activated in the SDK only the z values thresholds will be take into account.

- #### PT_zmin

Value is in mm  

- #### PT_zmax  

Value is in mm  

- #### PT_xmin  

Value is in mm, applicable only when Passthrough_Filter_ROS is set to true  

- #### PT_xmax  

Value is in mm, applicable only when Passthrough_Filter_ROS is set to true  

- #### PT_ymin  

Value is in mm, applicable only when Passthrough_Filter_ROS is set to true  

- #### PT_ymax  

Value is in mm, applicable only when Passthrough_Filter_ROS is set to true


### 4. Point Cloud Configurations:
- #### PointCloudFormat  

0 - Default(XYZ) ; 1 - XYZRGBa (with registration)  

- #### PointCloudRegistrationChannel  

RGB channel to register, 0 - IR, 4 - RGB  

- #### ConvertPointCloudShortToFloat  

When point cloud is generated by the FW, point cloud format is in short (2 bytes per pixel) so it is necessary to convert to float to be able to present it in rviz.  
Note: not all our camera models support point cloud from FW. In the case of M4.5 point cloud is generated in the FW.  

- #### PC_ordered  

When set to false invalid points (z=0) will be skipped and points will be kept in 1D unordered grid.  
When set to true invalid points (z=0) will be kept as (x=0, y=0, z=0) and points will be kept in 2D grid (like an image).  

- #### Dept2PcSupportted  

Enables to activate the point cloud generation inside the ROS code from received depth frames.  
If the value will be set to true then this topic will be available "/sensor/depth2pc"  

- #### PC_scale  

Enabled only when point cloud is generated in ROS (when Dept2PcSupportted is set to true) to scale the xyz value.  
By default the point cloud values are provided in mm so for example to receive the values in meters the value should be set to 1000 to keep the value in mm it should be set to 1.  

- #### Simplify_2  

Enabled only when point cloud is generated in ROS (when Dept2PcSupportted is set to true).  
Will downsample the number of points x2

### 5. Object Detection Configurations:
- #### ObjectDetectionType  

Enables to select from 3 types of CNN to be used for object detection, either SSD or YOLOV3 or YOLOV7

### 6. Auto Exposure Control Configurations:
Allows control over the exposure functionality, changing these parameters will take affect only while a stream associated with the sensor id  is active.  

- #### SensorID  

Identifies the senor  

- #### AutoExposure  

When set to true the exposure related parameters will be automatically calculated in the camera chip.  

- #### ExposureControl  

Sensor exposure time  

- #### Gain  

Sensor Gain  

- #### UseROI  

When set to true (and AutoExposure is also true), the next four parameters automatically calculate exposure values based on lighting in the specified ROI (region of interest).  

- #### ROITopLeftX  

Top left X value of the of the ROI rectangle  

- #### ROITopLeftY  

Top left Y value of the of the ROI rectangle  

- #### ROIBottomRightX  

Bottom right X value of the of the ROI rectangle  

- #### ROIBottomRightY  

Bottom right Y value of the of the ROI rectangle


### 7. SLAM Configurations:
- #### SLAMPathSize  

Defines the maximum size of array of poses that represents a Path.  
Set this value to -1 for an endless path.