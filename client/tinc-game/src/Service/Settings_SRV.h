#pragma once
#include <memory>
#include <wx/fileconf.h>
#include "resource/ReturnValue.h"
#include "Language_SRV.h"

enum class GetIniFilePathBy {
    Program,
    Networks
};

namespace Settings_SRV
{
    wxString GetIniFilePath(GetIniFilePathBy by = GetIniFilePathBy::Program);
    wxFileName GetIniFilePathAsWxFile(GetIniFilePathBy by = GetIniFilePathBy::Program);
    void WriteLanguage(Language_SRV::KnownLanguage language);
    wxLanguage GetUserChoiceLanguage();
    bool CheckIniExists(GetIniFilePathBy by = GetIniFilePathBy::Program);
    bool LoadConfigFile();

    const wxString arrayDelimiter1 = wxT(",");
    const wxString arrayDelimiter2 = wxT("|");
    const wxString emptyPlaceholder1 = wxT("|");
    ReturnValue<wxArrayString> ReadArray(wxFileConfig* config, wxString settingKey, wxString delimiter = arrayDelimiter1);

    extern std::shared_ptr<wxFileConfig> programConfig;
    extern std::shared_ptr<wxFileConfig> networksConfig;
};

namespace SettingKeys_Program {
    const wxString settings = wxT("Settings/");
    const wxString settings_language = settings + wxT("Language");
    const wxString settings_gameMode = settings + wxT("GameMode");

    const wxString lists = wxT("Lists/");
    const wxString lists_mtuTestIp = lists + wxT("MtuTestIp");
    const wxString lists_gameModeGames = lists + wxT("GameModeGames");
    const wxString lists_registerServer = lists + wxT("RegisterServer");

    const wxString metadata = wxT("Metadata/");
    const wxString metadata_configVersion = metadata + wxT("ConfigVersion");
};

namespace SettingKeys_Networks {
    const wxString metadata = wxT("Metadata/");
    const wxString metadata_configVersion = metadata + wxT("ConfigVersion");

    const wxString default_rootKeyName = wxT("Default/");
    const wxString default_recentUsedNetwork = default_rootKeyName + wxT("RecentUsedNetwork");

    const wxString network_ = wxT("Network_");
    wxString network(wxString networkName);
    wxString network_tap(wxString networkName);
    wxString network_verbose(wxString networkName);
    wxString network_autoStart(wxString networkName);
    wxString network_gameMode(wxString networkName);
    wxString network_listenPort(wxString networkName);
    wxString network_setMetric(wxString networkName);
    wxString network_enableCyberattackDetect(wxString networkName);
    wxString network_announceExternalAddress(wxString networkName);
    wxString network_externalAddress(wxString networkName);
    wxString network_externalPort(wxString networkName);
};

namespace SettingDefaultValue_Networks {
    const bool gameMode = false;
    const bool autoStart = false;
    const bool verbose = true;
    const bool setMetric = true;
    const bool enableCyberattackDetect = true;
    const int listenPort = 0;
    const bool announceExternalAddress = false;
    const wxString externalAddress = wxEmptyString;
    const wxString externalPort = wxEmptyString;
}
