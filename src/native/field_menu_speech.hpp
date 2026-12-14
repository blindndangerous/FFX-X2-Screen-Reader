#pragma once
#include "field_menu_focus.hpp"
#include "events.hpp"

namespace ffx {
// Preparation worker only. Slot and item use the same separator as FFX
// field_targets, including when the native label describes an empty slot.
inline std::wstring fieldListSpeech(std::wstring name,const std::wstring& help,
    bool hasQuantity,unsigned quantity,bool mpCost,bool hasProgress,unsigned currentAp,
    unsigned maxAp,bool mastered,const wchar_t* slot=nullptr,bool unavailable=false,bool learning=false) {
    if(name.empty()) return {};
    if(slot) name=std::wstring(slot)+EquipmentSeparator+name;
    if(hasQuantity) {
        name+=L", "+std::to_wstring(quantity);
        if(mpCost) name+=L" MP";
    }
    if(unavailable) name+=FieldUnavailable;
    std::wstring progress;
    if(hasProgress) progress=mastered?L"Master":std::to_wstring(currentAp)+L"/"+std::to_wstring(maxAp)+L" AP";
    return join({name,learning?L"Learning":L"",progress,help},L". ");
}
}
