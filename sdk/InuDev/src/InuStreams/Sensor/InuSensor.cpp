#include "InuSensor.h"
#include "InuSensorImp.h"

using namespace InuDev;

std::shared_ptr<CInuSensor>  CInuSensor::Create(const std::string& iServiceName, const std::string& iIpAddress)
{
    return  CInuSensorImp::Create(iServiceName, iIpAddress);
}
