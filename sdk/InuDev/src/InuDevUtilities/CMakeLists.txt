################################################################################
# InuDevUtilities cmake project 
# 
# Copyright (C) 2014 All rights reserved to Inuitive
################################################################################

cmake_minimum_required(VERSION 3.15.0 FATAL_ERROR)

set(CMAKE_SYSTEM_VERSION 10.0 CACHE STRING "" FORCE)

# Need to read the version from Version.h or overwrite it in the build script
project(InuDevUtilities LANGUAGES CXX VERSION 1.0)

message("================\nBuilding project ${PROJECT_NAME}\n================")

################################################################################
# Source groups
################################################################################
set(Ashmem
    "ashmem/ancillary.h"
    "ashmem/ashmem.h"
    "ashmem/ashmem-dev.h"
    "ashmem/shm.h"
    "ashmem/ashmem-dev.cpp"
    "ashmem/fd_recv.cpp"
    "ashmem/fd_send.cpp"
)
source_group("Ashmem" FILES ${Ashmem})

set(General
    "AndroidAshmemAllocator.h"
    "BoostSharedMemoryAllocator.h"
    "CommonDefs.h"
    "IAFExceptions.h"
    "IpcMessage.h"
    "IShMemoryContainer.h"
    "MemoryAllocators.h"
    "MemoryMapPool.h"
    "MessageQueueDefinitions.h"
    "SerializableImpl.h"
    "AndroidAshmemAllocator.cpp"
    "BoostSharedMemoryAllocator.cpp"
    "IAFExceptions.cpp"
    "IpcMessage.cpp"
    "MemoryAllocators.cpp"
    "MemoryMapPool.cpp"
)
source_group("General" FILES ${General})

if(CMAKE_VS_PLATFORM_NAME)
    set (IPC_WIN
        "MessageQueueWindows.cpp"
        "MessageQueueWindows.h"
        "simple_blocking_queue.h")
    source_group("IPC_WIN" FILES ${IPC_WIN})
else()
    set(IPC_WIN "")
endif()

set(ALL_FILES
    ${Ashmem}
    ${General}
    ${IPC_WIN}
)


################################################################################
# Additional Global Settings(add specific info there)
# must be defined before the target definition
################################################################################
include(../../../cmake/global_settings.cmake)


################################################################################
# Target
################################################################################
add_library(${PROJECT_NAME} STATIC ${ALL_FILES})

if (INU_COMMON_ROOT)
    add_dependencies(${PROJECT_NAME} InuCommonUtilities)
endif()

set(ROOT_NAMESPACE InuDevUtilities)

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
        ARCHIVE_OUTPUT_DIRECTORY   "${CMAKE_CURRENT_SOURCE_DIR}/../../../bin/${CMAKE_PLATFORM_NAME}"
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

target_compile_definitions(${PROJECT_NAME} PRIVATE
    $<$<PLATFORM_ID:Android>:
        __ANDROID_API_LEVEL__=${CMAKE_ANDROID_API} >
)

################################################################################
# Include directories
################################################################################
target_include_directories(${PROJECT_NAME} PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/.
        ${CMAKE_CURRENT_SOURCE_DIR}/../../../include 
        )

if(${CMAKE_SYSTEM_NAME} STREQUAL "Android")
    if (${CMAKE_ANDROID_API} STREQUAL "29")
        target_include_directories(${PROJECT_NAME} PRIVATE
            ${CMAKE_ANDROID_NDK}/$ENV{CROSS_HOST}/sysroot/usr/include/android
        )
    endif()
endif()
################################################################################
# Link
################################################################################
