/*
* File - ImuStreamExt.h
*
* This file is part of the Inuitive SDK
*
* Copyright (C) 2014-2025 All rights reserved to Inuitive
*
*/

#ifndef __IMUSTREAMEXT_H__
#define __IMUSTREAMEXT_H__

#include "ImuStream.h"


namespace InuDev
{
    class CImuStreamExt : public CImuStream
    {

    public:
        virtual ~CImuStreamExt() {}

		/// \brief    Derived interface, Start without initial parameters
		using CBaseStream::Start;

		/// \brief    Start
		///
		/// Starts streaming IMU frames from HW (but not on the USB).
		/// \param[in] iActivateImuCalculationIntrinsics use intrinsics optical data to improves IMU values,
		/// \ will override InuServiceParams.xml ActivateImuIntrinsics.
		/// \return CInuError    Error code, InDev::eOK if operation successfully completed.
		virtual CInuError Start(bool iActivateImuCalculationIntrinsics) = 0;

        /// \brief    Set IMU 'OnTheFly' window size
        /// \param[out] oWindowSize    returns the window size - 0 is disabled.
        /// \return CInuError    Error code, InDev::eOK if operation successfully completed.
        virtual CInuError OnTheFlyCompensation(bool iActivate) = 0;

    protected:
		CImuStreamExt() { }

    private:

    };
}
#endif // __IMUSTREAMEXT_H__