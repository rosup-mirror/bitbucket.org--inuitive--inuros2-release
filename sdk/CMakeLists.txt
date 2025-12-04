################################################################################
# Common package cmake 
# 
# Copyright (C) 2021 All rights reserved to Inuitive
################################################################################

cmake_minimum_required(VERSION 3.20.0 FATAL_ERROR)

set(CMAKE_SYSTEM_VERSION 10.0 CACHE STRING "" FORCE)

set(SDK_ROOT ${CMAKE_CURRENT_SOURCE_DIR})

# Need to read the version from Version.h or overwrite it in the build script
project(InuDev LANGUAGES CXX VERSION 1.0)

################################################################################
# Conan
################################################################################

if (CMAKE_VS_PLATFORM_NAME)
    set(CMAKE_PLATFORM_NAME ${CMAKE_VS_PLATFORM_NAME})
    set(CMAKE_CXX_STANDARD_REQUIRED True)
    set(CMAKE_CXX_STANDARD 17)
endif()

find_package(Git QUIET)

if(GIT_FOUND AND (EXISTS "${PROJECT_SOURCE_DIR}/.git") AND (NOT BUILD_PYTHON STREQUAL "NONE"))
    execute_process(COMMAND ${GIT_EXECUTABLE} submodule update --init --recursive
                    WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}
                    RESULT_VARIABLE GIT_SUBMOD_RESULT)
    if(NOT GIT_SUBMOD_RESULT EQUAL "0")
        message(FATAL_ERROR "git submodule update --init --recursive failed with ${GIT_SUBMOD_RESULT}, please checkout submodules")
    endif()

    file(COPY ${CMAKE_CURRENT_SOURCE_DIR}/InuDev/src/InuStreamsPy/pybind11_inu/CMakeLists.txt
        DESTINATION ${CMAKE_CURRENT_SOURCE_DIR}/InuDev/src/InuStreamsPy/pybind11
    )
endif()

if(USE_CONAN)
    if(NOT EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/cmake/conan.cmake")
        message(STATUS "Downloading conan.cmake from https://github.com/conan-io/cmake-conan")
        file(DOWNLOAD "https://raw.githubusercontent.com/conan-io/cmake-conan/master/conan.cmake" "${CMAKE_CURRENT_SOURCE_DIR}/cmake/conan.cmake")
    endif()
endif()

if (EXISTS ${CMAKE_CURRENT_SOURCE_DIR}/cmake/conan.cmake)
    include(${CMAKE_CURRENT_SOURCE_DIR}/cmake/conan.cmake)

    # if conan builds the dependencies we want to tell it what settings to use for the build
    if (EXISTS ${CMAKE_CURRENT_SOURCE_DIR}/cmake/conan_settings.cmake)
        include(${CMAKE_CURRENT_SOURCE_DIR}/cmake/conan_settings.cmake)
    
        # since at the moment, conan doesn't build the dependencies, but only imports them, the settings don't matter, 
        # so we'll let conan.cmake to detect settings automatically from build machine
        conan_cmake_autodetect(settings)
    endif()
endif()

set(CONAN_BUILD_INFO_PATH ${CMAKE_CURRENT_SOURCE_DIR}/Conanfiles/${CMAKE_PLATFORM_NAME})
if(CMAKE_VS_PLATFORM_NAME)
    set(CONAN_BUILD_INFO_OUTPUT_PATH ${CONAN_BUILD_INFO_PATH}/${CMAKE_BUILD_TYPE})
else()
    set(CONAN_BUILD_INFO_OUTPUT_PATH ${CONAN_BUILD_INFO_PATH})
endif()

include(${CMAKE_CURRENT_SOURCE_DIR}/cmake/conan_install.cmake)

# Instruct Visual Studio not to build CHECK_ZERO solution
if(CMAKE_VS_PLATFORM_NAME)
    set(CMAKE_SUPPRESS_REGENERATION true)
endif()

################################################################################
# SW Components
################################################################################
# Don't execute sub-folders with unit tests.

set(TMP_TEST_VALUE ${RUN_TESTS_AFTER_BUILD})
set(RUN_TESTS_AFTER_BUILD FALSE)
if (INU_ALGORUNTIME_ROOT AND (NOT INUSTREAMS_ONLY) AND (NOT OPEN_SOURCE))
    add_subdirectory(${INU_ALGORUNTIME_ROOT} InuAlgoRuntime) 
    if (INU_COMMON_ROOT)
        set(INUCOMMON_ROOT ${INU_COMMON_ROOT})
    endif()
elseif (INU_COMMON_ROOT)
    set(INUCOMMON_ROOT ${INU_COMMON_ROOT})
    add_subdirectory(${INU_COMMON_ROOT} InuCommon)     
endif()

if (FW_ROOT AND (NOT INUSTREAMS_ONLY))
    #add_subdirectory(${FW_ROOT}/src/inu_usb_lib/prj/cmake FW/inu_usb_lib)
endif()
set(RUN_TESTS_AFTER_BUILD ${TMP_TEST_VALUE})

add_subdirectory(InuDev/src/InuDevUtilities)

add_subdirectory(InuDev/src/InuStreams)

if(BUILD_PYTHON STREQUAL "ONLY")
	# Build only Python wrapper
    add_subdirectory(InuDev/src/InuStreamsPy)    
    return()
endif()    

if (NOT INUSTREAMS_ONLY)
    add_subdirectory(AI_Lib/src)

    add_subdirectory(InuDev/src/InuService)

    if(NOT CMAKE_SYSTEM_NAME STREQUAL "Android" OR ANDROID_NATIVE)
        add_subdirectory(InuDev/src/InuServiceExe)
    endif()
endif()

if(CMAKE_VS_PLATFORM_NAME)
    add_subdirectory(InuDev/src/InuStreamsNet)

    add_subdirectory(InuDev/src/InuStreamsNetExt)

else()
    # This condition is for ROS build farm
    if(EXISTS InuDev/src/InuStreamsJNI)
        add_subdirectory(InuDev/src/InuStreamsJNI)
    endif()
endif()

if((NOT (CMAKE_SYSTEM_NAME STREQUAL "Android")) AND (BUILD_PYTHON STREQUAL "ALL"))
    add_subdirectory(InuDev/src/InuStreamsPy)
endif()

if(BUILD_SANDBOX)
    add_subdirectory(SandBox/SandBox)
endif()

################################################################################
# TEST
################################################################################
if(RUN_TESTS_AFTER_BUILD)
    # Enable testing
    include(CTest)
    enable_testing()

    # Fetch Google Test
    include(FetchContent)
    FetchContent_Declare(
        googletest
        URL https://github.com/google/googletest/archive/refs/tags/release-1.12.1.zip
    )
    # Prevent overriding the parent project's compiler/linker settings
    set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
    FetchContent_MakeAvailable(googletest)

    # Add a test executable
    set(SDK_ROOT ${CMAKE_CURRENT_SOURCE_DIR})
    set(TEST_PROJECT SdkTests)
    include(tests/CMakeLists.txt)

    # Add the test to CTest
    include(GoogleTest)

    gtest_discover_tests(${TEST_PROJECT} 
        DISCOVERY_TIMEOUT 10
        DISCOVERY_MODE PRE_TEST
    )

    # Add a custom target to run tests if the option is enabled. Note that if tests are to be run eternally,
    # PATH must be set appropriately, and ctest must be directory to the output directory:
    #
    #     ${CMAKE_CTEST_COMMAND} -C ${CMAKE_BUILD_TYPE} --test-dir out/build/x64-Debug
    #
    # (This assumes running from ${CMAKE_CURRENT_SOURCE_DIR} )

    if(CMAKE_VS_PLATFORM_NAME)
        set(DISCOVERY_ENV "PATH")
        set(TEST_BUILD_TYPE ${CMAKE_BUILD_TYPE})
        if (${CMAKE_BUILD_TYPE} STREQUAL "RelWithDebInfo")
            # Deliverables should be taken from release version
            set(TEST_BUILD_TYPE "Release")
        endif()
    else()
        set(DISCOVERY_ENV "LD_LIBRARY_PATH")
        set(PATH_SEP ":")
    endif()

    # Set a variable to hold the PATH environment variable for running tests
    set(TEST_DISCOVERY_PATH "${SDK_ROOT}/bin/${CMAKE_PLATFORM_NAME}/${TEST_BUILD_TYPE};${OpenCV_BIN_DIRS};${INU_COMMON_BINS};${INU_FW_BINS};${INU_ALGORUNTIME_BINS}")

    cmake_path(CONVERT "${TEST_DISCOVERY_PATH}" TO_NATIVE_PATH_LIST TEST_DISCOVERY_PATH_NATIVE)
    string(REGEX REPLACE "\\\\" "\\\\\\\\" TEST_DISCOVERY_PATH "${TEST_DISCOVERY_PATH_NATIVE}")
    message(STATUS TEST_DISCOVERY_PATH=${TEST_DISCOVERY_PATH})

    add_custom_command(TARGET ${TEST_PROJECT} POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E env "${DISCOVERY_ENV}=${TEST_DISCOVERY_PATH}" ${CMAKE_CTEST_COMMAND} -C ${CMAKE_BUILD_TYPE} --output-on-failure
        COMMENT "### Running tests automaticaly ###"
    )

    #################################################################
    # Edit the debug launch executable to run the tests
    #################################################################

    if (CMAKE_VS_PLATFORM_NAME)
        set(EXE_FILENAME "${SDK_ROOT}/out/build/${CMAKE_PRESET_NAME}/${TEST_BUILD_TYPE}/${TEST_PROJECT}.exe")
        set (PROJECT_NAME_TEST ${TEST_PROJECT}.exe)
        set(DEBUGGER cppvsdbg)
    else()
        set(EXE_FILENAME "${SDK_ROOT}/out/build/${CMAKE_PRESET_NAME}/${TEST_PROJECT}")
        set(DEBUGGER cppdbg)
    endif()    

    set(PATH_KEY ${DISCOVERY_ENV})
    set(PATH_VALUE ${TEST_DISCOVERY_PATH})
 
    cmake_path(CONVERT "${EXE_FILENAME}" TO_NATIVE_PATH_LIST EXE_FILENAME_TEST_NATIVE)
    string(REGEX REPLACE "\\\\" "\\\\\\\\" EXE_FILENAME_TEST "${EXE_FILENAME_TEST_NATIVE}")
    message ("Executable file name EXE_FILENAME: ${EXE_FILENAME_TEST}")  
    
    if (DEFINED ENV{VSINSTALLDIR})
        # Rmoving .vs is required in order to bypass unexpected problem in VS when switching from debug/release builds
        file(REMOVE_RECURSE ${SDK_ROOT}/.vs)
        configure_file("${SDK_ROOT}/tests/launch.vs.json.in" "${SDK_ROOT}/.vs/launch.vs.json")
        message(STATUS "Visual Studio Launch file was created")
    elseif(DEFINED ENV{RUNNING_IN_VSCODE})
        configure_file("${SDK_ROOT}/tests/launch.json.in" "${SDK_ROOT}/.vscode/launch.json")
        message(STATUS "VS Code Launch file was created")
    else()  
        message(STATUS "Launch file was not created, IDE is not recognized")
    endif()

else()
    message(STATUS "Tests will not be run automatically after build. Use 'ctest' to run them manually.")
endif()
