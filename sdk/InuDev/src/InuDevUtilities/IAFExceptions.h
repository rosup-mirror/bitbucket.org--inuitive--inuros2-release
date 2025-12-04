
#ifndef __IAFEXCEPTION_H__
#define __IAFEXCEPTION_H__

#include "InuError.h"
#include "Logger.h"

#include <exception>
#include <string>
#include <map>
#include <memory>

#ifdef _WIN32
// A function is declared using exception specification, which Visual C++ accepts but does not implement.
#pragma warning( disable : 4290 )
#endif

namespace InuDev
{
    //////////////////////////////////////////////////////////////////////
    //     CONCRETE EXCEPTIONS DEFINTION                                //
    //////////////////////////////////////////////////////////////////////
#define INUSTREAMS_LOG_PREFIX  "InuDev-Streams"
#define INUSERVICE_LOG_PREFIX  CInuException::sInuServiceLogPrefix
#define INUSLAMVIEWER_LOG_PREFIX  "InuSlamViewer"

    ///////////////////////////////////////////////////////////////////////
    // Class: CInuException
    // Role: Base class for IAF Exceptions 
    // Inherits: std::exception 
    // Responsibilities: 
    //      1. Knows how to generate message out of input parameters
    //      2. Write a message in CLogger (implicitly)
    // Comments:
    ///////////////////////////////////////////////////////////////////////
    class CInuException : public std::exception
    {

    public:
        static std::string sInuServiceLogPrefix;

        CInuException(int EErrorCode,                   // Additional code that represent the current exception 
            const std::string& internalErrorString,
            const std::string& filename,            // Filename in which the exception was raised
            int line,                                // Line number where the exception was raised
            const std::string& iMessagePrefix,	  // Log message prefix
            const char* logFormatString = "",   // Additional Log information (if there are more actual parameters then it should be a formatted string
            ...);                                   // Formating arguments

        CInuException(int EErrorCode,                   // Additional code that represent the current exception 
            const std::string& internalErrorString,
            const std::string& filename,            // Filename in which the exception was raised
            int line,                                // Line number where the exception was raised
            const std::string& iMessagePrefix,	  // Log message prefix
            const std::string additionalInformation);   // Additional Log information (if there are more actual parameters then it should be a formatted string

        CInuException(const CInuError& inputError) : mMsg(inputError), mErrorCode(inputError) {}

        virtual ~CInuException() throw() {}

        // Overwrite std::exception virtual method
        virtual const char* what() const throw() { return mMsg.c_str(); }
        int ErrorCode() { return mErrorCode; }

        operator CInuError() const { return CInuError(EErrorCode(mErrorCode), mMsg); }

        static std::shared_ptr<std::map<EErrorCode, std::string>>  GetErrorMap();

    private:
    protected:
        CInuException() {};
        // Appropriate message for current exception
        std::string mMsg;
        int mErrorCode;

        void CreateMessageAndLog(
            int iErrorCodeExt,
            const std::string& iInternalErrorString,
            const std::string& iFilename,
            int iLine,
            const std::string& iMessagePrefix,
            const std::string& iAddionalMessageText);

    };

    // The following Macros should be used in order to raise CInuException
#define THROW_EXCEPT_SERVICE(errorCode) throw CInuException(errorCode,#errorCode, __FILENAME__, __LINE__, INUSERVICE_LOG_PREFIX, (std::string)CInuError(errorCode))
#define THROW_EXCEPT_SERVICE_ARGS(errorCode, arg, ...) throw CInuException(errorCode,#errorCode, __FILENAME__, __LINE__, INUSERVICE_LOG_PREFIX, arg, ##__VA_ARGS__)
#define THROW_EXCEPT_STREAMS(errorCode) throw CInuException(errorCode,#errorCode, __FILENAME__, __LINE__, INUSTREAMS_LOG_PREFIX, (std::string)CInuError(errorCode))
#define THROW_EXCEPT_STREAMS_ARGS(errorCode, arg, ...) throw CInuException(errorCode,#errorCode, __FILENAME__, __LINE__, INUSTREAMS_LOG_PREFIX, arg, ##__VA_ARGS__)
#define THROW_EXCEPT_CHIP(errorCode, chipError) throw CInuException(chipError,#errorCode,__FILENAME__, __LINE__, INUSERVICE_LOG_PREFIX, (std::string)CInuError(chipError))
#define THROW_EXCEPT_CHIP_ARGS(errorCode, chipError, arg, ...) throw CInuException(chipError,#errorCode,__FILENAME__, __LINE__, INUSERVICE_LOG_PREFIX, arg, ##__VA_ARGS__)


#define RETURN_EXCEPT_SERVICE(errorCode)  CInuException tmp1234(errorCode,#errorCode, __FILENAME__, __LINE__, INUSERVICE_LOG_PREFIX, (std::string)CInuError(errorCode)); return errorCode;
#define RETURN_EXCEPT_SERVICE_ARGS(errorCode, arg, ...) CInuException tmp1234(errorCode,#errorCode, __FILENAME__, __LINE__, INUSERVICE_LOG_PREFIX, arg, ##__VA_ARGS__); return CInuError(errorCode,arg, ##__VA_ARGS__);
#define RETURN_EXCEPT_STREAMS(errorCode)  CInuException tmp1234(errorCode,#errorCode, __FILENAME__, __LINE__, INUSTREAMS_LOG_PREFIX, (std::string)CInuError(errorCode)); return errorCode;
#define RETURN_EXCEPT_STREAMS_ARGS(errorCode, arg, ...) CInuException tmp1234(errorCode,#errorCode, __FILENAME__, __LINE__, INUSTREAMS_LOG_PREFIX, arg, ##__VA_ARGS__); return CInuError(errorCode,arg, ##__VA_ARGS__);
#define RETURN_EXCEPT_CHIP(errorCode, chipError) CInuException tmp1234(chipError,#errorCode,__FILENAME__, __LINE__, INUSERVICE_LOG_PREFIX, (std::string)CInuError(chipError)); return chipError;
#define RETURN_EXCEPT_CHIP_ARGS(errorCode, chipError, arg, ...) CInuException tmp1234(chipError,#errorCode,__FILENAME__, __LINE__, INUSERVICE_LOG_PREFIX, arg, ##__VA_ARGS__); return CInuError(chipError,arg, ##__VA_ARGS__);

#define S_LINE_TO_TEXT_INDIRECTION(x) #x
#define S_LINE_TO_TEXT(x) S_LINE_TO_TEXT_INDIRECTION(x)
#define S__LINE__ S_LINE_TO_TEXT(__LINE__)


#define __LOG_DEBUG(warningMessage, prefix) \
	if (InuCommon::CLogger::CheckSeverity(InuCommon::CLogger::eDebug, prefix)) \
	{ \
		InuCommon::CLogger::Write(std::string(__FILENAME__) + ":" + std::string(S__LINE__) + "; " + std::string(warningMessage), InuCommon::CLogger::eDebug, prefix ); \
	}

#define __LOG_INFO(warningMessage, prefix) \
	if (InuCommon::CLogger::CheckSeverity(InuCommon::CLogger::eInfo, prefix)) \
	{ \
		InuCommon::CLogger::Write(std::string(__FILENAME__) + ":" + std::string(S__LINE__) + "; " + std::string(warningMessage), InuCommon::CLogger::eInfo, prefix ); \
	}

#define __LOG_WARNING(warningMessage, prefix) \
	if (InuCommon::CLogger::CheckSeverity(InuCommon::CLogger::eWarning, prefix)) \
	\
	{ \
		InuCommon::CLogger::Write(std::string(__FILENAME__) + ":" + std::string(S__LINE__) + "; " + std::string(warningMessage), InuCommon::CLogger::eWarning, prefix ); \
	}

#define __LOG_ERROR(errorMessage, prefix) InuCommon::CLogger::Write(std::string(__FILENAME__) + ":" + std::string(S__LINE__) + "; " + std::string(errorMessage), InuCommon::CLogger::eError, prefix);

#define __LOG_STATUS(errorMessage, prefix) InuCommon::CLogger::Write(std::string(__FILENAME__) + ":" + std::string(S__LINE__) + "; " + std::string(errorMessage), InuCommon::CLogger::eStatus, prefix);

#define LOG_DEBUG(message) __LOG_DEBUG(message, INUSERVICE_LOG_PREFIX)
#define LOG_INFO(message) __LOG_INFO(message, INUSERVICE_LOG_PREFIX)
#define LOG_WARNING(message) __LOG_WARNING(message, INUSERVICE_LOG_PREFIX)
#define LOG_ERROR(message) __LOG_ERROR(message, INUSERVICE_LOG_PREFIX)
#define LOG_STATUS(message) __LOG_STATUS(message, INUSERVICE_LOG_PREFIX)

#define LOG_DEBUG_STREAMS(message) __LOG_DEBUG(message, INUSTREAMS_LOG_PREFIX)
#define LOG_INFO_STREAMS(message) __LOG_INFO(message, INUSTREAMS_LOG_PREFIX)
#define LOG_WARNING_STREAMS(message) __LOG_WARNING(message, INUSTREAMS_LOG_PREFIX)
#define LOG_ERROR_STREAMS(message) __LOG_ERROR(message, INUSTREAMS_LOG_PREFIX)
#define LOG_STATUS_STREAMS(message) __LOG_STATUS(message, INUSTREAMS_LOG_PREFIX)

}

#endif
