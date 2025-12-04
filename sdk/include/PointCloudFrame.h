/*
* File - PointCloudFrame.h
*
* This file is part of the Inuitive SDK
*
* Copyright (C) 2019 All rights reserved to Inuitive
*
*/

#ifndef __POINT_CLOUD_FRAME_H__
#define __POINT_CLOUD_FRAME_H__

#include "StreamsExport.h"

#include "GeneralFrame.h"
#include "InuSensor.h"

#include <vector>
#include <utility>

namespace InuDev
{
    ////////////////////////////////////////////////////////////////////////
    /// \brief    Represents  an PointCloud Frame that is  provided  by InuDev PointCloud stream
    ///
    /// Responsibilities:
    ///      1. Frame attributes: Format, Confidence,  NumOfPoints  and number of bytes per pixel.
    ///      2. Knows how to manage the  buffer.
    ///
    ////////////////////////////////////////////////////////////////////////
    class CPointCloudFrame : public CGeneralFrame
    {

    public:
        /// \brief    Point Cloud pixel in e3DPoints format
        typedef CPoint3D C3DPixel;

        /// \brief    3 Dimensional short point prototype
        typedef CPoint<3, short> CPoint3DShortPixel;

        /// \brief    Point Cloud pixel in e3DPointsRGB format
        struct C3DRGBPixel : public CPoint3D
        {
            byte	R;
            byte	G;
            byte	B;
            byte	Alpha;
        };

#define EPointCloudFormat_LIST(_x)                               \
            _x(Points,0)            /**< Float points       */   \
            _x(ShortPoints,1)       /**< Short points       */   \
            _x(PointsRGB,2)         /**< Float points  RGB */   \

#define EPointCloudFormat_DEF(_y,_n) e3D##_y = _n,

        /// \brief    Point Cloud Format  formats
        enum EFormat
        {
            EPointCloudFormat_LIST(EPointCloudFormat_DEF)
        };

#undef EPointCloudFormat_DEF

        /// \brief    Destructor.
        INUSTREAMS_API virtual ~CPointCloudFrame();

        /// \brief    Image width
        unsigned int GetNumOfPoints() const;

        /// \brief     Point Format
        INUSTREAMS_API EFormat      GetFormat() const;

        /// \brief    Image Size - number of pixels
        unsigned int BufferSize() const;

        /// \brief    Non mutable pointer to Frame data in e3DPoints format - e3DPoints
        ///  in the another format case  return nullptr
        INUSTREAMS_API const C3DPixel* Get3DData() const;

        /// \brief    Non mutable pointer to Frame data in e3DShortPoints format
        ///  in the another format case  return nullptr
        INUSTREAMS_API const CPoint3DShortPixel* Get3DShortData() const;

        /// \brief    Non mutable pointer to Frame data in e3DPointsRGB format - e3DPointsRGB
        ///  in the another format case  return nullptr
        INUSTREAMS_API const C3DRGBPixel* Get3DRGBData() const;

        ///// \brief    Number of bytes that are used to represent each point.
        INUSTREAMS_API unsigned int BytesPerPoint() const;

        /// \brief    Exposure parameters while this image was grabbed
        const std::map<uint16_t, CExposureParams>&   GetSensorsExposureParams() const;

        /// \brief    Number of bytes that hold one point
        INUSTREAMS_API static unsigned int BytesPerFormat(CPointCloudFrame::EFormat format);

        /// \brief    3D Segments, each pair is compised of number of points in this segment and the start point (index) of this segement
        INUSTREAMS_API const std::vector<std::pair<uint32_t, uint32_t>>& GetTheSegements() const { return mSegments;  }

        /// \brief    Returns true if the point cloud is classifed into segments 
        INUSTREAMS_API bool Is3DSegements() const { return mSegments.size() > 0; }

    protected:

        /// \brief    Constructs empty (zero size) frame
        INUSTREAMS_API CPointCloudFrame();

        /// \brief    Constructor.
        /// \param[in] iNumOfPoints   Number Of Points
        /// \param[in] iFormat        Image format (which defines  the number of bytes  per pixel).
        INUSTREAMS_API CPointCloudFrame(
            unsigned int iNumOfPoints,
            EFormat iFormat);

        /// \brief     Number Of Points
        unsigned int mNumOfPoints;

        /// \brief     Point Format
        EFormat      mFormat;

        /// \brief    Holds the ET, digital and analog gain for one stream
        std::map<uint16_t, CExposureParams> mExposureParams;

        /// \brief  Clustering of the point cloud. 
        ///         If the vector size is not zero then each pair contains the number of points that belongs to this cluster,
        ///         and the start point of this cluster (index in the points array).
        std::vector<std::pair<uint32_t, uint32_t>> mSegments;
    };

    inline CPointCloudFrame::EFormat  CPointCloudFrame::GetFormat()  const
    {
        return mFormat;
    }

    inline const std::map<uint16_t, CExposureParams>&  CPointCloudFrame::GetSensorsExposureParams() const
    {
        return mExposureParams;
    }

    inline unsigned int CPointCloudFrame::GetNumOfPoints() const
    {
        return mNumOfPoints;
    }

    inline unsigned int CPointCloudFrame::BufferSize() const
    {
        return GetDataSize();
    }

    inline unsigned int CPointCloudFrame::BytesPerPoint()const
    {
        return BytesPerFormat(mFormat);
    }

    inline const CPointCloudFrame::C3DPixel* CPointCloudFrame::Get3DData() const
    {
        if (mFormat != e3DPoints)
        {
            return nullptr;
        }

        return (CPointCloudFrame::C3DPixel*)CGeneralFrame::GetData();
    }

    inline const CPointCloudFrame::CPoint3DShortPixel* CPointCloudFrame::Get3DShortData() const
    {
        if (mFormat != CPointCloudFrame::e3DShortPoints)
        {
            return nullptr;
        }

        // Inuteface between FW and SDK
        uint32_t offset = Is3DSegements() ? 4 : 0;

        return ((CPointCloudFrame::CPoint3DShortPixel*)CGeneralFrame::GetData()) + offset;
    }

    inline const CPointCloudFrame::C3DRGBPixel* CPointCloudFrame::Get3DRGBData() const
    {
        if (mFormat != CPointCloudFrame::e3DPointsRGB)
        {
            return nullptr;
        }

        return (CPointCloudFrame::C3DRGBPixel*)CGeneralFrame::GetData();
    }
}

#endif // __POINT_CLOUD_FRAME_H__
