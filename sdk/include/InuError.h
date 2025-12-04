/*
* File - InuError.h
*
* This file is part of the Inuitive SDK
*
* Copyright (C) 2014-2025 All rights reserved to Inuitive
*
*/


#ifndef __INUERROR_H__
#define __INUERROR_H__

#ifdef INUSTREAMS_EXPORTS
    #ifdef __GNUC__
        #ifndef __linux__
            #define INUSTREAMS_ERROR_API __attribute__ ((dllexport))
        #else
            #define INUSTREAMS_ERROR_API __attribute__ ((visibility ("default")))
        #endif
    #else
        #define INUSTREAMS_ERROR_API __declspec(dllexport)
    #endif
#else
    #ifdef __GNUC__
        #ifndef __linux__
            #define INUSTREAMS_ERROR_API __attribute__ ((dllimport))
        #else
            #define INUSTREAMS_ERROR_API __attribute__ ((visibility ("default")))
        #endif
    #else
        #define INUSTREAMS_ERROR_API
    #endif
#endif

#include <string>

namespace InuDev
{
    #define HOST_ERR_PID 5
    #define HOST_PID_MASK(pid)    (pid << 24)
    #define HOST_MID_MASK(mid)    (mid << 16)
    #define ERRG_HOST_MASK(error) error | HOST_PID_MASK(HOST_ERR_PID)

    ///////////////////////////////////////////////////////////////////////
    // \brief    Error codes that may be returned by InuDev
    ///////////////////////////////////////////////////////////////////////
    enum EErrorCode {

        eOK = 0,
        eStatusOK = ERRG_HOST_MASK(0),

        // General errors
        eGeneralException = ERRG_HOST_MASK(1),
        eSerializationException = ERRG_HOST_MASK(2),
        eEventException = ERRG_HOST_MASK(3),
        eSyncObjectException = ERRG_HOST_MASK(4),
        eThreadException = ERRG_HOST_MASK(5),
        eSharedMemoryException = ERRG_HOST_MASK(6),
        eBufferAllocationException = ERRG_HOST_MASK(7),
        eServiceNotFound = ERRG_HOST_MASK(8),
        eIPCException = ERRG_HOST_MASK(9),
        eFileOpenError = ERRG_HOST_MASK(10),
        eServiceFailure = ERRG_HOST_MASK(11),
        eServiceNotInitaliazed = ERRG_HOST_MASK(12),
        eUSBDisconnect = ERRG_HOST_MASK(13),
        eUSBConnect = ERRG_HOST_MASK(14),
        eChannelIDInvalid = ERRG_HOST_MASK(16),
        eNegativeDisparityOffset = ERRG_HOST_MASK(17),
        eNoMatchingFormat = ERRG_HOST_MASK(18),
        eUnexpectedInitParameter = ERRG_HOST_MASK(19),
        eWrongBootType = ERRG_HOST_MASK(20),
        eMessageUnhandled = ERRG_HOST_MASK(21),
        eModuleReady = ERRG_HOST_MASK(22),
        eModuleNotReady = ERRG_HOST_MASK(23),
        eMismatchBufferSize = ERRG_HOST_MASK(24),
        eFWGeneralError = ERRG_HOST_MASK(25),
        ePasswordError = ERRG_HOST_MASK(26),
        eMapNotEmptyError = ERRG_HOST_MASK(27),
        eModuleNotStarted = ERRG_HOST_MASK(28),
        eNotSupportedByChipRevision = ERRG_HOST_MASK(29),
        eFailedToUnregister = ERRG_HOST_MASK(30),
        eFailedToCloseStream = ERRG_HOST_MASK(31),
        eInvalidInterleavedType = ERRG_HOST_MASK(32),
        eCropWidthShouldBe16multiplier = ERRG_HOST_MASK(33),
        eInvalidFrame = ERRG_HOST_MASK(34),
        eInvalidChannelFormat = ERRG_HOST_MASK(35),
        eUnexpectedParameterValue = ERRG_HOST_MASK(36),  ///<  Illegal input parameter
        eUnsupportedPlatform = ERRG_HOST_MASK(37),
        eConfidenceUnsupported = ERRG_HOST_MASK(38),
        eForwardCompatibility = ERRG_HOST_MASK(39),
        eBackwardCompatibility = ERRG_HOST_MASK(40),
        eWrongFlashCode = ERRG_HOST_MASK(41), ///<  Wrong code, flash operation are protected by a private code
        eCnnAppAlreadyInitiated = ERRG_HOST_MASK(42),
        eCnnRGBChannelAlreadyrunning = ERRG_HOST_MASK(43),
        eCropChannelIsMissing = ERRG_HOST_MASK(44),
        eNoMatchingChannelId = ERRG_HOST_MASK(45),
        eInternalError = ERRG_HOST_MASK(46),   ///<  Internal error - unexpected error
        eInitError = ERRG_HOST_MASK(47),  ///<  Fails to initiate service
        eStateError = ERRG_HOST_MASK(48), ///<  Requested operation is prohibited for current state of this Stream
        eSensorControlModeNotSupported = ERRG_HOST_MASK(49),
        eFailedSensorControlParams = ERRG_HOST_MASK(50),    ///<  Sensor control patially successful
        eTimeoutError = ERRG_HOST_MASK(51),
        eStreamWrongState = ERRG_HOST_MASK(52),
        eRequestCanceled = ERRG_HOST_MASK(53),
        eFailedToInitLibrary = ERRG_HOST_MASK(54),
        eInterleaveMissMatch = ERRG_HOST_MASK(55),
        eDualSensorIdentificationError = ERRG_HOST_MASK(56),  ///<  Sensor Identification Error, please check Master/Slave configuration

        // Storage errors
        eMisssingStorageException = ERRG_HOST_MASK(200),
        eMisssingTableException = ERRG_HOST_MASK(201),
        eMisssingKeyException = ERRG_HOST_MASK(202),
        eSaveException = ERRG_HOST_MASK(203),

        // NU3000 Driver Errors
        eFinalizeException = ERRG_HOST_MASK(401),
        eStartException = ERRG_HOST_MASK(402),
        eStopException = ERRG_HOST_MASK(403),
        eAcquisitionException = ERRG_HOST_MASK(404),
        eServiceStateException = ERRG_HOST_MASK(405),
        eWrongWorkMessageType = ERRG_HOST_MASK(406),
        eFailedToLoadRegister = ERRG_HOST_MASK(407),
        eCantGetInfoFromBothSensors = ERRG_HOST_MASK(408),
        eFailedToWriteToSensorUVC = ERRG_HOST_MASK(409),
        eFailedToLoadLUT = ERRG_HOST_MASK(410),
        eFaileToRetrieveSensorID = ERRG_HOST_MASK(411),
        eCevaReadError = ERRG_HOST_MASK(412),
        eCevaLoadError = ERRG_HOST_MASK(413),
        eSetFWParams = ERRG_HOST_MASK(414),
        eGetFWParams = ERRG_HOST_MASK(415),
        eStartFWAlgorithm = ERRG_HOST_MASK(416),
        eReadRegister = ERRG_HOST_MASK(417),
        eFPSMissMatchError = ERRG_HOST_MASK(418),
        eFailed2ConnectWithSensor = ERRG_HOST_MASK(419),
        eFailedBindNods = ERRG_HOST_MASK(420),
        eFailedStartComplex = ERRG_HOST_MASK(421),
        eNotSupportedByCurrentModel = ERRG_HOST_MASK(422),
        eWriteRegisterError = ERRG_HOST_MASK(423),
        eDpeFuncUpdateError = ERRG_HOST_MASK(424),
        eIspError = ERRG_HOST_MASK(425),

        // injection
        eBadInjectionStream = ERRG_HOST_MASK(700),
        eInjectionError = ERRG_HOST_MASK(701),
        eFailedWriteInjectionError = ERRG_HOST_MASK(702),

        // Recording/Player
        eNoFilesToPlay = ERRG_HOST_MASK(1802),
        eRcordingError = ERRG_HOST_MASK(1803),

        // Read/Write camera data from flash
        eCompressionError = ERRG_HOST_MASK(1901),
        eDecompressionError = ERRG_HOST_MASK(1902),
        eReadFromFlash = ERRG_HOST_MASK(1903),
        eWriteToFlash = ERRG_HOST_MASK(1904),
        eGetFlashSize = ERRG_HOST_MASK(1905),
        eFlashNotEnoughSpace = ERRG_HOST_MASK(1906),
        eCalibrationDataLoad = ERRG_HOST_MASK(1907),
        eWrongModelName = ERRG_HOST_MASK(1908),
        eChmodError = ERRG_HOST_MASK(1909),
        eFlashDynamicCalibPreCond = ERRG_HOST_MASK(1910),
        eEraseDynamicCalib = ERRG_HOST_MASK(1911),
        eFlashDynamicCalib = ERRG_HOST_MASK(1912),
        eFailedToGenerateCCD = ERRG_HOST_MASK(1913),
        eFailedToLoadGeneratedCCD = ERRG_HOST_MASK(1914),

        // Depth Errors
        eBadPointCloudFPS = ERRG_HOST_MASK(2005),
        eDroppedPointCloudFrame = ERRG_HOST_MASK(2006),
        eBadPointCloudDecimationFactor = ERRG_HOST_MASK(2007),
        eInformatioMapWithBlob = ERRG_HOST_MASK(2008),
        eBlobNotSupported = ERRG_HOST_MASK(2009),
        eBadPointCloudFromFW = ERRG_HOST_MASK(2010),
        eStaticTemporalFilterAlreadyStarted = ERRG_HOST_MASK(2011),
        eTemporalFilterAlreadyStarted = ERRG_HOST_MASK(2012),
        eTemporalFilterFailedToStartInFW = ERRG_HOST_MASK(2013),
        eBlobFilterFailedToStartInFW = ERRG_HOST_MASK(2014),
        eBlobFilterNotActive = ERRG_HOST_MASK(2015),
        eFWFiltersFailedToStart = ERRG_HOST_MASK(2016),
        eTemporalFilterNotActive = ERRG_HOST_MASK(2017),
        eDepthRegistrationToIrIsNotSupportted = ERRG_HOST_MASK(2018),
        eDepthPostProcessingModeNotSupported = ERRG_HOST_MASK(2019),

        // Sensor Configuration
        eNoSensorConfiguration = ERRG_HOST_MASK(3001),
        eNoWebCamOpticalData = ERRG_HOST_MASK(3002),
        eFailedLoadingInuModelsDB = ERRG_HOST_MASK(3003),
        eModelNameNotFound = ERRG_HOST_MASK(3004),
        eGetSensorParamsError = ERRG_HOST_MASK(3005),
        eUnexpectedNegativeBaseline = ERRG_HOST_MASK(3006),
        eInCalibrationModeCalibrationDataNotLoaded = ERRG_HOST_MASK(3007),
        eInterleaveModeNotSupportedByChannel = ERRG_HOST_MASK(3008),
        eInvalidCalibrationSize = ERRG_HOST_MASK(3009),
        eSetROIIsNotAllowed = ERRG_HOST_MASK(3010),

        //CNN
        eInitAILibraryFailed = ERRG_HOST_MASK(4003),
        eFaceRecognitionAI = ERRG_HOST_MASK(4004),
        eObjectsDetectionAI = ERRG_HOST_MASK(4005),
        eCnnAttributesSize = ERRG_HOST_MASK(4006),
        eCnnStartFailed = ERRG_HOST_MASK(4007),
        eCnnStopFailed = ERRG_HOST_MASK(4008),
        eCnnReleaseNetworksFailed = ERRG_HOST_MASK(4009),
        eCnnRemoveFaceFailed = ERRG_HOST_MASK(4010),
        eEnrollProcess = ERRG_HOST_MASK(4011),
        eEnrollNotStarted = ERRG_HOST_MASK(4012),

        // Projector
        eAlternateProjectorNotSupported = ERRG_HOST_MASK(5000),
        eAlternateProjectParameter = ERRG_HOST_MASK(5001),

        //Slam
        eSlamByAlgoRequiersInterleave = ERRG_HOST_MASK(6000),
        eSlamSharedMemFileSizeExceededMaxLimit = ERRG_HOST_MASK(6001),

        //Image
        eCameraIsInImageOrientation = ERRG_HOST_MASK(7000), 

    };

    ////////////////////////////////////////////////////////////////////////
    /// \brief    InuDev Error class.
    ///
    /// Role: Encapsulates internal error presentation and provides comprehensive error codes.
    ///
    /// Responsibilities:
    //      1. Knows how to generate a meaning error description (string or EErrorCode)
    ///
    ////////////////////////////////////////////////////////////////////////
    class INUSTREAMS_ERROR_API CInuError
    {
    public:

        /// \brief    Construction from InuDev internal error code.
        CInuError(int errorCode, const std::string& errorString = std::string());

        /// \brief    Construction from InuDev exported error code.
        CInuError(int errorCode, const char* logFormatString, ...); // Additional Log information (if there are more actual parameters then it should be a formatted string
        
        ~CInuError();

         /// \brief    Conversion to exported error code.
        operator EErrorCode() const;

        /// \brief    Returns InuDev internal error code.
        operator int() const  {  return mErrorCode; }

        /// \brief    Conversion to comprehensive error description.
        operator std::string() const;

        /// \brief    Additional error information (which is printed to log) 
        const std::string& GetAdditionalInfo() const { return mAdditionalInfo; }

        /// \brief    True if the error indicates on success 
        bool Success() const { return mErrorCode == eOK || mErrorCode == eStatusOK; }

    private:

        /// \brief    InuDev internal error code.
        int mErrorCode;

        /// \brief    Comprehensive error description.
#ifdef _MSC_VER
        #pragma warning(suppress: 4251)
        std::string mAdditionalInfo;
#else
        std::string mAdditionalInfo;
#endif

        bool IsHostError() const;
    };

    inline CInuError::operator EErrorCode() const
    { 
        if (Success())
        {
            return eOK;
        }

        if (!IsHostError())
        {
            return eInternalError;
        }

        return EErrorCode(mErrorCode);
    }

    inline bool CInuError::IsHostError() const 
    {   
        return Success() || mErrorCode >> 24 == HOST_ERR_PID;
    }


}

#endif  //__INUERROR_H__
