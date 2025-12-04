#ifndef __IMAGEFRAMEIMP_H__
#define __IMAGEFRAMEIMP_H__

#include "StreamsExport.h"

#include "ImageFrame.h"
#include "General/BaseGeneralFrameImp.h"

#include "Locks.h"

namespace InuDev
{

    ///////////////////////////////////////////////////////////////////////
    // Class: CImageFrameImp
    // Role: Represents Image (Frame) which is used internally by IAF
    // Inherits:
    //      CImageStreamExt - Stream which represents image and exported by IAF API
    //      CBaseFrameImp - Interface for serialization of IAF stream
    //      IShMemoryContainer - Interface for Shared memory management
    // Responsibilities:
    //      1. Knows the Image format
    //      2. Knows Min/Max disparity of Depth Image.
    // Comments:
    ///////////////////////////////////////////////////////////////////////

    class CImageFrameImp : public CImageFrame, public CBaseGeneralFrameImp
    {
    public:

        // Constructors
        // ------------
        INUSTREAMS_API CImageFrameImp() : CImageFrame() , mDisparityOffsetValue(0), mExposureParamMutex(new InuCommon::BLock){}
        INUSTREAMS_API CImageFrameImp(
            unsigned int iWidth,          // full buffer width
            unsigned int iHeight,
            unsigned int iImageWidth,     // real size of image inside the buffer
            unsigned int iImageHeight,
            unsigned short iStartX,
            unsigned short iStartY,
            unsigned int iFormat);        // input format


        INUSTREAMS_API CImageFrameImp(InuDev::byte*  iData,
            unsigned int iWidth,         // full buffer width
            unsigned int iHeight,
            unsigned int iImageWidth,    // real size of image inside the buffer
            unsigned int iImageHeight,
            unsigned short iStartX,      // X offset inside the buffer
            unsigned short iStartY,
            unsigned int iFormat,
            bool iOwnData = true);

        // Copy and operator=, no need to override the move operators
        INUSTREAMS_API CImageFrameImp(const CImageFrameImp&);
        INUSTREAMS_API CImageFrameImp& operator=(const CImageFrameImp&);

        /// \brief    Destructor.
        INUSTREAMS_API virtual ~CImageFrameImp();

        using CImageFrame::Width;
        void Width(unsigned int iWidth ) { mWidth = iWidth; }

        INUSTREAMS_API virtual void Serialize(std::vector<byte>& oBuffer, ESerializationType iSerializationType, uint32_t iVersionNumber) const override;

        INUSTREAMS_API virtual size_t Deserialize(const std::vector<InuDev::byte>& iBuffer, CSerializationParams& iSerializationParams) override ;

        INUSTREAMS_API virtual CBaseFrameImp* Clone(bool iDeepCopy = true) const override;
        INUSTREAMS_API virtual CBaseFrameImp& Assignment(const CBaseFrameImp& iInput) override { return CImageFrameImp::operator=((const CImageFrameImp&)iInput); }

        INUSTREAMS_API virtual  void CopyImageValues(const CImageFrameImp& iOriginal, bool iOnlyMetaData=true, bool iCopyFormat = false);

        INUSTREAMS_API virtual const CBaseFrame& GetFrame() const  override { return *this; }
        INUSTREAMS_API virtual CBaseFrame& GetFrame() override { return *this; }

        uint32_t GetDisparityOffsetValue()   const { return mDisparityOffsetValue; }
        void SetDisparityOffsetValue(uint32_t input) { mDisparityOffsetValue = input; }

        uint32_t GetNumOfInvalidDepthPixels() const { return mNumOfInvalidDepthPixels; }
        void SetNumOfInvalidDepthPixels(uint32_t numOfInvalid) { mNumOfInvalidDepthPixels = numOfInvalid; }

        inline void SetExposureParams(std::map<uint32_t, CExposureParams>& iExposureParams)
        {
            InuCommon::WriteLock lock(*mExposureParamMutex);
            mExposureParams.clear();
            for (std::pair<uint32_t, CExposureParams> elem : iExposureParams)
            {
                mExposureParams.insert(std::make_pair(elem.first, elem.second));
            }
        }

        inline void SetReadoutTime(uint64_t iReadoutTime)
        {
            mReadoutTime = iReadoutTime;
        }

        void SetNumberOfInterleavedImages(uint32_t iNumberOfInterleavedImages) { mNumInterleavedImages = iNumberOfInterleavedImages; }
        uint32_t GetNumberOfInterleavedImages() const { return mNumInterleavedImages; }

        void SetDepthScale(unsigned int iDepthScale) { mDepthScale = iDepthScale; }

        void SetDepthPosition(unsigned int iDepthPosition) { mDepthPosition = iDepthPosition; }

        bool IsDepthImage() const;

        void SetDepthRegistrationType(EAlgorithmSource iDepthRegistrationType) { mDepthRegistrationType = iDepthRegistrationType; }
       
        void SetUndistortionType(EAlgorithmSource iUndistortionType) { mUndistortionType = iUndistortionType; }

        float GetDisparityDepthScale() const { return mDisparityDepthScale; }
        void SetDisparityDepthScale(float iScale) {  mDisparityDepthScale = iScale; }

    private:
		uint32_t   mDisparityOffsetValue;

        // Dpeth scale that is used in the disparity channel 
        float mDisparityDepthScale = 1.0f;

        /// \brief    Number of Interleaved images in the frame.
        unsigned int mNumInterleavedImages;

        // Must be a pointer, otherwize it fails in compilation since the mutex doesn't have a copy
        InuCommon::BLock* mExposureParamMutex;

        bool  DeserializeExposureParams(const std::vector<InuDev::byte>& iBuffer,size_t& pos, uint32_t iVersionNumber);
        char* SerializeExposureParams(char* place, uint32_t iVersionNumber) const;


        //allow VideoFrameImp to access and change its inner frames.
        friend struct CStereoImageFrameImp;
    };


    inline bool CImageFrameImp::IsDepthImage() const
    {
        return  (mFormat == eDepth);
    }
}

#endif
