#include "ResolutionDataSet.h"
#include "Logger.h"
#include "OSUtilities.h"
#include "CalibrationDataImp.h"


#include <boost/filesystem/path.hpp>
#include <boost/filesystem.hpp>

#include <fstream>

using namespace InuCommon;
using namespace std;


InuCommon::CResolutionDataSet::CResolutionDataSet(int iActualTemperature,const string& iResolutionName) :
    mCalibrationData(new CCalibrationDataImp()),
    mCalibrationDataUpdated(nullptr),
    mRegistersSet(nullptr),
    mCalibrationDirectory(),
    mActualTemperature(iActualTemperature),
    mResolutionName(iResolutionName)
{
}

std::shared_ptr<CCalibrationData> CResolutionDataSet::GetOpticalDataAndUpdateSensorsID(
    const std::pair<int, int>& iStereoChannels,
    const std::pair<int, int>& iFeChannels,
    const int iRgbChannel)
{
	// Bug in llvm - dynmic cast cause to crash
    mCalibrationData->UpdateSensorsID(iStereoChannels, iFeChannels, iRgbChannel);
    if (mCalibrationDataUpdated != nullptr)
    {
        mCalibrationDataUpdated->UpdateSensorsID(iStereoChannels, iFeChannels, iRgbChannel);
        return mCalibrationDataUpdated;
    }

    return mCalibrationData;
}

InuCommon::CResolutionDataSet::CResolutionDataSet(const CResolutionDataSet& iInput) :
    mCalibrationData(new CCalibrationDataImp(*dynamic_pointer_cast<CCalibrationDataImp>(iInput.mCalibrationData))),
    mCalibrationDataUpdated(new CCalibrationDataImp(*dynamic_pointer_cast<CCalibrationDataImp>(iInput.mCalibrationDataUpdated))),
    mRegistersSet(iInput.mRegistersSet->Clone()),
    mCalibrationDirectory(iInput.mCalibrationDirectory),
    mLutsDataSet(iInput.mLutsDataSet),
    mResolutionName(iInput.mResolutionName)
{
}

EInuSensorsDBErrors CResolutionDataSet::Load(const boost::filesystem::path& iCalibrationSetDir, InuCommon::CTiffFile::EHWType iHwType, bool iLoadOdpReg, const CCalibrationData* originalOptical)
{

    EInuSensorsDBErrors rc = reinterpret_cast<CCalibrationDataImp*>(mCalibrationData.get())->Load(iCalibrationSetDir, iHwType, originalOptical);

    // For modules flashed with bypass & without optical data(QBX)
    if (rc == eOpticalDataFileNotFound)
    {
        InuCommon::CLogger::Write("Optical data not found - trying to run Bypass mode", InuCommon::CLogger::eError, "OpticalData");
        rc = eOK;
    }

    mCalibrationDirectory = iCalibrationSetDir.string();

    if (rc == eOK)
    {
        mRegistersSet = unique_ptr<CRegistersSet>(CRegistersSet::CreateObject(iHwType));
        rc = mRegistersSet->Load(iCalibrationSetDir, mCalibrationData->Version);
        if (rc != eOK)
        {
            return eRegistersFileNotFound;
        }
        if (rc == eOK)
        {
            rc = mLutsDataSet.Load(iCalibrationSetDir, iHwType);
        }
    }    

    return rc;
}

EInuSensorsDBErrors CResolutionDataSet::SaveConfigIregAndOpticalData(const boost::filesystem::path& iCalibrationSetDir)
{
    EInuSensorsDBErrors rc = eOK;
    boost::filesystem::path resolutionPath(iCalibrationSetDir);
    resolutionPath /= GetResolutionName();
    resolutionPath /= "HW";
    rc = mRegistersSet.get()->Save(resolutionPath);
    if (rc != eOK)
    {
        return rc;
    }
    rc = reinterpret_cast<CCalibrationDataImp*>(mCalibrationData.get())->Save(resolutionPath);

    return rc;
}


EInuSensorsDBErrors CResolutionDataSet::Save(const boost::filesystem::path& iCalibrationSetDir)
{
    EInuSensorsDBErrors rc = eOK;

    boost::filesystem::path resolutionPath(iCalibrationSetDir);
    resolutionPath /= GetResolutionName();

    boost::system::error_code boostErr;
    if (COsUtilities::FileExists(resolutionPath.string()) != true)
    {
        boost::filesystem::remove_all(resolutionPath, boostErr);
        if (boostErr.value() != boost::system::errc::success)
        {
            return eFailedToCreateFolder;
        }
    }

    if (!boost::filesystem::create_directory(resolutionPath, boostErr) || (boostErr.value() != boost::system::errc::success))
    {
        return eFailedToCreateFolder;
    }

    resolutionPath /= "HW";
    if (!boost::filesystem::create_directory(resolutionPath, boostErr) || (boostErr.value() != boost::system::errc::success))
    {
        return eFailedToCreateFolder;
    }
    rc = mCalibrationData->Save(resolutionPath);
    if (rc != eOK)
    {
        return rc;
    }
    rc = mRegistersSet.get()->Save(resolutionPath);
    if (rc != eOK)
    {
        return rc;
    }
    rc = mLutsDataSet.Save(resolutionPath);
    if (rc != eOK)
    {
        return rc;
    }
    
    return eOK;
}

void CResolutionDataSet::UpdateScale(unsigned int iSensorId)
{
    // Optical Center
    auto scale = GetScaleFactor(iSensorId);

    mCalibrationDataUpdated->Sensors[iSensorId].VirtualCamera.Intrinsic.OpticalCenter[0] *= scale.first;
    mCalibrationDataUpdated->Sensors[iSensorId].VirtualCamera.Intrinsic.OpticalCenter[0] += 0.5 * (scale.first - 1);
    mCalibrationDataUpdated->Sensors[iSensorId].VirtualCamera.Intrinsic.OpticalCenter[1] *= scale.second;
    mCalibrationDataUpdated->Sensors[iSensorId].VirtualCamera.Intrinsic.OpticalCenter[1] += 0.5 * (scale.second -1);

    // Focal Length
    mCalibrationDataUpdated->Sensors[iSensorId].VirtualCamera.Intrinsic.FocalLength[0] *= scale.first;
    mCalibrationDataUpdated->Sensors[iSensorId].VirtualCamera.Intrinsic.FocalLength[1] *= scale.second;

    // Sensor Resolution
    mCalibrationDataUpdated->Sensors[iSensorId].VirtualCamera.Resolution[0] = mScale[iSensorId].first;
    mCalibrationDataUpdated->Sensors[iSensorId].VirtualCamera.Resolution[1] = mScale[iSensorId].second;
}

void CResolutionDataSet::UpdateCrop(unsigned int iSensorId)
{
    // Optical Center
    mCalibrationDataUpdated->Sensors[iSensorId].VirtualCamera.Intrinsic.OpticalCenter[0] -= mCrop[iSensorId][0];
    mCalibrationDataUpdated->Sensors[iSensorId].VirtualCamera.Intrinsic.OpticalCenter[1] -= mCrop[iSensorId][1];

    // Sensor Resolution
    if (mCrop[iSensorId][2] != std::numeric_limits<unsigned int>::max())
    {
        mCalibrationDataUpdated->Sensors[iSensorId].VirtualCamera.Resolution[0] = mCrop[iSensorId][2];
    }
    if (mCrop[iSensorId][3] != std::numeric_limits<unsigned int>::max())
    {
        mCalibrationDataUpdated->Sensors[iSensorId].VirtualCamera.Resolution[1] = mCrop[iSensorId][3];
    }
}

EInuSensorsDBErrors CResolutionDataSet::UpdateCrop(unsigned int iSensorId, unsigned int iX, unsigned int iY, unsigned int iWidth, unsigned int iHeight)
{
    if (mCalibrationData->Sensors.find(iSensorId) == mCalibrationData->Sensors.end())
    {
        return eWrongSensorID;
    }

    if (mCalibrationDataUpdated == nullptr)
    {
        mCalibrationDataUpdated = std::make_shared<CCalibrationDataImp>(*mCalibrationData);
    }
    else
    {
        mCalibrationDataUpdated->Sensors[iSensorId] = mCalibrationData->Sensors[iSensorId];
    }

    // Apply crop
    mCrop[iSensorId] = { iX, iY, iWidth, iHeight };
    UpdateCrop(iSensorId);

    // Apply scale (if was set)
    if (mScale.find(iSensorId) != mScale.end())
    {
        UpdateScale(iSensorId);
    }

    return eOK;
}

EInuSensorsDBErrors CResolutionDataSet::UpdateScale(unsigned int iSensorId, unsigned int iNewSizeX, unsigned int iNewSizeY)
{
    if (mCalibrationData->Sensors.find(iSensorId) == mCalibrationData->Sensors.end())
    {
        return eWrongSensorID;
    }


    if ((mScale.find(iSensorId) != mScale.end()) && (mScale[iSensorId] == std::make_pair(iNewSizeX, iNewSizeY)))
    {
        return eOK;
    }

    if (mCalibrationDataUpdated == nullptr)
    {
        mCalibrationDataUpdated = std::make_shared<CCalibrationDataImp>(*mCalibrationData);
    }
    else
    {
        mCalibrationDataUpdated->Sensors[iSensorId] = mCalibrationData->Sensors[iSensorId];
    }

    // Apply crop (if was set)
    if (mCrop.find(iSensorId) != mCrop.end())
    {
        UpdateCrop(iSensorId);
    }

    // Apply scale 
    mScale[iSensorId] = std::make_pair(iNewSizeX, iNewSizeY);
    mScaleFactor[iSensorId] = std::make_pair(
        float(mScale.at(iSensorId).first) / mCalibrationDataUpdated->Sensors[iSensorId].VirtualCamera.Resolution[0],
        float(mScale.at(iSensorId).second) / mCalibrationDataUpdated->Sensors[iSensorId].VirtualCamera.Resolution[1]); 

    UpdateScale(iSensorId);

    return eOK;
}