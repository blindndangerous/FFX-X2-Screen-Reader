#pragma once
#include "settings.hpp"
namespace ffx {
inline std::wstring airshipChoice(const wchar_t* label,unsigned index,unsigned count) {
    return std::wstring(label)+(count?menuIndex(index,count):L"");
}
void installAirshipDestinations();
void resetAirshipDestinations();
}
