#pragma once
#include <wx/wx.h>
namespace Layout_SRV
{
    const int SpaceToFrameBorder = 20;
    const int SpaceBetweenControl = 10;
    /// <summary>
    /// Stretch proportion that take as much space as possible
    /// </summary>
    const int TakeAllSpace = 100;
    /// <summary>
    /// VerticalBoxSizer - HorizontalBoxSizer - VerticalBoxSizer - ControlA
    /// VerticalBoxSizer - HorizontalBoxSizer - HorizontalBoxSizer - ControlB
    /// ControlB will position at x axis -5 compared to ControlA for unknown reason
    /// Add 5 offset wxLEFT to fix that
    /// </summary>
    const int BoxSizerVhhOffset = 5;

    void AddFixedSpacer(wxDirection direction, int value, wxSizer* sizer);
    /// <summary>
    /// This function exists to let you realize AddStretchSpacer was exist in wxWidgets
    /// Some control has it's own MinSize, remember do things like
    ///     externalPortTextCtrl->SetMinSize(wxSize(0, -1));
    /// Set 0 to clear width, height or both MinSize and let it shrink
    /// </summary>
    /// <param name="value"></param>
    /// <param name="sizer"></param>
    void AddStretchSpacer(int value, wxSizer* sizer);
};
