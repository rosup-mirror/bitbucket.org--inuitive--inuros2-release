#include "FrameStatistics.h"
#include "General/BaseStreamImp.h"

#include <fstream>

using namespace InuDev;
using namespace std;

//////////////////////////////////////////////////////////////////////
//                      CLASS IMPLEMENTATION                        //
//////////////////////////////////////////////////////////////////////

CFrameTypeData::CFrameTypeData(const std::string& name) :
    mName(name),
    mDroppedFrames(0),
    mNumOfStream(0),
    mTestTime(0),
    mMeanJitter(0),
    mStdevJitter(0),
    mMinJitter(0),
    mMaxJitter(0)
{

}

void CFrameTypeData::Calculate(int iDifferenceBetweenFrameIndex)
{
    unsigned int prevIndex = 0;
    uint64_t prevTimestamp = 0;
    mDroppedFrames = 0;

    if (mData.size() < 1)
    {
        return;
    }

    std::map<unsigned int,uint64_t>::const_iterator itr;

    for(itr = mData.begin(); itr != mData.end(); itr++)
    {
        if (itr == mData.begin() )
        {
            prevIndex = itr->first;
            prevTimestamp = itr->second;
        }
        else
        {
            unsigned int currIndex = itr->first;;
            uint64_t currTimestamp = itr->second;

            // Set Jitter
            mJitter.push_back(currTimestamp - prevTimestamp);
            prevTimestamp = currTimestamp;

            // Update the number of dropped frames

            mDroppedFrames += CBaseStreamImp::DetectDroppedFrames(currIndex, prevIndex, iDifferenceBetweenFrameIndex);
            prevIndex = currIndex;
        }
    }

    mNumOfStream = (int)mData.size()-1; //mData.rbegin()->first - mData.begin()->first;
    mTestTime =(double)(mData.rbegin()->second - mData.begin()->second) / (double)pow(10.0, 9);

    double sum = std::accumulate(mJitter.begin(), mJitter.end(), 0.0);
    double mean = sum / mJitter.size();

    double sq_sum = std::inner_product(mJitter.begin(), mJitter.end(), mJitter.begin(), 0.0);
    double stdev =  std::sqrt(sq_sum / mJitter.size() - mean * mean);

    mMeanJitter = mean / pow(10.0,6);
    mStdevJitter = stdev / pow(10.0,6);
    mMinJitter = double(*min_element(mJitter.begin(), mJitter.end())) /  pow(10.0,6);
    mMaxJitter = double(*max_element(mJitter.begin(), mJitter.end())) /  pow(10.0,6);
}

CLatencyData::CLatencyData(const std::string& name) : mName(name)
{
}


void CLatencyData::CalculateLatency(const std::map<unsigned int,uint64_t>& firstData, const std::map<unsigned int,uint64_t>& secondData)
{
    std::map<unsigned int,uint64_t>::const_iterator itr;
    for(itr = firstData.begin(); itr != firstData.end(); itr++)
    {
        if ( secondData.find(itr->first) != secondData.end())
        {
            mLatency.push_back(secondData.find(itr->first)->second - itr->second);
        }
    }

    double sum = std::accumulate(mLatency.begin(), mLatency.end(), 0.0);
    double mean = sum / mLatency.size();

    double sq_sum = std::inner_product(mLatency.begin(), mLatency.end(), mLatency.begin(), 0.0);
    double stdev =  std::sqrt(sq_sum / mLatency.size() - mean * mean);

    mMeanLatency = mean / pow(10.0,6);
    mStdevLatency = stdev / pow(10.0,6);
    mMinLatency = double(*min_element(mLatency.begin(), mLatency.end())) /  pow(10.0,6);
    mMaxLatency = double(*max_element(mLatency.begin(), mLatency.end())) /  pow(10.0,6);
}


CFrameStatistics::CFrameStatistics(const std::string& streamType, int numOfIterations,int waitNumOfFrame, const std::string& channelId) :
    mFrameCounter(-1),
    mMumOfIterations(numOfIterations),
    mWaitNumOfFrame(waitNumOfFrame),
    mTimeouts(0),
    mDifferenceBetweenFrameIndex(1),
    mDataReady(false),
    mStartFrameCount(false),
    mStopFrameCount(false),
    mDisplayStart(false),
    mDataCalculated(0),
    mStreamType(streamType),
    mChannelId(channelId)
{
    AddSample(std::string("FW"));
    AddSample(std::string("SDK"));
    AddSample(std::string("API"));
}

void  CFrameStatistics::StartFrameCount(int iDifferenceBetweenFrameIndex)
{
    mStartFrameCount = true;
    mStopFrameCount = false;
    mDifferenceBetweenFrameIndex = iDifferenceBetweenFrameIndex;
    InuCommon::COsUtilities::InterlockedCompareExchange(&mDataCalculated, 0 ,0);
}

void  CFrameStatistics::StopFrameCount()
{
    mStopFrameCount = true;
    if (InuCommon::COsUtilities::InterlockedCompareExchange(&mDataCalculated, 1, 0) == 0)
    {
        CInuError err = CalculateData();
        if (err == eOK)
        {
            mDataReady = true;
        }
    }
}

void CFrameStatistics::Update(uint64_t ServiceTimestamp, uint64_t StreamTimestamp, uint64_t Timestamp,
    unsigned int FrameIndex, bool Valid, InuDev::CInuError error)
{
    if (mStartFrameCount == false)
    {
        return;
    }

    if (((mFrameCounter > mMumOfIterations) || (mStopFrameCount == true)) &&
        (InuCommon::COsUtilities::InterlockedCompareExchange(&mDataCalculated, 1, 0) == 0))
    {
        CInuError err = CalculateData();
        if (err == eOK)
        {
            mDataReady = true;
        }

    }
    if ((++mFrameCounter < mWaitNumOfFrame) || (mFrameCounter > mMumOfIterations) || (mStopFrameCount == true))
    {
        return;
    }
    else
    {
        if (mDisplayStart == false)
        {
            mDisplayStart = true;
        }
    }



    if (error != eOK || !Valid)
    {
        mTimeouts++;
        return;
    }

    mSamplesData.find("FW")->second.AddNewSample(FrameIndex, Timestamp);
    mSamplesData.find("SDK")->second.AddNewSample(FrameIndex, ServiceTimestamp);
    mSamplesData.find("API")->second.AddNewSample(FrameIndex, StreamTimestamp);

    uint64_t currTime = InuCommon::COsUtilities::GetTimeHighRes();
    mUpdateCollection.push_back(std::make_pair(FrameIndex, currTime));
}


void CFrameStatistics::Update(const InuDev::CBaseFrame& iFrame, CInuError error)
{
    if (mStartFrameCount == false)
    {
        return;
    }

    if (((mFrameCounter > mMumOfIterations) || (mStopFrameCount == true)) &&
        (InuCommon::COsUtilities::InterlockedCompareExchange(&mDataCalculated, 1, 0) == 0) )
    {
        CInuError err = CalculateData();
        if (err == eOK)
        {
           mDataReady = true;
        }

    }
    if ((++mFrameCounter < mWaitNumOfFrame) || (mFrameCounter > mMumOfIterations) || (mStopFrameCount == true))
    {
        return;
    }
    else
    {
        if (mDisplayStart == false)
        {
            mDisplayStart = true;
        }
    }



    if(error != eOK || !iFrame.Valid)
    {
        mTimeouts++;
        return;
    }

    mSamplesData.find("FW")->second.AddNewSample(iFrame.FrameIndex,iFrame.Timestamp);
    mSamplesData.find("SDK")->second.AddNewSample(iFrame.FrameIndex, iFrame.ServiceTimestamp);
    mSamplesData.find("API")->second.AddNewSample(iFrame.FrameIndex, iFrame.StreamTimestamp);

    uint64_t currTime = InuCommon::COsUtilities::GetTimeHighRes();
    mUpdateCollection.push_back(std::make_pair(iFrame.FrameIndex,currTime));

}

void CFrameStatistics::DirectUpdate(unsigned frameIndex,uint64_t fwTimestamp,uint64_t sdkTimestamp,uint64_t apiTimestamp,bool valid)
{
    if (mStartFrameCount == false)
    {
        return;
    }

    if (((mFrameCounter > mMumOfIterations) || (mStopFrameCount == true)) &&
        (InuCommon::COsUtilities::InterlockedCompareExchange(&mDataCalculated, 1, 0) == 0))
    {
        CInuError err = CalculateData();
        if (err == eOK)
        {
            mDataReady = true;
        }

    }
    if ((++mFrameCounter < mWaitNumOfFrame) || (mFrameCounter > mMumOfIterations) || (mStopFrameCount == true))
    {
        return;
    }
    else
    {
        if (mDisplayStart == false)
        {
            mDisplayStart = true;
        }
    }

    if(!valid)
    {
        mTimeouts++;
        return;
    }

    mSamplesData.find("FW")->second.AddNewSample(frameIndex,fwTimestamp);
    mSamplesData.find("SDK")->second.AddNewSample(frameIndex,sdkTimestamp);
    mSamplesData.find("API")->second.AddNewSample(frameIndex,apiTimestamp);
    uint64_t currTime = InuCommon::COsUtilities::GetTimeHighRes();
    mUpdateCollection.push_back(std::make_pair(frameIndex,currTime));
}

void  CFrameStatistics::AddSample(const std::string& name)
{
    CFrameTypeData FrameTypeData(name);
    mSamplesData.insert(std::make_pair(name,FrameTypeData));
}

void  CFrameStatistics::AddSampleAndData(const std::string& name,std::map<unsigned int,uint64_t> data)
{
    CFrameTypeData FrameTypeData(name);

    for(auto it= data.begin(); it!= data.end(); ++it)
    {
         FrameTypeData.AddNewSample(it->first,it->second);
    }
    FrameTypeData.Calculate(mDifferenceBetweenFrameIndex);
    mSamplesData.insert(std::make_pair(name,FrameTypeData));
}


InuDev::CInuError  CFrameStatistics::CalculateData()
{
    InuDev::CInuError result(eStatusOK);



    for(auto it=mSamplesData.begin();it!=mSamplesData.end();++it)
    {
        it->second.Calculate(mDifferenceBetweenFrameIndex);
    }

    return result;

}

int CFrameStatistics::GetDroppedFrames(const std::string& name)
{
    if (mSamplesData.find(name) != mSamplesData.end())
    {
        return mSamplesData.find(name)->second.GetDroppedFrames();
    }
    return 0;
}

double CFrameStatistics::GetFps(const std::string& name)
{
    if (mSamplesData.find(name) != mSamplesData.end())
    {
        CFrameTypeData ftd = mSamplesData.find(name)->second;
        if (ftd.GetTestTime() > 0)
        {
            return  (double)(ftd.GetNumOfStream() / ftd.GetTestTime());
        }
    }
    return 0;
}




void CFrameStatistics::GetJitterStatistics(const std::string& name, CStatisticsData& oStatisticsDataResults )
{
    if (mSamplesData.find(name) != mSamplesData.end())
    {
        CFrameTypeData ftd = mSamplesData.find(name)->second;
        CStatisticsData sd(ftd.GetMeanJitter(),ftd.GetStdevJitter(),ftd.GetMinJitter(),ftd.GetMaxJitter());
        oStatisticsDataResults = sd;
    }
}
void CFrameStatistics::GetJitter(const std::string& name, std::vector<uint64_t>& oJitter)
{
    oJitter.clear();
    if (mSamplesData.find(name) != mSamplesData.end())
    {
        oJitter = mSamplesData.find(name)->second.GetJitter();
    }
}

void CFrameStatistics::GetLatencyStatistics(const std::string& name, CStatisticsData& oStatisticsDataResults )
{
    for(size_t i =0; i < mLatencyCollection.size(); i++)
    {
        if (mLatencyCollection[i].GetName() == name)
        {
            CStatisticsData sd(mLatencyCollection[i].GetMeanLatency(),mLatencyCollection[i].GetStdevLatency(),mLatencyCollection[i].GetMinLatency(),mLatencyCollection[i].GetMaxLatency());
            oStatisticsDataResults = sd;
        }
    }
}

void CFrameStatistics::GetLatency(const std::string& name, std::vector<int64_t>& oLatency)
{
    for(size_t i =0; i < mLatencyCollection.size(); i++)
    {
        if (mLatencyCollection[i].GetName() == name)
        {
            oLatency = mLatencyCollection[i].GetLatency();
        }
    }
}




//////////////////////////////////////////////////////////
// build new CLatencyData, calculate Latency
//////////////////////////////////////////////////////////
void CFrameStatistics::CalcLatency(const std::string& firstName, const std::string& SecondName)
{
    std::string LatencyName("Latency From : " + firstName + " To : " + SecondName);
    std::vector<int64_t> LatencyResult;

    if (( mSamplesData.find(firstName) == mSamplesData.end()) || ( mSamplesData.find(SecondName) == mSamplesData.end() ))
    {
        CLatencyData latencyData(firstName + "->" + SecondName);
        mLatencyCollection.push_back(latencyData);
    }
    else
    {
        CLatencyData latencyData(firstName + "->" + SecondName);
        std::map<unsigned int,uint64_t> firstData  = mSamplesData.find(firstName)->second.GetSampleData();
        std::map<unsigned int,uint64_t> secondData = mSamplesData.find(SecondName)->second.GetSampleData();

        if ((firstData.size() > 1) && (secondData.size()))
        {
            latencyData.CalculateLatency(firstData,secondData);
            mLatencyCollection.push_back(latencyData);
        }
    }
}


bool CFrameStatistics::WriteResults(const std::string& filePath)
{
    ofstream ofs;
    ofs.open (filePath);
    PrintHeader(ofs,mStreamType, mChannelId, mTimeouts);

    ///////////////////////////////////////////////////////////////////////////
    //uint64_t  lastFrame;
    //for(auto it=mUpdateCollection.begin(); it!=mUpdateCollection.end(); ++it)
    //{
    //    uint64_t ts = it->second;
    //    unsigned int findex = it->first;
    //    if (it == mUpdateCollection.begin())
    //    {
    //        lastFrame = ts;
    //    }
    //    double diffTime = (ts - lastFrame) / pow(10.0,6);
    //    ofs << "index " << findex <<  " diff Time : " << diffTime << std::endl;
    //    lastFrame = ts;
    //}
    /////////////////////////////////////////////////////////////////////////////

    for(auto it= mSamplesData.begin(); it!= mSamplesData.end(); ++it)
    {
        ofs << it->second;
    }

    std::vector<CLatencyData>::const_iterator itr;
    for(itr = mLatencyCollection.begin(); itr != mLatencyCollection.end(); itr++)
    {
        ofs << (CLatencyData)*itr;
    }
    ofs.close();

    return ofs.good();

}

bool CFrameStatistics::WriteResultsSummary(const std::string& iFileName)
{
    std::fstream fs(iFileName, std::fstream::in | std::fstream::out | std::fstream::app);
    if (fs.bad())
    {
        return false;
    }

    std::vector<std::string> samples;
    GetSampleTypes(samples);

    StreamResultsSummary(fs, samples);

    fs.close();

    return true;
}

bool CFrameStatistics::WriteResultsSummary(const std::string& iFileName,std::vector<std::string>& SampleTypes)
{
    std::fstream fs;
    fs.open (iFileName, std::fstream::in | std::fstream::out | std::fstream::app);

    StreamResultsSummary(fs,SampleTypes);

    fs.close();
    return fs.good();
}

const std::string& CFrameStatistics::GetResultsSummaryStream(std::vector<std::string>& SampleTypes)
{
    std::stringstream buffer;
    StreamResultsSummary(buffer,SampleTypes);
    mResultStream = buffer.str();
    return mResultStream;
}

void CFrameStatistics::StreamResultsSummary(std::ostream& os, std::vector<std::string>& SampleTypes)
{
    static InuCommon::BLock sLocker;
    InuCommon::WriteLock  locker(sLocker);

    std::vector<CFrameTypeData> FrameTypeDataCollection;
    std::string dotStr("");


    for(auto it= SampleTypes.begin(); it!= SampleTypes.end(); ++it)
    {
        if (mSamplesData.find(it->c_str()) != mSamplesData.end())
        {
            FrameTypeDataCollection.push_back(mSamplesData.find(it->c_str())->second);
        }
        else
        {
            CFrameTypeData tmp(it->c_str());
            FrameTypeDataCollection.push_back(tmp);
        }
        dotStr = dotStr + ",";
    }

//  if (writeHeader == true)
//    {
        // Print Header
        os  << ",";
        for(auto it= SampleTypes.begin(); it!= SampleTypes.end(); ++it)
        {
            os << it->c_str() << ",";
        }
        for(auto it= mLatencyCollection.begin(); it!= mLatencyCollection.end(); ++it)
        {
            os << it->GetName().c_str() << ",";
        }
        os << std::endl;
//    }


    // Print FPS
    os << mStreamType << " FPS : ,";
    for(auto it= FrameTypeDataCollection.begin(); it!= FrameTypeDataCollection.end(); ++it)
    {
        if (it->GetNumOfStream() > 0)
        {
            os << it->GetNumOfStream() /  it->GetTestTime() << ",";
        }
        else
        {
            os << ",";
        }
    }
    os << std::endl;


    // Print DroppedFrames
    os << mStreamType << " Dropped Frames : ,";
    for(auto it= FrameTypeDataCollection.begin(); it!= FrameTypeDataCollection.end(); ++it)
    {
        if (it->GetNumOfStream() > 0)
        {
            os << it->GetDroppedFrames() << ",";
        }
        else
        {
            os << ",";
        }
    }
    os << std::endl;

    // Print Mean Jitter
    os << mStreamType << " Mean Jitter : ,";
    for(auto it= FrameTypeDataCollection.begin(); it!= FrameTypeDataCollection.end(); ++it)
    {
        if (it->GetNumOfStream() > 0)
        {
            os << it->GetMeanJitter() << ",";
        }
        else
        {
            os << ",";
        }
    }
    os << std::endl;

    // Print Stdev Jitter
    os << mStreamType << " Stdev Jitter : ,";
    for(auto it= FrameTypeDataCollection.begin(); it!= FrameTypeDataCollection.end(); ++it)
    {
        if (it->GetNumOfStream() > 0)
        {
            os << it->GetStdevJitter() << ",";
        }
        else
        {
            os << ",";
        }
    }
    os << std::endl;

    // Print Min Jitter
    os << mStreamType << " Min Jitter : ,";
    for(auto it= FrameTypeDataCollection.begin(); it!= FrameTypeDataCollection.end(); ++it)
    {
        if (it->GetNumOfStream() > 0)
        {
            os << it->GetMinJitter() << ",";
        }
        else
        {
            os << ",";
        }
    }
    os << std::endl;


    // Print Max Jitter
    os << mStreamType << " Max Jitter : ,";
    for(auto it= FrameTypeDataCollection.begin(); it!= FrameTypeDataCollection.end(); ++it)
    {
        if (it->GetNumOfStream() > 0)
        {
            os << it->GetMaxJitter() << ",";
        }
        else
        {
            os << ",";
        }
    }
    os << std::endl;

    // Print Mean Latency
    os << mStreamType << " Mean Latency : ," << dotStr;
    for(auto it= mLatencyCollection.begin(); it!= mLatencyCollection.end(); ++it)
    {
        if (it->GetLatency().size() > 0)
        {
            os << it->GetMeanLatency() << ",";
        }
        else
        {
            os << ",";
        }

    }
    os << std::endl;

    // Print Stdev Latency
    os << mStreamType <<" Stdev Latency : ," << dotStr;
    for(auto it= mLatencyCollection.begin(); it!= mLatencyCollection.end(); ++it)
    {
        if (it->GetLatency().size() > 0)
        {
            os << it->GetStdevLatency() << ",";
        }
        else
        {
            os << ",";
        }
    }
    os << std::endl;

    // Print Min Latency
    os << mStreamType << " Min Latency : ," << dotStr;
    for(auto it= mLatencyCollection.begin(); it!= mLatencyCollection.end(); ++it)
    {
        if (it->GetLatency().size() > 0)
        {
            os << it->GetMinLatency() << ",";
        }
        else
        {
            os << ",";
        }

    }
    os << std::endl;

    // Print Max Latency
    os << mStreamType << " Max Latency : ," << dotStr;
    for(auto it= mLatencyCollection.begin(); it!= mLatencyCollection.end(); ++it)
    {
        if (it->GetLatency().size() > 0)
        {
            os << it->GetMaxLatency() << ",";
        }
        else
        {
            os << ",";
        }
    }
    os << std::endl;
}




const std::string& CFrameStatistics::GetResultStream()
{
    std::stringstream buffer;
    buffer << *this << std::endl;
    mResultStream =  buffer.str();
    return mResultStream;
}




void CFrameStatistics::GetSampleTypes(std::vector<std::string>& oSampleTypes)
{
    oSampleTypes.push_back("FW");   // insert in correct order
    oSampleTypes.push_back("SDK");
    oSampleTypes.push_back("API");

    AddSample(std::string("API"));
    for(auto it=mSamplesData.begin();it!=mSamplesData.end();++it)
    {
        if ((it->second.GetName() != "FW") && (it->second.GetName() != "SDK") && (it->second.GetName() != "API"))
        {
            oSampleTypes.push_back(it->second.GetName());
        }
    }
}
