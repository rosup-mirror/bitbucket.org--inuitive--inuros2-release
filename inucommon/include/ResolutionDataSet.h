
#ifndef __RESOLUTIONDATASE_H__
#define __RESOLUTIONDATASE_H__

#include "InuSensorDBDefs.h"

#include "RegistersSet.h"
#include "LutsDataSet.h"
#include "CalibrationDataImp.h"
#include "TiffFile.h"
#include "boost/filesystem/path.hpp"

#include <memory>
#include <array>

namespace boost { namespace filesystem { class path; } }

namespace InuCommon
{
    class CRegistersSet;

    ////////////////////////////////////////////////////////////////////////
    /// \brief    Calibration data of specific resolution
    ///
    /// Role: Represents calibration data for one resolution (Optical data, LUTs and Initials registers values)
    ///
    /// Responsibilities: 
    ///      1. Knows how to load/save from file system 
    ///      2. Access to calibration data members (Optical data, LUTs and Initials registers values)
    ////////////////////////////////////////////////////////////////////////
    class INUSENSORSDB_API CResolutionDataSet
    {

    public:
       
        CResolutionDataSet(int iActualTemperature, const std::string& iResolutionName);

        /// \brief  Copy constructor
        CResolutionDataSet(const CResolutionDataSet& iInput);

        virtual ~CResolutionDataSet() {}

        /// \brief  Load from file system
        EInuSensorsDBErrors Load(const boost::filesystem::path& iResolutionSetDir, InuCommon::CTiffFile::EHWType iHwType, bool iLoadOdpReg, const CCalibrationData* originalOptical);

        /// \brief    brief Get calibration LUT, pair of binary buffer and its size.
        /// 
        /// If LUT has not been loaded yet from DB, then it loads it and returns the loaded data 
        /// \param[in] iType    LUT type.
        /// \param[in] iLeftEye    Which eye (left/right).
        /// \return const std::pair<unsigned char*, unsigned int>&    If it fails then LUT size is 0.
        const std::vector<uint8_t>& GetLUT(CLutsDataSet::ELutType iType, uint32_t iSensorName, uint32_t iLutIndex = 0) const {
            return mLutsDataSet.GetLUT(iType, iSensorName, iLutIndex);
        }
        
        /// \brief  Get the optical data and update the sensors ID
        ///
        ///         Backward compatibility: NU4000B0 with old optical data file (ImageParameters.ini), should be removed someday
        /// \brief  Param[In]: iStereoChannels - IR right and left sensors ID (of connected model)
        /// \brief  Param[In]: iFeChannels - FE right and left sensors ID (of connected model)
        /// \brief  Param[In]: iRgbChannel - RGB sensors ID (of connected model)
        std::shared_ptr<CCalibrationData> GetOpticalDataAndUpdateSensorsID(
            const std::pair<int, int>& iStereoChannels,
            const std::pair<int, int>& iFeChannels,
            const int iRgbChannel);

        std::shared_ptr<const CCalibrationData> GetCalibrationData() const;

        std::shared_ptr<CRegistersSet> GetRegistersSet() const { return mRegistersSet; }

        std::shared_ptr<CRegistersSet> GetRegistersSet(){ return mRegistersSet; }

        static std::string Resolution2String(CTiffFile::ESensorResolution iResolution);

        const boost::filesystem::path& GetCalibrationDirectory() const { return mCalibrationDirectory; }

        void SetCalibrationDirectory(boost::filesystem::path iCalibrationDir) { mCalibrationDirectory = iCalibrationDir; }

        int GetActualTemperature() const { return mActualTemperature; }

        EInuSensorsDBErrors Save(const boost::filesystem::path& iCalibrationSetDir);
        
        EInuSensorsDBErrors SaveConfigIregAndOpticalData(const boost::filesystem::path& iCalibrationSetDir);

        const std::string& GetResolutionName() const { return mResolutionName; }

        EInuSensorsDBErrors UpdateCrop(unsigned int iSensorId, unsigned int iX, unsigned int iY, unsigned int iWidth, unsigned int iHeight);

        EInuSensorsDBErrors UpdateScale(unsigned int iSensorId, unsigned int iNewSizeX, unsigned int iNewSizeY);

        std::pair<float, float> GetScaleFactor(unsigned int iSensorId) const;

    private:


#ifdef _MSC_VER
#pragma warning(disable: 4251)
#endif
        std::shared_ptr<CCalibrationDataImp> mCalibrationData;

        std::shared_ptr<CCalibrationDataImp> mCalibrationDataUpdated;

        std::shared_ptr<CRegistersSet> mRegistersSet;

        boost::filesystem::path mCalibrationDirectory;

        std::string mResolutionName;

        std::map<unsigned int, std::pair<unsigned int, unsigned int>> mScale;
        
        std::map<unsigned int, std::pair<float, float>> mScaleFactor;

        std::map<unsigned int, std::array<unsigned int, 4>> mCrop;

#ifdef _MSC_VER
#pragma warning(default : 4251)
#endif

        CLutsDataSet mLutsDataSet;

        int mActualTemperature;

        void UpdateScale(unsigned int iSensorId);

        void UpdateCrop(unsigned int iSensorId);
    };

    inline std::shared_ptr<const CCalibrationData> CResolutionDataSet::GetCalibrationData() const
    { 
        if (mCalibrationDataUpdated != nullptr)
        {
            return mCalibrationDataUpdated;
        }
        return mCalibrationData;
    }

    inline std::string CResolutionDataSet::Resolution2String(CTiffFile::ESensorResolution iResolution)
    {
        std::string result;
        switch (iResolution)
        {
            case CTiffFile::eVerticalBinning:
                result = "VerticalBinning";
                break;
            case CTiffFile::eBinning:
                result = "Binning";
                break;
            case CTiffFile::eFull:
                result = "Full";
                break;
            default:
                break;
        }

        return result;
    }

    inline  std::pair<float, float> CResolutionDataSet::GetScaleFactor(unsigned int iSensorId) const
    {
        if ((mScaleFactor.find(iSensorId) == mScaleFactor.end()) || (mCalibrationDataUpdated == nullptr))
        {
            return std::make_pair(1.0f, 1.0f);
        }

        return mScaleFactor.at(iSensorId);
    }

}
#endif
