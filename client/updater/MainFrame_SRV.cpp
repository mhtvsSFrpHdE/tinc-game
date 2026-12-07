#include <boost/process.hpp>
#include <boost/process/windows.hpp>
#include "resource/Resource_SRV_Program.h"
#include "resource/Resource_SRV_Bat.h"
#include "resource/String_SRV.h"
#include "MainFrame.h"
#include "FileSystem_SRV.h"

bool MainFrame::API_SRV_AskUserRetry(wxString& message)
{
    bool askRetryResult = false;
    CallAfter([this, &message, &askRetryResult]() {
        wxMessageDialog dialog(this, message, _("Tinc Game updater"), wxYES_NO | wxICON_WARNING);
        dialog.SetYesNoLabels(_("Retry"), _("Cancel"));
        askRetryResult = dialog.ShowModal() == wxID_YES;
        uiLock.BackToPreviousThread();
        });
    uiLock.Wait();

    return askRetryResult;
}

void MainFrame::API_SRV_ProcessAdditionalArgument()
{
    bool allSuccess = true;
    if (allSuccess && command_prepareUpdate) {
        allSuccess = API_SRV_PrepareUpdate();
    }
    if (allSuccess && command_uninstall) {
        namespace bp = boost::process;
        namespace rs = Resource_SRV;

        wxMessageDialog(this, _("Click OK to open user data directory\nYou can delete tinc-game directory after you're done with your data")).ShowModal();

        auto programDir = rs::Program::GetProgramDir();
        bp::system(bp::shell(), bp::args({ rs::Bat::cmdRumCommand, L"explorer.exe", programDir.GetFullPath().ToStdWstring() }), bp::windows::hide);
    }

    CallAfter([this]() {
        Close();
        });
}

ReturnValue<MainFrame::CheckRunningExecutableResult> MainFrame::API_SRV_CheckRunningExecutable()
{
    ReturnValue<CheckRunningExecutableResult> result;

    namespace rs = Resource_SRV;
    namespace fs = FileSystem_SRV;
    namespace ss = String_SRV;

    const std::vector<wxString> excludeBy = { rs::Program::updaterExe, rs::Program::uninstallerExe };
    auto programDir = rs::Program::GetProgramDir();
    auto allInstalledExecutables = fs::tFindExecutable(programDir, excludeBy, programDir);

    while (true) {
        auto getRunningExecutable = fs::tFilterRunningExecutable(allInstalledExecutables);
        if (getRunningExecutable.success == false) {
            auto messageString1 = wxString(L"WindowsAPI_SRV::GetRunningProcess");
            auto messageString2 = wxString(ss::indent + getRunningExecutable.returnBody.messageString);
            wxLogMessage(messageString1);
            wxLogMessage(messageString2);
            result.returnBody.messageEnum = CheckRunningExecutableResult::Enum::UnknownErrorWindowsAPI;
            result.returnBody.messageString = messageString1 + ss::newLine + messageString2;
            return result;
        }

        if (allInstalledExecutables.empty()) {
            wxLogMessage("No executable found in install dir");
            result.success = true;
            return result;
        }
        if (getRunningExecutable.returnBody.runningExecutable.empty()) {
            wxLogMessage("No executable is running");
            result.success = true;
            return result;
        }

        wxLogMessage("Found running executable");
        std::wstringstream fileListStream;
        for (size_t i = 0; i < getRunningExecutable.returnBody.runningExecutable.size(); i++)
        {
            if (i > 0) {
                fileListStream << ss::newLine;
            }
            auto filePath = getRunningExecutable.returnBody.runningExecutable[i];
            fileListStream << filePath;
            wxLogMessage(wxString(ss::indent + filePath));
        }
        auto fileListString = fileListStream.str();
        auto askUserRetryHint = _("The following program is still running")
            + ss::newLine
            + ss::newLine + fileListString
            + ss::newLine
            + ss::newLine + _("Close them and click on Retry")
            + ss::newLine + _("Or reboot and run installer again");
        if (API_SRV_AskUserRetry(askUserRetryHint)) {
            wxLogMessage("User choice: Retry");
            continue;
        }
        wxLogMessage("User choice: Cancel");

        result.returnBody.messageEnum = CheckRunningExecutableResult::Enum::UserCancel;
        return result;
    }
}
