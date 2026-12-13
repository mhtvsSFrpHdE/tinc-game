#include <memory>
#include <sstream>
#include <boost/process.hpp>
#include <boost/process/windows.hpp>
#include <boost/circular_buffer.hpp>
#include "MainFrame.h"
#include "resource/String_SRV.h"
#include "resource/Resource_SRV_TincBin.h"
#include "resource/Resource_SRV_Bat.h"
#include "resource/Lock_SRV.h"
#include "../../Service/Settings_SRV.h"

void MainFrame::API_SRV_ConnectToNetwork(PerNetworkData* perNetworkData)
{
    auto result = ReturnValue<ConnectToNetworkResult>();

    namespace bp = boost::process;
    namespace sr = String_SRV;
    namespace rst = Resource_SRV::TincBin;
    namespace rsb = Resource_SRV::Bat;
    namespace ss = Settings_SRV;

    auto setMetricSettingsKey = SettingKeys_Networks::network_setMetric(perNetworkData->network.networkName);
    auto setMetric = ss::networksConfig->ReadBool(setMetricSettingsKey, true);
    if (setMetric) {
        // netsh interface ipv4 set interface "interface_name" metric=value
        bp::system(bp::shell(), bp::args({ rsb::cmdRumCommand, rsb::netsh, L"interface", rsb::netshArgV4, L"set", L"interface", perNetworkData->tap->friendlyName, L"metric=1" }), bp::windows::hide);
        bp::system(bp::shell(), bp::args({ rsb::cmdRumCommand, rsb::netsh, L"interface", rsb::netshArgV6, L"set", L"interface", perNetworkData->tap->friendlyName, L"metric=1" }), bp::windows::hide);
    }

    auto pid = rst::GetTincdPid(perNetworkData->network.GetFullPath());
    if (pid.Exists()) {
        auto disconnectResult = API_SRV_DisconnectNetwork(perNetworkData);
        if (disconnectResult.success == false) {
            result.returnBody.messageEnum = ConnectToNetworkResult::Enum::TincNotExist;
            CallAfter(&MainFrame::API_UI_EndConnectToNetwork, result, perNetworkData);
            return;
        }
    }

    auto verboseSettingsKey = SettingKeys_Networks::network_verbose(perNetworkData->network.networkName);
    auto verbose = ss::networksConfig->ReadBool(verboseSettingsKey, true);

    auto listenPortSettingsKey = SettingKeys_Networks::network_listenPort(perNetworkData->network.networkName);
    auto listenPort = ss::networksConfig->Read(listenPortSettingsKey);

    wxString tincBinPath;
    auto networkGameModeSettingsKey = SettingKeys_Networks::network_gameMode(perNetworkData->network.networkName);
    auto gameMode = ss::networksConfig->ReadBool(networkGameModeSettingsKey, false);
    if (gameMode) {
        auto programGameModeSettingsKey = SettingKeys_Program::settings_gameMode;
        auto gameModeValue = ss::programConfig->Read(programGameModeSettingsKey);
        auto tincGameModeBin = rst::GetTincdGameModeBin(gameModeValue);
        tincBinPath = tincGameModeBin.GetFullPath();

        bool gameModeFileExists = wxFileExists(tincBinPath);
        if (gameModeFileExists == false) {
            auto srcTincdPath = rst::GetTincdBinAsWxStr();
            auto dstTincdPath = tincGameModeBin.GetFullPath();
            // New version installer will run "updater.exe -p" on exist version before unpack files
            // So copied dstTincdPath will naturally disappears
            // no need to worry about old version file
            wxCopyFile(srcTincdPath, dstTincdPath);
        }
    }
    else {
        tincBinPath = rst::GetTincdBinAsWxStr();
    }

    auto announceExternalAddressSettingsKey = SettingKeys_Networks::network_announceExternalAddress(perNetworkData->network.networkName);
    auto announceExternalAddress = ss::networksConfig->ReadBool(announceExternalAddressSettingsKey, false);
    auto externalAddressSettingsKey = SettingKeys_Networks::network_externalAddress(perNetworkData->network.networkName);
    auto externalAddress = ss::networksConfig->Read(externalAddressSettingsKey);
    auto externalPortSettingsKey = SettingKeys_Networks::network_externalPort(perNetworkData->network.networkName);
    auto externalPort = ss::networksConfig->Read(externalPortSettingsKey);

    std::wstringstream commandStringStream;
    commandStringStream << tincBinPath
        << sr::space << L"--config="
        << sr::doubleQuotes << perNetworkData->network.GetFullPath() << sr::doubleQuotes
        << sr::space << L"--option=interface="
        << sr::doubleQuotes << perNetworkData->tap->friendlyName << sr::doubleQuotes
        << sr::space << L"--option=port=" << listenPort;
    if (announceExternalAddress) {
        commandStringStream
            << sr::space << L"--option=address="
            << sr::doubleQuotes << externalAddress << sr::space << externalPort << sr::doubleQuotes;
    }
    commandStringStream
        << sr::space << L"--no-detach";
    if (verbose) {
        commandStringStream
            << sr::space << L"--debug=3";
    }

    auto command = commandStringStream.str();

    boost::circular_buffer<std::wstring> cb(10);
    try {
        bp::ipstream is;
        perNetworkData->tincProcess = std::shared_ptr<bp::child>(new bp::child(command, bp::std_err > is, bp::windows::hide));
        CallAfter(&MainFrame::API_UI_SetDisconnectStatus, true, perNetworkData);

        std::string line;
        bool runServerAuthorizedCheck = false;
        bool serverAuthorized = true;
        if (verbose) {
            serverAuthorized = false;
        }
        while (std::getline(is, line)) {
            auto wline = sr::wstringFromAnsi(line);
            cb.push_back(wline);
            CallAfter(&MainFrame::API_UI_ReportStatus, wline, perNetworkData->liveLog.get());

            // {3D6DCCE4-F183-4859-9B35-129361209E5F} (Ethernet 2) is not a usable Windows tap device: (31) A device attached to the system is not functioning.

            // Ready
            if (line == "Ready\r") {
                result.success = true;
            }
            // Connected to server (...)
            if (serverAuthorized == false && line.find("Connected to server (") != std::wstring::npos) {
                runServerAuthorizedCheck = true;
            }
            // Timeout from server ... during authentication
            if (runServerAuthorizedCheck && serverAuthorized == false && line.find("auth") != std::wstring::npos) {
                result.success = false;
                result.returnBody.messageEnum = ConnectToNetworkResult::Enum::RefusedByTincServer;
                result.returnBody.messageString = sr::wstringFromAnsi(line);
                perNetworkData->tincProcess->terminate();
                break;
            }
            // Connection with server (...) activated
            if (runServerAuthorizedCheck && serverAuthorized == false && line.find(" server (") != std::wstring::npos && line.find(") a") != std::wstring::npos) {
                serverAuthorized = true;
                runServerAuthorizedCheck = false;
            }
            // No Windows tap device found!
            if (line.find("No Windows tap") != std::wstring::npos) {
                result.returnBody.messageEnum = ConnectToNetworkResult::Enum::TapNotFound;
            }
        }
        perNetworkData->tincProcess->wait();
        perNetworkData->requestIpReportThreadStop = true;
        bool detectedCyberattack = perNetworkData->enableCyberattackDetect && perNetworkData->tap->hasThreat;
        if (detectedCyberattack) {
            result.success = false;
            result.returnBody.messageEnum = ConnectToNetworkResult::Enum::Cyberattack;
        }
    }
    catch (...) {
        result.returnBody.messageEnum = ConnectToNetworkResult::Enum::TincNotExist;
    }

    CallAfter(&MainFrame::API_UI_SetDisconnectStatus, false, perNetworkData);
    if (result.success == false) {
        if (result.returnBody.messageEnum == ConnectToNetworkResult::Enum::Other) {
            std::wstringstream messageStringStream;
            for (auto& line : cb) {
                messageStringStream << line;
            }
            result.returnBody.messageString = messageStringStream.str();
        }
    }
    CallAfter(&MainFrame::API_UI_EndConnectToNetwork, result, perNetworkData);
    return;
}

ReturnValue<std::wstring> MainFrame::API_SRV_DisconnectNetwork(PerNetworkData* perNetworkData)
{
    auto result = ReturnValue<std::wstring>();

    namespace ss = String_SRV;
    namespace bp = boost::process;
    namespace rst = Resource_SRV::TincBin;

    auto tincBinPath = rst::GetTincBinAsWxStr();
    std::wstringstream commandStringStream;
    commandStringStream << tincBinPath
        << ss::space << L"--config="
        << ss::doubleQuotes << perNetworkData->network.GetFullPath() << ss::doubleQuotes
        << ss::space << L"stop";
    auto command = commandStringStream.str();

    std::ostringstream lines;
    try {
        bp::ipstream is;
        std::string line;
        bp::child c(command, bp::std_err > is, bp::windows::hide);
        while (std::getline(is, line)) {
            lines << line;
        }
        c.wait();

        auto collectOutput = ss::wstringFromAnsi(lines.str());
        result.returnBody = collectOutput;
        CallAfter(&MainFrame::API_UI_ReportStatus, collectOutput, perNetworkData->liveLog.get());
    }
    catch (...) {
        return result;
    }

    result.success = true;
    return result;
}

void MainFrame::API_SRV_PostLayout()
{
    namespace ss = String_SRV;
    {
        int pendingAutoStartCount = autoStartNetworkRawDataIndex_pending.size();
        if (pendingAutoStartCount > 0) {
            for (int i = 0; i < pendingAutoStartCount; i++)
            {
                auto autoStartIndex = autoStartNetworkRawDataIndex_pending[i];
                auto& perNetworkData = currentNetwork_ComboBox_RawData[autoStartIndex];

                CallAfter([this, autoStartIndex] {
                    currentNetwork_ComboBox->SetSelection(autoStartIndex);
                    currentNetwork_ComboBox->SendSelectionChangedEvent(wxEVT_COMBOBOX);
                    });
                CallAfter([this] {
                    uiLock.BackToPreviousThread();
                    });
                uiLock.Wait();

                auto tapSelection = currentTap_ComboBox->GetSelection();
                if (tapSelection == wxNOT_FOUND) {
                    auto hint = _("Network ") + perNetworkData->network.networkName + _(" was set to auto connect on start")
                        + ss::newLine + _("but there is no available virtual network adapter");
                    wxMessageDialog(this, hint).ShowModal();
                    continue;
                }
                autoStartNetworkRawDataIndex_submitted.push_back(autoStartIndex);
                CallAfter(&MainFrame::OnConnectButtonClick_Internal);
            }
        }

        int submittedAutoStartCount = autoStartNetworkRawDataIndex_submitted.size();
        std::wostringstream submittedNetworkSstream;
        if (pendingAutoStartCount != submittedAutoStartCount) {
            for (int i = 0; i < submittedAutoStartCount; i++)
            {
                auto submittedAutoStartIndex = autoStartNetworkRawDataIndex_submitted[i];
                auto& perNetworkData = currentNetwork_ComboBox_RawData[submittedAutoStartIndex];
                submittedNetworkSstream << perNetworkData->network.networkName << ss::newLine;
            }
            auto submittedNetworks = submittedNetworkSstream.str();
            submittedNetworks = submittedNetworks.substr(0, submittedNetworks.length() - 1);
            auto hint = _("Not all auto connect network submitted") + ss::newLine + _("The following network successfully submitted to auto connect, you may want to disconnect them before edit settings") + ss::newLine + submittedNetworks;
            CallAfter([this, hint]() {
                wxMessageDialog(this, hint).ShowModal();
                });
        }

        autoStartNetworkRawDataIndex_pending.clear();
        autoStartNetworkRawDataIndex_submitted.clear();
    }

    {
        CallAfter([this]() {
            currentNetwork_ComboBox->SetSelection(recentUsedNetworkSelection);
            currentNetwork_ComboBox->SendSelectionChangedEvent(wxEVT_COMBOBOX);
            Enable(true);
            SetFocus();
            });
    }
}

void MainFrame::API_UI_EndConnectToNetwork(ReturnValue<ConnectToNetworkResult> result, PerNetworkData* perNetworkData)
{
    if (result.success == false) {
        std::wstringstream errorMessage;
        errorMessage << _("Failed to connect network:") << String_SRV::space << perNetworkData->network.networkName
            << std::endl << std::endl;

        if (result.returnBody.messageEnum == ConnectToNetworkResult::Enum::TapUnavailable) {
            errorMessage << _("Virtual network adapter ") << perNetworkData->tap->friendlyName << _(" Unavailable");
        }
        if (result.returnBody.messageEnum == ConnectToNetworkResult::Enum::RefusedByTincServer) {
            errorMessage << _("Connect request refused by Tinc Game server")
                << std::endl << _("Your network maybe unstable")
                << std::endl << _("Or if account has expired, try join network again")
                << std::endl << std::endl << result.returnBody.messageString;
        }
        if (result.returnBody.messageEnum == ConnectToNetworkResult::Enum::TincNotExist) {
            errorMessage << _("Installation corroupted, tinc.exe or tincd.exe may not exist");
        }
        if (result.returnBody.messageEnum == ConnectToNetworkResult::Enum::TapNotFound) {
            errorMessage << _("Selected virtual network adapter not exist, may be rename or uninstalled")
                << std::endl << _("Run Networks - Reload to update virtual network adapter list");
        }
        if (result.returnBody.messageEnum == ConnectToNetworkResult::Enum::Cyberattack) {
            errorMessage << _("Cyberattack is happening in this network")
                << std::endl << _("Somebody is trying to steal your money and bank password")
                << std::endl << _("Wait for a while and connect again to see if hacker is leaved")
                << std::endl << _("Or contact your network administrator");
        }
        if (result.returnBody.messageEnum == ConnectToNetworkResult::Enum::Other) {
            errorMessage << _("Unknown error:")
                << std::endl << result.returnBody.messageString;
        }

        if (result.returnBody.messageEnum == ConnectToNetworkResult::Enum::Cyberattack) {
            wxMessageDialog cyberattackDialog(this, errorMessage.str(), _("Cyberattack"), wxOK | wxICON_ERROR);
            cyberattackDialog.ShowModal();
        }
        else {
            wxMessageDialog(this, errorMessage.str()).ShowModal();
        }
    }

    perNetworkData->tap->Disconnect();
    UpdateCurrentTapItemDisplayText(*perNetworkData->tap, perNetworkData->tapSelection);
    OnNetworkDisconnected(perNetworkData);
}
