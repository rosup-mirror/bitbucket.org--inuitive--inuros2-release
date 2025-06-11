#!/bin/bash -x

if [ "$#" -lt "1" ]; then
    echo ""
    echo "Syntax:  qa_approve.sh <version number QA approved> <conan server name - if defined other then build machine - optional>"
    echo "Example: qa_approve.sh 1.10.00.200"
    echo "Exit..."
    exit 1
fi

##############- Definitions -##############
BUILD_VERSION=$1
CONAN_SERVER=$2
WORK_DIR=$(pwd)
plt=""
CONAN_PATH="conan"

chmod +x shared_to_local_path_converter.sh
. ./shared_to_local_path_converter.sh

OLD_VER_TEMP=$(echo ${BUILD_VERSION} | awk -F. '{print $1"."$2}')
OLD_VER_NAME=$(echo "${OLD_VER_TEMP}" | sed -r 's/[.]+/_/g')
BRANCH_NAME="InuRos2_${OLD_VER_NAME}_0"

if [ -k ${CONAN_SERVER} ]; then
    CONAN_SERVER="artifact-remote"
fi

QA_RELEASE_CONAN_SERVER="qa-release-remote"
QA_APPROVED_CONAN_SERVER="qa-approved-remote"

##############- Check if approved version was released -##############
"${CONAN_PATH}" search "products/${BUILD_VERSION}" -r "${QA_RELEASE_CONAN_SERVER}" > searched_remote_pack.txt
cat searched_remote_pack.txt
if grep -wq "There are no packages" searched_remote_pack.txt;then
    echo "error: ${product_to_install} Does not exist on Artifactory via server ${CONAN_SERVER}"
    exit 1
else
    echo "${product_to_install}/${BUILD_VERSION} exists! Will remove local copy if exists."
    "${CONAN_PATH}" remove "${product_to_install}/${BUILD_VERSION}" -f
fi

##############- Download approved version -##############
cp "release/qa_approve/conanfile.py" ./
"${CONAN_PATH}" install . ${BUILD_VERSION}@${BRANCH_NAME}/release --build missing -if upload_to_conan
if [ "$?" != "0" ]; then
	echo "error: Conan install has failed!"
	exit 1
fi

cd upload_to_conan || exit 1
##############- upload to conan -##############
echo "${BUILD_VERSION}" > "version.txt"
cp "${WORK_DIR}/release/conan/qa_approve/conanfile.py" . 
"${CONAN_PATH}" create . "${BRANCH_NAME}/approved" -r "${QA_APPROVED_CONAN_SERVER}"
if [ "$?" != "0" ]; then
	echo "error: Conan create has failed!"
	exit 1
fi

"${CONAN_PATH}" upload "qa_approve/${BUILD_VERSION}@${BRANCH_NAME}/approved" -r "${QA_APPROVED_CONAN_SERVER}"
if [ "$?" != "0" ]; then
	echo "error: Conan upload has failed!"
	exit 1
fi

##############- Cleanup -##############
"${CONAN_PATH}" remove "products/${BUILD_VERSION}@${BRANCH_NAME}/release" -f
"${CONAN_PATH}" remove "qa_approve/${BUILD_VERSION}@${BRANCH_NAME}/approved" -f

echo "============================== All pruducts version ${BUILD_VERSION} moved to QA release =============================="
echo "###### - All products version ${BUILD_VERSION} moved to QA approved"
echo "###### - to get it you need to run \"conan install"
echo "###### - i.e: conan install \"qa_approve/${BUILD_VERSION}@${BRANCH_NAME}/approved"
echo "###### - then you'll find it in your local conan cache, usually: ~/.conan/data or c:\\users\\<username>\\.conan\\data" 
exit 0
