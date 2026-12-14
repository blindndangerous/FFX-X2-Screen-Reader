#pragma once

#include <cstdint>
#include <string>

namespace ffx {
inline std::wstring resourcePairText(bool mp,int64_t current,int64_t maximum) {
    return (mp?L"MP ":L"HP ")+std::to_wstring(current)+L"/"+std::to_wstring(maximum);
}

// A zero level and a negative current HP omit unchanged parts of a status update.
inline std::wstring vitalChangeText(int level,int current,int maximum) {
    std::wstring line;
    if(level) line=L"Level "+std::to_wstring(level);
    if(current>=0) {
        if(!line.empty()) line+=L". ";
        line+=resourcePairText(false,current,maximum);
    }
    return line;
}
}
