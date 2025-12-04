#!/bin/bash -x

########################################################################################
# Name:		~./checkout.sh
# Purpose:	Checkout all files that are requied for InuROS2 build
# By:		Amiad Salton
# Date:		16-Jan-2024
# Arguments:
#		1 - SDK branch name (from git)
#		2 - SDK version number
#		3 - InuROS2 branch name (from git)
#		4 - InuROS2 revision number 
########################################################################################

set +e

echo $# arguments 
if [ $# -ne 6 ];then 
	echo "illegal number of parameters, should be: INUSW_BRANCH INUSW_VERSION_NUM INUROS_BRANCH PLATFORM CONAN_EXE"
fi

INUSW_BRANCH=$1
INUSW_VERSION_NUM=$2
INUROS_BRANCH=$3
PLATFORM=$4
CONAN_EXE=$5

BUILD_VERSION=$(echo $(cat include/Version.h | grep "define INUROS_VERSION_STR" | awk -F '\"' '{print $2}') | sed -e 's/[[:space:]]*$//')
chmod +x ./configuration/promote_version.sh
. ./configuration/promote_version.sh "${BUILD_VERSION}" || exit 1
INUROS_VERSION_NUM="$(cat ./configuration/version.txt)"

git checkout ${INUROS_BRANCH}
dos2unix ./configuration/shared_to_local_path_converter.sh
chmod +x ./configuration/shared_to_local_path_converter.sh
. ./configuration/shared_to_local_path_converter.sh || exit 1

SUBSTRING=$(echo $INUSW_BRANCH| cut -c7-)
RELEASE_DIRECTORY=$(echo $SUBSTRING| sed "s/_/./g")
echo release directory is - $RELEASE_DIRECTORY

pwd

rm -rf ../../*.deb
rm -rf ../../*.ddeb
rm -rf ../../*.tar.gz
rm -rf ../../InuSW_Version_*.txt

#####################
# Retrieve the InuCommon version
#####################
cd "/local/home/ros2_ws/src/inuros2-jenkins02/from_conan/${PLATFORM}"
if [ "$?" != "0" ]
then
	echo "ERROR - inuros2 folder can't be found, exit"
	exit 1
fi 

if [ -d mydeb ]
then
	rm -rf mydeb
fi
mkdir mydeb

"${CONAN_EXE}" install . "${INUSW_VERSION_NUM}@inuitive/prod" -if tmp --build -r artifact-remote
if [ "$?" != "0" ] ;then
	echo "ERROR - failed to get InuSW version from Conan, exit"
	exit 1
fi 
"${CONAN_EXE}" remove "inudev_installer*/${INUSW_VERSION_NUM}@inuitive/prod" -f
if [ "$?" != "0" ]; then
	echo "ERROR - failed to clean InuSW version from Conan, exit"
	exit 1
fi
if [ -d mydeb/Inuitive ];then
	rm -rf mydeb/Inuitive
fi
INU_COMMON_VERSION=$(grep inucommon mydeb/vcs_${PLATFORM}.txt | sed 's/[^/]*\//''/')
echo InuCommon version is $INU_COMMON_VERSION
if [ "$INU_COMMON_VERSION" == "" ]
then
	echo "ERROR - failed to to retrive InuCommon version, exit"
	exit 1
fi

if [ -d Inuitive ]; then
	rm -rf Inuitive
fi
INUSW_TAR_NAME="InuSW_${INUSW_VERSION_NUM}_fPro_${PLATFORM}.tar.gz"
tar -xvf "mydeb/Pro/${INUSW_TAR_NAME}" || exit 1
if [ "$?" = "0" ]; then
	if [ -f "mydeb/Pro/${INUSW_TAR_NAME}" ];then 
		rm -f "mydeb/Pro/${INUSW_TAR_NAME}"
	fi
fi
if [ -e "Inuitive/InuDev/FDK" ];then 
	echo "Removing FDK from directory."
	rm -rf "Inuitive/InuDev/FDK"
fi
# Remove installation of InuSW if it is installed
echo y | sudo apt remove inudev
if [ "$?" != "0" ]
then
  echo "Failed to uninstall inudev, remove the folder"
  if [ -d /opt/Inuitive/InuDev ]
  then
	echo y | sudo rm -rf /opt/Inuitive/InuDev
	if [ "$?" != "0" ]
	then
		echo "Failed to remove InuDev installtion folder, exit"
		exit 1
	fi
  fi 
fi 

#####################
# Clone InuCommon and SDK from git
#####################

cd /local/home/ || exit 1
if [ -d build_for_ros2 ]
then
	rm -r build_for_ros2
fi 
mkdir build_for_ros2
if [ "$?" != "0" ]
then
  echo "Failed to create folder /local/home/build_for_ros2 , exit ..."
  exit 1
fi

cd /local/home/build_for_ros2 || exit 1

clone_repo(){
	local repo_name=$1
	local version_tag=$2
	if [ -d "${repo_name}" ]; then
		rm -rf "${repo_name}"
	fi
	git clone --depth 1 git@bitbucket.org:inuitive/"${repo_name}".git "${repo_name}"
	if [ "$?" != "0" ]; then
		echo "Failed to clone SDK, exit ..."
		exit 1
	fi
	cd "${repo_name}" || exit 1
	git fetch --depth 1 origin tag "${version_tag}"
	git checkout tags/"${version_tag}"
	if [ "$?" != "0" ]; then
		echo "Failed to checkout ${repo_name} to tag ${version_tag}"
		exit 1
	fi
	cd - || exit 1
}

# get sdk and inucommon source code
clone_repo sdk "${INUSW_VERSION_NUM}"
clone_repo inucommon "${INU_COMMON_VERSION}"

cd "/local/home/ros2_ws/src/" || exit 1
if [ -d vision_msgs ]; then
	rm -rf vision_msgs
fi

#git clone --depth 1 https://github.com/Kukanani/vision_msgs.git

#cd vision_msgs/ || exit 1
#git switch -c remotes/origin/ros2
#git checkout ros2
#cd - || exit 1
exit 0
