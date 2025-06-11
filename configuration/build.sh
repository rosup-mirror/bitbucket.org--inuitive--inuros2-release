#!/bin/bash -x

########################################################################################
# Name:		~./build.sh
# Purpose:	InuROS 2 build
# By:		Amiad Salton
# Date:		07-Jan-2024
# Arguments:
#		1 - SDK branch name (from git)
#		2 - SDK version number
#		3 - InuROS branch name (from git)
#		4 - InuROS revision number 
########################################################################################

set +e

echo $# arguments 
if [ $# -ne 7 ]; 
    then echo "illegal number of parameters, should be: INUROS_VERSION_NUM PLATFORM PROD_DIR PROD_NAME ARC CONAN_EXE DEBIAN_BUILD"
fi

INUROS_VERSION_NUM=$1
PLATFORM=$2
PROD_DIR=$3
export PROD_NAME=$4
CONAN_EXE=$5
CMAKE_EXE=$6

if [ $# == 7 ]; then
	DEBIAN_BUILD=$7
else
	DEBIAN_BUILD=0
fi

pwd

export INUITIVE_STREAMS_LIBS=/local/home/build_for_ros2/sdk/bin/${PLATFORM}
export INUITIVE_STREAMS_INCLUDE=/local/home/build_for_ros2/sdk/include
export INUITIVE_COMMON_INCLUDE=/local/home/build_for_ros2/inucommon/include
export INUITIVE_COMMON_LIBS=/local/home/build_for_ros2/inucommon/bin/${PLATFORM}
export INUITIVE_INUSW_INCLUDE_DIR=/local/home/ros2_ws/src/inuros2-jenkins02/from_conan/${PLATFORM}/Inuitive/InuDev/include
export INUROS_DOC=$(pwd)/doc
if [ "${PLATFORM}" = "linux_gcc-7.3_armv8" ]
then
	#Build local - no need to define compiler
    export LINUX_ARMV8_BIN_PATH=/usr/bin
	export LINUX_ARMV8_PREFIX=
	ARCH_LOWER="arm"
	ARCH_CAPITAL="ARM"
else
	ARCH_LOWER="amd"
	ARCH_CAPITAL="AMD" 	
fi

if [ "${PROD_NAME}" = "noetic" ]
then
	#Build local - no need to define compiler
    PROD_NAME_TYPE="focal"
else
    PROD_NAME_TYPE="bionic"
fi
if [ -d  ./../opt ]
then
	sudo rm -rf "./../opt"
fi

#build inucommon
cd /local/home/build_for_ros2 || exit 1
if [ -d inucommon ]
then
	cd inucommon || exit 1
	
	#clean
	rm -rf out
    if [ $? -ne 0 ]; then
        echo "==================   InuCommon clean failed  ================"
        exit 1
    fi	
	
    ${CMAKE_EXE} . -G Ninja -DCMAKE_MAKE_PROGRAM=ninja -DUSE_CONAN=True -DCMAKE_BUILD_TYPE=Release -DCMAKE_TOOLCHAIN_FILE=cmake/${PLATFORM}.cmake  -DSDK_BUILD=TRUE -DLOCAL_RESOURCES=TRUE -DINUSTREAMS_ONLY=TRUE -DCONAN_COMMAND=${CONAN_EXE} -Bout/build/${PLATFORM}
    if [ $? -ne 0 ]; then
        echo "==================   InuCommon build failed  ================"
        exit 1
    fi  
    "${CONAN_EXE}" remove "opencv_*/*" -b -s -f
    "${CONAN_EXE}" remove "boost_*/*" -b -s -f
    "${CONAN_EXE}" remove "inucommon*/*" -b -s -f
    "${CONAN_EXE}" remove "tiff_linux*/*" -b -s -f
    "${CONAN_EXE}" remove "yaml-cpp*/*" -b -s -f
    if [ "$?" != "0" ]; then
        echo "ERROR - failed to clean InuSW version from Conan, exit"
        exit 1
    fi 
    cd "out/build/${PLATFORM}" || exit 1
    ninja
    if [ $? -ne 0 ]; then
        echo "==================   InuCommon build failed  ================"
        exit 1
    fi 
    
    strip "../../../bin/${PLATFORM}/libInuCommonUtilities.so"
    if [ $? -ne 0 ]; then
        echo "==================   InuCommon strip failed  ================"
        exit 1
    fi 
    
    #copy the result to installation path so the InuROS wil use it
    sudo cp "../../../bin/${PLATFORM}/libInuCommonUtilities.so" "/opt/ros/${PROD_NAME}/lib/."
    if [ $? -ne 0 ]; then
        echo "==================   InuCommon copy Failed  ================"
        exit 1
    fi
fi


#build inustreams 
cd /local/home/build_for_ros2 || exit 1
if [ -d sdk ]
then
	cd sdk || exit 1
	
	#clean
	rm -rf out
    if [ $? -ne 0 ]; then
        echo "==================   SDK clean failed  ================"
        exit 1
    fi	
	
    ${CMAKE_EXE} . -G Ninja -DCMAKE_MAKE_PROGRAM=ninja -DUSE_CONAN=True -DCMAKE_BUILD_TYPE=Release -DCMAKE_TOOLCHAIN_FILE=cmake/${PLATFORM}.cmake  -DSDK_BUILD=TRUE -DLOCAL_RESOURCES=TRUE -DINUSTREAMS_ONLY=TRUE -DCONAN_COMMAND=${CONAN_EXE} -Bout/build/${PLATFORM}
    if [ $? -ne 0 ]; then
        echo "==================   SDK build failed  ================"
        exit 1
    fi  
    
    cd "out/build/${PLATFORM}" || exit 1
    ninja
    if [ $? -ne 0 ]; then
        echo "==================   SDK build failed  ================"
        exit 1
    fi
    
    strip "../../../bin/${PLATFORM}/libInuStreams.so"
    if [ $? -ne 0 ]; then
        echo "==================   SDK strip failed  ================"
        exit 1
    fi
    
    # Copy the result to installation path so the InuROS wil use it
    sudo cp "../../../bin/${PLATFORM}/libInuStreams.so" "/opt/ros/${PROD_NAME}/lib/."
    if [ $? -ne 0 ]; then
        echo "==================   SDK copy failed  ================"
        exit 1
    fi
fi

cd /local/home/build_for_ros2 || exit 1
if [ ! -d /opt/ros/${PROD_NAME}/include/InuDev/. ]
then
	sudo mkdir -p "/opt/ros/${PROD_NAME}/include/InuDev/."
fi
sudo cp -r ${INUITIVE_INUSW_INCLUDE_DIR}/* "/opt/ros/${PROD_NAME}/include/InuDev/."

cd /local/home/ros2_ws/src/inuros2-jenkins02  || exit 1
pwd

#sed -i "s/SW_Version: \"\"/SW_Version: \"${INUSW_VERSION_NUM}\"/" "cfg/InuSW_Version.txt"

perl ./configuration/updateInuROSversion_Linux.pl . "${INUROS_VERSION_NUM}"
if [ $? -ne 0 ]; then
   echo "ERROR - failed to update version, exit ..."
   exit 1
fi

if [ ${DEBIAN_BUILD} == "1" ]; then
	. "/opt/ros/${PROD_NAME}/setup.sh"

	rosdep init 
	
	rosdep update
	
	bloom-generate rosdebian 
	
	dh_clean 

	fakeroot make --no-print-directory -f debian/rules binary 
	if [ $? -ne 0 ]; then 
		echo "================== Build Failed ================" 
		exit 1 
	fi 

	if [ ! -d ${PROD_DIR} ] 
	then 
		mkdir -p "${PROD_DIR}"
	 fi 
	 
	cp ../*.deb "${PROD_DIR}"
	cp ../*.ddeb "${PROD_DIR}"
else 
	cd /local/home/ros2_ws || exit 1

	rm -rf build/ install/ log/
	. "/opt/ros/${PROD_NAME}/setup.sh"

	colcon build --symlink-install
	if [ $? -ne 0 ]; then
	   echo "ERROR - colcon build failed, exit ..."
	   exit 1
	fi

	cd src/inuros2-jenkins02 || exit 1

	cp launch/Inuros2.launch.py /local/home/ros2_ws/install/lib
	if [ $? -ne 0 ]; then
	   echo "ERROR - failed to copy launch/Inuros2.launch.py, exit ..."
	   exit 1
	fi

	pwd

	PACKAGE_DIR="../opt/ros/${PROD_NAME}"
	if [ -d  ./../opt ]
	then
		sudo rm -rf "./../opt"
	fi

	mkdir -p "${PACKAGE_DIR}/bin"

	mkdir -p "${PACKAGE_DIR}/lib/pkgconfig"
	mkdir -p "${PACKAGE_DIR}/lib/python3.8"
	mkdir -p "${PACKAGE_DIR}/lib/inuros2"

	mkdir -p "${PACKAGE_DIR}/share/inuros2/cmake"
	mkdir -p "${PACKAGE_DIR}/share/inuros2/config"
	mkdir -p "${PACKAGE_DIR}/share/inuros2/launch"
	mkdir -p "${PACKAGE_DIR}/share/inuros2/msg"
	mkdir -p "${PACKAGE_DIR}/include/InuDev/InuDev/."

	sudo cp -r ${INUITIVE_INUSW_INCLUDE_DIR}/* "${PACKAGE_DIR}/include/InuDev/."
	if [ $? -ne 0 ]; then
	   exit 1
	fi

	sudo cp -rvl /local/home/ros2_ws/install/inuros2/bin/* "${PACKAGE_DIR}/lib"
	if [ $? -ne 0 ]; then
	   exit 1
	fi

	sudo cp -rvl /local/home/ros2_ws/install/inuros2/lib/* "${PACKAGE_DIR}/lib"
	if [ $? -ne 0 ]; then
	   exit 1
	fi
	sudo cp -rvl /local/home/ros2_ws/install/inuros2/share/* "${PACKAGE_DIR}/share"
	if [ $? -ne 0 ]; then
	   exit 1
	fi
	rm "${PACKAGE_DIR}/lib/inuros2_camera_node"
	
	TAR_GZ_NAME="inuros2_v${INUROS_VERSION_NUM}_${PROD_NAME}_${ARCH_CAPITAL}.tar.gz"
	tar -czvf "${TAR_GZ_NAME}" "${PACKAGE_DIR}"


	if [ ! -d  ${PROD_DIR} ]
	then
		mkdir -p ${PROD_DIR}
	fi

	cp "${TAR_GZ_NAME}" "${PROD_DIR}"

fi

tag_name="v${INUROS_VERSION_NUM}_${ARCH_CAPITAL}_${PROD_NAME}"
touch "${PROD_DIR}/InuSW_Version_${INUSW_VERSION_NUM}.txt"

# Check if the tag already exists
if git rev-parse --quiet --verify "refs/tags/$tag_name" > /dev/null; then
  echo "Tag '$tag_name' already exists. Skipping tag creation."
else
  # Create the tag
  git tag "$tag_name"
  git push origin --tags
  echo "Tag '$tag_name' created successfully."
fi

echo SUCCESS
