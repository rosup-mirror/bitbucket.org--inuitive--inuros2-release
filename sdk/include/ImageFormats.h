/*
* File - ImageFormat.h
*
* This file is part of the Inuitive SDK
*
* Copyright (C) 2020 All rights reserved to Inuitive
*
*/

#pragma once

namespace InuDev
{
    ///////////////////////////////////////////////////////////////////////
    ///  \brief     Supported formats
    ///////////////////////////////////////////////////////////////////////

#define EImageFormat_LIST(_x)                                                                                   \
        _x(UndefinedFormat, -2)     /**< Used when channel format is not of  image type (e.g. Features) */        \
        _x(DefaultFormat, -1)       /**< Used to request the default channel format from the FW when starting the Sensor */ \
        _x(Empty, 0)                /**< Empty buffer */                                                          \
        _x(Depth, 1)                /**< 2 Bytes per pixel: Z-Buffer (16 bits per pixel) */                       \
        _x(BGR, 2)                  /**< 3 Bytes per pixel: B, G and R */                                         \
        _x(BGRA, 3)                 /**< 4 Bytes per pixel: B, G, R and Alpha (which is always 0xff - 100%) */    \
        _x(Disparity, 4)            /**< 2 Bytes per pixel: 4 MSB of confidence and 12 LSB of Disparities */      \
        _x(RGBA, 7)                 /**< 4 Bytes per pixel: R, G, B and Alpha (which is always 0xff - 100%) */    \
        _x(YUV422, 10)              /**< 2 bytes per pixel: Compressed Y, U, V */                                 \
        _x(RGB, 13)                 /**< 3 Bytes per pixel: R, G and B */                                         \
        _x(YVU422, 15)              /**< 2 bytes per pixel: Compressed Y, V, U */                                 \
        _x(Y, 101)                  /**< 2 Bytes per pixel: 10 bits Y (the 11th bit indicates overflow) */        \
        _x(BayerGRBG, 104)          /**< 2 Bytes per pixel: Bayer GRBG */                                         \
        _x(BayerRGGB, 105)          /**< 2 Bytes per pixel: Bayer RGGB */                                         \
        _x(BayerBGGR, 106)          /**< 2 Bytes per pixel: Bayer BGGR */                                         \
        _x(BayerGBRG, 107)          /**< 2 Bytes per pixel: Bayer GBRG */                                         \
        _x(SegmentationImage, 111)  /**< 1 Bytes per pixel: Class/Label per pixel */                              \
        _x(Y10MSB, 300)             /**< 2 Bytes per pixel: 10 bits Y located in msb */                           \
        _x(YUV_10B, 301)            /**< 3 Bytes per pixel: yyyyyyyy uuuu00yy 00uuuuuu  */                         \
        _x(RAW8, 302)               /**< 1 Byte  per pixel: Y only */                                              \

#define EImageFormat_DEF(_y,_n) e##_y = _n,

    enum EImageFormat
    {
        EImageFormat_LIST(EImageFormat_DEF)
    };

#undef EImageFormat_DEF
}
