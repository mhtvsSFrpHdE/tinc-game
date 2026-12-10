#include <chrono>
#include <ctime>
#include "DebugLog_SRV.h"
#include "windows.h"
#include "String_SRV.h"

void DebugLog_SRV::OutputDebugStringA(std::string logMessage)
{
#ifdef __MINGW__
    ::OutputDebugStringA(logMessage.c_str());
#else
    ::OutputDebugStringA((logMessage + String_SRV::sNewLine).c_str());
#endif
}

std::string DebugLog_SRV::JustGiveMeTimeStampWhateverItis()
{
    auto now = std::chrono::system_clock::now();
    std::time_t currentTime = std::chrono::system_clock::to_time_t(now);
    std::string result = std::ctime(&currentTime);
    return result;
}
