/*
* File - IAFFrames.h
*
* This file is part of Inuitive API Framework  and it defines base class of all provided frames
*
*/

#ifndef __BASEFRAMEIMPL_H__
#define __BASEFRAMEIMPL_H__

#include "BaseFrame.h"
#include <boost/version.hpp>
#if defined(BOOST_VERSION) && (BOOST_VERSION > 107000)
#include "IAFExceptions.h"
#else
#include "MemoryMapPool.h"
#endif

namespace InuDev
{
#if defined(BOOST_VERSION) && (BOOST_VERSION > 107000)
    class CMemoryFileMappedArea;
    typedef CMemoryFileMappedArea CMemoryMappedArea;
#endif

    enum ESerializationType
    {
        eSharedMemory,
        eFullSerialization,
        eDirectSerialization,
        eUninitializedSerialization = 1000
    };

    class CSerializationParams
    {
    public:
        //Hold a reference so we can change the original.
        //Assuming there will be one type per stream
        CSerializationParams(std::shared_ptr<CMemoryMappedArea>& iSharedMappedArea) :
            mSharedMappedArea (iSharedMappedArea),
            mCopyLocal(true),
            mReadOnly(true),
            mSerializationType(eSharedMemory)
        {}

        std::shared_ptr<CMemoryMappedArea>& mSharedMappedArea;
        bool mCopyLocal;

        // Deserialize the buffer only for read (for injection it might be false)
        bool mReadOnly;

        ESerializationType  mSerializationType;
    };

    class CBaseStreamImp;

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
    class INUSTREAMS_API CBaseFrameImp
    {
    public:

        struct CBaseFramedeleter
        {
            CBaseFramedeleter(std::shared_ptr<CBaseStreamImp> iParentStream);
            void operator()(const CBaseFrame *p);
            std::weak_ptr<CBaseStreamImp> mParentStream;
            uint32_t mStreamStartCounter = 0;
        };

        virtual ~CBaseFrameImp() {}

        /// \brief    Clear the object contents.
        virtual void Clear() { }

        /// \brief    Create a copy of derived object (virtual copy constructor).
        /// \return CBaseFrame*    Pointer to derived object.
        virtual CBaseFrameImp* Clone(bool iDeepCopy=true) const = 0;

        /// \brief    Copy the contents of derived object (virtual assignment operator).
        /// \param[in] iInput    Copy from.
        /// \return CBaseFrame&    Reference to copied object.
        virtual CBaseFrameImp& Assignment(const CBaseFrameImp& iInput) = 0;

        /// \brief    Object Serialization.
        /// \param[out] oBuffer    Serialized (bytes) buffer
        virtual void Serialize(std::vector<byte>& oBuffer, ESerializationType iSerializationType, uint32_t iVersionNumber) const = 0;

        /// \brief    Object De serialization.
        /// \param[in] iBuffer    Buffer for deserialization
        /// \return size_t    Last buffer index that was used for deserialization
        virtual size_t  Deserialize(const std::vector<byte>& iBuffer, CSerializationParams& iSerializationParams) = 0;

        /// \brief    Mutable reference for frame's common data
        /// \return const CBaseFrame&    Const base object.
        virtual const CBaseFrame& GetFrame() const = 0;

        /// \brief    Non-mutable reference for frame's common data
        /// \return CBaseFrame&    Base object.
        virtual CBaseFrame& GetFrame() = 0;

        uint64_t GetFrameIndexForRecording() const { return mFrameIndexForRecording; }

        void SetFrameIndexForRecording(uint64_t iIndex) { mFrameIndexForRecording = iIndex; }

        /// \brief    release buffer after client finish to us it.
        /// \return Non.
        virtual void ReleaseBuffer(const std::string& iSharedMemoryName) {}

        /// \brief    Hold the buffer before send it to client
        /// \return Non.
        virtual void HoldOnBuffer() {}

        std::string  GetSharedMemoryName() const { return std::string(); }

		static bool GetProjectorParams(uint32_t iProjMode, EProjectorLevel& oLevel, EProjectors& oType);

    protected:

        /// \brief    Used in serialization for multiple versions support
        int            mVersionNumber;

        /// \brief    Index which is used for recorded file names.
        uint64_t mFrameIndexForRecording;

        /// \brief    Base frame (common data) serialization.
        /// \param[out] oBuffer    Serialized (bytes) buffer
        /// \param[out] iBaseObject    Input base object (common data)
        virtual void    Serialize(std::vector<byte>& oBuffer, const CBaseFrame& iBaseObject, uint32_t iVersionNumber) const;

        /// \brief    Base frame (common data) Deserialization.
        /// \param[in] iBuffer    Buffer for deserialization
        /// \param[out] oBaseObject    Deserialized base object (common data)
        /// \return size_t    Last buffer index that was used for deserialization
        virtual size_t  Deserialize(const std::vector<byte>& iBuffer, CBaseFrame& oBaseObject);

        // Protect all constructors so objects will be created only by derived classes.
        CBaseFrameImp();
    };
}

#endif // __BASEFRAME_H__
