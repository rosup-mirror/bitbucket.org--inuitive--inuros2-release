#include "IPC/IpcClientTcp.h"  // must be declared first

#include "SensorStreamImp.h"
#include "OSUtilities.h"
#include "Logger.h"
#include "CalibrationTablesUtilities.h"
#include "IPC/IpcClient.h"
#include "MemoryAllocators.h"
#include "IAFExceptions.h"
#include "General/StreamsConfigParams.h"
#include "SerializableImpl.h"
#include "InuSensorImp.h"
#include <boost/filesystem.hpp>
#include "General/GeneralFrameImp.h"
#include "CalibrationData2Yaml.h"
#include "HwInformation.h"

using namespace InuDev;
using namespace std;


//////////////////////////////////////////////////////////////////////
//                      CLASS IMPLEMENTATION                        //
//////////////////////////////////////////////////////////////////////

CSensorStreamImp::~CSensorStreamImp()
{
    // To be on the safe side, call for finalization
    Terminate();
}

CInuError CSensorStreamImp::Init()
{
    return  BaseInit();
}

CInuError CSensorStreamImp::Init(CHwInformation& oHWInfo, const CDeviceParamsImp& iParams)
{
    shared_ptr<vector<unsigned char>> data(new vector<unsigned char>());
    CCnnLoadParams cnnLoadParams;
    CSensorStreamImp::SerializeInitParamsCommon(*data.get(), iParams, cnnLoadParams, 
        eAllCameras, CIpcMessage::CURRENT_VERSION_NUMBER, mIpcClientHolder->IsRemoteClient());
    CInuError ret = BaseInit(data);
    if (ret == eOK)
    {
        size_t pos = 0;
        CSensorStreamImp::DeserializeHwInformation(*data.get(), pos, oHWInfo, CIpcMessage::CURRENT_VERSION_NUMBER);
    }
    return ret;
}
CInuError CSensorStreamImp::Init(CHwInformation& oHWInfo,
    std::vector<CDpeParams>& oVecDpeParams,
    const CDeviceParamsImp& iParams,
    const CCnnLoadParams& iCnnLoadParams)
{
    shared_ptr<vector<unsigned char>> data(new vector<unsigned char>());
    CSensorStreamImp::SerializeInitParamsCommon(*data.get(), iParams, iCnnLoadParams, 
        eAllCameras, CIpcMessage::CURRENT_VERSION_NUMBER, mIpcClientHolder->IsRemoteClient());
    CInuError ret = BaseInit(data);
    if (ret == eOK)
    {
        CSensorStreamImp::DeserializeInitParams(*data.get(), oHWInfo, oVecDpeParams, CIpcMessage::CURRENT_VERSION_NUMBER);
    }

    return ret;
}

CInuError CSensorStreamImp::Terminate()
{
    CInuError ret = BaseTerminate();
    return ret;
}

CInuError CSensorStreamImp::Start()
{
    return BaseStart();
}

CInuError CSensorStreamImp::Start(std::map<uint32_t, CChannelControlParams>& ioParams, std::map<uint32_t, CChannelSize>& oChannelsSize)
{
    // Validate input FPS
    for (const auto& elem : ioParams)
    {
        if (elem.second.FPS == 0)
        {
            THROW_EXCEPT_STREAMS_ARGS(eUnexpectedInitParameter, "Illegal input 0 FPS for channel: " + std::to_string(elem.first));
        }
    }

    shared_ptr<vector<unsigned char>> data(new vector<unsigned char>());
    CSensorStreamImp::SerializeChannelControlParams(*data.get(), ioParams, CIpcMessage::CURRENT_VERSION_NUMBER);
    CInuError ret = BaseStart(data);
    if (ret == eOK)
    {
        ioParams.clear();
        size_t pos(0);
        if (!CSensorStreamImp::DeserializeChannelSize(*data.get(), pos, oChannelsSize) ||
            !CSensorStreamImp::DeserializeChannelControlParams(*data.get(), pos, ioParams, CIpcMessage::CURRENT_VERSION_NUMBER))
        {
            return eSerializationException;
        }
    }
    return ret;
}

CInuError CSensorStreamImp::Start(std::map<uint32_t, CChannelSize>& oChannelsSize, CStartDeviceParamsExt& ioParams)
{
    for (const auto& elem : ioParams.ChannelControlParam)
    {
        if (elem.second.FPS == 0)
        {
            THROW_EXCEPT_STREAMS_ARGS(eUnexpectedInitParameter, "Illegal input 0 FPS for channel: " + std::to_string(elem.first));
        }
    }

    shared_ptr<vector<unsigned char>> data(new vector<unsigned char>());
    CSensorStreamImp::SerializeStartDeviceParamsExt(*data.get(), ioParams, CIpcMessage::CURRENT_VERSION_NUMBER);
    CInuError ret = BaseStart(data);
    if (ret == eOK)
    {
        ioParams.ChannelControlParam.clear();
        ioParams.VecDpeParams.clear();
        size_t pos = 0;
        if (!CSensorStreamImp::DeserializeChannelSize(*data.get(), pos, oChannelsSize) ||
            !CSensorStreamImp::DeserializeChannelControlParams(*data.get(), pos, ioParams.ChannelControlParam, CIpcMessage::CURRENT_VERSION_NUMBER) ||
            !CSensorStreamImp::DeserializeDpeParams(*data.get(), pos, ioParams.VecDpeParams, CIpcMessage::CURRENT_VERSION_NUMBER) )
        {
            return eSerializationException;
        }
    }
    return ret;
}

CInuError CSensorStreamImp::Stop()
{
    CInuError ret = BaseStop();
    return ret;
}

CInuError CSensorStreamImp::SetRegister(unsigned int iAddress, unsigned int iData, unsigned int size, ESensorName SensorNumber) const
{
    CSensorRegisterParams params;
    params.mAddress = iAddress;
    params.mData = iData;
    params.mSensorNumber = SensorNumber;
    params.mSize = size;

    shared_ptr<vector<unsigned char>> data(new vector<unsigned char>());
    CSensorStreamImp::SerializeSensorRegisterParams(*data.get(), params);
    CInuError ret =  InvokeServer(GetServiceType(), CIpcMessage::eSetSensorRegister, BASIC_TIMEOUT * 3, data);
    return ret;
}

CInuError CSensorStreamImp::GetRegister(unsigned int iAddress, unsigned int &iData, unsigned int size, ESensorName SensorNumber) const
{
    CSensorRegisterParams params;
    params.mAddress = iAddress;
    params.mData = iData;
    params.mSensorNumber = SensorNumber;
    params.mSize = size;

    shared_ptr<vector<unsigned char>> data(new vector<unsigned char>());
    CSensorStreamImp::SerializeSensorRegisterParams(*data.get(), params);
    CInuError ret = InvokeServer(GetServiceType(), CIpcMessage::eGetSensorRegister, BASIC_TIMEOUT * 3, data);
    if (ret == eOK) {
        iData = *reinterpret_cast<unsigned int*>(&(*data)[0]);
    }
    return ret;
}

void CSensorStreamImp::SerializeControllerParams(std::vector<InuDev::byte>& oBuffer, const CControllerParams& iParams)
{
    const uint32_t headerSize = sizeof(iParams.mAddress) + sizeof(iParams.mData) + sizeof(iParams.mSize)
        + sizeof(iParams.mPhase) + sizeof(iParams.mSensor) + sizeof(iParams.mFileName) + sizeof(iParams.mVerify);

    oBuffer.resize(oBuffer.size() + headerSize);
    char* place = COPY_TO_PLACE(iParams.mAddress, &oBuffer[0]);
    place = COPY_TO_PLACE(iParams.mData, place);
    place = COPY_TO_PLACE(iParams.mSize, place);
    place = COPY_TO_PLACE(iParams.mPhase, place);
    place = COPY_TO_PLACE(iParams.mSensor, place);
    place = COPY_TO_PLACE(iParams.mFileName, place);
    place = COPY_TO_PLACE(iParams.mVerify, place);
}

bool CSensorStreamImp::DeserializeControllerParams(const std::vector<InuDev::byte>& iBuffer, CControllerParams& oParams)
{
    bool result = true;
    size_t pos = 0;

    result = result && CopyFromBuffer(iBuffer, pos, sizeof(oParams.mAddress), &oParams.mAddress);
    result = result && CopyFromBuffer(iBuffer, pos, sizeof(oParams.mData), &oParams.mData);
    result = result && CopyFromBuffer(iBuffer, pos, sizeof(oParams.mSize), &oParams.mSize);
    result = result && CopyFromBuffer(iBuffer, pos, sizeof(oParams.mPhase), &oParams.mPhase);
    result = result && CopyFromBuffer(iBuffer, pos, sizeof(oParams.mSensor), &oParams.mSensor);
    result = result && CopyFromBuffer(iBuffer, pos, sizeof(oParams.mFileName), &oParams.mFileName);
    result = result && CopyFromBuffer(iBuffer, pos, sizeof(oParams.mVerify), &oParams.mVerify);

    return result;
}

void CSensorStreamImp::SerializeFdkControlCommandBuffer(std::vector<InuDev::byte>& oBuffer, const unsigned char* iFdkControlCommandBuffer, uint32_t iFdkControlCommandBufferLen, const std::string& iFdkNodeName)
{
    uint32_t serializeBufferSize = sizeof(iFdkControlCommandBufferLen) + iFdkControlCommandBufferLen +
        sizeof(uint32_t) + (uint32_t)iFdkNodeName.length();

    oBuffer.resize(serializeBufferSize);

    char* place = COPY_TO_PLACE(iFdkControlCommandBufferLen, &oBuffer[0]);
    InuCommon::COsUtilities::memcpy(place, serializeBufferSize - sizeof(uint32_t), iFdkControlCommandBuffer, iFdkControlCommandBufferLen);
    place = place + iFdkControlCommandBufferLen;

    uint32_t tmpNodeNameLength = (uint32_t)iFdkNodeName.length();
    place = COPY_TO_PLACE(tmpNodeNameLength, place);
    if (tmpNodeNameLength > 0)
    {
        InuCommon::COsUtilities::memcpy(place, tmpNodeNameLength, iFdkNodeName.c_str(), tmpNodeNameLength);
    }
}

bool CSensorStreamImp::DeserializeFdkControlCommandBuffer(const std::vector<InuDev::byte>& iBuffer, std::vector<InuDev::byte>& oFdkControlCommand, std::string& oNodeFDK)
{
    bool result = true;
    size_t pos = 0;

    uint32_t fdkControlBufferLength;

    result = result && CopyFromBuffer(iBuffer, pos, sizeof(fdkControlBufferLength), &fdkControlBufferLength);
    if (result && fdkControlBufferLength > 0 && (iBuffer.size() - pos > fdkControlBufferLength + sizeof(uint32_t)))
    {
        oFdkControlCommand.assign(&iBuffer[sizeof(fdkControlBufferLength)], &iBuffer[sizeof(fdkControlBufferLength) + fdkControlBufferLength]);
        pos = pos + fdkControlBufferLength;
    }

    uint32_t fdkNodeNameLen = 0;
    result = result && CopyFromBuffer(iBuffer, pos, sizeof(fdkNodeNameLen), &fdkNodeNameLen);

    if (result && fdkNodeNameLen > 0 && (iBuffer.size() - pos >= fdkNodeNameLen))
    {
        oNodeFDK = std::string((char*)(&iBuffer[pos]), fdkNodeNameLen);
    }

    return result;
}

CInuError CSensorStreamImp::SetSensorPhaseRegister(unsigned int iAddress, unsigned int iData, EPhaseNumber iPhase, unsigned int iSize, ESensorName iSensorNumber) const
{
    CControllerParams params;
    params.mAddress = iAddress;
    params.mData = iData;
    params.mPhase = iPhase;
    params.mSensor = iSensorNumber;
    params.mSize   = iSize;

    shared_ptr<vector<unsigned char>> data(new vector<unsigned char>((char*)&params, (char*)&params + sizeof(CControllerParams)));
    CInuError ret = InvokeServer(GetServiceType(), CIpcMessage::eSetPhaseSensorRegister, BASIC_TIMEOUT * 3, data);
    return ret;
}

 void CSensorStreamImp::SerializeSensorI2CRegisterParams(std::vector<InuDev::byte>& oBuffer, const CSensorI2CRegisterParams& iParams)
 {
     const uint32_t headerSize = sizeof(iParams.mI2CNumber) + sizeof(iParams.mDeviceAddress) + sizeof(iParams.mData) + sizeof(iParams.mDataSize) +
         sizeof(iParams.mRegAddress) + sizeof(iParams.mRegAddressSize);

     oBuffer.resize(oBuffer.size() + headerSize);

     char* place = COPY_TO_PLACE(iParams.mI2CNumber, &oBuffer[0]);
     place = COPY_TO_PLACE(iParams.mDeviceAddress, place);
     place = COPY_TO_PLACE(iParams.mData, place);
     place = COPY_TO_PLACE(iParams.mDataSize, place);
     place = COPY_TO_PLACE(iParams.mRegAddress, place);
     place = COPY_TO_PLACE(iParams.mRegAddressSize, place);
 }

 bool CSensorStreamImp::DeserializeSensorI2CRegisterParams(const std::vector<InuDev::byte>& iBuffer, CSensorI2CRegisterParams& oParams)
 {
     bool result = true;
     size_t pos = 0;

     result = result && CopyFromBuffer(iBuffer, pos, sizeof(oParams.mI2CNumber), &oParams.mI2CNumber);
     result = result && CopyFromBuffer(iBuffer, pos, sizeof(oParams.mDeviceAddress), &oParams.mDeviceAddress);
     result = result && CopyFromBuffer(iBuffer, pos, sizeof(oParams.mData), &oParams.mData);
     result = result && CopyFromBuffer(iBuffer, pos, sizeof(oParams.mDataSize), &oParams.mDataSize);
     result = result && CopyFromBuffer(iBuffer, pos, sizeof(oParams.mRegAddress), &oParams.mRegAddress);
     result = result && CopyFromBuffer(iBuffer, pos, sizeof(oParams.mRegAddressSize), &oParams.mRegAddressSize);

     return result;
 }

CInuError CSensorStreamImp::GetI2CRegister(CSensorI2CRegisterParams& iParams) const
{
    shared_ptr<vector<unsigned char>>  data(new vector<unsigned char>());
    SerializeSensorI2CRegisterParams(*data,iParams);

    CInuError ret = InvokeServer(GetServiceType(), CIpcMessage::eGetI2CSensorRegister, BASIC_TIMEOUT * 3, data);
    if (ret == eOK)
    {
         DeserializeSensorI2CRegisterParams(*data, iParams);
    }
    return ret;
}

CInuError CSensorStreamImp::SetI2CRegister(const CSensorI2CRegisterParams& iParams) const
{
    shared_ptr<vector<unsigned char>>  data(new vector<unsigned char>());
    SerializeSensorI2CRegisterParams(*data,iParams);

    CInuError ret = InvokeServer(GetServiceType(), CIpcMessage::eSetI2CSensorRegister, BASIC_TIMEOUT * 3, data);
    return ret;
}

InuDev::CInuError CSensorStreamImp::LoadRegistersConfigurationFile( std::string iFileName ) const
{
    CInuError ret = eStatusOK;
    if ( (mState == eInitialized) || (mState == eStarted) )
    {
        shared_ptr<vector<unsigned char>>  data(new vector<unsigned char>());
        data->assign(iFileName.begin(),iFileName.end());
        ret = InvokeServer(GetServiceType(), CIpcMessage::eLoadConfigIreg, LONG_TIMEOUT, data);
    }
    else
    {
        ret = eStreamWrongState;
    }
    return ret;
}

CInuError CSensorStreamImp::LoadRegistersFromFile(const std::string &iFileName, bool iVerify) const
{
    CSensorRegisterParams params;
    params.mFileName = iFileName;
    params.mVerify = iVerify;

    shared_ptr<vector<unsigned char>> data(new vector<unsigned char>());
    CSensorStreamImp::SerializeSensorRegisterParams(*data.get(), params);
    CInuError ret =  InvokeServer(GetServiceType(), CIpcMessage::eLoadFromFile, BASIC_TIMEOUT * 3, data);
    if ((ret == eOK) && !data->empty())
    {
        ret = *(reinterpret_cast<int*> (&(*data)[0]));
    }
    return ret;
}

CInuError CSensorStreamImp::SetSensorControlParams(const CSensorControlParams& iParams, uint16_t iSensorID) const
{
    CInuError ret = eStatusOK;
    if (mState == eStarted)
    {
        shared_ptr<vector<unsigned char>> data(new vector<unsigned char>((char*)&iParams, (char*)&iParams + sizeof(CSensorControlParams)));
        // Time out is long, since starting and stopping the Sensor Control service may take more time than general command
        CSensorStreamImp::SerializeSensorControlParams(*data.get(), iParams, iSensorID, CIpcMessage::CURRENT_VERSION_NUMBER);
        ret = InvokeServer(CIpcMessage::eSensorControl, CIpcMessage::eSensorControlSetParames, BASIC_TIMEOUT * 6, data);
    }
    else
    {
        ret = eStreamWrongState;
    }
    return ret;
}
CInuError CSensorStreamImp::GetSensorControlParams(CSensorControlParams& oParams, uint16_t iSensorID) const
{
    CInuError ret = eStatusOK;
    if (mState == eStarted)
    {
        shared_ptr<vector<unsigned char>> data(new vector<unsigned char>((char*)&oParams, (char*)&oParams + sizeof(CSensorControlParams)));
        //data->push_back(iChannel);
        CSensorStreamImp::SerializeSensorControlParams(*data.get(), oParams, iSensorID, CIpcMessage::CURRENT_VERSION_NUMBER);
        ret = InvokeServer(CIpcMessage::eSensorControl, CIpcMessage::eSensorControlGetParams, BASIC_TIMEOUT * 3, data);
        if (ret == eOK)
        {
            if (data->size() == 0)
            {
                ret = eSerializationException;
            }
            else
            {
                CSensorStreamImp::DeserializeSensorControlParams(*data.get(), oParams, iSensorID, CIpcMessage::CURRENT_VERSION_NUMBER);
            }
        }
    }
    else
    {
        ret = eStreamWrongState;
    }
    return ret;
}

CInuError CSensorStreamImp::GetSensorControlParams(std::map<uint16_t, CSensorControlParams>& ioParams) const
{
    CInuError ret = eStatusOK;
    if (mState == eStarted)
    {
        shared_ptr<vector<unsigned char>> data(new vector<unsigned char>((char*)&ioParams, (char*)&ioParams + sizeof(CSensorControlParams) * ioParams.size()));
        //data->push_back(iChannel);
        CSensorStreamImp::SerializeSensorControlParams(*data.get(), ioParams, CIpcMessage::CURRENT_VERSION_NUMBER);
        ret = InvokeServer(CIpcMessage::eSensorControl, CIpcMessage::eSensorControlGetParamsMap, BASIC_TIMEOUT * 3, data);
        if (ret == eOK)
        {
            if (data->size() > 0)
            {
                CSensorStreamImp::DeserializeSensorControlParams(*data.get(), ioParams, CIpcMessage::CURRENT_VERSION_NUMBER);
            }
        }
    }
    else
    {
        ret = eStreamWrongState;
    }
    return ret;
}

CInuError CSensorStreamImp::GetEvCompensation(float& oEvCompensation, uint16_t iSensorID) const
{
    CInuError ret = eStatusOK;
    if (mState == eStarted)
    {
        shared_ptr<vector<unsigned char>> data(new vector<unsigned char>(sizeof(oEvCompensation) + sizeof(iSensorID)));

        /*char* place =*/ COPY_TO_PLACE(iSensorID, &(*data)[0]);
        
        ret = InvokeServer(CIpcMessage::eSensorControl, CIpcMessage::eGetEvCompensation, BASIC_TIMEOUT * 3, data);
        if (ret == eOK)
        {
            if (data->size() == 0)
            {
                ret = eSerializationException;
            }
            else
            {
                size_t pos = 0;
                CopyFromBuffer(data.get()[0], pos, sizeof(oEvCompensation), &oEvCompensation);
            }
        }
    }
    else
    {
        ret = eStreamWrongState;
    }
    return ret;
}

CInuError CSensorStreamImp::SetEvCompensation(float iEvCompensation, uint16_t iSensorID)
{
    CInuError ret = eStatusOK;
    if (mState == eStarted)
    {
        shared_ptr<vector<unsigned char>> data(new vector<unsigned char>(sizeof(iEvCompensation) + sizeof(iSensorID)));

        char* place = COPY_TO_PLACE(iSensorID, &(*data)[0]);
        place = COPY_TO_PLACE(iEvCompensation, place);


        ret = InvokeServer(CIpcMessage::eSensorControl, CIpcMessage::eSetEvCompensation, BASIC_TIMEOUT * 3, data);
    }
    else
    {
        ret = eStreamWrongState;
    }
    return ret;
}

CInuError CSensorStreamImp::SetSensorHistogramsROI(const std::vector<CROIParams>& iHistogramsROI, uint16_t iSensorID) const
{
    CInuError ret = eStatusOK;
    if (mState == eStarted)
    {
        shared_ptr<vector<unsigned char>>  data(new vector<unsigned char>());

        CSensorStreamImp::SerializeROIParams(*data.get(), iHistogramsROI, iSensorID, CIpcMessage::CURRENT_VERSION_NUMBER);
        ret = InvokeServer(CIpcMessage::eSensorControl, CIpcMessage::eSetSensorHistogramsROI, BASIC_TIMEOUT * 3, data);
    }
    else
    {
        ret = eStreamWrongState;
    }
    return ret;
}

CInuError CSensorStreamImp::GetAutoExposureParams(CAutoExposureParams& oAutoExposureParams, uint16_t iSensorId, EProjectors iProjectorType/* = ePatterns*/) const
{
    CInuError ret = eStatusOK;
    if (mState == eStarted)
    {
        //shared_ptr<vector<unsigned char>> data(new vector<unsigned char>((char*)&oAutoExposureParams, (char*)&oAutoExposureParams + sizeof(CAutoExposureParams));
        shared_ptr<vector<unsigned char>> data(new vector<unsigned char>());
        CSensorStreamImp::SerializeAutoExposure(*data.get(), oAutoExposureParams, iSensorId, iProjectorType, CIpcMessage::CURRENT_VERSION_NUMBER);
        ret = InvokeServer(CIpcMessage::eSensor, CIpcMessage::eGetAutoExposureParams, BASIC_TIMEOUT * 3, data);
        if (ret == eOK)
        {
            if (data->size() == 0)
            {
                ret = eSerializationException;
            }
            else
            {
                uint16_t sensorId;
                EProjectors projectorType;
                CSensorStreamImp::DeserializeAutoExposure(*data.get(), oAutoExposureParams, sensorId, projectorType, CIpcMessage::CURRENT_VERSION_NUMBER);
            }
        }
    }
    else
    {
        ret = eStreamWrongState;
    }
    return ret;

}

CInuError CSensorStreamImp::SetAutoExposureParams(const CAutoExposureParams& iAutoExposureParams, uint16_t iSensorId, EProjectors iProjectorType/* = ePatterns*/)
{
    CInuError ret = eStatusOK;
    if (mState == eStarted)
    {
        shared_ptr<vector<unsigned char>> data(new vector<unsigned char>((char*)&iAutoExposureParams, (char*)&iAutoExposureParams + sizeof(CAutoExposureParams)));
        // Time out is long, since starting and stopping the Sensor Control service may take more time than general command
        CSensorStreamImp::SerializeAutoExposure(*data.get(), iAutoExposureParams, iSensorId, iProjectorType, CIpcMessage::CURRENT_VERSION_NUMBER);
        ret = InvokeServer(CIpcMessage::eSensor, CIpcMessage::eSetAutoExposureParams, BASIC_TIMEOUT * 6, data);
    }
    else
    {
        ret = eStreamWrongState;
    }
    return ret;

}


CInuError InuDev::CSensorStreamImp::GetDeviceTime(uint64_t& oTime) const
{
    CInuError ret = eStatusOK;

    if (mState == eInitialized || mState == eStarted)
    {
        shared_ptr<vector<unsigned char>> data(new vector<unsigned char>());
        ret = InvokeServer(GetServiceType(), CIpcMessage::eGetDeviceTime, BASIC_TIMEOUT * 3, data);
        CSensorStreamImp::DeserializeTime(*data.get(), oTime);
    }
    else
    {
        ret = eStreamWrongState;
    }

    return ret;
}

CInuError CSensorStreamImp::SetChannelCropping(uint32_t iChannelId, const CCropParams& iCropParams) const
{
    if (mState != eInitialized)
    {
        return eStreamWrongState;
    }

    shared_ptr<vector<unsigned char>>  data(new vector<unsigned char>());
    SerializeCropParams(*data, iChannelId, iCropParams);

    CInuError ret = InvokeServer(GetServiceType(), CIpcMessage::eSensorSetChannelCropping, BASIC_TIMEOUT * 3, data);
    return ret;
}

InuDev::CInuError InuDev::CSensorStreamImp::StartFDK(const std::string& iFdkNodeName) const
{
    CInuError ret = eStatusOK;
    if (mState == eStarted)
    {
        shared_ptr<vector<unsigned char>>  data(new vector<unsigned char>());
        data->assign(iFdkNodeName.begin(), iFdkNodeName.end());
        ret = InvokeServer(GetServiceType(), CIpcMessage::eSensorStartFDK, LONG_TIMEOUT, data);
    }
    else
    {
        ret = eStreamWrongState;
    }
    return ret;
}

InuDev::CInuError InuDev::CSensorStreamImp::StopFDK(const std::string& iFdkNodeName) const
{
    CInuError ret = eStatusOK;
    if (mState == eStarted)
    {
        shared_ptr<vector<unsigned char>>  data(new vector<unsigned char>());
        data->assign(iFdkNodeName.begin(), iFdkNodeName.end());
        ret = InvokeServer(GetServiceType(), CIpcMessage::eSensorStopFDK, LONG_TIMEOUT, data);
    }
    else
    {
        ret = eStreamWrongState;
    }
    return ret;
}

InuDev::CInuError InuDev::CSensorStreamImp::ControlFDK(const unsigned char* iControlCommandBuffer, uint32_t iControlCommandBufferLen, const std::string& iFdkNodeName) const
{
    if (mState != eStarted)
    {
        return eStreamWrongState;
    }

    shared_ptr<vector<unsigned char>>  data(new vector<unsigned char>());
    SerializeFdkControlCommandBuffer(*data, iControlCommandBuffer, iControlCommandBufferLen, iFdkNodeName);

    CInuError ret = InvokeServer(GetServiceType(), CIpcMessage::eSensorControlFDK, BASIC_TIMEOUT * 3, data);
    return ret;

}


InuDev::CInuError InuDev::CSensorStreamImp::SetChannelDimensions(uint32_t iChannelID, const CChannelDimensions& iChannelDimensions) const
{
    if (mState != eInitialized)
    {
        return eStreamWrongState;
    }

    shared_ptr<vector<unsigned char>>  data(new vector<unsigned char>());
    SerializeChannelDimensions(*data, iChannelID, iChannelDimensions);

    CInuError ret = InvokeServer(GetServiceType(), CIpcMessage::eSensorSetChannelDimensions, BASIC_TIMEOUT * 3, data);
    return ret;

}

InuDev::CInuError InuDev::CSensorStreamImp::StartNode(const std::string& iNodeName, bool iRecursive)
{
    shared_ptr<vector<unsigned char>>  data(new vector<unsigned char>());

    data->resize(sizeof(uint32_t) + iNodeName.length() + 1);
    uint32_t tmpNodeNameLength = (uint32_t)iNodeName.length();
    char* place = COPY_TO_PLACE(tmpNodeNameLength, &(*data)[0]);
    if (tmpNodeNameLength > 0)
    {
        InuCommon::COsUtilities::memcpy(place, tmpNodeNameLength, iNodeName.c_str(), tmpNodeNameLength);
    }
    *(place + tmpNodeNameLength) = iRecursive;

    CInuError ret = InvokeServer(GetServiceType(), CIpcMessage::eStartNode, BASIC_TIMEOUT * 3, data);

    return ret;
}

InuDev::CInuError InuDev::CSensorStreamImp::StopNode(const std::string& iNodeName, bool iRecursive)
{
    shared_ptr<vector<unsigned char>>  data(new vector<unsigned char>());

    data->resize(sizeof(uint32_t) + iNodeName.length() +1);
    uint32_t tmpNodeNameLength = (uint32_t)iNodeName.length();
    char* place = COPY_TO_PLACE(tmpNodeNameLength, &(*data)[0]);
    if (tmpNodeNameLength > 0)
    {
        InuCommon::COsUtilities::memcpy(place, tmpNodeNameLength, iNodeName.c_str(), tmpNodeNameLength);
    }
    *(place + tmpNodeNameLength) = iRecursive;

    CInuError ret = InvokeServer(GetServiceType(), CIpcMessage::eStopNode, BASIC_TIMEOUT * 3, data);

    return ret;
}



InuDev::CInuError InuDev::CSensorStreamImp::StartComplex()
{
    shared_ptr<vector<unsigned char>>  data(new vector<unsigned char>());
    CInuError ret = InvokeServer(GetServiceType(), CIpcMessage::eStartComplex, BASIC_TIMEOUT * 3, data);

    return ret;
}

// configure the trigger, can be called only before graph was finalize
CInuError InuDev::CSensorStreamImp::ConfigurePWM(uint32_t iPwmId, uint32_t iTriggersPerSecond, uint32_t iTriggerLengthUs)
{
    if (mState != eInitialized)
    {
        return eStreamWrongState;
    }

    shared_ptr<vector<unsigned char>>  data(new vector<unsigned char>());
    SerializeConfigurePWM(*data, iPwmId, iTriggersPerSecond, iTriggerLengthUs);

    CInuError ret = InvokeServer(GetServiceType(), CIpcMessage::eConfigurePWM, BASIC_TIMEOUT * 3, data);
    return ret;
}

// start/ stop pwm, can be called only after graph finalize & before graph delete
CInuError InuDev::CSensorStreamImp::StartPWM(uint32_t iPwmId)
{
    if (mState != eStarted)
    {
        return eStreamWrongState;
    }

    shared_ptr<vector<unsigned char>>  data(new vector<unsigned char>());
    SerializeStartPWM(*data, iPwmId);

    CInuError ret = InvokeServer(GetServiceType(), CIpcMessage::eStartPWM, BASIC_TIMEOUT * 3, data);
    return ret;
}

CInuError InuDev::CSensorStreamImp::StopPWM(uint32_t iPwmId)
{
    if (mState != eStarted)
    {
        return eStreamWrongState;
    }

    shared_ptr<vector<unsigned char>>  data(new vector<unsigned char>());
    SerializeStopPWM(*data, iPwmId);

    CInuError ret = InvokeServer(GetServiceType(), CIpcMessage::eStopPWM, BASIC_TIMEOUT * 3, data);
    return ret;
}

void InuDev::CSensorStreamImp::SerializeChannelDimensions(std::vector<InuDev::byte>& oBuffer, uint32_t iChannelID, const CChannelDimensions& iParams)
{
    oBuffer.resize(sizeof(uint32_t) + sizeof(CChannelDimensions));

    char* place = COPY_TO_PLACE(iChannelID, &oBuffer[0]);
    place = COPY_TO_PLACE(iParams, place);
}

bool InuDev::CSensorStreamImp::DeserializeChannelDimensions(const std::vector<InuDev::byte>& iBuffer, uint32_t &oChannelID, CChannelDimensions& oParams)
{
    bool result = true;
    size_t pos = 0;

    result = result && CopyFromBuffer(iBuffer, pos, sizeof(uint32_t), &oChannelID);
    result = result && CopyFromBuffer(iBuffer, pos, sizeof(CChannelDimensions), &oParams);

    return result;

}

void InuDev::CSensorStreamImp::Serialize(std::vector<InuDev::byte>& oBuffer, uint32_t iChannelID, uint32_t iWidth, uint32_t iHeight, bool iKeepRatio)
{
    oBuffer.resize(4 * sizeof(uint32_t));

    char* place = COPY_TO_PLACE(iChannelID, &oBuffer[0]);
    place = COPY_TO_PLACE(iWidth, place);
    place = COPY_TO_PLACE(iHeight, place);
    uint32_t keepRatio = (uint32_t)iKeepRatio;
    place = COPY_TO_PLACE(keepRatio, place);
}

bool InuDev::CSensorStreamImp::Deserialize(const std::vector<InuDev::byte>& iBuffer, uint32_t &oChannelID, uint32_t& oWidth, uint32_t& oHeight, bool& oKeepRatio)
{
    bool result = true;
    size_t pos = 0;
    uint32_t keepRatio = 0;

    result = result && CopyFromBuffer(iBuffer, pos, sizeof(uint32_t), &oChannelID);
    result = result && CopyFromBuffer(iBuffer, pos, sizeof(uint32_t), &oWidth);
    result = result && CopyFromBuffer(iBuffer, pos, sizeof(uint32_t), &oHeight);
    result = result && CopyFromBuffer(iBuffer, pos, sizeof(uint32_t), &keepRatio);
    oKeepRatio = (keepRatio != 0);

    return result;

}

void CSensorStreamImp::SerializeSensorTemperatureParams(std::vector<InuDev::byte>& oBuffer, const CSensorTemperatureParams& iParams)
{
    oBuffer.resize(sizeof(CSensorTemperatureParams) + sizeof(uint32_t));
    char* place = COPY_TO_PLACE(iParams.mSensorType, &oBuffer[0]);
    place = COPY_TO_PLACE(iParams.mTemperature, place);

}

bool CSensorStreamImp::DeserializeSensorTemperatureParams(const std::vector<InuDev::byte>& iBuffer, CSensorTemperatureParams& oParams)
{
    bool result = true;
    size_t pos = 0;

    result = result && CopyFromBuffer(iBuffer, pos, sizeof(oParams.mSensorType), &oParams.mSensorType);
    result = result && CopyFromBuffer(iBuffer, pos, sizeof(oParams.mTemperature), &oParams.mTemperature);
    return result;
}

void CSensorStreamImp::SerializeSensorRegisterParams(std::vector<InuDev::byte>& oBuffer, const CSensorRegisterParams& iParams)
{
    uint32_t fileNameSize = (uint32_t)iParams.mFileName.size();
    oBuffer.resize(sizeof(CSensorRegisterParams) + sizeof(uint32_t) + fileNameSize);

    char* place = COPY_TO_PLACE(iParams.mAddress, &oBuffer[0]);
    place = COPY_TO_PLACE(iParams.mData, place);
    place = COPY_TO_PLACE(iParams.mSensorNumber, place);
    place = COPY_TO_PLACE(iParams.mSize, place);
    place = COPY_TO_PLACE(iParams.mVerify,place);


    place = COPY_TO_PLACE(fileNameSize,place);
    if (fileNameSize > 0)
    {
        InuCommon::COsUtilities::memcpy(place, fileNameSize , iParams.mFileName.c_str(), fileNameSize);
    }
}

bool CSensorStreamImp::DeserializeSensorRegisterParams(const std::vector<InuDev::byte>& iBuffer, CSensorRegisterParams& oParams)
{
    bool result = true;
    size_t pos = 0;

    result = result && CopyFromBuffer(iBuffer, pos, sizeof(oParams.mAddress), &oParams.mAddress);
    result = result && CopyFromBuffer(iBuffer, pos, sizeof(oParams.mData), &oParams.mData);
    result = result && CopyFromBuffer(iBuffer, pos, sizeof(oParams.mSensorNumber), &oParams.mSensorNumber);
    result = result && CopyFromBuffer(iBuffer, pos, sizeof(oParams.mSize), &oParams.mSize);
    result = result && CopyFromBuffer(iBuffer, pos, sizeof(oParams.mVerify), &oParams.mVerify);

    uint32_t fileNameSize = 0;
    result = result && CopyFromBuffer(iBuffer, pos, sizeof(fileNameSize), &fileNameSize);

    if (fileNameSize > 0 && (iBuffer.size() - pos > fileNameSize))
    {
        oParams.mFileName = std::string((char*)(&iBuffer[pos]), fileNameSize);
    }

    return result;
}

CInuError CSensorStreamImp::SerializeCalibrationDir(std::vector<unsigned char>& oSerialized, const std::string& iCalibrationDirName, bool iRemote)
{
    if (!iCalibrationDirName.empty())
    {
        if (iRemote) 
        {
            std::string fileName;
            auto retCode = InuCommon::CCalibrationTablesUtilities::Compress(iCalibrationDirName, oSerialized, fileName);
            if (retCode != InuCommon::CCalibrationTablesUtilities::eOK)
            {
                RETURN_EXCEPT_STREAMS_ARGS(eCompressionError, "Failed to compress calirbation folde, error: " + std::to_string(retCode));
            }
        }
        else
        {
            uint32_t calibFileNameSize = uint32_t(iCalibrationDirName.size());
            oSerialized.resize(calibFileNameSize);
            InuCommon::COsUtilities::memcpy(&oSerialized[0], iCalibrationDirName.size(), iCalibrationDirName.c_str(), iCalibrationDirName.size());
        }
    }

    return eStatusOK;
}

CInuError CSensorStreamImp::DeSerializeCalibrationDir(std::string& ioCalibrationDirName, 
    const char* iBuffer, uint32_t iBufferSize, const std::string& iSensorID, bool iRemote)
{
    auto destinationFolder(ioCalibrationDirName);
    if (iRemote)
    {
        auto retCode = InuCommon::CCalibrationTablesUtilities::Decompress(ioCalibrationDirName, iBuffer, iBufferSize, iSensorID, std::numeric_limits<uint64_t>::max(), InuCommon::COsUtilities::GetTempFolder());
        if (retCode != InuCommon::CCalibrationTablesUtilities::eOK)
        {
            RETURN_EXCEPT_STREAMS_ARGS(eDecompressionError, "Failed to decompress calirbation folde, error: " + std::to_string(retCode));
        }
    }
    else
    {
        ioCalibrationDirName = std::string(iBuffer, iBufferSize);
    }

    if (!destinationFolder.empty())
    {
        boost::filesystem::path dest(destinationFolder);
        dest /= boost::filesystem::path(ioCalibrationDirName).leaf();

        if (ioCalibrationDirName != dest.string())
        {
            // If both source and dest are the same there is nothing to do 

            boost::system::error_code errBoost;
            if (boost::filesystem::exists(dest, errBoost))
            {
                boost::filesystem::remove_all(dest, errBoost);
                if (errBoost.value() != boost::system::errc::success)
                {
                    RETURN_EXCEPT_STREAMS_ARGS(eCalibrationDataLoad, "Failed to copy calibration folder to: " + destinationFolder);
                }
            }

            if (!InuCommon::CCalibrationTablesUtilities::CopyCalibrationDir(ioCalibrationDirName, dest))
            {
                RETURN_EXCEPT_STREAMS_ARGS(eCalibrationDataLoad, "Failed to copy calibration folder to: " + destinationFolder);
            }

            ioCalibrationDirName = dest.string();
        }
    }

    return eStatusOK;
}

CInuError CSensorStreamImp::SerializeInitParamsCommon(std::vector<InuDev::byte>& oBuffer, const CDeviceParamsImp& iParams, const CCnnLoadParams& iCnnLoadParams, ECameraName iSensorName, const uint32_t iVersionNumber, bool iRemote)
{
    uint32_t simulaitonDirNameSize = (uint32_t)iParams.mSimulationInputFolder.size();
    uint32_t bootPathSize = (uint32_t)iParams.mBootPath.size();
    uint32_t GraphXmlPathSize = (uint32_t)iParams.GraphXmlPath.size();
    uint32_t YamlPathPathSize = (uint32_t)iParams.ComplexGraphYamlPath.size();
    uint32_t UartPortNameSize = (uint32_t)iParams.UartPortName.size();
    uint32_t hwGraphXmlPathSize = (uint32_t)iParams.mHwGraphXmlPath.size();
    size_t dpeParamsSize = sizeof(uint32_t);

    std::vector<unsigned char> serializedCalibrationDir;
    auto retCode = SerializeCalibrationDir(serializedCalibrationDir, iParams.mCalibrationDirName, iRemote);
    if (retCode != eOK)
    {
        return retCode;
    }

    bool deprecatedPlaceholderBool = false;
    uint32_t deprecatedIntPlaceholderInt = 0;
    bool deprecatedIntPlaceholderBool = 0;
    size_t bufferSize = 13 * sizeof(uint32_t) + // all 13 ints for params + enums
        serializedCalibrationDir.size() +
        simulaitonDirNameSize +
        bootPathSize +
        GraphXmlPathSize +
        hwGraphXmlPathSize +
        dpeParamsSize +
		YamlPathPathSize +
        UartPortNameSize +

        5 * sizeof(deprecatedIntPlaceholderInt) + // deprecated int flags for backward compatibility
        2 * sizeof(deprecatedPlaceholderBool) + // deprecated bool flags for backward compatibility
        7 * sizeof(uint32_t) + // length of strings
        4 * sizeof(uint32_t); // size of booleans


    oBuffer.resize(bufferSize);

    char* place = COPY_TO_PLACE(CIpcMessage::CURRENT_VERSION_NUMBER, &oBuffer[0]);
    place = COPY_TO_PLACE(deprecatedIntPlaceholderInt, place); // deprecated flags for backward compatibility
    place = COPY_TO_PLACE(iParams.mIsSimulationMode, place);
    place = COPY_TO_PLACE(deprecatedPlaceholderBool, place);
    place = COPY_TO_PLACE(deprecatedIntPlaceholderInt, place);
    place = COPY_TO_PLACE(deprecatedIntPlaceholderInt, place);
    place = COPY_TO_PLACE(deprecatedIntPlaceholderInt, place);
    place = COPY_TO_PLACE(iParams.FPS, place);
    place = COPY_TO_PLACE(iParams.SensorRes, place);

    /*****************for injection**********************/
    unsigned int  temp(0);
    place = COPY_TO_PLACE(temp, place);// deprecated int flags for backward compatibility
    place = COPY_TO_PLACE(temp, place);// deprecated int flags for backward compatibility
    place = COPY_TO_PLACE(deprecatedIntPlaceholderInt, place);
    place = COPY_TO_PLACE(deprecatedPlaceholderBool, place);

    // result =  result && CopyFromBuffer(iBuffer, pos, sizeof(mode), &mode);
    place = COPY_TO_PLACE(deprecatedIntPlaceholderInt, place);

    /// \brief    if it is not empty then calibration data is loaded from this directory
    uint32_t serializedCalibrationDirSize = uint32_t(serializedCalibrationDir.size());
    place = COPY_TO_PLACE(serializedCalibrationDirSize, place);
    if (serializedCalibrationDir.size() > 0)
    {
        InuCommon::COsUtilities::memcpy(place, serializedCalibrationDirSize, &serializedCalibrationDir[0], serializedCalibrationDirSize);
        place += serializedCalibrationDir.size();
    }

    place = COPY_TO_PLACE(simulaitonDirNameSize, place);
    if (simulaitonDirNameSize > 0)
    {
        InuCommon::COsUtilities::memcpy(place, simulaitonDirNameSize, iParams.mSimulationInputFolder.c_str(), simulaitonDirNameSize);
        place += simulaitonDirNameSize;
    }
    place = COPY_TO_PLACE(deprecatedIntPlaceholderInt, place);// deprecated flags for backward compatiability
    place = COPY_TO_PLACE(deprecatedIntPlaceholderInt, place);// deprecated flags for backward compatiability
    place = COPY_TO_PLACE(deprecatedIntPlaceholderInt, place);// deprecated flags for backward compatibility

    uint32_t injType = iParams.mInjectionType;
    place = COPY_TO_PLACE(injType, place);

    uint32_t sensorName = iSensorName;
    place = COPY_TO_PLACE(sensorName, place);

    place = COPY_TO_PLACE(iParams.mStructType, place);

    place = COPY_TO_PLACE(deprecatedIntPlaceholderBool, place);

    place = COPY_TO_PLACE(iParams.mIsCalibrationMode, place);
    place = COPY_TO_PLACE(bootPathSize, place);
    if (bootPathSize > 0)
    {
        InuCommon::COsUtilities::memcpy(place, bootPathSize, iParams.mBootPath.c_str(), bootPathSize);
        place += bootPathSize;
    }

    place = COPY_TO_PLACE(GraphXmlPathSize, place);
    if (GraphXmlPathSize > 0)
    {
        InuCommon::COsUtilities::memcpy(place, GraphXmlPathSize, iParams.GraphXmlPath.c_str(), GraphXmlPathSize);
        place += GraphXmlPathSize;
    }

    place = COPY_TO_PLACE(hwGraphXmlPathSize, place);
    if (hwGraphXmlPathSize > 0)
    {
        InuCommon::COsUtilities::memcpy(place, hwGraphXmlPathSize, iParams.mHwGraphXmlPath.c_str(), hwGraphXmlPathSize);
        place += hwGraphXmlPathSize;
    }

    uint32_t vecSize = 0;
    place = COPY_TO_PLACE(vecSize, place);

    place = SerializeLoadCnnNetworkParams(oBuffer, iCnnLoadParams, place - (char*)&oBuffer[0]);

    place = COPY_TO_PLACE(UartPortNameSize, place);
    if (UartPortNameSize > 0)
    {
        InuCommon::COsUtilities::memcpy(place, UartPortNameSize, iParams.UartPortName.c_str(), UartPortNameSize);
        place += UartPortNameSize;
    }

    place = COPY_TO_PLACE(YamlPathPathSize, place);
    if (YamlPathPathSize > 0)
    {
        InuCommon::COsUtilities::memcpy(place, YamlPathPathSize, iParams.ComplexGraphYamlPath.c_str(), YamlPathPathSize);
        place += YamlPathPathSize;
    }

    uint32_t ccdMode = iParams.mGenerateCCD;
    place = COPY_TO_PLACE(ccdMode, place);

    return eStatusOK;
}

bool CSensorStreamImp::DeserializeInitParamsCommon(const std::vector<InuDev::byte>& iBuffer, CDeviceParamsImp& oParams, CCnnLoadParams& oCnnLoadParams, ECameraName& iSensorName, const uint32_t iVersionNumber, const std::string& iSensorID, bool iRemote)
{
    size_t pos = 0;

    uint32_t versionNumber = 0;
    bool result = CopyFromBuffer(iBuffer, pos, sizeof(versionNumber), &versionNumber);

    // The second condition is required because the bypass in previous versions was not initialized to 0
    if ((versionNumber < 6) || (versionNumber > 0xFFFF))
    {
        pos = 0;
    }

    bool deprecatedPlaceholderBool = false;
    uint32_t deprecatedIntPlaceholderInt = 0;

    result = result && CopyFromBuffer(iBuffer, pos, sizeof(deprecatedIntPlaceholderInt), &deprecatedIntPlaceholderInt);
    result = result && CopyFromBuffer(iBuffer, pos, sizeof(oParams.mIsSimulationMode), &oParams.mIsSimulationMode);
    result = result && CopyFromBuffer(iBuffer, pos, sizeof(deprecatedPlaceholderBool), &deprecatedPlaceholderBool);
    result = result && CopyFromBuffer(iBuffer, pos, sizeof(deprecatedIntPlaceholderInt), &deprecatedIntPlaceholderInt);
    result = result && CopyFromBuffer(iBuffer, pos, sizeof(deprecatedIntPlaceholderInt), &deprecatedIntPlaceholderInt);
    result = result && CopyFromBuffer(iBuffer, pos, sizeof(deprecatedIntPlaceholderInt), &deprecatedIntPlaceholderInt);
    result = result && CopyFromBuffer(iBuffer, pos, sizeof(oParams.FPS), &oParams.FPS);
    result = result && CopyFromBuffer(iBuffer, pos, sizeof(oParams.SensorRes), &oParams.SensorRes);

    unsigned int  temp(0);
    result = result && CopyFromBuffer(iBuffer, pos, sizeof(temp), &temp);// deprecated flags for backward compatibility
    result = result && CopyFromBuffer(iBuffer, pos, sizeof(temp), &temp);// deprecated flags for backward compatibility

    result = result && CopyFromBuffer(iBuffer, pos, sizeof(deprecatedIntPlaceholderInt), &deprecatedIntPlaceholderInt);
    result = result && CopyFromBuffer(iBuffer, pos, sizeof(deprecatedPlaceholderBool), &deprecatedPlaceholderBool);

    result = result && CopyFromBuffer(iBuffer, pos, sizeof(deprecatedIntPlaceholderInt), &deprecatedIntPlaceholderInt);

    uint32_t fileNameSize;
    result = result && CopyFromBuffer(iBuffer, pos, sizeof(fileNameSize), &fileNameSize);

    if (result && fileNameSize > 0 && (iBuffer.size() - pos + 1 > fileNameSize))
    {
        DeSerializeCalibrationDir(oParams.mCalibrationDirName, (char*)(&iBuffer[pos]), fileNameSize, iSensorID, iRemote);
        pos += fileNameSize;
    }


    uint32_t dirNameSize = 0;
    result = result && CopyFromBuffer(iBuffer, pos, sizeof(dirNameSize), &dirNameSize);
    if (result && dirNameSize > 0 && (iBuffer.size() - pos + 1 > dirNameSize))
    {
        oParams.mSimulationInputFolder = std::string((char*)(&iBuffer[pos]), dirNameSize);
    }
    pos += dirNameSize;

    result = result && CopyFromBuffer(iBuffer, pos, sizeof(deprecatedIntPlaceholderInt), &deprecatedIntPlaceholderInt);
    result = result && CopyFromBuffer(iBuffer, pos, sizeof(deprecatedIntPlaceholderInt), &deprecatedIntPlaceholderInt);
    result = result && CopyFromBuffer(iBuffer, pos, sizeof(deprecatedIntPlaceholderInt), &deprecatedIntPlaceholderInt);

    uint32_t injType = 0;
    result = result && CopyFromBuffer(iBuffer, pos, sizeof(injType), &injType);
    oParams.mInjectionType = (EInjectionType)injType;

    result = result && CopyFromBuffer(iBuffer, pos, sizeof(iSensorName), &iSensorName);


    result = result && CopyFromBuffer(iBuffer, pos, sizeof(oParams.mStructType), &oParams.mStructType);

    result = result && CopyFromBuffer(iBuffer, pos, sizeof(deprecatedPlaceholderBool), &deprecatedPlaceholderBool);

    result = result && CopyFromBuffer(iBuffer, pos, sizeof(oParams.mIsCalibrationMode), &oParams.mIsCalibrationMode);
    uint32_t bootPathSize = 0;
    result = result && CopyFromBuffer(iBuffer, pos, sizeof(bootPathSize), &bootPathSize);
    if (result && bootPathSize > 0 && (iBuffer.size() - pos + 1 > bootPathSize))
    {
        oParams.mBootPath = std::string((char*)(&iBuffer[pos]), bootPathSize);
    }
    pos += bootPathSize;

    uint32_t GraphXmlPathSize = 0;
    result = result && CopyFromBuffer(iBuffer, pos, sizeof(GraphXmlPathSize), &GraphXmlPathSize);
    if (result && GraphXmlPathSize > 0 && (iBuffer.size() - pos + 1 > GraphXmlPathSize))
    {
        oParams.GraphXmlPath = std::string((char*)(&iBuffer[pos]), GraphXmlPathSize);
    }
    pos += GraphXmlPathSize;


    uint32_t hwGraphXmlPathSize = 0;
    result = result && CopyFromBuffer(iBuffer, pos, sizeof(hwGraphXmlPathSize), &hwGraphXmlPathSize);
    if (result && hwGraphXmlPathSize > 0 && (iBuffer.size() - pos + 1 > hwGraphXmlPathSize))
    {
        oParams.mHwGraphXmlPath = std::string((char*)(&iBuffer[pos]), hwGraphXmlPathSize);
    }
    pos += hwGraphXmlPathSize;

    uint32_t vecSize = 0;
    result = result && CopyFromBuffer(iBuffer, pos, sizeof(vecSize), &vecSize);
    for (uint32_t i = 0; i < vecSize; i++)
    {
        CDpeParams dpeParams;
        uint32_t hwFileNameSize = 0;
        result = result && CopyFromBuffer(iBuffer, pos, sizeof(hwFileNameSize), &hwFileNameSize);
        if (result && hwFileNameSize > 0 && (iBuffer.size() - pos + 1 > hwFileNameSize))
        {
            dpeParams.fileName = std::string((char*)(&iBuffer[pos]), hwFileNameSize);
            pos += hwFileNameSize;
            result = result && CopyFromBuffer(iBuffer, pos, sizeof(dpeParams.frameNum), &dpeParams.frameNum);

//				oParams.VecDpeParams.push_back(dpeParams);
        }
    }

    DeserializeLoadCnnNetworkParams(oCnnLoadParams, iBuffer, pos);

    if (versionNumber > 33)
    {
        uint32_t UartPortNameSize = 0;
        result = result && CopyFromBuffer(iBuffer, pos, sizeof(UartPortNameSize), &UartPortNameSize);
        if (result && UartPortNameSize > 0 && (iBuffer.size() - pos + 1 > UartPortNameSize))
        {
            oParams.UartPortName = std::string((char*)(&iBuffer[pos]), UartPortNameSize);
        }
        pos += UartPortNameSize;
    }

    if (versionNumber > 41)
    {
        uint32_t YamlPathPathSize = 0;
        result = result && CopyFromBuffer(iBuffer, pos, sizeof(YamlPathPathSize), &YamlPathPathSize);
        if (result && YamlPathPathSize > 0 && (iBuffer.size() - pos + 1 > YamlPathPathSize))
        {
            oParams.ComplexGraphYamlPath = std::string((char*)(&iBuffer[pos]), YamlPathPathSize);
        }
        pos += YamlPathPathSize;
    }
	
    if (versionNumber > 47)
    {
        uint32_t ccdMode = 0;
        result = result && CopyFromBuffer(iBuffer, pos, sizeof(ccdMode), &ccdMode);
        oParams.mGenerateCCD = (EGenerateCCD)ccdMode;
    }

    return result;
}

CInuError CSensorStreamImp::SerializeInitParamsExt(std::vector<InuDev::byte>& oBuffer, const CDeviceParamsExt& iParams, const CCnnLoadParams& iCnnLoadParams, ECameraName iSensorName, const uint32_t iVersionNumber, bool iRemote)
{
    CDeviceParamsImp params(iParams);

    return SerializeInitParamsCommon(oBuffer, params, iCnnLoadParams, iSensorName, iVersionNumber, iRemote);
}

bool  CSensorStreamImp::DeserializeInitParamsExt(const std::vector<InuDev::byte>& iBuffer, CDeviceParamsExt& oParams, CCnnLoadParams& oCnnLoadParams, ECameraName& iSensorName, const uint32_t iVersionNumber, const std::string& iSensorID, bool iRemote)
{
    CDeviceParamsImp params(oParams);

    bool result = DeserializeInitParamsCommon(iBuffer, params, oCnnLoadParams, iSensorName, iVersionNumber, iSensorID, iRemote);
    oParams = params;

    return result;
}

void CSensorStreamImp::SerializeSensorControlParams(std::vector<InuDev::byte>& oBuffer, const std::map<uint16_t, CSensorControlParams>& iParams, uint32_t iVersionNumber)
{
    //we have 2 points, for 2 cameras.each one has x,y values.  (so 2 *2 *2) +  1 for size = 9
    uint16_t mapSize = (unsigned short)(iParams.size());
    if (mapSize == 0)
    {
        return;
    }
    oBuffer.resize((sizeof(CSensorControlParams) + 9 * sizeof(uint32_t)) * iParams.size());
    char* place = COPY_TO_PLACE(mapSize, &oBuffer[0]);

    //char* place = COPY_TO_PLACE(iParams.size(), &oBuffer[0]);
    for (auto paramsElem : iParams)
    {
        //unsigned short gainValue = paramsElem.DigitalGain;
        //place = COPY_TO_PLACE(gainValue, &oBuffer[0]);
        place = COPY_TO_PLACE(paramsElem.first, place);
        place = COPY_TO_PLACE(paramsElem.second.DigitalGain, place);
        place = COPY_TO_PLACE(paramsElem.second.ExposureTime, place);
        place = COPY_TO_PLACE(paramsElem.second.AutoControl, place);
        //place = COPY_TO_PLACE(tempInt, place);
        place = COPY_TO_PLACE(paramsElem.second.Params.ROIBottomRight, place);
        place = COPY_TO_PLACE(paramsElem.second.Params.ROITopLeft, place);
        place = COPY_TO_PLACE(paramsElem.second.Params.UseROI, place);

        if (iVersionNumber > 7)
        {
            place = COPY_TO_PLACE(paramsElem.second.AnalogGain, place);
            place = COPY_TO_PLACE(paramsElem.second.DigitalGain, place);
        }

        if (iVersionNumber > 45)
        {
            place = COPY_TO_PLACE(paramsElem.second.IspGain, place);
        }

    }
}

void CSensorStreamImp::SerializeSensorControlParams(std::vector<InuDev::byte>& oBuffer, const CSensorControlParams& iParams, uint16_t& iSensorID, uint32_t iVersionNumber)
{
    oBuffer.resize(sizeof(CSensorControlParams) + 9 * sizeof(uint32_t));

    char* place = COPY_TO_PLACE(iSensorID, &oBuffer[0]);
    place = COPY_TO_PLACE(iParams.DigitalGain, place);
    place = COPY_TO_PLACE(iParams.ExposureTime, place);
    place = COPY_TO_PLACE(iParams.AutoControl, place);
    //place = COPY_TO_PLACE(tempInt, place);
    place = COPY_TO_PLACE(iParams.Params.ROIBottomRight, place);
    place = COPY_TO_PLACE(iParams.Params.ROITopLeft, place);
    place = COPY_TO_PLACE(iParams.Params.UseROI, place);

    if (iVersionNumber > 7)
    {
        place = COPY_TO_PLACE(iParams.AnalogGain, place);
        place = COPY_TO_PLACE(iParams.DigitalGain, place);
    }

    if (iVersionNumber > 45)
    {
        place = COPY_TO_PLACE(iParams.IspGain, place);
    }
}

bool  CSensorStreamImp::DeserializeSensorControlParams(const std::vector<InuDev::byte>& iBuffer, std::map<uint16_t, CSensorControlParams>& ioParams, uint32_t iVersionNumber)
{
    size_t pos = 0;
    unsigned short vectorSize = 0;
    bool result = true;
    ioParams.clear();

    result = result && CopyFromBuffer(iBuffer, pos, sizeof(vectorSize), &vectorSize);

    for (int i = 0 ; i < vectorSize ; i++)
    {
        // serialize sensorID
        uint16_t tempInt;
        result = result && CopyFromBuffer(iBuffer, pos, sizeof(uint16_t), &tempInt);
        CSensorControlParams paramsElem;
        //unsigned short gainValue = 0;
        result = result && CopyFromBuffer(iBuffer, pos, sizeof(paramsElem.DigitalGain), &paramsElem.DigitalGain);

        result = result && CopyFromBuffer(iBuffer, pos, sizeof(paramsElem.ExposureTime), &paramsElem.ExposureTime);
        result = result && CopyFromBuffer(iBuffer, pos, sizeof(paramsElem.AutoControl), &paramsElem.AutoControl);
        result = result && CopyFromBuffer(iBuffer, pos, sizeof(paramsElem.Params.ROIBottomRight), &paramsElem.Params.ROIBottomRight);
        result = result && CopyFromBuffer(iBuffer, pos, sizeof(paramsElem.Params.ROITopLeft), &paramsElem.Params.ROITopLeft);
        result = result && CopyFromBuffer(iBuffer, pos, sizeof(paramsElem.Params.UseROI), &paramsElem.Params.UseROI);

        if (iVersionNumber > 7)
        {
            result = result && CopyFromBuffer(iBuffer, pos, sizeof(paramsElem.AnalogGain), &paramsElem.AnalogGain);
            result = result && CopyFromBuffer(iBuffer, pos, sizeof(paramsElem.DigitalGain), &paramsElem.DigitalGain);
        }
        else
        {
            paramsElem.AnalogGain = 0;
            paramsElem.DigitalGain = 0;
        }

        if (iVersionNumber > 45)
        {
            result = result && CopyFromBuffer(iBuffer, pos, sizeof(paramsElem.IspGain), &paramsElem.IspGain);
        }


        ioParams.insert(std::make_pair(tempInt, paramsElem));
    }
    return result;
}

bool  CSensorStreamImp::DeserializeSensorControlParams(const std::vector<InuDev::byte>& iBuffer, CSensorControlParams& oParams, uint16_t& iSensorID, uint32_t iVersionNumber)
{
    size_t pos = 0;
    bool result = true;
    // deserialize sensorID

    result = result && CopyFromBuffer(iBuffer, pos, sizeof(uint16_t), &iSensorID);
    //CSensorControlParams paramsElem;
    //unsigned short gainValue = 0;
    result = result && CopyFromBuffer(iBuffer, pos, sizeof(oParams.DigitalGain), &oParams.DigitalGain);

    result = result && CopyFromBuffer(iBuffer, pos, sizeof(oParams.ExposureTime), &oParams.ExposureTime);
    result = result && CopyFromBuffer(iBuffer, pos, sizeof(oParams.AutoControl), &oParams.AutoControl);
    result = result && CopyFromBuffer(iBuffer, pos, sizeof(oParams.Params.ROIBottomRight), &oParams.Params.ROIBottomRight);
    result = result && CopyFromBuffer(iBuffer, pos, sizeof(oParams.Params.ROITopLeft), &oParams.Params.ROITopLeft);
    result = result && CopyFromBuffer(iBuffer, pos, sizeof(oParams.Params.UseROI), &oParams.Params.UseROI);

    if (iVersionNumber > 7)
    {
        result = result && CopyFromBuffer(iBuffer, pos, sizeof(oParams.AnalogGain), &oParams.AnalogGain);
        result = result && CopyFromBuffer(iBuffer, pos, sizeof(oParams.DigitalGain), &oParams.DigitalGain);
    }
    else
    {
        oParams.AnalogGain = 0;
        oParams.DigitalGain = 0;
    }

    if (iVersionNumber > 45)
    {
        result = result && CopyFromBuffer(iBuffer, pos, sizeof(oParams.IspGain), &oParams.IspGain);
    }

    return result;
}

bool  CSensorStreamImp::DeserializeAutoExposure(const std::vector<InuDev::byte>& iBuffer,
    CAutoExposureParams&	oParams,
    uint16_t&				oSensorID,
    EProjectors&			oProjectorType,
    uint32_t				iVersionNumber)
{
    size_t pos = 0;
    bool result = true;
    // deserialize sensorID
    result = result && CopyFromBuffer(iBuffer, pos, sizeof(uint16_t), &oSensorID);

    result = result && CopyFromBuffer(iBuffer, pos, sizeof(oParams.NSatMax), &oParams.NSatMax);
    result = result && CopyFromBuffer(iBuffer, pos, sizeof(oParams.GlSat), &oParams.GlSat);
    result = result && CopyFromBuffer(iBuffer, pos, sizeof(oParams.MdMax), &oParams.MdMax);
    result = result && CopyFromBuffer(iBuffer, pos, sizeof(oParams.MdMin), &oParams.MdMin);
    result = result && CopyFromBuffer(iBuffer, pos, sizeof(oParams.ExposureStepResolution), &oParams.ExposureStepResolution);
    result = result && CopyFromBuffer(iBuffer, pos, sizeof(oParams.DeltaSatMax), &oParams.DeltaSatMax);
    result = result && CopyFromBuffer(iBuffer, pos, sizeof(oParams.AggressiveStep), &oParams.AggressiveStep);
    result = result && CopyFromBuffer(iBuffer, pos, sizeof(oParams.NoActivationPeriod), &oParams.NoActivationPeriod);
    result = result && CopyFromBuffer(iBuffer, pos, sizeof(oParams.ExposureMax), &oParams.ExposureMax);
    result = result && CopyFromBuffer(iBuffer, pos, sizeof(oParams.ExposureMin), &oParams.ExposureMin);
    result = result && CopyFromBuffer(iBuffer, pos, sizeof(oParams.Debug), &oParams.Debug);
    result = result && CopyFromBuffer(iBuffer, pos, sizeof(oParams.SnrTarget), &oParams.SnrTarget);
    result = result && CopyFromBuffer(iBuffer, pos, sizeof(oParams.SlopeWeight), &oParams.SlopeWeight);
    result = result && CopyFromBuffer(iBuffer, pos, sizeof(oParams.AlgVersion), &oParams.AlgVersion);

    if (iVersionNumber > 30)
    {
        result = result && CopyFromBuffer(iBuffer, pos, sizeof(oProjectorType), &oProjectorType);
    }

    return result;
}

void CSensorStreamImp::SerializeAutoExposure(std::vector<InuDev::byte>& oBuffer,
    const CAutoExposureParams& iParams,
    uint16_t 	iSensorID,
    EProjectors iProjectorType,
    uint32_t 	iVersionNumber)
{
    oBuffer.resize(sizeof(CAutoExposureParams) + (12 * sizeof(uint32_t) + 2 * sizeof(float)));

    char* place = COPY_TO_PLACE(iSensorID, &oBuffer[0]);
    place = COPY_TO_PLACE(iParams.NSatMax, place);
    place = COPY_TO_PLACE(iParams.GlSat, place);
    place = COPY_TO_PLACE(iParams.MdMax, place);
    place = COPY_TO_PLACE(iParams.MdMin, place);
    place = COPY_TO_PLACE(iParams.ExposureStepResolution, place);
    place = COPY_TO_PLACE(iParams.DeltaSatMax, place);
    place = COPY_TO_PLACE(iParams.AggressiveStep, place);
    place = COPY_TO_PLACE(iParams.NoActivationPeriod, place);
    place = COPY_TO_PLACE(iParams.ExposureMax, place);
    place = COPY_TO_PLACE(iParams.ExposureMin, place);
    place = COPY_TO_PLACE(iParams.Debug, place);
    place = COPY_TO_PLACE(iParams.SnrTarget, place);
    place = COPY_TO_PLACE(iParams.SlopeWeight, place);
    place = COPY_TO_PLACE(iParams.AlgVersion, place);

    if (iVersionNumber > 30)
    {
        place = COPY_TO_PLACE(iProjectorType, place);
    }
}

void CSensorStreamImp::SerializeHwInformation(
    std::vector<InuDev::byte>& oBuffer,
    const std::map<uint32_t, CHwChannel>& iChannels,
    const std::map<uint32_t, CSensorParams>& iSensors,
    const std::map<std::string,
    CInjectorParams>& iInjectors,
    uint32_t iVersionNumber
)
{
    const size_t   buffSize = oBuffer.size();
    const uint16_t mapSize = (uint16_t)(iChannels.size());
    uint32_t newSize(0);
    newSize = sizeof(mapSize);// size of total number of channels
    bool deprecatedIntPlaceholderBool(false);

    for (const auto& channelIter : iChannels)
    {
        newSize += sizeof(EChannelType);//ChannelType
        newSize += sizeof(uint32_t); //ChannelId

        newSize += sizeof(ESensorResolution); //ChannelControlParams::SensorRes
        newSize += sizeof(uint32_t);	// ChannelControlParams::FPS
        if (iVersionNumber > 30)
        {
            newSize += sizeof(uint32_t);	// ChannelControlParams::InterleaveMode
        }

        if (iVersionNumber > 31)
        {
            newSize += sizeof(EImageFormat);		// SelectedImageFormat;
            uint16_t vecSize = (uint16_t)channelIter.second.ChannelControlParams.AvailableImageFormats.size();
            newSize += sizeof(vecSize);
            newSize += vecSize * sizeof(EImageFormat);//AvailableImageFormats
        }

        if (iVersionNumber > 42)
        {
            newSize += sizeof(bool);
            newSize += sizeof(uint32_t);
        }

        newSize += sizeof(bool); //FeaturesTrackingPresentationChannel

        newSize += sizeof(uint16_t); //sensorsMapSize

        uint16_t sensorsMapSize = (uint16_t)(channelIter.second.ChannelSensorsID.size());
        if (sensorsMapSize)
        {
            if (iVersionNumber < 30)
            {
                newSize += sensorsMapSize * sizeof(uint16_t);		// Id;
            }
            else
            {
                newSize += sensorsMapSize * sizeof(uint32_t);		// Id;
            }
            newSize += sensorsMapSize * sizeof(int32_t);		// LensType;
            newSize += sensorsMapSize * sizeof(ESensorModel);	// Model;
            newSize += sensorsMapSize * sizeof(ESensorRole);	//  Role;
            newSize += sensorsMapSize * sizeof(bool);			//SupportHistogram;
        }
        newSize += sizeof(uint16_t); //injectorsMapSize
        uint16_t injectorsMapSize = (uint16_t)(channelIter.second.ChannelInjectorsID.size());
        if (injectorsMapSize)
        {
            for (auto inj : channelIter.second.ChannelInjectorsID)
            {
                newSize += sizeof(uint32_t);				//inj.second->Id;
                newSize += sizeof(uint32_t);				//sizeof inj.second->StreamerName
                newSize += (uint32_t)inj.size();
            }
        }

        if (iVersionNumber > 54)
        {
            newSize += sizeof(uint32_t); //IsFoveationChannel 
        }
    }
    oBuffer.resize(buffSize + newSize);

    char* place = COPY_TO_PLACE(mapSize, &oBuffer[buffSize]);
    for (const auto& channelIter : iChannels)
    {
        if (iVersionNumber > 42)
        {
            EChannelType chType = channelIter.second.ChannelType;
            if (chType == EChannelType::eDepthChannel)
            {
                if (channelIter.second.ChannelControlParams.SelectedImageFormat == eDisparity)
                {
                    chType = EChannelType::eDisparityChannel;
                }
            }
            place = COPY_TO_PLACE(chType, place);
        }
        else
        {
            place = COPY_TO_PLACE(channelIter.second.ChannelType, place);
        }
        place = COPY_TO_PLACE(channelIter.second.ChannelId, place);

        place = COPY_TO_PLACE(channelIter.second.ChannelControlParams.FPS, place);
        place = COPY_TO_PLACE(channelIter.second.ChannelControlParams.SensorRes, place);
        if (iVersionNumber > 30)
        {
            uint32_t interleaveMode = channelIter.second.ChannelControlParams.InterleaveMode;
            place = COPY_TO_PLACE(interleaveMode, place);
        }
        place = COPY_TO_PLACE(deprecatedIntPlaceholderBool, place);
        if (iVersionNumber > 31)
        {
            place = COPY_TO_PLACE(channelIter.second.ChannelControlParams.SelectedImageFormat, place);
            uint16_t vecSize = (uint16_t)channelIter.second.ChannelControlParams.AvailableImageFormats.size();
            place = COPY_TO_PLACE(vecSize, place);
            for (auto format : channelIter.second.ChannelControlParams.AvailableImageFormats)
            {
                place = COPY_TO_PLACE(format, place);
            }
        }

        if (iVersionNumber > 42)
        {
            place = COPY_TO_PLACE(channelIter.second.ChannelControlParams.ActivateRegisteredDepth, place);
            place = COPY_TO_PLACE(channelIter.second.ChannelControlParams.RegisteredDepthChannelID, place);
        }


        uint16_t sensorsMapSize = (uint16_t)(channelIter.second.ChannelSensorsID.size());
        place = COPY_TO_PLACE(sensorsMapSize, place);
        for (auto sensorId : channelIter.second.ChannelSensorsID)
        {
            place = COPY_TO_PLACE(iSensors.at(sensorId).LensType, place);
            if (iVersionNumber < 30)
            {
                uint16_t uint16SensorId = (uint16_t)iSensors.at(sensorId).Id;
                place = COPY_TO_PLACE(uint16SensorId, place);
            }
            else
            {
                place = COPY_TO_PLACE(iSensors.at(sensorId).Id, place);
            }
            place = COPY_TO_PLACE(iSensors.at(sensorId).Model, place);
            place = COPY_TO_PLACE(iSensors.at(sensorId).Role, place);
            place = COPY_TO_PLACE(iSensors.at(sensorId).SupportHistogram, place);
        }

        uint16_t injectorsMapSize = (uint16_t)(channelIter.second.ChannelInjectorsID.size());
        place = COPY_TO_PLACE(injectorsMapSize, place);
        for (auto injectorId : channelIter.second.ChannelInjectorsID)
        {
            place = COPY_TO_PLACE(iInjectors.at(injectorId).Id, place);
            if (iVersionNumber > 25)
            {
                uint32_t strLen = uint32_t(iInjectors.at(injectorId).StreamerName.size());
                place = COPY_TO_PLACE(strLen, place);
                InuCommon::COsUtilities::memcpy(place, strLen, &iInjectors.at(injectorId).StreamerName[0], strLen);
                place += strLen;
            }
        }

        if (iVersionNumber > 54)
        {
            uint32_t foveationSupported = 0;
            foveationSupported = (uint32_t)channelIter.second.IsFoveationChannel;
            place = COPY_TO_PLACE(foveationSupported, place);
        }
    }
}

void InuDev::CSensorStreamImp::SerializeCalibrationData(std::vector<InuDev::byte>& oBuffer, const CCalibrationData& iParams, const uint32_t iVersionNumber)
{
    ostringstream stream;
    //auto kkk = ;
    InuCommon::CCalibrationData2Yaml::Save(*reinterpret_cast<const InuCommon::CCalibrationData*>(&iParams), stream);

    string  tmpString = stream.str();

    oBuffer.insert(oBuffer.begin(), tmpString.begin(), tmpString.end());
    oBuffer.push_back('\0');
}

bool InuDev::CSensorStreamImp::DeserializeCalibrationData(const std::vector<InuDev::byte>& iBuffer, CCalibrationData& oParams, const uint32_t iVersionNumber)
{
    istringstream stream((char*)(&iBuffer[0]));
    InuCommon::CCalibrationData  tmp;
    InuCommon::CCalibrationData2Yaml::Load(tmp, stream);
    oParams = *reinterpret_cast<InuDev::CCalibrationData*>(&tmp);
    return 0;
}

CInuError InuDev::CSensorStreamImp::GetCalibrationData(std::string& oCalibrationDirName) const
{
    CInuError ret(eStatusOK);
    if ((mState == eInitialized) || (mState == eStarted))
    {
        shared_ptr<vector<unsigned char>>  data(new vector<unsigned char>());
        ret = InvokeServer(CIpcMessage::eSensor, CIpcMessage::eGetCalibrationDirName, BASIC_TIMEOUT * 3, data);
        if (ret == eOK)
        {
            ret = DeSerializeCalibrationDir(oCalibrationDirName, (char*)(&((*data)[0])), uint32_t(data->size()), std::string(), mIpcClientHolder->IsRemoteClient());
        }
    }

    return ret;
}

CInuError InuDev::CSensorStreamImp::GetCalibrationData(CCalibrationData& oOpticalData, uint32_t iChannelId, int iTemperature) const
{
    CInuError ret(eStatusOK);
    if ( (mState == eInitialized) || (mState == eStarted) )
    {
        shared_ptr<vector<unsigned char>>  data(new vector<unsigned char>());
        data->resize(sizeof(uint32_t) + sizeof(uint32_t));
        *(uint32_t*)(&(data->operator[](0))) = iChannelId;
        //data->push_back(InuDev::byte(iCameraName));
        *(int32_t*)(&(data->operator[](sizeof(int32_t)))) = iTemperature;
        ret = InvokeServer(CIpcMessage::eSensor, CIpcMessage::eGetOpticalData, BASIC_TIMEOUT * 3, data);
        if (ret == eOK)
        {
            DeserializeCalibrationData(*data, oOpticalData, CIpcMessage::CURRENT_VERSION_NUMBER);
        }
    }
    else
    {
        ret = eStreamWrongState;
    }

    return ret;
}

CInuError InuDev::CSensorStreamImp::Reset(bool iOnlyStream)  const
{
    CInuError ret(eStatusOK);
    shared_ptr<vector<unsigned char>>  data(new vector<unsigned char>(1));
    data->operator[](0) = iOnlyStream ? '1' : '0';
    ret = InvokeServer(CIpcMessage::eInuSensor, CIpcMessage::eReset, BASIC_TIMEOUT * 3, data);

    return ret;
}

CInuError CSensorStreamImp::SerializeInitParams(std::vector<InuDev::byte>& oBuffer, const CDeviceParams& iParams, const CCnnLoadParams& iCnnLoadParams, ECameraName iSensorName, const uint32_t iVersionNumber, bool iRemote)
{
    CDeviceParamsImp params(iParams);
    params.mStructType = eBase;

    return SerializeInitParamsCommon(oBuffer, params, iCnnLoadParams, iSensorName, iVersionNumber, iRemote);
}

bool  CSensorStreamImp::DeserializeInitParams(const std::vector<InuDev::byte>& iBuffer, CDeviceParams& oParams, CCnnLoadParams& oCnnLoadParams, ECameraName& iSensorName, const uint32_t iVersionNumber, const std::string& iSensorID, bool iRemote)
{
    bool result = true;
    CDeviceParamsImp params(oParams);
    params.mStructType = eBase;

    DeserializeInitParamsCommon(iBuffer, params, oCnnLoadParams, iSensorName,iVersionNumber, iSensorID, iRemote);
    oParams = params;

    return result;
}

CInuError CSensorStreamImp::LoadCnnNetworks(const CCnnLoadParams& iLoadParams)
{
    CInuError ret = eStatusOK;

    std::vector<unsigned char> bytes;
    SerializeLoadCnnNetworkParams(bytes, iLoadParams);

    shared_ptr<vector<unsigned char>> data(new vector<unsigned char>(bytes));
    ret = InvokeServer(GetServiceType(), CIpcMessage::eLoadNetwork, LONG_TIMEOUT, data);
    return ret;
}

CInuError CSensorStreamImp::ReleaseCnnNetworks(void)
{
    CInuError ret = eStatusOK;
    shared_ptr<vector<unsigned char>> data;
    ret = InvokeServer(GetServiceType(), CIpcMessage::eReleaseNetworks, LONG_TIMEOUT, data);
    return ret;
}

CInuError CSensorStreamImp::DeserializeLoadCnnNetworkParams(CCnnLoadParams& iParams, const std::vector<InuDev::byte>& iBuffer, size_t& iPos)
{

    uint32_t versionNumber(0);
    bool result = CopyFromBuffer(iBuffer, iPos, sizeof(versionNumber), &versionNumber);

    uint32_t strLen(0);
    result = result && CopyFromBuffer(iBuffer, iPos, sizeof(strLen), &strLen);
    iParams.NetworkID.resize(strLen);
    result = result && CopyFromBuffer(iBuffer, iPos, strLen, &(iParams.NetworkID[0]));

    result = result && CopyFromBuffer(iBuffer, iPos, sizeof(strLen), &strLen);
    iParams.NetworkFilename.resize(strLen);
    result = result && CopyFromBuffer(iBuffer, iPos, strLen, &(iParams.NetworkFilename[0]));

    result = result && CopyFromBuffer(iBuffer, iPos, sizeof(iParams.CnnNetworkEngineType), &iParams.CnnNetworkEngineType);
    result = result && CopyFromBuffer(iBuffer, iPos, sizeof(iParams.CnnInputImageRawScale), &iParams.CnnInputImageRawScale);
    result = result && CopyFromBuffer(iBuffer, iPos, sizeof(iParams.CnnChannelSwap), &iParams.CnnChannelSwap);
    result = result && CopyFromBuffer(iBuffer, iPos, sizeof(iParams.CnnResultsFormat), &iParams.CnnResultsFormat);
    result = result && CopyFromBuffer(iBuffer, iPos, sizeof(iParams.CnnNetType), &iParams.CnnNetType);
    result = result && CopyFromBuffer(iBuffer, iPos, sizeof(iParams.BitAccuracy), &iParams.BitAccuracy);
    result = result && CopyFromBuffer(iBuffer, iPos, sizeof(iParams.DdrWorkspaceSize), &iParams.DdrWorkspaceSize);
    result = result && CopyFromBuffer(iBuffer, iPos, sizeof(iParams.InternalWorkspaceSize), &iParams.InternalWorkspaceSize);
    result = result && CopyFromBuffer(iBuffer, iPos, sizeof(iParams.Version), &iParams.Version);
    result = result && CopyFromBuffer(iBuffer, iPos, sizeof(iParams.PipeDepth), &iParams.PipeDepth);
    result = result && CopyFromBuffer(iBuffer, iPos, sizeof(iParams.ProcesssingFlags), &iParams.ProcesssingFlags);

    return result ? eStatusOK : eSerializationException;
}

char* CSensorStreamImp::SerializeLoadCnnNetworkParams(std::vector<InuDev::byte>& oBuffer, const CCnnLoadParams& oParams, size_t iPos)
{
    size_t pos = oBuffer.size();
    if (iPos)
    {
        pos = iPos;
    }


    size_t length(oBuffer.size() +
        sizeof(uint32_t) + // version number
        oParams.NetworkID.size() + sizeof(uint32_t) + // Network Id
        oParams.NetworkFilename.size() + sizeof(uint32_t) + // Network Path
        sizeof(uint32_t) + // CnnNetworkEngineType
        sizeof(uint32_t) + // CnnInputImageRawScale
        sizeof(uint32_t) + // CnnChannelSwap
        sizeof(uint32_t) + // CnnResultsFormat
        sizeof(CCnnLoadParams::ECnnNetType) + // CnnNetType
        sizeof(CCnnLoadParams::ECNNBitAccuracy) + // BitAccuracy
        sizeof(uint32_t) + // DdrWorkspaceSize
        sizeof(uint32_t) + // InternalWorkspaceSize
        sizeof(CCnnLoadParams::ECnnVersion) +// Version
        sizeof(uint32_t) +// PipeDepth
        sizeof(uint32_t) // ProcessingFlags
        );


    oBuffer.resize(length);

    char* place = COPY_TO_PLACE(CIpcMessage::CURRENT_VERSION_NUMBER, &oBuffer[pos]);

    uint32_t strLen(uint32_t(oParams.NetworkID.size()));
    place = COPY_TO_PLACE(strLen, place);
    InuCommon::COsUtilities::memcpy(place, strLen, &oParams.NetworkID[0], strLen);
    place += strLen;

    strLen = uint32_t(oParams.NetworkFilename.size());
    place = COPY_TO_PLACE(strLen, place);
    InuCommon::COsUtilities::memcpy(place, strLen, &oParams.NetworkFilename[0], strLen);
    place += strLen;

    place = COPY_TO_PLACE(oParams.CnnNetworkEngineType, place);
    place = COPY_TO_PLACE(oParams.CnnInputImageRawScale, place);
    place = COPY_TO_PLACE(oParams.CnnChannelSwap, place);
    place = COPY_TO_PLACE(oParams.CnnResultsFormat, place);
    place = COPY_TO_PLACE(oParams.CnnNetType, place);
    place = COPY_TO_PLACE(oParams.BitAccuracy, place);
    place = COPY_TO_PLACE(oParams.DdrWorkspaceSize, place);
    place = COPY_TO_PLACE(oParams.InternalWorkspaceSize, place);
    place = COPY_TO_PLACE(oParams.Version, place);
    place = COPY_TO_PLACE(oParams.PipeDepth, place);
    place = COPY_TO_PLACE(oParams.ProcesssingFlags, place);

    return place;
}

CInuError CSensorStreamImp::DeserializeChangeActiveCalibrationPath(std::string& iCalibrationPath, const std::vector<InuDev::byte>& iBuffer, size_t& iPos)
{
    bool result = true;
    uint32_t strLen(0);
    iCalibrationPath.clear();

    
    result = result && CopyFromBuffer(iBuffer, iPos, sizeof(strLen), &strLen);
    iCalibrationPath.resize(strLen);
    result = result && CopyFromBuffer(iBuffer, iPos, strLen, &(iCalibrationPath[0]));

    return result ? eStatusOK : eSerializationException;
}

bool CSensorStreamImp::SerializeChangeActiveCalibrationPath(std::vector<InuDev::byte>& oBuffer, std::string& oCalibrationPath, size_t iPos)
{
    oBuffer.resize(oCalibrationPath.length() + sizeof(uint32_t) + sizeof(uint64_t));

    uint32_t size = uint32_t(oCalibrationPath.size());
    char* place = COPY_TO_PLACE(size, &oBuffer[0]);
    if (size > 0)
    {
        InuCommon::COsUtilities::memcpy(place, size, &oCalibrationPath[0], size);
        place += size;
    }

    return true;
}

void InuDev::CSensorStreamImp::SerializeTime(std::vector<InuDev::byte>& oBuffer, const uint64_t& iTime)
{
    oBuffer.resize(sizeof(uint64_t));
    COPY_TO_PLACE(iTime, &oBuffer[0]);
}

bool InuDev::CSensorStreamImp::DeserializeTime(const std::vector<InuDev::byte>& iBuffer, uint64_t& oTime)
{
    size_t pos = 0;
    return CopyFromBuffer(iBuffer, pos, sizeof(uint64_t), &oTime);
}

void InuDev::CSensorStreamImp::SerializeCropParams(std::vector<InuDev::byte>& oBuffer, uint32_t iChannelID, const CCropParams& iParams)
{
    oBuffer.resize(sizeof(uint32_t) + sizeof(CChannelDimensions));

    char* place = COPY_TO_PLACE(iChannelID, &oBuffer[0]);
    place = COPY_TO_PLACE(iParams, place);
}

bool InuDev::CSensorStreamImp::DeserializeCropParams(const std::vector<InuDev::byte>& iBuffer, uint32_t &oChannelID, CCropParams& oParams)
{
    bool result = true;
    size_t pos = 0;

    result = result && CopyFromBuffer(iBuffer, pos, sizeof(uint32_t), &oChannelID);
    result = result && CopyFromBuffer(iBuffer, pos, sizeof(CCropParams), &oParams);

    return result;

}

void CSensorStreamImp::SerializeChannelControlParams(std::vector<InuDev::byte>& oBuffer, const std::map<uint32_t, CChannelControlParams>& iParams, const uint32_t iVersionNumber)
{
    const uint32_t buffSize = uint32_t(oBuffer.size());
    uint16_t mapSize = (uint32_t)(iParams.size());
    uint32_t newSize = buffSize + sizeof(mapSize);


    for (auto& param : iParams)
    {
        newSize += sizeof(uint32_t);
        newSize += sizeof(ESensorResolution);	// SensorRes;
        newSize += sizeof(uint32_t);			// FPS;
        newSize += sizeof(uint32_t);			// ChunkSize;
        newSize += sizeof(EInterleaveMode);		// InterleaveMode;
        newSize += sizeof(EImageFormat);		// SelectedImageFormat;
        uint16_t vecSize = (uint16_t)param.second.AvailableImageFormats.size();
        newSize += sizeof(vecSize);
        newSize += vecSize * sizeof(EImageFormat);//AvailableImageFormats
        newSize += sizeof(bool);//AvailableImageFormats
        newSize += sizeof(int32_t);//AvailableImageFormats
    }
    oBuffer.resize(newSize);

    char* place = COPY_TO_PLACE(mapSize, &oBuffer[buffSize]);
    for (auto &param : iParams)
    {
        place = COPY_TO_PLACE(param.first, place);
        place = COPY_TO_PLACE(param.second.FPS, place);
        place = COPY_TO_PLACE(param.second.SensorRes, place);
        if (iVersionNumber > 28)
        {
            place = COPY_TO_PLACE(param.second.ChunkSize, place);
        }

        if (iVersionNumber > 30)
        {
            place = COPY_TO_PLACE(param.second.InterleaveMode, place);
        }
        if (iVersionNumber > 31)
        {
            place = COPY_TO_PLACE(param.second.SelectedImageFormat, place);
            uint16_t vecSize = (uint16_t)param.second.AvailableImageFormats.size();
            place = COPY_TO_PLACE(vecSize, place);
            for (auto format : param.second.AvailableImageFormats)
            {
                place = COPY_TO_PLACE(format, place);
            }
        }
        if (iVersionNumber > 42)
        {
            place = COPY_TO_PLACE(param.second.ActivateRegisteredDepth, place);
            place = COPY_TO_PLACE(param.second.RegisteredDepthChannelID, place);
        }

    }
}

bool CSensorStreamImp::DeserializeChannelControlParams(const std::vector<InuDev::byte>& iBuffer, std::map<uint32_t, CChannelControlParams>& oParams, const uint32_t iVersionNumber)
{
    size_t pos = 0;
    return DeserializeChannelControlParams(iBuffer, pos, oParams, iVersionNumber);
}

void CSensorStreamImp::SerializeChannelSize(std::vector<InuDev::byte>& oBuffer, const std::map<uint32_t, CChannelSize>& iChannelsSize)
{
    uint16_t mapSize = (uint16_t)(iChannelsSize.size());

    uint32_t newSize = mapSize*(3 * sizeof(uint32_t)) + sizeof(mapSize);
    oBuffer.resize(newSize);

    char* place = COPY_TO_PLACE(mapSize, &oBuffer[0]);
    for (auto param : iChannelsSize)
    {
        place = COPY_TO_PLACE(param.first, place);
        place = COPY_TO_PLACE(param.second, place);
    }
}

void CSensorStreamImp::SerializeInjectionChannelResolution(std::vector<InuDev::byte>& oBuffer, const std::map<std::string, CChannelSize>& iChannelsSize)
{
    uint16_t mapSize = (uint16_t)(iChannelsSize.size());
    uint32_t newSize = sizeof(mapSize);
    for (auto channelSize : iChannelsSize)
    {
        const uint32_t nameSize = (uint32_t)channelSize.first.size();
        newSize += sizeof(nameSize);
        newSize += (uint32_t)channelSize.first.size();
        newSize += 2*sizeof(uint32_t);
    }

    oBuffer.resize(newSize);

    char*place = COPY_TO_PLACE(mapSize, &oBuffer[0]);
    for (auto channelSize : iChannelsSize)
    {
        const uint32_t nameSize = (uint32_t)channelSize.first.size();
        place = COPY_TO_PLACE(nameSize, place);
        if (nameSize > 0)
        {
            InuCommon::COsUtilities::memcpy(place, nameSize, channelSize.first.c_str(), nameSize);
        }
        place += nameSize;
        place = COPY_TO_PLACE(channelSize.second, place);
    }
}

bool CSensorStreamImp::DeserializeInjectionChannelResolution(const std::vector<InuDev::byte>& iBuffer, std::map<std::string, CChannelSize>& oChannelsSize)
{
    size_t pos = 0;
    uint16_t mapSize = 0;
    bool result = CopyFromBuffer(iBuffer, pos, sizeof(mapSize), &mapSize);

    for (uint16_t i = 0; i < mapSize; i++)
    {
        uint32_t nameSize = 0;
        result = result && CopyFromBuffer(iBuffer, pos, sizeof(nameSize), &nameSize);

        if (nameSize > 0 && (iBuffer.size() - pos > nameSize))
        {
            std::string streamerName = std::string((char*)(&iBuffer[pos]), nameSize);
            pos += nameSize;
            unsigned int width(0), hight(0);
            result = result && CopyFromBuffer(iBuffer, pos, sizeof(unsigned int), &width);
            result = result && CopyFromBuffer(iBuffer, pos, sizeof(unsigned int), &hight);

            oChannelsSize[streamerName].X() = width;
            oChannelsSize[streamerName].Y() = hight;
        }
    }

    return result;
}

bool CSensorStreamImp::DeserializeChannelSize(const std::vector<InuDev::byte>& iBuffer, std::map<uint32_t, CChannelSize>& oChannelsSize)
{
    size_t pos = 0;
    return DeserializeChannelSize(iBuffer, pos, oChannelsSize);
}

bool CSensorStreamImp::DeserializeChannelSize(const std::vector<InuDev::byte>& iBuffer, size_t& ioPos, std::map<uint32_t, CChannelSize>& oChannelsSize)
{
    uint16_t mapSize = 0;
    bool result = CopyFromBuffer(iBuffer, ioPos, sizeof(mapSize), &mapSize);
    if (!result || (mapSize == 0))
    {
        // Empty buffer is also valid
        return true;
    }

    for (uint16_t i = 0; i < mapSize; i++)
    {
        uint32_t channelId(0);
        unsigned int width(0), hight(0);

        result = result && CopyFromBuffer(iBuffer, ioPos, sizeof(uint32_t), &channelId);
        result = result && CopyFromBuffer(iBuffer, ioPos, sizeof(unsigned int), &width);
        result = result && CopyFromBuffer(iBuffer, ioPos, sizeof(unsigned int), &hight);

        oChannelsSize[channelId].X() = width;
        oChannelsSize[channelId].Y() = hight;
    }

    return result;
}

CInuError CSensorStreamImp::SetInjectResolution(const std::string& iStreamerName, const CChannelSize& iChannelSize)
{
    if (mState != eInitialized)
    {
        return eStreamWrongState;
    }

    std::map<std::string, CChannelSize> channelsSize;
    channelsSize[iStreamerName] = iChannelSize;

    shared_ptr<vector<unsigned char>> data(new vector<unsigned char>());
    CSensorStreamImp::SerializeInjectionChannelResolution(*data.get(), channelsSize);

    return InvokeServer(GetServiceType(), CIpcMessage::eSetInjectResolution, LONG_TIMEOUT, data);
}

bool CSensorStreamImp::DeserializeDpeParams(const std::vector<InuDev::byte>& iBuffer, std::vector<CDpeParams>& oVecDpeParams, const uint32_t iVersionNumber)
{
    size_t pos = 0;
    return DeserializeDpeParams(iBuffer, pos, oVecDpeParams, iVersionNumber) != 0;
}

void CSensorStreamImp::SerializeDpeParams(std::vector<InuDev::byte>& oBuffer, const std::vector<CDpeParams>& iParams, const uint32_t iVersionNumber)
{
    size_t buffSize = oBuffer.size();
    uint32_t newSize(sizeof(uint32_t));
    for (const auto& pde : iParams)
    {
        newSize += sizeof(pde.frameNum);
        newSize += sizeof(uint32_t); // string size
        newSize += (uint32_t)pde.fileName.size();
    }
    oBuffer.resize(newSize + buffSize);

    uint32_t vecSize = uint32_t(iParams.size());
    char*place = COPY_TO_PLACE(vecSize, &oBuffer[buffSize]);
    for (const auto& dpe : iParams)
    {
        uint32_t fileSize = uint32_t(dpe.fileName.size());
        place = COPY_TO_PLACE(fileSize, place);
        if (fileSize > 0)
        {
            InuCommon::COsUtilities::memcpy(place, fileSize, dpe.fileName.c_str(), fileSize);
            place += fileSize;
            place = COPY_TO_PLACE(dpe.frameNum, place);
        }
    }
}

void CSensorStreamImp::SerializeInitParams(std::vector<InuDev::byte>& iBuffer, const std::map<uint32_t, CHwChannel>& iChannels, const std::map<uint32_t, CSensorParams>& iSensors, const std::map<std::string, CInjectorParams>& iInjectors, const std::vector<CDpeParams>& iVecDpeParams, uint32_t iVersionNumber)
{
    SerializeHwInformation(iBuffer, iChannels, iSensors, iInjectors, iVersionNumber);
    SerializeDpeParams(iBuffer, iVecDpeParams, iVersionNumber);
}

bool CSensorStreamImp::DeserializeInitParams(const std::vector<InuDev::byte>& iBuffer, CHwInformation& iHWInfo, std::vector<CDpeParams>& oVecDpeParams, uint32_t iVersionNumber)
{
    size_t pos = 0;
    return (CSensorStreamImp::DeserializeHwInformation(iBuffer, pos, iHWInfo, iVersionNumber) &&
        CSensorStreamImp::DeserializeDpeParams(iBuffer, pos, oVecDpeParams, iVersionNumber));
}

void CSensorStreamImp::SerializeROIParams(std::vector<InuDev::byte>& oBuffer, const std::vector<CROIParams>& iHistogramsROIs, uint16_t iSensorID, uint32_t iVersionNumber)
{
    oBuffer.resize(sizeof(CROIParams)* iHistogramsROIs.size() + sizeof(uint32_t) + sizeof(uint16_t));

    char* place = COPY_TO_PLACE(iSensorID, &oBuffer[0]);
    uint32_t numOfHistograms = (uint32_t)iHistogramsROIs.size();
    place = COPY_TO_PLACE(numOfHistograms, place);

    InuCommon::COsUtilities::memcpy(place, sizeof(CROIParams)* iHistogramsROIs.size(), &iHistogramsROIs[0], sizeof(CROIParams)* iHistogramsROIs.size());
}

bool  CSensorStreamImp::DeserializeROIParams(const std::vector<InuDev::byte>& iBuffer, std::vector<CROIParams>& oHistogramsROI, uint16_t& iSensorID, uint32_t iVersionNumber)
{
    size_t pos = 0;
    bool result = true;

    // deserialize sensorID
    result = result && CopyFromBuffer(iBuffer, pos, sizeof(uint16_t), &iSensorID);
    // deserialize number of histograms ROIs
    uint32_t numOfROIs(0);
    result = result && CopyFromBuffer(iBuffer, pos, sizeof(uint32_t), &numOfROIs);
    oHistogramsROI.resize(numOfROIs);
    result = result && CopyFromBuffer(iBuffer, pos, sizeof(CROIParams)*numOfROIs, &oHistogramsROI[0]);

    return result;
}

void CSensorStreamImp::SerializeAternateProjConfig(std::vector<InuDev::byte>& oBuffer,
    bool		iAlternateModeEnable,
    uint32_t	iNumFramesPattern,
    uint32_t	iNumFramesFlood,
    uint32_t	iVersionNumber)
{
    const size_t buffSize = oBuffer.size();
    const size_t newBufSize = buffSize + sizeof(bool)	//AlternateModeEnable
        + sizeof(uint32_t)								//NumFramesPattern
        + sizeof(uint32_t);								//NumFramesFlood

    oBuffer.resize(newBufSize);

    char* place = COPY_TO_PLACE(iAlternateModeEnable, &oBuffer[buffSize]);
    place = COPY_TO_PLACE(iNumFramesPattern, place);
    place = COPY_TO_PLACE(iNumFramesFlood, place);
}


bool CSensorStreamImp::DeserializeAternateProjConfig(const std::vector<InuDev::byte>& iBuffer,
    bool	& oAlternateModeEnable,
    uint32_t& oNumFramesPattern,
    uint32_t& oNumFramesFlood,
    uint32_t iVersionNumber)
{
    size_t pos = 0;
    bool result = true;

    result = result && CopyFromBuffer(iBuffer, pos, sizeof(bool), &oAlternateModeEnable);
    result = result && CopyFromBuffer(iBuffer, pos, sizeof(uint32_t), &oNumFramesPattern);
    result = result && CopyFromBuffer(iBuffer, pos, sizeof(uint32_t), &oNumFramesFlood);

    return result;
}

void CSensorStreamImp::SerializeStartDeviceParamsExt(std::vector<InuDev::byte>& oBuffer, const CStartDeviceParamsExt& iParams, const uint32_t iVersionNumber)
{
    SerializeChannelControlParams(oBuffer, iParams.ChannelControlParam, iVersionNumber);
    SerializeDpeParams(oBuffer, iParams.VecDpeParams, iVersionNumber);
}

bool CSensorStreamImp::DeserializeStartDeviceParamsExt(const std::vector<InuDev::byte>& iBuffer, CStartDeviceParamsExt& oParams, const uint32_t iVersionNumber)
{
    size_t pos = 0;
    return (DeserializeChannelControlParams(iBuffer, pos, oParams.ChannelControlParam, iVersionNumber) &&
            DeserializeDpeParams(iBuffer, pos, oParams.VecDpeParams, iVersionNumber) );
}

bool  CSensorStreamImp::DeserializeChannelControlParams(const std::vector<InuDev::byte>& iBuffer,  size_t& ioPos, std::map<uint32_t, CChannelControlParams>& oParams, uint32_t iVersionNumber)
{
    size_t mapSize(0);
    bool result = CopyFromBuffer(iBuffer, ioPos, sizeof(uint16_t), &mapSize);
    if (!result || !mapSize)
    {
        // Empty buffer is also valid
        return true;
    }

    for (uint16_t i = 0; i < mapSize; i++)
    {
        CChannelControlParams params;
        uint32_t channelId(0);
        result = result && CopyFromBuffer(iBuffer, ioPos, sizeof(uint32_t), &channelId);
        result = result && CopyFromBuffer(iBuffer, ioPos, sizeof(params.FPS), &params.FPS);
        result = result && CopyFromBuffer(iBuffer, ioPos, sizeof(params.SensorRes), &params.SensorRes);
        if (iVersionNumber > 28)
        {
            result = result && CopyFromBuffer(iBuffer, ioPos, sizeof(params.ChunkSize), &params.ChunkSize);
        }

        if (iVersionNumber > 30)
        {
            result = result && CopyFromBuffer(iBuffer, ioPos, sizeof(params.InterleaveMode), &params.InterleaveMode);
        }

        if (iVersionNumber > 31)
        {
            result = result && CopyFromBuffer(iBuffer, ioPos, sizeof(params.SelectedImageFormat), &params.SelectedImageFormat);
            uint16_t vecSize(0);
            result = result && CopyFromBuffer(iBuffer, ioPos, sizeof(vecSize), &vecSize);
            for(uint32_t i = 0; i < vecSize; i++)
            {
                EImageFormat format;
                result = result && CopyFromBuffer(iBuffer, ioPos, sizeof(format), &format);
                params.AvailableImageFormats.push_back(format);
            }
        }

        if (iVersionNumber > 42)
        {
            result = result && CopyFromBuffer(iBuffer, ioPos, sizeof(params.ActivateRegisteredDepth), &params.ActivateRegisteredDepth);
            result = result && CopyFromBuffer(iBuffer, ioPos, sizeof(params.RegisteredDepthChannelID), &params.RegisteredDepthChannelID);
        }
        oParams[channelId] = params;
    }

    return result;
}

bool  CSensorStreamImp::DeserializeDpeParams(const std::vector<InuDev::byte>& iBuffer, size_t& iPos, std::vector<CDpeParams>& oParams, uint32_t iVersionNumber)
{
    size_t pos = iPos;
    uint32_t vecSize = 0;
    bool result = CopyFromBuffer(iBuffer, pos, sizeof(vecSize), &vecSize);
    if (!result || (vecSize == 0))
    {
        // Empty buffer is also valid
        return true;
    }

    for (uint32_t i = 0; i < vecSize; i++)
    {
        CDpeParams dpeParams;
        uint32_t hwFileNameSize = 0;
        result = result && CopyFromBuffer(iBuffer, pos, sizeof(hwFileNameSize), &hwFileNameSize);
        if (result && hwFileNameSize > 0 && (iBuffer.size() - pos + 1 > hwFileNameSize))
        {
            dpeParams.fileName = std::string((char*)(&iBuffer[pos]), hwFileNameSize);
            pos += hwFileNameSize;
            result = result && CopyFromBuffer(iBuffer, pos, sizeof(dpeParams.frameNum), &dpeParams.frameNum);
            oParams.push_back(dpeParams);
        }
    }
    return result;
}

bool  CSensorStreamImp::DeserializeHwInformation(const std::vector<InuDev::byte>& iBuffer, size_t& ioPos, CHwInformation& oHWInfo, uint32_t iVersionNumber)
{
    uint16_t mapSize = 0;
    bool deprecatedIntPlaceholderBool(false);
    bool result = CopyFromBuffer(iBuffer, ioPos, sizeof(mapSize), &mapSize);
    if (!result || (mapSize == 0))
    {
        // Empty buffer is also valid
        return true;
    }

    for (uint16_t i = 0; i < mapSize; i++)
    {
        CHwChannel hwChannel;
        result = result && CopyFromBuffer(iBuffer, ioPos, sizeof(hwChannel.ChannelType), &hwChannel.ChannelType);
        result = result && CopyFromBuffer(iBuffer, ioPos, sizeof(hwChannel.ChannelId), &hwChannel.ChannelId);
        result = result && CopyFromBuffer(iBuffer, ioPos, sizeof(hwChannel.ChannelControlParams.FPS), &hwChannel.ChannelControlParams.FPS);
        result = result && CopyFromBuffer(iBuffer, ioPos, sizeof(hwChannel.ChannelControlParams.SensorRes), &hwChannel.ChannelControlParams.SensorRes);
        result = result && CopyFromBuffer(iBuffer, ioPos, sizeof(uint32_t), &hwChannel.ChannelControlParams.InterleaveMode);
        result = result && CopyFromBuffer(iBuffer, ioPos, sizeof(deprecatedIntPlaceholderBool), &deprecatedIntPlaceholderBool);
        if (iVersionNumber > 31)
        {
            result = result && CopyFromBuffer(iBuffer, ioPos, sizeof(hwChannel.ChannelControlParams.SelectedImageFormat), &hwChannel.ChannelControlParams.SelectedImageFormat);
            uint16_t vecSize(0);
            result = result && CopyFromBuffer(iBuffer, ioPos, sizeof(vecSize), &vecSize);
            for (uint32_t i = 0; i < vecSize; i++)
            {
                EImageFormat format;
                result = result && CopyFromBuffer(iBuffer, ioPos, sizeof(format), &format);
                hwChannel.ChannelControlParams.AvailableImageFormats.push_back(format);
            }
        }
        if (iVersionNumber > 42)
        {
            result = result && CopyFromBuffer(iBuffer, ioPos, sizeof(hwChannel.ChannelControlParams.ActivateRegisteredDepth), &hwChannel.ChannelControlParams.ActivateRegisteredDepth);
            result = result && CopyFromBuffer(iBuffer, ioPos, sizeof(hwChannel.ChannelControlParams.RegisteredDepthChannelID), &hwChannel.ChannelControlParams.RegisteredDepthChannelID);
        }
        uint16_t sensorsMapSize(0);
        result = result && CopyFromBuffer(iBuffer, ioPos, sizeof(sensorsMapSize), &sensorsMapSize);
        for (uint16_t j = 0; j < sensorsMapSize; j++)
        {
            CSensorParams sensorParams;
            result = result && CopyFromBuffer(iBuffer, ioPos, sizeof(sensorParams.LensType), &sensorParams.LensType);
            result = result && CopyFromBuffer(iBuffer, ioPos, sizeof(sensorParams.Id), &sensorParams.Id);
            result = result && CopyFromBuffer(iBuffer, ioPos, sizeof(sensorParams.Model), &sensorParams.Model);
            result = result && CopyFromBuffer(iBuffer, ioPos, sizeof(sensorParams.Role), &sensorParams.Role);
            result = result && CopyFromBuffer(iBuffer, ioPos, sizeof(sensorParams.SupportHistogram), &sensorParams.SupportHistogram);
            if (oHWInfo.mSensors.find(sensorParams.Id) == oHWInfo.mSensors.end())
            {
                oHWInfo.mSensors[sensorParams.Id] = sensorParams;
            }
            hwChannel.ChannelSensorsID.push_back(sensorParams.Id);
            oHWInfo.mSensors[sensorParams.Id].ConnectedChannels.push_back(hwChannel.ChannelId);
        }
        uint16_t injectorsMapSize(0);
        result = result && CopyFromBuffer(iBuffer, ioPos, sizeof(injectorsMapSize), &injectorsMapSize);
        for (uint16_t j = 0; j < injectorsMapSize; j++)
        {
            CInjectorParams injectorParams;
            result = result && CopyFromBuffer(iBuffer, ioPos, sizeof(injectorParams.Id), &injectorParams.Id);
            if (iVersionNumber > 25)
            {
                uint32_t sizeName;
                result = result && CopyFromBuffer(iBuffer, ioPos, sizeof(sizeName), &sizeName);
                if (result && sizeName > 0 && (iBuffer.size() - ioPos + 1 > sizeName))
                {
                    injectorParams.StreamerName = std::string((char*)(&iBuffer[ioPos]), sizeName);
                    ioPos += sizeName;
                }
            }

            if (oHWInfo.mInjectors.find(injectorParams.StreamerName) == oHWInfo.mInjectors.end())
            {
                oHWInfo.mInjectors[injectorParams.StreamerName] = injectorParams;
            }
            hwChannel.ChannelInjectorsID.push_back(injectorParams.StreamerName);
            oHWInfo.mInjectors[injectorParams.StreamerName].ConnectedChannels.push_back(hwChannel.ChannelId);
        }

        if (iVersionNumber > 54)
        {
            uint32_t foveationSupported = false;
            result = result && CopyFromBuffer(iBuffer, ioPos, sizeof(foveationSupported), &foveationSupported);
            hwChannel.IsFoveationChannel = (bool)foveationSupported;
        }

        oHWInfo.mChannels[hwChannel.ChannelId] = hwChannel;
    }

    return result;
}

void InuDev::CSensorStreamImp::SerializeConfigurePWM(std::vector<InuDev::byte>& oBuffer, uint32_t iPwmId, uint32_t iTriggersPerSecond, uint32_t iTriggerLengthUs)
{
    oBuffer.resize(sizeof(uint32_t) + sizeof(CChannelDimensions));

    char* place = COPY_TO_PLACE(iPwmId, &oBuffer[0]);
    place = COPY_TO_PLACE(iTriggersPerSecond, place);
    place = COPY_TO_PLACE(iTriggerLengthUs, place);
}

bool InuDev::CSensorStreamImp::DeserializeConfigurePWM(const std::vector<InuDev::byte>& iBuffer, uint32_t& oPwmId, uint32_t& oTriggersPerSecond, uint32_t& oTriggerLengthUs)
{
    bool result = true;
    size_t pos = 0;

    result = result && CopyFromBuffer(iBuffer, pos, sizeof(uint32_t), &oPwmId);
    result = result && CopyFromBuffer(iBuffer, pos, sizeof(uint32_t), &oTriggersPerSecond);
    result = result && CopyFromBuffer(iBuffer, pos, sizeof(uint32_t), &oTriggerLengthUs);

    return result;

}

void InuDev::CSensorStreamImp::SerializeStartPWM(std::vector<InuDev::byte>& oBuffer, uint32_t iPwmId)
{
    oBuffer.resize(sizeof(uint32_t) + sizeof(CChannelDimensions));

    COPY_TO_PLACE(iPwmId, &oBuffer[0]);
}

bool InuDev::CSensorStreamImp::DeserializeStartPWM(const std::vector<InuDev::byte>& iBuffer, uint32_t& oPwmId)
{
    bool result = true;
    size_t pos = 0;

    result = result && CopyFromBuffer(iBuffer, pos, sizeof(uint32_t), &oPwmId);

    return result;

}

void InuDev::CSensorStreamImp::SerializeStopPWM(std::vector<InuDev::byte>& oBuffer, uint32_t iPwmId)
{
    oBuffer.resize(sizeof(uint32_t) + sizeof(CChannelDimensions));

    COPY_TO_PLACE(iPwmId, &oBuffer[0]);
}

bool InuDev::CSensorStreamImp::DeserializeStopPWM(const std::vector<InuDev::byte>& iBuffer, uint32_t& oPwmId)
{
    bool result = true;
    size_t pos = 0;

    result = result && CopyFromBuffer(iBuffer, pos, sizeof(uint32_t), &oPwmId);

    return result;

}

CInuError CSensorStreamImp::SetAlternateProjectorMode(bool iAlternateModeEnable, uint32_t	iNumFramesPattern, uint32_t	iNumFramesFlood) const
{
    CInuError ret = eStatusOK;
    if (mState == eStarted)
    {
        shared_ptr<vector<unsigned char>>  data(new vector<unsigned char>());

        CSensorStreamImp::SerializeAternateProjConfig(*data.get(), iAlternateModeEnable, iNumFramesPattern, iNumFramesFlood, CIpcMessage::CURRENT_VERSION_NUMBER);
        ret = InvokeServer(CIpcMessage::eSensorControl, CIpcMessage::eSetAlternateProjectorMode, BASIC_TIMEOUT * 3, data);
    }
    else
    {
        ret = eStreamWrongState;
    }
    return ret;
}

CInuError CSensorStreamImp::GetAlternateProjectorMode(bool& oAlternateModeEnable, uint32_t&	oNumFramesPattern, uint32_t&	oNumFramesFlood) const
{
    CInuError ret = eStatusOK;
    if (mState == eStarted)
    {
        shared_ptr<vector<unsigned char>>  data(new vector<unsigned char>());
        ret = InvokeServer(CIpcMessage::eSensorControl, CIpcMessage::eGetAlternateProjectorMode, BASIC_TIMEOUT * 3, data);
        if (ret == eOK)
        {
            if (data->size() == 0)
            {
                ret = eSerializationException;
            }
            else
            {
                if (!CSensorStreamImp::DeserializeAternateProjConfig(*data.get(), oAlternateModeEnable, oNumFramesPattern, oNumFramesFlood, CIpcMessage::CURRENT_VERSION_NUMBER))
                {
                    ret = eSerializationException;
                }
            }
        }
    }
    else
    {
        ret = eStreamWrongState;
    }
    return ret;
}

CInuError CSensorStreamImp::CalibrateImu(const std::string& iCsvPath, const std::string& iYmlPath)
{
    uint32_t csvNameSize = (uint32_t)iCsvPath.size();
    uint32_t ymlNameSize = (uint32_t)iYmlPath.size();
    shared_ptr<vector<unsigned char>> data(new vector<unsigned char>());

    data->resize(sizeof(uint32_t) + csvNameSize + sizeof(uint32_t) + ymlNameSize);

    CInuError ret = eStatusOK;
    char*  place = COPY_TO_PLACE(csvNameSize, &(*data.get())[0]);
    if (iCsvPath.length() > 0)
    {
        InuCommon::COsUtilities::memcpy(place, iCsvPath.length(), iCsvPath.c_str(), iCsvPath.length());
        place += iCsvPath.length();
    }

    place = COPY_TO_PLACE(ymlNameSize, place);
    if (iYmlPath.length() > 0)
    {
        InuCommon::COsUtilities::memcpy(place, iYmlPath.length(), iYmlPath.c_str(), iYmlPath.length());
    }
    
    ret = InvokeServer(GetServiceType(), CIpcMessage::eImuCalibrate, BASIC_TIMEOUT * 3, data);
    if ((ret == eOK) && !data->empty())
    {
        ret = *(reinterpret_cast<int*> (&(*data)[0]));
    }

    return ret;
}

CInuError CSensorStreamImp::ReadEeprom(std::vector<uint8_t>& oEepromData, uint32_t iSensorID) const
{
    shared_ptr<vector<unsigned char>>  data(new vector<unsigned char>());
    CSensorStreamImp::SerializeEepromData(*data.get(), iSensorID, oEepromData);

    CInuError ret = InvokeServer(GetServiceType(), CIpcMessage::eReadEeprom, BASIC_TIMEOUT * 3, data);
    if (ret == eOK)
    {
        if (data->size() == 0)
        {
            ret = eSerializationException;
        }
        else
        {
            if (!CSensorStreamImp::DeserializeEepromData(*data.get(), iSensorID, oEepromData))
            {
                ret = eSerializationException;
            }
        }
    }

    return ret;
}

CInuError CSensorStreamImp::WriteEeprom(const std::vector<uint8_t>& iEepromData, uint32_t iSensorID) const
{
    shared_ptr<vector<unsigned char>>  data(new vector<unsigned char>());
    CSensorStreamImp::SerializeEepromData(*data.get(), iSensorID, iEepromData);

    CInuError ret = InvokeServer(GetServiceType(), CIpcMessage::eWriteEeprom, BASIC_TIMEOUT * 3, data);
    if (ret == eOK)
    {
        if (data->size() == 0)
        {
            ret = eSerializationException;
        }
    }

    return ret;
}

CInuError CSensorStreamImp::BindNodes(const std::string& iInputNodeName, const std::string& iOutputNodeName) const
{
    shared_ptr<vector<unsigned char>>  data(new vector<unsigned char>());
    CSensorStreamImp::SerializeNodes(*data.get(), iInputNodeName, iOutputNodeName);

    return  InvokeServer(GetServiceType(), CIpcMessage::eBindNodes, BASIC_TIMEOUT * 3, data);
}


void CSensorStreamImp::SerializeEepromData(
    std::vector<InuDev::byte>& oBuffer,
    uint32_t iSensorId,
    const std::vector<uint8_t>& iEepromData
)
{
    const uint32_t vecSize = uint32_t(iEepromData.size());
    oBuffer.resize(sizeof(iSensorId) + sizeof(vecSize) + iEepromData.size());
    char* place = COPY_TO_PLACE(iSensorId, &oBuffer[0]);
    place = COPY_TO_PLACE(vecSize, place);
    if (iEepromData.size())
    {
        InuCommon::COsUtilities::memcpy(place, iEepromData.size(), (char*)&iEepromData[0], iEepromData.size());
    }
}

bool CSensorStreamImp::DeserializeEepromData(
    const std::vector<InuDev::byte>& iBuffer,
    uint32_t& oSensorId,
    std::vector<uint8_t>& oEepromData
)
{
    size_t pos(0);
    bool result = CopyFromBuffer(iBuffer, pos, sizeof(oSensorId), &oSensorId);
    uint32_t vecSize(0);
    result = result && CopyFromBuffer(iBuffer, pos, sizeof(vecSize), &vecSize);
    if (vecSize)
    {
        oEepromData.resize(vecSize);
        result = result && CopyFromBuffer(iBuffer, pos, vecSize, &oEepromData[0]);
    }

    return result;
}

CInuError CSensorStreamImp::SetVisionProcParams(const CInuVisionProcParameterList& iProcParameterList, const std::string& iNodeName) const
{
    if (mState != eStarted)
    {
        return  eStreamWrongState;
    }
    shared_ptr<vector<unsigned char>>  data(new vector<unsigned char>());
    CSensorStreamImp::SerializeVisionProcParams(*data.get(), iProcParameterList, iNodeName);
    return  InvokeServer(CIpcMessage::eSensorControl, CIpcMessage::eSetVisionProcParams, BASIC_TIMEOUT * 3, data);
}

void CSensorStreamImp::SerializeVisionProcParams(std::vector<InuDev::byte>& oBuffer, const CInuVisionProcParameterList& iParams, const std::string& iNodeName)
{
    const uint32_t sizeStr = uint32_t(iNodeName.size());

    oBuffer.resize(sizeof(sizeStr) + sizeStr + sizeof(CInuVisionProcParameterList));

    char* place = COPY_TO_PLACE(sizeStr, &oBuffer[0]);
    InuCommon::COsUtilities::memcpy(place, iNodeName.size(), iNodeName.c_str(), iNodeName.size());
    place = place + iNodeName.size();

    place = COPY_TO_PLACE(iParams.algType, place);
    place = COPY_TO_PLACE(iParams.bokehParams.visionProcResolution, place);
    place = COPY_TO_PLACE(iParams.bokehParams.visionProcCamera, place);
    place = COPY_TO_PLACE(iParams.bokehParams.blurLevel, place);
    place = COPY_TO_PLACE(iParams.bokehParams.depthOutput, place);
    place = COPY_TO_PLACE(iParams.backgroundRemovalParams.visionProcResolution, place);
    place = COPY_TO_PLACE(iParams.backgroundRemovalParams.backgroundImage, place);
    place = COPY_TO_PLACE(iParams.lowLightIspParams.visionProcResolution, place);
    place = COPY_TO_PLACE(iParams.lowLightIspParams.stride, place);
    place = COPY_TO_PLACE(iParams.autoFramingParams.visionProcResolution, place);
    place = COPY_TO_PLACE(iParams.autoFramingParams.maxZoom, place);
    place = COPY_TO_PLACE(iParams.autoFramingParams.trackingSpeed, place);
    place = COPY_TO_PLACE(iParams.autoFramingParams.multiplePersonDetection, place);

    place = COPY_TO_PLACE(iParams.bokehParams.faceBoxDraw, place);
    place = COPY_TO_PLACE(iParams.bokehParams.faceSmoothFactor, place);
    place = COPY_TO_PLACE(iParams.bokehParams.noFaceFramesToKeepBlur, place);
    place = COPY_TO_PLACE(iParams.bokehParams.multiFaceMode, place);
}

bool CSensorStreamImp::DeserializeVisionProcParams(const std::vector<InuDev::byte>& iBuffer, CInuVisionProcParameterList& oParams, std::string& oNodeName)
{
    bool result = true;
    size_t pos = 0;

    uint32_t sizeStr(0);
    result = result && CopyFromBuffer(iBuffer, pos, sizeof(sizeStr), &sizeStr);
    if (result && sizeStr > 0 && (iBuffer.size() - pos + 1 > sizeStr))
    {
        oNodeName = std::string((char*)(&iBuffer[pos]), sizeStr);
        pos += sizeStr;
    }

    result = result && CopyFromBuffer(iBuffer, pos, sizeof(oParams.algType), &oParams.algType);
    result = result && CopyFromBuffer(iBuffer, pos, sizeof(oParams.bokehParams.visionProcResolution), &oParams.bokehParams.visionProcResolution);
    result = result && CopyFromBuffer(iBuffer, pos, sizeof(oParams.bokehParams.visionProcCamera), &oParams.bokehParams.visionProcCamera);
    result = result && CopyFromBuffer(iBuffer, pos, sizeof(oParams.bokehParams.blurLevel), &oParams.bokehParams.blurLevel);
    result = result && CopyFromBuffer(iBuffer, pos, sizeof(oParams.bokehParams.depthOutput), &oParams.bokehParams.depthOutput);
    result = result && CopyFromBuffer(iBuffer, pos, sizeof(oParams.backgroundRemovalParams.visionProcResolution), &oParams.backgroundRemovalParams.visionProcResolution);
    result = result && CopyFromBuffer(iBuffer, pos, sizeof(oParams.backgroundRemovalParams.backgroundImage), &oParams.backgroundRemovalParams.backgroundImage);
    result = result && CopyFromBuffer(iBuffer, pos, sizeof(oParams.lowLightIspParams.visionProcResolution), &oParams.lowLightIspParams.visionProcResolution);
    result = result && CopyFromBuffer(iBuffer, pos, sizeof(oParams.lowLightIspParams.stride), &oParams.lowLightIspParams.stride);
    result = result && CopyFromBuffer(iBuffer, pos, sizeof(oParams.autoFramingParams.visionProcResolution), &oParams.autoFramingParams.visionProcResolution);
    result = result && CopyFromBuffer(iBuffer, pos, sizeof(oParams.autoFramingParams.maxZoom), &oParams.autoFramingParams.maxZoom);
    result = result && CopyFromBuffer(iBuffer, pos, sizeof(oParams.autoFramingParams.trackingSpeed), &oParams.autoFramingParams.trackingSpeed);
    result = result && CopyFromBuffer(iBuffer, pos, sizeof(oParams.autoFramingParams.multiplePersonDetection), &oParams.autoFramingParams.multiplePersonDetection);

    result = result && CopyFromBuffer(iBuffer, pos, sizeof(oParams.bokehParams.faceBoxDraw), &oParams.bokehParams.faceBoxDraw);
    result = result && CopyFromBuffer(iBuffer, pos, sizeof(oParams.bokehParams.faceSmoothFactor), &oParams.bokehParams.faceSmoothFactor);
    result = result && CopyFromBuffer(iBuffer, pos, sizeof(oParams.bokehParams.noFaceFramesToKeepBlur), &oParams.bokehParams.noFaceFramesToKeepBlur);
    result = result && CopyFromBuffer(iBuffer, pos, sizeof(oParams.bokehParams.multiFaceMode), &oParams.bokehParams.multiFaceMode);

    return result;
}


void CSensorStreamImp::SerializeNodes(
    std::vector<InuDev::byte>& oBuffer,
    const std::string& iInputNodeName,
    const std::string& iOutputNodeName
)
{
    const uint32_t inputNodeNameSize = uint32_t(iInputNodeName.size());
    const uint32_t outputNodeNameSize = uint32_t(iOutputNodeName.size());

    oBuffer.resize(sizeof(inputNodeNameSize) + inputNodeNameSize + sizeof(outputNodeNameSize) + outputNodeNameSize);

    char* place = COPY_TO_PLACE(inputNodeNameSize, &oBuffer[0]);
    InuCommon::COsUtilities::memcpy(place, inputNodeNameSize, iInputNodeName.c_str(), inputNodeNameSize);
    place = place + inputNodeNameSize;

    place = COPY_TO_PLACE(outputNodeNameSize, place);
    InuCommon::COsUtilities::memcpy(place, outputNodeNameSize, iOutputNodeName.c_str(), outputNodeNameSize);
    place = place + outputNodeNameSize;
}

bool CSensorStreamImp::DeserializeNodes(
    const std::vector<InuDev::byte>& iBuffer,
    std::string& iInputNodeName,
    std::string& iOutputNodeName
)
{
    bool result = true;
    size_t pos = 0;

    uint32_t sizeStr(0);
    result = result && CopyFromBuffer(iBuffer, pos, sizeof(sizeStr), &sizeStr);
    if (result && sizeStr > 0 && (iBuffer.size() - pos + 1 > sizeStr))
    {
        iInputNodeName = std::string((char*)(&iBuffer[pos]), sizeStr);
        pos += sizeStr;
    }

    result = result && CopyFromBuffer(iBuffer, pos, sizeof(sizeStr), &sizeStr);
    if (result && sizeStr > 0 && (iBuffer.size() - pos + 1 > sizeStr))
    {
        iOutputNodeName = std::string((char*)(&iBuffer[pos]), sizeStr);
        pos += sizeStr;
    }

    return result;
}
