#pragma once
#include <wx/wx.h>
#include "../../Service/Networks_SRV.h"

class EditNetworkFrame : public wxFrame
{
public:
    EditNetworkFrame(wxFrame* parentFrame, Networks_SRV::GetNetworksResult* network);

private:
    wxFrame* _parentFrame;
    Networks_SRV::GetNetworksResult* _network;

    wxWindowDisabler makeModal;

    wxPanel* rootPanel;

    wxButton* helpButton;
    void OnHelpButtonClick(wxCommandEvent& event);
    void OnHelpFrameCloseCallback();

    wxCheckBox* gameModeCheckBox;
    void OnGameModeCheckBoxClick(wxCommandEvent& event);
    wxCheckBox* autoConnectOnStartCheckBox;
    wxCheckBox* showDetailedLiveLogCheckBox;
    wxCheckBox* enableCyberattackDetectCheckBox;
    void OnEnableCyberattackCheckBoxClick(wxCommandEvent& event);
    wxCheckBox* setMetricCheckBox;
    wxStaticText* listenPortNumberStaticText;
    wxComboBox* listenPortNumberComboBox;
    wxCheckBox* announceExternalAddressCheckBox;
    void OnAnnounceExternalAddressCheckBoxClick(wxCommandEvent& event);
    wxStaticText* externalAddressStaticText;
    wxTextCtrl* externalAddressTextCtrl;
    wxStaticText* externalPortStaticText;
    wxTextCtrl* externalPortTextCtrl;

    wxButton* confirmButton;
    void OnConfirmButtonClick(wxCommandEvent& event);
    wxButton* cancelButton;
    void OnCancelButtonClick(wxCommandEvent& event);

    void Init_CreateControls();
    void Init_Layout();

    void OnClose(wxCloseEvent& event);
};
