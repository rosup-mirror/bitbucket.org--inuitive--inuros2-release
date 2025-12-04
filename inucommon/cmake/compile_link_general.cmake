#########################################
# Common Compile and Link definitions 
#########################################

#########################################
# Compilation flags
#########################################
target_compile_definitions(${PROJECT_NAME} PRIVATE
        $<$<PLATFORM_ID:Windows>:
            $<$<CONFIG:Debug>:_DEBUG>
            $<$<CONFIG:Release,RelWithDebInfo>:NDEBUG>
            WIN32
            _WINDOWS
            _USRDLL
            UNICODE
            _UNICODE>
        $<$<PLATFORM_ID:Linux>:
            NDEBUG
            LINUX_HOST>
)


if(CMAKE_VS_PLATFORM_NAME)
    message("Set Windows options" )
    set(VS_COMPILE_OPTIONS /W3 /wd4996 /Y- /MP /openmp ${DEFAULT_CXX_DEBUG_INFORMATION_FORMAT} ${DEFAULT_CXX_EXCEPTION_HANDLING})

    if (CMAKE_BUILD_TYPE STREQUAL "Debug")
        list(APPEND VS_COMPILE_OPTIONS /D_DEBUG /Od /Zi)
    else()
        list(APPEND VS_COMPILE_OPTIONS /DNDEBUG /O2 /Oi /Gy)
        if (CMAKE_BUILD_TYPE STREQUAL "RelWithDebInfo")
            list(APPEND VS_COMPILE_OPTIONS /Zi)
        endif()
    endif()

    if("${CMAKE_VS_PLATFORM_NAME}" STREQUAL "Win32")
        list(APPEND VS_COMPILE_OPTIONS /arch:SSE2)
    endif()

    target_compile_options(${PROJECT_NAME} PRIVATE ${VS_COMPILE_OPTIONS})

elseif (DEFINED CMAKE_OSX_ARCHITECTURES)

    target_compile_options(${PROJECT_NAME} PRIVATE 
        -fvisibility=hidden 
        -fvisibility-inlines-hidden
        -fmessage-length=0
        -Wall
        -Wno-unknown-pragmas
        -Wno-reorder
        -Wno-unused-result
        -Wno-parentheses
        -Wno-deprecated-declarations
        -Wno-delete-abstract-non-virtual-dtor
        -Wno-enum-constexpr-conversion
    )

    add_compile_definitions(BOOST_NO_CXX98_FUNCTION_BASE)

else()

    message("Set non-Windows options" )

    #Common to all Linux flavors
    target_compile_options(${PROJECT_NAME} PRIVATE
        $<$<CONFIG:Debug>: -O0 -g>
        $<$<CONFIG:Release>: -O3>
        -fmessage-length=0
        -Wall
        -Wno-unknown-pragmas
        -Wno-reorder
        -Wno-unused-result
        -Wno-parentheses
        -fPIC
        -fopenmp
    )

    # Specific to each platform
    if ( (${CMAKE_SYSTEM_PROCESSOR} STREQUAL "arm") OR (${CMAKE_SYSTEM_PROCESSOR} STREQUAL "arm64") )
        target_compile_options(${PROJECT_NAME}  PRIVATE
            -fsigned-char -ffunction-sections -fdata-sections  -flax-vector-conversions)
    elseif( (${CMAKE_SYSTEM_NAME} STREQUAL "Android") AND (${CMAKE_SYSTEM_VERSION} STREQUAL "23")  )
        target_compile_options(${PROJECT_NAME}  PRIVATE -std=c++0x)
    else()
        target_compile_options(${PROJECT_NAME}  PRIVATE
            $<$<PLATFORM_ID:Linux>:
                -msse4 -mno-avx -mno-avx2 -m64 >)
    endif()
endif()

if (RUN_TESTS_AFTER_BUILD)
    target_compile_definitions(${PROJECT_NAME} PRIVATE UNIT_TEST)
endif()

#########################################
# Include paths
#########################################
if(${CMAKE_SYSTEM_NAME} STREQUAL "Android")
    if (${CMAKE_ANDROID_API} STREQUAL "23")
            target_include_directories(${PROJECT_NAME} PRIVATE
                ${CMAKE_ANDROID_NDK}/sysroot/usr/include/aarch64-linux-android
                ${CMAKE_ANDROID_NDK}/sources/cxx-stl/llvm-libc++/include
                ${CMAKE_ANDROID_NDK}/sysroot/usr/include
                ${CMAKE_ANDROID_NDK}/platforms/android-23/arch-arm64/usr/include)
    endif()
endif()

#########################################
# link options
#########################################
if (CMAKE_VS_PLATFORM_NAME)

    message("Set Windows options" )
    # DEBUG is for generation the pdb files
    set(VS_LINK_OPTIONS /SUBSYSTEM:WINDOWS /DEBUG)

    if (CMAKE_BUILD_TYPE STREQUAL "Debug")
        list(APPEND VS_LINK_OPTIONS /INCREMENTAL)
    else()
        list(APPEND VS_LINK_OPTIONS  /NODEFAULTLIB:libc /OPT:REF /OPT:ICF /INCREMENTAL:NO)
    endif()

    target_link_options(${PROJECT_NAME} PRIVATE ${VS_LINK_OPTIONS})
    
else()            
    target_link_options(${PROJECT_NAME} PRIVATE
        -Wl,-rpath,./
        # -Wl,--verbose       
        $<$<OR:$<PLATFORM_ID:Linux>,$<PLATFORM_ID:Android>>: -Wl,--no-undefined -Wl,--unresolved-symbols=report-all -fopenmp>
    )
endif()

if ( "${CMAKE_PLATFORM_NAME}" STREQUAL "linux_gcc-7.4_x86_64" )
    target_link_options(${PROJECT_NAME} PRIVATE -msse4 -m64 )
endif()

#########################################
# link paths
#########################################
if(${CMAKE_SYSTEM_NAME} STREQUAL "Android")
    if (${CMAKE_ANDROID_API} STREQUAL "23")
        target_link_directories(${PROJECT_NAME} PUBLIC
            ${CMAKE_ANDROID_NDK}/sources/cxx-stl/llvm-libc++/libs/arm64-v8a
            ${CMAKE_ANDROID_NDK}/toolchains/$ENV{CROSS_HOST} )
    else()
        target_link_directories(${PROJECT_NAME} PUBLIC
            ${CMAKE_ANDROID_NDK}/sources/cxx-stl/llvm-libc++/libs/arm64-v8a
            ${CMAKE_ANDROID_NDK}/$ENV{CROSS_HOST}/sysroot/usr/lib/aarch64-linux-android/${__ANDROID_API_LEVEL__} )
    endif()
endif()


#########################################
# linked libraries
#########################################

if (DEFINED CMAKE_OSX_ARCHITECTURES)
    set(BASIC_LIBRARY_DEPENDENCIES dl pthread)
else()
    set(BASIC_LIBRARY_DEPENDENCIES
        # Linux and Android
        $<$<OR:$<PLATFORM_ID:Linux>,$<PLATFORM_ID:Android>>:
            dl>
        # All Linux
        $<$<PLATFORM_ID:Linux>:
            gcc
            rt
            pthread>
        # Linux GNU (x86) only
        $<$<STREQUAL:${CMAKE_SYSTEM_PROCESSOR},x86_64>:
            z >
        # Android only
        $<$<PLATFORM_ID:Android>:
            archive
            crypto.a
            log
            c++_shared
            stdc++
            m
            z >
    )
endif()    

if (WITH_SANITIZIER)
    set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -fsanitize=address -fno-omit-frame-pointer")
    set(CMAKE_LINKER_FLAGS "${CMAKE_LINKER_FLAGS} -fsanitize=address")
endif()