// Bevelle rail auto turn, game thread. The guide publishes the worker the
// current step heads for (bevelle_rail_plan.cpp). Each field input frame this
// file finds the enabled junction region the player stands in, reads its live
// arrow phase and start flag, and lets bevelleRailDecide choose the Confirm
// input. Every decision follows an observed native value; nothing is timed.
#include "bevelle_rail.hpp"
#include "pedestal.hpp"
#include "pedestal_rvas.hpp"
#include "utility_memory.hpp"
#include "navigation.hpp"
#include "navigation_observations.hpp"
#include "field_controls.hpp"
#include "auto_walk.hpp"
#include "atel_resources.hpp"
#include "settings.hpp"
#include "mod_menu.hpp"
#include "utilities.hpp"
#include "events.hpp"
#include "runtime.hpp"
#include "log_capture.hpp"
#include <cstring>
namespace ffx {
namespace {
BevelleRailObjective objective;
BevelleRailVisit visit;
// The field aggregator (0x471d10) rebuilds these words from device input each
// frame before this runs, as pedestal_input.cpp relies on, so an added bit
// lasts one frame and stopping needs no cleanup.
void addInput(unsigned rva,unsigned mask) {
    const auto bits=read<uint16_t>(address(rva));
    write<uint16_t>(address(rva),static_cast<uint16_t>(bits|mask));
}
void leave() {visit={};setBevelleRailAutoActive(false);}
// The enabled junction region (type 3, channel 8, entry 5) that holds the player.
unsigned junctionRegion(const UtilityScript& script,Point player) {
    for(unsigned local=40;local<=50;++local) {
        uintptr_t worker=0;
        if(!captureUtilityWorker(script,local,worker) || read<uint8_t>(read<uintptr_t>(worker))!=3) continue;
        const auto facts=captureNativeInteractionFacts(worker,EntryMask{});
        if(!(facts.channels&8) || facts.entries[3]!=5) continue;
        const auto zone=interactionZone(worker,8);
        if(zone.valid && inInteractionZone(zone,player)) return local;
    }
    return 0;
}
}
void updateBevelleRail() {
    if(!nativeGameThread()) return;
    if(!setting(Setting::AutoWalk) || !gameFocused() || scene || modMenuActive() || utilityConsoleActive() || inBattle()) {leave();return;}
    BevelleRailObjective latest;
    if(readBevelleRailObjective(latest)) objective=latest; // A torn read keeps the last complete objective.
    UtilityScript script;
    if(!objective.objective || objective.epoch!=generation() || !pedestalScript(7,script) ||
        script.chunk!=objective.chunk || script.allocationSerial!=objective.serial) {leave();return;}
    setBevelleRailAutoActive(true);
    const auto mask=pedestalConfirmMask();
    const auto local=junctionRegion(script,playerPosition());
    if(!mask || !local) {visit={};return;}
    BevelleRailFrame frame;frame.worker=local;frame.objective=objective.objective;frame.inputRevision=autoWalkInputRevision();
    int phase=-1,accepted=1;
    const auto binding=bevelleRailPhaseBinding(local);
    if((binding && !captureUtilityValue(script,binding,1,0,phase)) ||
        !captureUtilityValue(script,local==40?0x0c000014:0x0c00002c,1,0,accepted)) {visit={};return;}
    frame.phase=phase;frame.accepted=accepted!=0;
    // At a hub, the lower-rail junction this objective turns at sets the departure.
    unsigned lower=0;
    if(local>=45 && local<=47) for(unsigned j=48;j<=50 && !lower;++j) if(bevelleRailWanted(j,objective.objective)>=0) lower=j;
    if(lower && !captureUtilityValue(script,bevelleRailPhaseBinding(lower),1,0,frame.lowerPhase)) {visit={};return;}
    unsigned visibleSlots=0;
    frame.message=nativeVisibleMessageText(&visibleSlots);
    frame.promptOwned=visibleSlots==1 && nav::bevelleRailPromptOwner(script.chunk,script.allocationSerial)==local;
    const bool announced=visit.announced;
    const auto input=bevelleRailDecide(visit,frame);
    if(input==BevelleRailInput::None) return;
    if(!announced && visit.worker==local) {
        visit.announced=true;
        const auto cue=bevelleRailCue(local,objective.objective);
        if(!cue.empty()) output(cue,false,"bevelle-rail");
        recordLog("bevelle rail auto confirm W%u phase %d objective W%u",local,phase,objective.objective);
    }
    if(input==BevelleRailInput::Press && lower)
        recordLog("bevelle rail hub W%u departs: W%u value %d changed %u frames ago, hub phase %u frames in",
            local,lower,frame.lowerPhase,visit.lowerAge,visit.wantedAge);
    addInput(pedestal_rva::Held,mask);
    if(input==BevelleRailInput::Press) addInput(pedestal_rva::Pressed,mask);
}
}
