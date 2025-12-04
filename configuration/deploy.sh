#!/bin/bash -ex
JENKINS_WORKSPACE="/local/home/ros2_ws"
chmod +x ./configuration/shared_to_local_path_converter.sh
. ./configuration/shared_to_local_path_converter.sh || exit 1

INUROS_VERSION_NUM="$(cat ./configuration/version.txt)"
if [ -e package_output ];then
    rm -rf package_output
fi
mkdir -p package_output/humble
mkdir -p package_output/galactic
touch "./package_output/${PROD_DIR}/InuSW_Version_${INUSW_VERSION_NUM}.txt"

#for build_machine in UB08 192.168.81.79 inu-arm-09 192.168.81.27; do
#    TARGET_BUILD_MAC="cmadmin@${build_machine}"
#    scp "${TARGET_BUILD_MAC}":"${JENKINS_WORKSPACE}/*.tar.gz" "./package_output" || scp "${TARGET_BUILD_MAC}":"${JENKINS_WORKSPACE}/*.deb" "./package_output/humble"
#done
for build_machine in UB08 192.168.81.27; do
    TARGET_BUILD_MAC="cmadmin@${build_machine}"
    scp "${TARGET_BUILD_MAC}":"${JENKINS_WORKSPACE}/*.tar.gz" "./package_output" || scp "${TARGET_BUILD_MAC}":"${JENKINS_WORKSPACE}/*.deb" "./package_output/humble"
done

cp ./configuration/conan/conanfile.py ./.
"${CONAN_PATH}" create . inuitive/prod
"${CONAN_PATH}" upload "inuros2/${INUROS_VERSION_NUM}@inuitive/prod" -r artifact-remote --all

exit 0
