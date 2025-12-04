#include "HwInformation.h"
#include "Logger.h"
#include "IAFExceptions.h"

#include <algorithm>

using namespace InuDev;
using namespace std;

CInuError CHwInformation::GetInjectorsPerChannel(uint32_t iChannelID, std::map<std::string, CInjectorParams>& oInjectors) const
{
    if (mChannels.find(iChannelID) == mChannels.end())
    {
        return eUnexpectedParameterValue;
    }
    for (auto elem : mChannels.find(iChannelID)->second.ChannelInjectorsID)
    {
        oInjectors.insert(std::make_pair(elem, mInjectors.find(elem)->second));
    }
    return eOK;
}

std::map<std::string, CInjectorParams> CHwInformation::GetInjectorsPerChannel(uint32_t iChannelID) const
{
    std::map<std::string, CInjectorParams> injectors;

    if (mChannels.find(iChannelID) == mChannels.end())
    {
        return injectors;
    }
    for (auto elem : mChannels.find(iChannelID)->second.ChannelInjectorsID)
    {
        injectors.insert(std::make_pair(elem, mInjectors.find(elem)->second));
    }
    return injectors;
}

CInuError CHwInformation::GetSensorsPerChannel(uint32_t iChannelID, std::map<uint32_t, CSensorParams>& oSensorParams) const
{
    if (mChannels.find(iChannelID) == mChannels.end())
    {
        return eUnexpectedParameterValue;
    }

    for (auto elem : mChannels.find(iChannelID)->second.ChannelSensorsID)
    {
        oSensorParams.insert(std::make_pair(elem, mSensors.find(elem)->second));
    }
    return eOK;
}

std::map<uint32_t, CSensorParams> CHwInformation::GetSensorsPerChannel(uint32_t iChannelID) const
{
    std::map<uint32_t, CSensorParams> sensors;
    if (mChannels.find(iChannelID) == mChannels.end())
    {
        return sensors;
    }

    for (auto elem : mChannels.find(iChannelID)->second.ChannelSensorsID)
    {
        sensors.insert(std::make_pair(elem, mSensors.find(elem)->second));
    }
    return sensors;
}

CInuError CHwInformation::GetChannelsPerSensor(uint32_t iSensorID, std::map<uint32_t, CHwChannel>& oChannels) const
{
    if (mSensors.find(iSensorID) == mSensors.end())
    {
        return eUnexpectedParameterValue;
    }

    for (auto elem : mSensors.find(iSensorID)->second.ConnectedChannels)
    {
        oChannels.insert(std::make_pair(elem, mChannels.find(elem)->second));
    }
    return eOK;
}

std::map<uint32_t, CHwChannel> CHwInformation::GetChannelsPerSensor(uint32_t iSensorID) const
{
    std::map<uint32_t, CHwChannel> channels;
    if (mSensors.find(iSensorID) == mSensors.end())
    {
        return channels;
    }

    for (auto elem : mSensors.find(iSensorID)->second.ConnectedChannels)
    {
        channels.insert(std::make_pair(elem, mChannels.find(elem)->second));
    }
    return channels;
}

std::vector<uint32_t> CHwInformation::GetChannelsPerType(EChannelType iType) const
{
    std::vector<uint32_t> result;
    for (const auto& channel : mChannels)
    {
        if (channel.second.ChannelType == iType)
        {
            result.push_back(channel.first);
        }
    }

    return result;
}


