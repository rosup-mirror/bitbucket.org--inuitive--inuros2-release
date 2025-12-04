
#include "IPC/IpcClientTcp.h"  // must be declared first

#include "ControllerStreamImp.h"
#include "SensorStreamImp.h"
#include "SerializableImpl.h"

#include "OSUtilities.h"
#include "Logger.h"
#include "IPC/IpcClient.h"
#include "General/StreamsConfigParams.h"
// Must be relative since it might conflict with Common/Include/Version.h
#include "../../../include/Version.h"
#include "InuSensorImp.h"

using namespace InuDev;
using namespace std;

//////////////////////////////////////////////////////////////////////
//                      CLASS IMPLEMENTATION                        //
//////////////////////////////////////////////////////////////////////

CControllerStreamImp::~CControllerStreamImp()
{
    Terminate();
}

CInuError CControllerStreamImp::Init()
{
    return BaseInit();
}

CInuError CControllerStreamImp::Init(const CDeviceParamsImp& iParams)
{
    CDeviceParamsImp params(iParams);
    CCnnLoadParams cnnLoadParams;
    shared_ptr<vector<unsigned char>>  data(new vector<unsigned char>());
    
    CInuError ret = CSensorStreamImp::SerializeInitParamsCommon(*data.get(), params, cnnLoadParams, 
        eAllCameras, CIpcMessage::CURRENT_VERSION_NUMBER, mIpcClientHolder->IsRemoteClient());
    
    if (ret == eOK)
    {
        ret = BaseInit(data);
    }

    return ret;
}

CInuError CControllerStreamImp::Terminate()
{
    CInuError ret = BaseTerminate();
    return ret;
}

CInuError CControllerStreamImp::SetPhaseRegister(unsigned int iAddress, unsigned int iData, EPhaseNumber iPhase) const
{
    CControllerParams params;
    params.mAddress = iAddress;
    params.mData = iData;
    params.mPhase = iPhase;

    shared_ptr<vector<unsigned char>>  data(new vector<unsigned char>());
    CSensorStreamImp::SerializeControllerParams(*data,params);
    CInuError ret = InvokeServer(GetServiceType(), CIpcMessage::eSetPhaseRegister, BASIC_TIMEOUT * 3, data);

    return ret;
}

CInuError CControllerStreamImp::SetRegister(unsigned int iAddress, unsigned int iData) const
{
    CControllerParams params;
    params.mAddress = iAddress;
    params.mData = iData;

    shared_ptr<vector<unsigned char>>  data(new vector<unsigned char>());
    CSensorStreamImp::SerializeControllerParams(*data,params);
    CInuError ret = InvokeServer(GetServiceType(), CIpcMessage::eSetRegister, BASIC_TIMEOUT * 3, data);
    return ret;
}

CInuError  CControllerStreamImp::GetRegister(unsigned int iAddress, unsigned int &iData) const
{
    CControllerParams params;
    params.mAddress = iAddress;
    params.mData = iData;

    shared_ptr<vector<unsigned char>>  data(new vector<unsigned char>(sizeof(EventPumpParams)));
    CSensorStreamImp::SerializeControllerParams(*data,params);
    CInuError ret = InvokeServer(GetServiceType(), CIpcMessage::eGetRegister, BASIC_TIMEOUT * 3, data);
    if (ret == eOK) {
        iData = *reinterpret_cast<unsigned int*>(&(*data)[0]);
    }
    return ret;
}

InuDev::CInuError InuDev::CControllerStreamImp::GetTargetVersion(std::map<CEntityVersion::EEntitiesID,CEntityVersion>& version )
{
    version.clear();

    shared_ptr<vector<unsigned char>>  data(new vector<unsigned char>());
    CInuError targetRet = InvokeServer(GetServiceType(), CIpcMessage::eGetTargetVersion, BASIC_TIMEOUT * 3, data);
    if (targetRet == eOK)
    {
        istringstream  input(string(data->begin(),data->end()));
        while (input.good() && !input.eof())
        {
            CEntityVersion  elem;
            int tmp;
            input >> tmp >> elem.Name >> elem.VersionNum >> elem.VersionName;
            elem.ID = CEntityVersion::EEntitiesID(tmp);
            version[CEntityVersion::EEntitiesID(tmp)] =elem;
        }
    }

    // Get IAF Services version
    data = shared_ptr<vector<unsigned char>>(new vector<unsigned char>());
    CInuError servicetRet = InvokeServer(GetServiceType(), CIpcMessage::eGetServicesVersion, BASIC_TIMEOUT * 3, data);
    if (servicetRet == eOK)
    {
		istringstream  input(string(data->begin(),data->end()));
		CEntityVersion  elem;
        int tmp;
        input >> tmp >> elem.Name >> elem.VersionNum >> elem.VersionName;
        elem.ID = CEntityVersion::EEntitiesID(tmp);
        version[CEntityVersion::EEntitiesID(tmp)] =elem;
    }

    // Add IAFStream version
    CEntityVersion  elem;
    elem.ID = CEntityVersion::eStreams;
    elem.Name = "InuStreams.dll";
    elem.VersionNum = IAF_VERSION_NUMBER;
    elem.VersionName = IAF_VERSION_STR;
    version[elem.ID] =elem;

    return servicetRet != eOK ? servicetRet : targetRet ; //Service error priority over target
}

CInuError CControllerStreamImp::LoadRegistersFromFile(const std::string &iFileName, bool iVerify) const
{
    CControllerParams params;
    InuCommon::COsUtilities::strcpy(&params.mFileName[0], MAX_PATH, iFileName.c_str());
    params.mVerify = iVerify;

    shared_ptr<vector<unsigned char>>  data(new vector<unsigned char>());
    CSensorStreamImp::SerializeControllerParams(*data,params);
    CInuError ret =  InvokeServer(GetServiceType(), CIpcMessage::eLoadFromFile, BASIC_TIMEOUT * 3, data);
    if ((ret == eOK) && !data->empty())
    {
        ret = *(reinterpret_cast<int*> (&(*data)[0]));
    }
    return ret;
}

 CInuError CControllerStreamImp::ReloadConfiguration(bool iClient, bool iServer)
 {
     CInuError ret(eStatusOK);
     if (iClient)
     {
         // Reload configuration for current IAFStream instance
         CStreamsConfigParams::GetTheInstance().ReloadConfiguration();
     }
     if (iServer)
     {
    	 std::shared_ptr<vector<unsigned char>> tmp;
         ret = InvokeServer(GetServiceType(), CIpcMessage::eReloadConfiguration, BASIC_TIMEOUT * 3,tmp);
     }
     return ret;
 }

 CInuError CControllerStreamImp::ShowStatistics()
 {
     CInuError ret(eStatusOK);
     std::shared_ptr<vector<unsigned char>> tmp;
     ret = InvokeServer(GetServiceType(), CIpcMessage::eFWStatistics, BASIC_TIMEOUT, tmp);
     return ret;
 }




 CInuError CControllerStreamImp::EnableODPCalibrationMode( bool iEnabled ) const
 {
     CInuError ret(eStatusOK);

	 // TODO: Remove this function due to changes in API for bypass mode.

     return ret;
 }


 CInuError CControllerStreamImp::SetProjectorLevel(EProjectorLevel iLevel, EProjectors iProjector) const
 {
     CInuError ret(eStatusOK);
     std::shared_ptr<vector<unsigned char>> tmp(new vector<unsigned char>());
     tmp->push_back((unsigned char)iLevel);
     tmp->push_back((unsigned char)iProjector);

     ret = InvokeServer(GetServiceType(), CIpcMessage::eSetProjectorLevel, BASIC_TIMEOUT, tmp);
     return ret;
 }


 CInuError CControllerStreamImp::GetProjectorLevel(EProjectorLevel& iLevel, EProjectors iProjector) const
 {
     CInuError ret(eStatusOK);

     std::shared_ptr<vector<unsigned char>>  data(new vector<unsigned char>());
     ret = InvokeServer(GetServiceType(), CIpcMessage::eGetProjectorLevel, BASIC_TIMEOUT, data);

     if (ret == eOK)
     {
         iLevel = *reinterpret_cast<EProjectorLevel*>(&(*data)[0]);
     }


     return ret;
 }

 bool CControllerStreamImp::CheckFlashCode(const std::string& iCode) const
 {
     return iCode == "FlashInu123!";
 }

 CInuError CControllerStreamImp::FlashCalibration(const std::string& iCalibrationFolder, const std::string& iCode, uint32_t iFlashWaitTime) const
 {
     if (!CheckFlashCode(iCode))
     {
         return eWrongFlashCode;
     }

     std::shared_ptr<vector<unsigned char>> data(new vector<unsigned char>);
     
     auto retCode = CSensorStreamImp::SerializeCalibrationDir(*data, iCalibrationFolder, mIpcClientHolder->IsRemoteClient());
     if (retCode != eOK)
     {
         return retCode;
     }

     return InvokeServer(GetServiceType(), CIpcMessage::eFlashDynamicCalibraiton, 1000 * iFlashWaitTime, data);
 }

 CInuError CControllerStreamImp::EraseCalibration(const std::string& iCode) const
 {
     if (!CheckFlashCode(iCode))
     {
         return eWrongFlashCode;
     }

     std::shared_ptr<vector<unsigned char>> data;
     return InvokeServer(GetServiceType(), CIpcMessage::eEraseDynamicCalibrtion, BASIC_TIMEOUT * 3, data);
}

 CInuError CControllerStreamImp::GetFrame(std::shared_ptr<const CBaseFrame>& oFrame, unsigned int iTimeout /*= CBaseStream::FPS_BASED_TIMEOUT*/)
 {
     return eNotSupportedByChipRevision;
 }

 CInuError CControllerStreamImp::Register(CBaseStream::CallbackFunction iCallback, unsigned int iTimeout /*= CBaseStream::FPS_BASED_TIMEOUT*/)
 {
     return eNotSupportedByChipRevision;
 }