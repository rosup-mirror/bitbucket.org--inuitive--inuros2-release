
#include "OSUtilities.h"
#include "ConsoleLogger.h"
#include <iostream>
#include <map>

using namespace InuCommon;
 
static std::map<CLogger::ESeverity, std::string> sSeverity2Color = {
    {CLogger::eDebug, "\033[1;34m"} ,  // Blue
    {CLogger::eInfo, "\033[32m"},    // Green
    {CLogger::eWarning, "\033[33m"}, // Yellow
    {CLogger::eError, "\033[1;31m"},   // Purpole 
    {CLogger::eStatus, "\033[37m"} };

void CConsoleLogger::Write(const std::pair<CLogger::ESeverity, std::string >& logMessage)
{
    std::cout << sSeverity2Color[logMessage.first] << logMessage.second << "\033[0m";
}

#ifdef _MSC_VER
void enable_virtual_terminal_processing() {
    HANDLE hOut = GetStdHandle(STD_OUTPUT_HANDLE);
    if (hOut == INVALID_HANDLE_VALUE) {
        std::cout << "Error: Unable to get standard output handle" << std::endl;
        return;
    }

    DWORD dwMode = 0;
    if (!GetConsoleMode(hOut, &dwMode)) {
        std::cout << "Error: Unable to get console mode" << std::endl;
        return;
    }

    dwMode |= ENABLE_VIRTUAL_TERMINAL_PROCESSING;
    if (!SetConsoleMode(hOut, dwMode)) {
        std::cout << "Error: Unable to set console mode" << std::endl;
    }
}
#endif

CConsoleLogger::CConsoleLogger()
{
#ifdef _MSC_VER
    enable_virtual_terminal_processing();
#endif
    std::cout << "\033[37m";
}

CConsoleLogger::~CConsoleLogger() 
{
    std::cout << "\033[0m";
}
