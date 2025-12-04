#include "InuError.h"
#include "IAFExceptions.h"

#include <sstream>
#include <stdarg.h>

using namespace InuDev;

CInuError::operator std::string() const
{
    std::shared_ptr<std::map<EErrorCode, std::string>> errorMap(CInuException::GetErrorMap());
    if (Success())
    {
        return errorMap->at(eStatusOK);
    }

//    if (IsHostError())
//    {
        std::stringstream s;
        auto foundString = errorMap->find((EErrorCode)mErrorCode);
        std::string errorMessage;

        if (foundString != errorMap->end())
        {
            errorMessage = foundString->second;
        }
        else
        {
            errorMessage = "Unrecognized error code";
        }

        s << errorMessage << " (0x" << std::hex << mErrorCode << ")";

/* }

    if (ERRG_GET_ERR_CODE_AND_MID(mErrorCode) == 0)
    {
        s << "Error received from FW" << " (0x" << std::hex << mErrorCode << ")";    }
    */

    return s.str();
}


static const size_t MAX_LOG_SIZE = 255;
InuDev::CInuError::CInuError( int errorCode, const char* logFormatString , ... ) : mErrorCode(errorCode)
{
    char buffer[MAX_LOG_SIZE] = {0};

    va_list argp;
    va_start(argp, logFormatString);
    vsnprintf(buffer,MAX_LOG_SIZE-1,logFormatString,argp);
    va_end(argp);

    mAdditionalInfo = std::string(buffer);
}

// !! Constructor and destructor must be defined in cpp and not inlined in order to prevent !!
// !! problems when using it from Unicode projectsInuDev::CInuError::CInuError( EErrorCode errorCode ) !!
InuDev::CInuError::CInuError( int errorCode, const std::string& errorString ) :
        mErrorCode(errorCode) , mAdditionalInfo(errorString)
{
}

// !! Constructor and destructor must be defined in cpp and not inlined in order to prevent !!
// !! problems when using it from Unicode projectsInuDev::CInuError::CInuError( EErrorCode errorCode ) !!
InuDev::CInuError::~CInuError()
{

}

