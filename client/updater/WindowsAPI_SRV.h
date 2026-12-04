#pragma once
#include <string>
#include <vector>
#include "resource/ReturnValue.h"

namespace WindowsAPI_SRV
{
    struct GetRunningProcessResult {
        std::vector<std::wstring> runningProcess;
        std::wstring messageString;
    };
    /// <summary>
    /// Retrieves a list of running processes
    /// </summary>
    ReturnValue<GetRunningProcessResult> GetRunningProcess();
}
