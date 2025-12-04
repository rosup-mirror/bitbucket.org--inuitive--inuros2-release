#ifndef _COMMON_UTILITIE_DEFS_H
#define _COMMON_UTILITIE_DEFS_H

#ifdef COMMONUTILITIES_EXPORTS
    #ifdef __GNUC__
        #if defined(__linux__) || defined(__APPLE__)
            // Linux or macOS: Use visibility attributes
            #define COMMONUTILITIES_API __attribute__ ((visibility ("default")))
        #else
            // Other platforms (e.g., MinGW): Use dllexport
            #define COMMONUTILITIES_API __attribute__ ((dllexport))
        #endif
    #else
        // Windows: Use __declspec(dllexport)
        #define COMMONUTILITIES_API __declspec(dllexport)
    #endif
#else
    #ifdef __GNUC__
        #if defined(__linux__) || defined(__APPLE__)
            // Linux or macOS: Use visibility attributes
            #define COMMONUTILITIES_API __attribute__ ((visibility ("default")))
        #else
            // Other platforms (e.g., MinGW): Use dllimport
            #define COMMONUTILITIES_API __attribute__ ((dllimport))
        #endif
    #else
        // Windows: Use __declspec(dllimport)
        #define COMMONUTILITIES_API __declspec(dllimport)
    #endif
#endif

#ifdef _MSC_VER
#pragma warning(disable:4251)
#endif 

#endif // _COMMON_UTILITIE_DEFS_H

