#include "dev_focus.hpp"
#include <cwchar>
#include "input_device.hpp"
// Port of the user's FFXII navigation/auto_walk.cpp: camera-relative input,
// same-poll manual priority, 250 ms stale mask, 600 ms interrupted field gap,
// line rejoin, octant hysteresis, bounded unstick and 15 s progress cap.
#include "auto_walk.hpp"
#include "bevelle_rail.hpp"
#include "nav_audio.hpp"
#include "map_transition.hpp"
#include "settings.hpp"
#include "mod_menu.hpp"
#include "utilities.hpp"
#include "movement_keys.hpp"
#include "pedestal.hpp"
#include "field_controls.hpp"
#include "text_plan.hpp"
#include "swimming_navigation.hpp"
#include "floor_panels.hpp"
#include "game_bindings.hpp"
#include "controller.hpp"
#include <atomic>
#include <cstring>
#include <cmath>
#include <algorithm>
namespace ffx {
#ifdef FFX_READER_TEST
uint64_t autoWalkClock();
#endif
namespace {
std::atomic<NavigationKeyboardAssist> keyboardAssist{nullptr};
std::atomic<NavigationControllerAssist> controllerAssist{nullptr};
std::atomic<bool> engaged{false},cancel{false};
std::atomic<bool> pendingExitLoss{false};
std::atomic<bool> exitWalk{false};
std::atomic<unsigned> manualRevision{1};
std::atomic<unsigned> mask{0},maskEpoch{0};
std::atomic<unsigned> maskCollisionSerial{0};
std::atomic<unsigned> maskObservationRevision{0};
std::atomic<unsigned> maskPanelRevision{0};
std::atomic<uint64_t> maskPanelAt{0},stamp{0};
uint64_t panelPendingSince=0;
unsigned epoch=0,panelDrain=0,panelPulse=0,panelBits=0;
// Floor panel legs step in bounded pulses; the stride is the longest
// observed per-update movement on this walk.
double panelStride=0;
Point panelSeen;
// The panel leg this walk started on; a later leg must keep the same target.
int panelWorker=-1;unsigned panelLocal=0,panelId=0;
constexpr unsigned PanelDrainFrames=10;
uint64_t previous=0,octantSince=0,improved=0,movingSince=0,unstickUntil=0,collisionPendingSince=0;
int octant=-1;
bool unstickRight=false,approachPressed=false;
// Set while the actor is behind the start of an ordinary route leg.
bool cornerReturn=false;
double best=-1;
Point last,lastMoveFrom,approachFrom,approachPrevious,progressGoal;
bool progressGoalKnown=false;
unsigned waitingTicket=0;
uint64_t requestedAt=0;
uint64_t waypointAt=0;
Point heldWaypoint,heldStart;unsigned heldCollision=0;bool waypointHeld=false;
struct Precision {bool active=false;unsigned drain=0,pulse=0,bits=0,sampleFrames=0;double stride=0,fullStride=0;Point seen,goal,sampleOrigin;} precision;
struct InputTrace {bool active=false;uint64_t at=0,dt=0,logged=0;Point target,world;} inputTrace;
uint64_t nowMs();
unsigned precisionInput(unsigned bits,const NavLeg& leg,Point player,bool ordinaryArrival=false) {
    const auto& zone=leg.target.zone;const auto side=zone.approach;
    const auto across=[&](Point p) {return (p.x-zone.center.x)*side.z-(p.z-zone.center.z)*side.x;};
    const bool axial=zone.valid && distanceXZ(side,{})>.9 && std::abs(across(leg.goal))<.01 && std::abs(across(leg.final))<.01;
    if(!ordinaryArrival && (zone.contactRadius<=0 || leg.target.pushControl<1 || leg.target.pushControl>2 || !axial)) {precision.active=false;return bits;}
    const auto distance=distanceXZ(player,leg.goal);
    // A cold start can inherit native momentum before we observe one stride.
    if(!precision.active && distance>std::max(11.13,1+PanelDrainFrames*precision.stride)) return bits;
    if(!precision.active || distanceXZ(precision.goal,leg.goal)>.01) {
        precision.active=true;precision.goal=leg.goal;precision.drain=PanelDrainFrames;precision.pulse=0;precision.sampleFrames=0;precision.fullStride=0;
    }
    if(precision.pulse) {
        if(bits==precision.bits) {--precision.pulse;return bits;}
        precision.pulse=0;precision.drain=PanelDrainFrames;precision.sampleFrames=0;
    }
    if(precision.drain) {--precision.drain;return 0;}
    // Ordinary corrections measure the complete pulse and coast; a maximum
    // partial frame alone made their short recovery window mostly neutral.
    if(ordinaryArrival && precision.sampleFrames) {
        const double travel=distanceXZ(player,precision.sampleOrigin);const auto n=precision.sampleFrames;
        if(travel>.001) precision.fullStride=std::max(precision.stride,travel*8/(n*n-2));
        precision.sampleFrames=0;
    }
    if(ordinaryArrival && bits!=precision.bits) precision.fullStride=0;
    // A two-frame pulse first exceeds native deadzone (64/256). Cardinal
    // pulses have total rise+coast displacement (n*n-2)/8 full-speed frames.
    // Four times the largest observed stride bounds a partly ramped sample.
    const auto stride=std::max(.01,ordinaryArrival && precision.fullStride>0?precision.fullStride:4*precision.stride);
    unsigned frames=2;
    while(precision.stride>.001 && frames<8 && ((frames+1)*(frames+1)-2)*stride/8<std::max(0.0,distance-(ordinaryArrival?.1:.5))) ++frames;
    if(ordinaryArrival) {precision.sampleOrigin=player;precision.sampleFrames=frames;}
    precision.bits=bits;precision.pulse=frames-1;precision.drain=PanelDrainFrames;
    return bits;
}
void tracePedestalInput(unsigned bits,int lx,int ly,unsigned first=0,unsigned second=0) {
    if(!nativeGameThread() || !inputTrace.active || !engaged || !logCaptureHandler.load()) return;
    const auto now=nowMs();if(inputTrace.logged && now-inputTrace.logged<50) return;
    inputTrace.logged=now;
    const auto player=playerPosition();double pan=0,front=0;
    const double yaw=relativeBearing({1,0,0},pan,front)?std::atan2(front,pan):NAN;
    const auto camera=read<uintptr_t>(address(0x1f11430));
    // Native movement's camera-yaw getter uses target(+50)-eye(+66C),
    // unlike navigation's target(+40)-eye(+65C). Compare both in radians.
    const double x=camera?read<float>(camera+0x50)-read<float>(camera+0x66c):0;
    const double z=camera?read<float>(camera+0x58)-read<float>(camera+0x674):0;
    const double nativeYaw=std::isfinite(x) && std::isfinite(z) && std::hypot(x,z)>.001?std::atan2(x,z):NAN;
    recordLog("pedestal input: t %llu dt %llu age %llu player %.3f %.3f target %.3f %.3f world %.3f %.3f stick %d %d keys %02x %02x yaw %.5f native-yaw %.5f bits %x",
        now,inputTrace.dt,now-inputTrace.at,player.x,player.z,inputTrace.target.x,inputTrace.target.z,
        inputTrace.world.x,inputTrace.world.z,lx,ly,first,second,yaw,nativeYaw,bits);
}
FieldControlsSnapshot messageGuard;
std::array<unsigned,4> scans{0xc8,0xcb,0xd0,0xcd};
unsigned diveScan=0; int diveButton=-1;
std::array<unsigned,8> swimManualScans{};
// Screen-reader modifiers: DIK_INSERT, DIK_NUMPAD0 (Numpad Insert) and DIK_CAPITAL.
// A key first pressed while one is held belongs to the reader until released.
constexpr unsigned readerModifierScans[]={0xd2,0x52,0x3a};
constexpr unsigned cancelScans[]={0x11,0x1e,0x1f,0x20,0xc8,0xd0,0xcb,0xcd,0x1c,0x01};
std::atomic<bool> readerModifier{false};
std::atomic<bool> hookModifier{false};
std::array<bool,256> readerOwned{},physicalDown{}; // DirectInput poll owner only
// Common 005E stops immediately. Its saved destination is only a candidate
// until the native battle flag confirms an encounter; restored control or a
// map change retires a nonbattle takeover. After battle, request the route on
// the first safe native field update. No elapsed-time arming or settling.
enum ResumePhase : int {ResumeNone,ResumeCandidate,ResumeBattle,ResumeAfter};
std::atomic<int> resumePhase{ResumeNone};
std::atomic<bool> resumeCancel{false};
std::atomic<AutoWalkResume> resumeHandler{nullptr};
unsigned resumeEpoch=0;
// One fresh route per walk command after no progress. The route request keeps
// the input revision, and only the start it produces inherits the used retry.
bool rerouted=false,reroutePending=false;unsigned rerouteInput=0;
// A requested start waits here while a route publication or observation is
// in flight. The wait ends on the first complete read, on player input, on a
// map change, or after this many native input updates.
constexpr unsigned StartHoldUpdates=8;
std::atomic<bool> startHeld{false};
struct {bool announce=false;unsigned updates=0,input=0,epoch=0;bool entrance=false;} startHold;
// Field identity when the walk was interrupted: room id and player position. A
// battle returns the player to the same room and spot; anything else (another
// map, a cutscene or script that moved the player) drops the resume.
uint16_t resumeRoom=0;Point resumeWhere;
constexpr double ResumeDriftUnits=22.26; // two steps
// A released run coasts 6-10 units. Inside this distance from a contact
// pedestal's body the walk steps in taps.
constexpr double ContactPedestalStepBand=8;
uint16_t currentRoom() {return read<uint16_t>(address(0xd2ca90),0xffff);}
bool sameResumeField() {
    const auto p=playerPosition();
    return resumeRoom!=0xffff && currentRoom()==resumeRoom &&
        std::hypot(std::hypot(p.x-resumeWhere.x,p.z-resumeWhere.z),p.y-resumeWhere.y)<=ResumeDriftUnits;
}
NativeRouteTarget walking; // native thread only: the destination of the current walk
constexpr unsigned octMasks[]={1,9,8,12,4,6,2,3}; // forward, left, backward, right
uint64_t nowMs() {
#ifdef FFX_READER_TEST
    return autoWalkClock();
#else
    return GetTickCount64();
#endif
}
const wchar_t* unsafeReason() {
    // Archived 86C840 reports active dialogue, as used by trial utilities.
    // Common 005E -> 871980 clears controller bit 2 and controlled actor;
    // Common 005D -> 871A50 restores them. This includes silent cutscenes.
    if(!setting(Setting::AutoWalk)) return L"setting disabled";
    switch(devFocusHeld()?GameFocusState::Game:gameFocusState()) {
    case GameFocusState::Unavailable:return L"game focus unavailable";
    case GameFocusState::Foreign:return L"focus lost";
    case GameFocusState::InputDialog:return L"input dialog opened";
    case GameFocusState::Game:break;
    }
    if(inBattle()) return L"battle started";
    if(scene) return L"field unavailable";
    if(modMenuActive()) return L"menu opened";
    if(utilityConsoleActive()) return L"input console opened";
    return nativeFieldControlReason();
}
bool safe() {return !unsafeReason();}
// Release movement at the validated endpoint. Face on the next native update
// so the last movement poll cannot immediately overwrite the turn.
bool arrivalReleased=false;Point arrivalPrevious;
// A settled worker observation can still precede the last native coast.
// Recover only along the final copied leg. Route searches stay on the worker.
constexpr uint64_t InteractionHomeMs=3000,InteractionHomeDeadlineMs=15000;
struct InteractionHome {
    uint64_t began=0,progressed=0;
    double best=0;
} home;
bool canHome(const NavLeg& leg,Point player) {
    const auto& zone=leg.target.zone;
    if(distanceXZ(leg.goal,leg.final)>.01 ||
        !inInteractionZone(zone,leg.goal)) return false;
    if(std::abs(player.y-leg.goal.y)>8) return false;
    if(zone.obstacleRadius<=0) return true;
    const double x=leg.goal.x-player.x,z=leg.goal.z-player.z,length=x*x+z*z;
    const auto obstacle=zone.obstacle;
    const double t=length>1e-8?std::clamp(((obstacle.x-player.x)*x+(obstacle.z-player.z)*z)/length,0.0,1.0):0;
    return std::hypot(player.x+t*x-obstacle.x,player.z+t*z-obstacle.z)>=zone.obstacleRadius+.5;
}
bool homeInteraction(const NavLeg& leg,Point player,uint64_t now,unsigned observationRevision) {
    const double distance=distanceXZ(player,leg.goal);
    if(!home.began) {
        // A replacement arrival ticket does not grant another recovery window.
        home={now,now,distance};
        // Recalibrate on correction pulses, excluding the approach stride.
        precision={};precision.seen=player;
    }
    if(distance<home.best-.1) {home.best=distance;home.progressed=now;}
    double pan=0,front=0;
    if(canHome(leg,player) && now-home.began<InteractionHomeDeadlineMs && now-home.progressed<InteractionHomeMs &&
        distance>.001 && relativeBearing({leg.goal.x-player.x,0,leg.goal.z-player.z},pan,front)) {
        const auto octantIndex=(static_cast<int>(std::round(std::atan2(pan,front)*4/3.14159265358979323846))+8)&7;
        progressGoal=leg.goal;last=player;arrivalReleased=false;
        mask=precisionInput(octMasks[octantIndex],leg,player,true);stamp=now;maskObservationRevision=observationRevision;
        return true;
    }
    recordLog("auto walk arrival outside: player %.3f %.3f, destination %.3f %.3f, distance %.3f, homing-ms %llu, no-progress-ms %llu, obstacle radius %.3f",
        player.x,player.z,leg.goal.x,leg.goal.z,distance,now-home.began,now-home.progressed,leg.target.zone.obstacleRadius);
    return false;
}
void retireDrivingTicket() {
    const auto ticket=navDrivingArrivalTicket.load(std::memory_order_acquire);
    if(!ticket || navArrivalResult.load(std::memory_order_acquire)/2!=ticket) navDrivingArrivalTicket.store(0,std::memory_order_release);
}
const char* stopProducer() {
    // The mod menu accepts only mod feedback. Keep the ordinary Speech
    // setting and repeat history for stops outside that modal context.
    return modMenuActive() && setting(Setting::Speech)?"mod-auto-walk-stop":"auto-walk";
}
void announceStop(const wchar_t* spokenReason) {
    TextPlan announcement;prepareTextPlan(announcement,stopProducer(),false);
    announcement.headline=planConcat(announcement,planLiteral(announcement,L"Auto walk stopped: "),planLiteral(announcement,spokenReason));
    commitTextPlan(announcement);
}
bool stop(const char* reason,const wchar_t* spokenReason=nullptr,bool routeFailure=false) {
    const bool was=engaged.exchange(false),cancelled=cancel.exchange(false); mask=0; stamp=0;messageGuard={};arrivalReleased=false;home={};
    retireDrivingTicket();
    if(waitingTicket) {
        navReplanTicket.compare_exchange_strong(waitingTicket,0,std::memory_order_acq_rel);
        waitingTicket=0;
    }
    if(was) {
        const bool dialogue=!std::strcmp(reason,"dialogue");
        if(spokenReason && pedestalOwnsWalkStop(walking,reason)) spokenReason=nullptr;
        const bool controlLost=!std::strcmp(reason,"native player control disabled");
        const bool battleStop=(dialogue || controlLost || !std::strcmp(reason,"context") ||
            !std::strcmp(reason,"reset") || !std::strcmp(reason,"map changed")) && inBattle();
        if(dialogue && battleStop) spokenReason=L"battle started";
        if(spokenReason) recordLog("auto walk stopped: %s (%ls)",reason,spokenReason);
        else recordLog("auto walk stopped: %s",reason);
#ifdef FFX_DEV_UTILITIES
        if(controlLost && progressGoalKnown)
            recordLog("auto walk control loss: last=%.2f,%.2f,%.2f goal=%.2f,%.2f,%.2f",
                last.x,last.y,last.z,progressGoal.x,progressGoal.y,progressGoal.z);
#endif
        if(!cancelled && setting(Setting::AutoWalk) && (controlLost || battleStop)) {
            // Keep the last field position and room, not a battle actor's pose.
            resumeCancel=false;resumeWhere=last;resumeEpoch=epoch;resumePhase=battleStop?ResumeBattle:ResumeCandidate;
        }
        else resumePhase=ResumeNone;
        if(spokenReason && (!routeFailure || claimNavRouteStopSpeech()))
            announceStop(epoch==generation()?spokenReason:L"map changed");
    }
    return was;
}
// A worker can retire input but cannot read the native route or capture its
// controls. The caller supplies ready speech only for the owner that stopped it.
bool requestStop(const char* reason) {
    startHeld.store(false,std::memory_order_release);
    manualRevision.fetch_add(1,std::memory_order_acq_rel);
    if(nativeGameThread()) return stop(reason);
    const bool was=engaged.exchange(false);
    cancel=true;mask=0;stamp=0;retireDrivingTicket();
    return was;
}
const wchar_t* const ControlDisabled=L"player control disabled";
void mapTransfer(Event&) {
    // The map request can invalidate the route before a control-disable event.
    // Resource callbacks may run off-owner. Use only the published walk kind.
    pendingExitLoss=false;
    if(autoWalkActive() && exitWalk.load()) requestStop("exit transfer");
}
bool retireResumeCandidate() {
    if(resumePhase.load()!=ResumeCandidate) return false;
    const auto reason=nativeFieldControlReason();
    if(resumeEpoch==generation() && currentRoom()==resumeRoom &&
        (scene || (reason && std::wcscmp(reason,ControlDisabled)==0))) return false;
    resumePhase=ResumeNone;return true;
}
bool messageAllowsAssist() {
    if(!messageGuard.candidate) return true;
    const auto state=classifyFieldControls(messageGuard);
    if(state==FieldControlsClassification::Pending) return false;
    if(state==FieldControlsClassification::Blocking) {stop("dialogue",L"dialogue");return false;}
    messageGuard={};return true;
}
unsigned command() {
    if(!messageAllowsAssist() || !engaged || cancel || navRouteObservationPending.load(std::memory_order_acquire) ||
        maskEpoch!=generation() || maskCollisionSerial!=navCollisionSerial() ||
        maskObservationRevision!=navRouteObservationRevision.load(std::memory_order_acquire) || !safe() || nowMs()-stamp.load()>250) return 0;
    const auto panelRevision=maskPanelRevision.load();
    if(panelRevision && !panelMovementFresh(panelRevision,maskPanelAt.load(),GetTickCount64())) return 0;
    return mask.load();
}
void textOpened(Event& e) {
    const auto slot=static_cast<unsigned>(e.args[0]);
    if(slot<8) {
        // Messages already copied the localized page on this same return.
        // Its worker classifies that owned packet. While pending, only synthetic
        // assistance is withheld; original/manual native input stays untouched.
        const auto window=read<uintptr_t>(address(0x14676b0)+slot*4);
        messageGuard=fieldControlsForSource(slot,read<uintptr_t>(window+0x94));
        if(messageGuard.candidate) {messageAllowsAssist();return;}
    }
    stop("dialogue",L"dialogue");
}
// Common 005E is also used by normal exits and authored events. Its owner
// cancels immediately. Queue the reason without interrupting the native message.
bool destinationTookControl() {
    NavLeg leg;
    if(!navLeg(leg)) return false;
    if(leg.target.resetTile) clearNavRoute();
    // An exit can fire before the worker publishes arrival. Test the
    // actual entry region or final point, never an intermediate waypoint.
    const auto player=playerPosition();
    const auto& zone=leg.target.zone;
    // The interpreter can take control on either side of the movement update.
    // Keep just the segment that delivered the current pose.
    if(leg.target.fieldExit && std::abs(player.y-leg.final.y)<=8) {
        const auto from=distanceXZ(last,player)>.1?last:lastMoveFrom;
        if(crossedExitBoundary(zone,from,player)) return true;
    }
    if(!zone.talk && (leg.arrived || (zone.valid && inInteractionZone(zone,player)))) return true;
    return distanceXZ(leg.goal,leg.final)<.01 && std::abs(leg.goal.y-leg.final.y)<.01 &&
        distanceXZ(player,leg.final)<=AutoWalkPointRange && std::abs(player.y-leg.final.y)<=8;
}
void stopForControlLoss() {
    if(autoWalkActive() && destinationTookControl()) stop("arrived");
    else stop("native player control disabled",ControlDisabled);
}
void controlDisabled(Event& event) {
    if(!autoWalkActive() || !walking.fieldExit || epoch!=generation()) {stopForControlLoss();return;}
    if(navigationExitCallback(event,walking.worker) || destinationTookControl()) {stop("exit transfer");return;}
    // A map request can follow this hook in the same field update. Drop
    // steering now. Only an unmatched loss needs a cue on the next update.
    pendingExitLoss=true;
    if(!stop("native player control disabled")) pendingExitLoss=false;
}
void controlRestored(Event&) {if(resumePhase.load()==ResumeCandidate && !inBattle()) resumePhase=ResumeNone;}
// Battle completion can run without intervening field-input updates. Confirm
// the candidate before native completion restores control or reloads the field.
void battleFinished(Event&) {if(resumePhase.load()==ResumeCandidate && !retireResumeCandidate()) resumePhase=ResumeBattle;}
// Input before the next field update must still cancel once the native battle
// flag clears. Battle commands and result confirmation keep the destination.
void cancelFieldResume() {
    const auto phase=resumePhase.load();
    if(phase==ResumeNone) return;
    // Route teardown on a worker has only the published battle phase. Native
    // input can also see the first field frame before serviceResume runs.
    if(nativeGameThread() ? !inBattle() : phase!=ResumeBattle) resumeCancel=true;
}
}
void setNavigationInputAssist(NavigationKeyboardAssist keyAssist,NavigationControllerAssist padAssist) { keyboardAssist=keyAssist;controllerAssist=padAssist; }
void suspendAutoWalk() {
    if(requestStop("reset")) output(L"Auto walk stopped: field reset",false,stopProducer());
}
void stopAutoWalk() {
    cancelFieldResume();
    if(requestStop("cancelled")) output(L"Auto walk stopped: cancelled",false,stopProducer());
}
void handoffAutoWalk(const char* reason) {
    cancelFieldResume();
    requestStop(reason);
}
void cancelAutoWalkResume() {if(resumePhase.load()!=ResumeNone) resumeCancel=true;}
bool toggleAutoWalkOff() {
    if(!autoWalkActive() && !bevelleRailAutoActive() && resumePhase.load()==ResumeNone && !pedestalAssistanceActive()) return false;
    noteBevelleRailInput();
    cancelAutoWalkResume();
    requestStop("cancelled");output(L"Auto walk stopped: cancelled",true,stopProducer());return true;
}
void releaseAutoWalk() {
    if(requestStop("route lost") && claimNavRouteStopSpeech()) output(L"Auto walk stopped: route lost",false,stopProducer());
}
bool autoWalkResumePending() {const int phase=resumePhase.load();return phase==ResumeBattle || phase==ResumeAfter;}
void setAutoWalkResume(AutoWalkResume handler) {resumeHandler=handler;}
bool autoWalkReroutePending() {return reroutePending;}
unsigned autoWalkInputRevision() {return manualRevision.load(std::memory_order_acquire);}
bool autoWalkActive() { return engaged && !cancel; }
bool autoWalkEntrancePending() {return startHeld.load(std::memory_order_acquire) && startHold.entrance;}
bool autoWalkSteeringGoal(Point& goal) {if(!nativeGameThread() || !autoWalkActive()) return false;goal=progressGoal;return true;}

void startAutoWalk() {startAutoWalk(true);}
static void beginWalk(bool announce,unsigned held,bool hold=true,const NavLeg* approved=nullptr);
static void startWalk(bool announce,bool hold,const NavLeg* approved) {
    pendingExitLoss=false;
    resumePhase=ResumeNone;resumeCancel=false;
    rerouted=reroutePending && rerouteInput==manualRevision.load(std::memory_order_acquire);reroutePending=false;
    if(rerouted) announce=false; // The no-progress reroute continues the same walk silently.
    stop("new route",L"new route");
    startHeld.store(false,std::memory_order_release);
    beginWalk(announce,0,hold,approved);
}
void startAutoWalk(bool announce) {startAutoWalk(announce,true);}
void startAutoWalk(bool announce,bool hold) {startWalk(announce,hold,nullptr);}
void startAutoWalk(const NavLeg& leg,bool announce) {
    // Recheck the Bevelle rail after arming so its pending entrance keeps
    // the bounded start hold. Other approved starts need no second read.
    startWalk(announce,true,leg.target.pushControl==7?nullptr:&leg);
}
// True when this update belonged to a held start: the walk it starts has
// already run its first update.
static bool serviceStartHold() {
    if(!startHeld.load(std::memory_order_acquire)) return false;
    const wchar_t* dropped=startHold.epoch!=generation()?L"map changed":
        startHold.input!=manualRevision.load(std::memory_order_acquire)?L"player input":nullptr;
    // A stop request clears the hold itself, and its caller owns the speech.
    if(dropped) {
        if(startHeld.exchange(false)) {
            if(startHold.entrance) cancelPedestal();
            recordLog("auto walk start hold dropped: %ls",dropped);
            if(rerouted || startHold.announce) announceStop(dropped);
        }
        return true;
    }
    beginWalk(startHold.announce,startHold.updates);
    return true;
}
static void beginWalk(bool announce,unsigned held,bool hold,const NavLeg* approved) {
    NavLeg current;
    const auto& leg=approved?*approved:current;
    // A refused player request must not leave an idle push armed. The
    // first steering update still checks the live publication before input.
    const auto unsafe=unsafeReason();
    const bool observing=navRouteObservationPending.load(std::memory_order_acquire);
    const bool known=!unsafe && (approved ?
        leg.epoch==generation() && leg.collisionSerial==navCollisionSerial() : navLeg(current));
    const bool pending=known && (observing || leg.pendingObservation || leg.pendingCollision);
    if(held && !startHeld.load(std::memory_order_acquire)) return;
    // At Bevelle the first press can race publication after arming W13.
    // Keep consent only for that approach, never for a replacement leg.
    const bool armed=pedestalAssistanceActive();
    const bool entrance=armed && announce && known && pedestalEntranceApproach(leg.target);
    const bool lostEntrance=held && startHold.entrance && !entrance;
    if(!known || pending || lostEntrance || leg.arrived || leg.target.inactive || leg.target.butterfly) {
        // Live round 47, Kilika step 10: one start in 44 was refused and the
        // identical retry walked. An overlapped read can return the previous
        // leg, so its other facts are not judged until a complete read.
        if(pending && hold && held<StartHoldUpdates && !lostEntrance && (!armed || (entrance && !leg.pendingCollision))) {
            if(!held) {
                recordLog("auto walk start held: observing=%d pending-observation=%d pending-collision=%d",
                    observing,leg.pendingObservation,leg.pendingCollision);
                startHold={announce,0,manualRevision.load(std::memory_order_acquire),generation(),entrance};
                startHeld.store(true,std::memory_order_release);
            }
            ++startHold.updates;return;
        }
        startHeld.store(false,std::memory_order_release);
        recordLog("auto walk start refused: unsafe=%ls leg=%d observing=%d pending-observation=%d pending-collision=%d arrived=%d inactive=%d butterfly=%d held=%u",
            unsafe?unsafe:L"none",known,observing,leg.pendingObservation,leg.pendingCollision,leg.arrived,leg.target.inactive,leg.target.butterfly,held);
        // The reroute stopped its walk without speech, so its refusal reports
        // that stop. A reached destination is not a failure.
        if(rerouted) {if(unsafe || !leg.arrived) announceStop(unsafe?unsafe:L"no progress");}
        else if(announce) {
            if(pedestalAssistanceActive()) cancelPedestal();
            if(unsafe) announceStop(unsafe);
            else output(L"Auto walk unavailable: the route changed. Request the path again.",false,"auto-walk");
        }
        return;
    }
    startHeld.store(false,std::memory_order_release);
    if(held) recordLog("auto walk start resumed after %u updates",held);
    diveScan=configuredActionKeyboardScan(5);
    for(unsigned i=0;i<4;++i) {
        const auto keys=configuredActionKeyboardScans(i+4);
        swimManualScans[i*2]=keys[0]; swimManualScans[i*2+1]=keys[1];
    }
    diveButton=configuredActionControllerButton(5);
    if(leg.target.swimDepth && ((nativeInputUsesController() && diveButton<0) || (!nativeInputUsesController() && !diveScan))) {
        output(L"Auto walk unavailable: Dive has no configured control",false,"auto-walk"); return;
    }
    if(leg.panelRevision && !panelMovementFresh(leg.panelRevision,leg.panelCapturedAt,GetTickCount64())) {output(noSafePanelRoute,false,"auto-walk");return;}
    walking=leg.target;resumeRoom=currentRoom();exitWalk=walking.fieldExit;
    maskPanelRevision=leg.panelRevision;maskPanelAt=leg.panelCapturedAt;
    panelDrain=PanelDrainFrames;panelPulse=panelBits=0;panelPendingSince=0;
    precision={};precision.seen=playerPosition();inputTrace={};
    panelStride=0;panelSeen=playerPosition();panelWorker=leg.target.worker;panelLocal=leg.target.panelLocal;panelId=leg.target.id;
    epoch=generation(); maskEpoch=epoch; previous=0; octant=-1; best=-1;collisionPendingSince=0;approachPressed=true;cornerReturn=false;progressGoalKnown=false;waypointHeld=false;
    const auto now=nowMs(); improved=movingSince=now; unstickUntil=0;
    lastMoveFrom=last=approachFrom=approachPrevious=playerPosition(); cancel=false;navDrivingArrivalTicket.store(leg.arrivalTicket,std::memory_order_release);engaged=true;
    scans=movementKeys();
    if(announce || leg.panelRevision) {
    TextPlan announcement;prepareTextPlan(announcement,"auto-walk",false);
    announcement.headline=planConcat(announcement,planLiteral(announcement,L"Auto walking to "),planLiteral(announcement,leg.target.name.data()));
    const bool queued=commitTextPlan(announcement);
    // A panel walk starts only after its announcement is queued, and on the
    // next native input update rather than inside this call.
    if(leg.panelRevision) {
        if(!queued) {engaged=false;maskPanelRevision=0;output(noSafePanelRoute,false,"auto-walk");}
        return;
    }
    }
    if(leg.target.zone.contactRadius<=0 || (leg.target.pushControl!=1 && leg.target.pushControl!=2)) updateAutoWalk();
}
// Live round 30 (Macalania step 5): a first walk stalled against a ledge and a
// second walk command succeeded. The existing no-progress decision asks the
// navigation owner for that fresh route once per walk command; a pedestal or
// butterfly route, a used retry or a missing owner stops as before.
void noProgress(const NavLeg& leg,const Point& player) {
    const auto handler=resumeHandler.load();
    // Live Macalania step 6: a guide sphere step at a pedestal routes to
    // its recess row, renamed after the step, which a fresh route cannot find.
    const bool pedestalRoute=leg.target.pushControl || leg.target.zone.obstacleRadius>0 || leg.target.pedestalRecess;
    if(rerouted || pedestalRoute || leg.target.butterfly || !handler) {
        stop("no progress",L"no progress");
        recordLog("auto walk no progress at %.2f %.2f %.2f, waypoint %.2f %.2f %.2f, destination %.2f %.2f %.2f",
            player.x,player.y,player.z,leg.goal.x,leg.goal.y,leg.goal.z,leg.final.x,leg.final.y,leg.final.z);
        if(pedestalRoute && std::abs(player.y-leg.goal.y)>8)
            recordLog("auto walk height mismatch: leg start %.2f %.2f %.2f, rise %.2f, player height deficit %.2f",
                leg.start.x,leg.start.y,leg.start.z,leg.goal.y-leg.start.y,leg.goal.y-player.y);
        return;
    }
    stop("no progress reroute");
    reroutePending=true;rerouteInput=manualRevision.load(std::memory_order_acquire);
    const bool requested=handler(leg.target);
    recordLog("auto walk no progress at %.2f %.2f %.2f, waypoint %.2f %.2f %.2f: fresh route %s",
        player.x,player.y,player.z,leg.goal.x,leg.goal.y,leg.goal.z,requested?"requested":"unavailable");
    if(!requested) {reroutePending=false;announceStop(L"no progress");}
}
void serviceResume() {
    const int phase=resumePhase.load();if(phase==ResumeNone) return;
    if(resumeCancel.exchange(false) || !setting(Setting::AutoWalk)) {resumePhase=ResumeNone;return;}
    if(retireResumeCandidate()) return;
    if(inBattle()) {resumePhase=ResumeBattle;return;}
    if(phase==ResumeCandidate) return;
    // A battle may reload its own field. Accept that generation at battle end;
    // any subsequent reset retires the pending request, even in the same room.
    if(phase==ResumeBattle) {resumePhase=ResumeAfter;resumeEpoch=generation();}
    if(resumeEpoch!=generation()) {resumePhase=ResumeNone;return;}
    if(!safe() || !nativeReaderResourcesReady()) return;
    if(!sameResumeField()) {resumePhase=ResumeNone;recordLog("auto walk resume dropped: room or position changed");return;}
    resumePhase=ResumeNone;
    const auto handler=resumeHandler.load();
    recordLog("auto walk resume after battle: %s",handler && handler(walking)?"requested":"unavailable");
}
void updateAutoWalk() {
    if(pendingExitLoss.exchange(false) && epoch==generation()) announceStop(ControlDisabled);
    if(serviceStartHold()) return;
    if(!engaged) serviceResume();
    // Retire before consulting dialogue guards from the previous map.
    if(engaged && epoch!=generation()) {stop("map changed",L"map changed");return;}
    if(!engaged) {retireDrivingTicket();return;}
    if(!messageAllowsAssist()) {mask=0;return;}
    const auto now=nowMs();
    if(cancel) {stop("player input",L"player input");return;}
    if(const auto reason=unsafeReason()) {
        if(std::wcscmp(reason,ControlDisabled)==0) stopForControlLoss();
        else stop("context",reason);
        return;
    }
    if(previous && now-previous>600) {stop("field update interrupted",L"game paused");return;}
    const auto frameMs=previous?now-previous:0;previous=now;inputTrace.active=false;
    const auto observationRevision=navRouteObservationRevision.load(std::memory_order_acquire);
    if(waitingTicket && now-requestedAt>600) {stop("route update unavailable",L"route blocked",true);return;}
    if(navRouteObservationPending.load(std::memory_order_acquire)) {mask=0;arrivalReleased=false;return;}
    NavLeg leg;
    if(!navLeg(leg)) { stop("route lost",maskPanelRevision.load()?L"floor panel route unavailable. Walk manually.":L"route lost",true); return; }
    if(bool(leg.panelRevision)!=bool(maskPanelRevision.load()) || (leg.panelRevision &&
        (leg.target.worker!=panelWorker || leg.target.panelLocal!=panelLocal || leg.target.id!=panelId ||
         GetTickCount64()-leg.panelCapturedAt>250))) {
        stop("floor panel facts expired",L"floor panel state changed or unavailable. Walk manually.",true);return;
    }
    if(leg.panelRevision && floorPanelScriptActive.load()) {mask=0;panelPulse=0;panelDrain=PanelDrainFrames;return;}
    if(leg.panelRevision && leg.arrived) {stop("arrived");return;}
    if(leg.panelRevision && leg.panelRevision!=floorPanelRevision.load()) {
        if(mask.exchange(0)) {panelPulse=0;panelDrain=PanelDrainFrames;}
        else if(panelDrain) --panelDrain;
        if(!panelPendingSince) {panelPendingSince=now;refreshNavCollision();}
        else if(now-panelPendingSince>=250) stop("floor panel update pending",L"floor panel state unavailable. Walk manually.",true);
        return;
    }
    panelPendingSince=0;
    maskPanelRevision=leg.panelRevision;maskPanelAt=leg.panelCapturedAt;
    navDrivingArrivalTicket.store(leg.arrivalTicket,std::memory_order_release);
    if(waitingTicket) {
        mask=0;
        if(leg.arrivalTicket==waitingTicket || leg.pendingObservation || leg.pendingCollision) return;
        waitingTicket=0;octant=-1;unstickUntil=0;movingSince=now;progressGoalKnown=false;
    }
    if(leg.pendingObservation) {mask=0;arrivalReleased=false;return;}
    // Withhold only synthetic input while the worker rebuilds a changed gate.
    // No wait occurs on this owner. An unavailable result stops immediately;
    // a pending result has the existing600ms field-recovery bound.
    if(leg.pendingCollision) {
        mask=0;
        if(!collisionPendingSince) collisionPendingSince=now;
        else if(now-collisionPendingSince>600) stop("collision route update unavailable",L"route blocked",true);
        return;
    }
    if(collisionPendingSince) {collisionPendingSince=0;octant=-1;unstickUntil=0;movingSince=improved=now;best=-1;}
    maskCollisionSerial=leg.collisionSerial;
    if(leg.target.inactive) { stop("destination inactive",L"destination inactive",true); return; }
    if(!leg.arrived && leg.epoch!=epoch) { stop("map changed",L"map changed"); return; }
    const auto player=playerPosition();
    if(!std::isfinite(player.x) || !std::isfinite(player.y) || !std::isfinite(player.z)) { stop("unreadable player",L"player position unavailable"); return; }
    const double delta=distanceXZ(player,last);
    if(delta>55.65) { stop("player relocated",L"player relocated"); return; }
    precision.stride=std::max(precision.stride,distanceXZ(player,precision.seen));precision.seen=player;
    inputTrace.active=leg.target.pushControl>=1 && leg.target.pushControl<=2;
    inputTrace.at=now;inputTrace.dt=frameMs;inputTrace.target=leg.goal;inputTrace.world={};
    panelStride=std::max(panelStride,distanceXZ(player,panelSeen));panelSeen=player;
    double panelSlack=0;
    if(leg.panelRevision) {
        // The worker has already subtracted the copied collision body radius.
        // Native input uses only the certified tube around this one segment.
        const double dx=leg.goal.x-leg.start.x,dz=leg.goal.z-leg.start.z,len=dx*dx+dz*dz;
        const double t=len?std::clamp(((player.x-leg.start.x)*dx+(player.z-leg.start.z)*dz)/len,0.0,1.0):0;
        const Point nearest{leg.start.x+t*dx,player.y,leg.start.z+t*dz};
        panelSlack=leg.panelCorridor-distanceXZ(nearest,player);
        if(panelSlack<=0) {stop("floor panel clearance",L"floor panel too close. Walk manually.",true);return;}
    }
    if(!leg.panelRevision && pedestalWalkLeg(leg,player)) {mask=0;return;}
    if(leg.arrived) {
        const auto& target=leg.target;
        if(target.butterfly || target.swimDepth || !target.zone.valid || target.zone.crossing) {
            if(!target.butterfly && !target.swimDepth) faceNavigationTarget(target);
            stop("arrived");return;
        }
        mask=0;
        const bool needsInteraction=!target.pushControl || pedestalSocketTarget(target);
        const bool outside=target.zone.talk && needsInteraction && !inInteractionZone(target.zone,player);
        if(outside) {
            if(homeInteraction(leg,player,now,observationRevision)) return;
        } else {
            if(!arrivalReleased) {arrivalReleased=true;arrivalPrevious=player;return;}
            // The zone check waits for the released pose to rest. One frame
            // after release a Kilika sphere approach was still coasting out.
            if(distanceXZ(player,arrivalPrevious)>.05) {arrivalPrevious=player;return;}
        }
        // Only a push stand may end outside its zone; a guided sphere step
        // at a pedestal must face its recess like the recess itself.
        const auto* facingFailure=outside?"outside zone":faceNavigationTargetReason(target);
        if(facingFailure && needsInteraction) {
            reportNavArrival(leg,false);
            recordLog("auto walk arrival rejected: reason %s, player %.2f %.2f %.2f, type %u, rect width %.2f depth %.2f angle %.4f, range %.2f base %.2f extra %.2f height %.2f, edgeXZ %.3f, goal %.2f %.2f %.2f",
                facingFailure,
                player.x,player.y,player.z,
                target.zone.shape,target.zone.width,target.zone.depth,target.zone.angle,
                target.zone.range,
                target.zone.talkRangeBase,target.zone.extraTalkRange,target.zone.height,
                signedZoneEdgeDistanceXZ(target.zone,player),leg.goal.x,leg.goal.y,leg.goal.z);
            stop("arrived outside the interaction zone",L"not in interaction range");return;
        }
        reportNavArrival(leg,true);
        stop("arrived");return;
    }
    arrivalReleased=false;
    // A reached detour must not steer back to its old waypoint while the
    // preparation owner advances it. A new copied leg releases this hold.
    if(waypointHeld && (distanceXZ(heldWaypoint,leg.goal)>.01 || distanceXZ(heldStart,leg.start)>.01 || heldCollision!=leg.collisionSerial)) waypointHeld=false;
    if(distanceXZ(leg.goal,leg.final)>.1 && std::abs(player.y-leg.goal.y)<=8 &&
        (leg.target.zone.contactRadius>0 || leg.target.zone.obstacleRadius>0) && distanceXZ(player,leg.goal)<=1) {
        if(!waypointHeld) {waypointAt=now;refreshNavCollision();}
        waypointHeld=true;heldWaypoint=leg.goal;heldStart=leg.start;heldCollision=leg.collisionSerial;
    }
    if(waypointHeld) {
        if(leg.target.pushControl<1 || leg.target.pushControl>2 || now==waypointAt) {mask=0;return;}
        const auto& zone=leg.target.zone;const auto side=zone.approach;
        const auto axial=[&](Point p) {return (p.x-zone.center.x)*side.x+(p.z-zone.center.z)*side.z;};
        const auto across=[&](Point p) {return (p.x-zone.center.x)*side.z-(p.z-zone.center.z)*side.x;};
        const bool radial=zone.valid && zone.contactRadius>0 && !zone.talk && distanceXZ(side,{})>.9 &&
            std::abs(across(leg.goal))<.01 && std::abs(across(leg.final))<.01 &&
            axial(leg.goal)>axial(leg.final) && axial(leg.final)>=zone.contactRadius+.1;
        if(radial) {leg.start=leg.goal;leg.goal=leg.final;}
        else {
            mask=0;
            if(now-waypointAt>=250 || distanceXZ(player,heldWaypoint)>1.5) stop("pedestal waypoint replan",L"pedestal waypoint unavailable");
            return;
        }
    }
    if(leg.target.swimDepth) {
        if(!swimmingGoalActive(leg.target) || player.y>250) { stop("swimming transition",L"swimming transition"); return; }
        const double depth=std::max(0.0,251-player.y)+distanceXZ(player,leg.final);
        if(best<0 || depth<best-1) { best=depth; improved=now; }
        else if(now-improved>=15000) { stop("no diving progress",L"no diving progress"); return; }
        last=player;
        if(distanceXZ(player,leg.goal)<=.1) {mask=16;stamp=now;maskObservationRevision=observationRevision;return;}

    }
    if(!leg.target.swimDepth) {
        if(delta>.1) { lastMoveFrom=last;last=player; movingSince=now; }
        if(!progressGoalKnown || distanceXZ(progressGoal,leg.goal)>.1) {
            progressGoal=leg.goal;progressGoalKnown=true;best=-1;improved=now;cornerReturn=false;
            // Live round 38 logged no waypoint before a stall; a pedestal route has few.
            if(leg.target.pushControl || leg.target.zone.obstacleRadius>0 || leg.target.pedestalRecess)
                recordLog("auto walk waypoint %.2f %.2f %.2f at %.2f %.2f %.2f",leg.goal.x,leg.goal.y,leg.goal.z,player.x,player.y,player.z);
        }
        const double distance=distanceXZ(player,leg.goal);
        if(best<0 || distance<best-1) { best=distance; improved=now; }
        const bool blocked=now-movingSince>1800 && now>=unstickUntil;
        // Rebuild against the owned destination itself, including a named
        // recess sharing a worker with a push. Never replay a command by name.
        if((blocked || now-improved>=15000) && !rerouted && leg.arrivalTicket && !leg.panelRevision &&
            !leg.target.butterfly && !leg.target.pushControl && leg.target.zone.valid && leg.target.zone.talk && !leg.target.zone.crossing) {
            rerouted=true;waitingTicket=leg.arrivalTicket;requestedAt=now;mask=0;
            navReplanTicket.store(waitingTicket,std::memory_order_release);
            refreshNavCollision();
            recordLog("auto walk replan ticket=%u player=%.2f,%.2f,%.2f goal=%.2f,%.2f,%.2f",
                waitingTicket,player.x,player.y,player.z,leg.goal.x,leg.goal.y,leg.goal.z);
            return;
        }
        else if(now-improved>=15000) { noProgress(leg,player); return; }
    }
    if(!leg.target.swimDepth && now-movingSince>1800 && now>=unstickUntil) {
        if(leg.panelRevision) {stop("floor panel route stalled",L"safe floor panel route blocked. Walk manually.",true);return;}
        if(leg.target.butterfly) { stop("butterfly route stalled",L"butterfly route stalled"); return; }
        refreshNavCollision();
        if(leg.target.pushControl>=1 && leg.target.pushControl<=2 && leg.target.zone.valid && leg.target.zone.contactRadius>0) {stop("pedestal stopped before handoff",L"pedestal approach blocked");return;}
        if(!navLeg(leg) || leg.arrived) { stop("replan unavailable",L"route blocked",true); return; }
        if(leg.pendingObservation || leg.pendingCollision) {mask=0;return;}
        const bool pedestalRoute=leg.target.pushControl || leg.target.zone.obstacleRadius>0;
        if(!pedestalRoute) unstickRight=!unstickRight;
        unstickUntil=pedestalRoute?0:now+700;movingSince=now;
        recordLog("auto walk %s at %.2f %.2f %.2f",pedestalRoute?"pedestal replan":"bounded sidestep/replan",player.x,player.y,player.z);
    }
    Point steer=leg.goal;
    const auto x=leg.goal.x-leg.start.x,z=leg.goal.z-leg.start.z,length2=x*x+z*z;
    const auto& zone=leg.target.zone;
    const bool contactPedestal=leg.target.pushControl>=1 && leg.target.pushControl<=2 && zone.valid &&
        (zone.contactRadius>0 || (!zone.talk && zone.range>0 && distanceXZ(zone.approach,{})>.9));
    // The recess is the destination, but its detour still follows the
    // pedestal ring. A full stride coasts across the next short turn.
    const bool pedestalDetour=zone.contactObstacle && zone.obstacleRadius>0 && !leg.panelRevision && distanceXZ(leg.goal,leg.final)>.1 &&
        distanceXZ(player,zone.obstacle)<zone.obstacleRadius+ContactPedestalStepBand;
    const bool finalStand=(leg.target.pushControl==3 || leg.target.pushControl==4) && zone.valid && zone.shape==3 && !zone.talk &&
        distanceXZ(leg.goal,leg.final)<.01 && distanceXZ(player,leg.final)<12;
    const bool axialContact=contactPedestal && zone.contactRadius>0 && distanceXZ(zone.approach,{})>.9 &&
        std::abs((leg.goal.x-zone.center.x)*zone.approach.z-(leg.goal.z-zone.center.z)*zone.approach.x)<.01;
    if(finalStand) steer=zone.center;
    else if(axialContact && distanceXZ(leg.goal,leg.final)<.01) {
        // Centre before following the last radial leg into contact.
        const auto side=zone.approach;
        const double across=(player.x-zone.center.x)*side.z-(player.z-zone.center.z)*side.x;
        if(std::abs(across)>1) steer={player.x-across*side.z,player.y,player.z+across*side.x};
    } else if(axialContact) steer=leg.goal;
    else if(length2>.001) {
        const auto along=((player.x-leg.start.x)*x+(player.z-leg.start.z)*z)/length2,t=std::clamp(along,0.0,1.0);
        Point nearest{leg.start.x+t*x,player.y,leg.start.z+t*z};
        const bool off=distanceXZ(nearest,player)>.35;
        if(off) {
            const auto lead=std::min(1.0,t+2/std::sqrt(length2));
            steer={leg.start.x+lead*x,player.y,leg.start.z+lead*z};
        }
        // Live rounds 46 and 47, Macalania step 5: a run passed the foot of
        // the ramp by 2.86 units before the leg turned 119 degrees. The run
        // back crossed the new leg at speed and climbed the ramp again, where
        // the walk stalled against its open edge. The leg follows the floor
        // only on its own line, so return to that line in steps.
        const bool ordinary=!leg.target.pushControl && zone.obstacleRadius<=0 && zone.contactRadius<=0 &&
            !leg.target.pedestalRecess && !leg.target.butterfly && !leg.target.swimDepth && !leg.panelRevision;
        // A waypoint is passed within one unit, so the player can be short of
        // a gentle turn and still behind its leg. Only a run that was going
        // against the new leg has overrun a hairpin.
        const bool against=(last.x-lastMoveFrom.x)*x+(last.z-lastMoveFrom.z)*z<0;
        if(!off) cornerReturn=false;
        else if(ordinary && along<0 && against && !cornerReturn) {
            cornerReturn=true;
            recordLog("auto walk corner return at %.2f %.2f %.2f, leg start %.2f %.2f %.2f",
                player.x,player.y,player.z,leg.start.x,leg.start.y,leg.start.z);
        }
    } else cornerReturn=false;
    double pan=0,front=0;
    if(!relativeBearing({steer.x-player.x,0,steer.z-player.z},pan,front)) { stop("camera unavailable",L"camera unavailable"); return; }
    inputTrace.target=steer;inputTrace.world={steer.x-player.x,0,steer.z-player.z};
    const auto degrees=std::atan2(pan,front)*180/3.14159265358979323846;
    int desired=(static_cast<int>(std::round(degrees/45))+8)&7;
    const bool contactStep=contactPedestal && distanceXZ(leg.goal,leg.final)<2 &&
        (zone.contactRadius==0 || distanceXZ(player,zone.center)<std::max(zone.contactRadius,zone.obstacleRadius)+ContactPedestalStepBand);
    if(!finalStand && !axialContact && !leg.panelRevision && !contactStep && !pedestalDetour && octant>=0 && desired!=octant) {
        auto difference=degrees-octant*45; while(difference>180) difference-=360; while(difference< -180) difference+=360;
        const int gap=std::abs(desired-octant);
        if(std::abs(difference)<=32.5 || ((gap==1 || gap==7) && now-octantSince<250)) desired=octant;
    }
    if(desired!=octant) { octant=desired; octantSince=now; }
    if(now<unstickUntil) desired=(desired+(unstickRight?2:6))&7;
    // Live Djose: a full-speed run coasts 6-10 units after release, past a
    // socket face, switch box or Kilika sphere. Near a precise or reachless talk box, step the way a
    // player taps: hold until the native pose moves, then release until it
    // rests. A press is never dropped before the game has read it.
    // Live Kilika step 15: a run cannot follow the ring round a contact
    // pedestal. It touched the body twice and crossed the push lane without
    // resting. Every leg beside that body is stepped the same way.
    if(!pedestalDetour && !axialContact && (cornerReturn || (((finalStand && leg.target.pushControl==4) || (zone.talk && (zone.preciseTalk || (zone.shape==3 && zone.range<=0))) || pedestalSocketTarget(leg.target) || contactPedestal) && distanceXZ(leg.goal,leg.final)<2 && distanceXZ(player,leg.final)<12) ||
        (contactPedestal && distanceXZ(player,zone.center)<std::max(zone.contactRadius,zone.obstacleRadius)+ContactPedestalStepBand))) {
        if(!approachPressed && distanceXZ(player,approachPrevious)<=.05) {approachPressed=true;approachFrom=player;}
        else if(approachPressed && distanceXZ(player,approachFrom)>=.3) approachPressed=false;
        approachPrevious=player;
        if(!approachPressed) {mask=0;stamp=now;maskObservationRevision=observationRevision;return;}
    } else {approachPressed=true;approachFrom=approachPrevious=player;}
    // Keep movement through input polls until the copied endpoint requests a
    // release. Its subsequent stationary pose owns the socket handoff.
    if(leg.panelRevision) {
        // Native 82D180 ramps by 32/256 per field frame. Start from rest,
        // bound the whole pulse including coast, then drain before turning.
        const auto bits=octMasks[desired];
        if(panelPulse && panelBits!=bits) panelPulse=0;
        if(!panelPulse && panelDrain) {--panelDrain;mask=0;stamp=now;maskObservationRevision=observationRevision;return;}
        if(!panelPulse) {
            unsigned frames=2;
            const auto stride=4*panelStride; // A cold two-frame pulse reaches 64/256.
            const auto travel=[&](unsigned n) {return std::sqrt(2.0)*stride*(n*n-2)/8;};
            // Two frames from rest peak at 64/256. Adjacent 32/256 frames
            // stay below deadzone 48 even diagonally. 1.65 units is the
            // digital walking stride per field frame.
            const auto bound=stride>0?travel(frames):std::sqrt(2.0)*1.65*64/256;
            if(bound>=panelSlack) {stop("floor panel pulse clearance",L"floor panel too close. Walk manually.",true);return;}
            const auto room=std::min(panelSlack,distanceXZ(player,leg.goal));
            while(stride>0 && frames<8 && travel(frames+1)<room) ++frames;
            panelBits=bits;panelPulse=frames;panelDrain=PanelDrainFrames;
        }
        --panelPulse;mask=panelBits;stamp=now;maskObservationRevision=observationRevision;return;
    }
    mask=precisionInput(octMasks[desired] | (leg.target.swimDepth?16u:0u),leg,player,pedestalDetour); stamp=now;
    maskObservationRevision=observationRevision;
}
void autoWalkReaderModifier(bool held) {readerModifier=held;}
void autoWalkReaderHook(bool held) {hookModifier=held;}
bool autoWalkReaderChord(unsigned vk) {
    return (readerModifier || hookModifier) && (autoWalkActive() || resumePhase.load()!=ResumeNone || pedestalAssistanceActive()) &&
        (vk=='W' || vk=='A' || vk=='S' || vk=='D' || vk==VK_UP || vk==VK_DOWN ||
            vk==VK_LEFT || vk==VK_RIGHT || vk==VK_ESCAPE || vk==VK_RETURN);
}
void autoWalkPlayerInput(unsigned vk) {
    if(readerModifier || hookModifier) return;
    pedestalPlayerInput(vk);
    if(pedestalConsentVk(vk) || readerModifier) return;
    const bool movement=vk=='W' || vk=='A' || vk=='S' || vk=='D' || vk==VK_UP || vk==VK_DOWN || vk==VK_LEFT || vk==VK_RIGHT;
    if(movement || vk==VK_ESCAPE) cancelFieldResume();
    if(movement || vk==VK_ESCAPE || vk==VK_RETURN) {
        manualRevision.fetch_add(1,std::memory_order_acq_rel);
        noteBevelleRailInput();
        cancel=true; mask=0;
    }
}
void autoWalkPlayerKeyboard(uint8_t* keys);
// A key pressed while the mod menu is open stays the menu's until it is released, so
// the Enter that picks "Read path to current step" does not cancel the walk it starts.
// Auto walk and the pedestal approach see only the player's keys.
void autoWalkKeyboard(uint8_t* keys) {
    static std::array<bool,256> menuHeld{};
    std::array<uint8_t,256> menuKeys{};
    const bool menu=modMenuActive();
    for(unsigned i=0;i<256;++i) {
        menuHeld[i]=(keys[i]&0x80) && (menuHeld[i] || menu);
        if(menuHeld[i]) {menuKeys[i]=keys[i];keys[i]=0;}
    }
    autoWalkPlayerKeyboard(keys);
    for(unsigned i=0;i<256;++i) if(menuHeld[i] && !keys[i]) keys[i]=menuKeys[i];
}
void autoWalkPlayerKeyboard(uint8_t* keys) {
    bool modifier=hookModifier.load();
    for(unsigned scan:readerModifierScans) if(keys[scan]&0x80) modifier=true;
    for(unsigned i=0;i<256;++i) {
        const bool down=(keys[i]&0x80)!=0;
        readerOwned[i]=down && (readerOwned[i] || (modifier && !physicalDown[i]));
        physicalDown[i]=down;
    }
    const auto player=[&](unsigned scan) {return (keys[scan]&0x80) && !readerOwned[scan];};
    std::array<uint8_t,256> playerKeys{};
    for(unsigned i=0;i<256;++i) if(!readerOwned[i]) playerKeys[i]=keys[i];
    pedestalKeyboardInput(playerKeys.data());
    bool physical=false;
    for(unsigned scan:cancelScans) if(player(scan) && !pedestalConsentKey(scan)) physical=true;
    for(unsigned scan:scans) if(player(scan) && !pedestalConsentKey(scan)) physical=true;
    if(physical) {manualRevision.fetch_add(1,std::memory_order_acq_rel);noteBevelleRailInput();}
    bool moved=false;
    for(unsigned scan:cancelScans) if(scan!=0x1c && scan!=0x01 && player(scan)) moved=true;
    for(unsigned scan:scans) if(player(scan)) moved=true;
    if(moved || player(0x01)) cancelFieldResume();
    if(const auto assist=keyboardAssist.load()) {
        assist(playerKeys.data());
        for(unsigned i=0;i<256;++i) if(!readerOwned[i]) keys[i]=playerKeys[i];
    }
    if(!engaged) return;
    // Raw physical buffer is checked before adding configured movement bits. Held-state
    // edge tracking must retain this original buffer, never injected keys.
    for(unsigned scan:cancelScans)
        if(player(scan) && !pedestalConsentKey(scan)) { cancel=true; mask=0; return; }
    const auto bits=command();
    for(unsigned i=0;i<scans.size();++i) if(player(scans[i])) { cancel=true; mask=0; return; }
    if(mask.load()&16) for(auto scan:swimManualScans) if(scan && player(scan)) { cancel=true; mask=0; return; }
    // A reader chord such as Insert+Down must not steer the character either.
    const auto strip=[&](unsigned scan) {if(scan && readerOwned[scan]) keys[scan]=0;};
    for(unsigned scan:cancelScans) strip(scan);
    for(unsigned scan:scans) strip(scan);
    for(unsigned scan:swimManualScans) strip(scan);
    if(bits&16) {
        if(diveScan) keys[diveScan]|=0x80; else { cancel=true; mask=0; }
    }
    for(unsigned i=0;i<scans.size();++i) if(bits&(1u<<i)) keys[scans[i]]|=0x80;
    unsigned first=0,second=0;
    for(unsigned i=0;i<scans.size();++i) if(bits&(1u<<i)) {if(!first) first=scans[i];else second=scans[i];}
    tracePedestalInput(bits,0,0,first,second);
}
void autoWalkController(pad::State& state) {
    const auto consent=pedestalConsentButtons();
    const bool physical=std::abs(int(state.lx))>=5000 || std::abs(int(state.ly))>=5000 ||
        std::abs(int(state.rx))>=5000 || std::abs(int(state.ry))>=5000 ||
        (state.lt>=30 && !(consent&pad::bit(pad::LT))) || (state.rt>=30 && !(consent&pad::bit(pad::RT))) || (state.held&~consent);
    if(physical) {manualRevision.fetch_add(1,std::memory_order_acq_rel);noteBevelleRailInput();}
    if(std::abs(int(state.lx))>=5000 || std::abs(int(state.ly))>=5000 ||
        (state.held&(pad::bit(pad::Up)|pad::bit(pad::Down)|pad::bit(pad::Left)|pad::bit(pad::Right)))) cancelFieldResume();
    if(const auto assist=controllerAssist.load()) assist(state);
    if(!engaged) return;
    const bool manual=std::abs(int(state.lx))>=5000 || std::abs(int(state.ly))>=5000 ||
        std::abs(int(state.rx))>=5000 || std::abs(int(state.ry))>=5000 ||
        (state.lt>=30 && !(consent&pad::bit(pad::LT))) || (state.rt>=30 && !(consent&pad::bit(pad::RT)));
    if(manual || (state.held&~consent)) { cancel=true; mask=0; return; }
    if(messageGuard.candidate && classifyFieldControls(messageGuard)==FieldControlsClassification::Pending) return;
    if(maskCollisionSerial!=navCollisionSerial()) return;
    const auto bits=command();
    if(!bits) {tracePedestalInput(0,0,0);return;}
    if(bits&16) {
        if(diveButton<0) { cancel=true; mask=0; return; }
        if(diveButton==pad::LT) state.lt=255;
        else if(diveButton==pad::RT) state.rt=255;
        else state.held|=pad::bit(diveButton);
    }
    state.lx=static_cast<int16_t>((bits&8?24000:0)-(bits&2?24000:0));
    state.ly=static_cast<int16_t>((bits&1?24000:0)-(bits&4?24000:0));
    tracePedestalInput(bits,state.lx,state.ly);
}
namespace {
void movementModeBefore(Event& e) {
    e.before[0]=e.args[0]==read<uintptr_t>(address(0xf00740)) && read<uint8_t>(e.args[0]+0x185)!=e.args[1];
}
void movementModeAfter(Event& e) { if(e.before[0]) { stop("movement mode changed",L"movement mode changed"); resetNavAudio(); } }
}
void installAutoWalk() {
    hook(0x42b260,movementModeBefore,movementModeAfter);
    hook(0x46fed0,mapTransfer,nullptr);
    hook(map_transition::Initialize,mapTransfer,nullptr);
    // Inspect the installed source after the native language selection.
    // The native dialogue/control guard already blocks injection mid-call.
    hook(0x4b8980,nullptr,textOpened);
    hook(0x471980,controlDisabled,nullptr); // verified native player-control disable
    hook(0x471a50,nullptr,controlRestored); // Common 005D ends a nonbattle takeover
    hook(0x382730,battleFinished,nullptr); // verified native battle completion
}
}
