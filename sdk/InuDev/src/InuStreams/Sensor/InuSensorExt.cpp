#include "InuSensorExt.h"
#include "InuSensorImp.h"

using namespace InuDev;

std::shared_ptr<CInuSensorExt>  CInuSensorExt::Create(const std::string& iServiceName, const std::string& iIpAddress)
{
    return  CInuSensorImp::Create(iServiceName, iIpAddress);
}
