
#include "GeneralFrame.h"
#include "OSUtilities.h"

using namespace InuDev;
using namespace std;


//////////////////////////////////////////////////////////////////////
//                      CLASS CGeneralFrame IMPLEMENTATION       //
//////////////////////////////////////////////////////////////////////

CGeneralFrame::CGeneralFrame() :
    CBaseFrame(),
    mData(nullptr),
    mDataSize(0),
    mReleaseData(true)
{
}

CGeneralFrame::CGeneralFrame(uint32_t iBufferSize) :
    CBaseFrame(),
    mData((byte*)InuCommon::COsUtilities::AllocteBuffer(iBufferSize)),
    mDataSize(iBufferSize),
    mReleaseData(true)
{
}

CGeneralFrame::CGeneralFrame(InuDev::byte* iBuffer, uint32_t iBufferSize, bool iOwnData) :
    CBaseFrame(),
    mData(iBuffer),
    mDataSize(iBufferSize),
    mReleaseData(iOwnData)
{
}

CGeneralFrame::CGeneralFrame(const CGeneralFrame& input) :
    CBaseFrame(input),
    mDataSize(input.mDataSize)
{
    mData = (byte*)InuCommon::COsUtilities::AllocteBuffer(mDataSize);
    InuCommon::COsUtilities::memcpy(mData, mDataSize, input.mData, mDataSize);
    mReleaseData = true;
}

CGeneralFrame::CGeneralFrame( CGeneralFrame&& input ) : CBaseFrame(input)
{
    mData = input.mData;
    mDataSize = input.mDataSize;
    mReleaseData = input.mReleaseData;

    input.mData = nullptr;
    input.mDataSize = 0;
}

CGeneralFrame::~CGeneralFrame()
{
    if (mReleaseData) 
    {
        InuCommon::COsUtilities::FreeBuffer((char*)mData, mDataSize); 
    }
}

void CGeneralFrame::Init(uint32_t iBufferSize)
{
    mData = ((byte*)InuCommon::COsUtilities::AllocteBuffer(iBufferSize));
    mDataSize = iBufferSize;
    mReleaseData = true;
}

InuDev::byte* CGeneralFrame::ExtractDataBuffer()
{
    mReleaseData = false;
    InuDev::byte* tempPtr = mData;
    mData = nullptr;
    return tempPtr;
}

CGeneralFrame& CGeneralFrame::operator=(const CGeneralFrame& input)
{
    if (this == &input)
        return *this;

    uint32_t oldMemsize = mDataSize;

    CBaseFrame::operator=(input);

    mDataSize = input.mDataSize;

    if (mReleaseData)
    {
        if (oldMemsize != mDataSize)
        {
            InuCommon::COsUtilities::FreeBuffer((char*)mData, oldMemsize); 
            mData = (byte*)InuCommon::COsUtilities::AllocteBuffer(mDataSize);
        }
    }
    else 
    {
        mData = (byte*)InuCommon::COsUtilities::AllocteBuffer(mDataSize);
    }

    mReleaseData = true;
    InuCommon::COsUtilities::memcpy(mData, mDataSize, input.mData, mDataSize);

    return *this;
}

CGeneralFrame& CGeneralFrame::operator=( CGeneralFrame&& input )
{
    if (this == &input)
        return *this;

    CBaseFrame::operator=(std::move(input));

    if (mReleaseData)
    {
        InuCommon::COsUtilities::FreeBuffer((char*)mData, mDataSize);
    }
    mData = input.mData;
    mReleaseData = input.mReleaseData;
    mDataSize = input.mDataSize;

    input.mData = nullptr;

    return *this;
}
