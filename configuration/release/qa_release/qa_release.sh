#!/bin/bash -x

if [ "$#" -lt "1" ]; then
    echo ""
    echo "Syntax:  qa_release.sh <latest version number to keep> <conan server name - if defined other then build machine - optional>"
    echo "Example: qa_release.sh 1.10.00.200"
    echo "Exit..."
    exit 1
fi

BUILD_VERSION=$1
CONAN_SERVER=$2
WORK_DIR=$(pwd)
CONAN_PATH="conan"
plt=""
echo "WORK_DIR: $WORK_DIR"
echo "BUILD_VERSION: $BUILD_VERSION"

chmod +x shared_to_local_path_converter.sh
. ./shared_to_local_path_converter.sh
echo ${CONAN_PATH}
OLD_VER_TEMP=$(echo ${BUILD_VERSION} | awk -F. '{print $1"."$2}')
if [ ${OLD_VER_TEMP} == "7.07" ]; then 
    BRANCH_NAME="InuRos2_7_7_7"
else
    OLD_VER_NAME=$(echo "${OLD_VER_TEMP}" | sed -r 's/[.]+/_/g')
    BRANCH_NAME="InuRos2_${OLD_VER_NAME}_0"
fi

if [ -k ${CONAN_SERVER} ]; then
    CONAN_SERVER="artifact-remote"
fi
QA_RELEASE_CONAN_SERVER="qa-release-remote"

##############- Download all installers -##############
inu_ros_products="${WORK_DIR}/inuros2_products_list.txt"
for product_to_install in $(grep -v "#" ${inu_ros_products}); do
    echo "=============== Current installer is: ${product_to_install} ==============="
    "${CONAN_PATH}" search "${product_to_install}/${BUILD_VERSION}" -r ${CONAN_SERVER} > searched_remote_pack.txt
    cat searched_remote_pack.txt
    if grep -wq "There are no packages" searched_remote_pack.txt;then
        echo "error: ${product_to_install} Does not exist on Artifactory via server ${CONAN_SERVER}"
        exit 1
    else
        echo "${product_to_install}/${BUILD_VERSION} exists! Will remove local copy if exists."
        "${CONAN_PATH}" remove "${product_to_install}/${BUILD_VERSION}" -f
    fi
done

cp "release/qa_release/conanfile.py" .
"${CONAN_PATH}" install . ${BUILD_VERSION}@inuitive/prod --build missing -if upload_to_conan
if [ "$?" != "0" ]; then
	echo "error: Conan install has failed!"
	exit 1
fi
cd upload_to_conan || exit 1
##############- Compose pack & upload to conan -##############
echo ${BUILD_VERSION} > "version.txt"
echo "products/${BUILD_VERSION}@${BRANCH_NAME}/release"

cp "${WORK_DIR}/release/conan/qa_release/conanfile.py" .
"${CONAN_PATH}" create . ${BRANCH_NAME}/release -r ${QA_RELEASE_CONAN_SERVER}
if [ "$?" != "0" ]; then
	echo "error: Conan create has failed!"
	exit 1
fi

"${CONAN_PATH}" upload "products/${BUILD_VERSION}@${BRANCH_NAME}/release" -r ${QA_RELEASE_CONAN_SERVER}
if [ "$?" != "0" ]; then
	echo "error: Conan upload has failed!"
	exit 1
fi

##############- Cleanup -##############
for product_to_clean in $(grep -v "#" ${inu_ros_products})
do
    "${CONAN_PATH}" remove "${product_to_clean}/${BUILD_VERSION}@inuitive/prod" -f 
done
"${CONAN_PATH}" remove "products/${BUILD_VERSION}@${BRANCH_NAME}/release" -f 

echo "============================== All pruducts version ${BUILD_VERSION} moved to QA release =============================="
echo "###### - All pruducts version ${BUILD_VERSION} moved to release to QA"
echo "###### - to get it you need to run \"conan install"
echo "###### - i.e: conan install \"products/${BUILD_VERSION}@${BRANCH_NAME}/release"
echo "###### - then you'll find it in your local conan cache, usually: ~/.conan/data or c:\\users\\<username>\\.conan\\data" 
exit 0
