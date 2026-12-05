#pragma once
#include <mutex>
#include <memory>
#include <string>
#include <sstream>
#include <condition_variable>
#include <wx/wx.h>
#include "resource/Lock_SRV.h"
#include "resource/ReturnValue.h"
#include "resource/Resource_SRV_wxWidgets.h"
#include <wx/filename.h>

struct UpdateResult {
    enum class Enum {
        UnknownVersion,
        NoLogFile,
        Copy,
        Rename,
        Remove,
        FileLocked,
        Other
    };
    Enum messageEnum = Enum::Other;
    std::wstring messageString;
};

struct PrepareUpdateResult {
    enum class Enum {
        NoLogFile,
        Copy,
        Rename,
        Remove,
        Other
    };
    Enum messageEnum = Enum::Other;
    std::wstring messageString;
};

class MainFrame : public wxFrame
{
public:
    MainFrame();
    static bool command_prepareUpdate;
    static bool command_uninstall;
    static int returnCode;

private:
    std::mutex uiMutex;
    std::condition_variable uiCb;
    bool uiUnlocked = false;

    wxPanel* rootPanel;
    wxStaticText* text;

    void API_UI_ReportUpdateResult(ReturnValue<UpdateResult> result);
    void API_UI_ReportPrepareUpdateResult(ReturnValue<PrepareUpdateResult> result);

    bool API_SRV_AskUserRetry(wxString& message);
    struct CheckRunningExecutableResult {
        enum class Enum {
            UserCancel,
            UnknownErrorWindowsAPI
        };
        Enum messageEnum = Enum::UserCancel;
        std::wstring messageString;
    };
    ReturnValue<CheckRunningExecutableResult> API_SRV_CheckRunningExecutable();

    void API_SRV_Update_EndLogToFile();
    void API_SRV_Update_OnCopyFail(ReturnValue<UpdateResult>& result, wxFileName& srcfile, wxFileName& destfile);
    void API_SRV_Update_OnRenameFail(ReturnValue<UpdateResult>& result, wxFileName& srcfile, wxFileName& destfile);
    void API_SRV_Update_OnRemoveFail(ReturnValue<UpdateResult>& result, wxFileName& file);
    void API_SRV_Update();

    void API_SRV_PrepareUpdate_EndLogToFile();
    void API_SRV_PrepareUpdate_OnCopyFail(ReturnValue<PrepareUpdateResult>& result, wxFileName& srcfile, wxFileName& destfile);
    void API_SRV_PrepareUpdate_OnRenameFail(ReturnValue<PrepareUpdateResult>& result, wxFileName& srcfile, wxFileName& destfile);
    void API_SRV_PrepareUpdate_OnRemoveFail(ReturnValue<PrepareUpdateResult>& result, wxFileName& file);
    bool API_SRV_PrepareUpdate();
    void API_SRV_ProcessAdditionalArgument();

    void Init_CreateControls();
    void Init_Layout();
    void Init_PostLayout();
};
