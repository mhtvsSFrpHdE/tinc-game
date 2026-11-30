#include <wx/wx.h>
#include "SettingsFrame.h"
#include <wx/spinctrl.h>
#include <wx/stdpaths.h>
#include <wx/fileconf.h>
#include <wx/config.h>
#include "../../Service/Settings_SRV.h"
#include "resource/Layout_SRV.h"
#include "resource/String_SRV.h"

SettingsFrame::SettingsFrame(wxFrame* parentFrame) : wxFrame(parentFrame, wxID_ANY, _("Settings"))
{
    _parentFrame = parentFrame;

    Init_CreateControls();
    Init_Layout();
}

void SettingsFrame::Init_CreateControls()
{
    namespace ss = Settings_SRV;

    rootPanel = new wxPanel(this);
    chooseLanguage_StaticText = new wxStaticText(rootPanel, wxID_ANY, _("Language"));
    chooseLanguage_ComboBox = new wxComboBox(rootPanel, wxID_ANY, wxEmptyString, wxDefaultPosition, wxDefaultSize, 0, NULL, wxCB_READONLY);
    {
        namespace ls = Language_SRV;

        int mapIndex = 0;
        for (size_t languageIndex = 0; languageIndex < ls::languageList.size(); languageIndex++)
        {
            auto language = ls::languageList[languageIndex];
            chooseLanguage_ComboBox_RawData.insert({ mapIndex, language });
            chooseLanguage_ComboBox->Append(ls::languageNameMap[language]);
            mapIndex = mapIndex + 1;
        }

        int readLanguage;
        bool readSuccess = ss::programConfig->Read(SettingKeys_Program::settings_language, &readLanguage);
        if (readSuccess) {
            auto language = static_cast<ls::KnownLanguage>(readLanguage);
            auto selectionIndex = ls::languageKeyMap[language];
            chooseLanguage_ComboBox->SetSelection(selectionIndex);
        }
    }
    chooseGameMode_StaticText = new wxStaticText(rootPanel, wxID_ANY, _("Game mode"));
    chooseGameMode_ComboBox = new wxComboBox(rootPanel, wxID_ANY);
    {
        auto getComboBoxItems = ss::ReadArray(ss::programConfig.get(), SettingKeys_Program::lists_gameModeGames);
        if (getComboBoxItems.success) {
            chooseGameMode_ComboBox->Set(getComboBoxItems.returnBody);
        }

        auto gameModeSettingsKey = SettingKeys_Program::settings_gameMode;
        auto gameMode = ss::programConfig->Read(gameModeSettingsKey);
        chooseGameMode_ComboBox->SetValue(gameMode);
    }
    confirmButton = new wxButton(rootPanel, wxID_ANY, _("Confirm"));
    confirmButton->Bind(wxEVT_BUTTON, &SettingsFrame::OnConfirmButtonClick, this);
    cancelButton = new wxButton(rootPanel, wxID_ANY, _("Cancel"));
    cancelButton->Bind(wxEVT_BUTTON, &SettingsFrame::OnCancelButtonClick, this);

    Bind(wxEVT_CLOSE_WINDOW, &SettingsFrame::OnClose, this);
}

void SettingsFrame::Init_Layout()
{
    namespace ls = Layout_SRV;

    SetMinClientSize(wxSize(320, 230));

    wxBoxSizer* rootSizer = new wxBoxSizer(wxVERTICAL);
    rootPanel->SetSizer(rootSizer);
    ls::AddFixedSpacer(wxTOP, ls::SpaceToFrameBorder, rootSizer);

    rootSizer->Add(chooseLanguage_StaticText, 0, wxLEFT, ls::SpaceToFrameBorder);
    ls::AddFixedSpacer(wxTOP, ls::SpaceBetweenControl, rootSizer);
    rootSizer->Add(chooseLanguage_ComboBox, 0, wxLEFT, ls::SpaceToFrameBorder);
    ls::AddFixedSpacer(wxTOP, ls::SpaceBetweenControl, rootSizer);

    rootSizer->Add(chooseGameMode_StaticText, 0, wxLEFT, ls::SpaceToFrameBorder);
    ls::AddFixedSpacer(wxTOP, ls::SpaceBetweenControl, rootSizer);
    rootSizer->Add(chooseGameMode_ComboBox, 0, wxLEFT, ls::SpaceToFrameBorder);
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

void SettingsFrame::OnConfirmButtonClick(wxCommandEvent& event)
{
    namespace sr = String_SRV;
    namespace ss = Settings_SRV;

    int languageSelectedIndex = chooseLanguage_ComboBox->GetSelection();
    auto language = chooseLanguage_ComboBox_RawData[languageSelectedIndex];
    auto gameMode = chooseGameMode_ComboBox->GetValue();
    auto validGameMode = gameMode.Find(L".exe") == gameMode.size() - 4;
    if (validGameMode == false) {
        auto hint = _("Game mode must be a valid .exe file")
            + sr::newLine + _("You may select one from the list");
        wxMessageDialog(this, hint).ShowModal();
        return;
    }

    ss::WriteLanguage(language);
    auto gameModeSettingsKey = SettingKeys_Program::settings_gameMode;
    ss::programConfig->Write(gameModeSettingsKey, gameMode);
    ss::programConfig->Flush();

    Close();
}

void SettingsFrame::OnCancelButtonClick(wxCommandEvent& event)
{
    Close();
}

void SettingsFrame::OnClose(wxCloseEvent& event)
{
    _parentFrame->Raise();

    event.Skip();
}
