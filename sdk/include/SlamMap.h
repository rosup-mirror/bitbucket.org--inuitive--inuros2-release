
#ifndef __SLAM_MAP__
#define __SLAM_MAP__

/**
 * @brief Abstract CSlamMap interface.
 *
 * This abstract class defines the methods to be implemented by classes
 * that provide the functionality of an CSlamMap (Interface for Map) using
 * different underlying map implementations.
 *
 * @tparam Key The key type.
 * @tparam Value The value type.
 */

#include "InuDefs.h"

namespace InuDev
{
    class CSlamMap
    {
    public:
        typedef uint32_t MapPointIndex;
        typedef InuDev::CPoint<3, float> MapPoint;
        typedef std::pair<const MapPointIndex, MapPoint> MapPointPair;

        /**
         * @brief Virtual destructor.
         */
        virtual ~CSlamMap() {}

        /**
        * @brief Accesses the value associated with a key.
        *
        * @param key The key to access.
        * @return Reference to the value associated with the key.
        */
        virtual MapPoint& operator[](const MapPointIndex& iKey) = 0;

        /**
        * @brief Accesses the value associated with a key.
        *
        * @param key The key to access.
        * @return Reference to the value associated with the key.
        * @throw std::out_of_range if the key is not found.
        */
        virtual MapPoint& at(const MapPointIndex& iKey) = 0;

        /**
         * @brief Returns the size of the map.
         *
         * @return The size of the map.
         */
        virtual size_t size() = 0;

        /**
        * @brief Checks if a key exists in the map.
        *
        * @param key The key to check.
        * @return True if the key exists, false otherwise.
        */
        virtual bool contains(const MapPointIndex& iKey) = 0;

        /**
         * @brief Clears the map, removing all key-value pairs.
         */
        virtual void clear() = 0;

        //itterator related        
        /**
         * @brief move the itteratior to the begin of the map.
         */
        virtual bool GoToBegin() = 0;

        /**
         * @brief move itteratior to the end of the map.
         */
        virtual bool GoToEnd() = 0;

        /**
         * @brief move the itteratior to the next node in the map.
         * And if if in the end - return false.
         */
        virtual bool GoToNext() = 0;

        /**
         * @brief move the itteratior to the preview node in the map.
         * And if if in the begin - return false.
         */
        virtual bool GoToPrev() = 0;

        /**
         * @brief check if the itteratior is in the end of the map.
         */
        virtual bool IsInEnd() = 0;

        /**
         * @brief check if the itteratior is in the begin of the map.
         */
        virtual bool IsInBegin() = 0;

        /**
         * @brief get value from current position of the itteratior in the map.
         */
        virtual CSlamMap::MapPointPair& GetCurrent() = 0;

        /**
         * @brief Check if the map was initilized.
         */
        virtual bool IsCreated() = 0;
    };
}

#endif //__SLAM_MAP__