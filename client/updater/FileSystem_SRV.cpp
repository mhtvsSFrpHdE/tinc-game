#include <sstream>
#include <wx/dir.h>
#include <wx/msgdlg.h>
#include <boost/algorithm/string/predicate.hpp>
#include "FileSystem_SRV.h"
#include "WindowsAPI_SRV.h"
#include "resource/Resource_SRV_Program.h"

std::string FileSystem_SRV::tActionResult(bool result) {
    if (result) {
        return std::string("Success");
    }
    else {
        return std::string("Fail");
    }
}

bool FileSystem_SRV::tCopyFile(wxFileName& srcfile, wxFileName& destfile) {
    namespace ss = String_SRV;

    auto srcFullPath = srcfile.GetFullPath();
    auto destFullPath = destfile.GetFullPath();

    bool result = wxCopyFile(srcFullPath, destFullPath);

    std::ostringstream logMessage;
    logMessage << "Copy" << ss::space
        << ss::doubleQuotes << srcFullPath << ss::doubleQuotes << ss::space
        << "to" << ss::space
        << ss::doubleQuotes << destFullPath << ss::doubleQuotes << ss::space
        << tActionResult(result);
    wxLogMessage(wxString(logMessage.str()));

    return result;
}

bool FileSystem_SRV::tRenameFile(wxFileName& srcfile, wxFileName& destfile) {
    namespace ss = String_SRV;

    auto srcFullPath = srcfile.GetFullPath();
    auto destFullPath = destfile.GetFullPath();

    bool result = wxRenameFile(srcFullPath, destFullPath);

    std::ostringstream logMessage;
    logMessage << "Rename" << ss::space
        << ss::doubleQuotes << srcFullPath << ss::doubleQuotes << ss::space
        << "to" << ss::space
        << ss::doubleQuotes << destFullPath << ss::doubleQuotes << ss::space
        << tActionResult(result);
    wxLogMessage(wxString(logMessage.str()));

    return result;
}

bool FileSystem_SRV::tRemoveFile(wxFileName& file) {
    namespace ss = String_SRV;

    auto fullPath = file.GetFullPath();

    bool result = wxRemoveFile(fullPath);

    std::ostringstream logMessage;
    logMessage << "Remove" << ss::space
        << ss::doubleQuotes << fullPath << ss::doubleQuotes << ss::space
        << tActionResult(result);
    wxLogMessage(wxString(logMessage.str()));

    return result;
}

bool FileSystem_SRV::tRemoveDir(wxFileName& dir)
{
    namespace ss = String_SRV;

    auto fullPath = dir.GetFullPath();

    bool result = dir.Rmdir(wxPATH_RMDIR_RECURSIVE);

    std::ostringstream logMessage;
    logMessage << "Remove directory" << ss::space
        << ss::doubleQuotes << fullPath << ss::doubleQuotes << ss::space
        << tActionResult(result);
    wxLogMessage(wxString(logMessage.str()));

    return result;
}

std::vector<wxString> FileSystem_SRV::tFindExecutable(wxFileName rootDirFileName, const std::vector<wxString>& excludeBy, const wxFileName& relativeToDirFileName)
{
    std::vector<wxString> result;
    wxDir rootDir(rootDirFileName.GetFullPath());
    if (rootDir.IsOpened() == false) {
        return result;
    }
    std::vector<wxString> subDirNames;

    wxString fileOrDirName;
    bool hasMoreFileOrDir = rootDir.GetFirst(&fileOrDirName, wxEmptyString, wxDIR_DIRS);
    while (hasMoreFileOrDir) {
        subDirNames.push_back(fileOrDirName);
        hasMoreFileOrDir = rootDir.GetNext(&fileOrDirName);
    }
    const wxString executableExt = wxT("exe");
    hasMoreFileOrDir = rootDir.GetFirst(&fileOrDirName, wxEmptyString, wxDIR_FILES);
    while (hasMoreFileOrDir) {
        auto file = wxFileName(fileOrDirName);
        auto fileExt = file.GetExt();
        auto isExecutableFile = fileExt.CmpNoCase(executableExt) == 0;
        if (isExecutableFile == false) {
            hasMoreFileOrDir = rootDir.GetNext(&fileOrDirName);
            continue;
        }
        bool isExcluded = false;
        for (auto& excludeCondition : excludeBy) {
            isExcluded = fileOrDirName.Lower().EndsWith(excludeCondition);
            if (isExcluded) {
                break;
            }
        }
        if (isExcluded == false) {
            auto fileToInclude = wxFileName(rootDirFileName);
            fileToInclude.SetFullName(fileOrDirName);
            fileToInclude.MakeRelativeTo(relativeToDirFileName.GetFullPath());
            auto fileInRelativePath = fileToInclude.GetFullPath();
            result.push_back(fileInRelativePath);
        }

        hasMoreFileOrDir = rootDir.GetNext(&fileOrDirName);
    }

    for (auto& subDirName : subDirNames)
    {
        auto subDir = wxFileName(rootDirFileName);
        subDir.AppendDir(subDirName);
        auto subResult = tFindExecutable(subDir, excludeBy, relativeToDirFileName);
        result.insert(result.end(), subResult.begin(), subResult.end());
    }

    return result;
}

ReturnValue<FileSystem_SRV::FilterRunningExecutableResult> FileSystem_SRV::tFilterRunningExecutable(const std::vector<wxString>& filterBy)
{
    ReturnValue<FilterRunningExecutableResult> result;

    auto getRunningProcess = WindowsAPI_SRV::GetRunningProcess();
    if (getRunningProcess.success == false) {
        result.returnBody.messageString = getRunningProcess.returnBody.messageString;
        return result;
    }

    for (auto& processPath : getRunningProcess.returnBody.runningProcess)
    {
        for (auto& filterCondition : filterBy)
        {
            bool isRunning = boost::algorithm::iends_with(processPath, filterCondition.ToStdWstring());
            if (isRunning) {
                result.returnBody.runningExecutable.push_back(filterCondition);
                break;
            }
        }
    }

    result.success = true;
    return result;
}
