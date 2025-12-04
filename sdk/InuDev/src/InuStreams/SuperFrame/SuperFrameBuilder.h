/*
 * File - SupperFrameBuilder.h
 *
 * This file is part of Inuitive API Framework  and it contains declaration of class CInuSensor.
 *
 */
#ifndef __SUPPERFRAME_BUILDER_H__
#define __SUPPERFRAME_BUILDER_H__

#include "InuSensor.h"

#include <deque>
#include <mutex>
#include <thread>
#include <condition_variable>

#if __cplusplus < 201703L
    #include <boost/atomic.hpp>
#else
    #include <atomic>
#endif

namespace InuDev
{
    class CImageFrame;
    class CDepthStream;
    class CStereoImageStream;
    class CStereoImageFrame;
    class CFeaturesTrackingStream;
    class CFeaturesTrackingFrame;
    class CSlamStream;
    class CFeaturesTrackingStream;
    class CInjectionStream;
    class CPointCloudStream;
    class CPointCloudFrame;
    class CSlamFrame;
    class CInuSensorImp;

    template <typename T, size_t MaxSize>
    class CFixedQueue {
    public:
        std::deque<T> mDeque;
        void push(const T& value) 
        {
            if (mDeque.size() == MaxSize) 
            {
                mDeque.pop_front(); // Remove oldest if full (circular behavior)
            }
            mDeque.push_back(value);
        }

        void pop()
        {
            mDeque.pop_front();
        }
        
        T& front() 
        {
            return mDeque.front(); 
        }
        bool empty() const 
        {
            return mDeque.empty();
        }
        size_t size() const 
        {
            return mDeque.size();
        }
        void clear()
        {
            mDeque.clear();
        }
    };

    ////////////////////////////////////////////////////////////////////////
    /// \brief    Creates and provides Supper Frame objects.
    ///
    /// Role: Singleton object which generates NUI streams objects.
    ///
    /// Responsibilities:
    ///
    ////////////////////////////////////////////////////////////////////////
    class CSuperFrameBuilder 
    {
        friend CInuSensorImp;

    public:
        CSuperFrameBuilder();
        virtual ~CSuperFrameBuilder();

       CInuError RegisterSuperFrame(
            InuDev::CInuSensor::CallbackSupperFrameFunction iCallback,
            const std::vector<std::shared_ptr<CBaseStream>>& iStreams,
            const CFramesSyncStrategy& iStrategy,
            uint32_t iTimeout = CBaseStream::FPS_BASED_TIMEOUT
        );

        CInuError GetSupperFrame(
            std::shared_ptr<CSuperFrame>& oSupperFrame,
            const std::vector<std::shared_ptr<CBaseStream>>& iStreams,
            uint32_t iTimeout = CBaseStream::FPS_BASED_TIMEOUT
        );

        void SetHwInformation(const CHwInformation& iHWInfo);

    private:

        CInuError CreateThread();
        void DestroyThread();

        bool AddToSuperFrame(std::shared_ptr<CBaseStream> iStream, std::shared_ptr<const CBaseFrame> iFrame);

        // Callbacks method
        void BaseCallback(std::shared_ptr<CBaseStream> iStream, std::shared_ptr<const CBaseFrame> iFrame, CInuError  iError);

        bool UpdateSuperFrame(
            std::shared_ptr<CBaseStream> iStream,
            std::shared_ptr<const CBaseFrame> iFrame
        );

        bool UpdateSuperFrameByFrameTimestampAlg(
            std::shared_ptr<CBaseStream> iStream,
            std::shared_ptr<const CBaseFrame> iFrame
        );

        bool UpdateSuperFrameByFrameIndexAlg(
            std::shared_ptr<CBaseStream> iStream,
            std::shared_ptr<const CBaseFrame> iFrame
        );

        CInuError RegisterStreams(
            const std::vector<std::shared_ptr<CBaseStream>>& iStreams,
            uint32_t iTimeout/* = 0*/
        );

        CInuError UnregisterStreams();

        CInuError AutoStrategyAnalizing();

        void Process();

    private:

        static const uint32_t MAX_NOF_FRAMES = 10;

        CFramesSyncStrategy mStrategy;
        uint32_t mTimeout = CBaseStream::FPS_BASED_TIMEOUT;
        InuDev::CInuSensor::CallbackSupperFrameFunction mCallback = nullptr;
        
        std::vector<std::shared_ptr<CBaseStream>> mStreams;

        std::map < std::shared_ptr<CBaseStream>, CFixedQueue<std::shared_ptr<const CBaseFrame>, MAX_NOF_FRAMES>> mStreamsQueue;

        CFixedQueue<std::shared_ptr<CSuperFrame>, MAX_NOF_FRAMES> mSuperFrames;

        CHwInformation mHWInfo;

#if __cplusplus < 201703L
        boost::atomic<bool> mStop;        // Thread-safe stop flag
#else
        std::atomic<bool> mStop = false;        // Thread-safe stop flag  
#endif              

        std::unique_ptr<std::thread> mThread;
        std::mutex mMutexUpdate;
        std::condition_variable mCV;            // Condition variable for signaling
    };

    inline void CSuperFrameBuilder::SetHwInformation(const CHwInformation& iHWInfo)
    {
        mHWInfo = iHWInfo;
    }
}
#endif // __SUPPERFRAME_BUILDER_H__
