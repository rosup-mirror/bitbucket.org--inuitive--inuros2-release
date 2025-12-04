#include "SlamMapImp.h"

#include "SlamMapImp.h"
#include "SlamStreamImp.h"
#include "Logger.h"
#include "IAFExceptions.h"

using namespace InuDev;
using namespace std;

CSlamMapImp::CSlamMapImp(
    const std::string& iSharedMapFileName,
    const std::string& iSharedMapName
)
    : mSharedMapFileName(iSharedMapFileName)
    , mSharedMapName(iSharedMapName)
{}

CSlamMapImp::~CSlamMapImp()
{}


InuDev::CInuError CSlamMapImp::Create()
{
    try
    {
        mSegment = bip::managed_mapped_file(boost::interprocess::open_only, SLAM_MAP_FILE_NAME);

        //Assign allocator 
        typedef bip::allocator<CSlamMap::MapPointPair, boost::interprocess::managed_mapped_file::segment_manager> ShmemAllocator;

        //The map
        typedef bip::map<CSlamMap::MapPointIndex, CSlamMap::MapPoint, std::less<CSlamMap::MapPointIndex>, ShmemAllocator> MySHMMap;

        //Initialize the shared memory STL-compatible allocator
        ShmemAllocator alloc_inst(mSegment.get_segment_manager());

        //access the map in SHM through the offset ptr                                                         
        mMap = mSegment.find<MySHMMap>(mSharedMapName.c_str()).first;
    }
    catch (std::exception& e)
    {
        RETURN_EXCEPT_STREAMS_ARGS(eSharedMemoryException, std::string("Failed in CSlamMapImp::Create() - error  ") + e.what());
    }
    return eOK ;
}

CSlamMap::MapPoint& CSlamMapImp::operator[](const CSlamMap::MapPointIndex& iKey)
{
    return (*mMap)[iKey];
}

CSlamMap::MapPoint& CSlamMapImp::at(const CSlamMap::MapPointIndex& iKey)
{
    return mMap->at(iKey);
}

bool CSlamMapImp::contains(const CSlamMap::MapPointIndex& iKey) 
{
    if (!mMap)
    {
        return false;
    }
    auto it = mMap->find(iKey);
    return it != mMap->end();
    //return mMap->contains(iKey);
}

size_t CSlamMapImp::size() 
{
    if (!mMap)
    {
        return 0;
    }
    return mMap->size();
}

void CSlamMapImp::clear()
{
    if (mMap)
    {
        mMap->clear();
    }
}

bool CSlamMapImp::IsCreated()
{
    return mMap != nullptr;
}

bool CSlamMapImp::GoToBegin()
{
    if (!mMap)
    {
        return false;
    }
    mIterator = mMap->begin();

    return true;
}

bool CSlamMapImp::GoToEnd()
{
    if (!mMap)
    {
        return false;
    }
    mIterator = mMap->end();
    return true;
}

bool CSlamMapImp::GoToNext()
{
    if (mIterator == mMap->end())
    {
        return false;
    }
    mIterator++;
    return true;
}

bool CSlamMapImp::GoToPrev()
{
    if (mIterator == mMap->begin())
    {
        return false;
    }
    mIterator--;
    return true;
}

bool CSlamMapImp::IsInEnd()
{
    return mIterator == mMap->end();
}

bool CSlamMapImp::IsInBegin()
{
    return mIterator == mMap->begin();
}

CSlamMap::MapPointPair& CSlamMapImp::GetCurrent()
{
    return *mIterator;
}