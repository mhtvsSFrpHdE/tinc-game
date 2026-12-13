#include <memory>
#include "resource/Resource_SRV_Program.h"
#include "resource/Resource_SRV_Networks.h"
#include "Settings_SRV.h"

wxString Settings_SRV::GetIniFilePath(GetIniFilePathBy by)
{
    auto iniFile = GetIniFilePathAsWxFile(by);
    return iniFile.GetFullPath();
}

wxFileName Settings_SRV::GetIniFilePathAsWxFile(GetIniFilePathBy by)
{
    namespace rsp = Resource_SRV::Program;

    auto iniFile = rsp::GetIniDir();

    if (by == GetIniFilePathBy::Program) {
        iniFile.SetName(rsp::programIni);
        return iniFile;
    }
    if (by == GetIniFilePathBy::Networks) {
        iniFile.SetName(rsp::networksIni);
        return iniFile;
    }

    return iniFile;
}

void Settings_SRV::WriteLanguage(Language_SRV::KnownLanguage language)
{
    programConfig->Write(SettingKeys_Program::settings_language, static_cast<int>(language));
}

wxLanguage Settings_SRV::GetUserChoiceLanguage()
{
    namespace sk = SettingKeys_Program;
    namespace ls = Language_SRV;

    wxLanguage language = wxLANGUAGE_ENGLISH_US;
    int value;
    programConfig->Read(sk::settings_language, &value);
    if (value == static_cast<int>(ls::KnownLanguage::Unknown)) {
        auto getSystemLanguage = wxLocale::GetSystemLanguage();
        language = static_cast<wxLanguage>(getSystemLanguage);
    }
    else {
        language = ls::wxLanguageMap[static_cast<ls::KnownLanguage>(value)];
    }
    return language;
}

bool Settings_SRV::CheckIniExists(GetIniFilePathBy by)
{
    auto iniFile = Settings_SRV::GetIniFilePathAsWxFile(by);
    auto exists = iniFile.Exists();
    return exists;
}

bool Settings_SRV::LoadConfigFile()
{
    {
        auto networksDir = Resource_SRV::Networks::GetNetworksDir();
        if (networksDir.DirExists() == false) {
            networksDir.Mkdir();
        }
    }

    {
        auto iniType = GetIniFilePathBy::Program;
        namespace sk = SettingKeys_Program;
        namespace ls = Language_SRV;

        bool checkIni = Settings_SRV::CheckIniExists(iniType);
        programConfig = std::shared_ptr<wxFileConfig>(new wxFileConfig(wxEmptyString, wxEmptyString, Settings_SRV::GetIniFilePath(iniType)));
        if (!checkIni) {
            programConfig->Write(sk::metadata_configVersion, 2);
            programConfig->Write(sk::settings_language, static_cast<int>(ls::KnownLanguage::Unknown));
            programConfig->Write(sk::settings_gameMode, wxT("GameApp.exe"));
            programConfig->Write(sk::lists_mtuTestIp, wxT("1.1.1.1,8.8.8.8"));
            programConfig->Write(sk::lists_gameModeGames, wxT("GameApp.exe,javaw.exe"));
            programConfig->Write(sk::lists_registerServer, wxT("api1://localhost:8080/api/account/invite,api1s://127.0.0.1:8443/api/account/invite"));
            programConfig->Flush();
        }

        int configVersion;
        if (programConfig->Read(sk::metadata_configVersion, &configVersion)) {
            if (configVersion == 0) {
                // [Settings]
                // GameApp.exe=... -> GameMode=...
                const auto oldGameModeKey = sk::settings + wxT("GameApp.exe");
                wxString oldGameModeValue;
                bool hasOldGameModeValue = programConfig->Read(oldGameModeKey, &oldGameModeValue);
                if (hasOldGameModeValue) {
                    programConfig->Write(sk::settings_gameMode, oldGameModeValue);
                    programConfig->DeleteEntry(oldGameModeKey);
                }
                else {
                    programConfig->Write(sk::settings_gameMode, wxT("GameApp.exe"));
                }

                // New default value
                programConfig->Write(sk::lists_registerServer, wxT("api1://localhost:8080/api/account/invite,api1s://127.0.0.1:8443/api/account/invite"));
                programConfig->Write(sk::metadata_configVersion, 1);
                programConfig->Flush();

                configVersion = 1;
            }
            if (configVersion == 1) {
                // Fix some of exists version 1 don't have settings_gameMode
                wxString gameModeValue;
                bool hasGameModeValue = programConfig->Read(sk::settings_gameMode, &gameModeValue);
                if (hasGameModeValue == false) {
                    programConfig->Write(sk::settings_gameMode, wxT("GameApp.exe"));
                }
                programConfig->Write(sk::metadata_configVersion, 2);
                programConfig->Flush();

                configVersion = 2;
            }
        }
        else {
            wxLogMessage("tinc-game.ini, [Metadata], ConfigVersion, Bad value");
            return false;
        }
    }

    {
        auto iniType = GetIniFilePathBy::Networks;
        namespace sk = SettingKeys_Networks;
        namespace sdn = SettingDefaultValue_Networks;

        bool checkIni = Settings_SRV::CheckIniExists(iniType);
        networksConfig = std::shared_ptr<wxFileConfig>(new wxFileConfig(wxEmptyString, wxEmptyString, Settings_SRV::GetIniFilePath(iniType)));
        if (!checkIni) {
            networksConfig->Write(sk::metadata_configVersion, 1);
            networksConfig->Write(sk::default_recentUsedNetwork, emptyPlaceholder1);
            networksConfig->Flush();
        }

        int configVersion;
        if (networksConfig->Read(sk::metadata_configVersion, &configVersion)) {
            if (configVersion == 0) {
                // [Network_<network name>]
                // Port=... -> ListenPort=...
                wxString configGroupName;
                long configGroupIndex;
                bool hasMoreConfigGroup = networksConfig->GetFirstGroup(configGroupName, configGroupIndex);
                while (hasMoreConfigGroup) {
                    if (configGroupName.StartsWith(sk::network_)) {
                        auto networkName = configGroupName.Mid(sk::network_.length());

                        auto existListenPortSettingKey = configGroupName + "/Port";
                        wxString existPortValue;
                        bool hasExistListenPort = networksConfig->Read(existListenPortSettingKey, &existPortValue);
                        if (hasExistListenPort) {
                            auto newListenPortSettingKey = sk::network_listenPort(networkName);
                            networksConfig->Write(newListenPortSettingKey, existPortValue);
                            networksConfig->DeleteEntry(existListenPortSettingKey);
                        }
                        else {
                            bool doNothing = true;
                        }

                        // New default value
                        networksConfig->Write(sk::network_enableCyberattackDetect(networkName), sdn::enableCyberattackDetect);
                        networksConfig->Write(sk::network_announceExternalAddress(networkName), sdn::announceExternalAddress);
                        networksConfig->Write(sk::network_externalAddress(networkName), sdn::externalAddress);
                        networksConfig->Write(sk::network_externalPort(networkName), sdn::externalPort);
                    }
                    hasMoreConfigGroup = networksConfig->GetNextGroup(configGroupName, configGroupIndex);
                }


                // New default value
                networksConfig->Write(sk::metadata_configVersion, 1);
                networksConfig->Flush();

                configVersion = 1;
            }
        }
        else {
            wxLogMessage("tinc-game-networks.ini, [Metadata], ConfigVersion, Bad value");
            return false;
        }
    }

    return true;
}

ReturnValue<wxArrayString> Settings_SRV::ReadArray(wxFileConfig* config, wxString settingKey, wxString delimiter)
{
    auto result = ReturnValue<wxArrayString>();

    wxString readConfig;
    bool readConfigSuccess = config->Read(settingKey, &readConfig);
    if (readConfigSuccess == false) {
        return result;
    }

    wxArrayString split = wxSplit(readConfig, Settings_SRV::arrayDelimiter1[0]);
    result.returnBody = split;
    result.success = true;

    return result;
}

std::shared_ptr<wxFileConfig> Settings_SRV::programConfig;
std::shared_ptr<wxFileConfig> Settings_SRV::networksConfig;

wxString SettingKeys_Networks::network(wxString networkName)
{
    const wxString pathSplitter = wxT("/");

    auto result = network_ + networkName + pathSplitter;
    return result;
}

wxString SettingKeys_Networks::network_tap(wxString networkName)
{
    const wxString keyName = wxT("VirtualNetworkAdapter");

    auto result = network(networkName) + keyName;
    return result;
}

wxString SettingKeys_Networks::network_verbose(wxString networkName)
{
    const wxString keyName = wxT("ShowDetailedLiveLog");

    auto result = network(networkName) + keyName;
    return result;
}

wxString SettingKeys_Networks::network_autoStart(wxString networkName)
{
    const wxString keyName = wxT("AutoConnectOnStart");

    auto result = network(networkName) + keyName;
    return result;
}

wxString SettingKeys_Networks::network_gameMode(wxString networkName)
{
    const wxString keyName = wxT("GameMode");

    auto result = network(networkName) + keyName;
    return result;
}

wxString SettingKeys_Networks::network_listenPort(wxString networkName)
{
    const wxString keyName = wxT("ListenPort");

    auto result = network(networkName) + keyName;
    return result;
}

wxString SettingKeys_Networks::network_setMetric(wxString networkName)
{
    const wxString keyName = wxT("SetMetric");

    auto result = network(networkName) + keyName;
    return result;
}

wxString SettingKeys_Networks::network_enableCyberattackDetect(wxString networkName)
{
    const wxString keyName = wxT("EnableCyberattackDetect");

    auto result = network(networkName) + keyName;
    return result;
}

wxString SettingKeys_Networks::network_announceExternalAddress(wxString networkName)
{
    const wxString keyName = wxT("AnnounceExternalAddress");

    auto result = network(networkName) + keyName;
    return result;
}

wxString SettingKeys_Networks::network_externalAddress(wxString networkName)
{
    const wxString keyName = wxT("ExternalAddress");

    auto result = network(networkName) + keyName;
    return result;
}

wxString SettingKeys_Networks::network_externalPort(wxString networkName)
{
    const wxString keyName = wxT("ExternalPort");

    auto result = network(networkName) + keyName;
    return result;
}
