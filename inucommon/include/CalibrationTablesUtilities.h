#ifndef __CALIBRATION_TABLES_H__
#define __CALIBRATION_TABLES_H__

#include "CommonUtilitiesDefs.h"

#include <boost/filesystem.hpp>
#include <fstream>

#ifdef _MSC_VER
#pragma warning(push)
#pragma warning(disable : 4251)
#endif

namespace  InuCommon
{ 
    ////////////////////////////////////////////////////////////////////////
    /// \brief    This class response to read & write calibration data
    ///
    /// Role: 
    /// TODO: write role 
    ///
    /// Responsibilities: 
    ///      1. Read calibration data from flash
    ///      2. Build calibration data to write to flash
    ///
    /// Comments: 
    ///
    ////////////////////////////////////////////////////////////////////////
    class COMMONUTILITIES_API CCalibrationTablesUtilities
    {
    public:
        static const std::string SW_REVISION_STR;
        static const std::string META_DATA_FILENAME;

        /// \brief  Temporary file name which is used by compression/decompression 
        static const std::string COMPRESSED_FILE_NAME;

        enum ECompressionError
        {
            eOK=0,
            eMissingCameraFiles = 1,
            eMissingCompressionApp = 2,
            eCompressedFileReading = 3,
            eCompressionError = 4,
            eCopyFolder = 5,
            eEmptyInputBuffer = 6,
            eSensorsFolderCreating = 7,
            eTempFolderCreating = 8,
            eTempFolderCleaning = 9,
            eCompressedFileEarasing = 10,
            eCompressedFileCreating = 11,
            eCompressedFileWriting = 12,
            eCompressedFileOpenning = 13,
            eUnexpectedSWRevision = 14,
            eUnrecognizedSensorModel = 15,
            eChmodError = 16,
            eFailedToCreateMetaDataFile = 17,
            eMetaDataFileCreationFolder,
            eMetaDataFileCreationFile,
            eMetaDataFileCreationData,
            eMetaDataFileError,
            eMetaDataFileUndexpectedValue,
            eMetaDataFileSensorIdMatch
        };

        enum ECalibrationTablesUtilitiesError
        {
            eStatusOk=0,
            eFailedHandleSystemParameters,
            eFailedHandlenu4kCalibrationParams,
            eFailedSetTemperatue,
            eFailedCopyUnknownFile,
            eFailedCreateEmptyFolderHW,
            eIniTempFileNotFound,
            eFailedOpenFile,
            eMissingTemperatures,
            eFailedToCleanDir,
            eFailedToCreateFolder,
            eFailedToSaveMetaData,
            eFaliedToDeleteFile,
            eUnexpectedEmptyCalibrations,
            eFailedToCopyFolder,
            eFolderDoesNotExist,
            eFailedMergeValidation,
            eFailedToUpdateFile,
            eSavingToFileFailed, 
            eFailedToMergeCalibration
        };

        /// \brief    Compress input camera calibration folder into output unsigned char buffer.
        ///
        /// \param[in]  iCalibrationData    Calibration data path
        /// \param[out] oBuffer             Output calibration data.
        /// \param[out] oCompressedFileName Output full path of compressed file
        /// \return     ECompressionError 
        static ECompressionError Compress(const std::string& iCalibrationData, 
            std::vector<unsigned char>& oBuffer,
            std::string& oCompressedFileName);

        /// \brief    Compress input camera calibration folder into output unsigned char buffer.
        ///
        /// \param[in]  iBuffer             Buffer to decompress
        /// \param[in]  iBufferSize         Buffer size
        /// \param[in]  iSensorID           Sensor ID
        /// \param[in]  iLastBurnTime       Last time that the sensor was flashed
        /// \param[in]  iDestinationPath    Where to save the calibration folder (default is in the installation config folder)
        /// \param[out] oCreateDirName      Created file name.
        /// \return     ECompressionError 
        static ECompressionError  Decompress(std::string& oCreateDirName,
            const char* iBuffer,
            uint32_t iBufferSize,
            const std::string& iSensorID = std::string(),
            uint64_t iLastBurnTime = std::numeric_limits<uint64_t>::max(),
            const std::string& iDestinationPath = std::string());

        /// \brief    Same description as previous function, but doesn't return  the created calibration dir name.
        static ECompressionError  Decompress(const char* iBuffer,
            uint32_t iBufferSize,
            const std::string& iSensorID = std::string(),
            uint64_t iLastBurnTime = std::numeric_limits<uint64_t>::max(),
            const std::string& iDestinationPath = std::string());
 
        /// \brief    Copy one source calibration directory to destination path.
        ///
        /// \param[in]  iSource          Source directory name.
        /// \param[in]  iDestination     Destination path.
        /// \return     bool             true if the operation succeeded.
        static bool CopyCalibrationDir(const boost::filesystem::path& iSource, const boost::filesystem::path& iDestination);

        /// \brief    Save a file with calibration meta data at the calibration folder. Input data should be provided to this function
        static ECompressionError SaveMetaData(const boost::filesystem::path& iCalibrationDir,
            const std::string& iSensorName,
            uint64_t iFlashTimestamp,
            uint32_t iCCDVersion,
            uint32_t iPCDVersion);

        /// \brief    Load the calibration meta data from a file that exists under the input calibration folder
        static ECompressionError LoadMetaData(const boost::filesystem::path& iCalibrationDir,
            std::string& iSensorName,
            uint64_t& oFlashTimestamp,
            uint32_t& oCCDVersion,
            uint32_t& oPCDVersion);

        /// \brief    Go over all files in original calibration folder, if DSR generated new ones - merge them into a new calibration folder.
        static ECalibrationTablesUtilitiesError MergeCalibration(const boost::filesystem::path& iOriginalCalibration,
            const boost::filesystem::path& iDsrOutDir,
            const boost::filesystem::path& iMergedCalibration,
            const std::string iSerialNumber);

        /// \brief    Take the generated DSR files, and all other files from original calibration and merge them into a new calibration folder.
        static ECalibrationTablesUtilitiesError MergeCalibrationForCCD(const boost::filesystem::path& iOriginalCalibration,
            const boost::filesystem::path& iDsrOutDir,
            const boost::filesystem::path& iMergedCalibration,
            const std::string iSerialNumber);

        static ECalibrationTablesUtilitiesError MergeSystemParametersFiles(const boost::filesystem::path& file_orig,
            const boost::filesystem::path& file_dsr,
            const boost::filesystem::path& file_merged);

        static ECalibrationTablesUtilitiesError MergeNu4kCalibrationParamsFile(const boost::filesystem::path& file_orig,
            const boost::filesystem::path& file_dsr,
            const boost::filesystem::path& file_merged);


        /// \brief    Change average temperature in temperature_meta_data.ini file
        static ECalibrationTablesUtilitiesError ChangeAverageTemperature(const std::string& iInifilename, int newTempValue);

        /// \brief    Creates a folder at the path given or empties it if it already exists.
        static ECalibrationTablesUtilitiesError CreateOrEmptyDir(const boost::filesystem::path& iDirPath);

        /// \brief    Checks whether the original calibration dirand the generated calibration dir, both have the same files.
        static ECalibrationTablesUtilitiesError ValidateMergedCalibration(const boost::filesystem::path& iOriginalCalibration, const boost::filesystem::path& iMergedCalibration);

        /// \brief    gets all the contents of a certain dir
        static std::vector<std::string> GetFolderContents(const std::string& iFolder);

    private:

        /// \brief  Compression/decompression application name
        static const std::string COMPRESSION_APP_NAME;

        /// \brief    brief Builds the command that decompresses the zipped file 
        /// \param[in,out] exeFile    Unzip execution command.
        /// \param[in,out] compressedFileName    Zip file name.
        /// \param[in,out] decompressFolder    Target folder.
        /// \param[in,out] iCompressionFormat    Compression format ("7z" or "zip").
        /// \return void    The command that is created by this function.
        static std::string BuildDecompressCommand(boost::filesystem::path& iExeFile, boost::filesystem::path& iCompressedFileName, boost::filesystem::path& iDecompressFolder, const std::string& iCompressionFormat);

        // Helpers funcitons to read from the calibration meta data file
        static ECompressionError ReadNextLine(std::ifstream& iFile, const std::string& iKey, std::string& oValue);
        static ECompressionError ReadNextLine(std::ifstream& iFile, const std::string& iKey, uint64_t& oValue);
    };
}

#ifdef _MSC_VER
#pragma warning(pop)
#endif

#endif // __CALIBRATION_TABLES_H__