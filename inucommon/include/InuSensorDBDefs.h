
#ifndef __INUSENSORSDBDEFS_H__
#define __INUSENSORSDBDEFS_H__


#ifdef INUSENSORSDB_EXPORTS
    #ifdef __GNUC__
        #if defined(__linux__) || defined(__APPLE__)
            // Linux or macOS: Use visibility attributes
            #define INUSENSORSDB_API __attribute__ ((visibility ("default")))
        #else
            // Other platforms (e.g., MinGW): Use dllexport
            #define INUSENSORSDB_API __attribute__ ((dllexport))
        #endif
    #else
        // Windows: Use __declspec(dllexport)
        #define INUSENSORSDB_API __declspec(dllexport)
    #endif
#else
    #ifdef __GNUC__
        #if defined(__linux__) || defined(__APPLE__)
            // Linux or macOS: Use visibility attributes
            #define INUSENSORSDB_API __attribute__ ((visibility ("default")))
        #else
            // Other platforms (e.g., MinGW): Use dllimport
            #define INUSENSORSDB_API __attribute__ ((dllimport))
        #endif
    #else
        // Windows: Use __declspec(dllimport)
        #define INUSENSORSDB_API __declspec(dllimport)
    #endif
#endif

namespace InuCommon
{
    enum EInuSensorsDBErrors
    {
        eOK = 0,

        eInternalError,
        eCantRetrieveCalibrationFromTiff,
        eEmptyCalibrationDir,

        // InuModels 
        eBadFileRevision = 100,    /// File revision is not updated
        eFileOpen,           /// Can't open input file 
        eModelNameNotFound,  /// ModelName not found in data base file	

        // CalibrationData
        eFileNotFound = 200,
        eMetaDataFileNotFound,
        eRegistersFileNotFound,
        eMissingKeyInRegistersFile,
        eMissingTemperatures,
        eNoRevisions,
        eOpticalDataFileNotFound,
        eOpticalDataFileMissingValue,
        eFailedToReadConfigIreg,
        eUnexpectedEmptyCalibrations,
        eNoValidResolution,
        eSaveOpticalData,
        eMetaDataFileError,
        eMetaDataFileUndexpectedValue,
        eMetaDataFileSensorIdMatch,
		eFailedToCopyFolder,
        eFaliedToDeleteFile,
        eWrongSensorID,

        // Interpolation errors
        eFailedToCreateFolder = 300,
        eFailedToRemoveFolder,
        eFailedToCreateMetaData,
        eNoRegisterDataForReSize,
        eInterpolationSize,
        eCantGetWarmOrCOld,
        eUpdateHotOrCold,
        eFolderAlreadyExists,
        eFailedToCleanDir,

        // RunDSR errors
        eDSRFailed = 400,
        eYmlNotFound,

    };
}

#endif