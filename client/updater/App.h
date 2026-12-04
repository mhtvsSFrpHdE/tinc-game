#pragma once
#include <memory>
#include <wx/wx.h>

class App : public wxApp
{
public:
    bool OnInit() override;
    void OnInitCmdLine(wxCmdLineParser& parser) override;
    bool OnCmdLineParsed(wxCmdLineParser& parser) override;
    int OnRun() override;

    std::shared_ptr<wxLocale> locale;
    bool command_prepareUpdate;
    bool command_uninstall;
};
