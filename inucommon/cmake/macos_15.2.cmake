# ios.toolchain.cmake

# Set the target system name
#sset(CMAKE_SYSTEM_NAME Darwin)  # macOS/iOS system

# Set the target processor (e.g., arm64 for iOS devices)
set(CMAKE_OSX_ARCHITECTURES arm64)

# Specify the toolchain prefix (e.g., aarch64-apple-darwin22.1-)
#set(TOOLCHAIN_PREFIX aarch64-apple-darwin22.1)

# Set the compiler paths
#set(CMAKE_C_COMPILER ${TOOLCHAIN_PREFIX}-clang)
#set(CMAKE_CXX_COMPILER ${TOOLCHAIN_PREFIX}-clang++)
#set(CMAKE_LINKER ${TOOLCHAIN_PREFIX}-ld)
#set(CMAKE_C_ARCHIVE_CREATE ${TOOLCHAIN_PREFIX}-ar)
#set(CMAKE_CXX_ARCHIVE_CREATE ${TOOLCHAIN_PREFIX}-ar)
#set(CMAKE_AR ${TOOLCHAIN_PREFIX}-ar CACHE FILEPATH "Archiver")
#set(CMAKE_RANLIB ${TOOLCHAIN_PREFIX}-ranlib CACHE FILEPATH "Ranlib")


# Set the SDK path
set(OSXCROSS_SDK_ROOT /Library/Developer/CommandLineTools/SDKs/MacOSX.sdk)
set(CMAKE_OSX_SYSROOT ${OSXCROSS_SDK_ROOT})

# Set additional compiler and linker flags
set(CMAKE_C_FLAGS "${CMAKE_C_FLAGS}  -fPIC ")
set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS}  -fPIC ")
set(CMAKE_SHARED_LINKER_FLAGS "${CMAKE_EXE_LINKER_FLAGS} -fPIC ")

# Disable finding programs in the host system
#set(CMAKE_FIND_ROOT_PATH_MODE_PROGRAM NEVER)
#set(CMAKE_FIND_ROOT_PATH_MODE_LIBRARY ONLY)
#set(CMAKE_FIND_ROOT_PATH_MODE_INCLUDE ONLY)
#set(CMAKE_FIND_ROOT_PATH_MODE_PACKAGE ONLY)

set(CMAKE_CXX_STANDARD 17)

set(CMAKE_PLATFORM_NAME macos_15.2)

set(CMAKE_OSX_DEPLOYMENT_TARGET 15.0)

# Set the correct archiver for static libraries
set(CMAKE_CXX_ARCHIVE_CREATE "<CMAKE_AR> rc <TARGET> <OBJECTS>")
set(CMAKE_CXX_ARCHIVE_FINISH "<CMAKE_RANLIB> <TARGET>")
set(CMAKE_C_ARCHIVE_CREATE "<CMAKE_AR> rc <TARGET> <OBJECTS>")
set(CMAKE_C_ARCHIVE_FINISH "<CMAKE_RANLIB> <TARGET>")