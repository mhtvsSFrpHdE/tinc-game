#include <functional>
#include <sstream>
#include "EditNetworkFrame.h"
#include "resource/String_SRV.h"
#include "resource/Layout_SRV.h"
#include "../../Service/Settings_SRV.h"
#include "../Help/HelpFrame.h"

EditNetworkFrame::EditNetworkFrame(wxFrame* parentFrame, Networks_SRV::GetNetworksResult* network) : wxFrame(parentFrame, wxID_ANY, _("Edit:") + String_SRV::space + network->networkName)
{
    _parentFrame = parentFrame;
    _network = network;

    Init_CreateControls();
    Init_Layout();
}

void EditNetworkFrame::Init_CreateControls()
{
    namespace ss = Settings_SRV;
    namespace sdn = SettingDefaultValue_Networks;

    rootPanel = new wxPanel(this);
    helpButton = new wxButton(rootPanel, wxID_ANY, _("Help"));
    helpButton->Bind(wxEVT_BUTTON, &EditNetworkFrame::OnHelpButtonClick, this);
    gameModeCheckBox = new wxCheckBox(rootPanel, wxID_ANY, _("Game mode"));
    gameModeCheckBox->Bind(wxEVT_CHECKBOX, &EditNetworkFrame::OnGameModeCheckBoxClick, this);
    {
        auto gameModeSettingsKey = SettingKeys_Networks::network_gameMode(_network->networkName);
        auto gameMode = ss::networksConfig->ReadBool(gameModeSettingsKey, sdn::gameMode);
        gameModeCheckBox->SetValue(gameMode);
    }
    autoConnectOnStartCheckBox = new wxCheckBox(rootPanel, wxID_ANY, _("Auto connect on start"));
    {
        auto autoStartSettingsKey = SettingKeys_Networks::network_autoStart(_network->networkName);
        auto autoStart = ss::networksConfig->ReadBool(autoStartSettingsKey, sdn::autoStart);
        autoConnectOnStartCheckBox->SetValue(autoStart);
    }
    showDetailedLiveLogCheckBox = new wxCheckBox(rootPanel, wxID_ANY, _("Show detailed live log"));
    {
        auto verboseSettingsKey = SettingKeys_Networks::network_verbose(_network->networkName);
        auto verbose = ss::networksConfig->ReadBool(verboseSettingsKey, sdn::verbose);
        showDetailedLiveLogCheckBox->SetValue(verbose);
    }
    setMetricCheckBox = new wxCheckBox(rootPanel, wxID_ANY, _("Set metric before connect"));
    {
        auto setMetricSettingsKey = SettingKeys_Networks::network_setMetric(_network->networkName);
        auto setMetric = ss::networksConfig->ReadBool(setMetricSettingsKey, sdn::setMetric);
        setMetricCheckBox->SetValue(setMetric);
    }
    enableCyberattackDetectCheckBox = new wxCheckBox(rootPanel, wxID_ANY, _("Enable cyberattack detect"));
    enableCyberattackDetectCheckBox->Bind(wxEVT_CHECKBOX, &EditNetworkFrame::OnEnableCyberattackCheckBoxClick, this);
    {
        auto enableCyberattackDetectSettingsKey = SettingKeys_Networks::network_enableCyberattackDetect(_network->networkName);
        auto enableCyberattackDetect = ss::networksConfig->ReadBool(enableCyberattackDetectSettingsKey, sdn::enableCyberattackDetect);
        enableCyberattackDetectCheckBox->SetValue(enableCyberattackDetect);
    }
    listenPortNumberStaticText = new wxStaticText(rootPanel, wxID_ANY, _("Listen port (0-65535):"));
    listenPortNumberComboBox = new wxComboBox(rootPanel, wxID_ANY);
    {
        const auto defaultPort = wxString(std::to_wstring(sdn::listenPort));
        listenPortNumberComboBox->Append(defaultPort);

        auto listenPortSettingsKey = SettingKeys_Networks::network_listenPort(_network->networkName);
        auto port = ss::networksConfig->Read(listenPortSettingsKey);
        listenPortNumberComboBox->SetValue(port);
        if (port.empty()) {
            listenPortNumberComboBox->SetValue(defaultPort);
        }
    }
    announceExternalAddressCheckBox = new wxCheckBox(rootPanel, wxID_ANY, _("Announce external address"));
    announceExternalAddressCheckBox->Bind(wxEVT_CHECKBOX, &EditNetworkFrame::OnAnnounceExternalAddressCheckBoxClick, this);
    {
        auto announceExternalAddressSettingsKey = SettingKeys_Networks::network_announceExternalAddress(_network->networkName);
        auto announceExternalAddress = ss::networksConfig->ReadBool(announceExternalAddressSettingsKey, sdn::announceExternalAddress);
        announceExternalAddressCheckBox->SetValue(announceExternalAddress);
    }
    externalAddressStaticText = new wxStaticText(rootPanel, wxID_ANY, _("Address:"));
    externalAddressTextCtrl = new wxTextCtrl(rootPanel, wxID_ANY);
    {
        auto externalAddressSettingsKey = SettingKeys_Networks::network_externalAddress(_network->networkName);
        auto externalAddress = ss::networksConfig->Read(externalAddressSettingsKey);
        externalAddressTextCtrl->SetValue(externalAddress);
    }
    externalPortStaticText = new wxStaticText(rootPanel, wxID_ANY, _("Port (1-65535):"));
    externalPortTextCtrl = new wxTextCtrl(rootPanel, wxID_ANY);
    {
        auto externalPortSettingsKey = SettingKeys_Networks::network_externalPort(_network->networkName);
        auto externalPort = ss::networksConfig->Read(externalPortSettingsKey);
        externalPortTextCtrl->SetValue(externalPort);
    }
    confirmButton = new wxButton(rootPanel, wxID_ANY, _("Confirm"));
    confirmButton->Bind(wxEVT_BUTTON, &EditNetworkFrame::OnConfirmButtonClick, this);
    cancelButton = new wxButton(rootPanel, wxID_ANY, _("Cancel"));
    cancelButton->Bind(wxEVT_BUTTON, &EditNetworkFrame::OnCancelButtonClick, this);

    Bind(wxEVT_CLOSE_WINDOW, &EditNetworkFrame::OnClose, this);
}

void EditNetworkFrame::Init_Layout()
{
    namespace ls = Layout_SRV;

    SetMinClientSize(wxSize(290, 360));

    wxBoxSizer* rootSizer = new wxBoxSizer(wxVERTICAL);
    rootPanel->SetSizer(rootSizer);
    ls::AddFixedSpacer(wxTOP, ls::SpaceToFrameBorder, rootSizer);

    wxBoxSizer* helpSizer = new wxBoxSizer(wxHORIZONTAL);
    rootSizer->Add(helpSizer);
    helpSizer->Add(gameModeCheckBox, 1, wxLEFT | wxALIGN_BOTTOM, ls::SpaceToFrameBorder);
    helpSizer->AddStretchSpacer(ls::TakeAllSpace);
    helpSizer->Add(helpButton, 1, wxRIGHT, ls::SpaceToFrameBorder);
    ls::AddFixedSpacer(wxTOP, ls::SpaceBetweenControl, rootSizer);

    rootSizer->Add(autoConnectOnStartCheckBox, 0, wxLEFT, ls::SpaceToFrameBorder);
    ls::AddFixedSpacer(wxTOP, ls::SpaceBetweenControl, rootSizer);
    rootSizer->Add(showDetailedLiveLogCheckBox, 0, wxLEFT, ls::SpaceToFrameBorder);
    ls::AddFixedSpacer(wxTOP, ls::SpaceBetweenControl, rootSizer);
    rootSizer->Add(setMetricCheckBox, 0, wxLEFT, ls::SpaceToFrameBorder);
    ls::AddFixedSpacer(wxTOP, ls::SpaceBetweenControl, rootSizer);
    rootSizer->Add(enableCyberattackDetectCheckBox, 0, wxLEFT, ls::SpaceToFrameBorder);
    ls::AddFixedSpacer(wxTOP, ls::SpaceBetweenControl, rootSizer);

    wxBoxSizer* listenPortSizer = new wxBoxSizer(wxHORIZONTAL);
    rootSizer->Add(listenPortSizer);
    ls::AddFixedSpacer(wxLEFT, ls::SpaceToFrameBorder, listenPortSizer);
    listenPortSizer->Add(listenPortNumberStaticText, 1, wxRIGHT, ls::SpaceBetweenControl);
    listenPortNumberComboBox->SetMinSize(wxSize(100, -1));
    listenPortSizer->Add(listenPortNumberComboBox, 1, wxRIGHT, ls::SpaceToFrameBorder);
    listenPortSizer->AddStretchSpacer(ls::TakeAllSpace);
    ls::AddFixedSpacer(wxTOP, ls::SpaceBetweenControl, rootSizer);

    rootSizer->Add(announceExternalAddressCheckBox, 0, wxLEFT, ls::SpaceToFrameBorder);
    ls::AddFixedSpacer(wxTOP, ls::SpaceBetweenControl, rootSizer);

    wxBoxSizer* externalAddressSizer = new wxBoxSizer(wxHORIZONTAL);
    rootSizer->Add(externalAddressSizer);
    ls::AddFixedSpacer(wxLEFT, ls::SpaceToFrameBorder * 2, externalAddressSizer);
    externalAddressSizer->Add(externalAddressStaticText, 1, wxRIGHT, ls::SpaceBetweenControl);
    externalAddressSizer->Add(externalAddressTextCtrl, ls::TakeAllSpace, wxRIGHT, ls::SpaceToFrameBorder);
    ls::AddFixedSpacer(wxTOP, ls::SpaceBetweenControl, rootSizer);

    wxBoxSizer* externalPortSizer = new wxBoxSizer(wxHORIZONTAL);
    rootSizer->Add(externalPortSizer);
    ls::AddFixedSpacer(wxLEFT, ls::SpaceToFrameBorder * 2, externalPortSizer);
    externalPortSizer->Add(externalPortStaticText, 1, wxRIGHT, ls::SpaceBetweenControl);
    externalPortTextCtrl->SetMinSize(wxSize(80, -1));
    externalPortSizer->Add(externalPortTextCtrl, 1, wxRIGHT, ls::SpaceBetweenControl);
    externalPortSizer->AddStretchSpacer(ls::TakeAllSpace);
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

void EditNetworkFrame::OnClose(wxCloseEvent& event)
{
    _parentFrame->Raise();

    event.Skip();
}

void EditNetworkFrame::OnHelpButtonClick(wxCommandEvent& event)
{
    namespace ss = String_SRV;

    std::wostringstream helpTextStream;
    helpTextStream
        << _("Game mode")
        << ss::newLine
        << _("Allow you to utilize potential high quality internet lane for reducing latency and packet lose rate, carefully read hints when click on it, and try your best to NOT to use this feature, unless your game is really latency sensitive or your ISP is totally crap")
        << ss::newLine << ss::newLine
        << _("Auto connect on start")
        << ss::newLine
        << _("Manually connect your network once before enable auto connect to let tinc-game know relationship between network and virtual network adapter, otherwise each network will try to use first available virtual network adapter")
        << ss::newLine << ss::newLine
        << _("Show detailed live log")
        << ss::newLine
        << _("Append \"--debug=3\" to tincd start argument, print more network activity information like users you are connecting to, and their public IP address. Detect server reject your identity also need this to be enabled")
        << ss::newLine << ss::newLine
        << _("Set metric before connect")
        << ss::newLine
        << _("Some router push private network route table like 10.x.x.x to device connected to it for unknown reason, cause tinc virtual network inaccessible. Set metric=1 before connect can workaround this. If you don't like set each time on connect, go to \"Manage virtual network adapter\" and there is a button let you persistent set metric, so you can turn off option here and connect to network even faster")
        << ss::newLine << ss::newLine
        << _("Enable cyberattack detect")
        << ss::newLine
        << _("Tinc Game need DHCP to automatically allocate virtual LAN IP address for you to use, and DHCP require Tinc to run in layer 2 network mode. However, DHCP is like plaintext HTTP, anyone in network can allocate fake DHCP for you, so you have a chance to got dangerous gateway and DNS server, this hijack what network request originally shoudln't passthrough Tinc network, and finally visible to hackers. Tinc Game official server never allocate you gateway or DNS server, only IP address. So once a virtual network adapter has gateway or DNS configured, Tinc Game client treat it as being attacked, then disconnect you from network. If you ensure you're connect to a private safe network and have to use custom gateway or DNS, you can turn this security check off. Tinc Game only provide very limited layer 2 security, what you send through Tinc network was still visible to hackers, but they should mostly game character axias data and no valuable to hackers. Don't use public Tinc Game network as your personal NAS or remote control solution. Don't trust anyone.")
        << ss::newLine << ss::newLine
        << _("Listen port")
        << ss::newLine
        << _("If you don't have open port and just a regular player, set to 0 to use random port to increase UDP hole punching success rate. If you have dedicated public IPv4 address and open port, you can set your port forwarding information here, let other people connect to you in direct path to minimize lantancy, this WILL ALSO allow other people do UDP hole punching between each other by using your network to swap information, or even forward traffic through your network when UDP hole punching failed. tinc didn't provide an option to turn off \"help other people\", so you can't have open port but refuse to serve others at same time, consider to limit your upload speed to prevent your upload traffic goes wild by using tools like NetLimiter on Windows, nftables on Linux")
        << ss::newLine
        << _("When Game Mode is enabled, port must set to 0 to make it actually work, prevent other people from connect you via direct path")
        << ss::newLine << ss::newLine
        << _("Announce external address")
        << ss::newLine
        << _("If your external address and port mismatch with listen port, most commonly because of using fatedier/frp (fast reverse proxy), you can add your external address and port allow other Tinc client reach you via direct path using address provided by frp service provider");

    std::function<void()> redirectCallback = std::bind(&EditNetworkFrame::OnHelpFrameCloseCallback, this);
    HelpFrame* helpFrame = new HelpFrame(this, _("About network settings"), redirectCallback);
    helpFrame->SetHelpText(helpTextStream.str());
    helpFrame->Center();
    helpFrame->Show();

    helpButton->Enable(false);
}

void EditNetworkFrame::OnHelpFrameCloseCallback()
{
    helpButton->Enable(true);
}

void EditNetworkFrame::OnGameModeCheckBoxClick(wxCommandEvent& event)
{
    namespace ss = String_SRV;

    auto value = gameModeCheckBox->GetValue();
    if (value) {
        auto hint = _("You swear to use Game Mode only for playing games")
            + ss::newLine
            + ss::newLine + _("Enable game mode may brings lower network lantency and less packet lose")
            + ss::newLine + _("But high quality internet lane costs more and budget is limited")
            + ss::newLine + _("Especally when you run too much traffic on free service may get your account banned")
            + ss::newLine
            + ss::newLine + _("Games regularly cost less than 100 MB per hour")
            + ss::newLine + _("As long as you are truly run games, data usage won't go wild, no one will be hurted")
            + ss::newLine + _("Certain game like Garry's Mod are exception, they can cost hundureds GB instead")
            + ss::newLine + _("In this case, please disable Game Mode");
        auto askResult = wxMessageBox(hint, _("WARNING"), wxYES_NO | wxICON_ERROR, this);
        if (askResult == wxNO)
        {
            gameModeCheckBox->SetValue(false);
            return;
        }
        listenPortNumberComboBox->SetValue(wxT("0"));
    }
}

void EditNetworkFrame::OnEnableCyberattackCheckBoxClick(wxCommandEvent& event)
{
    namespace ss = String_SRV;

    auto value = enableCyberattackDetectCheckBox->GetValue();
    if (value == false) {
        auto hint = _("Layer 2 network is insecure")
            + ss::newLine
            + ss::newLine + _("Hackers CAN steal your money and bank password and has proved")
            + ss::newLine + _("Only turn this off if you must have custom gateway or DNS")
            + ss::newLine + _("And you know what you're doing")
            + ss::newLine
            + ss::newLine + _("Never turn this off when connecting to a public Tinc network")
            + ss::newLine + _("Still insist disable cyberattack detect?");
        auto askResult = wxMessageBox(hint, _("WARNING"), wxYES_NO | wxICON_ERROR, this);
        if (askResult == wxNO)
        {
            enableCyberattackDetectCheckBox->SetValue(true);
            return;
        }
    }
}

void EditNetworkFrame::OnAnnounceExternalAddressCheckBoxClick(wxCommandEvent& event)
{
    namespace ss = String_SRV;

    auto value = announceExternalAddressCheckBox->GetValue();
    if (value) {
        auto hint = _("Make sure input valid IPv4 / IPv6 address or domain")
            + ss::newLine
            + ss::newLine + _("Tinc Game won't check address valid or not for you")
            + ss::newLine + _("Wrong value can lead to connection fail");
        wxMessageDialog(this, hint).ShowModal();
    }
}

void EditNetworkFrame::OnConfirmButtonClick(wxCommandEvent& event)
{
    namespace ss = Settings_SRV;
    namespace sr = String_SRV;

    auto portSettingsKey = SettingKeys_Networks::network_listenPort(_network->networkName);
    auto listenPort = listenPortNumberComboBox->GetValue();
    auto gameMode = gameModeCheckBox->GetValue();
    auto announceExternalAddress = announceExternalAddressCheckBox->GetValue();
    if (gameMode) {
        long listenPortLong;
        auto validPort = listenPort.ToLong(&listenPortLong);
        if (validPort) {
            validPort = listenPortLong >= 0 && listenPortLong <= 65535;
        }
        if (validPort == false) {
            auto invalidPortHint = _("Invalid listen port number");
            wxMessageDialog(this, invalidPortHint).ShowModal();
            return;
        }
        if (listenPortLong != 0)
        {
            wxMessageDialog(this, _("Game Mode has enabled")
                + sr::newLine + _("Listen port must set to 0")).ShowModal();
            return;
        }
        if (announceExternalAddress) {
            wxMessageDialog(this, _("Game Mode has enabled")
                + sr::newLine + _("Announce external address must set to off")).ShowModal();
            return;
        }
    }
    auto externalAddress = externalAddressTextCtrl->GetValue();
    auto externalPort = externalPortTextCtrl->GetValue();
    if (announceExternalAddress) {
        if (externalAddress.IsEmpty()) {
            auto invalidExternalAddressHint = _("Announce external address has enabled")
                + sr::newLine + _("External address not filled");
            wxMessageDialog(this, invalidExternalAddressHint).ShowModal();
            return;
        }

        long externalPortLong;
        auto validPort = externalPort.ToLong(&externalPortLong);
        if (validPort) {
            validPort = externalPortLong >= 1 && externalPortLong <= 65535;
        }
        if (validPort == false) {
            auto invalidExternalPortHint = _("Announce external address has enabled")
                + sr::newLine + _("Invalid external port number");
            wxMessageDialog(this, invalidExternalPortHint).ShowModal();
            return;
        }
    }

    ss::networksConfig->Write(portSettingsKey, listenPort);

    auto verboseSettingsKey = SettingKeys_Networks::network_verbose(_network->networkName);
    auto verbose = showDetailedLiveLogCheckBox->GetValue();
    ss::networksConfig->Write(verboseSettingsKey, verbose);

    auto setMetricSettingsKey = SettingKeys_Networks::network_setMetric(_network->networkName);
    auto setMetric = setMetricCheckBox->GetValue();
    ss::networksConfig->Write(setMetricSettingsKey, setMetric);

    auto enableCyberattackDetectSettingsKey = SettingKeys_Networks::network_enableCyberattackDetect(_network->networkName);
    auto enableCyberattackDetect = enableCyberattackDetectCheckBox->GetValue();
    ss::networksConfig->Write(enableCyberattackDetectSettingsKey, enableCyberattackDetect);

    auto gameModeSettingsKey = SettingKeys_Networks::network_gameMode(_network->networkName);
    ss::networksConfig->Write(gameModeSettingsKey, gameMode);

    auto autoStartSettingsKey = SettingKeys_Networks::network_autoStart(_network->networkName);
    auto autoStart = autoConnectOnStartCheckBox->GetValue();
    ss::networksConfig->Write(autoStartSettingsKey, autoStart);

    auto announceExternalAddressSettingsKey = SettingKeys_Networks::network_announceExternalAddress(_network->networkName);
    ss::networksConfig->Write(announceExternalAddressSettingsKey, announceExternalAddress);

    auto externalAddressSettingsKey = SettingKeys_Networks::network_externalAddress(_network->networkName);
    ss::networksConfig->Write(externalAddressSettingsKey, externalAddress);

    auto externalPortSettingsKey = SettingKeys_Networks::network_externalPort(_network->networkName);
    ss::networksConfig->Write(externalPortSettingsKey, externalPort);

    ss::networksConfig->Flush();
    Close();
}

void EditNetworkFrame::OnCancelButtonClick(wxCommandEvent& event)
{
    Close();
}
