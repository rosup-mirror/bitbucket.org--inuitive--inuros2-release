#pragma once

#include "InuDefs.h"

/*
* File - SensorControlDefines.h
*
* This file is part of the Inuitive SDK
*
* Copyright (C) 2020 All rights reserved to Inuitive
*
*/
namespace InuDev
{
	/// \brief    Exposure parameters
	///////////////////////////////////////////////////////////////////////
	struct CExposureParams
	{
		/// \brief    Exposure Time of the sensor
		uint32_t    ExposureTime = 0;

		/// \brief    Digital Gain of the sensor
		float    DigitalGain = 0.0;

		/// \brief    Analog Gain of the sensor
		float    AnalogGain = 0.0;

		/// \brief    Isp Gain of the sensor
		float IspGain = 0.0;
	};

	///////////////////////////////////////////////////////////////////////
	/// \brief    ROI (region of interest) for automatic sensor control  algorithm
	///////////////////////////////////////////////////////////////////////
	struct CSensorControlROIParams
	{
		/// \brief    If true then ROI is applied in automatic sensor control
		bool UseROI;

		/// \brief    Top left corner of ROI
		CPoint<2, unsigned int> ROITopLeft;

		/// \brief    Bottom right corner of ROI
		CPoint<2, unsigned int> ROIBottomRight;

		/// \brief    Default constructor, when ROITopLeft=ROIBottomRight=0 then ROI is not apply
		CSensorControlROIParams() : UseROI(false), ROITopLeft(0, 0), ROIBottomRight(0, 0) {}
	};

	///////////////////////////////////////////////////////////////////////
	/// \brief    Sensor control parameters
	///////////////////////////////////////////////////////////////////////
	struct CSensorControlParams :public CExposureParams
	{

		/// \brief    If this flag is true then automatic algorithm for gain and exposure time adjustment (AGC) is activated.
		bool AutoControl;

		/// \brief     ROI of each sensor
		CSensorControlROIParams Params;

		/// \brief    Default constructor, automatic sensor control is on
		CSensorControlParams() : AutoControl(false) { }
	};

	///////////////////////////////////////////////////////////////////////
	/// \brief    Auto Exposure parameters
	///////////////////////////////////////////////////////////////////////
	struct CAutoExposureParams
	{
		// If number (in %) of saturated pixel is above this value, then the frame is saturated
		uint32_t NSatMax;
		// Pixels (only inside ROI) above/equal this value are defined as saturated
		uint32_t GlSat;
		// max allowed value for median
		uint32_t MdMax;
		// min allowed value for median
		uint32_t MdMin;
		// normal ET step
		uint32_t ExposureStepResolution;
		// In case of saturation: threshold (in %) to choose aggressive or normal step
		// If (number (in %) of saturated pixel- nSatMax)> deltaSatMax Can choose aggressive step
		uint32_t DeltaSatMax;
		// aggressive ET step
		uint32_t AggressiveStep;
		// waiting frames between each activation
		uint32_t NoActivationPeriod;
		uint32_t ExposureMax;
		uint32_t ExposureMin;
		// Activate debug prints
		uint32_t Debug;
		// TSNR target value
		float SnrTarget;
		// Memory weight factor for current slope
		float SlopeWeight;
		// Auto exposure algorithm version
		uint32_t AlgVersion;
	};
}

