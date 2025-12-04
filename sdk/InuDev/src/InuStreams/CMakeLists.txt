################################################################################
# InuStreams cmake project 
# 
# Copyright (C) 2014 All rights reserved to Inuitive
################################################################################

cmake_minimum_required(VERSION 3.15.0 FATAL_ERROR)

set(CMAKE_SYSTEM_VERSION 10.0 CACHE STRING "" FORCE)

# Need to read the version from Version.h or overwrite it in the build script
project(InuStreams LANGUAGES CXX VERSION 1.0)

message("================\nBuilding project ${PROJECT_NAME}\n================")

################################################################################
# Source groups
################################################################################
set(AI
    "../../../include/CnnAppFrame.h"
    "AI/CnnAppStreamImp.h"
    "AI/CnnFrameImp.h"
    "AI/CnnStreamImp.h"
    "AI/GeneralCnnFrameImp.h"
    "AI/CnnAppFrame.cpp"
    "AI/CnnAppStreamImp.cpp"
    "AI/CnnFrameImp.cpp"
    "AI/CnnStreamImp.cpp"
    "AI/GeneralCnnFrameImp.cpp"
    
)
source_group("AI" FILES ${AI})

set(Client
    "Client/UserDefinedStreamImp.h"
    "Client/UserDefinedtStreamImp.cpp"
)
source_group("Client" FILES ${Client})

set(Depth
    "Depth/DepthStreamImp.h"
    "Depth/DepthStreamImp.cpp"
    "Depth/DepthPropertiesImp.h"
    "Depth/DepthPropertiesImp.cpp"
)
source_group("Depth" FILES ${Depth})

set(FT
    "FT/FeaturesTrackingFrameImp.h"
    "FT/FeaturesTrackingStreamImp.h"
    "FT/FeaturesTrackingFrame.cpp"
    "FT/FeaturesTrackingFrameImp.cpp"
    "FT/FeaturesTrackingStreamImp.cpp"
)
source_group("FT" FILES ${FT})

set(General
    "General/BaseGeneralFrameImp.h"
    "General/BaseFrameImp.h"
    "General/BaseStreamImp.h"
    "General/GeneralFrameImp.h"
    "General/StreamsConfigParams.h"
    "General/BaseFrameImp.cpp"
    "General/BaseGeneralFrameImp.cpp"
    "General/BaseStreamImp.cpp"
    "General/FrameStatistics.cpp"
    "General/GeneralFrame.cpp"
    "General/GeneralFrameImp.cpp"
    "General/ImageFrame.cpp"
    "General/InuError.cpp"
    "General/StreamsConfigParams.cpp"
)
if(CMAKE_VS_PLATFORM_NAME)
    set(General 
        ${General}
        "resource.h"
        "targetver.h"
        "General/dllmain.cpp"
        "InuStreams.rc"
    )
endif()
source_group("General" FILES ${General})

set(Histogram
    "Histogram/HistogramStreamImp.h"
    "Histogram/HistogramStreamImp.cpp"
)
source_group("Histogram" FILES ${Histogram})

set(Imu
    "Imu/ImuStreamImp.h"
    "Imu/ImuStreamImp.cpp"
)
source_group("Imu" FILES ${Imu})

set(Injection
    "Injection/InjectionStreamImp.cpp"
    "Injection/InjectionStreamImp.h"
)
source_group("Injection" FILES ${Injection})

set(Interfaces
    "../../../include/BaseFrame.h"
    "../../../include/BaseInputStream.h"
    "../../../include/BaseOutputStream.h"
    "../../../include/BasePointCloudStream.h"
    "../../../include/BaseStream.h"
    "../../../include/CalibrationData.h"
    "../../../include/CnnAppStream.h"
    "../../../include/CNNDefs.h"
    "../../../include/CnnStream.h"
    "../../../include/DepthProperties.h"
    "../../../include/DepthStream.h"
    "../../../include/FeaturesTrackingData.h"
    "../../../include/FeaturesTrackingFrame.h"
    "../../../include/FeaturesTrackingStream.h"
    "../../../include/FrameStatistics.h"
    "../../../include/GeneralFrame.h"
    "../../../include/HistogramStream.h"
    "../../../include/HwInformation.h"
    "../../../include/ImageFormats.h"
    "../../../include/ImageFrame.h"
    "../../../include/ImageStream.h"
    "../../../include/ImageRegisteredStream.h"
    "../../../include/ImuStream.h"
    "../../../include/InjectionStream.h"
    "../../../include/InuDefs.h"
    "../../../include/InuError.h"
    "../../../include/InuSensor.h"
    "../../../include/InuStreams.h"
    "../../../include/PointCloudFrame.h"
    "../../../include/PointCloudStream.h"
    "../../../include/SlamStream.h"
    "../../../include/StreamsExport.h"
    "../../../include/StereoImageStream.h"
    "../../../include/UserDefinedStream.h"
    "../../../include/SlamMap.h"
    "../../../include/TemperaturesStream.h"
    "../../../include/SuperFrame.h"
)
source_group("Interfaces" FILES ${Interfaces})

set(InterfacesExt
    "../../../include/ImuStreamExt.h"
    "../../../include/InuSensorExt.h"
    "../../../include/Version.h"
)
source_group("InterfacesExt" FILES ${InterfacesExt})

set(IPC
    "IPC/IpcClient.h"
    "IPC/IpcClientDirect.h"
    "IPC/IpcClientLocalSocket.h"
    "IPC/IpcClientMessageQueue.h"
    "IPC/IpcClientTcp.h"
    "IPC/IpcClient.cpp"
    "IPC/IpcClientDirect.cpp"
    "IPC/IpcClientLocalSocket.cpp"
    "IPC/IpcClientMessageQueue.cpp"
    "IPC/IpcClientTcp.cpp"
)
source_group("IPC" FILES ${IPC})

if(CMAKE_VS_PLATFORM_NAME)
    set (IPC_WIN
        "IPC/IpcClientMessageQueueWindows.cpp"
        "IPC/IpcClientMessageQueueWindows.h")
    source_group("IPC_WIN" FILES ${IPC_WIN})
else()
    set(IPC_WIN "")
endif()

set(PointCloud
    "PointCloud/PointCloudFrameImp.h"
    "PointCloud/PointCloudStreamImp.h"
    "PointCloud/PointCloudFrame.cpp"
    "PointCloud/PointCloudFrameImp.cpp"
    "PointCloud/PointCloudStreamImp.cpp"
)
source_group("PointCloud" FILES ${PointCloud})

set(Sensor
    "Sensor/ControllerStreamImp.h"
    "Sensor/InuSensorImp.h"
    "Sensor/SensorStreamImp.h"
    "Sensor/HwInformation.cpp"
    "Sensor/InuSensor.cpp"
    "Sensor/InuSensorExt.cpp"
    "Sensor/InuSensorImp.cpp"
    "Sensor/ControllerStreamImp.cpp"
    "Sensor/SensorStreamImp.cpp"
    "Sensor/InjectFrame2Stream.h"
    "Sensor/InjectFrame2Stream.cpp"
)
source_group("Sensor" FILES ${Sensor})

set(Slam
    "Slam/SlamStreamImp.h"
    "Slam/SlamStreamImp.cpp"
    "Slam/SlamFrame.cpp"
    "Slam/SlamMapImp.h"
    "Slam/SlamMapImp.cpp"
)
source_group("Slam" FILES ${Slam})

set(Stereo
    "Stereo/StereoImageStreamImp.h"
    "Stereo/StereoImageStreamImp.cpp"
)
source_group("Stereo" FILES ${Stereo})

set(Temperature
    "Temperatures/TemperaturesStreamImp.h"
    "Temperatures/TemperaturesStreamImp.cpp"
)
source_group("Temperature" FILES ${Temperature})

set(SuperFrame
    "SuperFrame/SuperFrameImp.h"
    "SuperFrame/SuperFrameImp.cpp"
    "SuperFrame/SuperFrameBuilder.h"
    "SuperFrame/SuperFrameBuilder.cpp"
)
source_group("SuperFrame" FILES ${SuperFrame})

set(Image
    "Image/ImageFrameImp.h"
    "Image/ImageFrameImp.cpp"
    "Image/ImageStreamImp.h"
    "Image/ImageStreamImp.cpp"
)
source_group("Image" FILES ${Image})

set(ALL_FILES
    ${AI}
    ${Client}
    ${Depth}
    ${FT}
    ${General}
    ${Histogram}
    ${Imu}
    ${Injection}
    ${Interfaces}
    ${InterfacesExt}
    ${IPC}
    ${IPC_WIN}
    ${PointCloud}
    ${Sensor}
    ${Slam}
    ${Stereo}
    ${Temperature}
    ${SuperFrame}
    ${Image}
)

################################################################################
# Additional Global Settings(add specific info there)
# must be defined before the target definition
################################################################################
include(../../../cmake/global_settings.cmake)


################################################################################
# Target
################################################################################
add_library(${PROJECT_NAME} SHARED ${ALL_FILES})

add_dependencies(${PROJECT_NAME} InuDevUtilities)

set(ROOT_NAMESPACE InuStreams)

################################################################################
# Output directory
################################################################################
if(CMAKE_VS_PLATFORM_NAME)
    set_target_properties(${PROJECT_NAME} PROPERTIES
        # On Windows need to set the Runtime folder in order to control the build path
        RUNTIME_OUTPUT_DIRECTORY   "${CMAKE_CURRENT_SOURCE_DIR}/../../../bin/${CMAKE_VS_PLATFORM_NAME}/$<CONFIG>/"
        ARCHIVE_OUTPUT_DIRECTORY   "${CMAKE_CURRENT_SOURCE_DIR}/../../../lib/${CMAKE_VS_PLATFORM_NAME}/$<CONFIG>/"
        DEBUG_POSTFIX "d"
    )  
else()
   set_target_properties(${PROJECT_NAME} PROPERTIES
       LIBRARY_OUTPUT_DIRECTORY   "${CMAKE_CURRENT_SOURCE_DIR}/../../../bin/${CMAKE_PLATFORM_NAME}"
   )
endif()
      
################################################################################
# Boost
################################################################################
set(Boost_Required_Libs system filesystem chrono regex thread atomic)
include(../../../cmake/boost.cmake)

################################################################################
# Compile and link common defintions 
################################################################################
include(../../../cmake/compile_link_general.cmake)

add_compile_definitions(${PROJECT_NAME} PRIVATE INUSTREAMS_EXPORTS)

################################################################################
# Include directories
################################################################################
target_include_directories(${PROJECT_NAME} PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/.
        ${CMAKE_CURRENT_SOURCE_DIR}/../InuDevUtilities
        ${CMAKE_CURRENT_SOURCE_DIR}/../../../include
        ${FW_ROOT}/nu4000c0/app/api/common
        )

################################################################################
# Link
################################################################################

set(ADDITIONAL_LIBRARY_DEPENDENCIES
    $<$<PLATFORM_ID:Windows>:
        $<$<CONFIG:Debug>:
            InuCommonUtilitiesd.lib
            InuDevUtilitiesd.lib >
        $<$<CONFIG:Release,RelWithDebInfo>:
            InuCommonUtilities.lib
            InuDevUtilities.lib >>
    $<$<OR:$<PLATFORM_ID:Linux>,$<PLATFORM_ID:Android>>:
        InuCommonUtilities
        InuDevUtilities >
)

target_link_libraries(${PROJECT_NAME} PUBLIC "${BASIC_LIBRARY_DEPENDENCIES}" "${ADDITIONAL_LIBRARY_DEPENDENCIES}")

target_link_directories(${PROJECT_NAME} PUBLIC
    $<$<PLATFORM_ID:Windows>:
        ${CMAKE_CURRENT_SOURCE_DIR}/../../../lib/${CMAKE_VS_PLATFORM_NAME}/ >
    $<$<OR:$<PLATFORM_ID:Linux>,$<PLATFORM_ID:Android>>:
        ${CMAKE_CURRENT_SOURCE_DIR}/../../../bin/${CMAKE_PLATFORM_NAME}/ >
)

