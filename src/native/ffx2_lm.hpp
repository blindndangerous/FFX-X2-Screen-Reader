#pragma once
#include "nav_browser.hpp"

namespace ffx {
bool installFfx2LastMission();
unsigned lmFloorVisit();
void installLmBrowserWorker();
void retireLmBrowser();
uintptr_t lmDungeon();
bool lmBrowserAvailable();
void submitLmBrowser(nav::BrowseAction action);
void pumpLmBrowserName();
}
