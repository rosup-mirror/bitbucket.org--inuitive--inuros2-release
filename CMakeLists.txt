cmake_minimum_required(VERSION 3.16)


set(USE_CONAN FALSE)
set(INUSTREAMS_ONLY TRUE)
set(INU_COMMON_ROOT ${CMAKE_SOURCE_DIR}/inucommon)
set(BUILD_WITHOUT_ALGO_RUNTIME TRUE)
set(BUILTIN_THIRD_PARTY TRUE)
set(LOCAL_RESOURCES TRUE)

# ---- Pick platform deterministically, BEFORE project() ----
# Preferred: pass -DPLATFORM=aarch64 or -DPLATFORM=x86_64
set(PLATFORM "" CACHE STRING "Target platform (aarch64|x86_64)")
message(STATUS "Platfrom before: " ${PLATFORM})

# Fallback: detect host arch if PLATFORM not provided
if(NOT PLATFORM)
  # Try uname -m (works on Linux even before project())
  execute_process(
    COMMAND uname -m
    OUTPUT_VARIABLE _HOST_ARCH
    OUTPUT_STRIP_TRAILING_WHITESPACE
    ERROR_QUIET
  )
  string(TOLOWER "${_HOST_ARCH}" _HOST_ARCH_LC)

  if(_HOST_ARCH_LC MATCHES "^(aarch64|arm64)$")
    set(PLATFORM aarch64)
  elseif(_HOST_ARCH_LC MATCHES "^(x86_64|amd64|x64)$")
    set(PLATFORM x86_64)
  elseif(_HOST_ARCH_LC MATCHES "^armv7" OR _HOST_ARCH_LC MATCHES "^armv8")
    # map 32/other arm as needed:
    set(PLATFORM aarch64)  # <- change if you really target 32-bit
  endif()
endif()

message(STATUS "Platfrom After: " ${PLATFORM})

# Select and include platform file BEFORE project()
if(PLATFORM STREQUAL "aarch64")
  set(_plat_file "${CMAKE_SOURCE_DIR}/sdk/cmake/linux_gcc-7.3_armv8.cmake")
elseif(PLATFORM STREQUAL "x86_64")
  set(_plat_file "${CMAKE_SOURCE_DIR}/sdk/cmake/linux_gcc-7.4_x86_64.cmake")
else()
  message(FATAL_ERROR
    "Couldn’t detect PLATFORM. Pass -DPLATFORM=aarch64 or -DPLATFORM=x86_64 "
    "(uname -m='${_HOST_ARCH}')")
endif()

if(NOT EXISTS "${_plat_file}")
  message(FATAL_ERROR "Platform file not found: ${_plat_file}")
endif()
include("${_plat_file}")

project(inuros2)

message(STATUS "add the SDK -  ${CMAKE_SOURCE_DIR}/sdk")
add_subdirectory(${CMAKE_SOURCE_DIR}/sdk sdk) 

## Paths for InuDev components. May be overriden externally.
if(DEFINED ENV{INUITIVE_STREAMS_INCLUDE})
  set(INUITIVE_STREAMS_LIBS $ENV{INUITIVE_STREAMS_LIBS})
  set(INUITIVE_STREAMS_INCLUDE $ENV{INUITIVE_STREAMS_INCLUDE})
  set(INUITIVE_COMMON_INCLUDE $ENV{INUITIVE_COMMON_INCLUDE})
  set(INUITIVE_BIN $ENV{INUITIVE_BIN})
  set(INUITIVE_INUSW_INCLUDE_DIR $ENV{INUITIVE_INUSW_INCLUDE_DIR})
  
  include_directories(include
        src/filter
        /usr/include/eigen3
        /opt/ros/$ENV{ROS_DISTRO}/include
        /opt/ros/$ENV{ROS_DISTRO}/include/pcl_msgs
	/opt/Inuitive/InuDev/include/InuCommon
        ${INUITIVE_STREAMS_INCLUDE}
        )
else()
  include_directories(include
	src/filter
        /usr/include/eigen3
        /opt/ros/$ENV{ROS_DISTRO}/include
        /opt/ros/$ENV{ROS_DISTRO}/include/pcl_msgs
        /opt/ros/$ENV{ROS_DISTRO}/include/InuDev
        $ENV{PCL_ROOT}
        sdk/include
        inucommon/include
        )
  link_directories(
	sdk/bin/${CMAKE_PLATFORM_NAME} 
  	inucommon/bin/${CMAKE_PLATFORM_NAME}
  	)
endif()


if(CMAKE_COMPILER_IS_GNUCXX OR CMAKE_CXX_COMPILER_ID MATCHES "Clang")
  add_compile_options(-Wall -Wextra -Wpedantic)
endif()


SET(USE_PC_FILTER false CACHE BOOL "whether using point cloud filter")
if (USE_PC_FILTER)
   add_definitions(-DUSE_PC_FILTER)
endif()

#add_definitions(-DUSE_LIFECYCLE_MANAGEMENT)


if(NOT( ($ENV{ROS_DISTRO} MATCHES "foxy") OR ($ENV{ROS_DISTRO} MATCHES "galactic") OR ($ENV{ROS_DISTRO} MATCHES "eloquent")))
    set(HIGH_ROS "1")
    add_definitions("-DHIGH_ROS=${HIGH_ROS}")
endif()

if($ENV{ROS_DISTRO} MATCHES "humble")
    set(HIGH_ROS "1")
    add_definitions("-DHIGH_ROS=${HIGH_ROS}")
endif()


set(src_filter
  src/filter/depth2pc.cpp
  src/filter/space_filter.cpp
  src/filter/temporal_filter.cpp
)

if (USE_PC_FILTER)
  set(src_filter
    ${src_filter}
    src/filter/pc_filter.cpp
  )
endif()

# find dependencies
find_package(ament_cmake REQUIRED)
find_package(cv_bridge REQUIRED)
find_package(image_transport REQUIRED)
find_package(rclcpp REQUIRED)
find_package(rclcpp_components REQUIRED)
find_package(rosidl_default_generators REQUIRED)
find_package(rclcpp_lifecycle REQUIRED)
find_package(std_msgs REQUIRED)
find_package(sensor_msgs REQUIRED)
find_package(nav_msgs REQUIRED)
#find_package(inuros2_messages REQUIRED)
find_package(vision_msgs REQUIRED)
find_package(PCL REQUIRED)
find_package(pcl_conversions REQUIRED)
#find_package(pcl_ros REQUIRED)
find_package(sensor_msgs REQUIRED)
find_package(pcl_msgs REQUIRED)
find_package(yaml_cpp_vendor REQUIRED)

#find_library(InuSw_Streams_Lib REQUIRED NAMES InuStreams PATHS ${INUITIVE_STREAMS_LIBS})
#find_library(InuSw_CommonUtils_Lib REQUIRED NAMES InuCommonUtilities PATHS ${INUITIVE_STREAMS_LIBS})
# uncomment the following section in order to fill in
# further dependencies manually.
# find_package(<dependency> REQUIRED)

set (SOURCES
        ${src_filter}
        src/ros_publisher.cpp
        src/ros_sensor.cpp
        src/ros_webcam_publisher.cpp
        src/ros_publisher_bookkeeping.cpp
        src/inuros2_node_factory.cpp
        src/ros_fisheye_publisher.cpp
        src/ros_imu_publisher.cpp
        src/ros_slam_publisher.cpp
        src/ros_video_publishers_base.cpp
        src/ros_video_publisher.cpp
        src/ros_depth_publisher.cpp
        src/ros_pointcloud_publisher.cpp
        src/ros_features_publisher.cpp
        src/ros_objectdetection_publisher.cpp
        )

set (INCLUDES
        include/ros_sensor.h
        include/ros_publisher.h
        include/ros_webcam_publisher.h
        include/ros_publisher_bookkeeping.h
        include/inuros2_node_factory.h
        include/ros_fisheye_publisher.h
        include/ros_imu_publisher.h
        include/ros_slam_publisher.h
        include/ros_video_publishers_base.h
        include/ros_video_publisher.h
        include/ros_depth_publisher.h
        include/ros_pointcloud_publisher.h
        include/ros_features_publisher.h
        include/ros_objectdetection_publisher.h
        include/config.h
        #~/ros2_ws/src/build/inuros2/rosidl_generator_cpp/inuros2/msg/features.hpp
        )

set(dependencies
    cv_bridge
    rclcpp
    rclcpp_components
    image_transport
    std_msgs
    sensor_msgs
    nav_msgs
    #inuros2_messages
    vision_msgs
    rclcpp_lifecycle
    PCL
    pcl_conversions
#    pcl_ros
    pcl_msgs
    yaml_cpp_vendor
    )

set(library_name inuros2_node)

rosidl_generate_interfaces(${PROJECT_NAME}
  "msg/Features.msg"
  DEPENDENCIES std_msgs
)

add_library(${library_name} SHARED
        ${INCLUDES}
        ${SOURCES}
        )


if(($ENV{ROS_DISTRO} MATCHES "foxy") OR ($ENV{ROS_DISTRO} MATCHES "galactic") OR ($ENV{ROS_DISTRO} MATCHES "eloquent"))
  rosidl_target_interfaces(${library_name} ${PROJECT_NAME} "rosidl_typesupport_cpp")
else()
  rosidl_get_typesupport_target(cpp_typesupport_target "${PROJECT_NAME}" "rosidl_typesupport_cpp")
  target_link_libraries(${library_name} "${cpp_typesupport_target}")  
endif()



#target_include_directories(${library_name} PUBLIC
#  $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
#  $<INSTALL_INTERFACE:include>
#        ${OpenCV_INCLUDE_DIRS}
#        ${INUITIVE_INCLUDE_DIRS}
#        ${INUITIVE_COMMON_INCLUDE}
#        )

ament_target_dependencies(${library_name}
${dependencies}
)

target_link_libraries(${library_name}
        InuStreams
        InuCommonUtilities
        -lstdc++fs
        ${catkin_LIBRARIES}
        #${INUITIVE_BIN}/libopencv_highgui.so.4.5
        #${INUITIVE_BIN}/libopencv_imgcodecs.so.4.5
        #${INUITIVE_BIN}/libopencv_imgproc.so.4.5
        #${INUITIVE_BIN}/libopencv_core.so.4.5
        )

install(TARGETS ${library_name}
ARCHIVE DESTINATION lib
LIBRARY DESTINATION lib
RUNTIME DESTINATION bin
)

rclcpp_components_register_node(${library_name}
  PLUGIN "inuros2::CInuDevRosNodeFactory"
  EXECUTABLE inuros2_camera_node
)

target_include_directories(inuros2_camera_node PUBLIC
  $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
  $<INSTALL_INTERFACE:include>
        ${OpenCV_INCLUDE_DIRS}
        ${INUITIVE_INCLUDE_DIRS}
        ${INUITIVE_COMMON_INCLUDE}
        ${INUITIVE_INUSW_INCLUDE_DIR}
        )
target_compile_features(inuros2_camera_node PUBLIC c_std_99 cxx_std_17)  # Require C99 and C++17

#target_link_libraries(${PROJECT_NAME}
#  ${InuSw_Streams_Lib}
#)

## Specify libraries to link a library or executable target against
target_link_libraries(inuros2_camera_node
        InuStreams
        InuCommonUtilities
        -lstdc++fs
        ${catkin_LIBRARIES}
        #${INUITIVE_BIN}/libopencv_highgui.so.4.5
        #${INUITIVE_BIN}/libopencv_imgcodecs.so.4.5
        #${INUITIVE_BIN}/libopencv_imgproc.so.4.5
        #${INUITIVE_BIN}/libopencv_core.so.4.5
        )

        
ament_target_dependencies(inuros2_camera_node
${dependencies}
)

  # Install binaries
install(TARGETS inuros2_camera_node
ARCHIVE DESTINATION lib
LIBRARY DESTINATION lib
RUNTIME DESTINATION bin
)

# Install headers
install(
DIRECTORY include/
DESTINATION include
)

install(FILES
    sdk/bin/${CMAKE_PLATFORM_NAME}/libInuStreams.so
    inucommon/bin/${CMAKE_PLATFORM_NAME}/libInuCommonUtilities.so
    DESTINATION lib
)

# Install launch files
install(DIRECTORY
  launch
  DESTINATION share/${PROJECT_NAME}
  )

install(DIRECTORY
  config
  DESTINATION share/${PROJECT_NAME}
)

if(BUILD_TESTING)
  find_package(ament_lint_auto REQUIRED)
  # the following line skips the linter which checks for copyrights
  # comment the line when a copyright and license is added to all source files
  set(ament_cmake_copyright_FOUND TRUE)
  # the following line skips cpplint (only works in a git repo)
  # comment the line when this package is in a git repo and when
  # a copyright and license is added to all source files
  set(ament_cmake_cpplint_FOUND TRUE)
  ament_lint_auto_find_test_dependencies()
endif()

ament_export_include_directories(include)
ament_export_libraries(${library_name})
ament_export_dependencies(${dependencies} )

ament_package()
