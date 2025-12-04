#ifndef __SLAMSTREAMIMP_H__
#define __SLAMSTREAMIMP_H__

#include <tuple>

#include "General/BaseStreamImp.h"
#include "General/BaseGeneralFrameImp.h"
#include "SlamFrame.h"
#include "SlamStream.h"

namespace InuDev
{
    constexpr char SLAM_SHARED_MAP_NAME[] = "InuSlamSharedMemoryMapName";
    constexpr char SLAM_MAP_FILE_NAME[] = "InuSlamMappedMemoryFile.dat";

    ////////////////////////////////////////////////////////////////////////
    /// \brief    Slam frame provided by CSlamStream
    ///
    /// Role: Data of one Slam frame
    ////////////////////////////////////////////////////////////////////////
    class CSlamFrameImp
        : public CBaseGeneralFrameImp
        , public CSlamFrame
    {
    public:        
        /// \brief    Constructs empty (zero size) frame
        INUSTREAMS_API CSlamFrameImp();

        /// \brief    Constructs empty (zero size) frame
        INUSTREAMS_API CSlamFrameImp(uint32_t bufferSize);

        INUSTREAMS_API ~CSlamFrameImp() {}

        INUSTREAMS_API virtual void Serialize(
            std::vector<InuDev::byte>& oBuffer, 
            ESerializationType iSerializationType, 
            uint32_t iVersionNumber
        ) const override;

        INUSTREAMS_API virtual size_t Deserialize(
            const std::vector<InuDev::byte>& iBuffer, 
            CSerializationParams& iSerializationParams
        ) override;

        INUSTREAMS_API virtual CBaseFrameImp* Clone(bool iDeepCopy=true) const override;
        INUSTREAMS_API virtual CBaseFrameImp& Assignment(const CBaseFrameImp& iInput) override;

        INUSTREAMS_API virtual const CBaseFrame& GetFrame() const override { return *this; }
        INUSTREAMS_API virtual CBaseFrame& GetFrame() override { return *this; }

        static CInuError LoadSlamInfo();

    private:
        static std::map<int, std::string> sSlamStateMap;
        static std::map<int, std::string> sSlamInternalStateMap;
    };

    ///////////////////////////////////////////////////////////////////////
    // \brief Slam stream implementation class
    //
    // Role: Represents Slam orientation service of NU3000 Chip
    //
    // Responsibilities:
    //      1. Implements the abstract methods of CSlamStream
    //
    ///////////////////////////////////////////////////////////////////////
    class CSlamStreamImp :  public CBaseStreamImp, public CSlamStream
    {
    public:

        CSlamStreamImp(std::weak_ptr<CInuSensorImp> iSensor, CIpcMessage::ChannelIDType iChannelID);
        virtual ~CSlamStreamImp();
       
        // Overwrite CSlamStreamImp abstract methods:
        // ----------------------------------------
        // Acquire one video image stream
        virtual CInuError   GetFrame(std::shared_ptr<const CSlamFrame>& oFrame, unsigned int iTimeout = CBaseStream::FPS_BASED_TIMEOUT) override;

        // Init/Finalize the service
        virtual CInuError Init() override;
        
        virtual CInuError Init(
            const Slam::CTransformationsParams& iTransformations,
            bool iExposeMap = false,
            EDebugTraceMode iDebugTrace = EDebugTraceMode::eDefault
            ) override;

        virtual CInuError GetTransformationsParams(
            Slam::CTransformationsParams& oParams
        ) override;

        virtual CInuError         Terminate() override;

        // Start/Stop video images acquisition
        virtual CInuError         Start() override;
        
        virtual CInuError         Register(
            CSlamStream::CallbackFunction iCallback,
            unsigned int iTimeout = CBaseStream::FPS_BASED_TIMEOUT
        ) override;

        virtual CInuError         Stop() override;
        virtual CInuError         GetChannel(uint32_t& oChannelID) override { return CBaseStreamImp::GetChannel(oChannelID); }
        virtual CInuError         GetChannel(std::string& oChannelID) override { return CBaseStreamImp::GetChannel(oChannelID); }

        virtual const CBaseStream& GetStream() const override { return *this; }
        virtual CBaseStream& GetStream() override { return *this; }

        virtual EStreamState State() const override { return EStreamState(mState); }

        virtual void   SetFrameTimeout(unsigned int iTimeout) override  { mFrameTimeOut = iTimeout; }

        // Slam pose can be set from the external application.
        // The pose can be set at Init, can be set during trackingand reset the internal database(init from scratch), or set without resetting the internal database.
        // Setting during execution is not yet supported.
        virtual CInuError SetSlamPose(
            const Slam::CSetPose& iPose
        ) override;

        // Enable to saveand load slam map
        virtual CInuError LoadSlamMap(
            const std::string& iPath    // string to the location of the saved map
        ) override;

        virtual CInuError SaveSlamMap(
            const std::string& iPath    // string to the location of the saved map
        ) override;

        virtual CInuError GetSlamMap(
            std::shared_ptr<CSlamMap>& oMapPoints
        ) override;

        virtual CInuError GetSlamTrajectory(
            CSlamStream::Trajectory*& oSlamTrajectory,
            bool ibClear
        ) override;

        virtual CInuError GetFrame(std::shared_ptr<const CBaseFrame>& oFrame, unsigned int iTimeout = CBaseStream::FPS_BASED_TIMEOUT) override;
        virtual CInuError Register(CBaseStream::CallbackFunction iCallback, unsigned int iTimeout = CBaseStream::FPS_BASED_TIMEOUT) override;

        INUSTREAMS_API static void SerializeSetPoseParams(
            std::vector<InuDev::byte>& iBuffer,
            const Slam::CSetPose& oParams
        );
        INUSTREAMS_API static size_t DeserializeSetPoseParams(
            const std::vector<InuDev::byte>& iBuffer,
            Slam::CSetPose& oParams,
            const size_t iStartPos = 0
        );

        INUSTREAMS_API static void SerializeTransformationsParams(
            std::vector<InuDev::byte>& oBuffer,
            const Slam::CTransformationsParams& iParams
        );
        INUSTREAMS_API static size_t DeserializeTransformationsParams(
            const std::vector<InuDev::byte>& iBuffer,
            Slam::CTransformationsParams& oParams,
            const size_t iStartPos = 0
        );

        INUSTREAMS_API static void SerializeMapInfo(
            std::vector<InuDev::byte>& oBuffer, 
            const std::string& iMapFileMane
        );

        INUSTREAMS_API static bool DerializeMapInfo(
            const std::vector<InuDev::byte>& iBuffer,
            std::string& oMapFileMane,
            const size_t iStartPos = 0
        );

    protected:
        // Overwrite CBaseStreamImp abstract methods:
        // ----------------------------------------

        virtual CIpcMessage::EServiceType   GetServiceType() const override { return CIpcMessage::eSlam; }

    private:

        virtual CBaseFrameImp* CreateFrame() override { return new CSlamFrameImp; }

        std::shared_ptr<CSlamMap>  mMapPoints;

        bool mTrackingLostBetweenKeyFrames = false;
        CSlamStream::Trajectory mTrajectory;
        void InternalCallback(
            std::shared_ptr<CSlamStream> iStream, 
            std::shared_ptr<const CSlamFrame> iFrame, 
            CInuError iRetCode);
        CSlamStream::CallbackFunction mUserCallback = nullptr;
    };
}

#endif  // __SLAMSTREAMIMP_H__
