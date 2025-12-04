
####################
# Global settins for all projects
####################


################################################################################
# Set the platform name
################################################################################
if (CMAKE_VS_PLATFORM_NAME)
    set(CMAKE_PLATFORM_NAME ${CMAKE_VS_PLATFORM_NAME})
    set(MS_CONFIG_FOLDER ${CMAKE_BUILD_TYPE})
    if (CMAKE_BUILD_TYPE STREQUAL "RelWithDebInfo")
        # Deliverables should be taken from release version
        set(MS_CONFIG_FOLDER "Release")
    endif()
endif()

message("platform-name:  ${CMAKE_PLATFORM_NAME} ")

################################################################################
# Error function in case undefined package
################################################################################
function(use_package TARGET PACKAGE VERSION)
    message(WARNING "No implementation of use_package. Create yours. "
                    "Package \"${PACKAGE}\" with version \"${VERSION}\" "
                    "for target \"${TARGET}\" is ignored!")
endfunction()


################################################################################
# Use solution folders feature
################################################################################
set_property(GLOBAL PROPERTY USE_FOLDERS ON)


################################################################################
# Paths of include and libraries for all projects 
################################################################################
set(BUILD_INFO_PATH ${CMAKE_CURRENT_LIST_DIR}/../Conanfiles/${CMAKE_PLATFORM_NAME})
if (CMAKE_VS_PLATFORM_NAME)
    #message(FATAL_ERROR ${BUILD_INFO_PATH} " " ${MS_CONFIG_FOLDER})
    set(BUILD_INFO_PATH ${BUILD_INFO_PATH}/${MS_CONFIG_FOLDER})
endif()

if (EXISTS ${BUILD_INFO_PATH}/conanbuildinfo.cmake)
	include(${BUILD_INFO_PATH}/conanbuildinfo.cmake)
elseif (USE_CONAN)
	message(FATAL_ERROR "File not found ${BUILD_INFO_PATH}/conanbuildinfo.cmake")
else()
	message(WARNING "File not found ${BUILD_INFO_PATH}/conanbuildinfo.cmake, but USE_CONA=FALSE")
endif()
	
string(TOUPPER ${CMAKE_PLATFORM_NAME} PLATFORM)

function(SetPathVariables BUILD_VAR CONAN_VAR INCLUDE_PATH LIB_PATH BIN_PATH)
    if (${BUILD_VAR})
        set(${INCLUDE_PATH} ${${BUILD_VAR}}/include PARENT_SCOPE)
        if(CMAKE_VS_PLATFORM_NAME)
            set(${LIB_PATH} ${${BUILD_VAR}}/lib/${CMAKE_PLATFORM_NAME}/${MS_CONFIG_FOLDER}  PARENT_SCOPE)
            set(${BIN_PATH} ${${BUILD_VAR}}/bin/${CMAKE_PLATFORM_NAME}/${MS_CONFIG_FOLDER} PARENT_SCOPE)
        else()
            set(${LIB_PATH} ${${BUILD_VAR}}/bin/${CMAKE_PLATFORM_NAME} PARENT_SCOPE)
            set(${BIN_PATH} ${${BUILD_VAR}}/bin/${CMAKE_PLATFORM_NAME} PARENT_SCOPE)
        endif()
    else()
        set(${INCLUDE_PATH} ${CONAN_INCLUDE_DIRS_${CONAN_VAR}_${PLATFORM}} PARENT_SCOPE)
        if(CMAKE_VS_PLATFORM_NAME)
            set(${LIB_PATH} ${CONAN_LIB_DIRS_${CONAN_VAR}_${PLATFORM}}/${MS_CONFIG_FOLDER} PARENT_SCOPE)
            set(${BIN_PATH} ${CONAN_BIN_DIRS_${CONAN_VAR}_${PLATFORM}}/${MS_CONFIG_FOLDER} PARENT_SCOPE)
        else()
            set(${LIB_PATH} ${CONAN_BIN_DIRS_${CONAN_VAR}_${PLATFORM}} PARENT_SCOPE)
            set(${BIN_PATH} ${CONAN_BIN_DIRS_${CONAN_VAR}_${PLATFORM}} PARENT_SCOPE)
        endif()
    endif()
endfunction()

function(CheckIfPathExists VAR_NAME CHECKED_PATH)
    if (NOT EXISTS ${CHECKED_PATH})
        message(FATAL_ERROR "Can't open  ${CHECKED_PATH}")
    else()
        message(STATUS "${VAR_NAME} Path: ${CHECKED_PATH} ")
    endif()
endfunction()

function(CheckIfAllPathExists VAR_NAME INCLUDE_PATH LIB_PATH BIN_PATH)
    CheckIfPathExists("${VAR_NAME} Include" ${INCLUDE_PATH})
    CheckIfPathExists("${VAR_NAME} Lib"  ${LIB_PATH})
    CheckIfPathExists("${VAR_NAME} Bin"  ${BIN_PATH})
endfunction()

SetPathVariables(INU_COMMON_ROOT INUCOMMON INU_COMMON_INCLUDE INU_COMMON_LIBS INU_COMMON_BINS)
if (INU_COMMON_ROOT AND (EXISTS ${INU_COMMON_ROOT}/CMakeLists.txt))
    # In case of local build the output of the package may not exist
    CheckIfPathExists("INUCOMMON Include" ${INU_COMMON_INCLUDE})
else()
    CheckIfAllPathExists(INUCOMMON ${INU_COMMON_INCLUDE} ${INU_COMMON_LIBS} ${INU_COMMON_BINS})
endif()

if (NOT BUILD_WITHOUT_ALGO_RUNTIME)
    if (OPEN_SOURCE)
        set(INU_ALGORUNTIME_INCLUDE "${INU_ALGORUNTIME_ROOT}/include/InuAlgoRuntime")
        set(INU_ALGORUNTIME_LIBS "${INU_ALGORUNTIME_ROOT}/lib")
        set(INU_ALGORUNTIME_BINS "${INU_ALGORUNTIME_ROOT}/bin")
    else()
	    SetPathVariables(INU_ALGORUNTIME_ROOT INUALGORUNTIME INU_ALGORUNTIME_INCLUDE INU_ALGORUNTIME_LIBS INU_ALGORUNTIME_BINS)
    endif()
    if (INU_ALGORUNTIME_ROOT)
        # In case of local build the output of the package may not exist
        CheckIfPathExists("INUALGORUNTIME include" ${INU_ALGORUNTIME_INCLUDE})
    else()
        CheckIfAllPathExists(INUALGORUNTIME ${INU_ALGORUNTIME_INCLUDE} ${INU_ALGORUNTIME_LIBS} ${INU_ALGORUNTIME_BINS})
    endif()
endif()

if(CMAKE_VS_PLATFORM_NAME AND PCL_ROOT)
    if (OPENNI2_ROOT)
        set(OPENNI2_BINS "${OPENNI2_ROOT}")
    else()
        set(OPENNI2_BINS ${CONAN_OPENNI2_ROOT})
        CheckIfPathExists("OPENNI2 BIN directory:" ${OPENNI2_BINS})
    endif()
endif()

if(NOT INUSTREAMS_ONLY)
    if (FW_ROOT)
        set(INU_FW_INCLUDE ${FW_ROOT}/common/include " " ${FW_ROOT}/inu_usb_lib/include)
        set(INU_FW_INCLUDE_NU4000C0_COMMON ${FW_ROOT}/nu4000c0/app/api/common)
        set(INU_FW_INCLUDE_NU4000C0_GRAPH ${FW_ROOT}/nu4000c0/app/api/common/graph)
        CheckIfPathExists(INU_FW_INCLUDE_4000C0 ${FW_ROOT}/nu4000c0/app/api/common )

        set(INU_FW_INCLUDE_NU4100_COMMON ${FW_ROOT}/nu4100/app/api/common)
        set(INU_FW_INCLUDE_NU4100_GRAPH ${FW_ROOT}/nu4100/app/api/common/graph)
        CheckIfPathExists(INU_FW_INCLUDE_4100 ${FW_ROOT}/nu4100/app/api/common)

        if(CMAKE_VS_PLATFORM_NAME)
            CheckIfPathExists(FW_LIBS  ${FW_ROOT}/inu_usb_lib/prj/windows/${CMAKE_PLATFORM_NAME}/${MS_CONFIG_FOLDER} )
            set(INU_FW_LIBS 
                ${FW_ROOT}/inu_storage_lib/prj/windows/${CMAKE_PLATFORM_NAME}/${MS_CONFIG_FOLDER} " "
                ${FW_ROOT}/inu_usb_lib/prj/windows/${CMAKE_PLATFORM_NAME}/${MS_CONFIG_FOLDER} " "
                ${FW_ROOT}/inu_usb_lib/driver/libusb/src/msvc/${CMAKE_PLATFORM_NAME}/${MS_CONFIG_FOLDER})
            set(INU_FW_BINS 
                ${FW_ROOT}/inu_storage_lib/prj/windows/${CMAKE_PLATFORM_NAME}/${MS_CONFIG_FOLDER} 
                ${FW_ROOT}/inu_usb_lib/prj/windows/${CMAKE_PLATFORM_NAME}/${MS_CONFIG_FOLDER} 
                ${FW_ROOT}/inu_usb_lib/driver/libusb/src/msvc/${CMAKE_PLATFORM_NAME}/${MS_CONFIG_FOLDER}
                ${FW_ROOT}/nu4000c0/app/host/inu_host_lib/prj/windows/${CMAKE_PLATFORM_NAME}/${MS_CONFIG_FOLDER}
                ${FW_ROOT}/nu4100/app/host/inu_host_lib/prj/windows/${CMAKE_PLATFORM_NAME}/${MS_CONFIG_FOLDER})
        else()
            CheckIfPathExists(FW_LIBS  ${FW_ROOT}/build/bin/nu4000c0/host/${CMAKE_PLATFORM_NAME})
            set(INU_FW_LIBS ${FW_ROOT}/build/bin/nu4000c0/host/${CMAKE_PLATFORM_NAME} " " ${FW_ROOT}/build/bin/nu4100/host/${CMAKE_PLATFORM_NAME})
        endif()
    else()
        set(INU_FW_INCLUDE 
            ${CONAN_INCLUDE_DIRS_FW_${PLATFORM}}/common " " 
            ${CONAN_INCLUDE_DIRS_FW_${PLATFORM}}/inu_usb_lib)
        set(INU_FW_INCLUDE_NU4000C0_COMMON ${CONAN_INCLUDE_DIRS_FW_${PLATFORM}}/nu4000c0)
        # if we define an empty path the build on Linux fails
        set(INU_FW_INCLUDE_NU4000C0_GRAPH ${INU_FW_INCLUDE_NU4000C0_COMMON})
        CheckIfPathExists(INU_FW_INCLUDE_4000 ${INU_FW_INCLUDE_NU4000C0_COMMON})

        set(INU_FW_INCLUDE_NU4100_COMMON ${CONAN_INCLUDE_DIRS_FW_${PLATFORM}}/nu4100)
        set(INU_FW_INCLUDE_NU4100_GRAPH ${INU_FW_INCLUDE_NU4100_COMMON})
        CheckIfPathExists(INU_FW_INCLUDE_4100 ${INU_FW_INCLUDE_NU4100_COMMON})

        if(CMAKE_VS_PLATFORM_NAME)
            set(FW_LIB_PATH ${CONAN_LIB_DIRS_FW_${PLATFORM}}/${MS_CONFIG_FOLDER})
            set(FW_BIN_PATH ${CONAN_BIN_DIRS_FW_${PLATFORM}}/${MS_CONFIG_FOLDER})
            CheckIfPathExists(INU_FW_LIB ${FW_LIB_PATH})
        else()
            CheckIfPathExists(INU_FW_LIB ${CONAN_BIN_DIRS_FW_${PLATFORM}}/nu4000c0)
            set(FW_LIB_PATH ${CONAN_BIN_DIRS_FW_${PLATFORM}}/nu4000c0 " " ${CONAN_BIN_DIRS_FW_${PLATFORM}}/nu4100)
            set(FW_BIN_PATH ${FW_LIB_PATH})
        endif()
        set(INU_FW_LIBS ${FW_LIB_PATH})

        CheckIfPathExists(INU_FW_BIN ${FW_BIN_PATH}/nu4100)
        set(INU_FW_BINS ${FW_BIN_PATH} ${FW_BIN_PATH}/nu4000c0 ${FW_BIN_PATH}/nu4100)
    endif()
endif()
