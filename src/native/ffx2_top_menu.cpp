// FFX-2 top-level menu helpers; see ffx2_top_menu.hpp.
#include "ffx2_top_menu.hpp"
#include "events.hpp"
#include "ffx2_text.hpp"

namespace ffx::ffx2menu {
namespace {
// English row captions drawn from the menu texture. The menu_txt records
// selected by 0x3790d0 have different wording for rows 7 and 8.
const wchar_t* const englishNames[]={
    L"Items", L"White Magic", L"Equip", L"Garment Grids", L"Abilities",
    L"Accessories", L"Dresspheres", L"Creature", L"Party Members", L"Config",
};

}

const wchar_t* topMenuItemName(unsigned id) {
    return id<sizeof englishNames/sizeof englishNames[0] ? englishNames[id] : nullptr;
}

bool focusedId(const TopMenuState& state, unsigned& id) {
    if(!state.count || state.count>TopMenuCapacity || state.cursor>=state.count) return false;
    id=state.ids[state.cursor];
    return true;
}

bool cursorMoved(const TopMenuState& before, const TopMenuState& after) {
    unsigned id=0;
    return before.count==after.count && before.cursor!=after.cursor && focusedId(after,id);
}

std::wstring topMenuSpeech(unsigned id, const std::string& helpUtf8) {
    const auto* name=topMenuItemName(id);
    return join({name?name:L"",ffx2text::menuLine(helpUtf8,false)},L". ");
}

}
