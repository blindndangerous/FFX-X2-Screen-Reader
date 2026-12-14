#pragma once
#include <atomic>
#include <cstdint>

namespace ffx {
// Native field menus report the final row only while accepting input.
inline bool fieldFocusChanged(intptr_t inputPhase,intptr_t beforePhase,intptr_t phase,bool moved) {
    return phase==inputPhase && (beforePhase!=inputPhase || moved);
}

inline bool commandBarFocused(intptr_t phase,intptr_t row,intptr_t count,intptr_t state,bool changed) {
    return phase==5 && state>=0 && row>=0 && row<count && row<64 && changed;
}

inline constexpr wchar_t EquipmentSeparator[]=L": ";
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

// The native owner tracks the last successfully submitted row. A changed
// identity retires the previous row even if the next snapshot is not ready.
// Only the revision is read by the preparation and output workers.
struct FieldMenuFocus {
    FieldMenuVisit visit;
    unsigned row=0,id=0;
    std::uint64_t state=0;
    std::atomic<unsigned> revision{1};

    void leave(uintptr_t window) {
        if(visit.window && visit.window==window) {
            visit={};
            ++revision;
        }
    }
    bool changed(uintptr_t window,unsigned epoch,bool arrival,unsigned nextRow,unsigned nextId,
                 std::uint64_t nextState=0) {
        if(visit.current(window,epoch,arrival) && row==nextRow && id==nextId && state==nextState) return false;
        leave(visit.window);
        row=nextRow;id=nextId;state=nextState;
        return true;
    }
};
}
