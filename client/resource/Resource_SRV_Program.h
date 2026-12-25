#pragma once
#include <wx/filename.h>

namespace Resource_SRV
{
    namespace Program {
        wxFileName GetProgramDir();
        wxFileName GetIniDir();
        const wxString binDir = wxT("bin");
        wxFileName GetBinDir();
        const wxString translateDir = wxT("po");
        wxFileName GetTranslateDir();
        const wxString releaseVersion = wxT("3.0.17");
#if defined(_WIN64)
        const wxString releaseArch = wxT("x64");
#else
        const wxString releaseArch = wxT("x86");
#endif
        const wxString programExe = wxT("tinc-game.exe");
        const wxString updaterExe = wxT("updater.exe");
        const wxString uninstallerExe = wxT("uninstall.exe");
        const wxString programIni = wxT("tinc-game.ini");
        const wxString networksIni = wxT("tinc-game-networks.ini");
        const wxString updaterIni = wxT("updater.ini");
        const std::wstring updaterLog = L"tinc-game-updater.log";
    }
}
