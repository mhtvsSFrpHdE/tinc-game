#include <memory>
#include <thread>
#include "MainFrame.h"
#include "Settings_SRV.h"
#include "../resource/Resource_SRV_Program.h"
#include "FileSystem_SRV.h"
#include <boost/filesystem/fstream.hpp>

long GetInstalledVersion() {
    namespace ss = Settings_SRV;
    namespace sk = SettingKeys_Updater;
    namespace sdn = SettingDefaultValue_Updater;

    return ss::updaterConfig->ReadLong(sk::metadata_installedVersion, sdn::installedVersion);
}

void MainFrame::API_SRV_Update_EndLogToFile()
{
    CallAfter([this]() {
        wxLog::FlushActive();
        wxLog::SetActiveTarget(nullptr);
        Lock_SRV::Notify(uiMutex, uiCb, uiUnlocked);
        });
    Lock_SRV::Wait(uiMutex, uiCb, uiUnlocked);
}

void MainFrame::API_SRV_Update_OnCopyFail(ReturnValue<UpdateResult>& result, wxFileName& srcfile, wxFileName& destfile)
{
    result.returnBody.messageEnum = UpdateResult::Enum::Copy;
    result.returnBody.messageString = srcfile.GetFullPath() + " to " + destfile.GetFullPath();
    API_SRV_Update_EndLogToFile();
    CallAfter([this, result]() {
        API_UI_ReportUpdateResult(result);
        });
}

void MainFrame::API_SRV_Update_OnRenameFail(ReturnValue<UpdateResult>& result, wxFileName& srcfile, wxFileName& destfile)
{
    result.returnBody.messageEnum = UpdateResult::Enum::Rename;
    result.returnBody.messageString = srcfile.GetFullPath() + " to " + destfile.GetFullPath();
    API_SRV_Update_EndLogToFile();
    CallAfter([this, result]() {
        API_UI_ReportUpdateResult(result);
        });
}

void MainFrame::API_SRV_Update_OnRemoveFail(ReturnValue<UpdateResult>& result, wxFileName& file)
{
    result.returnBody.messageEnum = UpdateResult::Enum::Remove;
    result.returnBody.messageString = file.GetFullPath();
    API_SRV_Update_EndLogToFile();
    CallAfter([this, result]() {
        API_UI_ReportUpdateResult(result);
        });
}

std::wstring wxFileNameToString(wxFileName& file) {
    return file.GetName().ToStdWstring();
}

void MainFrame::API_SRV_Update()
{
    ReturnValue<UpdateResult> result;

    namespace ss = Settings_SRV;
    namespace sk = SettingKeys_Updater;
    namespace sdn = SettingDefaultValue_Updater;
    namespace rs = Resource_SRV;
    namespace fs = FileSystem_SRV;
    namespace bf = boost::filesystem;
    namespace rw = rs::wxWidgets;

    bf::ofstream outFile(rs::Program::updaterLog, std::ios::app);
    auto logTarget = rw::wxLogStream_UTF8(&outFile);
    wxLog::SetTimestamp("%Y-%m-%d %H:%M:%S");
    if (outFile.is_open())
    {
        wxLog::SetActiveTarget(&logTarget);
    }
    else
    {
        result.returnBody.messageEnum = UpdateResult::Enum::NoLogFile;
        CallAfter([this, result]() {
            API_UI_ReportUpdateResult(result);
            });
        return;
    }

    wxLogMessage("==== Start Update");

    auto checkRunningExecutable = API_SRV_CheckRunningExecutable();
    if (checkRunningExecutable.success == false) {
        if (checkRunningExecutable.returnBody.messageEnum == CheckRunningExecutableResult::Enum::UserCancel) {
            result.returnBody.messageEnum = UpdateResult::Enum::FileLocked;
        }
        else {
            result.returnBody.messageEnum = UpdateResult::Enum::Other;
            result.returnBody.messageString = checkRunningExecutable.returnBody.messageString;
        }
        CallAfter([this, result]() {
            wxLog::FlushActive();
            wxLog::SetActiveTarget(nullptr);
            Lock_SRV::Notify(uiMutex, uiCb, uiUnlocked);

            API_UI_ReportUpdateResult(result);
            });
        Lock_SRV::Wait(uiMutex, uiCb, uiUnlocked);
        return;
    }

    const long targetVersion = 0;
    const std::wstring oldExtensionName = L".old";
    std::vector<wxFileName> oldFiles;

    long installedVersion = GetInstalledVersion();
    bool unknownVersionNumber = installedVersion > targetVersion || installedVersion < 0;
    if (unknownVersionNumber) {
        wxLogMessage("Unknown version number");
        result.returnBody.messageEnum = UpdateResult::Enum::UnknownVersion;
        result.returnBody.messageString = std::to_wstring(installedVersion);
        CallAfter([this, result]() {
            wxLog::FlushActive();
            wxLog::SetActiveTarget(nullptr);
            Lock_SRV::Notify(uiMutex, uiCb, uiUnlocked);

            API_UI_ReportUpdateResult(result);
            });
        Lock_SRV::Wait(uiMutex, uiCb, uiUnlocked);
        return;
    }

    while (installedVersion != targetVersion) {
        if (oldFiles.size() > 0) {
            wxLogMessage("Clean old files before update");
            for (auto& file : oldFiles)
            {
                if (file.Exists()) {
                    bool removeResult = fs::tRemoveFile(file);
                    if (removeResult == false) {
                        API_SRV_Update_OnRemoveFail(result, file);
                        return;
                    }
                }
            }
            oldFiles.clear();
        }

        if (installedVersion == 0) {
            //wxLogMessage("Update from version 0 to 1");

            //auto ini = rs::Program::GetIniDir();
            //auto targetIni = ini;

            //ini.SetName("1.ini");
            //if (ini.Exists()) {
            //    targetIni.SetName("1.ini" + oldExtensionName);
            //    if (targetIni.Exists()) {
            //        bool removeResult = fs::tRemoveFile(targetIni);
            //        if (removeResult == false) {
            //            API_SRV_Update_OnRemoveFail(result, targetIni);
            //            return;
            //        }
            //    }
            //    bool copyResult = fs::tCopyFile(ini, targetIni);
            //    if (copyResult == false) {
            //        API_SRV_Update_OnCopyFail(result, ini, targetIni);
            //        return;
            //    }
            //    oldFiles.push_back(targetIni);

            //    targetIni.SetName("1_.ini");
            //    bool renameResult = fs::tRenameFile(ini, targetIni);
            //    if (renameResult == false) {
            //        API_SRV_Update_OnRenameFail(result, ini, targetIni);
            //        return;
            //    }
            //}

            //ini.SetName("2.ini");
            //if (ini.Exists()) {
            //    bool removeResult = fs::tRemoveFile(ini);
            //    if (removeResult == false) {
            //        API_SRV_Update_OnRemoveFail(result, ini);
            //        return;
            //    }
            //}

            //ss::updaterConfig->Write(sk::metadata_installedVersion, 1);
            //ss::updaterConfig->Flush();
        }
        if (installedVersion == 1) {
            //    wxLogMessage("Update from version 1 to 2");

            //    auto ini = rs::Program::GetIniDir();
            //    auto targetIni = ini;

            //    ini.SetName("1_.ini");
            //    if (ini.Exists()) {
            //        targetIni.SetName("1_.ini" + oldExtensionName);
            //        if (targetIni.Exists()) {
            //            bool removeResult = fs::tRemoveFile(targetIni);
            //            if (removeResult == false) {
            //                API_SRV_Update_OnRemoveFail(result, targetIni);
            //                return;
            //            }
            //        }
            //        bool copyResult = fs::tCopyFile(ini, targetIni);
            //        if (copyResult == false) {
            //            API_SRV_Update_OnCopyFail(result, ini, targetIni);
            //            return;
            //        }
            //        oldFiles.push_back(targetIni);

            //        targetIni.SetName("1_1.ini");
            //        bool renameResult = fs::tRenameFile(ini, targetIni);
            //        if (renameResult == false) {
            //            API_SRV_Update_OnRenameFail(result, ini, targetIni);
            //            return;
            //        }
            //    }

            //    ss::updaterConfig->Write(sk::metadata_installedVersion, 2);
            //    ss::updaterConfig->Flush();
        }

        installedVersion = GetInstalledVersion();
    }
    wxLogMessage("End Update");

    result.success = true;
    CallAfter([this, &result, &outFile]() {
        wxLog::FlushActive();
        wxLog::SetActiveTarget(nullptr);
        outFile.close();

        API_UI_ReportUpdateResult(result);
        Lock_SRV::Notify(uiMutex, uiCb, uiUnlocked);
        });
    Lock_SRV::Wait(uiMutex, uiCb, uiUnlocked);

    std::thread t1(&MainFrame::API_SRV_ProcessAdditionalArgument, this);
    t1.detach();
}
