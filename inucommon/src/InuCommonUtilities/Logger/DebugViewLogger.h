
#ifndef __DEBUGVIEWLOGGER_H__
#define __DEBUGVIEWLOGGER_H__

#include "OSUtilities.h"
#include "BaseLogger.h"

namespace InuCommon
{
    ////////////////////////////////////////////////////////////////////////
    /// \brief   Concrete Logger for OS standard output which can be monitored by DebugView.exe
    ///
    /// Responsibilities:
    ///      1. Implements CLogger interface
    ///
    ////////////////////////////////////////////////////////////////////////    ///////////////////////////////////////////////////////////////////////
#ifdef UNIT_TEST
    class COMMONUTILITIES_API CDebugViewLogger : public IBaseLogger
#else
    class CDebugViewLogger : public IBaseLogger
#endif
    {
        // It should be a friend of CLogger because of the private constructor
        friend class CLogger;
    public:
        CDebugViewLogger();
        virtual ~CDebugViewLogger();

    private:

        virtual void  Write(const std::pair<CLogger::ESeverity, std::string >& logMessage) override;
        virtual void  Flush() override { }

#if defined(__GNUC__) && !defined(__ANDROID__)
        std::string prefix;
#endif

#ifdef UNIT_TEST
        /// \brief     Unit test classes that need access to private members
        friend class CDebugViewLoggerTest_WriteLog_Test; 
#endif         
    };
}

#endif
