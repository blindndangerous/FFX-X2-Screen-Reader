#pragma once
#include "nav_browser.hpp"

namespace ffx {
namespace lm {
inline constexpr uint8_t PopupCode[]={0x55,0x8b,0xec,0x83,0xec,0x14,0x53,0x56,0x57};

// Static result printer 0x5f9a20. The two role blocks, damage kind and
// visibility still require a live comparison before any result is spoken.
struct Hit {int value;unsigned miss,kind;bool critical;uint32_t object;};
inline Hit unpackHit(uint32_t packed,uint32_t object) {
    const auto value=static_cast<int>(packed&0xffff)-static_cast<int>(packed&0x10000);
    return {value,(packed>>17)&3,(packed>>19)&7,(packed&(1u<<22))!=0,object};
}
}
bool installFfx2LastMission();
unsigned lmFloorVisit();
void installLmBrowserWorker();
void retireLmBrowser();
uintptr_t lmDungeon();
bool lmBrowserAvailable();
void submitLmBrowser(nav::BrowseAction action,bool adjacent=false);
void pumpLmBrowserName();
}
