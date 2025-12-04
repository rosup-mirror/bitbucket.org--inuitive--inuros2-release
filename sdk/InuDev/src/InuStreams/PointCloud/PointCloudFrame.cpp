#include "PointCloudFrame.h"

using namespace InuDev;

//////////////////////////////////////////////////////////////////////
//                      CLASS CPointCloudFrame IMPLEMENTATION       //
//////////////////////////////////////////////////////////////////////

CPointCloudFrame::CPointCloudFrame()
    :   mNumOfPoints(0)
    ,   mFormat((EFormat)0)
    ,   mSegments()
{
}

CPointCloudFrame::CPointCloudFrame(
    unsigned int iNumOfPoints,
    EFormat iFormat)
    : CGeneralFrame(iNumOfPoints*CPointCloudFrame::BytesPerFormat(iFormat))
    , mFormat(iFormat)
    , mNumOfPoints(iNumOfPoints)
    , mSegments()
{
}

CPointCloudFrame::~CPointCloudFrame()
{
}

unsigned int CPointCloudFrame::BytesPerFormat(CPointCloudFrame::EFormat format)
{
    unsigned int nSize = 0;

    switch (format)
    {
    case CPointCloudFrame::e3DPoints:
        nSize = sizeof(CPointCloudFrame::C3DPixel);
        break;

    case CPointCloudFrame::e3DShortPoints:
        nSize = sizeof(CPointCloudFrame::CPoint3DShortPixel);
        break;

    case CPointCloudFrame::e3DPointsRGB:
        nSize = sizeof(CPointCloudFrame::C3DRGBPixel);
        break;

    default:
        break;
    }

    return nSize;
}