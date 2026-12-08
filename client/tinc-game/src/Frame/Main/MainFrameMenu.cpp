#include <functional>
#include <vector>
#include <boost/process.hpp>
#include <boost/process/windows.hpp>
#include <wx/filename.h>
#include <wx/dir.h>
#include "MainFrame.h"
#include "resource/String_SRV.h"
#include "resource/Resource_SRV.h"
#include "resource/Resource_SRV_Bat.h"
#include "resource/Resource_SRV_Networks.h"
#include "../EditNetwork/EditNetworkFrame.h"
#include "../JoinNetwork/JoinNetworkFrame.h"
#include "../RenameNetwork/RenameNetworkFrame.h"
#include "../ManageTap/ManageTapFrame.h"
#include "../Settings/SettingsFrame.h"
#include "../OptimizeMtu/OptimizeMtuFrame.h"
#include "../Help/HelpFrame.h"

bool MainFrame::AllowMakeChange(bool showDialog) {
    bool allAllowMakeChange = true;

    for (const auto& pair : currentNetwork_ComboBox_RawData) {
        allAllowMakeChange = allAllowMakeChange && pair.second->connected == false;
    }

    if (allAllowMakeChange == false && showDialog) {
        wxMessageDialog(this, _("Disconnect ALL network before making changes")).ShowModal();
    }

    return allAllowMakeChange;
}

void MainFrame::OnMenuNetworksEdit(wxCommandEvent& event)
{
    auto networkSelection = currentNetwork_ComboBox->GetSelection();
    if (networkSelection == wxNOT_FOUND) {
        wxMessageDialog(this, _("Not select network")).ShowModal();
        return;
    }

    auto& networkRawData = currentNetwork_ComboBox_RawData[networkSelection];

    if (networkRawData->connected) {
        wxMessageDialog(this, _("Disconnect network before edit: ") + networkRawData->network.networkName).ShowModal();
        return;
    }

    auto editNetworkFrame = new EditNetworkFrame(this, &networkRawData->network);
    editNetworkFrame->Center();
    editNetworkFrame->Show();
}

void MainFrame::OnJoinNetworkFrameCloseCallback()
{
    OnMenuNetworksReload_Internal();
}

void MainFrame::OnMenuNetworksJoin(wxCommandEvent& event)
{
    bool allAllowEdit = AllowMakeChange();
    if (allAllowEdit == false) {
        return;
    }

    std::function<void()> redirectCallback = std::bind(&MainFrame::OnJoinNetworkFrameCloseCallback, this);
    auto joinNetworkFrame = new JoinNetworkFrame(this, redirectCallback);
    joinNetworkFrame->Center();
    joinNetworkFrame->Show();
}

void MainFrame::OnRenameNetworkFrameCloseCallback()
{
    OnMenuNetworksReload_Internal();
}

void MainFrame::OnMenuNetworksRename(wxCommandEvent& event)
{
    bool allAllowEdit = AllowMakeChange();
    if (allAllowEdit == false) {
        return;
    }

    auto networkSelection = currentNetwork_ComboBox->GetSelection();
    if (networkSelection == wxNOT_FOUND) {
        wxMessageDialog(this, _("Not select network")).ShowModal();
        allAllowEdit = true;
        return;
    }
    auto& networkRawData = currentNetwork_ComboBox_RawData[networkSelection];

    std::function<void()> redirectCallback = std::bind(&MainFrame::OnRenameNetworkFrameCloseCallback, this);
    auto renameNetworkFrame = new RenameNetworkFrame(this, &networkRawData->network, redirectCallback);
    renameNetworkFrame->Center();
    renameNetworkFrame->Show();
}

void MainFrame::OnMenuNetworksImportAndExport(wxCommandEvent& event)
{
    namespace bp = boost::process;
    namespace rs = Resource_SRV;

    bool allAllowEdit = AllowMakeChange();
    if (allAllowEdit == false) {
        return;
    }

    wxMessageDialog(this, _("Run Networks - Reload after you are done")).ShowModal();

    bp::system(bp::shell(), bp::args({ rs::Bat::cmdRumCommand, L"explorer.exe", rs::Networks::networksDir.ToStdWstring() }), bp::windows::hide);
}

void MainFrame::OnMenuNetworksReload_Internal()
{
    auto dummyConnectButton = GetInitPhaseDummyConnectButton();
    networkControlNavigateSizer->Replace(recentActiveConnectButton.get(), dummyConnectButton.get());
    recentActiveConnectButton = dummyConnectButton;
    auto dummyDisconnectButton = GetInitPhaseDummyDisconnectButton();
    networkControlNavigateSizer->Replace(recentActiveDisconnectButton.get(), dummyDisconnectButton.get());
    recentActiveDisconnectButton = dummyDisconnectButton;
    networkControlNavigateSizer->Layout();

    auto dummyIpTextCtrl = GetInitPhaseDummyIpTextCtrl();
    networkControlIpSizer->Replace(recentActiveIpTextCtrl.get(), dummyIpTextCtrl.get());
    recentActiveIpTextCtrl = dummyIpTextCtrl;
    auto dummyIpCopyAndRefreshButton = GetInitPhaseDummyIpCopyAndRefreshButton();
    networkControlIpSizer->Replace(recentActiveIpCopyAndRefreshButton.get(), dummyIpCopyAndRefreshButton.get());
    recentActiveIpCopyAndRefreshButton = dummyIpCopyAndRefreshButton;
    networkControlIpSizer->Layout();

    std::vector<std::wstring> existNetworks;
    for (size_t i = 0; i < currentNetwork_ComboBox_RawData.size(); i++)
    {
        existNetworks.push_back(currentNetwork_ComboBox_RawData[i]->network.networkName);
    }

    ReloadCurrentTap();
    ReloadCurrentNetwork();

    std::vector<std::wstring> newNetworks;
    bool exactSameList = existNetworks.size() == currentNetwork_ComboBox_RawData.size();
    if (exactSameList) {
        for (size_t i = 0; i < currentNetwork_ComboBox_RawData.size(); i++)
        {
            auto& existNetworkName = existNetworks[i];
            auto& newNetworkName = currentNetwork_ComboBox_RawData[i]->network.networkName;
            exactSameList = exactSameList && existNetworkName == newNetworkName;
        }
    }
    if (exactSameList) {
        currentNetwork_ComboBox->SetSelection(recentUsedNetworkSelection);
        currentNetwork_ComboBox->SendSelectionChangedEvent(wxEVT_COMBOBOX);
    }
}

void MainFrame::OnMenuNetworksReload(wxCommandEvent& event)
{
    bool allAllowEdit = AllowMakeChange();
    if (allAllowEdit == false) {
        return;
    }

    OnMenuNetworksReload_Internal();
}

void MainFrame::OnMenuNetworksTincShell(wxCommandEvent& event)
{
    namespace bp = boost::process;
    namespace rsb = Resource_SRV::Bat;

    auto networkSelection = currentNetwork_ComboBox->GetSelection();
    if (networkSelection == wxNOT_FOUND) {
        wxMessageDialog(this, _("Not select network")).ShowModal();
        return;
    }

    auto& networkRawData = currentNetwork_ComboBox_RawData[networkSelection];
    if (networkRawData->connected == false) {
        wxMessageDialog(this, _("Use Tinc shell after connected to network")).ShowModal();
        return;
    }

    auto networkName = networkRawData->network.networkName;
    auto dhcpAssignedAddress = networkRawData->ipTextCtrl->GetValue();
    if (dhcpAssignedAddress.IsEmpty()) {
        dhcpAssignedAddress = wxT("Not available yet");
    }

    bp::spawn(bp::shell(), bp::args({
        rsb::cmdKeepWindowCommand,
        rsb::tincShell,
        networkName,
        dhcpAssignedAddress.ToStdWstring() }
        ));
}

void MainFrame::OnMenuNetworksAdvancedDelete(wxCommandEvent& event)
{
    namespace ss = String_SRV;

    bool allAllowEdit = AllowMakeChange();
    if (allAllowEdit == false) {
        return;
    }

    auto firstHint = _("Your network password (identity) only stored on your local computer")
        + ss::newLine
        + ss::newLine + _("No way to help you recover any of your data")
        + ss::newLine + _("To join the network again, you may need another invite code")
        + ss::newLine
        + ss::newLine + _("Confirm delete network?");
    auto firstAskResult = wxMessageBox(firstHint, _("WARNING"), wxYES_NO | wxICON_ERROR, this);
    if (firstAskResult == wxNO)
    {
        return;
    }

    auto secondHint = _("Confirm delete network?");
    auto secondAskResult = wxMessageBox(secondHint, _("WARNING"), wxYES_NO | wxICON_ERROR, this);
    if (secondAskResult == wxNO)
    {
        return;
    }

    auto networkSelection = currentNetwork_ComboBox->GetSelection();
    auto& networkRawData = currentNetwork_ComboBox_RawData[networkSelection];
    wxFileName::Rmdir(networkRawData->network.GetFullPath(), wxDIR_DIRS);

    OnMenuNetworksReload_Internal();
}

void MainFrame::OnManageTapFrameCloseCallback()
{
    OnMenuNetworksReload_Internal();
}

void MainFrame::OnMenuToolsManageTap(wxCommandEvent& event)
{
    bool allAllowEdit = AllowMakeChange();
    if (allAllowEdit == false) {
        return;
    }

    std::function<void()> redirectCallback = std::bind(&MainFrame::OnManageTapFrameCloseCallback, this);
    ManageTapFrame* manageTapDeviceFrame = new ManageTapFrame(this, redirectCallback);
    manageTapDeviceFrame->Center();
    manageTapDeviceFrame->Show();
}

void MainFrame::OnMenuToolsSettings(wxCommandEvent& event)
{
    bool allAllowEdit = AllowMakeChange();
    if (allAllowEdit == false) {
        return;
    }

    if (openedFrameCount == 0)
    {
        SettingsFrame* settingsframe = new SettingsFrame(this);
        settingsframe->Center();
        settingsframe->Show();
    }
    else {
        wxMessageDialog(this, _("Close all windows before enter setting interface")).ShowModal();
    }
}

void MainFrame::OnOptimizeMtuFrameCloseCallback()
{
    openedFrameCount--;
    toolsAdvancedMenu->Enable(wxIdMenuToolsAdvancedOptimizeMtu, true);
}

void MainFrame::OnMenuToolsAdvancedOptimizeMtu(wxCommandEvent& event)
{
    toolsAdvancedMenu->Enable(wxIdMenuToolsAdvancedOptimizeMtu, false);
    openedFrameCount++;

    std::function<void()> redirectCallback = std::bind(&MainFrame::OnOptimizeMtuFrameCloseCallback, this);
    OptimizeMtuFrame* optimizeMtuframe = new OptimizeMtuFrame(this, redirectCallback);
    optimizeMtuframe->Center();
    optimizeMtuframe->Show();
}

void MainFrame::OnTroubleshootFrameCloseCallback()
{
    toolsAdvancedMenu->Enable(wxIdMenuToolsAdvancedTroubleshoot, true);
}

void MainFrame::OnMenuToolsAdvancedTroubleshoot(wxCommandEvent& event)
{
    toolsAdvancedMenu->Enable(wxIdMenuToolsAdvancedTroubleshoot, false);

    auto checkResult = Resource_SRV::IntegrityCheck();

    std::function<void()> redirectCallback = std::bind(&MainFrame::OnTroubleshootFrameCloseCallback, this);
    HelpFrame* optimizeMtuFrame_HelpFrame = new HelpFrame(this, _("Troubleshoot"), redirectCallback);
    optimizeMtuFrame_HelpFrame->SetHelpText(checkResult);
    optimizeMtuFrame_HelpFrame->Center();
    optimizeMtuFrame_HelpFrame->Show();
}
