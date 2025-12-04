
#ifndef __INUSENSOR__
#define __INUSENSOR__

#include "InuSensorDBDefs.h"

#include "PersistentData.h"
#include "CalibrationDataAll.h"
#include "InuModel.h"
#include <string>
#include <vector>
#include <climits>
#include <stdint.h>

#include "boost/filesystem/path.hpp"

#ifdef _MSC_VER
#pragma warning(disable:4251)
#endif

namespace InuCommon
{
    ////////////////////////////////////////////////////////////////////////
    /// \brief    CInuDevice data
    ///
    /// Role: Represents one InuSensor
    /// InuSensors is module/device produced by Inuitive and should be access by any Host SW component
    ///
    /// Responsibilities:
    ///      1. SensorID (unique)
    ///      2. Different calibrations data
    ////////////////////////////////////////////////////////////////////////
    class INUSENSORSDB_API CInuDevice
    {
        friend class CInuDeviceDB;
    public:

        static const int UNDEFIEND_CALIB_TEMPERATURE;
        static const unsigned int UNDEFIEND_REVISION;

        // Constructor and destructor
        CInuDevice(const std::string& iSensorID, const std::string& iSensorModel, InuCommon::CTiffFile::EHWType iHwType);

        virtual ~CInuDevice() { }

        /// \brief    Initialize the object and prepare it for working, must be call after construction
        EInuSensorsDBErrors Init();

        /// \brief    Load calibration data
        /// \param[in] iRequiredTemperatures    List of all temperatures that should have calibration data.
        ///                                     All missing calibration should be calculated by the load function
        /// \param[in] iDirectoryName    Enable to load calibration files from different directory.
        /// \param[in] iSaturationMin   Minimum Saturation value for interpolation/extrapolation
        /// \param[in] iSaturationMax   Maximum Saturation value for interpolation/extrapolation
        /// \param[in] iDirectoryName   Calibration directory name
        /// \param[in] iTemperatureCompenstation   Whether to invoke temperature compensation or not
        EInuSensorsDBErrors LoadCalibration(const std::vector<int>& iRequiredTemperatures,
            int iSaturationMin,
            int iSaturationMax,
            const std::string& iDirectoryName,
            bool iTemperatureCompenstation);

        /// \brief    Retrieve specific calibration data
        /// \param[out] oResult    Retrieved calibration data.
        /// \param[in] iResolution    Resolution must be provided.
        /// \return bool    nullptr if no calibration was found.
        std::shared_ptr<const CTemperatureDataSet>  GetTemperatureDataSet(
            int iTemprature = UNDEFIEND_CALIB_TEMPERATURE,
            unsigned int iRevision = UNDEFIEND_REVISION);

        /// \brief   is this calibration was done for different temperatures
        bool TemperatureCalibration() const;

        //// Getters and Setters
        ///
        const std::string& SensorID() const { return mSensorID; }

        const CInuModel& SensorModel() const 
        { 
            return mSensorModel;
        }

        const std::string& GetSensorModelName() const { return mSensorModelName; }

        InuCommon::CTiffFile::EHWType HwType() const { return mHwType; }

        const std::string& PartNumber() const { return mPartNumber; }
        void SetPartNumber(const std::string& iPartNumber) { mPartNumber = iPartNumber; }

        const std::string& SensorRevision() const { return mSensorRevision; }
        void SetSensorRevision(const std::string& iSensorRevision) { mSensorRevision = iSensorRevision; }

        unsigned int  GetBootID() const { return mBootId; }
        void SetBootID(unsigned int iInput) { mBootId = iInput; }

        uint32_t  GetFwVerId() const { return mFwVerId; }
        void SetFwVerId(uint32_t iInput) { mFwVerId = iInput; }

        unsigned int  GetRevisionID() const;
        void SetRevisionID(unsigned int iInput);

        const std::vector<int>& GetMasterSensorId() const { return mMasterSensorId; }
        void SetMasterSensorId(const std::vector<int>& iID) { mMasterSensorId = iID; }

        const std::vector<int>& GetSlaveSensorId() const { return mSlaveSensorId; }
        void SetSlaveSensorId(const std::vector<int>& iID) { mSlaveSensorId = iID; }

        const std::vector<int>& GetISPVersion() const { return mISPVersion; }
        void SetISPVersion(const std::vector<int>& iID) { mISPVersion = iID; }

        unsigned int  GetVersionID() const { return mVersionID; }
        void SetVersionID(unsigned int iInput) { mVersionID = iInput; }

        unsigned int GetUSBSpeed() const {return mUSBSpeed; }
        void SetUSBSpeed(unsigned int iInput) { mUSBSpeed = iInput; }

        uint32_t  GetCalibrationDataSize() const { return mCalibrationDataSize; }
        void SetCalibrationDataSize(uint32_t iInput) { mCalibrationDataSize = iInput; }

        uint32_t  GetCalibrationDataFormat() const { return mCalibrationDataFormat; }
        void SetCalibrationDataFormat(uint32_t iInput) { mCalibrationDataFormat = iInput; }

        const std::string& CalibrationVersion() const { return mCalibrationVersion; }

        uint64_t  GetBootfixTimestamp() const { return mBootfixTimestamp; }
        void SetBootfixTimestamp(uint64_t iInput) { mBootfixTimestamp = iInput; }

        const std::string& GetBootfixVersion() const { return mBootfixVersion; }
        void SetBootfixVersion(const std::string& iInput) { mBootfixVersion = iInput; }

        bool GetDualSensorsMaster() const { return mDualSensorsMaster; }
        void SetDualSensorsMaster(bool iIsMaster) { mDualSensorsMaster = iIsMaster; }

        uint32_t  GetAudioFreq() const { return mAudioFreq; }
        void SetAudioFreq(uint32_t iInput) { mAudioFreq = iInput; }

        uint32_t  GetCpuFreq() const { return mCpuFreq; }
        void SetCpuFreq(uint32_t iInput) { mCpuFreq = iInput; }

        uint32_t  GetDdrFreq() const { return mDdrFreq; }
        void SetDdrFreq(uint32_t iInput) { mDdrFreq = iInput; }

        uint32_t  GetDspFreq() const { return mDspFreq; }
        void SetDspFreq(uint32_t iInput) { mDspFreq = iInput; }

        uint32_t  GetSysFreq() const { return mSysFreq; }
        void SetSysFreq(uint32_t iInput) { mSysFreq = iInput; }

        uint32_t  GetUsb2Freq() const { return mUsb2Freq; }
        void SetUsb2Freq(uint32_t iInput) { mUsb2Freq = iInput; }

        uint32_t  GetUsb3Freq() const { return mUsb3Freq; }
        void SetUsb3Freq(uint32_t iInput) { mUsb3Freq = iInput; }

        uint8_t  GetAtTinyVersion() const { return mAtTinyVersion; }
        uint8_t  GetAtTinyChipId() const { return mAtTinyChipId; }
        void SetAtTinyInfo(uint8_t iVersion, uint8_t iChipId) { 
            mAtTinyVersion = iVersion;
            mAtTinyChipId = iChipId;
        }


        uint64_t  GetFlashTimestamp() const { return mFlashTimestamp; }
        uint32_t  GetCCDVersion() const { return mCCDVersion; }
        uint32_t  GetPCDVersion() const { return mPCDVersion; }


        /// \return bool    true if there is a matching folder with matching flash timestamp
        bool LocalPath(uint64_t iFlashTimeStamp);

        /// \brief    Returns local path of current sensor (if exists).
        /// \param[in] iSensorID    Sensor ID which is used to build directory name.
        /// \return std::string    Local path of current sensor's data or empty string if it doesn't exist
        static std::string LocalPath(const std::string& iSensorID);

        /// \brief    brief Check if LUTs exist for the input sensor. 
        /// \param[in] iSensorNumber    Sensor Number (as is defined in the calibration data)
        /// \return bool    True if LUTs exist
        bool LutExist(uint32_t iSensorNumber, CTiffFile::ESensorResolution iResolution = CTiffFile::eUnknownResolution) const;

        bool DepthRegistrationCalibrationExits(uint32_t isensorId, CTiffFile::ESensorResolution iResolution) const;


        /// <summary>
        ///  Uppdate the calibration data according to input Crop window
        /// </summary>
        /// <param name="iSensorId">To which sensor to apply the crop </param>
        /// <param name="iResolution">To which resolution to apply the scale </param>
        /// <param name="iTop">Top coordinate (Y) </param>
        /// <param name="iLeft">Left coordinate (X)</param>
        /// <param name="iSizeH">Height</param>
        /// <param name="iSizeW">Width</param>
        EInuSensorsDBErrors UpdateCrop(unsigned int iSensorId, CTiffFile::ESensorResolution iResolution,
            unsigned int iTop,
            unsigned int iLeft,
            unsigned int iSizeH,
            unsigned int iSizeW);

        /// <summary>
        ///  Uppdate the calibration data according to input Scale
        /// </summary>
        /// <param name="iSensorId">To which sensor to apply the scale </param>
        /// <param name="iResolution">To which resolution to apply the scale </param>
        /// <param name="iScaleX">Scale X - width </param>
        /// <param name="iScaleY">Scale Y - height</param>
        EInuSensorsDBErrors UpdateScale(unsigned int iSensorId, CTiffFile::ESensorResolution iResolution, unsigned int iNewSizeX, unsigned int iNewSizeY);


    private:

        /// \brief  Sensor general information

        int                     mVersionID;
        int                     mRevisionID;
        uint32_t                mFwVerId;
        int                     mUSBSpeed;
        std::vector<int>        mMasterSensorId;
        std::vector<int>        mSlaveSensorId;
        std::vector<int>        mISPVersion;

        std::string mSensorID;
        std::string mSensorModelName;
        CInuModel mSensorModel;
        std::string mPartNumber;
        std::string mSensorRevision;

        uint32_t mCalibrationDataSize;
        uint32_t mCalibrationDataFormat;

        unsigned int mBootId;
        uint64_t     mBootfixTimestamp;
        std::string  mBootfixVersion;

        InuCommon::CTiffFile::EHWType mHwType;

        uint8_t     mAtTinyVersion;
        uint8_t     mAtTinyChipId;

        /// \brief  If true then either it's not a Dual Sensors configuration or this is the Master InuSesnor of Dual Sensors configuration
        bool mDualSensorsMaster;


        /// \brief  Device frequencies.
        uint32_t mAudioFreq;
        uint32_t mCpuFreq;
        uint32_t mDdrFreq;
        uint32_t mDspFreq;
        uint32_t mSysFreq;
        uint32_t mUsb2Freq;
        uint32_t mUsb3Freq;

        // =================
        // Calibration Meta Data 
        // =================

        /// \brief  Time of the last flash
        uint64_t mFlashTimestamp = 0;

        /// \brief  InuCalibration version that was used by the calibration process in the factory
        std::string mCalibrationVersion;

        // \brief  CCD (Chip Calibration Data) version number
        uint32_t    mCCDVersion = 1;

        // \brief  PCD (Pyhsical Calibration Data) version number
        uint32_t    mPCDVersion = 1;

        /// \brief  Collection of all calibrations.
        std::shared_ptr<CCalibrationDataAll>  mCalibrationDataAll;

        /// \brief    Retrieve meta data from calibration file.
        /// \param[in] iCalibrationDir    Calibration directory
        /// \param[in] iExternalFolder    true if data is from external calirbation folder
        /// \return true    if additional data was found
        EInuSensorsDBErrors LoadMetaData(const boost::filesystem::path& iCalibrationDir, bool iExternalFolder);
    };

    inline bool CInuDevice::TemperatureCalibration() const
    {
        return (mCalibrationDataAll != nullptr) && mCalibrationDataAll->TemperatureCalibration();
    }

    inline unsigned int  CInuDevice::GetRevisionID() const
    {
        return mRevisionID; 
    }
    
    inline void CInuDevice::SetRevisionID(unsigned int iInput)
    { 
        mRevisionID = iInput; 
    }


    inline EInuSensorsDBErrors CInuDevice::UpdateCrop(unsigned int iSensorId, CTiffFile::ESensorResolution iResolution, unsigned int iX, unsigned int iY, unsigned int iWidth, unsigned int iHeight)
    {
        if (mCalibrationDataAll)
        {
            return mCalibrationDataAll->UpdateCrop(iSensorId, iResolution, iX, iY, iWidth, iHeight);
        }
        return eOK;
    }

    inline EInuSensorsDBErrors CInuDevice::UpdateScale(unsigned int iSensorId, CTiffFile::ESensorResolution iResolution, unsigned int iNewSizeX, unsigned int iNewSizeY)
    {
        if (mCalibrationDataAll)
        {
		    return mCalibrationDataAll->UpdateScale(iSensorId, iResolution, iNewSizeX, iNewSizeY);
		}
        return eOK;
    }
}

#endif
