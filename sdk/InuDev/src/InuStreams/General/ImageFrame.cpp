
#include "ImageFrame.h"
#include "OSUtilities.h"

using namespace InuDev;
using namespace std;


//////////////////////////////////////////////////////////////////////
//                      CLASS CImageFrame IMPLEMENTATION            //
//////////////////////////////////////////////////////////////////////

CImageFrame::CImageFrame() :
    mWidth(0),
    mHeight(0),
    mCroppedImageWidth(0),
    mCroppedImageHeight(0),
    mCroppedImageTopLeftW(0),
    mCroppedImageTopLeftH(0),
    mFormat(eEmpty),
    mReadoutTime(0),
    mNumOfInvalidDepthPixels(0),
    mMinDisparity(0),
    mMaxDisparity(0),
    mDepthScale(1),
    mDepthPosition(0),
    mDepthRegistrationType(EAlgorithmSource::eNoAlgorithm),
    mUndistortionType(EAlgorithmSource::eNoAlgorithm)

{
}

CImageFrame::CImageFrame(unsigned int iWidth, unsigned int iHeight, unsigned int iImageWidth, unsigned int iImageHeight, unsigned short iStartX, unsigned short iStartY, unsigned int iFormat, unsigned int iMinDisparity, unsigned int iMaxDisparity) :
    mWidth(iWidth),
    mHeight(iHeight),
    mCroppedImageWidth(iImageWidth),
    mCroppedImageHeight(iImageHeight),
    mCroppedImageTopLeftW(iStartX),
    mCroppedImageTopLeftH(iStartY),
    mFormat(iFormat),
    mReadoutTime(0),
    mNumOfInvalidDepthPixels(0),
    mMinDisparity(iMinDisparity),
    mMaxDisparity(iMaxDisparity),
    mDepthScale(1),
    mDepthPosition(0),
    mDepthRegistrationType(EAlgorithmSource::eNoAlgorithm),
    mUndistortionType(EAlgorithmSource::eNoAlgorithm)
{
    Init(ImageSize() * BytesPerPixel());
}

CImageFrame::CImageFrame(InuDev::byte* iData, unsigned int iWidth, unsigned int iHeight, unsigned int iImageWidth, unsigned int iImageHeight, unsigned short iStartX, unsigned short iStartY, unsigned int  iFormat, bool iOwnData) :
    CGeneralFrame(iData, 0, iOwnData),
    mWidth(iWidth),
    mHeight(iHeight),
    mCroppedImageWidth(iImageWidth),
    mCroppedImageHeight(iImageHeight),
    mCroppedImageTopLeftW(iStartX),
    mCroppedImageTopLeftH(iStartY),
    mFormat(EImageFormat(iFormat)),
    mReadoutTime(0),
    mNumOfInvalidDepthPixels(0),
    mMinDisparity(0),
    mMaxDisparity(0),
    mDepthScale(1),
    mDepthPosition(0),
    mDepthRegistrationType(EAlgorithmSource::eNoAlgorithm),
    mUndistortionType(EAlgorithmSource::eNoAlgorithm)
{
    SetBufferSize(mWidth*mHeight * BytesPerPixel());
}

unsigned int  CImageFrame::BytesPerPixel() const
{
    switch (mFormat)
    {
    case eEmpty:
         return 0;

	case eSegmentationImage:
    case eRAW8:
		return 1;

    case eY:
    case eY10MSB:
    case eDepth:
    case eDisparity:
    case eYUV422:
    case eYVU422:
    case eBayerGRBG:
    case eBayerRGGB:
    case eBayerBGGR:
    case eBayerGBRG:
        return 2;

    case eBGR:
    case eRGB:
	case eYUV_10B:
        return 3;

    case eBGRA:
    case eRGBA:
        return 4;

    default:
         return 0;
    }
}
