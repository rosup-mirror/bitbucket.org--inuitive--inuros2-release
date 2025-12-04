/*
* File - IAFFrames.h
*
* This file is part of Inuitive API Framework  and it defines base class of all provided frames
*
*/


#ifndef __BASEGENERALFRAMEIMPL_H__
#define __BASEGENERALFRAMEIMPL_H__

#include "General/BaseFrameImp.h"
#include "IShMemoryContainer.h"

namespace InuDev
{

    ////////////////////////////////////////////////////////////////////////
    /// \brief    Base class for all NUI frames that are transfered from InuService to InuStreams
    ///
    /// Role: Interface that must be implemented by all derived classes
    ///
    /// Responsibilities:
    ///      1. Knows how to copy the derived objects (Clone and Assignment)
    ///      2. Knows how to copy the serialize and deserialize the object
    ///      3. Provides reference to common data of all NUI frames
    ///
    ////////////////////////////////////////////////////////////////////////
    class CBaseGeneralFrameImp : public CBaseFrameImp, public IShMemoryContainer
    {
    public:

        INUSTREAMS_API virtual ~CBaseGeneralFrameImp() {}

        INUSTREAMS_API virtual void Serialize(std::vector<byte>& oBuffer, ESerializationType iSerializationType, uint32_t iVersionNumber) const override;

        INUSTREAMS_API virtual size_t Deserialize(const std::vector<InuDev::byte>& iBuffer, CSerializationParams& iSerializationParams) override;

        INUSTREAMS_API virtual void SetInternalBuffer(CSharedMemoryBlockContainer& iSmContainer) override;

        INUSTREAMS_API virtual const CSharedMemoryBlockContainer& GetInternalBuffer() const override;

        INUSTREAMS_API virtual void ReleaseBuffer(const std::string& iSharedMemoryName) override;
        INUSTREAMS_API virtual void HoldOnBuffer() override;

        INUSTREAMS_API std::string  GetSharedMemoryName() const { return mSmContainer.mName; }

    protected:

        CSharedMemoryBlockContainer     mSmContainer;

        char* SerializeSharedMemoryContainer(char* place, uint32_t nameSize, uint32_t iVersionNumber) const;
        char* SerializeFullFrame(char* place, uint32_t bufferSize) const;

        // Protect all constructors so objects will be created only by derived classes.
        INUSTREAMS_API CBaseGeneralFrameImp();
    };
}

#endif // __BASEFRAME_H__
