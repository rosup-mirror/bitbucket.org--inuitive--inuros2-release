#ifndef __BASESTREAMCHIP_H__
#define __BASESTREAMCHIP_H__

#include "IpcMessage.h"
#include "BaseFrame.h"
#include "BaseOutputStream.h"
#include "StreamsExport.h"
#include "IPC/IpcClient.h"
#include "MemoryMapPool.h"
#include "InuSensor.h"

#include <functional>
#include <boost/thread.hpp>

//export std::function template class
#ifdef _MSC_VER
    #pragma warning(suppress: 4231) // remove this warning for the next line. nonstandard extension used (extern) is required to export a templated class member
#endif

INUSTREAMS_API_TEMPLATE template class INUSTREAMS_API  std::function<void(const InuDev::CBaseFrame&)>;

namespace InuDev
{
    class CIpcClient;
    class CInuSensorImp;

    //GetFunctionArgumentVal exposes an std::function argument and return value types.
    //Template Prototype (retrieves one templated class which that will be parsed)
    template <typename T>
    class GetFunctionArgumentVal;

    //Template specialization
    //Only accept classes that look like an std::function , And extract the Frame type, the stream type and Return value type.
    template <class STREAM, class FRAME, typename RETURNED >
    class GetFunctionArgumentVal<std::function<RETURNED(std::shared_ptr<STREAM> , std::shared_ptr< FRAME>,CInuError)>&>
    {

    public:
        typedef STREAM TStreamType;
        typedef FRAME TFrameType;
        typedef RETURNED TReturnVal;
    };

    //Casts from the Base type to the argument type required in the std::function
    template <typename FUNCTION, typename STREAM, typename FRAME>
    inline void CastAndCall(FUNCTION bf, std::shared_ptr<STREAM> stream, std::shared_ptr< FRAME> temp, CInuError errorCode)
    {
        std::shared_ptr<typename GetFunctionArgumentVal<FUNCTION>::TFrameType> tempArgumentRef = std::dynamic_pointer_cast<typename GetFunctionArgumentVal< FUNCTION > ::TFrameType>(temp);
        bf( std::dynamic_pointer_cast< typename GetFunctionArgumentVal< FUNCTION > ::TStreamType>(stream), tempArgumentRef, errorCode  );
    }

    ///////////////////////////////////////////////////////////////////////
    // Class: CBaseStreamImp
    // Role: Common behavior of all NU3000 services
    // Inherits:
    // Responsibilities:
    //      1. Knows how to send message to InuService and receive the result
    // Comments:
    ///////////////////////////////////////////////////////////////////////

    class CBaseStreamImp : public IReleaseShareMemeory, public std::enable_shared_from_this<CBaseStreamImp>
    {
        friend CInuSensorImp;
    public:

        // Timeout for response from InuService
        INUSTREAMS_API static const unsigned int RELEASE_TIMEOUT = 1000;

#ifdef _DEBUG
		INUSTREAMS_API static unsigned int BASIC_TIMEOUT;// = 10 * RELEASE_TIMEOUT;
#else
		INUSTREAMS_API static unsigned int BASIC_TIMEOUT;// = RELEASE_TIMEOUT;
#endif
		INUSTREAMS_API static unsigned int LONG_TIMEOUT;// = 20 * BASIC_TIMEOUT;

        INUSTREAMS_API static const std::string SM_NAME_PREFIX;

        virtual ~CBaseStreamImp();

        // Unique ID per each object
        CIpcMessage::StreamIDType StreamID()  const { return mStreamID; }
        const CIpcMessage::ChannelIDStruct&  ChannelID()    const { return mChannelID; }


        EStreamState   GetState() const     { return mState; }

        void SetIpcClient(std::shared_ptr<CIpcClient> ipcClient) { mIpcClientHolder = ipcClient; }

        /// \brief    Serialize channel's cropped rectangle upper left corner position (uint32_t iStartX, uint32_t iStartY)
        INUSTREAMS_API static void SerializeCroppingROI(std::vector<InuDev::byte>& oBuffer, uint32_t iStartX, uint32_t iStartY, CCropParams::ECropType iCropType);
        /// \brief    Deserialize channel's cropped rectangle upper left corner position (uint32_t iStartX, uint32_t iStartY)
        INUSTREAMS_API static bool DeserializeCroppingROI(uint32_t iVersion, const std::vector<InuDev::byte>& iBuffer, uint32_t& oStartX, uint32_t& oStartY, CCropParams::ECropType& oCropType);

        INUSTREAMS_API static void SerializeChannelID(std::vector<InuDev::byte>& oBuffer, const std::string& iVal);
        INUSTREAMS_API static bool DeserializeChannelID(const std::vector<InuDev::byte>& iBuffer, std::string& oVal);

        virtual const CBaseStream& GetStream() const = 0;
        virtual CBaseStream& GetStream() = 0;
        virtual bool IsStreaming() const { return mIsStreaming; }
        virtual void ReleaseSM(const std::shared_ptr<CIpcMessage> iMessage) override {}
        virtual bool InitStreamBeforeStartSensorAllowded() { return false;  }

        /// \brief    Stream's DetectDroppedFrames
        /// \param[in] iCurrenIndex     current frame index.
        /// \param[in] iPreviousIndex   previous frame index. set to be 1 by default.
        /// \param[in] iJump            valid gap between frame index.
        /// \return    the number of dropped frames
        INUSTREAMS_API static uint32_t DetectDroppedFrames(unsigned int iCurrentIndex, unsigned int iPreviousIndex, unsigned int iDifferenceBetweenFrameIndex);

        //Hold a memory mapped area alive for deserialization
        std::string GetMemoryMappedName() const;

        CInuError GetChannel(uint32_t& oChannelID);
        CInuError GetChannel(std::string& oChannelID);

        /// \brief    Returns true if and only if  the InuService is disconnected
        bool IsServiceDisconnected() const;

        /// \brief    Returns true if and only if  USB is disconnected
        bool IsUsbDisconnected() const;

        /// \brief    Changes the connection state of mSensor as disconnencted
        virtual void ServiceIsDisconnected();

        uint32_t GetStartCounter() const { return mStartCounter; }

        /// \brief    Set all messages timeout
        /// \param[in] iBasicTimeout     basic timeout in ms
        static void SetMessagesTimeout(uint32_t iBasicTimeout);  

    protected:
        //Hold a memory mapped area alive for deserialization
        std::shared_ptr<CMemoryMappedArea> mMemoryMappedArea;

        // Streams acquisition thread handle, which is created in case of non-blocking Pump Streams
        pthread_t                           mAcquisitionThread;
        std::shared_ptr<void>               mThreadFinishedEvent;
        void*								mThreadIsReady;
        volatile bool                       mStopAcquisitionThread;
        CIpcMessage::StreamIDType			mStreamID;
        CIpcMessage::ChannelIDType			mChannelID;
        uint32_t                            mServiceChannelID;
        std::string                         mStrChannelID;
            
        /// \brief    Counter of the number of times that the base stream was started it
        ///           is required to prevent crashes when stream is stopped         
        uint32_t                            mStartCounter = 0;

        // Used to cancel Synchronize thread
        mutable std::list<std::shared_ptr<void>>            mActiveEvents;
        mutable volatile EStreamState      mState;

        std::weak_ptr<CInuSensorImp>  mSensor;

        // Poninter to the singleton IPC object
        mutable std::shared_ptr<CIpcClient>  mIpcClientHolder;

		// The CInuSensor object ID is its address
        uint64_t mSensorObjectID;

        unsigned int                        mFrameTimeOut;

        // \brief	if true then Timeout message are ignored and don't generate log
        bool mIgnoreTimeout;

        boost::timed_mutex  mCallBackLock;

        // Registered callback function
        std::function<void(std::shared_ptr<CBaseStreamImp>, std::shared_ptr<const CBaseFrame>, CInuError)>          mFCallback;

        bool                                    mIsStreaming;

        uint32_t                                mEventBufferSize;

        // Constructor and Destructor
        CBaseStreamImp(std::weak_ptr<CInuSensorImp> iSensor, CIpcMessage::ChannelIDType iChannelID);

        // Service ID - Should be implemented by each service
        virtual CIpcMessage::EServiceType   GetServiceType() const = 0;

        // Streams acquisition thread function (invoked only in non-blocking mode)
        static ThreadFuncReturnType STD_FUNC_CALL      StreamsAcquisitionThread(void* baseStreamChip);

        // Stop acquisition thread
        CInuError StopStreamsAcquisitionThread();
        void  StartStreamAcquisition();
        CInuError  StartStreamAcquisition(unsigned int iTimeout);

        // acquisition from service (USB)
        CInuError StartServiceAcquisition();
        CInuError StopServiceAcquisition();

        static bool SafeStreamsAcquisitionCall(CBaseStreamImp* service);
        static void StreamAcquisitionImpl( CBaseStreamImp* service );

        static CInuError InvokeCallback(std::shared_ptr<CBaseStreamImp> iServiceShared, CIpcMessage::EServiceType serviceType, std::shared_ptr<std::vector<unsigned char>> iMessage, CInuError iMessageResult);

        void InvokeCallbackMethod(std::function<void(std::shared_ptr<CBaseStreamImp>, std::shared_ptr<const CBaseFrame>, CInuError)>& icallBack, std::shared_ptr<CBaseStreamImp>& serviceShared, std::shared_ptr<std::vector<unsigned char>>& data, CInuError& res);
        bool InvokeCallbackMethodSafe(std::function<void(std::shared_ptr<CBaseStreamImp>, std::shared_ptr<const CBaseFrame>, CInuError)>& icallBack, std::shared_ptr<CBaseStreamImp>& serviceShared, std::shared_ptr<std::vector<unsigned char>>& data, CInuError& res);

        /// \brief InvokeServer Sends message to IAFSerives and wait for response
        ///
        /// The method sends an asynchronous message over IPC to the services.
        /// The message is caught in the PipelineManager->AnalyzeMessage method.
        /// \param[in,out]  iService Requested service
        /// \param[in,out]  iOperation operation that should be performed by the service
        /// \param[in,out]  iTimeout Timeout for response
        /// \param[in,out]  ioData Data + Response
        /// \param[in,out]  iEvent Event to trigger when result is received from chip
        /// \return InuDev::CInuError error structure
        CInuError       InvokeServer(CIpcMessage::EServiceType iService,
            CIpcMessage::EOperationType iOperation,
            unsigned int iTimeout,
            std::shared_ptr<std::vector<InuDev::byte>>& ioData, std::shared_ptr<void> iEvent = nullptr) const;


        CInuError GetEventMessages(std::shared_ptr<EventCallBackNode> iEventListObject,
            unsigned int iTimeout ,
            std::shared_ptr<void> iEvent,
            std::list<std::shared_ptr<CIpcMessage>>& messageList);


        //Bind the local callback member to the callback with the derived type
        template <typename Stream, typename Frame, typename ReturnValue>
        CInuError SetCallbackAndStartAquisition(std::function<ReturnValue(std::shared_ptr<Stream>, std::shared_ptr<const Frame>, CInuError)> &function, unsigned int iTimeout);
        CInuError UnSetCallback();

        // Preconditions for Streams functions, returns true if operation should be performed and false otherwise.
        // If false is returned then oError indicates it operation is allowed.
        CInuError virtual BaseInit();
        CInuError virtual BaseInit(std::shared_ptr<std::vector<unsigned char>>& iData);
        CInuError virtual BaseStart();
        CInuError virtual BaseStart(std::shared_ptr<std::vector<unsigned char>>& iData);

        CInuError virtual BaseStop(std::shared_ptr<std::vector<unsigned char>> iData = nullptr);
        CInuError virtual BaseTerminate(std::shared_ptr<std::vector<unsigned char>> iData = nullptr);

        CInuError  SetEventBufferSize(uint32_t iBufferSize);

        ESerializationType SerializationType() const;

        bool IsTerminalError( CInuError res ) const;

        // Deserialize input buffer into CBaseFrameImp object
        CBaseFrameImp*   Deserialize(const std::vector<InuDev::byte>& iBuffer);

    private:
        std::recursive_mutex mStateLock;
        mutable InuCommon::BLock mEventsLock;

        mutable std::shared_ptr<void> mAcquisitionThreadEvent;

        virtual CBaseFrameImp* CreateFrame() = 0;
    };

    //////////////////////////////////////////////////////////////////////
    //                      INLINE FUNCTIONS                            //
    //////////////////////////////////////////////////////////////////////

    template <typename STREAM, typename FRAME, typename RETURNED>
    CInuError CBaseStreamImp::SetCallbackAndStartAquisition(std::function<RETURNED(std::shared_ptr<STREAM>, std::shared_ptr<const FRAME>,  CInuError)> &function, unsigned int iTimeout)
    {
        CInuError retCode = eStatusOK;
        if (function)
        {
            {
                boost::unique_lock<boost::timed_mutex> lock(mCallBackLock, boost::defer_lock);
                if (!lock.try_lock_for(boost::chrono::milliseconds(InuCommon::COsUtilities::DEADLOCK_TIMEOUT)))
                {
                    RETURN_EXCEPT_STREAMS_ARGS(eFailedToUnregister, CIpcMessage::ServiceName(GetServiceType()) + " Callback is stuck, can't release object");
                }
                mFCallback = std::bind(CastAndCall<decltype(function), CBaseStreamImp, const CBaseFrame>, function, std::placeholders::_1, std::placeholders::_2, std::placeholders::_3);
            }
            retCode = StartStreamAcquisition(iTimeout);
        }
        else
        {
            retCode = UnSetCallback();
        }
        return retCode;
    }

    inline std::string InuDev::CBaseStreamImp::GetMemoryMappedName() const
    {
        if (mMemoryMappedArea != nullptr)
        {
            return mMemoryMappedArea->mContainer.mName;
        }
        return std::string();
    }

    inline  void CBaseStreamImp::SetMessagesTimeout(uint32_t iBasicTimeout)
    {
        InuDev::CBaseStreamImp::BASIC_TIMEOUT = iBasicTimeout;
        InuDev::CBaseStreamImp::LONG_TIMEOUT = 20 * CBaseStreamImp::BASIC_TIMEOUT;
    }

}

#endif
