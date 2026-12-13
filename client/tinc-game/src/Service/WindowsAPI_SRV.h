#pragma once
#include <string>
#include <vector>
#include "resource/ReturnValue.h"

namespace WindowsAPI_SRV
{
    struct GetAdaptersAddressesResult {
        std::wstring friendlyName;
        std::wstring modelName;
        std::string windows_LUID;
        bool IsLoopback();
        bool IsTap();
        void HasThreat();
        bool Available();
        bool Connect();
        void Disconnect();
    private:
        bool connected = false;
        bool hasGateway = true;
        bool hasDns = true;
    public:
        bool hasThreat = true;
    };

    // Return device instance path such as "ROOT\NET\0002" (same as tapinstall hwid),
    // the adapter is found by device NetCfgInstanceId equal to its AdapterName.
    // Return false if no such device present
    ReturnValue<std::wstring> GetDeviceInstancePathByNetCfgInstanceId(std::string windows_LUID);

    // Compare ignoring case, accept "{GUID}" and GUID form
    bool IsSameNetCfgInstanceId(const std::wstring& left, const std::wstring& right);

    void GetAdaptersAddresses(std::vector<GetAdaptersAddressesResult>* result);
    void GetAdaptersInfo(std::string windows_LUID, std::vector<std::string>* result);
};
