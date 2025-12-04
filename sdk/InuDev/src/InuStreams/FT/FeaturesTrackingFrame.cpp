#include "FeaturesTrackingFrame.h"
#include "OSUtilities.h"
#include <cstring>

InuDev::CFeaturesTrackingFrame::CFeaturesTrackingFrame()
    : CGeneralFrame()
    , mOutputType(InuDev::FeaturesTracking::eRaw)
	, mImageWidth(0)
	, mImageHeight(0)
    , mKPNumber(0)
{
}

InuDev::CFeaturesTrackingFrame::CFeaturesTrackingFrame(uint32_t iBufferSize)
    : CGeneralFrame(iBufferSize) 
{
}

InuDev::CFeaturesTrackingFrame::~CFeaturesTrackingFrame()
{
}

const InuDev::byte* InuDev::CFeaturesTrackingFrame::GetRawData() const
{
    return GetData();
}

InuDev::FeaturesTracking::CParsedData* InuDev::CFeaturesTrackingFrame::GetParsedData() const
{
    if (mOutputType == InuDev::FeaturesTracking::eParsed)
    {
        return (InuDev::FeaturesTracking::CParsedData*)GetData();
    }
    else
    {
        return nullptr;
    }
}

InuDev::FeaturesTracking::CProcessedData* InuDev::CFeaturesTrackingFrame::GetProcessedData() const
{
    if (mOutputType == InuDev::FeaturesTracking::eProcessed)
    {
        return (InuDev::FeaturesTracking::CProcessedData*)GetData();
    }
    else
    {
        return nullptr;
    }
}

uint16_t InuDev::CFeaturesTrackingFrame::GetImageWidth() const
{
    return mImageWidth;
}

uint16_t InuDev::CFeaturesTrackingFrame::GetImageHeight() const
{
    return mImageHeight;
}

InuDev::FeaturesTracking::EOutputType InuDev::CFeaturesTrackingFrame::GetOutputType() const
{
    return mOutputType;
}

uint32_t InuDev::CFeaturesTrackingFrame::GetKeyPointNumber() const
{
    return mKPNumber;
}

uint32_t InuDev::CFeaturesTrackingFrame::GetKeyPointNumberRight() const
{
    return mKPNumberRight;
}

uint32_t InuDev::CFeaturesTrackingFrame::GetKeyPointNumberLeft() const
{
    return mKPNumberLeft;
}

const uint32_t* InuDev::CFeaturesTrackingFrame::GetDescriptor() const
{
    return (uint32_t*)GetData();
}

uint32_t InuDev::CFeaturesTrackingFrame::GetDescriptorSize() const
{
    return InuDev::FeaturesTracking::FT_DESCRIPTOR_SIZE *sizeof(uint32_t);  // descriptor - 512 bit
}