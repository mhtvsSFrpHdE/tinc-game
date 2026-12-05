#pragma once
#include <vector>
#include <string>
#include "resource/ReturnValue.h"

namespace Networks_SRV
{
    struct GetNetworksResult {
        std::wstring networkName;
        std::wstring recentUsedTapName;
        std::wstring GetFullPath();
    };

    ReturnValue<std::vector<GetNetworksResult>> GetNetworks();
};
