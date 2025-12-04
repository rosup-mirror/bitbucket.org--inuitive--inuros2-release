
#ifndef __MEMORYMAPPOOL_H__
#define __MEMORYMAPPOOL_H__

#include "MessageQueueDefinitions.h"
#include "Locks.h"
#include "MemoryAllocators.h"
#include <map>
#include <memory>



namespace InuDev
{ 

    class CMemoryFileMappedArea
    {
    public:
        CMemoryFileMappedArea(const std::string& name, bool iReadOnly);
        CSharedMemoryBlockContainer mContainer; 
        std::unique_ptr<boost::interprocess::mapped_region>          mRegion;
        std::unique_ptr<boost::interprocess::shared_memory_object>   mShmObj;        
    };

    class CMemoryAshmemMappedArea
    {
    public:
        CMemoryAshmemMappedArea(const std::string& name, bool iReadOnly);
        ~CMemoryAshmemMappedArea();
        CSharedMemoryBlockContainer mContainer;
    };


#ifdef __ANDROID__
    typedef CMemoryAshmemMappedArea CMemoryMappedArea;
#else
    typedef CMemoryFileMappedArea CMemoryMappedArea;
#endif


    class CMemoryMapPool
    {
    public:
        void Clear();

        std::shared_ptr<CMemoryMappedArea> Get(const std::string& iMemoryName, bool iReadOnly);

        static std::shared_ptr<CMemoryMapPool> Instance();

    private:

       std::map<std::string, std::weak_ptr<CMemoryMappedArea>> mMemoryMap;
       InuCommon::BLock mMapLock;
    };

}

#endif

