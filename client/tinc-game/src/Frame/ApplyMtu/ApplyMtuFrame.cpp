#include "ApplyMtuFrame.h"
#include "resource/String_SRV.h"
#include "resource/Layout_SRV.h"
#include "../../Service/TapDevice_SRV.h"

ApplyMtuFrame::ApplyMtuFrame(OptimizeMtuFrame* parentFrame, long mtuValue_IPv4, long mtuValue_IPv6) : wxFrame(parentFrame, wxID_ANY, _("Apply MTU"))
{
    _parentFrame = parentFrame;
    _mtuValue_IPv4 = mtuValue_IPv4;
    _mtuValue_IPv6 = mtuValue_IPv6;

    Init_CreateControls();
    Init_Layout();
}

void ApplyMtuFrame::Init_CreateControls()
{
    rootPanel = new wxPanel(this);
    chooseAdapter_StaticText = new wxStaticText(rootPanel, wxID_ANY, _("Set MTU to network interface"));

    chooseAdapter_ComboBox = new wxComboBox(rootPanel, wxID_ANY, wxEmptyString, wxDefaultPosition, wxDefaultSize, 0, NULL, wxCB_READONLY);
    {
        auto getNetworkAdapterList = TapDevice_SRV::API_SRV_GetNetworkAdapterList();
        if (getNetworkAdapterList.success) {
            int mapIndex = 0;
            for (size_t adapterIndex = 0; adapterIndex < getNetworkAdapterList.returnBody.size(); adapterIndex++)
            {
                auto adapter = getNetworkAdapterList.returnBody[adapterIndex];
                if (adapter.IsLoopback() == false) {
                    chooseAdapter_ComboBox_RawData.insert({ mapIndex, adapter });
                    chooseAdapter_ComboBox->Append(adapter.friendlyName + " | " + adapter.modelName);
                    mapIndex = mapIndex + 1;
                }
            }
        }
    }
    chooseAdapter_ComboBox->Bind(wxEVT_COMBOBOX, &ApplyMtuFrame::OnChooseTargetInterfaceChange, this);

    chooseAdapter_HelpMeDecideButton = new wxButton(rootPanel, wxID_ANY, _("Help me decide"));
    chooseAdapter_HelpMeDecideButton->Bind(wxEVT_BUTTON, &ApplyMtuFrame::OnHelpMeDecideButton, this);
    displayMtu_IPv4_StaticText = new wxStaticText(rootPanel, wxID_ANY, wxT("IPv4:"));
    displayMtu_IPv4_TextCtrl = new wxTextCtrl(rootPanel, wxID_ANY, std::to_wstring(_mtuValue_IPv4));
    displayMtu_IPv6_StaticText = new wxStaticText(rootPanel, wxID_ANY, wxT("IPv6:"));
    displayMtu_IPv6_TextCtrl = new wxTextCtrl(rootPanel, wxID_ANY, std::to_wstring(_mtuValue_IPv6));
    yourCommand_StaticText = new wxStaticText(rootPanel, wxID_ANY, _("Your command"));
    yourCommand_TextCtrl = new wxTextCtrl(rootPanel, wxID_ANY, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxTE_READONLY);
    yourCommand_CopyButton = new wxButton(rootPanel, wxID_ANY, _("Copy"));
    yourCommand_CopyButton->Enable(false);
    yourCommand_CopyButton->Bind(wxEVT_BUTTON, &ApplyMtuFrame::OnCopyButton, this);
    navigate_ApplyButton = new wxButton(rootPanel, wxID_ANY, _("Apply"));
    navigate_ApplyButton->Bind(wxEVT_BUTTON, &ApplyMtuFrame::OnConfirmButton, this);
    navigate_CancelButton = new wxButton(rootPanel, wxID_ANY, _("Cancel"));
    navigate_CancelButton->Bind(wxEVT_BUTTON, &ApplyMtuFrame::OnCancelButton, this);

    Bind(wxEVT_CLOSE_WINDOW, &ApplyMtuFrame::OnClose, this);
}

void ApplyMtuFrame::Init_Layout()
{
    namespace ls = Layout_SRV;

    SetMinClientSize(wxSize(480, 290));

    auto rootSizer = new wxBoxSizer(wxVERTICAL);
    rootPanel->SetSizer(rootSizer);
    ls::AddFixedSpacer(wxTOP, ls::SpaceToFrameBorder, rootSizer);

    rootSizer->Add(chooseAdapter_StaticText, 0, wxLEFT, ls::SpaceToFrameBorder);
    ls::AddFixedSpacer(wxTOP, ls::SpaceBetweenControl, rootSizer);

    auto chooseAdapterSizer = new wxBoxSizer(wxHORIZONTAL);
    {
        rootSizer->Add(chooseAdapterSizer);
        ls::AddFixedSpacer(wxLEFT, ls::SpaceToFrameBorder, chooseAdapterSizer);
        chooseAdapter_ComboBox->SetMinSize(wxSize(100, -1));
        chooseAdapterSizer->Add(chooseAdapter_ComboBox, ls::TakeAllSpace, wxRIGHT, ls::SpaceBetweenControl);
        chooseAdapterSizer->Add(chooseAdapter_HelpMeDecideButton, 1, wxRIGHT, ls::SpaceToFrameBorder);
        ls::AddFixedSpacer(wxTOP, ls::SpaceBetweenControl, rootSizer);
    }
    auto displayMtu_IPv4_Sizer = new wxBoxSizer(wxHORIZONTAL);
    {
        rootSizer->Add(displayMtu_IPv4_Sizer);
        ls::AddFixedSpacer(wxLEFT, ls::SpaceToFrameBorder, displayMtu_IPv4_Sizer);
        displayMtu_IPv4_Sizer->Add(displayMtu_IPv4_StaticText, 0, wxRIGHT, ls::SpaceBetweenControl);
        displayMtu_IPv4_TextCtrl->SetMinSize(wxSize(60, -1));
        displayMtu_IPv4_Sizer->Add(displayMtu_IPv4_TextCtrl, 1);
        displayMtu_IPv4_Sizer->AddStretchSpacer(ls::TakeAllSpace);
    }
    ls::AddFixedSpacer(wxTOP, ls::SpaceBetweenControl, rootSizer);
    auto displayMtu_IPv6_Sizer = new wxBoxSizer(wxHORIZONTAL);
    {
        rootSizer->Add(displayMtu_IPv6_Sizer);
        ls::AddFixedSpacer(wxLEFT, ls::SpaceToFrameBorder, displayMtu_IPv6_Sizer);
        displayMtu_IPv6_Sizer->Add(displayMtu_IPv6_StaticText, 0, wxRIGHT, ls::SpaceBetweenControl);
        displayMtu_IPv6_TextCtrl->SetMinSize(wxSize(60, -1));
        displayMtu_IPv6_Sizer->Add(displayMtu_IPv6_TextCtrl, 1);
        displayMtu_IPv6_Sizer->AddStretchSpacer(ls::TakeAllSpace);
    }
    ls::AddFixedSpacer(wxTOP, ls::SpaceBetweenControl, rootSizer);
    rootSizer->Add(yourCommand_StaticText, 0, wxLEFT, ls::SpaceToFrameBorder);
    ls::AddFixedSpacer(wxTOP, ls::SpaceBetweenControl, rootSizer);

    auto yourCommandSizer = new wxBoxSizer(wxHORIZONTAL);
    rootSizer->Add(yourCommandSizer);
    ls::AddFixedSpacer(wxLEFT, ls::SpaceToFrameBorder, yourCommandSizer);
    yourCommandSizer->Add(yourCommand_TextCtrl, ls::TakeAllSpace, wxRIGHT, ls::SpaceBetweenControl);
    yourCommandSizer->Add(yourCommand_CopyButton, 1, wxRIGHT, ls::SpaceToFrameBorder);
    ls::AddFixedSpacer(wxTOP, ls::SpaceBetweenControl, rootSizer);

    rootSizer->AddStretchSpacer(ls::TakeAllSpace);

    auto navigateSizer = new wxBoxSizer(wxHORIZONTAL);
    rootSizer->Add(navigateSizer);
    navigateSizer->AddStretchSpacer(ls::TakeAllSpace);
    navigateSizer->Add(navigate_ApplyButton, 1, wxRIGHT, ls::SpaceBetweenControl);
    navigateSizer->Add(navigate_CancelButton, 1, wxRIGHT, ls::SpaceToFrameBorder);

    ls::AddFixedSpacer(wxTOP, ls::SpaceToFrameBorder, rootSizer);

    Fit();
}

void ApplyMtuFrame::OnClose(wxCloseEvent& event)
{
    _parentFrame->Raise();

    event.Skip();
}

void ApplyMtuFrame::OnHelpMeDecideButton(wxCommandEvent& evt)
{
    auto openNetworkControlPanel = TapDevice_SRV::API_SRV_OpenNetworkControlPanel();
    if (openNetworkControlPanel == false) {
        wxMessageDialog(this, TapDevice_SRV::openNetworkControlPanelFailedMessage).ShowModal();
    }
}

void ApplyMtuFrame::OnChooseTargetInterfaceChange(wxCommandEvent& evt)
{
    auto selectedIndex = chooseAdapter_ComboBox->GetSelection();
    auto adapter = chooseAdapter_ComboBox_RawData[selectedIndex];

    auto netshCommand = API_SRV_GetNetshCommand(adapter.friendlyName, _mtuValue_IPv4, _mtuValue_IPv6);
    yourCommand_TextCtrl->SetValue(netshCommand);
    yourCommand_CopyButton->Enable(true);
}

void ApplyMtuFrame::OnCopyButton(wxCommandEvent& evt)
{
    yourCommand_TextCtrl->SelectAll();
    yourCommand_TextCtrl->Copy();
    yourCommand_TextCtrl->SelectNone();
    API_SRV_OpenCommandPrompt();
}

void ApplyMtuFrame::OnConfirmButton(wxCommandEvent& evt)
{
    auto selectedIndex = chooseAdapter_ComboBox->GetSelection();
    if (selectedIndex == wxNOT_FOUND) {
        wxMessageDialog(this, _("Select network interface before apply MTU values.")).ShowModal();
        return;
    }

    auto mtu_IPv4_Text = displayMtu_IPv4_TextCtrl->GetValue();
    long mtu_IPv4_Long;
    {
        bool validMtu_IPv4 = mtu_IPv4_Text.ToLong(&mtu_IPv4_Long);
        if (validMtu_IPv4 == false) {
            wxMessageDialog(this, _("Invalid IPv4 MTU value")).ShowModal();
            return;
        }
    }
    auto mtu_IPv6_Text = displayMtu_IPv6_TextCtrl->GetValue();
    long mtu_IPv6_Long;
    {

        bool validMtu_IPv6 = mtu_IPv6_Text.ToLong(&mtu_IPv6_Long);
        if (validMtu_IPv6 == false) {
            wxMessageDialog(this, _("Invalid IPv6 MTU value")).ShowModal();
            return;
        }
    }

    auto adapter = chooseAdapter_ComboBox_RawData[selectedIndex];
    auto applyMtu = API_SRV_ApplyMtu(mtu_IPv4_Long, mtu_IPv6_Long, adapter.friendlyName);

    namespace ss = String_SRV;
    wxString successText = _("Apply MTU success");
    wxString failedText = _("Failed to apply MTU values") + ss::newLine;

    if (applyMtu.success) {
        wxMessageDialog(this, successText).ShowModal();
        Close();
    }
    else {
        switch (applyMtu.returnBody.messageEnum) {
        case ApplyMtuResult::Enum::InvalidAdapterName:
            failedText = failedText + _("Invalid adapter name: ") + ss::doubleQuotes + adapter.friendlyName + ss::doubleQuotes + ss::newLine
                + _("If your adapter name contains non English characters, try copy command and run manually in command prompt. You can right click in command prompt window to paste your command");
            wxMessageDialog(this, failedText).ShowModal();
            break;
        case ApplyMtuResult::Enum::Failed_IPv6:
            // Ignore IPv6 error
            wxMessageDialog(this, successText).ShowModal();
            break;
        case ApplyMtuResult::Enum::Other:
        case ApplyMtuResult::Enum::Failed_IPv4:
            failedText = failedText + _("Unknown error: ") + applyMtu.returnBody.messageString;
            wxMessageDialog(this, failedText).ShowModal();
            break;
        }
    }
}

void ApplyMtuFrame::OnCancelButton(wxCommandEvent& evt)
{
    Close();
}
