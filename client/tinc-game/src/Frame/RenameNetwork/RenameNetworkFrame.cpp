#include <functional>
#include "RenameNetworkFrame.h"
#include "resource/String_SRV.h"
#include "resource/Layout_SRV.h"
#include "resource/Resource_SRV.h"
#include "resource/Resource_SRV_Networks.h"

RenameNetworkFrame::RenameNetworkFrame(wxFrame* parentFrame, Networks_SRV::GetNetworksResult* network, std::function<void()> onCloseCallback) : wxFrame(parentFrame, wxID_ANY, _("Rename:") + String_SRV::space + network->networkName)
{
    _parentFrame = parentFrame;
    _network = network;
    _onCloseCallback = onCloseCallback;

    Init_CreateControls();
    Init_Layout();
}

void RenameNetworkFrame::Init_CreateControls()
{
    rootPanel = new wxPanel(this);

    newName_StaticText = new wxStaticText(rootPanel, wxID_ANY, _("Rename to:"));
    newName_ComboBox = new wxComboBox(rootPanel, wxID_ANY);
    {
        newName_ComboBox->Append("Default");
    }
    confirmButton = new wxButton(rootPanel, wxID_ANY, _("Confirm"));
    confirmButton->Bind(wxEVT_BUTTON, &RenameNetworkFrame::OnConfirmButtonClick, this);
    cancelButton = new wxButton(rootPanel, wxID_ANY, _("Cancel"));
    cancelButton->Bind(wxEVT_BUTTON, &RenameNetworkFrame::OnCancelButtonClick, this);

    Bind(wxEVT_CLOSE_WINDOW, &RenameNetworkFrame::OnClose, this);
}

void RenameNetworkFrame::Init_Layout()
{
    namespace ls = Layout_SRV;

    SetMinClientSize(wxSize(280, 165));

    wxBoxSizer* rootSizer = new wxBoxSizer(wxVERTICAL);
    rootPanel->SetSizer(rootSizer);
    ls::AddFixedSpacer(wxTOP, ls::SpaceToFrameBorder, rootSizer);

    rootSizer->Add(newName_StaticText, 0, wxLEFT, ls::SpaceToFrameBorder);
    ls::AddFixedSpacer(wxTOP, ls::SpaceBetweenControl, rootSizer);


    wxBoxSizer* newNameSizer = new wxBoxSizer(wxHORIZONTAL);
    rootSizer->Add(newNameSizer, 1, wxEXPAND);
    newNameSizer->Add(0, 0, 0, wxLEFT, ls::SpaceToFrameBorder);
    newNameSizer->Add(newName_ComboBox, 1, wxEXPAND);
    newNameSizer->Add(0, 0, 0, wxRIGHT, ls::SpaceToFrameBorder);
    ls::AddFixedSpacer(wxTOP, ls::SpaceBetweenControl, rootSizer);

    rootSizer->Add(0, 0, ls::TakeAllSpace, wxEXPAND);
    wxBoxSizer* navigateSizer = new wxBoxSizer(wxHORIZONTAL);
    rootSizer->Add(navigateSizer);
    navigateSizer->AddStretchSpacer(ls::TakeAllSpace);
    navigateSizer->Add(confirmButton, 1, wxRIGHT, ls::SpaceBetweenControl);
    navigateSizer->Add(cancelButton, 1, wxRIGHT, ls::SpaceToFrameBorder);

    ls::AddFixedSpacer(wxTOP, ls::SpaceToFrameBorder, rootSizer);

    Fit();
}

void RenameNetworkFrame::OnConfirmButtonClick(wxCommandEvent& event)
{
    namespace ss = String_SRV;
    namespace rs = Resource_SRV;

    confirmButton->Enable(false);
    cancelButton->Enable(false);

    auto networkName = newName_ComboBox->GetValue();
    if (networkName == wxEmptyString) {
        wxMessageDialog(this, _("New network name is required")).ShowModal();
        confirmButton->Enable(true);
        cancelButton->Enable(true);
        return;
    }

    auto isValidFileOrDir = rs::IsValidFileOrDir(networkName);
    if (isValidFileOrDir.success == false) {
        auto hint = _("Network name must be a valid folder name")
            + ss::newLine + _("First discovered invalid character: ")
            + isValidFileOrDir.returnBody;
        wxMessageDialog(this, hint).ShowModal();
        confirmButton->Enable(true);
        cancelButton->Enable(true);
        return;
    }

    auto newNetworkDir = rs::Networks::GetNetworksDir();
    newNetworkDir.AppendDir(networkName);
    if (newNetworkDir.DirExists()) {
        wxMessageDialog(this, _("Network name already exist, use another one")).ShowModal();
        confirmButton->Enable(true);
        cancelButton->Enable(true);
        return;
    }

    auto existNetworkDir = rs::Networks::GetNetworksDir();
    existNetworkDir.AppendDir(_network->networkName);
    bool result = wxRenameFile(existNetworkDir.GetFullPath(), newNetworkDir.GetFullPath());
    if (result) {
        Close();
    }
}

void RenameNetworkFrame::OnCancelButtonClick(wxCommandEvent& event)
{
    Close();
}

void RenameNetworkFrame::OnClose(wxCloseEvent& event)
{
    _onCloseCallback();
    _parentFrame->Raise();

    event.Skip();
}
