#########################################
# Install Conan files 
#########################################

if(USE_CONAN)
    # If defined to use conan, import third party packages and InuCommon from Artifactory
    set(parameter_trials -c)
    if (CMAKE_VS_PLATFORM_NAME)
        set(parameter_trials -n)
    endif()

    message("Ping to Artifactory server")

    set(HOST "192.168.80.72")
    set(MAX_ATTEMPTS 5)
    set(pingSuccess FALSE)

    foreach(i RANGE 1 ${MAX_ATTEMPTS})

        execute_process(COMMAND ping ${HOST} ${parameter_trials} 1
                        RESULT_VARIABLE status1
                        OUTPUT_VARIABLE ping_output
                        ERROR_VARIABLE ping_error
                        OUTPUT_STRIP_TRAILING_WHITESPACE)
            
        #message(WARNING "ping output "  ${ping_output})

        if(status1 EQUAL 0)
            # Check if the output contains "1 received" to confirm the host is reachable
            if(CMAKE_VS_PLATFORM_NAME AND 
               ping_output MATCHES "Reply from" 
               AND NOT ping_output MATCHES "Destination host unreachable" 
               AND NOT ping_output MATCHES "Request timed out")
                 set(pingSuccess TRUE)
                 break()
            elseif(ping_output MATCHES "bytes from")
                 set(pingSuccess TRUE)
                 break()
            else()
                message("Host is not reachable")
            endif()
        endif()
    endforeach()

    if (NOT pingSuccess)
        message(FATAL_ERROR
                "\nNo connection with Artifactory server.Restablish connection or build with USE_CONAN=FALSE.\n")
    endif()

    conan_cmake_install(
                UPDATE
                PATH_OR_REFERENCE ${CONAN_BUILD_INFO_PATH}
                INSTALL_FOLDER ${CONAN_BUILD_INFO_OUTPUT_PATH}
                GENERATOR cmake
                BUILD missing
                SETTINGS ${settings})
    if(CLEAN_CONAN)
        include(${CONAN_BUILD_INFO_OUTPUT_PATH}/conanbuildinfo.cmake)
     #   include(${CONAN_CLEANCONAN_ROOT}/clean_conan_pack.cmake)
    endif()
else()
    message(WARNING "\nUSE_CONAN=FALSE - working with cache and not with latest version from Artifactory\n${ColourReset}")

    set (CONAN_EXE_FILE "/usr/bin/conan")
    if (CMAKE_VS_PLATFORM_NAME)
	    set (CONAN_EXE_FILE "C:/Program Files/Conan/conan/conan.exe")
    endif()
    if ((EXISTS ${CONAN_EXE_FILE}) AND (EXISTS ${CMAKE_CURRENT_SOURCE_DIR}/cmake/conan.cmake))
	    conan_cmake_install(
	        PATH_OR_REFERENCE ${CONAN_BUILD_INFO_PATH}
	        INSTALL_FOLDER ${CONAN_BUILD_INFO_OUTPUT_PATH}
	        GENERATOR cmake
	        BUILD missing
	        SETTINGS ${settings})
	else()
		message(WARNING "\nUSE_CONAN=FALSE - Conan is not installed, local files are used\n${ColourReset}")
	endif()
endif()