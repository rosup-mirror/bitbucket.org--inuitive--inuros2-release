#ifndef __YAML_UTILS_H__
#define __YAML_UTILS_H__

#include "CommonUtilitiesDefs.h"

#ifdef _MSC_VER
#pragma warning(push)
#pragma warning(disable : 4251)
#endif

namespace YAML { 
    class Node;
}

namespace  InuCommon
{
    ////////////////////////////////////////////////////////////////////////
    /// \brief    This class includes YAML utilities
    ////////////////////////////////////////////////////////////////////////
    class COMMONUTILITIES_API CYamlUtilities
    {
    public:
        static void Merge(YAML::Node target, YAML::Node const& source);
    };
}

#ifdef _MSC_VER
#pragma warning(pop)
#endif

#endif //  __YAML_UTILS_H__