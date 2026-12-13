#include <chrono>
#include <memory>
#include <thread>
#include <vector>
#include <sstream>
#include <wx/spinctrl.h>
#include "MainFrame.h"
#include "../../Service/Settings_SRV.h"
#include "../../Service/Networks_SRV.h"

void MainFrame::API_UI_SetDisconnectStatus(bool enable, PerNetworkData* perNetworkData)
{
    perNetworkData->disconnectButton->Enable(enable);
    perNetworkData->ipCopyAndRefreshButton->Enable(enable);
    if (enable == false) {
        perNetworkData->ipTextCtrl->Clear();
    }
}

void MainFrame::API_UI_SetEditButtonEnable(bool enable, wxButton* editButton)
{
    editButton->Enable(enable);
}

void MainFrame::API_UI_ReportStatus(std::wstring status, tincTextCtrl* liveLog)
{
    liveLog->tincAppendText(status);
}

void MainFrame::OnCurrentNetworkChange(wxCommandEvent& evt)
{
    auto selection = currentNetwork_ComboBox->GetSelection();
    auto& rawData = currentNetwork_ComboBox_RawData[selection];

    {
        recentActiveLiveLog->Hide();
        liveLogSizer->Replace(recentActiveLiveLog.get(), rawData->liveLog.get());
        rawData->liveLog->Show();
        recentActiveLiveLog = rawData->liveLog;

        liveLogSizer->Layout();
    }

    {
        recentActiveConnectButton->Hide();
        networkControlNavigateSizer->Replace(recentActiveConnectButton.get(), rawData->connectButton.get());
        rawData->connectButton->Show();
        recentActiveConnectButton = rawData->connectButton;

        recentActiveDisconnectButton->Hide();
        networkControlNavigateSizer->Replace(recentActiveDisconnectButton.get(), rawData->disconnectButton.get());
        rawData->disconnectButton->Show();
        recentActiveDisconnectButton = rawData->disconnectButton;

        networkControlNavigateSizer->Layout();
    }

    {
        recentActiveIpCopyAndRefreshButton->Hide();
        networkControlIpSizer->Replace(recentActiveIpCopyAndRefreshButton.get(), rawData->ipCopyAndRefreshButton.get());
        rawData->ipCopyAndRefreshButton->Show();
        recentActiveIpCopyAndRefreshButton = rawData->ipCopyAndRefreshButton;

        recentActiveIpTextCtrl->Hide();
        networkControlIpSizer->Replace(recentActiveIpTextCtrl.get(), rawData->ipTextCtrl.get());
        rawData->ipTextCtrl->Show();
        recentActiveIpTextCtrl = rawData->ipTextCtrl;

        networkControlIpSizer->Layout();
    }

    {
        for (size_t i = 0; i < currentTap_ComboBox_RawData.size(); i++)
        {
            auto& adapter = currentTap_ComboBox_RawData[i];

            if (rawData->tap != nullptr) {
                if (adapter.friendlyName == rawData->tap->friendlyName) {
                    currentTap_ComboBox->SetSelection(i);
                    return;
                }
            }

            if (adapter.Available() && adapter.friendlyName == rawData->network.recentUsedTapName) {
                currentTap_ComboBox->SetSelection(i);
                return;
            }
        }
        for (size_t i = 0; i < currentTap_ComboBox_RawData.size(); i++) {
            auto& adapter = currentTap_ComboBox_RawData[i];

            if (adapter.Available()) {
                currentTap_ComboBox->SetSelection(i);
                return;
            }
        }
        currentTap_ComboBox->SetSelection(wxNOT_FOUND);
    }
}

wxString MainFrame::GetCurrentTapDisplayText(WindowsAPI_SRV::GetAdaptersAddressesResult tap)
{
    auto displayText = tap.friendlyName + " | " + (tap.Available() ? _("Available") : _("Connected"));
    return displayText;
}

void MainFrame::UpdateCurrentTapItemDisplayText(WindowsAPI_SRV::GetAdaptersAddressesResult tap, int insertAt)
{
    currentTap_ComboBox->Delete(insertAt);
    currentTap_ComboBox->Insert(GetCurrentTapDisplayText(tap), insertAt);
    currentTap_ComboBox->SetSelection(insertAt);
}

void MainFrame::OnConnectButtonClick_Internal()
{
    namespace ss = Settings_SRV;
    namespace sdn = SettingDefaultValue_Networks;

    auto tapSelection = currentTap_ComboBox->GetSelection();
    if (tapSelection == wxNOT_FOUND) {
        wxMessageDialog(this, _("You need a virtual network adapter to connect network\nOpen Tools - Manage virtual network adapter to install one")).ShowModal();
        return;
    }

    auto networkSelection = currentNetwork_ComboBox->GetSelection();
    auto& networkRawData = currentNetwork_ComboBox_RawData[networkSelection];
    OnNetworkConnected(networkRawData.get());

    auto& tapRawData = currentTap_ComboBox_RawData[tapSelection];
    if (tapRawData.Available()) {
        tapRawData.Connect();
        UpdateCurrentTapItemDisplayText(tapRawData, tapSelection);

        auto tapSettingsKey = SettingKeys_Networks::network_tap(networkRawData->network.networkName);
        ss::networksConfig->Write(tapSettingsKey, wxString(tapRawData.friendlyName));

        auto recentUsedNetworkSettingsKey = SettingKeys_Networks::default_recentUsedNetwork;
        ss::networksConfig->Write(recentUsedNetworkSettingsKey, wxString(networkRawData->network.networkName));

        auto verboseSettingsKey = SettingKeys_Networks::network_verbose(networkRawData->network.networkName);
        bool verboseExists = ss::networksConfig->HasEntry(verboseSettingsKey);
        if (verboseExists == false) {
            ss::networksConfig->Write(verboseSettingsKey, sdn::verbose);
        }
        auto gameModeSettingsKey = SettingKeys_Networks::network_gameMode(networkRawData->network.networkName);
        auto gameModeExists = ss::networksConfig->HasEntry(gameModeSettingsKey);
        if (gameModeExists == false) {
            ss::networksConfig->Write(gameModeSettingsKey, sdn::gameMode);
        }
        auto autoStartSettingsKey = SettingKeys_Networks::network_autoStart(networkRawData->network.networkName);
        auto autoStartExists = ss::networksConfig->HasEntry(autoStartSettingsKey);
        if (autoStartExists == false) {
            ss::networksConfig->Write(autoStartSettingsKey, sdn::autoStart);
        }
        auto portSettingsKey = SettingKeys_Networks::network_listenPort(networkRawData->network.networkName);
        auto portExists = ss::networksConfig->HasEntry(portSettingsKey);
        if (portExists == false) {
            ss::networksConfig->Write(portSettingsKey, sdn::listenPort);
        }
        auto setMetricSettingsKey = SettingKeys_Networks::network_setMetric(networkRawData->network.networkName);
        auto setMetricExists = ss::networksConfig->HasEntry(setMetricSettingsKey);
        if (setMetricExists == false) {
            ss::networksConfig->Write(setMetricSettingsKey, sdn::setMetric);
        }

        ss::networksConfig->Flush();

        networkRawData->tap = &tapRawData;
        networkRawData->tapSelection = tapSelection;
        std::thread t1(&MainFrame::API_SRV_ConnectToNetwork, this, networkRawData.get());
        t1.detach();
    }
    else {
        wxMessageDialog(this, _("Selected virtual network adapter already connected to another network")).ShowModal();
        OnNetworkDisconnected(networkRawData.get());
    }
}

void MainFrame::OnConnectButtonClick(wxCommandEvent& evt)
{
    OnConnectButtonClick_Internal();
}

void MainFrame::OnDisconnectButtonClick_Internal()
{
    auto networkSelection = currentNetwork_ComboBox->GetSelection();
    auto& networkRawData = currentNetwork_ComboBox_RawData[networkSelection];

    networkRawData->disconnectButton->Enable(false);
    auto disconnectResult = API_SRV_DisconnectNetwork(networkRawData.get());
    if (disconnectResult.success == false) {
        wxMessageDialog(this, _("Failed to disconnect, tinc.exe may not exist")).ShowModal();
        networkRawData->disconnectButton->Enable(true);
        return;
    }
    networkRawData->JoinAndResetIpReportThread();
}

void MainFrame::OnDisconnectButtonClick(wxCommandEvent& evt)
{
    OnDisconnectButtonClick_Internal();
}

void MainFrame::OnIpCopyAndRefreshButtonClick(wxCommandEvent& evt)
{
    auto networkSelection = currentNetwork_ComboBox->GetSelection();
    auto& networkRawData = currentNetwork_ComboBox_RawData[networkSelection];

    networkRawData->ipTextCtrl->SelectAll();
    networkRawData->ipTextCtrl->Copy();
    networkRawData->ipTextCtrl->SelectNone();

    networkRawData->JoinAndResetIpReportThread();
    networkRawData->ipReportThread = std::shared_ptr<std::thread>(new std::thread(&PerNetworkData::IpReportThread, networkRawData));
}

void MainFrame::OnNetworkConnected(PerNetworkData* perNetworkData)
{
    namespace ss = Settings_SRV;
    namespace sdn = SettingDefaultValue_Networks;

    perNetworkData->connectButton->Enable(false);
    perNetworkData->connected = true;

    auto enableCyberattackDetectSettingsKey = SettingKeys_Networks::network_enableCyberattackDetect(perNetworkData->network.networkName);
    auto enableCyberattackDetect = ss::networksConfig->ReadBool(enableCyberattackDetectSettingsKey, sdn::enableCyberattackDetect);
    perNetworkData->enableCyberattackDetect = enableCyberattackDetect;

    perNetworkData->JoinAndResetIpReportThread();
    perNetworkData->ipReportThread = std::shared_ptr<std::thread>(new std::thread(&PerNetworkData::IpReportThread, perNetworkData));
}

void MainFrame::OnNetworkDisconnected(PerNetworkData* perNetworkData)
{
    perNetworkData->JoinAndResetIpReportThread();

    perNetworkData->connectButton->Enable(true);
    perNetworkData->connected = false;
}

bool MainFrame::AllowCloseFrame()
{
    for (const auto& rawDataPair : currentNetwork_ComboBox_RawData) {
        if (rawDataPair.second->connected) {
            return false;
        }
    }
    return true;
}

void MainFrame::OnClose(wxCloseEvent& event)
{
    if (AllowCloseFrame() == false) {
        auto selectionSnapshot = currentNetwork_ComboBox->GetSelection();
        std::vector<int> connectedNetworkRawDataIndex;
        for (auto& rawDataPair : currentNetwork_ComboBox_RawData) {
            if (rawDataPair.second->connected) {
                connectedNetworkRawDataIndex.push_back(rawDataPair.first);
            }
        }

        for (auto& networkRawDataIndex : connectedNetworkRawDataIndex) {
            currentNetwork_ComboBox->SetSelection(networkRawDataIndex);
            OnDisconnectButtonClick_Internal();
        }

        currentNetwork_ComboBox->SetSelection(selectionSnapshot);
    }

    event.Skip();
}

void PerNetworkData::IpReportThread()
{
    // First 20 seconds
    //     Every 1 second, check threat and report IP to TextCtrl 
    // After 20 seconds
    //     Every 5 seconds, only check threat, DNS

    const std::chrono::milliseconds fastInterval(1 * 1000);
    const std::chrono::milliseconds slowInterval(5 * 1000);
    const int fastPhasePasses = 20;
    int fastPhaseElapsed = 0;
    std::chrono::milliseconds interval = fastInterval;

    while (connected) {
        if (requestIpReportThreadStop) {
            return;
        }

        (void)Lock_SRV::Semaphore::WaitFor(ipReportMutex, ipReportCv, ipReportUnlocked, interval);

        if (requestIpReportThreadStop) {
            return;
        }
        if (connected == false) {
            return;
        }
        if (tincProcess == nullptr) {
            continue;
        }
        if (enableCyberattackDetect) {
            tap->HasThreat();
            if (tap->hasThreat) {
                tincProcess->terminate();
            }
        }

        bool fastPhase = fastPhaseElapsed < fastPhasePasses;
        if (fastPhase == false) {
            continue;
        }

        std::vector<std::string> result;
        WindowsAPI_SRV::GetAdaptersInfo(tap->windows_LUID, &result);

        // result.size() == 1: "192.168.1.1"
        // result.size() == 3: "192.168.1.1, 192.168.1.2, 192.168.1.3"
        auto resultSize = result.size();
        std::stringstream wss;
        if (resultSize > 0) {
            wss << result[0];
            if (resultSize > 1) {
                const std::string delimiter = ", ";
                for (size_t i = 1; i < result.size(); i++)
                {
                    wss << delimiter << result[i];
                }
            }
        }
        auto assignedIPs = wss.str();

        parentFrame->CallAfter([this, assignedIPs] {
            auto ipTextCtrlW = std::weak_ptr<wxTextCtrl>(ipTextCtrl);
            if (auto ipTextCtrlL = ipTextCtrlW.lock()) {
                ipTextCtrlL->SetValue(assignedIPs);
                ipTextCtrlL->SetInsertionPointEnd();
            }
            });

        fastPhaseElapsed++;
        if (fastPhaseElapsed >= fastPhasePasses) {
            interval = slowInterval;
        }
    }
}

void PerNetworkData::JoinAndResetIpReportThread()
{
    auto ipReportThreadW = std::weak_ptr<std::thread>(ipReportThread);
    if (auto ipReportThreadL = ipReportThreadW.lock()) {
        requestIpReportThreadStop = true;
        // Wakes the thread out of WaitFor immediately instead of letting the
        // current interval run out. Without this a Disconnect during the slow
        // phase would block the UI thread for up to five seconds.
        Lock_SRV::Semaphore::NotifyOne(ipReportMutex, ipReportCv, ipReportUnlocked);
        if (ipReportThreadL && ipReportThreadL->joinable()) {
            ipReportThreadL->join();
        }
        requestIpReportThreadStop = false;
        ipReportThread.reset();
    }
}

wxFrame* PerNetworkData::parentFrame;
