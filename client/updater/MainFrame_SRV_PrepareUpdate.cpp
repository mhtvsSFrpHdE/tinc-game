#include <memory>
#include <boost/filesystem/fstream.hpp>
#include <boost/process.hpp>
#include <boost/process/windows.hpp>
#include "resource/Resource_SRV_Program.h"
#include "resource/Resource_SRV_Bat.h"
#include "resource/Resource_SRV_wxWidgets.h"
#include "resource/String_SRV.h"
#include "MainFrame.h"
#include "FileSystem_SRV.h"

void MainFrame::API_UI_ReportPrepareUpdateResult(ReturnValue<PrepareUpdateResult> result)
{
    if (result.success) {
        return;
    }

    namespace bp = boost::process;
    namespace rs = Resource_SRV;
    namespace ss = String_SRV;

    std::wstringstream errorMessageStream;
    if (result.returnBody.messageEnum == PrepareUpdateResult::Enum::NoLogFile) {
        errorMessageStream << _("Failed to create log file");
    }
    bool fileOperationFailed = result.returnBody.messageEnum == PrepareUpdateResult::Enum::Copy
        || result.returnBody.messageEnum == PrepareUpdateResult::Enum::Rename
        || result.returnBody.messageEnum == PrepareUpdateResult::Enum::Remove;
    if (fileOperationFailed) {
        if (result.returnBody.messageEnum == PrepareUpdateResult::Enum::Copy) {
            errorMessageStream << _("Failed to copy")
                << ss::space << result.returnBody.messageString;
        }
        if (result.returnBody.messageEnum == PrepareUpdateResult::Enum::Rename) {
            errorMessageStream << _("Failed to rename")
                << ss::space << result.returnBody.messageString;
        }
        if (result.returnBody.messageEnum == PrepareUpdateResult::Enum::Remove) {
            errorMessageStream << _("Failed to remove")
                << ss::space << result.returnBody.messageString;
        }
        errorMessageStream << ss::newLine
            << ss::newLine
            << _("Your installation seems corrupted") << ss::newLine
            << _("Backup all files in install folder to somewhere else") << ss::newLine
            << _("then reboot, delete updater.exe and try uninstall then install again") << ss::newLine
            << ss::newLine
            << _("Do not delete backup before your restored critical data to new installation");
    }

    auto errorMessage = errorMessageStream.str();
    wxMessageDialog(this, errorMessage).ShowModal();

    auto programDir = rs::Program::GetProgramDir();
    bp::system(bp::shell(), bp::args({ rs::Bat::cmdRumCommand, L"explorer.exe", programDir.GetFullPath().ToStdWstring() }), bp::windows::hide);

    returnCode = 1;
    Close();
}

void MainFrame::API_SRV_PrepareUpdate_EndLogToFile()
{
    CallAfter([this]() {
        wxLog::FlushActive();
        wxLog::SetActiveTarget(nullptr);
        uiLock.BackToPreviousThread();
        });
    uiLock.Wait();
}

void MainFrame::API_SRV_PrepareUpdate_OnCopyFail(ReturnValue<PrepareUpdateResult>& result, wxFileName& srcfile, wxFileName& destfile)
{
    result.returnBody.messageEnum = PrepareUpdateResult::Enum::Copy;
    result.returnBody.messageString = srcfile.GetFullPath() + " to " + destfile.GetFullPath();
    API_SRV_PrepareUpdate_EndLogToFile();
    CallAfter([this, result]() {
        API_UI_ReportPrepareUpdateResult(result);
        });
}

void MainFrame::API_SRV_PrepareUpdate_OnRenameFail(ReturnValue<PrepareUpdateResult>& result, wxFileName& srcfile, wxFileName& destfile)
{
    result.returnBody.messageEnum = PrepareUpdateResult::Enum::Rename;
    result.returnBody.messageString = srcfile.GetFullPath() + " to " + destfile.GetFullPath();
    API_SRV_PrepareUpdate_EndLogToFile();
    CallAfter([this, result]() {
        API_UI_ReportPrepareUpdateResult(result);
        });
}

void MainFrame::API_SRV_PrepareUpdate_OnRemoveFail(ReturnValue<PrepareUpdateResult>& result, wxFileName& file)
{
    result.returnBody.messageEnum = PrepareUpdateResult::Enum::Remove;
    result.returnBody.messageString = file.GetFullPath();
    API_SRV_PrepareUpdate_EndLogToFile();
    CallAfter([this, result]() {
        API_UI_ReportPrepareUpdateResult(result);
        });
}

bool MainFrame::API_SRV_PrepareUpdate()
{
    ReturnValue<PrepareUpdateResult> result;

    namespace rs = Resource_SRV;
    namespace fs = FileSystem_SRV;
    namespace bf = boost::filesystem;
    namespace rw = rs::wxWidgets;

    bf::ofstream outFile(rs::Program::updaterLog, std::ios::app);
    auto logTarget = rw::wxLogStream_UTF8(&outFile);
    wxLog::SetTimestamp("%Y-%m-%d %H:%M:%S");
    if (outFile.is_open())
    {
        wxLog::SetActiveTarget(&logTarget);
    }
    else
    {
        result.returnBody.messageEnum = PrepareUpdateResult::Enum::NoLogFile;
        CallAfter([this, result]() {
            API_UI_ReportPrepareUpdateResult(result);
            });
        return false;
    }

    wxLogMessage("==== Start Prepare update");

    {
        auto binDir = rs::Program::GetBinDir();
        bool removeResult = fs::tRemoveDir(binDir);
        if (removeResult == false) {
            API_SRV_PrepareUpdate_OnRemoveFail(result, binDir);
            return false;
        }
    }

    {
        auto translateDir = rs::Program::GetTranslateDir();
        bool removeResult = fs::tRemoveDir(translateDir);
        if (removeResult == false) {
            API_SRV_PrepareUpdate_OnRemoveFail(result, translateDir);
            return false;
        }
    }

    auto programDir = rs::Program::GetProgramDir();
    {
        auto batInstallTap = programDir;
        batInstallTap.SetName(rs::Bat::installTap);
        bool removeResult = fs::tRemoveFile(batInstallTap);
        if (removeResult == false) {
            API_SRV_PrepareUpdate_OnRemoveFail(result, batInstallTap);
            return false;
        }
    }
    {
        auto batNetsh437 = programDir;
        batNetsh437.SetName(rs::Bat::netsh437);
        bool removeResult = fs::tRemoveFile(batNetsh437);
        if (removeResult == false) {
            API_SRV_PrepareUpdate_OnRemoveFail(result, batNetsh437);
            return false;
        }
    }
    {
        auto batNetsh437Start = programDir;
        batNetsh437Start.SetName(rs::Bat::netsh437Start);
        bool removeResult = fs::tRemoveFile(batNetsh437Start);
        if (removeResult == false) {
            API_SRV_PrepareUpdate_OnRemoveFail(result, batNetsh437Start);
            return false;
        }
    }
    {
        auto batNetsh437Result = programDir;
        batNetsh437Result.SetName(rs::Bat::netsh437Result);
        std::ignore = fs::tRemoveFile(batNetsh437Result);
    }
    {
        auto batPing437 = programDir;
        batPing437.SetName(rs::Bat::ping437);
        bool removeResult = fs::tRemoveFile(batPing437);
        if (removeResult == false) {
            API_SRV_PrepareUpdate_OnRemoveFail(result, batPing437);
            return false;
        }
    }
    {
        auto batPing437Start = programDir;
        batPing437Start.SetName(rs::Bat::ping437Start);
        bool removeResult = fs::tRemoveFile(batPing437Start);
        if (removeResult == false) {
            API_SRV_PrepareUpdate_OnRemoveFail(result, batPing437Start);
            return false;
        }
    }
    {
        auto batPing437Result = programDir;
        batPing437Result.SetName(rs::Bat::ping437Result);
        std::ignore = fs::tRemoveFile(batPing437Result);
    }
    {
        auto tincGameExe = programDir;
        tincGameExe.SetName(rs::Program::programExe);
        bool removeResult = fs::tRemoveFile(tincGameExe);
        if (removeResult == false) {
            API_SRV_PrepareUpdate_OnRemoveFail(result, tincGameExe);
            return false;
        }
    }
    {
        auto batTincShell = programDir;
        batTincShell.SetName(rs::Bat::tincShell);
        bool removeResult = fs::tRemoveFile(batTincShell);
        if (removeResult == false) {
            API_SRV_PrepareUpdate_OnRemoveFail(result, batTincShell);
            return false;
        }
    }
    {
        auto batTincShellHelpText = programDir;
        batTincShellHelpText.SetName(rs::Bat::tincShellHelpText);
        bool removeResult = fs::tRemoveFile(batTincShellHelpText);
        if (removeResult == false) {
            API_SRV_PrepareUpdate_OnRemoveFail(result, batTincShellHelpText);
            return false;
        }
    }
    {
        auto batTincShellMacros = programDir;
        batTincShellMacros.SetName(rs::Bat::tincShellMacros);
        bool removeResult = fs::tRemoveFile(batTincShellMacros);
        if (removeResult == false) {
            API_SRV_PrepareUpdate_OnRemoveFail(result, batTincShellMacros);
            return false;
        }
    }
    {
        auto batUninstallTap = programDir;
        batUninstallTap.SetName(rs::Bat::uninstallTap);
        bool removeResult = fs::tRemoveFile(batUninstallTap);
        if (removeResult == false) {
            API_SRV_PrepareUpdate_OnRemoveFail(result, batUninstallTap);
            return false;
        }
    }

    wxLogMessage("End Prepare update");

    API_SRV_PrepareUpdate_EndLogToFile();
    return true;
}
