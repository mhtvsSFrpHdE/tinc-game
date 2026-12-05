#include "Resource_SRV_wxWidgets.h"

void Resource_SRV::wxWidgets::wxButtonDeleter(wxButton* obj)
{
    obj->Destroy();
}

void Resource_SRV::wxWidgets::wxTextCtrlDeleter(wxTextCtrl* obj)
{
    obj->Destroy();
}
