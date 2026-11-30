#include <functional>
#include "JoinNetworkFrame.h"
#include "resource/Layout_SRV.h"
#include "resource/String_SRV.h"
#include "resource/Resource_SRV.h"
#include "resource/Resource_SRV_Networks.h"
#include <thread>
#include "../../Service/Settings_SRV.h"

JoinNetworkFrame::JoinNetworkFrame(wxFrame* parentFrame, std::function<void()> onCloseCallback) : wxFrame(parentFrame, wxID_ANY, _("Join network"))
{
    _parentFrame = parentFrame;
    _onCloseCallback = onCloseCallback;

    Init_CreateControls();
    Init_Layout();
}

void JoinNetworkFrame::API_UI_ReportErrorMessage(ReturnValue<JoinNetworkResult> result)
{
    liveLog_TextCtrl->Clear();
    liveLog_TextCtrl->AppendText(result.returnBody.messageString);

    if (result.success) {
        allowCloseFrame = true;
        wxMessageDialog(this, _("Successfully joined network")).ShowModal();
        Close();
    }
    else {
        if (result.returnBody.messageEnum == JoinNetworkResult::Enum::TincBinFailed) {
            wxMessageDialog(this, _("Failed to run tinc program")).ShowModal();
        }
        if (result.returnBody.messageEnum == JoinNetworkResult::Enum::InvalidInviteCode) {
            wxMessageDialog(this, _("Invalid invite code, check invite code format")).ShowModal();
        }
        if (result.returnBody.messageEnum == JoinNetworkResult::Enum::ConnectFailed) {
            wxMessageDialog(this, _("Failed to connect your server")).ShowModal();
        }
        if (result.returnBody.messageEnum == JoinNetworkResult::Enum::AuthenticateFailed) {
            wxMessageDialog(this, _("Server refused your invite code")).ShowModal();
        }
        if (result.returnBody.messageEnum == JoinNetworkResult::Enum::RegisterFailed) {
            auto errorMessage = _("Register failed");
            wxMessageDialog(this, errorMessage).ShowModal();
        }
        if (result.returnBody.messageEnum == JoinNetworkResult::Enum::Other) {
            auto errorMessage = _("Unknown error") + String_SRV::newLine + result.returnBody.messageString;
            wxMessageDialog(this, errorMessage).ShowModal();
        }
    }
}

void JoinNetworkFrame::API_UI_EndJoinNetworkByInviteCodeOnError()
{
    joinByInviteCodePanel->Hide();
    retryPanel->Show();
    rootSizer->Layout();

    confirmButton->Enable(true);
    confirmButton->Hide();
    navigateSizer->Replace(confirmButton, retryButton);
    retryButton->Show();
    navigateSizer->Layout();

    cancelButton->Enable(true);
    inviteCode_TextCtrl->Enable(true);

    allowCloseFrame = true;
}

void JoinNetworkFrame::OnInviteCodeChanged(wxCommandEvent& event)
{
    namespace ss = String_SRV;

    auto text = inviteCode_TextCtrl->GetValue();
    if (text.Contains(ss::newLine) || text.Contains(ss::space)) {
        text.Replace(ss::newLine, wxEmptyString);
        text.Replace(ss::space, wxEmptyString);
        inviteCode_TextCtrl->SetValue(text);
        inviteCode_TextCtrl->SetInsertionPointEnd();
    }
}

void JoinNetworkFrame::OnJoinByComboBoxSelect(wxCommandEvent& event)
{
    joinBy = static_cast<JoinBy>(joinBy_ComboBox->GetSelection());
    if (joinBy == JoinBy::Register) {
        joinByInviteCodePanel->Hide();
        joinByRegisterPanel->Show();
        rootSizer->Layout();
    }
    if (joinBy == JoinBy::InviteCode) {
        joinByInviteCodePanel->Show();
        joinByRegisterPanel->Hide();
        rootSizer->Layout();
    }
}

std::unordered_map<wxString, RegisterApiVersion> registerApiVersionMap = {
    { wxT("1"), RegisterApiVersion::v1 },
    { wxT("1s"), RegisterApiVersion::v1s }
};

void JoinNetworkFrame::OnConfirmButtonClick_JoinByRegister_UiEnable(bool enable)
{
    confirmButton->Enable(enable);
    cancelButton->Enable(enable);
    joinBy_ComboBox->Enable(enable);
    saveAs_ComboBox->Enable(enable);
    serverAddressAndPort_ComboBox->Enable(enable);
}

void JoinNetworkFrame::OnConfirmButtonClick_JoinByRegister()
{
    OnConfirmButtonClick_JoinByRegister_UiEnable(false);

    auto getNetworkName = OnConfirmButtonClick_GetNetworkName();
    if (getNetworkName.success == false) {
        OnConfirmButtonClick_JoinByRegister_UiEnable(true);
        return;
    }
    auto networkName = getNetworkName.returnBody;

    const wxString UrlPartApi = wxT("api");
    auto serverString = serverAddressAndPort_ComboBox->GetValue();
    if (serverString.StartsWith(UrlPartApi) == false) {
        wxMessageDialog(this, _("Server information should start with \"api\"")).ShowModal();
        OnConfirmButtonClick_JoinByRegister_UiEnable(true);
        return;
    }

    const wxString UrlDelimiterColenSlash2 = wxT("://");
    const wxString UrlDelimiterColen = wxT(":");
    const wxString UrlDelimiterSlash = wxT("/");
    auto urlPartWithoutApi = serverString.Mid(UrlPartApi.Length());
    auto slash2Position = urlPartWithoutApi.find(UrlDelimiterColenSlash2);

    auto apiVersionString = urlPartWithoutApi.SubString(0, slash2Position - 1);
    if (registerApiVersionMap.count(apiVersionString) == 0) {
        wxMessageDialog(this, _("Unknown api version: ") + apiVersionString).ShowModal();
        OnConfirmButtonClick_JoinByRegister_UiEnable(true);
        return;
    }
    auto apiVersion = registerApiVersionMap[apiVersionString];

    auto urlPartWithoutSlash2 = urlPartWithoutApi.Mid(slash2Position + UrlDelimiterColenSlash2.Length());
    auto registerRequestUrl = urlPartWithoutSlash2;

    allowCloseFrame = false;
    std::thread t1(&JoinNetworkFrame::API_SRV_JoinNetworkByRegister, this, networkName.ToStdWstring(), apiVersion, registerRequestUrl.ToStdWstring());
    t1.detach();
}

ReturnValue<wxString> JoinNetworkFrame::OnConfirmButtonClick_GetNetworkName()
{
    namespace ss = String_SRV;
    namespace rs = Resource_SRV;

    auto result = ReturnValue<wxString>();

    auto networkName = saveAs_ComboBox->GetValue();
    if (networkName == wxEmptyString) {
        wxMessageDialog(this, _("Network name is required")).ShowModal();
        return result;
    }

    auto isValidFileOrDir = rs::IsValidFileOrDir(networkName);
    if (isValidFileOrDir.success == false) {
        auto hint = _("Network name must be a valid folder name")
            + ss::newLine + _("First discovered invalid character: ")
            + isValidFileOrDir.returnBody;
        wxMessageDialog(this, hint).ShowModal();
        return result;
    }

    auto networkDir = rs::Networks::GetNetworksDir();
    networkDir.AppendDir(networkName);
    if (networkDir.DirExists()) {
        wxMessageDialog(this, _("Network name already exist, use another one")).ShowModal();
        return result;
    }

    result.returnBody = networkName;
    result.success = true;
    return result;
}

void JoinNetworkFrame::OnConfirmButtonClick_JoinByInviteCode_UiEnable(bool enable)
{
    confirmButton->Enable(enable);
    cancelButton->Enable(enable);
    joinBy_ComboBox->Enable(enable);
    saveAs_ComboBox->Enable(enable);
    inviteCode_TextCtrl->Enable(enable);
}

void JoinNetworkFrame::OnConfirmButtonClick_JoinByInviteCode()
{
    OnConfirmButtonClick_JoinByInviteCode_UiEnable(false);

    auto getNetworkName = OnConfirmButtonClick_GetNetworkName();
    if (getNetworkName.success == false) {
        OnConfirmButtonClick_JoinByInviteCode_UiEnable(true);
        return;
    }
    auto networkName = getNetworkName.returnBody;

    allowCloseFrame = false;
    auto inviteCode = inviteCode_TextCtrl->GetValue();
    std::thread t1(&JoinNetworkFrame::API_SRV_JoinNetworkByInviteCode, this, networkName.ToStdWstring(), inviteCode.ToStdWstring());
    t1.detach();
}

void JoinNetworkFrame::OnConfirmButtonClick(wxCommandEvent& event)
{
    if (joinBy == JoinBy::Register) {
        OnConfirmButtonClick_JoinByRegister();
    }
    if (joinBy == JoinBy::InviteCode) {
        OnConfirmButtonClick_JoinByInviteCode();
    }
}

void JoinNetworkFrame::OnCancelButtonClick(wxCommandEvent& event)
{
    Close();
}

void JoinNetworkFrame::OnRetryButtonClick(wxCommandEvent& event)
{
    joinBy_ComboBox->Enable(true);
    saveAs_ComboBox->Enable(true);

    if (joinBy == JoinBy::Register) {
        retryPanel->Hide();
        joinByRegisterPanel->Show();
        rootSizer->Layout();
    }
    if (joinBy == JoinBy::InviteCode) {
        retryPanel->Hide();
        joinByInviteCodePanel->Show();
        rootSizer->Layout();
    }

    retryButton->Hide();
    navigateSizer->Replace(retryButton, confirmButton);
    confirmButton->Show();
    navigateSizer->Layout();
}

void JoinNetworkFrame::Init_CreateControls()
{
    namespace ss = Settings_SRV;

    rootPanel = new wxPanel(this);
    joinBy_StaticText = new wxStaticText(rootPanel, wxID_ANY, _("Join by"));
    joinBy_ComboBox = new wxComboBox(rootPanel, wxID_ANY, wxEmptyString, wxDefaultPosition, wxDefaultSize, 0, NULL, wxCB_READONLY);
    joinBy_ComboBox->Append(_("Register on server"));
    joinBy_ComboBox->Append(_("Invite code"));
    joinBy_ComboBox->SetSelection(static_cast<int>(JoinBy::Register));
    joinBy_ComboBox->Bind(wxEVT_COMBOBOX, &JoinNetworkFrame::OnJoinByComboBoxSelect, this);
    saveAs_StaticText = new wxStaticText(rootPanel, wxID_ANY, _("Save as (network name)"));
    saveAs_ComboBox = new wxComboBox(rootPanel, wxID_ANY);
    saveAs_ComboBox->Append(L"Default");

    joinByInviteCodePanel = new wxPanel(rootPanel);
    {
        inviteCode_StaticText = new wxStaticText(joinByInviteCodePanel, wxID_ANY, _("Type invite code:"));
        inviteCode_TextCtrl = new wxTextCtrl(joinByInviteCodePanel, wxID_ANY, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxTE_MULTILINE);
        inviteCode_TextCtrl->Bind(wxEVT_TEXT, &JoinNetworkFrame::OnInviteCodeChanged, this);
    }
    joinByInviteCodePanel->Hide();
    joinByRegisterPanel = new wxPanel(rootPanel);
    {
        serverAddressAndPort_StaticText = new wxStaticText(joinByRegisterPanel, wxID_ANY, _("Server address and port:"));
        serverAddressAndPort_ComboBox = new wxComboBox(joinByRegisterPanel, wxID_ANY);
        {
            auto getComboBoxItems = ss::ReadArray(ss::programConfig.get(), SettingKeys_Program::lists_registerServer);
            if (getComboBoxItems.success) {
                serverAddressAndPort_ComboBox->Set(getComboBoxItems.returnBody);
                serverAddressAndPort_ComboBox->SetSelection(0);
            }
        }
    }
    retryPanel = new wxPanel(rootPanel);
    {
        liveLog_StaticText = new wxStaticText(retryPanel, wxID_ANY, _("Error log:"));
        liveLog_TextCtrl = new wxTextCtrl(retryPanel, wxID_ANY, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxTE_READONLY | wxTE_MULTILINE);
    }
    retryPanel->Hide();

    confirmButton = new wxButton(rootPanel, wxID_ANY, _("Join"));
    confirmButton->Bind(wxEVT_BUTTON, &JoinNetworkFrame::OnConfirmButtonClick, this);
    retryButton = new wxButton(rootPanel, wxID_ANY, _("Retry"));
    retryButton->Bind(wxEVT_BUTTON, &JoinNetworkFrame::OnRetryButtonClick, this);
    retryButton->Hide();
    cancelButton = new wxButton(rootPanel, wxID_ANY, _("Cancel"));
    cancelButton->Bind(wxEVT_BUTTON, &JoinNetworkFrame::OnCancelButtonClick, this);

    Bind(wxEVT_CLOSE_WINDOW, &JoinNetworkFrame::OnClose, this);
}

void JoinNetworkFrame::Init_Layout()
{
    namespace ls = Layout_SRV;

    SetMinClientSize(wxSize(480, 320));

    rootSizer = new wxBoxSizer(wxVERTICAL);
    rootPanel->SetSizer(rootSizer);
    ls::AddFixedSpacer(wxTOP, ls::SpaceToFrameBorder, rootSizer);

    wxBoxSizer* headerSizer = new wxBoxSizer(wxHORIZONTAL);
    {
        wxBoxSizer* joinBySizer = new wxBoxSizer(wxVERTICAL);
        joinBySizer->Add(joinBy_StaticText, 0, wxLEFT, ls::SpaceToFrameBorder);
        ls::AddFixedSpacer(wxTOP, ls::SpaceBetweenControl, joinBySizer);
        joinBySizer->Add(joinBy_ComboBox, 0, wxLEFT, ls::SpaceToFrameBorder);
        headerSizer->Add(joinBySizer);

        wxBoxSizer* saveAsSizer = new wxBoxSizer(wxVERTICAL);
        saveAsSizer->Add(saveAs_StaticText, 0, wxLEFT, ls::SpaceToFrameBorder);
        ls::AddFixedSpacer(wxTOP, ls::SpaceBetweenControl, saveAsSizer);
        saveAsSizer->Add(saveAs_ComboBox, 1, wxLEFT | wxEXPAND, ls::SpaceToFrameBorder);
        headerSizer->Add(saveAsSizer, 1, wxEXPAND);
    }
    rootSizer->Add(headerSizer);
    ls::AddFixedSpacer(wxTOP, ls::SpaceBetweenControl, rootSizer);

    {
        wxBoxSizer* joinByInviteCodeSizer = new wxBoxSizer(wxVERTICAL);
        joinByInviteCodePanel->SetSizer(joinByInviteCodeSizer);
        joinByInviteCodeSizer->Add(inviteCode_StaticText, 0, wxLEFT, ls::SpaceToFrameBorder);
        ls::AddFixedSpacer(wxTOP, ls::SpaceBetweenControl, joinByInviteCodeSizer);

        wxBoxSizer* inviteCodeTextCtrlSizer = new wxBoxSizer(wxHORIZONTAL);
        joinByInviteCodeSizer->Add(inviteCodeTextCtrlSizer, 1, wxEXPAND);
        inviteCodeTextCtrlSizer->Add(0, 0, 0, wxLEFT, ls::SpaceToFrameBorder);
        inviteCodeTextCtrlSizer->Add(inviteCode_TextCtrl, ls::TakeAllSpace, wxEXPAND);
        inviteCodeTextCtrlSizer->Add(0, 0, 0, wxRIGHT, ls::SpaceToFrameBorder);
        ls::AddFixedSpacer(wxTOP, ls::SpaceBetweenControl, joinByInviteCodeSizer);

        rootSizer->Add(joinByInviteCodePanel, 1, wxEXPAND);
    }

    {
        wxBoxSizer* joinByRegisterSizer = new wxBoxSizer(wxVERTICAL);
        joinByRegisterPanel->SetSizer(joinByRegisterSizer);
        joinByRegisterSizer->Add(serverAddressAndPort_StaticText, 0, wxLEFT, ls::SpaceToFrameBorder);
        ls::AddFixedSpacer(wxTOP, ls::SpaceBetweenControl, joinByRegisterSizer);

        wxBoxSizer* serverAddressAndPortComboBoxSizer = new wxBoxSizer(wxHORIZONTAL);
        joinByRegisterSizer->Add(serverAddressAndPortComboBoxSizer, 1, wxEXPAND);
        serverAddressAndPortComboBoxSizer->Add(0, 0, 0, wxLEFT, ls::SpaceToFrameBorder);
        serverAddressAndPortComboBoxSizer->Add(serverAddressAndPort_ComboBox, ls::TakeAllSpace);
        serverAddressAndPortComboBoxSizer->Add(0, 0, 0, wxRIGHT, ls::SpaceToFrameBorder);
        ls::AddFixedSpacer(wxTOP, ls::SpaceBetweenControl, joinByRegisterSizer);

        rootSizer->Add(joinByRegisterPanel, 1, wxEXPAND);
    }

    {
        wxBoxSizer* retrySizer = new wxBoxSizer(wxVERTICAL);
        retryPanel->SetSizer(retrySizer);
        retrySizer->Add(liveLog_StaticText, 0, wxLEFT, ls::SpaceToFrameBorder);
        ls::AddFixedSpacer(wxTOP, ls::SpaceBetweenControl, retrySizer);

        wxBoxSizer* liveLogTextCtrlSizer = new wxBoxSizer(wxHORIZONTAL);
        retrySizer->Add(liveLogTextCtrlSizer, 1, wxEXPAND);
        liveLogTextCtrlSizer->Add(0, 0, 0, wxLEFT, ls::SpaceToFrameBorder);
        liveLogTextCtrlSizer->Add(liveLog_TextCtrl, ls::TakeAllSpace, wxEXPAND);
        liveLogTextCtrlSizer->Add(0, 0, 0, wxRIGHT, ls::SpaceToFrameBorder);
        ls::AddFixedSpacer(wxTOP, ls::SpaceBetweenControl, retrySizer);

        rootSizer->Add(retryPanel, 1, wxEXPAND);
    }

    navigateSizer = new wxBoxSizer(wxHORIZONTAL);
    rootSizer->Add(navigateSizer);
    navigateSizer->AddStretchSpacer(ls::TakeAllSpace);
    navigateSizer->Add(confirmButton, 1, wxRIGHT, ls::SpaceBetweenControl);
    navigateSizer->Add(cancelButton, 1, wxRIGHT, ls::SpaceToFrameBorder);

    ls::AddFixedSpacer(wxTOP, ls::SpaceToFrameBorder, rootSizer);

    Fit();
}

void JoinNetworkFrame::OnClose(wxCloseEvent& event)
{
    if (allowCloseFrame == false) {
        return;
    }

    _onCloseCallback();
    _parentFrame->Raise();

    event.Skip();
}
