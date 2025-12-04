
#ifndef __CONTROLLERSTREAM_H__
#define __CONTROLLERSTREAM_H__

#include <map>
#include <string>
#include <vector>
#include <climits>
#include "InuSensorExt.h"

#include "General/BaseStreamImp.h"
#include "ImageFrame.h"

#include  <map>
#include  <vector>

namespace InuDev
{
    struct CDeviceParamsImp;

    struct CControllerParams
    {
        unsigned int mAddress;
        unsigned int mData;
        unsigned int mSize;
        EPhaseNumber mPhase;
        ESensorName   mSensor;
        char mFileName[MAX_PATH];      // Registers file
        bool mVerify;               // "true" - verify that the load operation succeeds (performance overhead)
    };

	// Deprecated - only for backward compatibility
    struct CSensorTemperatureParams
    {
        enum  ESensorTemperatureType
        {
            eSensor1 = 0,
            eSensor2
        };

        ESensorTemperatureType mSensorType;
        float mTemperature;
    };

    ////////////////////////////////////////////////////////////////////////
    /// \brief Brief description, ends with empty line
    ///
    /// Class:
    ///
    /// Role:
    ///
    /// Inherits:
    ///
    /// Responsibilities:
    ///      1.
    ///      2.
    ///
    /// Comments:
    ////////////////////////////////////////////////////////////////////////
    class CControllerStreamImp : public CBaseStreamImp, public CBaseOutputStream
    {

    public:
        CControllerStreamImp(std::weak_ptr<CInuSensorImp> iSensor, CIpcMessage::ChannelIDType iChannelID) : CBaseStreamImp(iSensor, iChannelID) {}
        virtual ~CControllerStreamImp();

    public:

        // Init/Finalize the service
        virtual CInuError Init() override;
        virtual CInuError Init(const CDeviceParamsImp& iParams);


        virtual CInuError Terminate()override;
        virtual CInuError Start() override {return 0;}

        virtual CInuError Stop() override {return 0;}
        virtual CInuError GetChannel(uint32_t& oChannelID) override { return eChannelIDInvalid; }
        virtual CInuError GetChannel(std::string& oChannelID) override { return eChannelIDInvalid; }

		/// \brief SetRegister Sets a register value in the firmware
        /// \param[in]  iAddress register address
        /// \param[in]  iData new register value
        /// \return CInuError 
        virtual CInuError SetRegister(unsigned int iAddress, unsigned int iData) const;
        

        virtual CInuError SetPhaseRegister(unsigned int iAddress, unsigned int iData, EPhaseNumber iPhase) const;

        /// \brief GetRegister Gets a register value from the firmware
        /// \param[in,out]  iAddress register address
        /// \param[out]  iData register value
        /// \return CInuError
        virtual CInuError GetRegister(unsigned int iAddress, unsigned int &iData) const;

        /// \brief Load Registers from file
        /// \param[in]  iFileName file name containing registers values
        /// \param[in]  iVerify - if it is true then the function checks that load succeeds (by reading the value of each register) and
        ///                       then the loading time is increased.
        /// \return CInuError
        virtual CInuError LoadRegistersFromFile(const std::string &iFileName, bool iVerify) const;

        virtual CInuError GetTargetVersion(std::map<CEntityVersion::EEntitiesID, CEntityVersion>& version);

        /// \brief    Reload persistent configurable parameters
        /// \param[in] iClient    reload for client (IAFClient).
        /// \param[in] iServer    reload for server (IAFServer).
        /// \return CInuError
        virtual CInuError ReloadConfiguration(bool iClient, bool iServer);

        /// \brief    Show (in log file) statistics data which is collected by the FW
        /// \return CInuError
        virtual CInuError ShowStatistics();

        virtual EStreamState State() const override {return EStreamState(mState); }

        virtual void SetFrameTimeout(unsigned int iTimeout) override  { mFrameTimeOut = iTimeout; }

        /// \brief  Enable/Disable Calibration mode TODO: remove this function due to bypass changes in API
        /// \return CInuError
        virtual CInuError EnableODPCalibrationMode(bool iEnabled) const;

        virtual CInuError SetProjectorLevel(EProjectorLevel iLevel, EProjectors iProjector) const;
        virtual CInuError GetProjectorLevel(EProjectorLevel& iLevel, EProjectors iProjector) const;

        virtual const CBaseStream& GetStream() const override { return *this; }
        virtual CBaseStream& GetStream() override { return *this; }
        virtual bool InitStreamBeforeStartSensorAllowded() override { return true; }

        virtual CInuError FlashCalibration(const std::string& iCalibrationFolder, const std::string& iCode, uint32_t iFlashWaitTime) const;

        virtual CInuError EraseCalibration(const std::string& iCode) const;

        virtual CInuError GetFrame(std::shared_ptr<const CBaseFrame>& oFrame, unsigned int iTimeout = CBaseStream::FPS_BASED_TIMEOUT) override;
        virtual CInuError Register(CBaseStream::CallbackFunction iCallback, unsigned int iTimeout = CBaseStream::FPS_BASED_TIMEOUT) override;

    protected:
        // Overwrite CBaseStreamImp abstract methods:
        // ----------------------------------------
        virtual CIpcMessage::EServiceType   GetServiceType() const override { return CIpcMessage::eController; }

    private:
        virtual CBaseFrameImp* CreateFrame() override { return nullptr; }

        bool CheckFlashCode(const std::string& iCode) const;
    };
}

#endif // __CONTROLLERSTREAM_H__

