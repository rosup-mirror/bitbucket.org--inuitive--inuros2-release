#!/bin/bash -x
BUILD_VERSION=$1

PATCH_VER=$(echo "$BUILD_VERSION" | awk -F. '{print $3}')
FIRSTUNIT=$(echo "$PATCH_VER" | cut -c4)
SECONEDUNIT=$(echo "$PATCH_VER" | cut -c3)
if [ "${FIRSTUNIT}" == "9" -o "${SECONEDUNIT}" -gt 0 ]
then
	VERSION_NUM=$(echo "${BUILD_VERSION}" | awk -F. '{print $1"."$2".0"$3+1".00"}')
else
	VERSION_NUM=$(echo "${BUILD_VERSION}" | awk -F. '{print $1"."$2"."$3+1".00"}')
fi
echo "${VERSION_NUM}" > tempVersion.txt
exit 0