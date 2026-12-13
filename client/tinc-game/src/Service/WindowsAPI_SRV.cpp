#include <vector>

#include <winsock2.h>
// sockaddr_in6, for telling the IPv6 DNS placeholder apart from a real server
#include <ws2tcpip.h>
#include <windows.h>
#include <iphlpapi.h>
#include <guiddef.h>
#include <setupapi.h>
#include <devguid.h>
#include <cwctype>
#pragma comment(lib, "IPHLPAPI.lib")
#pragma comment(lib, "Setupapi.lib")

#include "WindowsAPI_SRV.h"

// Calling this file's functions from a throwaway test program can fail for a reason that
// has nothing to do with the functions: a program that never touched networking has not
// loaded IPHLPAPI.dll, so GetModuleHandleW(L"IPHLPAPI.dll") answers NULL, GetProcAddress
// on it returns NULL, and calling through that null pointer is the crash. Anything that
// reaches for an entry point by name has to fall back to LoadLibraryW.
// Measured with a standalone harness: the call itself looked like a bad signature until
// logging showed the NULL module first.

#define MALLOC(x) HeapAlloc(GetProcessHeap(), 0, (x))
#define FREE(x) HeapFree(GetProcessHeap(), 0, (x))

// Device setup class "Net" of network adapter, documented in
// https://learn.microsoft.com/en-us/windows-hardware/drivers/install/system-defined-device-setup-classes-available-to-vendors
// It is not localized, the GUID is the same on Windows XP and Windows 11
const GUID netDeviceClassGuid = GUID_DEVCLASS_NET;

namespace
{
    const DWORD SetupApiBufferCharacters = 512;
    const DWORD SetupApiMaxBufferCharacters = 64 * 1024;

    // Read device instance path, that is what tapinstall print on left of ": ",
    // this string is also what tapinstall remove take as argument
    bool ReadDeviceInstancePath(HDEVINFO deviceInfoSet, PSP_DEVINFO_DATA deviceInfoData, std::wstring* result)
    {
        DWORD requiredSize = 0;
        std::vector<wchar_t> buffer(SetupApiBufferCharacters);

        for (int attempt = 0; attempt < 4; attempt++) {
            BOOL ok = SetupDiGetDeviceInstanceIdW(deviceInfoSet, deviceInfoData,
                buffer.data(), (DWORD)buffer.size(), &requiredSize);
            if (ok) {
                result->assign(buffer.data());
                return true;
            }

            if (GetLastError() != ERROR_INSUFFICIENT_BUFFER) {
                return false;
            }
            if (requiredSize > SetupApiMaxBufferCharacters) {
                return false;
            }
            buffer.resize(requiredSize + 1);
        }
        return false;
    }

    // Read NetCfgInstanceId of network device, the "{GUID}" also
    // GetAdaptersAddresses report as AdapterName
    bool ReadNetCfgInstanceId(HDEVINFO deviceInfoSet, PSP_DEVINFO_DATA deviceInfoData, std::wstring* result)
    {
        HKEY netCfgKey = SetupDiOpenDevRegKey(deviceInfoSet, deviceInfoData,
            DICS_FLAG_GLOBAL, 0, DIREG_DRV, KEY_READ);
        if (netCfgKey == INVALID_HANDLE_VALUE) {
            return false;
        }

        wchar_t buffer[256] = {};
        DWORD bufferSize = sizeof(buffer) - sizeof(wchar_t);
        DWORD valueType = 0;
        LONG status = RegQueryValueExW(netCfgKey, L"NetCfgInstanceId", NULL, &valueType,
            (LPBYTE)buffer, &bufferSize);
        RegCloseKey(netCfgKey);

        if (status != ERROR_SUCCESS || valueType != REG_SZ) {
            return false;
        }
        buffer[sizeof(buffer) / sizeof(wchar_t) - 1] = L'\0';
        result->assign(buffer);
        return true;
    }

    // Find device instance path in one device setup class,
    // match by device NetCfgInstanceId equal to netCfgInstanceId
    ReturnValue<std::wstring> FindDeviceInstancePathByNetCfgInstanceId(
        const GUID& classGuid, const std::wstring& netCfgInstanceId)
    {
        auto result = ReturnValue<std::wstring>();

        HDEVINFO deviceInfoSet = SetupDiGetClassDevsW(&classGuid, NULL, NULL, DIGCF_PRESENT);
        if (deviceInfoSet == INVALID_HANDLE_VALUE) {
            return result;
        }

        SP_DEVINFO_DATA deviceInfoData;
        deviceInfoData.cbSize = sizeof(SP_DEVINFO_DATA);

        for (DWORD deviceIndex = 0; SetupDiEnumDeviceInfo(deviceInfoSet, deviceIndex, &deviceInfoData); deviceIndex++) {
            std::wstring deviceNetCfgInstanceId;
            if (ReadNetCfgInstanceId(deviceInfoSet, &deviceInfoData, &deviceNetCfgInstanceId) == false) {
                continue;
            }

            if (WindowsAPI_SRV::IsSameNetCfgInstanceId(deviceNetCfgInstanceId, netCfgInstanceId) == false) {
                continue;
            }

            // DIGCF_PRESENT above already filter unreachable device, no status check needed here.
            // CM_Get_DevNode_Status do not help: status bits do NOT tell phantom, 0x00800000 is
            // DN_NT_ENUMERATOR and every root enumerated TAP carry it.
            // A real phantom check need DEVPKEY_Device_IsPresent, that do not exist before Vista
            if (ReadDeviceInstancePath(deviceInfoSet, &deviceInfoData, &result.returnBody) == false) {
                continue;
            }

            result.success = true;
            break;
        }

        SetupDiDestroyDeviceInfoList(deviceInfoSet);
        return result;
    }
}

bool WindowsAPI_SRV::IsSameNetCfgInstanceId(const std::wstring& left, const std::wstring& right)
{
    // Both "{76CCD955-AE88-4B48-BBF5-94075ABB2914}" but be tolerant to one without brace
    auto normalize = [](const std::wstring& input) {
        std::wstring trimmed = input;
        while (trimmed.empty() == false && std::iswspace(trimmed.front())) {
            trimmed.erase(trimmed.begin());
        }
        while (trimmed.empty() == false && std::iswspace(trimmed.back())) {
            trimmed.pop_back();
        }
        if (trimmed.size() >= 2 && trimmed.front() == L'{' && trimmed.back() == L'}') {
            trimmed = trimmed.substr(1, trimmed.size() - 2);
        }
        return trimmed;
        };

    return _wcsicmp(normalize(left).c_str(), normalize(right).c_str()) == 0;
}

ReturnValue<std::wstring> WindowsAPI_SRV::GetDeviceInstancePathByNetCfgInstanceId(std::string windows_LUID)
{
    // windows_LUID is the "AdapterName" of GetAdaptersAddresses, narrow to NetCfgInstanceId
    auto netCfgInstanceId = std::wstring(windows_LUID.begin(), windows_LUID.end());
    return FindDeviceInstancePathByNetCfgInstanceId(netDeviceClassGuid, netCfgInstanceId);
}

void WindowsAPI_SRV::GetAdaptersAddresses(std::vector<GetAdaptersAddressesResult>* result)
{
    /* Declare and initialize variables */

    DWORD dwRetVal = 0;

    unsigned int i = 0;

    // Set the flags to pass to GetAdaptersAddresses
    ULONG flags = GAA_FLAG_INCLUDE_PREFIX;

    // default to unspecified address family (both)
    ULONG family = AF_UNSPEC;

    LPVOID lpMsgBuf = NULL;

    PIP_ADAPTER_ADDRESSES pAddresses = NULL;
    ULONG outBufLen = 0;
    ULONG Iterations = 0;

    PIP_ADAPTER_ADDRESSES pCurrAddresses = NULL;
    //PIP_ADAPTER_UNICAST_ADDRESS pUnicast = NULL;
    //PIP_ADAPTER_ANYCAST_ADDRESS pAnycast = NULL;
    //PIP_ADAPTER_MULTICAST_ADDRESS pMulticast = NULL;
    //IP_ADAPTER_DNS_SERVER_ADDRESS* pDnServer = NULL;
    //IP_ADAPTER_PREFIX* pPrefix = NULL;

    family = AF_INET;

    // Allocate a 15 KB buffer to start with.
    const int WORKING_BUFFER_SIZE = 15000;
    outBufLen = WORKING_BUFFER_SIZE;

    const int MAX_TRIES = 3;
    do {

        pAddresses = (IP_ADAPTER_ADDRESSES*)MALLOC(outBufLen);
        if (pAddresses == NULL) {
            printf
            ("Memory allocation failed for IP_ADAPTER_ADDRESSES struct\n");
            exit(1);
        }

        dwRetVal =
            GetAdaptersAddresses(family, flags, NULL, pAddresses, &outBufLen);

        if (dwRetVal == ERROR_BUFFER_OVERFLOW) {
            FREE(pAddresses);
            pAddresses = NULL;
        }
        else {
            break;
        }

        Iterations++;

    } while ((dwRetVal == ERROR_BUFFER_OVERFLOW) && (Iterations < MAX_TRIES));

    if (dwRetVal == NO_ERROR) {
        // If successful, output some information from the data we received
        pCurrAddresses = pAddresses;
        while (pCurrAddresses) {
            //printf("\tLength of the IP_ADAPTER_ADDRESS struct: %ld\n",
            //    pCurrAddresses->Length);
            //printf("\tIfIndex (IPv4 interface): %u\n", pCurrAddresses->IfIndex);
            //printf("\tAdapter name: %s\n", pCurrAddresses->AdapterName);

            //pUnicast = pCurrAddresses->FirstUnicastAddress;
            //if (pUnicast != NULL) {
            //    for (i = 0; pUnicast != NULL; i++)
            //        pUnicast = pUnicast->Next;
            //    printf("\tNumber of Unicast Addresses: %d\n", i);
            //}
            //else
            //    printf("\tNo Unicast Addresses\n");

            //pAnycast = pCurrAddresses->FirstAnycastAddress;
            //if (pAnycast) {
            //    for (i = 0; pAnycast != NULL; i++)
            //        pAnycast = pAnycast->Next;
            //    printf("\tNumber of Anycast Addresses: %d\n", i);
            //}
            //else
            //    printf("\tNo Anycast Addresses\n");

            //pMulticast = pCurrAddresses->FirstMulticastAddress;
            //if (pMulticast) {
            //    for (i = 0; pMulticast != NULL; i++)
            //        pMulticast = pMulticast->Next;
            //    printf("\tNumber of Multicast Addresses: %d\n", i);
            //}
            //else
            //    printf("\tNo Multicast Addresses\n");

            //pDnServer = pCurrAddresses->FirstDnsServerAddress;
            //if (pDnServer) {
            //    for (i = 0; pDnServer != NULL; i++)
            //        pDnServer = pDnServer->Next;
            //    printf("\tNumber of DNS Server Addresses: %d\n", i);
            //}
            //else
            //    printf("\tNo DNS Server Addresses\n");

            //printf("\tDNS Suffix: %wS\n", pCurrAddresses->DnsSuffix);
            //printf("\tDescription: %wS\n", pCurrAddresses->Description);
            //printf("\tFriendly name: %wS\n", pCurrAddresses->FriendlyName);

            auto networkAdapter = GetAdaptersAddressesResult();
            networkAdapter.friendlyName = pCurrAddresses->FriendlyName;
            networkAdapter.modelName = pCurrAddresses->Description;
            networkAdapter.windows_LUID = pCurrAddresses->AdapterName;
            result->push_back(networkAdapter);

            //if (pCurrAddresses->PhysicalAddressLength != 0) {
            //    printf("\tPhysical address: ");
            //    for (i = 0; i < (int)pCurrAddresses->PhysicalAddressLength;
            //        i++) {
            //        if (i == (pCurrAddresses->PhysicalAddressLength - 1))
            //            printf("%.2X\n",
            //                (int)pCurrAddresses->PhysicalAddress[i]);
            //        else
            //            printf("%.2X-",
            //                (int)pCurrAddresses->PhysicalAddress[i]);
            //    }
            //}
            //printf("\tFlags: %ld\n", pCurrAddresses->Flags);
            //printf("\tMtu: %lu\n", pCurrAddresses->Mtu);
            //printf("\tIfType: %ld\n", pCurrAddresses->IfType);
            //printf("\tOperStatus: %ld\n", pCurrAddresses->OperStatus);
            //printf("\tIpv6IfIndex (IPv6 interface): %u\n",
            //    pCurrAddresses->Ipv6IfIndex);
            //printf("\tZoneIndices (hex): ");
            //for (i = 0; i < 16; i++)
            //    printf("%lx ", pCurrAddresses->ZoneIndices[i]);
            //printf("\n");

            //printf("\tTransmit link speed: %I64u\n", pCurrAddresses->TransmitLinkSpeed);
            //printf("\tReceive link speed: %I64u\n", pCurrAddresses->ReceiveLinkSpeed);

            //pPrefix = pCurrAddresses->FirstPrefix;
            //if (pPrefix) {
            //    for (i = 0; pPrefix != NULL; i++)
            //        pPrefix = pPrefix->Next;
            //    printf("\tNumber of IP Adapter Prefix entries: %d\n", i);
            //}
            //else
            //    printf("\tNumber of IP Adapter Prefix entries: 0\n");

            //printf("\n");

            pCurrAddresses = pCurrAddresses->Next;
        }
    }
    else {
        //printf("Call to GetAdaptersAddresses failed with error: %d\n",
        //    dwRetVal);
        if (dwRetVal == ERROR_NO_DATA) {
            //printf("\tNo addresses were found for the requested parameters\n");
        }
        else {

            if (FormatMessage(FORMAT_MESSAGE_ALLOCATE_BUFFER |
                FORMAT_MESSAGE_FROM_SYSTEM | FORMAT_MESSAGE_IGNORE_INSERTS,
                NULL, dwRetVal, MAKELANGID(LANG_NEUTRAL, SUBLANG_DEFAULT),
                // Default language
                (LPTSTR)&lpMsgBuf, 0, NULL)) {
                //printf("\tError: %s", lpMsgBuf);
                LocalFree(lpMsgBuf);
                if (pAddresses)
                    FREE(pAddresses);
                exit(1);
            }
        }
    }

    if (pAddresses) {
        FREE(pAddresses);
    }
}

void WindowsAPI_SRV::GetAdaptersInfo(std::string windows_LUID, std::vector<std::string>* result)
{
    IP_ADAPTER_INFO* pAdapterInfo;
    ULONG            ulOutBufLen;
    DWORD            dwRetVal;

    pAdapterInfo = (IP_ADAPTER_INFO*)malloc(sizeof(IP_ADAPTER_INFO));
    ulOutBufLen = sizeof(IP_ADAPTER_INFO);

    if (GetAdaptersInfo(pAdapterInfo, &ulOutBufLen) != ERROR_SUCCESS) {
        free(pAdapterInfo);
        pAdapterInfo = (IP_ADAPTER_INFO*)malloc(ulOutBufLen);
    }

    if ((dwRetVal = GetAdaptersInfo(pAdapterInfo, &ulOutBufLen)) != ERROR_SUCCESS) {
        //printf("GetAdaptersInfo call failed with %d\n", dwRetVal);
    }

    PIP_ADAPTER_INFO pAdapter = pAdapterInfo;
    while (pAdapter) {
        //printf("Adapter Name: %s\n", pAdapter->AdapterName);
        //printf("Adapter Desc: %s\n", pAdapter->Description);
        //printf("\tAdapter Addr: \t");
        //for (UINT i = 0; i < pAdapter->AddressLength; i++) {
        //    if (i == (pAdapter->AddressLength - 1))
        //        printf("%.2X\n", (int)pAdapter->Address[i]);
        //    else
        //        printf("%.2X-", (int)pAdapter->Address[i]);
        //}
        //printf("IP Address: %s\n", pAdapter->IpAddressList.IpAddress.String);

        //// Iterate through the IP addresses
        //PIP_ADDR_STRING pAddress = &(pAdapter->IpAddressList);
        //while (pAddress) {
        //    std::string address(pAddress->IpAddress.String);
        //    pAddress = pAddress->Next;
        //}

        //printf("IP Mask: %s\n", pAdapter->IpAddressList.IpMask.String);
        //printf("\tGateway: \t%s\n", pAdapter->GatewayList.IpAddress.String);
        //printf("\t***\n");
        //if (pAdapter->DhcpEnabled) {
        //    printf("\tDHCP Enabled: Yes\n");
        //    printf("\t\tDHCP Server: \t%s\n", pAdapter->DhcpServer.IpAddress.String);
        //}
        //else
        //    printf("\tDHCP Enabled: No\n");

        if (windows_LUID == pAdapter->AdapterName) {
            PIP_ADDR_STRING pAddress = &(pAdapter->IpAddressList);
            while (pAddress) {
                result->push_back(pAddress->IpAddress.String);
                pAddress = pAddress->Next;
            }

            break;
        }

        pAdapter = pAdapter->Next;
    }

    if (pAdapterInfo)
        free(pAdapterInfo);
}

bool WindowsAPI_SRV::GetAdaptersAddressesResult::IsLoopback()
{
    auto isLoopback = this->modelName.find(L"Software Loopback") != std::wstring::npos;
    return isLoopback;
}

bool WindowsAPI_SRV::GetAdaptersAddressesResult::IsTap()
{
    bool isTap = this->modelName.find(L"TAP-Win32 Adapter V9") == 0;
    bool containsHash = this->modelName.find(L"#") != std::wstring::npos;
    if (containsHash) {
        isTap = isTap && this->modelName[21] == L'#';
    }
    return isTap;
}

bool WindowsAPI_SRV::GetAdaptersAddressesResult::Available()
{
    return !connected;
}

// Platform trap found the hard way on this toolchain (MinGW 4.8.2):
// neither _REENTRANT nor _MT tells the win32 thread model apart from the posix one.
// MinGW defines _REENTRANT for both, and windows.h defines _MT by itself, so any
// #if built on those two is dead code that looks like a working guard. The only real
// way to find a win32-thread-built MinGW is at link time, on an undefined CreateEventW.
// Measured, not assumed: do not add such a guard again.

// Version trap, for the two adapters that always need a runtime split:
// XPGETADAPTERSINFO / XP RTM layouts do not carry gateway entries at all, and
// IP_ADAPTER_INFO carries no DNS field on ANY version, XP included. Do not try to
// read DNS out of the legacy struct: the field simply is not there.
// Everything else (DNS, gateways, adapter names) comes from GetAdaptersAddresses,
// which exists since Windows XP, so the legacy branch still gets both by asking it.

// Testing tip, measured on Windows 11 with administrator rights, because the first attempt
// to trigger this detection concluded the opposite:
//     route add 10.99.99.0 mask 255.255.255.0 127.0.0.1   FAILS, and says so:
//         "The route addition failed: The parameter is incorrect."
//     127.0.0.1 is not a valid next hop, so nothing reaches the table and HasThreat
//     correctly reports clean. That is not the API being broken.
//     route add 10.99.99.0 mask 255.255.255.0 172.16.1.1   works, if 172.16.1.1 is the
//         gateway of an adapter that is actually up.
//     route add 10.99.97.0 mask 255.255.255.0 0.0.0.0 if 24  makes an on-link route.
// The message is easy to lose inside a test harness that redirects output, which is how
// the first attempt ended up measured as "no notification", and then explained wrongly.
// Check "route print -4" for the row before blaming the notification.

// Windows major version of the running system, read once before WinMain.
// 5 is Windows XP / Server 2003, 6 or above is Vista and later.
// GetVersionExW exists on every platform this program targets, including XP RTM,
// so this is safe to evaluate during static initialisation.
// Do not modify: every later call reads this same value.
static const DWORD osMajorVersion = []
    {
        OSVERSIONINFOEXW info = {};
        info.dwOSVersionInfoSize = sizeof(OSVERSIONINFOEXW);
        // Using GetVersionExW instead of IsWindows* is intended
        //     this application is target Windows XP RTM and not 8 or later
        GetVersionExW(reinterpret_cast<LPOSVERSIONINFOW>(&info));
        return info.dwMajorVersion;
    }();

// Windows reports a placeholder DNS list instead of an empty one when an adapter has no
// DNS server configured: fec0:0:0:ffff::1, ::2 and ::3, the site local site-locals that
// exist for legacy reasons and are never a real resolver. Every inactive adapter reports
// them, so counting entries without filtering makes every machine look compromised.
// A real IPv6 DNS server can never be one of these three.
bool IsPlaceholderDnsAddress(const SOCKET_ADDRESS& address)
{
    if (address.lpSockaddr == nullptr) {
        return true;
    }
    if (address.lpSockaddr->sa_family != AF_INET6) {
        // The IPv4 side has no such placeholder; an empty string is filtered by the caller
        return false;
    }

    const sockaddr_in6* address6 = reinterpret_cast<const sockaddr_in6*>(address.lpSockaddr);
    if (address6->sin6_addr.u.Word[0] != 0xc0fe
        || address6->sin6_addr.u.Word[1] != 0x0000
        || address6->sin6_addr.u.Word[2] != 0x0000
        || address6->sin6_addr.u.Word[3] != 0xffff) {
        return false;
    }

    // fec0:0:0:ffff:0:0:0:1 through ::3
    for (int index = 4; index < 7; index++) {
        if (address6->sin6_addr.u.Word[index] != 0x0000) {
            return false;
        }
    }

    return address6->sin6_addr.u.Word[7] >= 0x0100 && address6->sin6_addr.u.Word[7] <= 0x0300;
}

// True when any entry of this linked list is a DNS server that is not the placeholder above
bool HasRealDnsServer(PIP_ADAPTER_DNS_SERVER_ADDRESS pFirstDnsServer)
{
    PIP_ADAPTER_DNS_SERVER_ADDRESS pDnsServer = pFirstDnsServer;
    while (pDnsServer) {
        if (IsPlaceholderDnsAddress(pDnsServer->Address) == false) {
            return true;
        }
        pDnsServer = pDnsServer->Next;
    }
    return false;
}

// Windows XP and Server 2003 do not recognise GAA_FLAG_INCLUDE_GATEWAYS, and
// IP_ADAPTER_ADDRESSES there cannot carry gateway entries at all.
// IP_ADAPTER_INFO::GatewayList is the only IPv4 gateway source on those systems.
//
// IP_ADAPTER_INFO has no DNS field on any version, so the legacy query cannot see DNS at
// all. The second call below asks IP_ADAPTER_ADDRESSES instead, which does carry
// FirstDnsServerAddress on Windows XP and later, without asking for gateways.
//
// The *_LH layout is used for that second call because it is the one that keeps
// IP_ADAPTER_DNS_SERVER_ADDRESS_XP pointers and has the same shape as the XP layout for
// everything read here. Only the XP layout can be named directly when _WIN32_WINNT is
// below 0x0600, but naming _LH keeps this function readable next to HasThreat_Modern.
// Both branches read the flags for the adapter they already matched by AdapterName,
// so walking its DNS list is the only thing done with the layout.
bool HasThreat_Legacy(std::string windows_LUID, bool* hasGatewayResult, bool* hasDnsResult)
{
    IP_ADAPTER_INFO* pAdapterInfo = (IP_ADAPTER_INFO*)malloc(sizeof(IP_ADAPTER_INFO));
    if (pAdapterInfo == nullptr) {
        return false;
    }

    ULONG ulOutBufLen = sizeof(IP_ADAPTER_INFO);
    if (GetAdaptersInfo(pAdapterInfo, &ulOutBufLen) != ERROR_SUCCESS) {
        free(pAdapterInfo);
        pAdapterInfo = (IP_ADAPTER_INFO*)malloc(ulOutBufLen);
        if (pAdapterInfo == nullptr) {
            return false;
        }
    }

    DWORD dwRetVal = GetAdaptersInfo(pAdapterInfo, &ulOutBufLen);
    if (dwRetVal != ERROR_SUCCESS) {
        free(pAdapterInfo);
        return false;
    }

    bool hasGateway = false;
    PIP_ADAPTER_INFO pAdapter = pAdapterInfo;
    while (pAdapter) {
        if (windows_LUID == pAdapter->AdapterName) {
            // GatewayList is a linked list of IPv4 gateways.
            //
            // "No gateway" is not always an empty list, and its spelling differs:
            //   Windows XP / Server 2003 : one entry holding "0.0.0.0"  (verified on XP RTM)
            //   Windows Vista and later   : one entry holding ""        (verified on Windows 11)
            // Modern Windows can also report "0.0.0.0" for virtual adapters, VPNs
            // or an on-link default route, so both spellings are filtered on every
            // version instead of trusting the OS age to decide which one appears.
            PIP_ADDR_STRING pGateway = &(pAdapter->GatewayList);
            while (pGateway) {
                const char* address = pGateway->IpAddress.String;
                if (address[0] != '\0' && std::string(address) != "0.0.0.0") {
                    hasGateway = true;
                    break;
                }
                pGateway = pGateway->Next;
            }
            break;
        }
        pAdapter = pAdapter->Next;
    }

    free(pAdapterInfo);

    *hasGatewayResult = hasGateway;

    // The DNS half, from the query that actually carries DNS entries.
    // GAA_FLAG_INCLUDE_PREFIX is kept because the Vista layout needs it to be the one
    // picked, and AF_INET is enough: Windows XP has no IPv6 DNS server setting to read.
    const ULONG dnsFlags = GAA_FLAG_INCLUDE_PREFIX;
    const ULONG dnsFamily = AF_INET;

    ULONG dnsBufLen = 15000;
    const int MAX_TRIES = 3;
    PIP_ADAPTER_ADDRESSES_LH pAddresses = nullptr;
    DWORD dnsRetVal = ERROR_BUFFER_OVERFLOW;

    for (int iteration = 0; iteration < MAX_TRIES; iteration++) {
        pAddresses = (PIP_ADAPTER_ADDRESSES_LH)MALLOC(dnsBufLen);
        if (pAddresses == nullptr) {
            *hasDnsResult = false;
            return true;
        }

        dnsRetVal = GetAdaptersAddresses(dnsFamily, dnsFlags, nullptr, (PIP_ADAPTER_ADDRESSES)pAddresses, &dnsBufLen);
        if (dnsRetVal != ERROR_BUFFER_OVERFLOW) {
            break;
        }

        FREE(pAddresses);
        pAddresses = nullptr;
    }

    bool hasDns = false;
    if (dnsRetVal == NO_ERROR) {
        PIP_ADAPTER_ADDRESSES_LH pCurrAddresses = pAddresses;
        while (pCurrAddresses) {
            if (windows_LUID == pCurrAddresses->AdapterName) {
                // Any real entry means this adapter offers a DNS server, whatever handed it
                // over. The fec0:0:0:ffff:: placeholders are not a DNS server, see above.
                hasDns = HasRealDnsServer(pCurrAddresses->FirstDnsServerAddress);
                break;
            }
            pCurrAddresses = pCurrAddresses->Next;
        }
    }

    if (pAddresses) {
        FREE(pAddresses);
    }

    *hasDnsResult = hasDns;
    return true;
}

// Vista and later, IPv4 and IPv6 in one query.
// AF_UNSPEC is used on purpose: the gateway list carries SOCKET_ADDRESS entries
// whose sa_family distinguishes IPv4 from IPv6, so a Router Advertisement that
// installed an IPv6 default route shows up here as well. The DNS list works the same way,
// which is what makes an IPv6 DNS server from a Router Advertisement or DHCPv6 visible.
//
// The "_LH" (Vista layout) struct is named explicitly. When _WIN32_WINNT is below
// 0x0600, as it is for the Windows XP build, IP_ADAPTER_ADDRESSES aliases the XP
// layout, which has no FirstGatewayAddress member. Only Windows Vista and later
// reach this function, so the Vista layout is the correct one to read.
bool HasThreat_Modern(std::string windows_LUID, bool* hasGatewayResult, bool* hasDnsResult)
{
    const ULONG flags = GAA_FLAG_INCLUDE_PREFIX | GAA_FLAG_INCLUDE_GATEWAYS;
    const ULONG family = AF_UNSPEC;

    ULONG outBufLen = 15000;
    const int MAX_TRIES = 3;
    PIP_ADAPTER_ADDRESSES_LH pAddresses = nullptr;
    DWORD dwRetVal = ERROR_BUFFER_OVERFLOW;

    for (int iteration = 0; iteration < MAX_TRIES; iteration++) {
        pAddresses = (PIP_ADAPTER_ADDRESSES_LH)MALLOC(outBufLen);
        if (pAddresses == nullptr) {
            return false;
        }

        dwRetVal = GetAdaptersAddresses(family, flags, nullptr, (PIP_ADAPTER_ADDRESSES)pAddresses, &outBufLen);
        if (dwRetVal != ERROR_BUFFER_OVERFLOW) {
            break;
        }

        FREE(pAddresses);
        pAddresses = nullptr;
    }

    if (dwRetVal != NO_ERROR) {
        if (pAddresses) {
            FREE(pAddresses);
        }
        return false;
    }

    bool hasGateway = false;
    bool hasDns = false;
    PIP_ADAPTER_ADDRESSES_LH pCurrAddresses = pAddresses;
    while (pCurrAddresses) {
        if (windows_LUID == pCurrAddresses->AdapterName) {
            // Any entry here means this adapter owns a default route,
            // whether it came from DHCP, a manual setting or an RA.
            hasGateway = pCurrAddresses->FirstGatewayAddress != nullptr;
            // Any real entry here means this adapter offers a DNS server, again whatever
            // handed it over: DHCP, DHCPv6, an RA, or a manual setting.
            // The fec0:0:0:ffff:: placeholders are not a DNS server, see above.
            hasDns = HasRealDnsServer(pCurrAddresses->FirstDnsServerAddress);
            break;
        }
        pCurrAddresses = pCurrAddresses->Next;
    }

    FREE(pAddresses);

    *hasGatewayResult = hasGateway;
    *hasDnsResult = hasDns;
    return true;
}

void WindowsAPI_SRV::GetAdaptersAddressesResult::HasThreat()
{
    if (osMajorVersion < 6) {
        (void)HasThreat_Legacy(this->windows_LUID, &hasGateway, &hasDns);
    }
    else {
        (void)HasThreat_Modern(this->windows_LUID, &hasGateway, &hasDns);
    }

    this->hasThreat = hasGateway || hasDns;
}

bool WindowsAPI_SRV::GetAdaptersAddressesResult::Connect()
{
    if (connected) {
        return false;
    }

    connected = true;
    return true;
}

void WindowsAPI_SRV::GetAdaptersAddressesResult::Disconnect()
{
    connected = false;
}
