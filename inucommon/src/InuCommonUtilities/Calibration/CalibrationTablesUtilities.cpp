#include "OSUtilities.h"
#include "CalibrationTablesUtilities.h"
#include "CalibrationDataImp.h"
#include "YamlUtilities.h"

#ifdef __ANDROID__
#include <archive.h>
#include <archive_entry.h>
#endif
#include <boost/filesystem.hpp>
#include <boost/tokenizer.hpp>
#include <boost/property_tree/ptree_fwd.hpp>
#include <boost/property_tree/ini_parser.hpp>
#include <boost/algorithm/string/trim.hpp>
#include <yaml-cpp/yaml.h>

#include <fstream>
#include <iostream>

using namespace InuCommon;
using namespace std;

const string CCalibrationTablesUtilities::COMPRESSED_FILE_NAME("Camera.7z");
const string CCalibrationTablesUtilities::SW_REVISION_STR("SWRevision");
const string CCalibrationTablesUtilities::META_DATA_FILENAME("MetaData.txt");



#ifdef _MSC_VER
const string CCalibrationTablesUtilities::COMPRESSION_APP_NAME("7z.exe");
#else
// Ubuntu / RPI / ANDDROID
const string CCalibrationTablesUtilities::COMPRESSION_APP_NAME("7za");
#endif

#ifdef __ANDROID__
//#define _DEBUG 1
#ifdef _DEBUG 
#include <android/log.h>
#endif

namespace fs = std::filesystem;

static void addFileToArchive(struct archive* a, const fs::path& filePath, const std::string& entryName) {
    struct archive_entry* entry = archive_entry_new();
    archive_entry_set_pathname(entry, entryName.c_str());
    archive_entry_set_filetype(entry, AE_IFREG); // Regular file type

#ifdef _DEBUG
    __android_log_print(ANDROID_LOG_ERROR, "InuDev", "File: %s" , entryName.c_str());   
#endif

    // Set file size
    archive_entry_set_size(entry, static_cast<int64_t>(fs::file_size(filePath)));

    // Write file entry to archive
    archive_write_header(a, entry);
    
    // Open and write file data to archive
    FILE* file = fopen(filePath.string().c_str(), "rb");
    if (!file) {
        archive_entry_free(entry);
        throw std::runtime_error("Failed to open file: " + filePath.string());
    }

    char buf[1024];
    size_t bytesRead;
    while ((bytesRead = fread(buf, 1, sizeof(buf), file)) > 0) {
        archive_write_data(a, buf, bytesRead);
    }

    fclose(file);
    archive_entry_free(entry);
}

static void addDirectoryToArchive(struct archive* a, const const fs::path& directoryPath, const std::string& entryName) {
    struct archive_entry* entry = archive_entry_new();
    archive_entry_set_pathname(entry, entryName.c_str());
    archive_entry_set_filetype(entry, AE_IFDIR); // Directory type

#ifdef _DEBUG
        _android_log_print(ANDROID_LOG_ERROR, "InuDev", "Folder: %s" , entryName.c_str());           
#endif        
 
    // Write directory entry to archive
    archive_write_header(a, entry);
    archive_entry_free(entry);

    // Recursively add contents of the directory to the archive
    for (const auto& entry : fs::directory_iterator(directoryPath)) {
        if (entry.is_regular_file()) {
            addFileToArchive(a, entry.path(), (entryName / entry.path().filename()).string());
        } else if (entry.is_directory()) {
            addDirectoryToArchive(a, entry.path(), (entryName / entry.path().filename()).string());
        }
    }
}

static void compressFolder(const std::string& folderPath, const std::string& outputPath)
{
    struct archive* a;
    struct archive_entry* entry;
    int flags;

    // Create a new archive
    a = archive_write_new();

    //archive_write_add_filter_by_name(a, "compress");
    archive_write_set_format_zip(a);

    // Set the output file path
    auto err = archive_write_open_filename(a, outputPath.c_str());
    if (err != ARCHIVE_OK) {
        auto errStr = archive_error_string(a);
        throw std::runtime_error("Failed to open archive for writing, error code: " + std::to_string(err) + " , error string: " + errStr);
    }

    // Add the entire folder and its contents to the archive
    addDirectoryToArchive(a, folderPath, fs::path(folderPath).filename().string());

    archive_write_close(a);
    archive_write_free(a);
}

static int copy_data(struct archive *ar, struct archive *aw)
{
  int r;
  const void *buff;
  size_t size;
  la_int64_t offset;

  for (;;) {
    r = archive_read_data_block(ar, &buff, &size, &offset);
    if (r == ARCHIVE_EOF)
      return (ARCHIVE_OK);
    if (r < ARCHIVE_OK)
      return (r);
    r = archive_write_data_block(aw, buff, size, offset);
    if (r < ARCHIVE_OK) {
      return (r);
    }
  }
}


static bool extract(const string& filename, const string& destination)
{
  struct archive *a;
  struct archive *ext;
  struct archive_entry *entry;
  int flags;
  int r;

  /* Select which attributes we want to restore. */
  flags = ARCHIVE_EXTRACT_TIME;
  flags |= ARCHIVE_EXTRACT_PERM;
  flags |= ARCHIVE_EXTRACT_ACL;
  flags |= ARCHIVE_EXTRACT_FFLAGS;

  a = archive_read_new();
  archive_read_support_format_all(a);
  archive_read_support_compression_all(a);
  ext = archive_write_disk_new();
  archive_write_disk_set_options(ext, flags);
  archive_write_disk_set_standard_lookup(ext);
  if ((r = archive_read_open_filename(a, filename.c_str(), 10240)))
	  return false;

  for (;;)
  {
    r = archive_read_next_header(a, &entry);
    if (r == ARCHIVE_EOF)
      break;
    /*
    if (r < ARCHIVE_OK)
      fprintf(stderr, "%s\n", archive_error_string(a));
      */
    if (r < ARCHIVE_WARN)
    	return false;

    //save to path
    const char* currentFile = archive_entry_pathname(entry);
    const std::string fullOutputPath = destination + currentFile;
    archive_entry_set_pathname(entry, fullOutputPath.c_str());
    r = archive_write_header(ext, entry);
    /*
    if (r < ARCHIVE_OK)
      fprintf(stderr, "%s\n", archive_error_string(ext));
    */
    if (archive_entry_size(entry) > 0)
    {
      r = copy_data(a, ext);
      if (r < ARCHIVE_WARN)
    	  return false;
    }

    r = archive_write_finish_entry(ext);
    if (r < ARCHIVE_WARN)
    	return false;
  }
  archive_read_close(a);
  archive_read_free(a);
  archive_write_close(ext);
  archive_write_free(ext);
  return true;
}
#endif

CCalibrationTablesUtilities::ECompressionError CCalibrationTablesUtilities::Compress(
    const std::string& iCalibrationData, 
    std::vector<unsigned char>& oBuffer, 
    std::string& oCompressedFileName)
{
    CCalibrationTablesUtilities::ECompressionError result = eOK;

    std::string tmp = InuCommon::COsUtilities::getenv(InuCommon::COsUtilities::INUITIVE_PATH);
    boost::filesystem::path  exeFile(boost::filesystem::current_path() / COMPRESSION_APP_NAME.c_str());
    if (!tmp.empty())
    {
        exeFile = boost::filesystem::path(tmp.c_str()) / "bin" / COMPRESSION_APP_NAME.c_str();
    }

    boost::system::error_code boostErr;

    uintmax_t fileSize = 0;
    boost::filesystem::path cameraDir;
    boost::filesystem::path  compressedFileName(COsUtilities::GetTempFolder());

    if (iCalibrationData.size() > 0 )
    {
        cameraDir = iCalibrationData;
    }

    if (COsUtilities::FileExists(cameraDir.string()))
    {

        // Copy input directory to temporary destination
        boost::filesystem::path  tmpDir(COsUtilities::GetTempFolder());
        if(!COsUtilities::FileExists(tmpDir.string()))
        {
            // Create Data folder if it doesn't exist
            boost::filesystem::create_directory(COsUtilities::ConvertEncoding(tmpDir.string()), boostErr);
            if (boostErr != boost::system::errc::success)
            {
                return eTempFolderCreating;
            }
        }

        tmpDir /= cameraDir.leaf();
        if(COsUtilities::FileExists(tmpDir.string()))
        {
            boost::filesystem::remove_all(COsUtilities::ConvertEncoding(tmpDir.string()), boostErr);
            if (boostErr != boost::system::errc::success)
            {
                return eTempFolderCleaning;
            }
        }

        // Copy only relevant files
        if (CopyCalibrationDir(cameraDir, tmpDir) == false)
        {
            return eCopyFolder;
        }

        // Compress
        compressedFileName /= COMPRESSED_FILE_NAME.c_str();
        if (COsUtilities::FileExists(compressedFileName.string()))
        {
            boost::filesystem::remove(COsUtilities::ConvertEncoding(compressedFileName.string()), boostErr);
        }

        // Add or overwrite the metadata file:


#ifdef __ANDROID__
        try
        {
            compressFolder(tmpDir.string(), compressedFileName.string());
        }
        catch (const std::exception& e) {
#ifdef _DEBUG         
            __android_log_print(ANDROID_LOG_ERROR, "InuDev", "Failed to compress folder %s to file %s , error: %s",
                 tmpDir.string().c_str(), compressedFileName.string().c_str(), e.what());
#endif            
            return eCompressionError;
        }
        catch(...) {
#ifdef _DEBUG               
            __android_log_print(ANDROID_LOG_ERROR, "InuDev", "Failed to compress folder with uknown exception");
#endif            
            return eCompressionError;
        }
#elif defined(__APPLE__) && !defined(__arm__)
        return eCompressionError;
#else
#ifdef _MSC_VER
        string command("\"\"" + exeFile.string());
        command += "\" a -tzip \"";
        command += compressedFileName.string();
        command += "\" \"";
        command += tmpDir.string();
        command += "\" -y\"";
        command += "> nul";  // avoid prints to stdout on windows
#else
        std::string command = "\"" + exeFile.string() + "\" a -tzip \"" + compressedFileName.string() + "\" \"" + tmpDir.string() + "\" -y";
#endif
        
        int errCode = system(command.c_str());
        if (errCode)
        {
            return eCompressionError;
        }
#endif
        // Prepare buffer for flash
        fileSize=boost::filesystem::file_size(COsUtilities::ConvertEncoding(compressedFileName.string()));


    }
    else
    {
        result = eMissingCameraFiles;        
    }

    if (fileSize > 0)
    {
        // concatenate file contents 
        ifstream  fileObj(COsUtilities::ConvertEncoding(compressedFileName.string()), ios::binary);
        if (fileObj.bad())
        {
            result = eCompressedFileOpenning;
        }
        else
        {
            oCompressedFileName = compressedFileName.string();
            oBuffer.resize((unsigned int)fileSize);
            fileObj.read(reinterpret_cast<char*>(&(oBuffer[0])), fileSize);
            if (fileObj.fail())
            {
                result = eCompressedFileReading;
            }
        }
    }

    return result;
}

bool CCalibrationTablesUtilities::CopyCalibrationDir(const boost::filesystem::path& iSource, const boost::filesystem::path& iDestination)
{
    namespace fs = boost::filesystem;
    try
    {
        // Don't copy intermediate folder
        if ( (iSource.leaf() == "Intermediate_data") || (iSource.leaf() == "Debug") || (iSource.leaf() == "Distortion_rectification") || (iSource.leaf() == "Intensity_balance"))
        {
            return true;
        }

        // Check whether the function call is valid
        if(!COsUtilities::FileExists(iSource.string()) || COsUtilities::FileExists(iDestination.string()))
        {
            return false;
        }

        // Create the destination directory
        if(!fs::create_directory(COsUtilities::ConvertEncoding(iDestination.string())))
        {
            return false;
        }
    }
    catch(fs::filesystem_error const &)
    {
        return false;
    }

    // Iterate through the source directory
    for(fs::directory_iterator file(iSource);  file != fs::directory_iterator(); ++file)
    {
        try
        {
            fs::path current(file->path());
            if(fs::is_directory(COsUtilities::ConvertEncoding(current.string())))
            {
                // Found directory: Recursion
                if(!CopyCalibrationDir( current, iDestination / current.filename()))
                {
                    return false;
                }
            }
            else
            {
                // Found file: Copy
                fs::copy_file(COsUtilities::ConvertEncoding(current.string()), COsUtilities::ConvertEncoding((iDestination / current.filename()).string()) );
            }
        }
        catch(fs::filesystem_error&)
        {
            return false;
        }
    }
    return true;
}

// Decompress camera calibration data (which is read from flash). 
CCalibrationTablesUtilities::ECompressionError CCalibrationTablesUtilities::Decompress(
    const char* iBuffer,
    uint32_t iBufferSize,
    const std::string& iSensorID,
    uint64_t iLastBurnTime,
    const std::string& iDestinationPath)
{
    std::string tmp;
    return Decompress(tmp, iBuffer, iBufferSize, iSensorID, iLastBurnTime, iDestinationPath);
}

// Decompress camera calibration data (which is read from flash). 
CCalibrationTablesUtilities::ECompressionError CCalibrationTablesUtilities::Decompress(
    std::string& oCalibrationDirName,
    const char* iBuffer,
    uint32_t iBufferSize,
    const std::string& iSensorID, 
    uint64_t iLastBurnTime,
    const std::string& iDestinationPath)
{
	if (iBufferSize == 0)
    {
        return eEmptyInputBuffer;
    }

    boost::system::error_code boostErr;

    std::string tmp = InuCommon::COsUtilities::getenv(InuCommon::COsUtilities::INUITIVE_PATH);
#ifdef __ANDROID__
    boost::filesystem::path  exeFile("/data/data/" + InuCommon::COsUtilities::GetExeFileName());
    exeFile /= COMPRESSION_APP_NAME.c_str();
#else
    //#ifdef _MSC_VER
    boost::filesystem::path  exeFile(boost::filesystem::current_path() / COMPRESSION_APP_NAME.c_str());

    if (!tmp.empty())
    {
        exeFile = boost::filesystem::path(tmp.c_str()) / "bin" / COMPRESSION_APP_NAME.c_str();
    }

    if (COsUtilities::FileExists(exeFile.string()) == false)
    {
        std::cerr << "ERROR: Decompress missing app " << std::endl;
        return eMissingCompressionApp;
    }

#endif

    // Save buffer to temporary file
    boost::filesystem::path  compressedFileName(COsUtilities::GetTempFolder());

    if (COsUtilities::FileExists(compressedFileName.string()) == false)
    {
        boost::filesystem::create_directory(COsUtilities::ConvertEncoding(compressedFileName.string()), boostErr);
        if (boostErr != boost::system::errc::success)
        {
            std::cerr << "ERROR: Decompress failed to create directory " << compressedFileName << ". " << boostErr.message() << std::endl;
            return eTempFolderCreating;
        }
    }

    compressedFileName /= COMPRESSED_FILE_NAME.c_str();
    if (COsUtilities::FileExists(compressedFileName.string()))
    {
        boost::filesystem::remove(COsUtilities::ConvertEncoding(compressedFileName.string()), boostErr);
        if (boostErr != boost::system::errc::success)
        {
            std::cerr << "ERROR: Decompress failed to erase " << compressedFileName << ". " << boostErr.message() << std::endl;
            return eCompressedFileEarasing;
        }
    }

    std::ofstream tmpOutputFile(COsUtilities::ConvertEncoding(compressedFileName.string()), ios::binary);
    if (tmpOutputFile.bad())
    {
        std::cerr << "ERROR: Decompress failed to create " << compressedFileName << std::endl;
        return eCompressedFileCreating;
    }

    tmpOutputFile.write(reinterpret_cast<const char*>(&(iBuffer[0])), iBufferSize);

    if (tmpOutputFile.fail())
    {
        printf("Failed here 3 %d %s\n", (int)iBufferSize, compressedFileName.string().c_str());
        std::cerr << "ERROR: Decompress failed to write " << compressedFileName << ". size:" << iBufferSize << std::endl;
        return eCompressedFileWriting;
    }
    tmpOutputFile.close();

    // Decompressed folder
    boost::filesystem::path  decompressFolder(COsUtilities::GetTempFolder());
    decompressFolder /= "Decompress";
    decompressFolder /= string(1, COsUtilities::PATH_SEPARATOR).c_str();
    if (COsUtilities::FileExists(decompressFolder.string()) == true)
    {
        boost::filesystem::remove_all(COsUtilities::ConvertEncoding(decompressFolder.string()), boostErr);
        if (boostErr != boost::system::errc::success)
        {
            std::cerr << "ERROR: Decompress directory cleaning failed " << decompressFolder << "." << boostErr.message() << std::endl;
            return eTempFolderCleaning;
        }
    }

    boost::filesystem::create_directory(COsUtilities::ConvertEncoding(decompressFolder.string()), boostErr);
    if (boostErr != boost::system::errc::success)
    {
        std::cerr << "ERROR: Decpompress directory creation failed. " << decompressFolder << "." << boostErr.message() << std::endl;
        return eTempFolderCreating;
    }
    // Decompress
#ifdef __ANDROID__
    if(!extract(COsUtilities::ConvertEncoding(compressedFileName.string()).c_str(),COsUtilities::ConvertEncoding(decompressFolder.string()).c_str()))
    {
   	    return eCompressionError;
    }
#elif defined(__APPLE__) && !defined(__arm__)
        return eCompressionError;
#else
    string command = BuildDecompressCommand(exeFile, compressedFileName, decompressFolder, "zip");

#ifdef _MSC_VER
    command += "> nul";  // avoid prints to stdout on windows
#endif

    int errCode = system(command.c_str());
    if (errCode)
    {
        // Backward compatibility, 7z compression  
        command = BuildDecompressCommand(exeFile, compressedFileName, decompressFolder, "7z");
        int errCode = system(command.c_str());
        if (errCode)
        {
            std::cerr << "ERROR: Decompress command failed " << command.c_str() << std::endl;
            return eCompressionError;
        }
    }
#endif

#if  defined(__arm__) || defined(__aarch64__) && !defined(__APPLE__)
#ifndef  __ANDROID__
    // Should execute on ARM but not on ANDROID
    string chmodCommand("chmod 777 " + decompressFolder.string() + " -R");
    errCode = system(chmodCommand.c_str());
    if (errCode)
    {
        std::cerr << "ERROR: Decompress command failed " << chmodCommand << std::endl;
        return eChmodError;
    }
#endif
#endif
    

    // At first, find the last modified folder
    boost::filesystem::path addedFolder;
    vector<boost::filesystem::directory_entry> subDir;
    copy(boost::filesystem::directory_iterator(COsUtilities::ConvertEncoding(decompressFolder.string())), boost::filesystem::directory_iterator(), back_inserter(subDir));
    //All names from here are UTF16 (If used from iterators)
    for (const boost::filesystem::directory_entry& iter : subDir)
    {
        if (boost::filesystem::is_directory(iter))
        {
            addedFolder = iter;
            break;
        }
    }
    if (addedFolder.empty())
    {
        return eMissingCameraFiles;
    }
    // Create Sensor folder
    boost::filesystem::path dir(iDestinationPath);
    if (iDestinationPath.empty())
    {
        dir = boost::filesystem::path(COsUtilities::GetCommonConfigPath()) / "InuSensors" / "";
    } 

    if (COsUtilities::FileExists(dir.string()) == false)
    {
        boost::filesystem::create_directory(COsUtilities::ConvertEncoding(dir.string()), boostErr);
        if (boostErr != boost::system::errc::success)
        {
            std::cerr << "ERROR: Decpompress sensor directory creation failed. " << dir << "." << boostErr.message() << std::endl;
            return eSensorsFolderCreating;
        }
    }

    // Add a prefix of sensorID
    string dirName = addedFolder.leaf().string();
    if (iSensorID.size() > dirName.size() || iSensorID != dirName.substr(0, iSensorID.size()))
    {
        boost::filesystem::path newPath(addedFolder.parent_path());
        newPath /= iSensorID.c_str();
        newPath += "_";
        newPath += dirName;
        boost::filesystem::rename(COsUtilities::ConvertEncoding(addedFolder.string()), COsUtilities::ConvertEncoding(newPath.string()), boostErr);
        if (boostErr == boost::system::errc::success)
        {
            addedFolder = newPath;
        }
    }

    dir /= addedFolder.leaf();

    // Delete older folder (if exists)
    if (COsUtilities::FileExists(dir.string()))
    {
        boost::filesystem::remove_all(COsUtilities::ConvertEncoding(dir.string()), boostErr);
        if (boostErr != boost::system::errc::success)
        {
            std::cerr << "ERROR: Decompress copy directory cleaning failed. " << dir << ". " << boostErr.message() << std::endl;
            return eCopyFolder;
        }
    }

    // Copy the directory to its final location
    if (CopyCalibrationDir(addedFolder, dir) == false)
    {
        std::cerr << "ERROR: Decompress copy failed. " << addedFolder << " " << dir << std::endl;
        return eCopyFolder;
    }

    oCalibrationDirName = dir.string();

    ECompressionError err = eOK;
    uint32_t ccd(1), pcd(1);
    uint64_t flashTS(0);
    std::string sensorName;
    err = LoadMetaData(dir, sensorName, flashTS, ccd, pcd);
    if (err == eOK)
    {
        if (sensorName.empty() && iSensorID.empty())
        {
            std::cerr << "ERROR: Decompress no sensor ID, cannot save metadata file." << std::endl;
            return eMetaDataFileSensorIdMatch;
        }

        if (sensorName.empty())        {
            // If sensor name is empty, use the sensor ID
            sensorName = iSensorID;
        }

        if ( (sensorName != iSensorID) && (!iSensorID.empty()) )
        {
            std::cerr << "ERROR: Decompress sensor mismatch between sensor name from Metadata file: " << sensorName 
                      << "' and the input sensor ID: " << iSensorID << "'\n";
            return eMetaDataFileSensorIdMatch;
        }
        
        // File exists overright the flash timestamp
        err = SaveMetaData(dir, sensorName, iLastBurnTime, ccd, pcd);
    }
    else
    {
        // Metadata file doesn't exists, generate it
        err = SaveMetaData(dir, iSensorID, iLastBurnTime, ccd, pcd);
    }

#ifdef __linux__ 
    // Fixing an issue with -ENET devices where EXT4 filesystem is used on embedded board with async mounting
    // Make sure calibartion files are saved to disk before next power down
    // See RND-
    system("sync");
#endif


    return err;
}

string CCalibrationTablesUtilities::BuildDecompressCommand(boost::filesystem::path& iExeFile, boost::filesystem::path& iCompressedFileName, boost::filesystem::path& iDecompressFolder, const std::string& iCompressionFormat)
{
#ifdef _MSC_VER
    string command("\"\"" + iExeFile.string());
    command += "\" x -t";
    command += iCompressionFormat;
    command += " \"";
    command += iCompressedFileName.string();
    command += "\" ";
    command += "-o\"";
    command += iDecompressFolder.string();
    command += "\" -y\"";
#else
    string command(iExeFile.string());
    command += " x -t";
    command += iCompressionFormat;
    command += " ";
    command += iCompressedFileName.string();
    command += " -o";
    command += iDecompressFolder.string();
    command += " -y";
#endif

    return command;
}

CCalibrationTablesUtilities::ECompressionError CCalibrationTablesUtilities::SaveMetaData(
    const boost::filesystem::path& iCalibrationDir,
    const std::string& iSensorName, uint64_t iFlashTimestamp, uint32_t iCCDVersion, uint32_t iPCDVersion)
{
    boost::system::error_code boostErr;

    boost::filesystem::path fileName(iCalibrationDir);

    if (!boost::filesystem::exists(fileName, boostErr) || (boostErr.value() != boost::system::errc::success))
    {
        return eMetaDataFileCreationFolder;
    }

    fileName /= CCalibrationTablesUtilities::META_DATA_FILENAME;
    if (boost::filesystem::exists(fileName, boostErr) && (boostErr.value() == boost::system::errc::success))
    {
        if (!boost::filesystem::remove(fileName, boostErr) || (boostErr.value() != boost::system::errc::success))
        {
            return eMetaDataFileCreationFile;
        }
    }

    ofstream fileObj(fileName.string());
    if (fileObj.bad())
    {
        return eMetaDataFileCreationFile;
    }
    fileObj << "SensorID=" << iSensorName << std::endl;
    fileObj << SW_REVISION_STR << "=" << iFlashTimestamp << std::endl;
    fileObj << "CCDVersion=" << iCCDVersion << std::endl;
    fileObj << "PCDVersion=" << iPCDVersion << std::endl;
    if (fileObj.bad())
    {
        return eMetaDataFileCreationData;
    }

    return eOK;
}


// not a member function in order to eliminate code pollution 
CCalibrationTablesUtilities::ECompressionError CCalibrationTablesUtilities::ReadNextLine(std::ifstream& iFile, const std::string& iKey, std::string& oValue)
{
    std::string line;
    if (!std::getline(iFile, line) || line.empty())
    {
        return eMetaDataFileError;
    }

    boost::algorithm::trim_right(line);

    boost::tokenizer<boost::char_separator<char>> tokens(line, boost::char_separator<char>("="));
    if (iFile.bad())
    {
        return eMetaDataFileError;
    }
    auto iter = tokens.begin();

    if (iter == tokens.end() || *iter++ != iKey)
    {
        return eMetaDataFileUndexpectedValue;
    }
    if (iter == tokens.end())
    {
        oValue.clear();
    }
    else
    {
        oValue = *iter;
    }

    return eOK;
}

CCalibrationTablesUtilities::ECompressionError CCalibrationTablesUtilities::ReadNextLine(std::ifstream& iFile, const std::string& iKey, uint64_t& oValue)
{
    std::string tmp;
    auto error = ReadNextLine(iFile, iKey, tmp);
    if (error != CCalibrationTablesUtilities::eOK)
    {
        return error;
    }

    try
    {
        oValue = std::stoull(tmp);
    }
    catch (...) {
        return eMetaDataFileUndexpectedValue;
    }

    return eOK;
}

CCalibrationTablesUtilities::ECompressionError CCalibrationTablesUtilities::LoadMetaData(const boost::filesystem::path& iCalibrationDir,
    std::string& ioSensorName,
    uint64_t& oFlashTimestamp,
    uint32_t& oCCDVersion,
    uint32_t& oPCDVersion)
{
    boost::filesystem::path fileName(iCalibrationDir);
    fileName /= META_DATA_FILENAME;

    boost::system::error_code boostErr;
    if (boost::filesystem::exists(fileName, boostErr) && (boostErr.value() == boost::system::errc::success))
    {
        // New version with metadata file
        ifstream  fileObj(COsUtilities::ConvertEncoding(fileName.string()));
        if (fileObj.good())
        {
            string value;
            auto error = ReadNextLine(fileObj, "SensorID", value);
            if (error != eOK)
            {
                return error;
            }
            if (ioSensorName.empty())
            {
                ioSensorName = value;
            }
            else if (value != ioSensorName)
            {
#ifdef __ANDROID__
#ifdef _DEBUG
        _android_log_print(ANDROID_LOG_ERROR, "InuDev", "Sensor name mismatch, file: %s , input %s" , value.c_str(), ioSensorName.c_str());           
#endif
#endif                     
                return eMetaDataFileSensorIdMatch;
            }

            error = ReadNextLine(fileObj, SW_REVISION_STR, oFlashTimestamp);
            if (error != eOK)
            {
                return error;
            }

            uint64_t tmp;
            error = ReadNextLine(fileObj, "CCDVersion", tmp);
            if (error != eOK)
            {
                return error;
            }
            oCCDVersion = uint32_t(tmp);

            error = ReadNextLine(fileObj, "PCDVersion", tmp);
            if (error != eOK)
            {
                return error;
            }
            oPCDVersion = uint32_t(tmp);
        }
    }

    else
    {
        // check if it is old format
        oFlashTimestamp = 0;
        vector<boost::filesystem::directory_entry> subDir;
        copy(boost::filesystem::directory_iterator(COsUtilities::ConvertEncoding(iCalibrationDir.string())), boost::filesystem::directory_iterator(), back_inserter(subDir));
        //All names from here are UTF16 (If used from iterators)
        for (const boost::filesystem::directory_entry& iter : subDir)
        {
            if (boost::filesystem::is_regular_file(iter))
            {
                ifstream infoFile(iter.path().string());
                if (infoFile.good())
                {
                    string tmp1, tmp2;
                    infoFile >> tmp1 >> tmp2 >> oFlashTimestamp;
                    if (infoFile.bad() || (tmp1 != InuCommon::CCalibrationTablesUtilities::SW_REVISION_STR))
                    {
                        oFlashTimestamp = 0;
                    }
                }
            }
        }
        oCCDVersion = oPCDVersion = 1;
    }

    return eOK;
}


CCalibrationTablesUtilities::ECalibrationTablesUtilitiesError CCalibrationTablesUtilities::MergeCalibration(const boost::filesystem::path& iOriginalCalibration,
    const boost::filesystem::path& iDsrOutDir,
    const boost::filesystem::path& iMergedCalibration,
    const std::string iSerialNumber)
{
    for (const boost::filesystem::directory_entry& dir_entry : boost::filesystem::recursive_directory_iterator(iOriginalCalibration))
    {
        if (boost::filesystem::is_regular_file(dir_entry.path()))
        {
            /////////////////////////////////////////
            // // get file names
            /////////////////////////////////////////
            auto relative = boost::filesystem::relative(dir_entry.path(), iOriginalCalibration);
            auto file_orig = dir_entry.path();
            auto file_merged = boost::filesystem::path(iMergedCalibration) / relative;
            auto file_dsr = boost::filesystem::path(iDsrOutDir) / relative;

            ///////////////////////////////////////// 

            if (dir_entry.path().filename() == "SystemParameters.yml")
            {
                auto ec = CCalibrationTablesUtilities::MergeSystemParametersFiles(file_orig, file_dsr, file_merged);
                if (ec != CCalibrationTablesUtilities::eStatusOk)
                {
                    return eFailedHandleSystemParameters;
                }
            }
            ///////////////////////////////////////// 
            else if (dir_entry.path().filename() == "nu4k_calibration_params.ini")
            {
                auto ec = CCalibrationTablesUtilities::MergeNu4kCalibrationParamsFile(file_orig, file_dsr, file_merged);
                if (ec != CCalibrationTablesUtilities::eStatusOk)
                {
                    return eFailedHandlenu4kCalibrationParams;
                }
            }

            else if (dir_entry.path().filename() == "temperature_meta_data.ini" ||
                dir_entry.path().extension() == ".bin" || (dir_entry.path().filename().string() == "dsr.yml"))
            {

                // copy .bin files
                boost::system::error_code ec;
                boost::filesystem::create_directories(file_merged.parent_path(), ec);
                auto file_copy = boost::filesystem::exists(file_dsr, ec) ? file_dsr : file_orig;
                boost::filesystem::copy_file(file_copy, file_merged, ec);
                if (ec != boost::system::errc::success)
                {
                    return eFailedSetTemperatue;
                }

                /*
                if (dir_entry.path().filename() == "temperature_meta_data.ini")
                {
                    auto ec = ChangeAverageTemperature(file_merged.string(), calibrationTemperature);
                    if (ec != eOK)
                    {
                        return eFailedSetTemperatue;
                    }
                }
                */
            }
            else if (dir_entry.path().filename().string() == iSerialNumber)
            {
                boost::system::error_code ec;
                boost::filesystem::create_directories(file_merged.parent_path(), ec);
                boost::filesystem::copy_file(file_orig, file_merged, ec);
                if (ec != boost::system::errc::success)
                {
                    return eFailedCopyUnknownFile;
                }
            }
            else
            {
                boost::system::error_code ec;
                boost::filesystem::create_directories(file_merged.parent_path(), ec);
                boost::filesystem::copy_file(file_orig, file_merged, ec);
                if (ec != boost::system::errc::success)
                {
                    return eFailedCopyUnknownFile;
                }
            }
        }
        else
        {
            auto relative = boost::filesystem::relative(dir_entry.path(), iOriginalCalibration);
            auto file_orig = dir_entry.path();
            auto file_merged = boost::filesystem::path(iMergedCalibration) / relative;
            if (dir_entry.path().filename().string() == "HW")
            {
                boost::system::error_code ec;
                boost::filesystem::create_directories(file_merged, ec);
                if (ec != boost::system::errc::success)
                {
                    return eFailedCreateEmptyFolderHW;
                }
            }
        }
    }

    return eStatusOk;
}

CCalibrationTablesUtilities::ECalibrationTablesUtilitiesError CCalibrationTablesUtilities::MergeCalibrationForCCD(const boost::filesystem::path& iOriginalCalibration,
    const boost::filesystem::path& iDsrOutDir,
    const boost::filesystem::path& iMergedCalibration,
    const std::string iSerialNumber)
{
    auto error = MergeCalibration(iOriginalCalibration, iDsrOutDir, iMergedCalibration, iSerialNumber);
    if (error != eStatusOk)
    {
        return eFailedToMergeCalibration;
    }

    //Go over DSR created files as well
    for (const boost::filesystem::directory_entry& dir_entry : boost::filesystem::recursive_directory_iterator(iDsrOutDir))
    {
        if (boost::filesystem::is_regular_file(dir_entry.path()))
        {
            /////////////////////////////////////////
            // // get file names
            /////////////////////////////////////////
            auto relative = boost::filesystem::relative(dir_entry.path(), iDsrOutDir);
            auto file_dsr = dir_entry.path();
            auto file_merged = boost::filesystem::path(iMergedCalibration) / relative;

            if (dir_entry.path().extension() == ".bin")
            {

                // copy .bin files
                boost::system::error_code ec;
                boost::filesystem::create_directories(file_merged.parent_path(), ec);
                boost::filesystem::copy_file(file_dsr, file_merged, boost::filesystem::copy_option::overwrite_if_exists, ec);
                if (ec != boost::system::errc::success)
                {
                    return eFailedSetTemperatue;
                }

            }
        }
    }

    return eStatusOk;
}

    CCalibrationTablesUtilities::ECalibrationTablesUtilitiesError CCalibrationTablesUtilities::MergeSystemParametersFiles(const boost::filesystem::path& file_orig,
        const boost::filesystem::path& file_dsr,
        const boost::filesystem::path& file_merged)
    {
        YAML::Node node_target = YAML::LoadFile(file_orig.string());
        YAML::Node node_source = YAML::LoadFile(file_dsr.string());
        CYamlUtilities::Merge(node_target, node_source);

        // now save to file_merged
        boost::system::error_code ec;
        boost::filesystem::create_directories(file_merged.parent_path(), ec);
        if (ec != boost::system::errc::success)
        {
            return eFailedToCreateFolder;
        }
        std::ofstream out(file_merged.string());
        if (out.good()) {
            out << node_target;
            out.close();
        }
        else
        {
            return eSavingToFileFailed;
        }
        return eStatusOk;
    }

    CCalibrationTablesUtilities::ECalibrationTablesUtilitiesError CCalibrationTablesUtilities::MergeNu4kCalibrationParamsFile(const boost::filesystem::path& file_orig,
        const boost::filesystem::path& file_dsr,
        const boost::filesystem::path& file_merged)
    {
        using boost::property_tree::ptree;
        using boost::property_tree::ini_parser::read_ini;
        using boost::property_tree::ini_parser::write_ini;

        ptree inputPt;
        ptree outputPt;

        try
        {
            read_ini(file_orig.string(), inputPt);
            read_ini(file_dsr.string(), outputPt);

            // Merge the .ini files
            for (auto section_it = inputPt.begin(); section_it != inputPt.end(); ++section_it)
            {
                for (auto elem_it = section_it->second.begin(); elem_it != section_it->second.end(); ++elem_it)
                {
                    std::stringstream ss;
                    ss << section_it->first << "." << elem_it->first;

                    auto key = ss.str();
                    auto val = elem_it->second.get_value<std::string>();

                    boost::optional<ptree&> e = outputPt.get_child_optional(key);
                    if (!e.is_initialized())
                    {
                        outputPt.put(key, val);
                    }
                }
            }

            boost::system::error_code ec;
            boost::filesystem::create_directories(file_merged.parent_path(), ec);
            if (ec != boost::system::errc::success)
            {
                return eFailedToCreateFolder;
            }
            boost::property_tree::ini_parser::write_ini(file_merged.string(), outputPt);
        }
        catch (const std::exception&)
        {
            return eFailedToUpdateFile;
        }
        return eStatusOk;
    }

CCalibrationTablesUtilities::ECalibrationTablesUtilitiesError InuCommon::CCalibrationTablesUtilities::ChangeAverageTemperature(const std::string& iInifilename, int newTempValue)
{
    boost::system::error_code ec;
    if (!boost::filesystem::exists(iInifilename) || (ec != boost::system::errc::success))
    {
        return eIniTempFileNotFound;
    }

    std::ifstream file(iInifilename);
    if (!file) {
        return eFailedOpenFile;
    }

    std::string line;
    std::string modifiedContent;
    bool temperatureFound = false;

    while (std::getline(file, line)) {
        if (line.find("Average Temperature (Actual)") != std::string::npos) {
            // Change the "Average Temperature (Actual)" value
            modifiedContent += "Average Temperature (Actual)=" + std::to_string(newTempValue) + "\n";
            temperatureFound = true;
        }
        else {
            modifiedContent += line + "\n";
        }
    }

    file.close();

    if (!temperatureFound) {
        return eMissingTemperatures;
    }

    std::ofstream outFile(iInifilename);
    if (!outFile) {
        return eFailedOpenFile;
    }

    outFile << modifiedContent;
    outFile.close();

    return eStatusOk;
}

CCalibrationTablesUtilities::ECalibrationTablesUtilitiesError InuCommon::CCalibrationTablesUtilities::CreateOrEmptyDir(const boost::filesystem::path& iDirPath)
{
    boost::system::error_code ec;
    boost::filesystem::remove_all(iDirPath, ec);
    if (ec.value() != boost::system::errc::success)
    {
        return eFailedToCleanDir;
    }

    if (!boost::filesystem::create_directory(iDirPath, ec) || (ec.value() != boost::system::errc::success))
    {
        return eFailedToCreateFolder;
    }

    return eStatusOk;
}


CCalibrationTablesUtilities::ECalibrationTablesUtilitiesError InuCommon::CCalibrationTablesUtilities::ValidateMergedCalibration(const boost::filesystem::path& iOriginalCalibration, const boost::filesystem::path& iMergedCalibration)
{

    if (!boost::filesystem::exists(iMergedCalibration) || !boost::filesystem::exists(iOriginalCalibration) ||
        !boost::filesystem::is_directory(iMergedCalibration) || !boost::filesystem::is_directory(iOriginalCalibration))
    {
        return eFolderDoesNotExist;
    }

    std::vector<std::string> mergeCalibrationContents = GetFolderContents(iMergedCalibration.string());
    std::vector<std::string> originalCalibrationContents = GetFolderContents(iOriginalCalibration.string());

    if (mergeCalibrationContents != originalCalibrationContents)
    {
        return eFailedMergeValidation;
    }

    return eStatusOk;
}

std::vector<std::string> InuCommon::CCalibrationTablesUtilities::GetFolderContents(const std::string& iFolder)
{

    if (!boost::filesystem::exists(iFolder) || !boost::filesystem::is_directory(iFolder))
    {
        return std::vector<std::string>();
    }
    std::vector<std::string> folderContents;
    for (const boost::filesystem::directory_entry& entry : boost::filesystem::recursive_directory_iterator(iFolder)) {
        boost::filesystem::path relativePath = boost::filesystem::relative(entry.path(), iFolder);
        folderContents.push_back(relativePath.string());
    }
    std::sort(folderContents.begin(), folderContents.end());
    return folderContents;
}
