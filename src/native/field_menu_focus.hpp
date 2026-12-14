#pragma once
#include <cstdint>

namespace ffx {
// Native field menus report the final row only while accepting input.
inline bool fieldFocusChanged(intptr_t inputPhase,intptr_t beforePhase,intptr_t phase,bool moved) {
    return phase==inputPhase && (beforePhase!=inputPhase || moved);
}

inline bool commandBarFocused(intptr_t phase,intptr_t row,intptr_t count,intptr_t state,bool changed) {
    return phase==5 && state>=0 && row>=0 && row<count && row<64 && changed;
}

inline constexpr wchar_t FieldUnavailable[]=L", unavailable";

// For callbacks that can already be interactive at the first observation.
// Native owner only. The window is an identity and is never dereferenced.
struct FieldMenuVisit {
    uintptr_t window=0;
    unsigned epoch=0;
    bool current(uintptr_t object,unsigned generation,bool arrival) const {
        return !arrival && window==object && epoch==generation;
    }
};
}
