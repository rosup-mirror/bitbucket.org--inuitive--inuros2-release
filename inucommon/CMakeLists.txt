################################################################################
# Common package cmake 
# 
# Copyright (C) 2021 All rights reserved to Inuitive
################################################################################

cmake_minimum_required(VERSION 3.15.0 FATAL_ERROR)

set(CMAKE_SYSTEM_VERSION 10.0.19041.0 CACHE STRING "" FORCE)

# Need to read the version from Version.h or overwrite it in the build script
project(InuCommon LANGUAGES CXX VERSION 1.0)

set(INUCOMMON_ROOT ${CMAKE_CURRENT_SOURCE_DIR})

################################################################################
# Conan
################################################################################
 
if(CMAKE_VS_PLATFORM_NAME)
    set(CMAKE_PLATFORM_NAME ${CMAKE_VS_PLATFORM_NAME})
    set(CMAKE_SUPPRESS_REGENERATION true)

    set(CMAKE_CXX_STANDARD_REQUIRED True)
    set(CMAKE_CXX_STANDARD 17)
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

set(CONAN_BUILD_INFO_PATH ${CMAKE_CURRENT_SOURCE_DIR}/src/Conanfiles/${CMAKE_PLATFORM_NAME})
if(CMAKE_VS_PLATFORM_NAME)
    set(CONAN_BUILD_INFO_OUTPUT_PATH ${CONAN_BUILD_INFO_PATH}/${CMAKE_BUILD_TYPE})
else()
    set(CONAN_BUILD_INFO_OUTPUT_PATH ${CONAN_BUILD_INFO_PATH})
endif()

include(${CMAKE_CURRENT_SOURCE_DIR}/cmake/conan_install.cmake)

################################################################################
# SW components 
################################################################################

# Need to read the version from Version.h or overwrite it in the build script
add_subdirectory(src/InuCommonUtilities)

if (NOT INUSTREAMS_ONLY)
    add_subdirectory(src/InuCommonAlgo)

    add_subdirectory(src/InuSensorsDB)

    add_subdirectory(src/InuPluginFramework)

    if(CMAKE_VS_PLATFORM_NAME)
        add_subdirectory(src/InuCommonCSharpWrapper)
    elseif ((EXISTS src/InuCommonUtilsJNI) AND (NOT (${CMAKE_SYSTEM_NAME} STREQUAL "Darwin"))) 
        # This condition is for ROS build farm
        add_subdirectory(src/InuCommonUtilsJNI)
    endif()

endif()

# Open the comment if you need to build the static temporal test 
#add_subdirectory(InuCommonAlgo/AlgStaticTemporalFilter/Test)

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
    set(INUCOMMON_SOURCECODE_ROOT ${CMAKE_CURRENT_SOURCE_DIR})
    set(TEST_PROJECT InuCommonTests)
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
    else()
        set(DISCOVERY_ENV "LD_LIBRARY_PATH")
        set(PATH_SEP ":")
    endif()

    set(TEST_BUILD_TYPE ${CMAKE_BUILD_TYPE})
    if (${CMAKE_BUILD_TYPE} STREQUAL "RelWithDebInfo")
        # Deliverables should be taken from release version
        set(TEST_BUILD_TYPE "Release")
    endif()

    # Set a variable to hold the PATH environment variable for running tests
    set(TEST_DISCOVERY_PATH "${INUCOMMON_SOURCECODE_ROOT}/bin/${CMAKE_PLATFORM_NAME}/${TEST_BUILD_TYPE};${OpenCV_BIN_DIRS}")

    cmake_path(CONVERT "${TEST_DISCOVERY_PATH}" TO_NATIVE_PATH_LIST TEST_DISCOVERY_PATH_NATIVE)
    string(REGEX REPLACE "\\\\" "\\\\\\\\" TEST_DISCOVERY_PATH "${TEST_DISCOVERY_PATH_NATIVE}")
    message(STATUS TEST_DISCOVERY_PATH=${TEST_DISCOVERY_PATH})
 
    add_custom_command(TARGET ${TEST_PROJECT} POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E env "${DISCOVERY_ENV}=${TEST_DISCOVERY_PATH}" ${CMAKE_CTEST_COMMAND} -C ${TEST_BUILD_TYPE} --output-on-failure
        COMMENT "### Running tests automaticaly ###"
    )

    #################################################################
    # Edit the debug launch executable to run the tests
    #################################################################

    if (CMAKE_VS_PLATFORM_NAME)
        set(EXE_FILENAME "${INUCOMMON_SOURCECODE_ROOT}/out/build/${CMAKE_PRESET_NAME}/${TEST_BUILD_TYPE}/${TEST_PROJECT}.exe")
        set (PROJECT_NAME_TEST ${TEST_PROJECT}.exe)
        set(DEBUGGER cppvsdbg)
    else()
        set(EXE_FILENAME "${INUCOMMON_SOURCECODE_ROOT}/out/build/${CMAKE_PRESET_NAME}/${TEST_PROJECT}")
        set(DEBUGGER cppdbg)
    endif()    

    set(PATH_KEY ${DISCOVERY_ENV})
    set(PATH_VALUE ${TEST_DISCOVERY_PATH})
 
    cmake_path(CONVERT "${EXE_FILENAME}" TO_NATIVE_PATH_LIST EXE_FILENAME_TEST_NATIVE)
    string(REGEX REPLACE "\\\\" "\\\\\\\\" EXE_FILENAME_TEST "${EXE_FILENAME_TEST_NATIVE}")
    message ("Executable file name EXE_FILENAME: ${EXE_FILENAME_TEST}")  
    
    if (DEFINED ENV{VSINSTALLDIR})
        # Rmoving .vs is required in order to bypass unexpected problem in VS when switching from debug/release builds
        file(REMOVE_RECURSE ${INUCOMMON_SOURCECODE_ROOT}/.vs)
        configure_file("${INUCOMMON_SOURCECODE_ROOT}/tests/launch.vs.json.in" "${INUCOMMON_SOURCECODE_ROOT}/.vs/launch.vs.json")
        message(STATUS "Visual Studio Launch file was created")
    elseif(DEFINED ENV{RUNNING_IN_VSCODE})
        message(STATUS "CMake is being executed by VS Code.")
        configure_file("${INUCOMMON_SOURCECODE_ROOT}/tests/launch.json.in" "${INUCOMMON_SOURCECODE_ROOT}/.vscode/launch.json")
        message(STATUS "VS Code Launch file was created")
    else()  
        message(STATUS "Launch file was not created, IDE is not recognized")
    endif()

else()
    message(STATUS "Tests will not be run automatically after build. Use 'ctest' to run them manually.")
endif()