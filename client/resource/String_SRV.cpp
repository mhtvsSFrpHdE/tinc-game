#include <boost/locale/encoding.hpp>
#include "String_SRV.h"
#include "windows.h"

#ifdef MISTAKE_STDSTR_CAST_BETWEEN_ANSI_UNICODE

std::wstring String_SRV::ForceToStdWstring()
{
    std::string input;
    return std::wstring(input.begin(), input.end());
}

std::string String_SRV::ForceToStdString()
{
    std::wstring input;
    return std::string(input.begin(), input.end());
}

#endif

std::wstring String_SRV::wstringFromUtf8(const std::string& utf8String)
{
    namespace cv = boost::locale::conv;
    auto result = cv::utf_to_utf<wchar_t, char>(utf8String);
    return result;
}

std::string String_SRV::wstringToUtf8(const std::wstring& utf16String)
{
    namespace cv = boost::locale::conv;
    auto result = cv::utf_to_utf<char, wchar_t>(utf16String);
    return result;
}

static const std::string ansiCharset = "CP" + std::to_string(GetACP());
std::wstring String_SRV::wstringFromAnsi(const std::string& ansiString)
{
    auto result = boost::locale::conv::to_utf<wchar_t>(ansiString, ansiCharset);
    return result;
}
