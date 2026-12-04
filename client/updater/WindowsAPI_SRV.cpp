#include "WindowsAPI_SRV.h"
#include <windows.h>
#include <Psapi.h>
#include <tlhelp32.h>
#include <cwchar>
#include <cwctype>
#include <memory>

namespace
{
#if defined(PROCESS_QUERY_LIMITED_INFORMATION)
    const DWORD processQueryRight = PROCESS_QUERY_LIMITED_INFORMATION;
#else
    // PROCESS_QUERY_LIMITED_INFORMATION does not exist on Windows XP
    const DWORD processQueryRight = PROCESS_QUERY_INFORMATION;
#endif

    // RAII for any Windows handle, so CloseHandle never missed on early return
    struct HandleCloser {
        void operator()(HANDLE handle) const {
            if (handle != NULL && handle != INVALID_HANDLE_VALUE) {
                CloseHandle(handle);
            }
        }
    };
    using UniqueHandle = std::unique_ptr<void, HandleCloser>;

    // QueryDosDeviceW and GetProcessImageFileNameW answer is not guaranteed null terminated
    // Count answer may include terminator, so read by terminator
    std::wstring ReadCString(const wchar_t* buffer, size_t bufferLength)
    {
        size_t length = 0;
        while (length < bufferLength && buffer[length] != L'\0') {
            length++;
        }
        return std::wstring(buffer, length);
    }

    // NT device path of process image by handle, "\Device\HarddiskVolume3\..." form
    std::wstring QueryDevicePathOfProcess(HANDLE process)
    {
        // Windows XP upper bound of NT path is 32767, 4096 is enough for any real path
        std::vector<wchar_t> imagePath(4096, L'\0');
        DWORD imagePathLength = GetProcessImageFileNameW(process, imagePath.data(), static_cast<DWORD>(imagePath.size()));
        if (imagePathLength == 0) {
            return std::wstring();
        }
        return ReadCString(imagePath.data(), imagePath.size());
    }

    // DOS path of process image by handle, "C:\..." form, empty when it is not a file on disk
    std::wstring QueryDosPathOfProcess(HANDLE process)
    {
        const DWORD pathCanUse = FILE_NAME_NORMALIZED | VOLUME_NAME_DOS;

        // Read the whole answer at once
        // GetFinalPathNameByHandleW fail when buffer is too small, it does not answer partial path
        std::vector<wchar_t> path(4096, L'\0');
        const DWORD pathLength = GetFinalPathNameByHandleW(process, path.data(), static_cast<DWORD>(path.size()), pathCanUse);
        if (pathLength == 0 || pathLength >= path.size()) {
            return std::wstring();
        }

        auto result = ReadCString(path.data(), path.size());

        // "\\?\C:\..." -> "C:\..."
        if (result.compare(0, 4, L"\\\\?\\") == 0) {
            result.erase(0, 4);
        }
        return result;
    }
}

ReturnValue<WindowsAPI_SRV::GetRunningProcessResult> WindowsAPI_SRV::GetRunningProcess()
{
    ReturnValue<WindowsAPI_SRV::GetRunningProcessResult> result;

    UniqueHandle snapshot(CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0));
    if (snapshot.get() == INVALID_HANDLE_VALUE) {
        result.returnBody.messageString = L"CreateToolhelp32Snapshot INVALID_HANDLE_VALUE";
        return result;
    }

    PROCESSENTRY32W processEntry = {};
    processEntry.dwSize = sizeof(PROCESSENTRY32W);
    if (Process32FirstW(snapshot.get(), &processEntry) == FALSE) {
        result.returnBody.messageString = L"Process32FirstW";
        return result;
    }

    while (true)
    {
        UniqueHandle process(OpenProcess(processQueryRight, FALSE, processEntry.th32ProcessID));
        if (process.get() != NULL) {
            // Path is taken as is, no mapping and no filter here
            // Caller decide what is a file on disk
            auto processPath = QueryDevicePathOfProcess(process.get());
            if (processPath.empty()) {
                processPath = QueryDosPathOfProcess(process.get());
            }

            if (processPath.empty() == false) {
                result.returnBody.runningProcess.push_back(processPath);
            }
        }

        // Resize must be set before every Process32NextW, otherwise it answer FALSE
        processEntry.dwSize = sizeof(PROCESSENTRY32W);
        if (Process32NextW(snapshot.get(), &processEntry) == FALSE) {
            break;
        }
    }

    result.success = true;
    return result;
}
