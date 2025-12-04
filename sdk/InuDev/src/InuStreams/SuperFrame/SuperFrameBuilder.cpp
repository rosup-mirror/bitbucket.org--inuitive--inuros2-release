#include "SuperFrameBuilder.h"

#include "SuperFrameImp.h"
#include "DepthStream.h"
#include "FeaturesTrackingStream.h"
#include "PointCloudStream.h"
#include "SlamStream.h"
#include "IAFExceptions.h"

#include <queue>
#include <iostream>
#include <unordered_map>
#include <unordered_set>

using namespace InuDev;
using namespace std;

//////////////////////////////////////////////////////////////////////
//                      CSuperFrameBuilder CLASS IMPLEMENTATION          //
//////////////////////////////////////////////////////////////////////

CSuperFrameBuilder::CSuperFrameBuilder()
    : mStop(false)
{
}

CSuperFrameBuilder::~CSuperFrameBuilder()
{
    DestroyThread();
    UnregisterStreams();
}

bool CSuperFrameBuilder::UpdateSuperFrame(
    std::shared_ptr<CBaseStream> iStream,
    std::shared_ptr<const CBaseFrame> iFrame
)
{
    mStreamsQueue[iStream].push(iFrame);


    if (mStreams.size() == 1)
    {
        std::shared_ptr<CSuperFrameImp> supperFrameOut = std::make_shared<CSuperFrameImp>();;
        supperFrameOut->mFrames[iStream] = iFrame;
        mSuperFrames.push(supperFrameOut);
        return true;
    }
    if (mStrategy.StrategyType == CFramesSyncStrategy::EStrategy::eFrameIndex)
    {
        return UpdateSuperFrameByFrameIndexAlg(iStream, iFrame);
    }
    else
    {
        return UpdateSuperFrameByFrameTimestampAlg(iStream, iFrame);
    }
}

bool CSuperFrameBuilder::AddToSuperFrame(std::shared_ptr<CBaseStream> iStream, std::shared_ptr<const CBaseFrame> iFrame)
{
    std::unique_lock<std::mutex> lock(mMutexUpdate); // Lock the mutex

    if(const bool superFrameReady = UpdateSuperFrame(iStream, iFrame))
    {
        mCV.notify_one(); // Notify the process
    }

    return true;
}

void CSuperFrameBuilder::BaseCallback(std::shared_ptr<CBaseStream> iStream, std::shared_ptr<const CBaseFrame> iFrame, CInuError  iError)
{
    AddToSuperFrame(iStream, iFrame);
}

CInuError CSuperFrameBuilder::CreateThread()
{
    auto process = std::bind(&CSuperFrameBuilder::Process, this);
    mThread = std::make_unique<std::thread>(process);

    return mThread == nullptr ? eGeneralException : eStatusOK;
}

void CSuperFrameBuilder::DestroyThread()
{
    mStop.store(true);  // Use atomic to set stop flag
    mCV.notify_one();   // Wake up the waiting thread

    if (mThread && mThread->joinable())
    {
        mThread->join();  // Ensure thread exits cleanly
    }
    mThread.reset();  // Destroy shared_ptr
}

CInuError CSuperFrameBuilder::RegisterSuperFrame(
    CInuSensor::CallbackSupperFrameFunction iCallback,
    const std::vector<std::shared_ptr<CBaseStream>>& iStreams,
    const CFramesSyncStrategy& iStrategy,
    uint32_t iTimeout/* = CBaseStream::FPS_BASED_TIMEOUT*/
)
{
    mTimeout = iTimeout;
    mStrategy = iStrategy;

    if (iCallback != nullptr)
    {
        mStreams = iStreams;
        AutoStrategyAnalizing();

        CInuError err = CreateThread();
        if (err != eOK)
        {
            return err;
        }

        err = RegisterStreams(iStreams, iTimeout);
        if (err != eOK)
        {
            return err;
        }
    }
    else
    {
        DestroyThread();
        CInuError err = UnregisterStreams();
        if (err != eOK)
        {
            return err;
        }

        mStreams.clear();
    }

    mCallback = iCallback;

    return eOK;
}

CInuError CSuperFrameBuilder::RegisterStreams(
    const std::vector<std::shared_ptr<CBaseStream>>& iStreams,
    uint32_t iTimeout/* = 0*/
)
{
    for (auto& st : iStreams)
    {
        auto callBack = std::bind(&CSuperFrameBuilder::BaseCallback, this, std::placeholders::_1, std::placeholders::_2, std::placeholders::_3);
        CInuError ret = st->Register(callBack, iTimeout);
        if (ret != eOK)
        {
            return ret;
        }

        mStreamsQueue[st] = CFixedQueue< std::shared_ptr<const CBaseFrame>, MAX_NOF_FRAMES>();
    }

    return eOK;
}

CInuError CSuperFrameBuilder::UnregisterStreams()
{
    for (auto& st : mStreams)
    {
        auto callBack = std::bind(&CSuperFrameBuilder::BaseCallback, this, std::placeholders::_1, std::placeholders::_2, std::placeholders::_3);
        CInuError ret = st->Register(nullptr, 0);
        if (ret != eOK)
        {
            return ret;
        }
    }

    return eOK;
}

CInuError CSuperFrameBuilder::GetSupperFrame(
    std::shared_ptr<CSuperFrame>& oSupperFrame,
    const std::vector<std::shared_ptr<CBaseStream>>& iStreams,
    uint32_t iTimeout/* = CBaseStream::FPS_BASED_TIMEOUT*/
)
{
    if (!mStreams.empty())
    {
        RETURN_EXCEPT_STREAMS_ARGS(eGeneralException, "CSuperFrameBuilder::GetSupperFrame Super Stream worked in Callback mode.");
    }

    std::shared_ptr<CSuperFrameImp> supperFrameOut = std::make_shared<CSuperFrameImp>();;

    CInuError ret(eOK);
    for (auto& st : iStreams)
    {
        std::shared_ptr<const CBaseFrame> baseFr;
        st->GetFrame(baseFr);
        if (ret != eOK)
        {
            return ret;
        }
        supperFrameOut->mFrames[st] = baseFr;
    }

    oSupperFrame = supperFrameOut;

    return eOK;
}

bool CSuperFrameBuilder::UpdateSuperFrameByFrameIndexAlg(
    std::shared_ptr<CBaseStream> iStream,
    std::shared_ptr<const CBaseFrame> iFrame)
{
    bool res = false;

    // Step 1: Find FrameIndex values that exist in ALL streams
    std::unordered_map<uint32_t, std::unordered_set<std::shared_ptr<CBaseStream>>> indexToStreams;

    for (const auto& entry : mStreamsQueue)
    {
        auto& stream = entry.first;
        auto tempQueue = entry.second; // Copy to avoid modifying original during scan

        while (!tempQueue.empty())
        {
            auto node = tempQueue.front();
            indexToStreams[node->FrameIndex].insert(stream);
            tempQueue.pop();
        }
    }

    // Step 2: Process indices that exist in all streams
    for (const auto& its : indexToStreams)
    {
        // 🔴 Check if ALL streams have this index
        if (its.second.size() != mStreamsQueue.size()) continue;

        auto superFrame = std::make_shared<CSuperFrameImp>();
        bool anyAdded = false;

        // 🔴 Process each original queue (not copies)
//        for (auto& [stream, queue] : mStreamsQueue)
        for (auto& sq : mStreamsQueue)
        {
            CFixedQueue<std::shared_ptr<const CBaseFrame>, MAX_NOF_FRAMES> newQueue;
            bool found = false;

            // 🔴 Process original queue directly
            while (!sq.second.empty())
            {
                auto node = sq.second.front();
                sq.second.pop();

                if (!found && node->FrameIndex == its.first)
                {
                    // Add to superframe
                    superFrame->mFrames[sq.first] = node;
                    found = true;
                    anyAdded = true;
                    // 🔴 Do NOT push to newQueue - remove this and older nodes
                }
                else if (found)
                {
                    // 🔴 Keep nodes that came AFTER the found node
                    newQueue.push(node);
                }
            }

            // 🔴 Replace original queue contents with remaining nodes
            if (found)
            {
                while (!newQueue.empty())
                {
                    sq.second.push(newQueue.front());
                    newQueue.pop();
                }
            }
        }

        if (anyAdded)
        {
            mSuperFrames.push(superFrame);
            res = true;
        }
    }

    return res;
}

bool CSuperFrameBuilder::UpdateSuperFrameByFrameTimestampAlg(
    std::shared_ptr<CBaseStream> iStream,
    std::shared_ptr<const CBaseFrame> iFrame
)
{
    bool res(false);
    // Step 1: Group Node timestamp into "similar" clusters (within `delta`)
    std::vector<std::vector<uint64_t>> timestampClusters;
    for (const auto& entry : mStreamsQueue)
    {
        CFixedQueue<std::shared_ptr<const CBaseFrame>, MAX_NOF_FRAMES> tempQueue = entry.second;
        while (!tempQueue.empty())
        {
            uint64_t timestamp = tempQueue.front()->Timestamp;
            tempQueue.pop();

            // Check if this ID fits into any existing cluster
            bool found = false;
            for (auto& cluster : timestampClusters)
            {
                for (uint64_t clusterId : cluster)
                {
                    if (clusterId - timestamp <= mStrategy.MaxThreshold)
                    {
                        cluster.push_back(timestamp);
                        found = true;
                        break;
                    }
                }
                if (found)
                {
                    break;
                }
            }

            // If no cluster found, create a new one
            if (!found)
            {
                timestampClusters.push_back({ timestamp });
            }
        }
    }

    // Step 2: Find clusters where ALL streams have at least one matching timestamp
    for (const auto& cluster : timestampClusters)
    {
        bool clusterExistsInAllPersons = true;

        // Check if every person has at least one ID in this cluster
        for (const auto& entry : mStreamsQueue)
        {
            CFixedQueue<std::shared_ptr<const CBaseFrame>, MAX_NOF_FRAMES> tempQueue = entry.second;
            bool personHasIdInCluster = false;

            while (!tempQueue.empty())
            {
                uint64_t id = tempQueue.front()->Timestamp;
                tempQueue.pop();

                if (std::find(cluster.begin(), cluster.end(), id) != cluster.end())
                {
                    personHasIdInCluster = true;
                    break;
                }
            }

            if (!personHasIdInCluster)
            {
                clusterExistsInAllPersons = false;
                break;
            }
        }

        // If cluster is common to all, add corresponding nodes to Supper Frame
        if (clusterExistsInAllPersons)
        {
            // First pass: find all matching frames for all streams
            std::unordered_map<std::shared_ptr<CBaseStream>, std::shared_ptr<const CBaseFrame>> framesToKeep;

            for (const auto& entry : mStreamsQueue)
            {
                const std::shared_ptr<CBaseStream>& stream = entry.first;
                CFixedQueue<std::shared_ptr<const CBaseFrame>, MAX_NOF_FRAMES> tempQueue = entry.second;

                while (!tempQueue.empty())
                {
                    const std::shared_ptr<const CBaseFrame>& node = tempQueue.front();
                    if (std::find(cluster.begin(), cluster.end(), node->Timestamp) != cluster.end())
                    {
                        framesToKeep[stream] = node;
                        break;
                    }
                    tempQueue.pop();
                }
            }

            // Second pass: remove all older frames from all queues
            for (auto& entry : mStreamsQueue)
            {
                auto& stream = entry.first;
                auto& queue = entry.second;

                while (!queue.empty())
                {
                    auto front = queue.front();
                    // Remove if it's older than the frame we're keeping
                    if (front->Timestamp <= framesToKeep[stream]->Timestamp)
                    {
                        queue.pop();
                    }
                    else
                    {
                        break; // The rest are newer frames
                    }
                }
            }

            // Create the super frame with the kept frames
            std::shared_ptr<CSuperFrameImp> supperFrameOut = std::make_shared<CSuperFrameImp>();
            for (const auto& pair : framesToKeep)
            {
                supperFrameOut->mFrames[pair.first] = pair.second;
            }
            mSuperFrames.push(supperFrameOut);
            res = true;
        }
    }

    return res;
}

void CSuperFrameBuilder::Process()
{
    const auto period = mStrategy.StrategyType == CFramesSyncStrategy::EStrategy::eTimestamp ? std::chrono::nanoseconds(mStrategy.MaxThreshold) : std::chrono::hours::max();
    while (!mStop.load())// Use atomic load
    {
        std::unique_lock<std::mutex> lock(mMutexUpdate);  // Required for `wait()`
        const std::cv_status status = mCV.wait_for(lock, period);
        if (mCallback)
        {
            if (status == cv_status::no_timeout)
            {
                for (const auto& sf : mSuperFrames.mDeque)
                {
                    mCallback(sf, eOK);
                }
                mSuperFrames.clear();
            }
            else
            {
                mCallback(nullptr, eTimeoutError);
            }
        }
    }
}

CInuError CSuperFrameBuilder::AutoStrategyAnalizing()
{
    if (mStrategy.StrategyType != CFramesSyncStrategy::EStrategy::eAuto)
    {
        return eOK;
    }

    bool sameSensors = false;
    std::vector<uint32_t> sensors;
    for (const auto& stream : mStreams)
    {
        uint32_t channelId(DEFAULT_CHANNEL_ID);
        CInuError err = stream->GetChannel(channelId);
        if (err != eOK)
        {
            return err;
        }

        std::vector<uint32_t> currSensors; 
        const std::map<uint32_t, CHwChannel>& channels = mHWInfo.GetChannels();
        for (const auto& c : channels)
        {
            if (c.first == channelId)
            {
                sensors = c.second.ChannelSensorsID;
            }
        }
        if (sensors.empty())
        {
            sensors = currSensors;
        }
        else
        {
            std::sort(sensors.begin(), sensors.end());
            std::sort(currSensors.begin(), currSensors.end());

            sameSensors = (sensors == currSensors);
            if (!sameSensors)
            {
                break;
            }
        }
    }

    mStrategy.StrategyType = sameSensors ? CFramesSyncStrategy::EStrategy::eFrameIndex : CFramesSyncStrategy::EStrategy::eTimestamp;

    //analize FPS
    uint32_t lowestFPS = ::numeric_limits<uint32_t>::max();
    for (const auto& stream : mStreams)
    {
        uint32_t channelId(DEFAULT_CHANNEL_ID);
        CInuError err = stream->GetChannel(channelId);
        if (err != eOK)
        {
            return err;
        }

        const std::map<uint32_t, CHwChannel>& channels = mHWInfo.GetChannels();
        for (const auto& ch : channels)
        {
            if (ch.first == channelId)
            {
                if (ch.second.ChannelControlParams.FPS < lowestFPS)
                {
                    lowestFPS = ch.second.ChannelControlParams.FPS;
                }
            }
        }
    }
    
    mStrategy.MaxThreshold = 1000000*1000 / lowestFPS;

    return eOK;
}
