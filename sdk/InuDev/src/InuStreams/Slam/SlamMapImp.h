#ifndef __MAP_POINTS_IMP__
#define __MAP_POINTS_IMP__

/**
 * @brief IMplement CSlamMap interface.
 *
 * This class defines the overrade methods to implemented here
 * that provide the functionality of an CSlamMap (Interface for Map) using
 * different underlying map implementations.
 *
 * @tparam Key The key type.
 * @tparam Value The value type.
 */

#include <boost/interprocess/managed_mapped_file.hpp>
#include <boost/interprocess/allocators/allocator.hpp>
#include <boost/interprocess/containers/map.hpp>

#include "SlamMap.h"
#include "InuError.h"

namespace bip = boost::interprocess;

namespace InuDev
{
    class CSlamMapImp : public CSlamMap
    {
    public:
        typedef bip::allocator<MapPointPair, bip::managed_mapped_file::segment_manager> ShmemAllocator;
        typedef boost::interprocess::map<CSlamMap::MapPointIndex, CSlamMap::MapPoint, std::less<MapPointIndex>, ShmemAllocator> SharedMap;

        CSlamMapImp(
            const std::string& iSharedMapFileName,
            const std::string& iSharedMapName
        );

        /**
         * @brief Create Slam Map Shared Object.
         */
        InuDev::CInuError Create();

        /**
         * @brief Virtual destructor.
         */
        virtual ~CSlamMapImp();

        /**
        * @brief Accesses the value associated with a key.
        *
        * @param key The key to access.
        * @return Reference to the value associated with the key.
        */
        virtual MapPoint& operator[](const MapPointIndex& key)override;

        /**
        * @brief Accesses the value associated with a key.
        *
        * @param key The key to access.
        * @return Reference to the value associated with the key.
        * @throw std::out_of_range if the key is not found.
        */
        virtual MapPoint& at(const MapPointIndex& key)override;

        /**
         * @brief Returns the size of the map.
         *
         * @return The size of the map.
         */
        virtual size_t size()override;

        /**
        * @brief Checks if a key exists in the map.
        *
        * @param key The key to check.
        * @return True if the key exists, false otherwise.
        */
        virtual bool contains(const MapPointIndex& key)override;

        /**
         * @brief Clears the map, removing all key-value pairs.
         */
        virtual void clear()override;

        //itterator related        
        /**
         * @brief move the itteratior to the begin of the map.
         */
        virtual bool GoToBegin()override;

        /**
         * @brief move itteratior to the end of the map.
         */
        virtual bool GoToEnd()override;

        /**
         * @brief move the itteratior to the next node in the map.
         */
        virtual bool GoToNext()override;

        /**
         * @brief move the itteratior to the preview node in the map.
         */
        virtual bool GoToPrev()override;

        /**
         * @brief check if the itteratior is in the end of the map.
         */
        virtual bool IsInEnd()override;

        /**
         * @brief check if the itteratior is in the begin of the map.
         */
        virtual bool IsInBegin()override;

        /**
         * @brief get value from current position of the itteratior in the map.
         */
        virtual CSlamMap::MapPointPair& GetCurrent()override;

        /**
         * @brief Check if the map was initilized.
         */
        virtual bool IsCreated()override;

    private:
        std::string mSharedMapName;
        SharedMap::iterator mIterator;
        
    public:
        std::string     mSharedMapFileName;

        bip::offset_ptr<SharedMap> mMap = nullptr;
        bip::managed_mapped_file mSegment;
    };
}
#endif //__MAP_POINTS_IMP__