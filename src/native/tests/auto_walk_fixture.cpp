#include <atomic>
// Synthetic owner/input events only; never launches or connects to the game.
#include "../auto_walk.hpp"
#include "../log_capture.hpp"
#include "../pedestal_approach.hpp"
#include "../pedestal.hpp"
#include "../nav_audio.hpp"
#include "../movement_keys.hpp"
#include "../settings.hpp"
#include "../dev_focus.hpp"
#include "../text_plan.hpp"
#include "../field_controls.hpp"
#include "../speech_domains.hpp"
#include "ready_speech_adapter.hpp"
#include <map>
#include <cstdio>
#include <cstdlib>
#include <cstring>
namespace ffx {
std::atomic<int> scene{0};
uint64_t clockValue=1000;
unsigned epoch=1,replans=0;
GameFocusState focus=GameFocusState::Game;
bool battle=false,menu=false,console=false,known=true,enabled=true,camera=true;
bool swimmingHud=false,hudPending=false;
bool depthActive=true,padOwned=false;
bool nativeOwner=true;
bool nativeGameThread() { return nativeOwner; }
bool stopDuringLegRead=false;
bool resourcesReady=true;
bool nativeReaderResourcesReady() noexcept { return resourcesReady; }
bool controllerOwned() { return padOwned; }
bool swimmingGoalActive(const NativeRouteTarget&) { return depthActive; }
int dialogue=0;
Point player,forward{0,0,1};
NavLeg leg;
uintptr_t memory=0;
std::map<unsigned,Handler> hooks;
std::vector<std::wstring> speech;
bool lastInterrupt=false;
uint64_t autoWalkClock() { return clockValue; }
int __cdecl mode() { return dialogue; }
void __cdecl caption(unsigned id,char* out,unsigned size) {
    const char* names[]={"Move Up","Move Left","Move Down","Move Right"};
    strcpy_s(out,size,id>=632 && id<636?names[id-632]:"Other");
}
uintptr_t address(unsigned rva) {
    if(rva==0x46c840) return reinterpret_cast<uintptr_t>(mode);
    if(rva==0x2414a0) return reinterpret_cast<uintptr_t>(caption);
    return memory+rva;
}
bool copy(uintptr_t p,void* out,size_t size) {
    __try { memcpy(out,reinterpret_cast<void*>(p),size); return true; } __except(1) { return false; }
}
std::wstring ascii(uintptr_t p,size_t) { auto s=reinterpret_cast<const char*>(p); return std::wstring(s,s+strlen(s)); }
bool hook(unsigned rva,Handler enter,Handler leave) { hooks[rva]=enter?enter:leave; return true; }
FieldControlsSnapshot fieldControlsForSource(unsigned slot,uintptr_t source) {
    FieldControlsSnapshot s;s.slot=slot;s.source=source;s.candidate=swimmingHud;return s;
}
FieldControlsClassification classifyFieldControls(const FieldControlsSnapshot&) {
    return hudPending?FieldControlsClassification::Pending:swimmingHud?FieldControlsClassification::Nonblocking:FieldControlsClassification::Blocking;
}
GameFocusState gameFocusState() {return focus;}
bool gameFocused() {return focus==GameFocusState::Game;}
bool inBattle() {
    if(!nativeOwner) {std::fprintf(stderr,"FAIL: worker read the native battle flag\n");std::exit(1);}
    return battle;
}
bool modMenuActive() { return menu; }
bool utilityConsoleActive() { return console; }
bool consent=false;
PedestalNavigationState fixturePush{};
PedestalNavigationState capturePedestalNavigationState() {return fixturePush;}
#ifndef FFX_NAV_CUES_INTEGRATION_TEST
void cancelPedestal() {fixturePush={};}
#endif
bool exitSignal=false;
bool navigationExitCallback(const Event&,int) {return exitSignal;}
#ifndef FFX_NAV_CUES_INTEGRATION_TEST
bool crossedExitBoundary(const InteractionShape&,Point,Point) {return false;}
#endif
bool pedestalConsentKey(unsigned scan) { return consent && scan==0x1c; }
bool pedestalConsentVk(unsigned vk) { return consent && vk==VK_RETURN; }
uint64_t pedestalConsentButtons() { return consent?pad::bit(pad::South):0; }
bool pedestalSawMovement=false;
void pedestalKeyboardInput(const uint8_t* keys) {if(keys[0xd0]&0x80) pedestalSawMovement=true;}
void pedestalControllerInput(const pad::State&) {}
bool fixtureContactSteering=false;
bool pedestalWalkLeg(NavLeg& next,Point pose) {
    if(fixtureContactSteering) {next.start=pose;next.goal=next.final=pedestalContactGoal(next.target,pose);}
    return false;
}
bool pedestalAssistanceActive() {return fixturePush.armed;}
bool pedestalEntranceApproach(const NativeRouteTarget&) {return false;}
bool pedestalOwnsWalkStop(const NativeRouteTarget&,const char*) {return false;}
void pedestalPlayerInput(unsigned vk) {if(vk==VK_DOWN) pedestalSawMovement=true;}
int setting(Setting s) { return s==Setting::Speech || (s==Setting::AutoWalk && enabled); }
unsigned generation() { return epoch; }
Point playerPosition() { return player; }
#ifndef FFX_NAV_CUES_INTEGRATION_TEST
double distanceXZ(Point a,Point b) { return std::hypot(a.x-b.x,a.z-b.z); }
#endif
bool relativeBearing(Point delta,double& pan,double& front) {
    const auto length=std::hypot(delta.x,delta.z);
    pan=length?(delta.x*forward.z-delta.z*forward.x)/length:0;
    front=length?(delta.x*forward.x+delta.z*forward.z)/length:1;
    return camera;
}
namespace nav { bool settlePanelScripts() { return true; } }
#ifndef FFX_NAV_CUES_INTEGRATION_TEST
bool navLeg(NavLeg& result) { if(stopDuringLegRead) {stopDuringLegRead=false;nativeOwner=false;stopAutoWalk();nativeOwner=true;} result=leg;result.pendingCollision=result.collisionSerial!=navCollisionSerial(); return known; }
void resetNavAudio() {}
void clearNavRoute() { known=false; }
void refreshNavCollision() { ++replans; }
#endif
bool output(const std::wstring& text,bool interrupt,const char* producer) {
    if(menu && !speechq::modProducer(producer)) return false;
    lastInterrupt=interrupt;speech.push_back(text);return true;
}
#include "auto_walk_text_plan.inc"
unsigned faceCalls=0;
bool faceResult=true;
const char* faceReason="outside zone";
std::string arrivalRejectionLog,arrivalOutsideLog;
void captureArrivalRejection(const LogCapture& packet) noexcept {
    const bool outside=std::strncmp(packet.format.data(),"auto walk arrival outside:",26)==0;
    if(!outside && std::strncmp(packet.format.data(),"auto walk arrival rejected:",27)!=0) return;
    char text[1024]{};
    packet.formatter(packet,text,sizeof(text));
    (outside?arrivalOutsideLog:arrivalRejectionLog)=text;
}
bool faceNavigationTarget(const NativeRouteTarget&) { ++faceCalls; return faceResult; }
const char* faceNavigationTargetReason(const NativeRouteTarget&) {++faceCalls;return faceResult?nullptr:faceReason;}
#ifndef FFX_NAV_CUES_INTEGRATION_TEST
double signedZoneEdgeDistanceXZ(const InteractionShape&,Point) {return -.5;}
bool inInteractionZone(const NativeInteractionZone& zone,Point p) {
    return zone.valid && zone.talk && distanceXZ(p,zone.center)<=zone.range;
}
#endif
void log(const char*,...) {}
}
using namespace ffx;
unsigned resumes=0;std::wstring resumedName;
bool onResume(const NativeRouteTarget& target) {++resumes;resumedName=target.name.data();return true;}
// Resume assertions use native updates without advancing the synthetic clock.
void frames(unsigned count) {for(unsigned i=0;i<count;++i) updateAutoWalk();}
void check(bool value,const char* reason) { if(!value) { std::fprintf(stderr,"FAIL: %s\n",reason); std::exit(1); } }
std::array<uint8_t,256> keyboard() { std::array<uint8_t,256> keys{}; autoWalkKeyboard(keys.data()); return keys; }
void begin(Point destination={0,0,100}) {
    navRouteStopReported=false;
    stopAutoWalk(); player={}; forward={0,0,1}; known=camera=enabled=true;focus=GameFocusState::Game;
    menu=console=battle=false;resourcesReady=true; scene=dialogue=0; clockValue+=1000;
    *reinterpret_cast<uintptr_t*>(address(0xf26ae8))=address(0x1000000);
    *reinterpret_cast<uint8_t*>(address(0x1000000))=2;
    *reinterpret_cast<uintptr_t*>(address(0xf00740))=address(0x1001000);
    leg={player,destination,destination,{},epoch,false};
    check(wcscpy_s(leg.target.name.data(),leg.target.name.size(),L"Save Sphere")==0,"bounded route target name");
    startAutoWalk();
}
#include "auto_walk_r44b_cases.inc"
#include "auto_walk_r45_cases.inc"
#include "auto_walk_r47_cases.inc"
#include "auto_walk_r48_cases.inc"
int main() {
    memory=reinterpret_cast<uintptr_t>(VirtualAlloc(nullptr,0x2100000,MEM_COMMIT|MEM_RESERVE,PAGE_READWRITE));
    check(memory!=0,"isolated native keyboard configuration");
    installAutoWalk();
    r48WalkCases();r48StartCases();if(GetEnvironmentVariableA("R48_CASE",nullptr,0)) return 0;
    r47WalkCases();if(GetEnvironmentVariableA("R47_CASE",nullptr,0)) return 0;
    r45WalkCases();if(GetEnvironmentVariableA("R45_CASE",nullptr,0)) return 0;
    // A route can be republished between intent qualification and the first
    // steering poll. No overlapping copy is allowed to drive the player.
    begin();stopAutoWalk();speech.clear();leg.target.pushControl=4;
    const auto approved=leg;
    leg.pendingObservation=true;
    startAutoWalk(approved,true);
    check(autoWalkActive() && speech.size()==1 && !keyboard()[0xc8],
        "approved pedestal walk starts once but cannot steer on a pending publication");
    updateAutoWalk();check(autoWalkActive() && !keyboard()[0xc8],"a second overlap cannot move or cancel the walk");
    leg.pendingObservation=false;updateAutoWalk();
    check(keyboard()[0xc8] && speech.size()==1,"first fresh leg steers without another command");
    stopAutoWalk();speech.clear();
    dialogue=1;startAutoWalk(approved,true);
    check(!autoWalkActive() && !keyboard()[0xc8] && speech.size()==1 && speech.back().find(L"dialogue")!=std::wstring::npos,
        "a dialogue taking control after approval explains the refused start");
    dialogue=0;speech.clear();
    auto stale=approved;++stale.collisionSerial;
    startAutoWalk(stale,true);
    check(!autoWalkActive() && speech.size()==1,"a changed collision invalidates an approved start");
    speech.clear();
    begin();stopAutoWalk();fixturePush.armed=true;leg.pendingCollision=true;speech.clear();startAutoWalk(leg,true);
    check(!autoWalkActive() && !fixturePush.armed && speech.size()==1 &&
        speech.back()==L"Auto walk unavailable: the route changed. Request the path again.",
        "a refused start clears idle consent and gives the next action");
    Event loss;
    const auto exitWalk=[] {begin();stopAutoWalk();leg.target.fieldExit=true;startAutoWalk();speech.clear();};
    exitWalk();hooks.at(0x471980)(loss);
    // A map request can follow in the same field update, so the fork defers
    // the cue to the next update; the unmatched check below hears it.
    check(!autoWalkActive() && !keyboard()[0xc8] && speech.empty(),
        "an unverified exit takeover releases steering and defers its explanation");
    exitWalk();exitSignal=true;hooks.at(0x471980)(loss);exitSignal=false;frames(2);
    check(!autoWalkActive() && speech.empty(),"a matching script exit is silent without a map request");
    exitWalk();hooks.at(0x471980)(loss);frames(2);
    check(speech.size()==1 && speech.back()==L"Auto walk stopped: player control disabled","unmatched takeover speaks once on the next update");
    begin();player=leg.final;speech.clear();hooks.at(0x471980)(loss);frames(2);
    check(!autoWalkActive() && speech.empty(),"an event at the last point owns its message");
    // Recorded timeout position and the on-axis approach for a pedestal at (34, 12).
    begin({34,39.99,3.8});stopAutoWalk();player=leg.start={27.01,39.99,1.32};
    leg.target.pushControl=4;auto& ice=leg.target.zone;
    ice.valid=true;ice.shape=3;ice.center={34,39.99,3.2};ice.width=1;ice.depth=.6;
    startAutoWalk();
    check(keyboard()[0xcd] && !keyboard()[0xc8],"Macalania final leg aims inside the stand");
    player.x+=.4;clockValue+=33;updateAutoWalk();
    check(autoWalkActive() && !keyboard()[0xcd],"a digital step releases movement before coasting through the stand");
    player.x+=.2;clockValue+=33;updateAutoWalk();
    check(!keyboard()[0xcd],"a moving pose cannot start the next step");
    clockValue+=33;updateAutoWalk();
    check(keyboard()[0xcd],"a resting pose starts the next step");
    stopAutoWalk();speech.clear();
    begin();speech.clear();Event stopEvent;hooks.at(0x4b8980)(stopEvent);updateAutoWalk();
    check(speech.size()==1 && speech.back()==L"Auto walk stopped: dialogue" && !lastInterrupt,"dialogue stop speaks its reason once without interrupting");
    begin();speech.clear();battle=true;hooks.at(0x4b8980)(stopEvent);updateAutoWalk();
    check(!autoWalkActive() && autoWalkResumePending() && speech.size()==1 && speech.front()==L"Auto walk stopped: battle started" && !lastInterrupt,
        "dialogue opening during a confirmed battle reports the battle once and preserves resume");
    begin();speech.clear();player={100,0,0};updateAutoWalk();updateAutoWalk();
    check(speech.size()==1 && speech.back()==L"Auto walk stopped: player relocated","relocation stop speaks once");
    begin();speech.clear();++epoch;updateAutoWalk();updateAutoWalk();
    check(speech.size()==1 && speech.back()==L"Auto walk stopped: map changed","a map transition reports the stop without stale destination data");
    for(bool onNative:{true,false}) {
        begin();speech.clear();nativeOwner=onNative;stopAutoWalk();stopAutoWalk();nativeOwner=true;updateAutoWalk();
        check(speech.size()==1 && speech.back()==L"Auto walk stopped: cancelled","explicit cancellation announces once on either owner");
        begin();speech.clear();nativeOwner=onNative;suspendAutoWalk();nativeOwner=true;updateAutoWalk();
        check(speech.size()==1 && speech.back()==L"Auto walk stopped: field reset","field reset announces once on either owner");
        begin();speech.clear();nativeOwner=onNative;releaseAutoWalk();nativeOwner=true;updateAutoWalk();
        check(speech.size()==1 && speech.back()==L"Auto walk stopped: route lost","route retirement reports an unclaimed loss");
        begin();speech.clear();check(claimNavRouteStopSpeech(),"route worker claims the reason");
        nativeOwner=onNative;releaseAutoWalk();nativeOwner=true;updateAutoWalk();
        check(speech.empty() && !autoWalkActive(),"route retirement cannot duplicate a claimed loss");
    }
    begin();speech.clear();startAutoWalk();
    check(speech.size()==2 && speech.front()==L"Auto walk stopped: new route" && autoWalkActive(),"replacement has one stop reason and one new start");
    // Backslash during a walk stops it and says so, without reading or restarting the route.
    begin();speech.clear();check(toggleAutoWalkOff(),"Backslash during a walk is taken as the stop toggle");updateAutoWalk();updateAutoWalk();
    check(!autoWalkActive() && !keyboard()[0xc8] && speech.size()==1 && speech.back()==L"Auto walk stopped: cancelled","the toggle reports cancellation exactly once");
    begin();stopAutoWalk();speech.clear();leg.target.pushControl=4;
    startAutoWalk(false);
    check(autoWalkActive() && speech.empty(),"a held stand correction still walks without a duplicate start");
    const auto beforePush=autoWalkInputRevision();handoffAutoWalk("pedestal handoff");
    check(!autoWalkActive() && speech.empty() && autoWalkInputRevision()!=beforePush,
        "handing movement to the held push fences stale input without announcing cancellation");
    speech.clear();check(!toggleAutoWalkOff() && speech.empty(),"with no walk active Backslash keeps its route command");
    // Round 40, Kilika step 12. Replay the Backslash press and fresh input
    // buffers past the reported stop. Never feed injected steering back as input.
    begin();speech.clear();
    const auto routeRevision=autoWalkInputRevision();
    autoWalkPlayerInput(VK_OEM_5);
    for(unsigned i=0;i<75;++i) {
        std::array<uint8_t,256> physical{};if(i==0) physical[0x2b]=0x80;
        pad::State neutral{};autoWalkKeyboard(physical.data());autoWalkController(neutral);
        clockValue+=33;player.z+=.5;updateAutoWalk();
    }
    check(autoWalkActive() && speech.empty() && autoWalkInputRevision()==routeRevision,
        "Backslash and fresh neutral input do not cancel a moving walk after 2.2 seconds");
    std::array<uint8_t,256> takeover{};takeover[0xcb]=0x80;autoWalkKeyboard(takeover.data());updateAutoWalk();updateAutoWalk();
    check(!autoWalkActive() && speech.size()==1 && speech.back()==L"Auto walk stopped: player input",
        "a real movement press after the neutral interval cancels once");
    begin();speech.clear();autoWalkPlayerInput(VK_ESCAPE);updateAutoWalk();
    check(!autoWalkActive() && speech.size()==1 && speech.back()==L"Auto walk stopped: player input","manual input announces its cancellation");
    begin();speech.clear();known=false;updateAutoWalk();updateAutoWalk();
    check(speech.size()==1 && speech.back()==L"Auto walk stopped: route lost" && !claimNavRouteStopSpeech(),"unavailable route speaks one specific stop and claims worker retirement feedback");
    stopAutoWalk(); check(!autoWalkActive(),"manual revision checks start with autowalk stopped");
    auto revision=autoWalkInputRevision(); std::array<uint8_t,256> manualKeys{}; manualKeys[0x11]=0x80;
    autoWalkKeyboard(manualKeys.data());
    check(autoWalkInputRevision()==revision+1,"physical W press increments stopped autowalk input revision");
    stopAutoWalk(); check(!autoWalkActive(),"manual revision checks remain stopped after keyboard input");
    revision=autoWalkInputRevision(); pad::State manualPad; manualPad.lx=6000; autoWalkController(manualPad);
    check(autoWalkInputRevision()==revision+1,"manual controller stick increments stopped autowalk input revision");
    stopAutoWalk(); check(!autoWalkActive(),"empty-poll revision check starts stopped");
    revision=autoWalkInputRevision(); manualKeys={}; autoWalkKeyboard(manualKeys.data()); manualPad={}; autoWalkController(manualPad);
    check(autoWalkInputRevision()==revision,"empty keyboard and controller polls leave input revision unchanged");
    menu=true; manualKeys={}; manualKeys[0x1c]=0x80; autoWalkKeyboard(manualKeys.data()); menu=false;
    revision=autoWalkInputRevision(); autoWalkKeyboard(manualKeys.data());
    check(autoWalkInputRevision()==revision && manualKeys[0x1c]==0x80,"Enter still held from a mod menu row does not count as player input and stays in the key buffer");
    manualKeys={}; autoWalkKeyboard(manualKeys.data()); manualKeys[0x1c]=0x80; autoWalkKeyboard(manualKeys.data());
    check(autoWalkInputRevision()==revision+1,"a fresh Enter press after the menu closes counts as player input");
    stopAutoWalk();
    begin(); check(keyboard()[0xc8]==0x80,"Backslash route injects FFX forward key");
    navCollisionRevision.fetch_add(1);
    check(!keyboard()[0xc8] && autoWalkActive(),"gate change withholds stale mask in the same keyboard poll");
    pad::State pendingPad;pendingPad.lx=2000;autoWalkController(pendingPad);
    check(pendingPad.lx==2000 && !pendingPad.ly,"pending collision preserves original small controller input");
    clockValue+=10;updateAutoWalk();check(autoWalkActive() && !keyboard()[0xc8],"collision rebuild pauses without blocking or retiring route");
    leg.collisionSerial=navCollisionSerial();leg.goal=leg.final={100,0,0};clockValue+=10;updateAutoWalk();
    check(autoWalkActive() && keyboard()[0xcd]==0x80 && !keyboard()[0xc8],"fresh gate detour resumes same route in new direction");
    begin();navCollisionRevision.fetch_add(1);clockValue+=10;updateAutoWalk();clockValue+=601;updateAutoWalk();
    check(!autoWalkActive() && !keyboard()[0xc8],"unavailable collision rebuild stops after bounded recovery");
    begin();
    forward={1,0,0}; clockValue+=300; updateAutoWalk(); check(keyboard()[0xcb]==0x80,"camera-relative left steering after camera turns");
    begin(); std::array<uint8_t,256> keys{}; keys[0xcd]=0x80; autoWalkKeyboard(keys.data());
    check(keys[0xcd]==0x80 && !keys[0xc8],"same-poll manual movement wins without an extra auto key");
    updateAutoWalk(); check(!keyboard()[0xc8],"manual cancellation never resumes itself");
    // Screen-reader modifiers: Insert 0xD2, Numpad Insert/0 0x52, Caps Lock 0x3A.
    begin(); pedestalSawMovement=false; keys={}; keys[0xd2]=keys[0xd0]=0x80; autoWalkKeyboard(keys.data());
    check(!pedestalSawMovement,"reader-owned Down never reaches pedestal assistance");
    begin(); pedestalSawMovement=false; autoWalkReaderModifier(true); autoWalkPlayerInput(VK_DOWN); autoWalkReaderModifier(false);
    check(!pedestalSawMovement,"reader-owned window Down never reaches pedestal assistance");
    begin();autoWalkReaderHook(true);keys={};keys[0x01]=0x80;autoWalkKeyboard(keys.data());
    check(autoWalkActive() && !keys[0x01],"hook-only Insert or Caps Lock protects Escape and strips native input");
    autoWalkReaderModifier(false);autoWalkPlayerInput(VK_ESCAPE);updateAutoWalk();
    check(autoWalkActive(),"hook-only modifier also protects the window message path");
    autoWalkReaderHook(false);keys={};autoWalkKeyboard(keys.data());keys[0x01]=0x80;autoWalkKeyboard(keys.data());
    check(!autoWalkActive(),"fresh Escape after modifier release cancels");
    begin(); keys={}; keys[0xd2]=0x80; keys[0xd0]=0x80; autoWalkKeyboard(keys.data());
    check(autoWalkActive() && !keys[0xd0] && keys[0xc8]==0x80,"Insert+Down reader command neither cancels nor steers auto walk");
    keys={}; keys[0xd0]=0x80; autoWalkKeyboard(keys.data());
    check(autoWalkActive() && !keys[0xd0],"reader-owned Down stays exempt after Insert is released first");
    keyboard(); keys={}; keys[0xd0]=0x80; autoWalkKeyboard(keys.data());
    check(!autoWalkActive() && keys[0xd0]==0x80,"a fresh Down press without a reader modifier still cancels");
    begin(); keys={}; keys[0x3a]=0x80; keys[0x1c]=0x80; autoWalkKeyboard(keys.data());
    check(autoWalkActive() && !keys[0x1c],"Caps Lock+Enter reader command does not cancel");
    begin(); keys={}; keys[0x52]=0x80; keys[0xc8]=0x80; keys[0x01]=0x80; autoWalkKeyboard(keys.data());
    check(autoWalkActive() && !keys[0x01],"Numpad Insert+Up+Escape reader command does not cancel");
    keyboard(); updateAutoWalk(); check(autoWalkActive(),"reader command leaves the walk running on the next tick");
    begin(); autoWalkReaderModifier(true); autoWalkPlayerInput(VK_DOWN); autoWalkPlayerInput(VK_RETURN); updateAutoWalk();
    check(autoWalkActive(),"message-path arrow and Enter with a reader modifier held do not cancel");
    autoWalkReaderModifier(false); autoWalkPlayerInput(VK_DOWN); updateAutoWalk();
    check(!autoWalkActive(),"message-path arrow without a reader modifier still cancels");
    stopAutoWalk(); keyboard(); revision=autoWalkInputRevision(); keys={}; keys[0xd2]=0x80; keys[0x11]=0x80; autoWalkKeyboard(keys.data());
    check(autoWalkInputRevision()==revision && keys[0x11]==0x80,"stopped reader command is not counted as manual movement and is left to the game");
    keys={}; autoWalkKeyboard(keys.data());
    begin(); pad::State state; autoWalkController(state); check(state.ly==24000 && !state.lx,"physical controller receives forward left-stick input");
    state={}; state.lx=18000; autoWalkController(state); check(state.lx==18000 && !state.ly,"manual stick remains intact and cancels auto walk");
    begin(); clockValue+=251; check(!keyboard()[0xc8],"stale input expires after 250 ms");
    clockValue+=400; updateAutoWalk(); check(!keyboard()[0xc8],"interrupted field event cancels instead of resuming");
    begin({0,0,5}); leg.target.zone.talk=true; leg.target.zone.obstacleRadius=6;
    updateAutoWalk(); check(autoWalkActive() && keyboard()[0xc8],"obstacle-radius approach moves on its first update");
    updateAutoWalk(); check(keyboard()[0xc8]==0x80,"obstacle radius alone keeps movement held on the next update");
    leg.pendingObservation=true;updateAutoWalk();
    check(autoWalkActive() && !keyboard()[0xc8],"pending route observation releases movement");
    leg.pendingObservation=false;updateAutoWalk();check(keyboard()[0xc8],"a fresh route observation resumes continuous movement");
    begin({0,0,5}); leg.target.zone.talk=true; leg.target.zone.preciseTalk=true;
    updateAutoWalk();check(keyboard()[0xc8]==0x80,"door recess moves on the first final-approach update");
    updateAutoWalk();check(keyboard()[0xc8]==0x80,"door recess without a socket approach keeps movement held");
    for(double face:{1.0,-1.0}) {
        begin({0,0,5}); leg.target.zone.talk=true; leg.target.zone.preciseTalk=true; leg.target.zone.approach.x=face;
        for(unsigned frame=0;frame<4;++frame) {
            updateAutoWalk();updateAutoWalk();
            check(autoWalkActive() && keyboard()[0xc8]==0x80,"either socket face keeps movement through consecutive updates before input polling");
            pad::State socketPad;autoWalkController(socketPad);
            check(socketPad.ly==24000,"socket approach also retains controller movement");
        }
    }
    // Live Djose 2026-11-28: a held run coasted past the socket faces and the
    // gap switch box. Near a precise talk target, each press lasts until the
    // pose moves, and the next one waits until the pose is at rest.
    for(double face:{1.0,-1.0,0.0}) {
        begin({0,0,5}); leg.target.zone.talk=true; leg.target.zone.preciseTalk=true; leg.target.zone.approach.x=face;
        updateAutoWalk();check(keyboard()[0xc8]==0x80,"precise approach press starts held");
        player={0,0,.2};clockValue+=33;updateAutoWalk();
        check(keyboard()[0xc8]==0x80,"precise approach press holds until the pose has moved");
        player={0,0,.5};clockValue+=33;updateAutoWalk();
        check(autoWalkActive() && !keyboard()[0xc8],"precise approach releases after the pose moves");
        player={0,0,.9};clockValue+=33;updateAutoWalk();
        check(autoWalkActive() && !keyboard()[0xc8],"precise approach stays released while the player coasts");
        clockValue+=33;updateAutoWalk();
        check(keyboard()[0xc8]==0x80,"precise approach presses again once the pose rests");
        clockValue+=33;updateAutoWalk();
        check(keyboard()[0xc8]==0x80,"a resting press is not dropped before it moves the player");
    }
    begin({0,0,50}); leg.target.zone.talk=true; leg.target.zone.preciseTalk=true; leg.target.zone.approach.x=1;
    updateAutoWalk();player={0,0,1};clockValue+=33;updateAutoWalk();
    check(keyboard()[0xc8]==0x80,"precise approach keeps running outside 12 units");
    begin({0,0,5}); leg.target.zone.talk=true; leg.target.zone.obstacleRadius=6;
    updateAutoWalk();player={0,0,1};clockValue+=33;updateAutoWalk();
    check(keyboard()[0xc8]==0x80,"talk zone without a precise target keeps running after movement");
    begin({0,0,50}); leg.target.zone.talk=true; leg.target.zone.obstacleRadius=6;
    updateAutoWalk(); check(keyboard()[0xc8]==0x80,"distant socket face keeps running");
    begin({0,0,5}); leg.target.zone.talk=true; leg.target.zone.obstacleRadius=6; leg.goal={0,0,2};
    updateAutoWalk(); check(keyboard()[0xc8]==0x80,"socket face ring leg keeps running");
    // Live Kilika step 15: the run round the pedestal touched its body twice
    // and crossed the push lane without resting. A ring leg beside a contact
    // pedestal steps in taps; the same leg farther out still runs.
    for(const double body:{12.0,40.0}) {
        begin({0,0,30}); leg.target.pushControl=1; leg.goal={0,0,10};
        auto& ring=leg.target.zone; ring.valid=true; ring.shape=1; ring.contactRadius=7; ring.center={body,0,0};
        updateAutoWalk();check(keyboard()[0xc8]==0x80,"contact pedestal ring leg starts held");
        player={0,0,.5};clockValue+=33;updateAutoWalk();
        check(autoWalkActive() && (keyboard()[0xc8]==0x80)==(body>20),body>20?"a ring leg away from the contact pedestal keeps running":"a ring leg beside the contact pedestal releases after the pose moves");
    }
    // A direct west approach can end on the edge of the W42 window.
    // From its extended line, steer inward to the centre, away from the corner.
    for(const double sign:{1.0,-1.0}) {
        begin({sign*6,0,1});leg.target.pushControl=3;
        auto& stand=leg.target.zone;stand.valid=true;stand.shape=3;stand.center={sign*7,0,2};
        player={sign*6,0,1.8};updateAutoWalk();
        check(keyboard()[sign>0?0xcd:0xcb] && !keyboard()[0xd0],"final push approach steers inside the side window");
    }
    begin({0,0,5}); leg.target.pushControl=3;
    updateAutoWalk();
    check(autoWalkActive() && keyboard()[0xc8],"Djose approach moves on the first final-leg update without held consent");
    updateAutoWalk();check(keyboard()[0xc8]==0x80,"Djose push stand keeps movement held on the next final-leg update");
    known=false;updateAutoWalk();check(!autoWalkActive(),"retired route still stops immediately");
    begin(); leg.arrived=true; updateAutoWalk(); check(!keyboard()[0xc8] && faceCalls==1,"central route arrival releases input and faces the interactible");
    {
        const auto talkTarget=[] {leg.target.zone.valid=true;leg.target.zone.talk=true;leg.target.zone.range=20;leg.target.zone.center={0,0,20};leg.arrived=true;};
        begin();talkTarget();leg.arrivalTicket=71;navArrivalResult=0;speech.clear();faceCalls=0;faceResult=true;updateAutoWalk();
        check(autoWalkActive() && !keyboard()[0xc8] && !faceCalls,"arrival releases movement before facing");
        updateAutoWalk();updateAutoWalk();
        check(!autoWalkActive() && faceCalls==1 && speech.empty(),"the next native update faces once and retires the walk");
        check(navArrivalResult==143,"successful native facing confirms the exact arrival ticket");
        begin();talkTarget();leg.target.pushControl=1;speech.clear();faceCalls=0;
        updateAutoWalk();check(!keyboard()[0xc8] && !faceCalls,"a pedestal receives no extra movement");
        updateAutoWalk();check(!autoWalkActive() && faceCalls==1 && speech.empty(),"a pedestal arrival ends silently after facing");
        for(unsigned push:{0u,3u}) {
            begin({0,0,2});talkTarget();leg.target.zone.range=19;leg.target.pushControl=push;
            leg.arrivalTicket=73;navArrivalResult=0;speech.clear();faceResult=false;faceReason="outside zone";
            leg.target.zone.obstacle={50,0,50};leg.target.zone.obstacleRadius=6;
            updateAutoWalk();
            for(unsigned i=0;i<20 && autoWalkActive() && !keyboard()[0xc8];++i) {clockValue+=33;updateAutoWalk();}
            check(autoWalkActive() && keyboard()[0xc8] && !navArrivalResult && speech.empty(),
                "an ordinary or socket arrival homes back into the zone before accepting its ticket");
            player.z=1.2;faceResult=true;clockValue+=33;updateAutoWalk();
            check(!keyboard()[0xc8],"entering the interaction zone releases the correction pulse");
            clockValue+=33;updateAutoWalk();
            check(!autoWalkActive() && navArrivalResult==147 && speech.empty(),"settled homing faces and confirms its own ticket");
        }
        begin({0,0,2});talkTarget();leg.target.zone.range=19;leg.arrivalTicket=74;navArrivalResult=0;faceResult=false;speech.clear();
        const auto started=clockValue;
        arrivalOutsideLog.clear();arrivalRejectionLog.clear();logCaptureHandler.store(captureArrivalRejection);
        for(unsigned frame=0;frame<100 && autoWalkActive();++frame) {clockValue+=33;updateAutoWalk();}
        check(clockValue-started>=3000 && !autoWalkActive() && navArrivalResult==148 && speech.size()==1 && speech.front()==L"Auto walk stopped: not in interaction range",
            "blocked homing rejects one ticket and speaks one failure after bounded lack of progress");
        check(arrivalOutsideLog.find("player 0.000 0.000, destination 0.000 2.000, distance 2.000")!=std::string::npos &&
            arrivalOutsideLog.find("no-progress-ms 3003")!=std::string::npos && arrivalRejectionLog.find("reason outside zone")!=std::string::npos,
            "a stalled correction logs pose, destination, distance, elapsed time and rejection reason");
        arrivalOutsideLog.clear();
        begin({0,0,19});talkTarget();leg.target.zone.range=2;leg.arrivalTicket=75;navArrivalResult=0;speech.clear();
        const auto creeping=clockValue;
        for(unsigned frame=0;frame<160 && autoWalkActive();++frame) {
            clockValue+=100;player.z+=.08;
            if(frame%10==0) ++leg.arrivalTicket;
            updateAutoWalk();
        }
        logCaptureHandler.store(nullptr);
        check(arrivalOutsideLog.find("homing-ms 15000")!=std::string::npos,"the whole deadline logs the elapsed correction time");
        check(clockValue-creeping>=15000 && clockValue-creeping<=15100 && !autoWalkActive() &&
            navArrivalResult==leg.arrivalTicket*2 && speech.size()==1,"slow movement and ticket changes cannot extend the whole recovery deadline");
        begin({0,0,2});talkTarget();leg.target.zone.range=19;leg.target.zone.obstacle={0,0,1};leg.target.zone.obstacleRadius=.5;
        speech.clear();updateAutoWalk();updateAutoWalk();
        check(!autoWalkActive() && !keyboard()[0xc8] && speech.size()==1,"an intervening pedestal prevents correction");
        begin();talkTarget();leg.arrivalTicket=72;speech.clear();faceResult=false;updateAutoWalk();updateAutoWalk();
        check(navArrivalResult==144 && !autoWalkActive(),"failed native facing rejects the exact ticket and retires movement");
        check(!autoWalkActive() && speech.size()==1 && speech.back()==L"Auto walk stopped: not in interaction range","the owner speaks when facing fails its interaction check");
        faceResult=true;
        unsigned missingReasons=0;
        for(const char* reason:{"outside zone","facing degenerate"}) {
            begin();talkTarget();faceResult=false;faceReason=reason;arrivalRejectionLog.clear();
            leg.target.zone.shape=3;leg.target.zone.width=6;leg.target.zone.depth=5;
            leg.target.zone.angle=.5;leg.target.zone.talkRangeBase=18;leg.target.zone.extraTalkRange=2;
            logCaptureHandler.store(captureArrivalRejection);
            updateAutoWalk();updateAutoWalk();
            logCaptureHandler.store(nullptr);
            if(arrivalRejectionLog.find(std::string("reason ")+reason)==std::string::npos) {
                std::fprintf(stderr,"FAIL: arrival rejection lacks reason %s\n",reason);
                ++missingReasons;
            }
            check(arrivalRejectionLog.find("type 3, rect width 6.00 depth 5.00 angle 0.5000")!=std::string::npos &&
                arrivalRejectionLog.find("range 20.00 base 18.00 extra 2.00")!=std::string::npos &&
                arrivalRejectionLog.find("edgeXZ -0.500, goal 0.00 0.00 100.00")!=std::string::npos,
                "arrival rejection carries shape, talk range parts, signed edge and route goal");
        }
        check(!missingReasons,"arrival rejection names both failing native facing checks");
        faceResult=true;
        begin({0,0,3});talkTarget();leg.arrivalTicket=91;leg.target.zone.center={0,0,3};leg.target.zone.range=2;
        player={0,0,3};speech.clear();faceCalls=0;updateAutoWalk();
        player={0,0,6};bool correction=false;
        for(unsigned i=0;i<20;++i) {
            clockValue+=33;updateAutoWalk();
            if(keyboard()[0xd0]) {correction=true;break;}
        }
        check(autoWalkActive() && correction && !faceCalls && speech.empty(),"a late coast walks back along the checked leg");
        player={0,0,4};frames(3);
        check(!autoWalkActive() && faceCalls==1 && navArrivalResult==183,"only a rested and faced interaction acknowledges the ticket");
        begin({0,0,3});talkTarget();leg.arrivalTicket=92;leg.target.zone.center={0,0,3};leg.target.zone.range=2;
        leg.target.zone.obstacle={0,0,6};leg.target.zone.obstacleRadius=2;player={0,0,9};speech.clear();updateAutoWalk();
        check(!autoWalkActive() && navArrivalResult==184 && speech.size()==1,"a correction cannot cross the pedestal body");
    }
    begin();leg.pendingObservation=true;updateAutoWalk();
    leg.pendingObservation=false;leg.target.zone.obstacleRadius=5;leg.goal={0,0,10};player={0,0,10};
    updateAutoWalk();check(autoWalkActive() && !keyboard()[0xc8],"reached detour releases input while the copied waypoint is unchanged");
    for(unsigned i=0;i<30;++i) {clockValue+=33;updateAutoWalk();}
    check(autoWalkActive() && !keyboard()[0xc8],"detour hold has no elapsed-time reactivation");
    player={0,0,11.3};updateAutoWalk();
    check(autoWalkActive() && !keyboard()[0xc8] && !keyboard()[0xd0],"coasting beyond a reached waypoint cannot steer back to it");
    leg.start=player;leg.goal={10,0,10};updateAutoWalk();
    check(autoWalkActive() && keyboard()[0xcd],"new matching waypoint resumes steering");
    begin();leg.pendingObservation=true;updateAutoWalk();
    check(autoWalkActive() && !keyboard()[0xc8],"pending copied route observation withholds movement");
    leg.pendingObservation=false;updateAutoWalk();
    check(autoWalkActive() && keyboard()[0xc8],"the next complete route observation resumes movement");
    begin();leg.pendingObservation=true;updateAutoWalk();
    for(unsigned i=0;i<7;++i) {clockValue+=100;updateAutoWalk();}
    check(autoWalkActive() && !keyboard()[0xc8],"a route observation that stays pending keeps waiting without a timer");
    begin(); Event e; hooks.at(0x4b8980)(e); check(!keyboard()[0xc8],"native dialogue installation releases input immediately");
    begin(); swimmingHud=true; hooks.at(0x4b8980)(e);
    check(keyboard()[0xc8]==0x80,"nonblocking swimming HUD refresh retains keyboard auto walk");
    state={}; autoWalkController(state); check(state.ly==24000,"swimming HUD retains controller auto walk");
    hudPending=true;hooks.at(0x4b8980)(e);
    check(!keyboard()[0xc8] && autoWalkActive(),"pending copied HUD classification withholds synthetic assistance without stopping the route");
    state={};state.lx=2000;autoWalkController(state);check(state.lx==2000,"pending copied HUD leaves even small original controller input untouched");
    hudPending=false;check(keyboard()[0xc8]==0x80,"owned nonblocking HUD result resumes the same route");
    swimmingHud=false; hooks.at(0x4b8980)(e);
    check(!keyboard()[0xc8],"real swimming dialogue still cancels the same route");
    begin(); hooks.at(0x471980)(e); check(!keyboard()[0xc8],"native silent cutscene control-disable event cancels immediately");
    {
        auto* control=reinterpret_cast<uint8_t*>(address(0x1000000));
        for(bool polled:{false,true}) {
            const auto disable=[&] {
                speech.clear();*control=0;
                if(polled) updateAutoWalk();else hooks.at(0x471980)(e);
                check(!autoWalkActive() && !keyboard()[0xc8],"a destination takeover releases input immediately");
                updateAutoWalk();
            };
            begin();leg.target.zone.valid=leg.target.zone.crossing=true;leg.target.zone.shape=2;
            player={0,0,99};disable();
            check(speech.empty(),"crossing an exit line one unit before the route endpoint is silent");
            begin();leg.target.resetTile=true;player=leg.final;disable();
            check(!known && speech.empty(),"the Djose reset tile consumes its route without a stop cue");
            begin();player={0,0,99.5};disable();
            check(speech.empty(),"an ordinary destination inside the final arrival radius is silent");
            begin();leg.goal=player={0,0,40};disable();
            check(speech.size()==1 && speech.front()==L"Auto walk stopped: player control disabled",
                "reaching an intermediate waypoint cannot hide an unexpected takeover");
            begin();leg.target.zone.crossing=true;player={0,12,100};disable();
            check(speech.size()==1 && speech.front()==L"Auto walk stopped: player control disabled",
                "an exit on another floor cannot hide an unexpected takeover");
        }
        begin();speech.clear();*control=0;hooks.at(0x471980)(e);
        check(!autoWalkActive() && !keyboard()[0xc8] && speech.size()==1 && speech.back()==L"Auto walk stopped: player control disabled" && !lastInterrupt,
            "native takeover reports the reason without interrupting the game");
        ++epoch;updateAutoWalk();check(speech.size()==1,"the map change cannot repeat an earlier stop");
        begin();speech.clear();*control=0;updateAutoWalk();
        check(!autoWalkActive() && speech.size()==1 && !lastInterrupt && speech.back()==L"Auto walk stopped: player control disabled","polled control loss reports its reason");
        *control=2;
        updateAutoWalk();check(!keyboard()[0xc8] && speech.size()==1,"restored control does not resume a retired walk");
    }
    begin(); *reinterpret_cast<uint8_t*>(address(0x1000000))=0;
    check(!keyboard()[0xc8],"already disabled native field control cannot receive synthetic input");
#ifdef FFX_DEV_UTILITIES
    begin();speech.clear();focus=GameFocusState::Foreign;devFocusHoldFlag=true;updateAutoWalk();
    check(autoWalkActive() && speech.empty(),"development focus hold preserves a walk outside the game window");
    devFocusHoldFlag=false;updateAutoWalk();
    check(!autoWalkActive() && speech.size()==1 && speech.front()==L"Auto walk stopped: focus lost",
        "releasing the development hold restores the sampled focus reason");
#else
    static_assert(!devFocusHeld(),"release builds cannot bypass the foreground check");
#endif
    for(unsigned context=0;context<9;++context) {
        begin();speech.clear();
        if(context==0) focus=GameFocusState::Foreign; if(context==1) battle=true; if(context==2) menu=true;
        if(context==3) console=true; if(context==4) scene=3; if(context==5) dialogue=1; if(context==6) enabled=false;
        if(context==7) focus=GameFocusState::Unavailable; if(context==8) focus=GameFocusState::InputDialog;
        check(!keyboard()[0xc8],"context blocks injection in the same device poll"); updateAutoWalk();
        const wchar_t* reasons[]={L"focus lost",L"battle started",L"menu opened",L"input console opened",L"field unavailable",
            L"dialogue",L"setting disabled",L"game focus unavailable",L"input dialog opened"};
        updateAutoWalk();
        check(speech.size()==1 && speech.back()==std::wstring(L"Auto walk stopped: ")+reasons[context] && !lastInterrupt,
            "each unsafe context reports its failed check once without interrupting");
        focus=GameFocusState::Game;enabled=true; menu=console=battle=false; scene=dialogue=0;
        check(!keyboard()[0xc8],"context cancellation requires a fresh destination command");
    }
    begin(); ++epoch; check(!keyboard()[0xc8],"map generation cancels stale input");
    begin(); player={100,0,0}; updateAutoWalk(); check(!keyboard()[0xc8],"large player relocation cancels route");
    begin(); camera=false; updateAutoWalk(); check(!keyboard()[0xc8],"unreadable camera cannot steer");
    begin(); autoWalkPlayerInput(VK_ESCAPE); check(!keyboard()[0xc8],"Escape stops walking");
    begin(); consent=true; autoWalkPlayerInput(VK_RETURN);
    keys={}; keys[0x1c]=0x80; autoWalkKeyboard(keys.data());
    check(keys[0xc8]==0x80,"armed push Confirm does not cancel approach steering");
    state={}; state.held=pad::bit(pad::South); autoWalkController(state);
    check(state.ly==24000,"only configured held controller Confirm is exempt during push approach");
    state={}; state.held=pad::bit(pad::South); state.lx=18000; autoWalkController(state);
    check(state.lx==18000 && !state.ly,"Confirm plus manual stick still cancels assisted approach");
    consent=false;
    // The sphere is close in X/Z but the connected route leads away from it.
    begin({0,0,10});leg.goal={100,0,0};leg.waypoint=2;
    for(unsigned i=1;i<=155;++i) {player.x=.5*i;clockValue+=100;updateAutoWalk();}
    check(autoWalkActive(),"waypoint progress counts on a detour away from the final sphere");
    // A lower-deck waypoint cannot be acquired by pushing against its wall.
    begin();stopAutoWalk();player={-75.35,39.99,16.77};
    leg.start=player;leg.goal={-71.34,60.69,22.92};leg.final={-.54,68.84,10.19};
    leg.target.zone.valid=leg.target.zone.talk=true;leg.target.zone.obstacleRadius=7.4;leg.arrivalTicket=540;
    startAutoWalk();speech.clear();
    for(unsigned i=0;i<19;++i) {clockValue+=100;updateAutoWalk();}
    check(autoWalkActive() && navReplanTicket==540 && !keyboard()[0xcd] && !keyboard()[0xc8],
        "blocked recess requests a fresh route and releases steering");
    leg.arrivalTicket=541;leg.start=player;leg.goal={-30,39.99,16.77};
    clockValue+=100;updateAutoWalk();
    check(autoWalkActive() && keyboard()[0xcd] && speech.empty(),"replacement leg continues the same walk once");
    for(unsigned i=0;i<153;++i) {clockValue+=100;updateAutoWalk();}
    check(!autoWalkActive() && navReplanTicket!=541 && speech.size()==1 && speech.back()==L"Auto walk stopped: no progress",
        "second stall releases movement and explains the stop");
    begin();stopAutoWalk();leg.target.zone.valid=leg.target.zone.talk=true;leg.arrivalTicket=542;
    startAutoWalk();speech.clear();
    for(unsigned i=0;i<19;++i) {clockValue+=100;updateAutoWalk();}
    for(unsigned i=0;i<7;++i) {clockValue+=100;updateAutoWalk();}
    check(!autoWalkActive() && navReplanTicket==0 && speech.size()==1 && speech.back()==L"Auto walk stopped: route blocked",
        "an unanswered rebuild expires without steering on the old route");
    begin(); const auto before=replans;
    for(unsigned i=0;i<19;++i) { clockValue+=100; updateAutoWalk(); }
    check(replans==before+1 && keyboard()[0xcd]==0x80,"blocked player replans and takes a bounded side step");
    for(unsigned i=0;i<133;++i) { clockValue+=100; updateAutoWalk(); }
    keys=keyboard(); check(!keys[0xc8] && !keys[0xcd] && speech.back()==L"Auto walk stopped: no progress","15-second no-progress cap releases all movement and speaks the reason");
    // Both assigned bindings and the exact native scan table are used.
    std::array<unsigned,100> config; config.fill(128);
    *reinterpret_cast<uintptr_t*>(address(0x1efb504))=reinterpret_cast<uintptr_t>(config.data());
    config[0x60/4+49]=101; *reinterpret_cast<uint8_t*>(address(0x830e90)+73)=0x4f;
    begin(); check(keyboard()[0x4f]==0x80 && !keyboard()[0xc8],"alternate numpad movement binding replaces default arrows");
    keys={}; keys[0x4f]=0x80; autoWalkKeyboard(keys.data()); check(!keys[0xc8],"remapped physical movement cancels in the same poll");
    begin(); leg.target.butterfly=true; startAutoWalk();
    check(!autoWalkActive(),"timed butterfly routes retain manual steering rather than unsafe octant detours");
    config[0x60/4+5]=102; config[0x60/4+6]=103; config[0x60/4+19]=13;
    *reinterpret_cast<uint8_t*>(address(0x830e90)+74)=0x2d;
    *reinterpret_cast<uint8_t*>(address(0x830e90)+75)=0x2e;
    begin(); leg.target.swimDepth=true;leg.final=leg.goal={0,251,0}; depthActive=true; startAutoWalk();
    check(keyboard()[0x2d]==0x80 && !keyboard()[0x4f],"depth goal injects configured Dive without horizontal movement");
    const auto priorReplans=replans;
    for(unsigned i=0;i<30;++i) { player.y+=2; clockValue+=100; updateAutoWalk(); }
    check(autoWalkActive() && replans==priorReplans,"vertical progress neither stalls nor produces horizontal sidesteps");
    padOwned=true; state={}; autoWalkController(state);
    check(state.held==pad::bit(pad::East) && !state.lx && !state.ly,"physical controller uses configured Dive face button");
    state={}; state.held=pad::bit(pad::West); autoWalkController(state);
    check(state.held==pad::bit(pad::West),"manual Return to ship wins in the same controller poll");
    padOwned=false; begin(); leg.target.swimDepth=true;leg.final=leg.goal={0,251,0}; startAutoWalk();
    keys={}; keys[0x2e]=0x80; autoWalkKeyboard(keys.data());
    check(keys[0x2e]==0x80 && !keys[0x2d],"manual Return to ship wins in the same keyboard poll");
    begin(); leg.target.swimDepth=true;leg.final=leg.goal={0,251,0}; startAutoWalk(); depthActive=false; updateAutoWalk();
    check(!autoWalkActive() && !keyboard()[0x2d],"native depth producer ending releases Dive immediately"); depthActive=true;
    begin(); leg.target.swimDepth=true;leg.final=leg.goal={0,251,0}; startAutoWalk(); player.y=250; clockValue+=100; updateAutoWalk();
    check(autoWalkActive(),"native threshold equality still requires Dive");
    player.y=250.01; clockValue+=100; updateAutoWalk(); check(!autoWalkActive(),"strict native depth completion releases Dive without facing a fake point");
    config[0x60/4+5]=128; config[0x60/4+54]=102;
    begin(); leg.target.swimDepth=true;leg.final=leg.goal={0,251,0}; startAutoWalk(); check(keyboard()[0x2d]==0x80,"unassigned primary Dive uses native alternate key");
    config[0x60/4+54]=128;
    begin(); leg.target.swimDepth=true;leg.final=leg.goal={0,251,0}; startAutoWalk(); check(!autoWalkActive(),"unassigned Dive does not inject an invented key");
    config[0x60/4+5]=102; config[0x60/4+19]=17;
    padOwned=true; begin(); leg.target.swimDepth=true;leg.final=leg.goal={0,251,0}; startAutoWalk(); state={}; autoWalkController(state);
    check(state.lt==255 && !state.held && !state.lx && !state.ly,"Dive remapped to a controller trigger uses the native trigger channel"); padOwned=false;
    config[0x60/4+55]=104; *reinterpret_cast<uint8_t*>(address(0x830e90)+76)=0x2f;
    begin(); leg.target.swimDepth=true;leg.final=leg.goal={0,251,0}; startAutoWalk(); keys={}; keys[0x2f]=0x80; autoWalkKeyboard(keys.data());
    check(!keys[0x2d] && keys[0x2f]==0x80,"alternate manual Return to ship cancels Dive in the same poll");
    begin(); leg.target.swimDepth=true;leg.final=leg.goal={0,251,0}; startAutoWalk();
    for(unsigned i=0;i<151;++i) { clockValue+=100; updateAutoWalk(); }
    check(!autoWalkActive() && !keyboard()[0x2d],"a stalled depth goal releases Dive after the normal progress cap");
    begin();leg.target.swimDepth=true;leg.final=leg.goal={40,251,0};startAutoWalk();
    auto combined=keyboard();check(combined[0x2d]==0x80 && combined[0xcd],"Underwater exit assistance holds native Dive and steers horizontally");
    padOwned=true;state={};autoWalkController(state);
    check(state.lt==255 && state.lx>0,"physical controller combines configured Dive trigger and southward-route steering");
    state={};state.ly=20000;autoWalkController(state);check(!state.lt,"manual swimming still cancels both injected channels in the same poll");padOwned=false;
    std::puts("PASS: swim depth Auto walk, configured keyboard/controller Dive, vertical progress, strict completion and manual cancellation.");
    // Battle resume: a walk stopped by a battle starts again toward the same destination.
    setAutoWalkResume(onResume);
    const auto battleStop=[&] {begin();resumes=0;battle=true;updateAutoWalk();check(!autoWalkActive(),"battle stops auto walk");frames(20);};
    battleStop();check(!resumes,"no resume while the battle lasts");
    battle=false;frames(1);check(resumes==1 && resumedName==L"Save Sphere","first safe native field update requests the same destination without a timer");
    frames(700);check(resumes==1,"a resume fires once");
    battleStop();uint8_t battleKeys[256]{};battleKeys[0xc8]=battleKeys[0x1c]=0x80;autoWalkKeyboard(battleKeys);autoWalkPlayerInput(VK_RETURN);
    battle=false;std::array<uint8_t,256> confirm{};confirm[0x1c]=0x80;autoWalkKeyboard(confirm.data());autoWalkPlayerInput(VK_RETURN);frames(1);
    check(resumes==1,"battle commands and confirming battle results do not cancel the resume");
    battleStop();battle=false;dialogue=1;frames(1);std::array<uint8_t,256> walk{};walk[0xc8]=0x80;autoWalkKeyboard(walk.data());dialogue=0;frames(1);
    check(!resumes,"walking after the battle cancels the resume");
    // Input in the first frame after the battle, before auto walk has seen it end, counts too.
    battleStop();battle=false;walk={};walk[0xc8]=0x80;autoWalkKeyboard(walk.data());walk={};autoWalkKeyboard(walk.data());frames(15);
    check(!resumes,"walking straight after the battle ends cancels the resume");
    // The resume belongs to the field the walk was interrupted in.
    auto& room=*reinterpret_cast<uint16_t*>(address(0xd2ca90));room=70;
    battleStop();room=71;battle=false;frames(15);room=70;
    check(!resumes,"a battle that returns to another room drops the resume");
    battleStop();battle=false;player={100,0,0};frames(15);
    check(!resumes,"a scripted relocation after the battle drops the resume");
    battleStop();battle=false;dialogue=1;frames(1);++epoch;room=71;dialogue=0;frames(1);room=70;
    check(!resumes,"a map change after the field is back drops the resume");
    battleStop();battle=false;dialogue=1;frames(1);++epoch;dialogue=0;frames(1);
    check(!resumes,"a new generation after battle end drops the resume even in the same room");
    battleStop();++epoch;battle=false;frames(15);
    check(resumes==1,"a field reload while the battle closes keeps the resume");
    battleStop();battle=false;autoWalkPlayerInput(VK_UP);frames(15);
    check(!resumes,"a window-message arrow straight after the battle cancels the resume");
    battleStop();nativeOwner=false;stopAutoWalk();nativeOwner=true;battle=false;frames(1);
    check(resumes==1,"worker teardown keeps the confirmed battle resume without a native read");
    battleStop();battle=false;stopAutoWalk();frames(15);
    check(!resumes,"a navigation command straight after the battle cancels the resume");
    battleStop();walk={};walk[0xc8]=0x80;autoWalkKeyboard(walk.data());walk={};autoWalkKeyboard(walk.data());stopAutoWalk();battle=false;frames(15);
    check(resumes==1,"input and route teardown while the battle lasts keep the resume");
    battleStop();battle=false;pad::State stick;stick.ly=20000;autoWalkController(stick);frames(1);
    check(!resumes,"moving the stick after the battle cancels the resume");
    battleStop();battle=false;dialogue=1;frames(1);stopAutoWalk();dialogue=0;frames(1);
    check(!resumes,"a navigation command after the battle cancels the resume");
    battleStop();++epoch;suspendAutoWalk();battle=false;frames(1);
    check(resumes==1,"the battle's field reload keeps the resume");
    battleStop();battle=false;releaseAutoWalk();frames(1);
    check(resumes==1,"losing the route at the end of a battle keeps the resume");
    battleStop();releaseAutoWalk();battle=false;frames(15);
    check(resumes==1,"losing the route during a battle keeps the resume");
    begin();resumes=0;releaseAutoWalk();battle=true;frames(5);battle=false;frames(15);
    check(!resumes,"a walk ended by route loss is not resumed after a later battle");
    // Common 005E ends the walk immediately. Only the native battle flag can
    // turn that candidate into a resume, regardless of transition duration.
    auto& control=*reinterpret_cast<uint8_t*>(address(0x1000000));
    begin();resumes=0;Event disabled;hooks.at(0x471980)(disabled);control=0;clockValue+=120000;frames(50);battle=true;frames(20);battle=false;control=2;frames(1);
    check(resumes==1,"a walk stopped by control loss resumes after a slow battle transition");
    begin();resumes=0;hooks.at(0x471980)(disabled);control=0;
    battle=true;hooks.at(0x382730)(disabled);battle=false;control=2;hooks.at(0x471a50)(disabled);frames(1);
    check(resumes==1,"native battle completion confirms a candidate without intervening field updates");
    begin();resumes=0;hooks.at(0x471980)(disabled);control=0;frames(1);control=2;hooks.at(0x471a50)(disabled);battle=true;frames(1);battle=false;frames(1);
    check(!resumes,"native control restoration without a battle retires an authored-event candidate");
    begin();resumes=0;hooks.at(0x471980)(disabled);control=0;frames(1);control=2;frames(1);battle=true;frames(1);battle=false;frames(1);
    check(!resumes,"the first update with restored control also retires a nonbattle candidate");
    begin();resumes=0;hooks.at(0x471980)(disabled);control=0;++epoch;frames(1);battle=true;frames(1);battle=false;control=2;frames(1);
    check(!resumes,"an exit's map change retires the candidate before a later battle");
    begin();resumes=0;autoWalkPlayerInput(VK_UP);hooks.at(0x471980)(disabled);control=0;battle=true;frames(1);battle=false;control=2;frames(1);
    check(!resumes,"manual cancellation before the control-disable hook never arms a resume");
    battleStop();enabled=false;frames(1);enabled=true;battle=false;frames(15);
    check(!resumes,"turning auto walk off during the battle cancels the resume");
    begin();resumes=0;autoWalkPlayerInput(VK_ESCAPE);updateAutoWalk();battle=true;frames(5);battle=false;frames(15);
    check(!resumes,"a walk the player cancelled is not resumed after a battle");
    begin();resumes=0;speech.clear();Event opened;hooks.at(0x4b8980)(opened);updateAutoWalk();frames(40);battle=true;frames(5);battle=false;frames(15);
    check(!resumes,"dialogue does not arm a resume for a later battle");
    begin();resumes=0;++epoch;updateAutoWalk();frames(1);walk={};walk[0x11]=0x80;autoWalkKeyboard(walk.data());battle=true;frames(5);battle=false;frames(15);
    check(!resumes,"walking between the stop and the battle cancels the resume");
    begin();resumes=0;++epoch;updateAutoWalk();battle=true;frames(1);battle=false;frames(1);
    check(!resumes,"a resource change without a confirmed battle does not arm a resume");
    battleStop();battle=false;resourcesReady=false;frames(1);check(!resumes,"resume waits for native resource readiness");
    resourcesReady=true;frames(1);check(resumes==1,"first ready field update requests the route");
    battleStop();battle=false;dialogue=1;frames(30);check(!resumes,"resume waits while dialogue holds the field");
    dialogue=0;frames(12);check(resumes==1,"resume fires once dialogue ends");
    battleStop();battle=false;dialogue=1;frames(1);clockValue+=120000;frames(1);dialogue=0;frames(1);
    check(resumes==1,"elapsed wall time never expires a pending battle resume in the same field");
    battleStop();battle=false;autoWalkPlayerInput(VK_ESCAPE);frames(1);check(!resumes,"Escape cancels before the first safe field update");
    battleStop();battle=false;startAutoWalk();frames(1);check(!resumes,"an explicit new walk replaces a pending resume");
    // Live round 30 (Macalania step 5): one fresh route per walk command after no progress.
    const auto stall=[&] {for(unsigned i=0;i<160;++i) {clockValue+=100;updateAutoWalk();}};
    const std::wstring stalled=L"Auto walk stopped: no progress";
    begin();resumes=0;stall();
    check(resumes==1 && !autoWalkActive() && speech.back()!=stalled,"no progress requests one fresh route instead of stopping");
    // Live Macalania step 5: the reroute continues the same walk silently.
    check(autoWalkReroutePending(),"the fresh route request is marked quiet for its directions");
    auto said=speech.size();startAutoWalk();
    check(autoWalkActive() && speech.size()==said && !autoWalkReroutePending(),"the rerouted walk starts without a second Auto walking line");
    stall();
    check(resumes==1 && !autoWalkActive() && speech.back()==stalled,"the fresh route stalling too stops and says why");
    begin();stall();check(resumes==2,"a new walk command gets its own fresh route");
    begin();leg.target.pushControl=1;stall();leg.target.pushControl=0;
    check(resumes==2 && speech.back()==stalled,"a pedestal route never reroutes on no progress");
    begin();leg.target.pedestalRecess=true;stall();leg.target.pedestalRecess=false;
    check(resumes==2 && speech.back()==stalled,"a guide sphere step at a pedestal recess never reroutes on no progress");
    said=speech.size();startAutoWalk();
    check(speech.size()==said+1,"an ordinary walk command still says Auto walking");stopAutoWalk();
    setAutoWalkResume(nullptr);
    std::puts("PASS: auto walk resumes once after a battle and stays cancelled by player movement, commands and the setting.");
    arrivalTicketOwnershipCases();
    VirtualFree(reinterpret_cast<void*>(memory),0,MEM_RELEASE);
    std::puts("PASS: auto walk steering, native remaps, manual priority, controller, arrival, context cancellation, stale input and bounded recovery.");
    return 0;
}
