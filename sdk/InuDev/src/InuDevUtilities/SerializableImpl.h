
#ifndef __SERIALIZABLEIMPL_H__
#define __SERIALIZABLEIMPL_H__


#include "OSUtilities.h"


namespace InuDev
{

    #define COPY_TO_PLACE(member,place)  \
    (InuCommon::COsUtilities::memcpy((char*)place, sizeof(member), (char*)&member,sizeof(member)), (char*)(place + sizeof(member)));

    inline bool CopyFromBuffer(const std::vector<unsigned char>& iBuffer, size_t& ioPos, size_t iMemberSize, void* oMember)
    {
        if (iBuffer.size() - ioPos < iMemberSize)
        {
            return false;
        }
        InuCommon::COsUtilities::memcpy((char*)oMember, iMemberSize, &iBuffer[ioPos],iMemberSize ); 
        ioPos += iMemberSize;
        return true;
    }

    inline bool CopyFromData(const char* iData, size_t& ioPos, size_t iMemberSize, void* oMember)
    {
        InuCommon::COsUtilities::memcpy((char*)oMember, iMemberSize, iData + ioPos, iMemberSize);
        ioPos += iMemberSize;
        return true;
    }
}

#endif
