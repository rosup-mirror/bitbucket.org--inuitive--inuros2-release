SET(CMAKE_SYSTEM_NAME Linux)
SET(CMAKE_SYSTEM_PROCESSOR arm64)
SET(CMAKE_PLATFORM_NAME linux_gcc-7.3_armv8)

if (NOT LOCAL_RESOURCES)
# build on target platform
	set(CMAKE_C_COMPILER $ENV{LINUX_ARMV8_BIN_PATH}/$ENV{LINUX_ARMV8_PREFIX}gcc)
	set(CMAKE_CXX_COMPILER $ENV{LINUX_ARMV8_BIN_PATH}/$ENV{LINUX_ARMV8_PREFIX}g++)
endif()

set(CMAKE_CXX_STANDARD 17)

set(CMAKE_FIND_ROOT_PATH_MODE_PROGRAM NEVER)
set(CMAKE_FIND_ROOT_PATH_MODE_LIBRARY ONLY)
set(CMAKE_FIND_ROOT_PATH_MODE_INCLUDE ONLY)
set(CMAKE_FIND_ROOT_PATH_MODE_PACKAGE ONLY)

set(OpenCV_Required_Libs opencv_imgcodecs opencv_flann opencv_imgproc opencv_highgui opencv_ml opencv_video opencv_objdetect opencv_photo opencv_features2d opencv_calib3d opencv_stitching opencv_core)
