// FFX-2 startup. FFX-2.exe has only the verified input and map load addresses
// in profile.hpp (ffx2Addresses) plus the FFX-2-only top menu addresses
// (ffx2OnlyAddresses), so it gets keyboard hotkeys, the speech settings menu,
// map load scopes and the top-level menu; see Docs/ffx2-addresses.md and
// Docs/gameArchitecture.md (FFX-2 status).
// Field page/choice capture additionally requires FFX2_EXPERIMENTAL_FIELD_TEXT=1.
// The Config submenu reader additionally requires FFX2_EXPERIMENTAL_CONFIG=1.
// The Items and Abilities list reader additionally requires FFX2_EXPERIMENTAL_LISTS=1.
// Field destinations, route speech, assisted movement and room names share FFX2_EXPERIMENTAL_NAVIGATION.
#include "x2_boot.hpp"
#include "runtime.hpp"
#include "events.hpp"
#include "log_capture.hpp"
#include "mod_menu.hpp"
#include "text_plan.hpp"
#include "ffx2_field_text.hpp"
#include "ffx2_config.hpp"
#include "ffx2_lists.hpp"
#include "ffx2_shop_reader.hpp"
#include "ffx2_battle.hpp"
#include "ffx2_save_reader.hpp"
#include "ffx2_nav.hpp"
#include "nav_audio.hpp"
#if FFX2_EXPERIMENTAL_NAVIGATION
#include "ffx2_lm.hpp"
#endif
#include <MinHook.h>
namespace ffx {
void announceFfx2Boot() {
    recordLog("FFX-2 boot: keyboard input, map load scopes and the top-level menu");
    if(!output(L"FFX-2 screen reader loaded. F8 opens accessibility settings.",false,"x2-boot"))
        recordLog("FFX-2 boot: startup line was not queued");
}
bool startFfx2Input(bool& initializedHooks) {
    if(MH_Initialize()!=MH_OK) { recordLog("FFX-2 input refused: MinHook unavailable"); return false; }
    initializedHooks=true;
    installTextPlans();
    const bool inputProbe=installFfx2Input();
    if(!inputProbe) recordLog("FFX-2 PInput probe unavailable");
    installFfx2LoadBoundaries();
    const bool topMenu=installFfx2TopMenu();
    const bool title=installFfx2Title();
    const bool fieldText=installFfx2FieldText();
    const bool config=installFfx2Config();
    const bool lists=installFfx2Lists();
    const bool shop=installFfx2Shop();
    const bool battle=installFfx2Battle();
    const bool save=installFfx2SaveReader();
#if FFX2_EXPERIMENTAL_NAVIGATION
    if(!installFfx2LastMission()) recordLog("FFX-2 Last Mission readers unavailable");
    const bool navigation=inputProbe && installFfx2Navigation();
    if(navigation) startNavAudio();
    if(!navigation) recordLog("FFX-2 field navigation unavailable");
#endif
    installFfx2ModMenu();
    if(!enableHooks()) { recordLog("FFX-2 input hooks failed to enable"); return false; }
    recordLog("FFX-2 input enabled: PInput::Update probe, DirectInput keyboard/pad, window messages; hotkeys F7, F8 and F11; map load scopes; top menu %s",topMenu?"read":"not hooked");
    recordLog("FFX-2 experimental field text %s",fieldText?"enabled":"disabled");
    recordLog("FFX-2 title reader %s",title?"enabled":"disabled");
    recordLog("FFX-2 experimental Config reader %s",config?"enabled":"disabled");
    recordLog("FFX-2 experimental list reader %s",lists?"enabled":"disabled");
    recordLog("FFX-2 experimental shop reader %s",shop?"enabled":"disabled");
    recordLog("FFX-2 experimental battle reader %s",battle?"enabled; static-only, unverified in game":"disabled");
    recordLog("FFX-2 experimental Save/Load reader %s",save?"enabled":"disabled");
#if FFX2_EXPERIMENTAL_NAVIGATION
    if(navigation) recordLog("FFX-2 experimental navigation reader enabled");
#endif
    return true;
}
}
