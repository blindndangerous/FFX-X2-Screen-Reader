#include "owned_nav_target.hpp"
#include "navigation_observations.hpp"
// The configured push action supplies consent; original scripts own movement.
#include "pedestal.hpp"
#include "camera_direction.hpp"
#include "pedestal_approach.hpp"
#include "pedestal_rvas.hpp"
#include "camera_direction.hpp"
#include "text_plan.hpp"
#include "auto_walk.hpp"
#include "nav_audio.hpp"
#include "movement_keys.hpp"
#include "settings.hpp"
#include "text_plan.hpp"
#include "mod_menu.hpp"
#include "utilities.hpp"
#include <atomic>
#include <cmath>
#include <algorithm>
#include <cstring>
namespace ffx {
#ifdef FFX_READER_TEST
uint64_t pedestalClock();
#else
static uint64_t pedestalClock() {return GetTickCount64();}
#endif
namespace {
struct Session {
    NativeRouteTarget target;
    UtilityScript script;
    PedestalPlan plan;
    unsigned epoch=0,segment=0,consent=0;
    std::array<unsigned,3> directions{};
    bool held=false,owned=false,started=false,single=false,stopping=false,approaching=false,crossing=false,contact=false,committed=false,waitingShape=false;
    bool walk=false,ended=false,recovering=false,offSide=false,moving=false,routed=false,approachFaced=false;
    unsigned walkInput=0,attempts=0,failures=0,shortPushes=0,strays=0,requests=0,announcedDirection=0;
    double touch=0;
    Point pushFrom;
    uintptr_t signal=0,pawn=0;
    uint64_t previous=0,progress=0;
    Point last,lastPlayer;
    PedestalApproachProgress approachProgress;
    nav::CopiedCamera pushCamera;
    uint64_t approachLog=0;

} active;
// Off-side touches made while the walk routes round to the push face, before
// contact. Counted apart from contacts that should have pushed.
constexpr unsigned StrayTouchLimit=8;
std::atomic<bool> armed{false},manual{false};
unsigned drain=0,injected=0,published=0;
std::atomic<unsigned> cancelRevision{1};
unsigned observedCancel=1;
struct {unsigned epoch=0;uintptr_t chunk=0;unsigned allocation=0;int worker=-1;double radius=0;unsigned control=0,local=0,id=0;} remembered;
void haltWalk() {
    if(autoWalkActive()) handoffAutoWalk("pedestal handoff");
    active.walkInput=autoWalkInputRevision();
}
thread_local uintptr_t interpreter=0;
thread_local unsigned interpreterEpoch=0;
// A touch by an ordinary auto walk (not a push) that the Kilika or Besaid
// pedestal script turned into a push start.
bool walkSeen=false,strayResume=false,strayWalk=false;
// Resumes are counted per walk the player started, not per elapsed time or
// route leg: every resume reroutes, so its next waypoint always differs.
unsigned strayResumes=0,strayInput=0;
constexpr unsigned StrayResumeLimit=2;
// The touched pedestal worker, and whether its contact entry has returned.
uintptr_t strayPedestal=0;
bool strayEnded=false;
// The route keeps its touched target only while this resume is pending.
void setStrayResume(bool pending,int worker=-1) {strayResume=pending;navContactHoldWorker.store(pending?worker:-1,std::memory_order_release);}
const wchar_t* const StrayStopped=L"Auto walk stopped: pedestal touched";
bool fieldControl() {
    const auto controller=read<uintptr_t>(address(0xf26ae8));
    return controller && (read<uint8_t>(controller)&2) && read<uintptr_t>(address(0xf00740));
}
void suppress(unsigned mask) {
    for(const auto rva:pedestal_rva::aggregates)
        write<uint16_t>(address(rva),static_cast<uint16_t>(read<uint16_t>(address(rva))&~mask));
}
void inject(unsigned bits) {
    const auto held=read<uint16_t>(address(pedestal_rva::Held))&~(bits?pedestalInputMask(0xf000):0u);
    published|=bits&~held;
    write<uint16_t>(address(pedestal_rva::Held),static_cast<uint16_t>(held|bits));
    write<uint16_t>(address(pedestal_rva::Pressed),static_cast<uint16_t>(read<uint16_t>(address(pedestal_rva::Pressed))|(bits&~injected)));
    injected=bits;
}
// Push direction relative to the camera, copying the camera basis used.
const wchar_t* pushBearing(nav::CopiedCamera& camera) {
    const auto goal=active.plan.moves[active.segment].goal;
    camera.valid=cameraBasis(camera.forward,camera.right);
    return cameraDirectionLabel({goal.x-active.target.position.x,0,goal.z-active.target.position.z},camera.forward,camera.valid);
}
void announcePush() {
    if(active.announcedDirection==active.plan.moves[active.segment].held) return;
    active.announcedDirection=active.plan.moves[active.segment].held;
    const auto bearing=pushBearing(active.pushCamera);
    wchar_t text[64]{};swprintf_s(text,L"Pushing pedestal %s",bearing);
    output(text,false,"pedestal-push");
    pedestalPushOwnsCamera.store(true,std::memory_order_release);
}
// After a leg's direction was spoken, a camera cut (same rule as the field
// cue) re-speaks it from the new camera. A slow pan never counts.
void watchPushCamera() {
    if(active.segment>=active.plan.moves.size() || active.announcedDirection!=active.plan.moves[active.segment].held) return;
    nav::CopiedCamera camera;const auto bearing=pushBearing(camera);
    const bool cut=nav::cameraCut(active.pushCamera,camera);active.pushCamera=camera;
    if(!cut) return;
    wchar_t text[80]{};swprintf_s(text,L"Camera changed. Pushing pedestal %s.",bearing);
    output(text,false,"pedestal-push");
}
void endSession(const char* reason,bool announce=false) {
    pedestalPushOwnsCamera.store(false,std::memory_order_release);
    if(published) suppress(published);
    if(armed || active.epoch) {
        if(active.held) drain|=active.consent;
        recordLog("pedestal assistance stopped: %s",reason);
        if(announce) output(L"Pedestal assistance stopped",false,"pedestal-push");
    }
    armed=false;manual=false;active={};injected=published=0;publishPedestalConsent(0);
    // Only the fixed target/plan and qualified eight-character script carrier
    // remain. Resetting this Native-owned session needs no container retirement.
}
void stop(const char* reason,bool announce=false) {
    if(armed || active.epoch) haltWalk();
    endSession(reason,announce);
}
void stalledApproach(const PedestalPlan& live,Point position) {
    Point forward,right;
    const bool camera=cameraBasis(forward,right);
    const auto goal=live.moves.empty()?position:live.moves.front().goal;
    const Point side{position.x-goal.x,0,position.z-goal.z};
    stop("approach made no net progress");
    TextPlan cue;prepareTextPlan(cue,"pedestal-push",false);
    cue.headline=planLiteral(cue,L"Pedestal assistance stopped. No progress toward the push position. Walk into the pedestal from the ");
    const auto direction=camera && distanceXZ(position,goal)>.1?cameraDirectionLabel(side,forward,true):L"announced";
    cue.headline=planConcat(cue,cue.headline,planLiteral(cue,direction));
    cue.headline=planConcat(cue,cue.headline,planLiteral(cue,L" side to push it manually."));
    commitTextPlan(cue);
}
// Retire the route on the native completion event before a later copied
// inactive target can rebuild it or announce a failure.
void retireRoute() {
    NavLeg leg;
    if(navLeg(leg) && leg.target.worker==active.target.worker) clearNavRoute();
}
void finishPush(const char* reason) {
    retireRoute();
    output(active.target.pushControl==6?L"Pedestal activated":L"Pedestal push complete",false,"pedestal-push");
    stop(reason);
}
bool context() {
    if(!setting(Setting::AutoWalk) || !gameFocused() || scene || inBattle() || modMenuActive() || utilityConsoleActive()) return false;
    using Mode=int(__cdecl*)();
    return reinterpret_cast<Mode>(address(0x46c840))()==0;
}
unsigned pc(uintptr_t worker,const UtilityScript& script) {
    const auto signal=read<uintptr_t>(worker+0x90);
    const auto level=read<uint8_t>(worker+0x32);
    const auto type=read<uint8_t>(read<uintptr_t>(worker));
    if(!signal || level>((type==5 || type==6)?1u:8u) || (read<uint8_t>(signal+0xe)&15)!=level)
        return 0xffffffff;
    const auto code=script.chunk+script.codeOffset;
    const auto cursor=read<uintptr_t>(worker+0x12c+level*0x4c+0x18);
    return cursor>=code && cursor<code+script.length?static_cast<unsigned>(cursor-code):0xffffffff;
}
unsigned pc(uintptr_t worker) {return pc(worker,active.script);}
#include "pedestal_callbacks.inc"
bool enterContact() {
    auto& z=active.target.zone;
    const auto radius=z.contactRadius,lo=z.contactMinY,hi=z.contactMaxY;const auto side=z.approach;
    z={};z.shape=1;z.center=active.target.position;z.range=radius-.15;z.height=-1;
    z.contactMinY=lo;z.contactMaxY=hi;z.approach=side;z.valid=std::isfinite(radius) && radius>.5;
    if(!z.valid) {stop("contact target unavailable",true);return false;}
    active.contact=true;
    const auto player=playerPosition();
    recordLog("pedestal contact latch: player offset %.2f %.2f, approach %.0f %.0f",
        player.x-active.target.position.x,player.z-active.target.position.z,side.x,side.z);
    announcePush();
    nav::requestNavigationScene();return true;
}
// The pose left the last one sampled by updatePedestalInput.
bool poseMoved(Point player) {return distanceXZ(player,active.lastPlayer)>.1;}
bool contactReady(Point player) {
    const auto& target=active.target;
    if(inInteractionZone(target.zone,player)) return true;
    // A completed native push leaves Tidus inside the staging ring. The next
    // push-side touch is already qualified; backing out creates a needless loop.
    return target.pushControl<=2 && !active.contact && target.zone.contactRadius>0 &&
        distanceXZ(player,target.position)<=target.zone.contactRadius+2 &&
        pedestalPushSide(target.pushControl,target.position,active.plan.moves[active.segment].goal,target.zone,player);
}
bool approach() {
    const auto player=playerPosition();
    if(!active.contact && !active.target.zone.crossing && contactReady(player)) {
        // Release the approach until the native pose rests before going inward.
        if(active.moving && !active.contact && active.target.pushControl<=2) return false;
        haltWalk(); active.approaching=false;
        if(!active.approachFaced) active.approachFaced=faceNavigationTarget(active.target);
        return true;
    }
    active.approachFaced=false;
    if(active.target.pushControl==4 && active.target.zone.valid && !active.target.zone.crossing) {
        const auto& zone=active.target.zone;
        const double ax=active.target.position.x-zone.center.x,az=active.target.position.z-zone.center.z,axis=std::hypot(ax,az);
        const double x=player.x-zone.center.x,z=player.z-zone.center.z;
        const double along=axis>1e-8?(x*ax+z*az)/axis:-1,lateral=axis>1e-8?std::abs(x*az-z*ax)/axis:1e30;
        const double side=std::abs(ax)>std::abs(az)?zone.depth:zone.width;
        // W29 e0a1 needs axial separation below 9.6 for side 2. Input
        // beyond the rear edge cannot replace the walk back to the stand.
        if(along>0 && along<axis && lateral<=side && std::abs(player.y-zone.center.y)<zone.height) {
            haltWalk();active.approaching=false;active.requests=0;return true;
        }
    }
    if(active.approaching && autoWalkInputRevision()!=active.walkInput) {stop("approach canceled");return false;}
    // Live Kilika step 15: the approach walk ended on its own ("route lost")
    // outside the zone and nothing asked again. Once the pose rests, the
    // request below runs again, inside its bound.
    if(active.routed && !autoWalkActive() && !active.moving) active.approaching=active.routed=false;
    if(!autoWalkActive() && !active.approaching) {
        if(++active.requests>8) {stop("approach unavailable",true);return false;}
        active.approaching=true;active.routed=false;active.walkInput=autoWalkInputRevision();
        recordLog("pedestal approach request %u: player offset %.2f %.2f",active.requests,player.x-active.target.position.x,player.z-active.target.position.z);
        if(!requestNavigationAssistRoute()) {stop("approach request unavailable",true);return false;}
    }
    active.routed=active.routed || autoWalkActive();
    active.approaching=active.approaching || autoWalkActive(); return false;
}
void freshTarget(Point position) {
    const auto previous=active.target.position;
    active.target.position=position;
    if(active.crossing) return;
    // Known trial staging/contact shapes are rigid offsets from this actor.
    // Only horizontal movement is retained until the next owned observation;
    // vertical changes or a turn require a fresh qualified shape.
    if(std::abs(position.y-previous.y)>.1) {active.target.zone.valid=false;active.waitingShape=true;active.approachFaced=false;}
    else {
        const Point delta{position.x-previous.x,0,position.z-previous.z};
        for(auto* point:{&active.target.zone.center,&active.target.zone.end,&active.target.zone.obstacle}) {point->x+=delta.x;point->z+=delta.z;}
    }
    nav::requestNavigationScene();

}
}
// Reuse the active interpreter scope tracked for native contact callbacks.
// A line's crossing entry can take control before the next sampled pose.
bool navigationExitCallback(const Event& event,int worker) {
    if(event.parentRva!=pedestal_rva::Interpreter || !interpreter || interpreterEpoch!=generation() || worker<0) return false;
    const auto controller=read<uintptr_t>(address(0xf26ae8));
    if(!controller || worker>=read<uint16_t>(controller+0xc)) return false;
    using Getter=uintptr_t(__cdecl*)(int);
    if(reinterpret_cast<Getter>(address(0x46a7c0))(worker)!=interpreter || read<uint8_t>(read<uintptr_t>(interpreter))!=2) return false;
    const auto signal=read<uintptr_t>(interpreter+0x90);
    return signal && read<uint16_t>(signal+8,0xffff)==4;
}
// Returns true when a rejected approach will be requested again. A route leg
// published while a Kilika push cycle still settles can be refused once; in
// game round 28 that single refusal ended the whole push. The request bound
// in approach() still stops a refusal that repeats.
bool pedestalAssistResult(unsigned inputRevision,bool okay) {
    if(!nativeGameThread() || !armed || !active.approaching || active.walkInput!=inputRevision) return false;
    // Live round 38: a walk can start here and end in the same input poll, before
    // approach() sees it. Mark it routed so approach() asks again once the pose rests.
    if(okay) {active.routed=true;if(!autoWalkActive()) active.approaching=false;return false;}
    if(autoWalkInputRevision()==inputRevision && active.requests<8) {active.approaching=false;return true;}
    stop("approach request rejected",true);return false;
}
bool pedestalWalkLeg(NavLeg& leg,Point player) {
    if(!nativeGameThread() || !armed || !active.held || active.owned || active.started || active.waitingShape ||
        active.epoch!=generation() || active.target.pushControl>2 || autoWalkInputRevision()!=active.walkInput ||
        leg.target.worker!=active.target.worker || leg.target.id!=active.target.id ||
        leg.target.pushControl!=active.target.pushControl || leg.target.pushLocal!=active.target.pushLocal ||
        !active.target.zone.valid || active.target.inactive) return false;
    // Input stays released until the pose rests inside the staging zone.
    if(!active.contact && contactReady(player)) {if(!poseMoved(player)) enterContact();return true;}
    if(active.contact) {
        // The native pose owns staging; an older worker arrival cannot end it.
        leg.arrived=false;leg.target=active.target;leg.start=player;
        leg.goal=leg.final=pedestalContactGoal(active.target,player);
    }
    return false;
}
bool pedestalRailUpdateMatches(unsigned epoch,int worker,unsigned id,unsigned local) {
    return nativeGameThread() && armed && active.epoch==epoch && active.target.pushControl==7 &&
        active.target.worker==worker && active.target.id==id && active.target.pushLocal==local;
}
bool pedestalMovementHeld() {
    return nativeGameThread() && armed && active.epoch==generation() && active.held;
}
PedestalNavigationState capturePedestalNavigationState() {
    PedestalNavigationState s;if(!nativeGameThread()) return s;
    // A stray walk is never armed, so copy the hold before the early return.
    s.contactHoldWorker=navContactHoldWorker.load(std::memory_order_acquire);
    if(!armed || active.epoch!=generation()) {
        UtilityScript script;
        if(remembered.epoch==generation() && remembered.radius>0 && pedestalScript(remembered.control,script) &&
            script.chunk==remembered.chunk && script.allocationSerial==remembered.allocation) {
            s.epoch=remembered.epoch;s.worker=remembered.worker;s.control=remembered.control;
            s.local=remembered.local;s.id=remembered.id;s.touch=remembered.radius;
        }
        return s;
    }
    s.armed=true;s.epoch=active.epoch;s.control=active.target.pushControl;s.local=active.target.pushLocal;
    s.id=active.target.id;s.worker=active.target.worker;s.held=active.held;s.contact=active.contact;s.crossing=active.crossing;s.touch=active.touch;
    if(active.segment>active.plan.moves.size()) return {};
    s.plan=active.plan;s.plan.moves.erase(s.plan.moves.begin(),s.plan.moves.begin()+active.segment);return s;
}
void cancelPedestal() {cancelRevision.fetch_add(1,std::memory_order_acq_rel);if(nativeGameThread()) {observedCancel=cancelRevision.load(std::memory_order_acquire);stop("selection or context changed");}else {armed=false;manual=true;publishPedestalConsent(0);}}
bool pedestalAssistanceActive() {return armed.load(std::memory_order_acquire);}
bool pedestalEntranceApproach(const NativeRouteTarget& target) {
    // Only an automatic entrance crossing sets active.walk on a rail
    // pedestal. The optional ride and a crossing already underway must
    // never acquire a deferred start.
    return armed && active.walk && !active.crossing && !manual && active.epoch==generation() &&
        active.walkInput==autoWalkInputRevision() && active.target.pushControl==7 && target.pushControl==7 &&
        active.target.worker==target.worker && active.target.id==target.id && active.target.pushLocal==target.pushLocal;
}
bool pedestalOwnsMovement() {
    return nativeGameThread() && pedestalAssistanceActive() && !manual.load(std::memory_order_acquire) &&
        active.epoch==generation() && (active.held || active.recovering || autoWalkActive());
}
bool pedestalOwnsWalkStop(const NativeRouteTarget& target,const char* reason) {
    if(!nativeGameThread() || !armed || !active.walk || active.epoch!=generation() ||
        active.target.pushControl!=2 || target.pushControl!=2 || target.worker!=active.target.worker ||
        target.id!=active.target.id || target.pushLocal!=active.target.pushLocal) return false;
    // Only the matched native callback owns contact. An ordinary player
    // cancellation before it must still announce the stop.
    if(active.owned) return !std::strcmp(reason,"cancelled");
    return !std::strcmp(reason,"pedestal stopped before handoff") || !std::strcmp(reason,"pedestal waypoint replan");
}
bool pedestalActiveCrossing(const Entity& target) {
    return armed && active.epoch==generation() && active.crossing && target.pushControl==7 &&
        target.pushLocal==active.target.pushLocal && target.worker==active.target.worker && target.id==active.target.id;
}
bool pedestalActiveContact(const Entity& target) {
    return armed && active.epoch==generation() && active.contact && target.pushControl==active.target.pushControl &&
        target.pushLocal==active.target.pushLocal && target.worker==active.target.worker && target.id==active.target.id;
}
bool pedestalActivePlan(const Entity& target,PedestalPlan& plan) {
    if(!armed || active.epoch!=generation() || target.pushControl!=active.target.pushControl ||
        target.pushLocal!=active.target.pushLocal || target.worker!=active.target.worker || target.id!=active.target.id) return false;
    plan=active.plan; plan.moves.erase(plan.moves.begin(),plan.moves.begin()+active.segment); return true;
}
bool armPedestalOwned(const NativeRouteTarget& target,const UtilityScript& script,const PedestalPlan& plan,bool walk) {
    if(!nativeGameThread()) return false;
    stop("new target");
    observedCancel=cancelRevision.load(std::memory_order_acquire);
    if(!target.pushControl || !setting(Setting::AutoWalk)) return false;
    try {
        const auto consent=plan.moves.empty()?0:plan.moves.front().mode==PushMode::Single?pedestalConfirmMask():0x40;
        if(plan.complete || !plan.blocked.empty() || plan.moves.empty() || !target.zone.valid || target.inactive || !consent) return false;
        active.target=target;active.script=script;active.plan=plan; active.epoch=generation(); active.consent=consent;
        // W39 takes over on crossing the entrance line. The optional W38
        // boarding push still needs its own held direction.
        active.walk=walk && (target.pushControl<=2 || (target.pushControl==7 && plan.moves.front().mode==PushMode::Crossing));
        active.held=active.walk;
        active.walkInput=autoWalkInputRevision();
        if(remembered.epoch==active.epoch && remembered.chunk==script.chunk && remembered.allocation==script.allocationSerial && remembered.worker==target.worker)
            active.touch=remembered.radius;
        if(active.touch>active.target.zone.contactRadius && active.target.zone.contactRadius>0) {
            active.target.zone.obstacle=active.target.zone.center;active.target.zone.obstacleRadius=active.touch;
        }
        unsigned index=0;for(const auto& move:plan.moves) {
            const auto bits=pedestalInputMask(move.held);
            if(move.held && pedestalLogicalInput(bits)!=move.held) {stop("invalid inverse input mapping");return false;}
            active.directions[index++]=bits;
        }
        active.pawn=read<uintptr_t>(address(0xf00740));
        if(!active.pawn || active.pawn!=playerActor() || !read<uint16_t>(active.pawn+2)) {stop("controlled actor unavailable");return false;}
        if(!publishPedestalConsent(consent)) {stop("consent bindings unavailable");recordLog("pedestal consent bindings unavailable");return false;}
        active.last=target.position; active.lastPlayer=playerPosition();active.progress=pedestalClock();
        armed=true;return true;
    }catch(...) {stop("unavailable verified state");return false;}
}
void armPedestal(const Entity& target,bool walk) {
    UtilityScript script;if(!pedestalScript(target.pushControl,script)) {stop("new target");return;}
    try {OwnedNavTarget copied;if(!captureOwnedNavTarget(target,copied)) return;const auto plan=currentPedestalPlan(target);armPedestalOwned(copied.native,script,plan,walk);}catch(...) {stop("unavailable verified state");}
}
void updatePedestalOwnedTarget(const NativeRouteTarget& target) {
    if(!nativeGameThread() || !armed || active.epoch!=generation() || target.worker!=active.target.worker || target.id!=active.target.id || target.pushControl!=active.target.pushControl || target.pushLocal!=active.target.pushLocal) return;
    if(target.zone.valid && target.pushControl<=2 && active.contact!=(target.zone.contactRadius==0)) {
        nav::requestNavigationScene();return;
    }
    if(target.pushControl<=2 && active.recovering) return;
    if(target.pushControl<=2 && target.zone.contactRadius>0 && !active.plan.moves.empty()) {
        const auto goal=active.plan.moves[active.segment].goal;
        const auto x=goal.x-target.position.x,z=goal.z-target.position.z;
        const Point side=std::abs(x)>std::abs(z)?Point{x>0?-1.0:1.0,0,0}:Point{0,0,z>0?-1.0:1.0};
        if(distanceXZ(side,target.zone.approach)>.1) {nav::requestNavigationScene();return;}
    }
    active.target=target;
    if(active.touch>target.zone.contactRadius && target.zone.contactRadius>0) {
        active.target.zone.obstacle=target.zone.center;active.target.zone.obstacleRadius=active.touch;
    }
    if(target.zone.valid && !target.inactive) active.waitingShape=false;
}
// The committed Djose plunge is native-owned. Keep only its completion
// observation after release and retire when the game returns player control.
bool observeDjoseGap() {
    if(!atDjoseGap() || active.epoch!=generation() || !context() || manual.load()) return false;
    try {
        UtilityScript current;
        if(!pedestalScript(3,current) || current.controller!=active.script.controller || current.chunk!=active.script.chunk ||
            current.allocationSerial!=active.script.allocationSerial) return false;
        int complete=0;
        if(!captureUtilityValue(current,0x0c0000d9,1,0,complete)) return false;
        if(complete==1) {
            finishPush("destination reached"); return true;
        }
        if(fieldControl()) return false;
        if(!active.committed) {
            const auto worker=utilityWorker(current,active.plan.producer);
            int motion=0;
            if(!active.owned || read<uintptr_t>(worker+0x90)!=active.signal ||
                !producer(worker,active.plan.producer,active.plan.entry) ||
                !captureUtilityValue(current,0x0c0000d5,1,0,motion) || motion!=3) return false;
            active.committed=true;
        }
        if(published) suppress(published);
        published=injected=0;
        if(active.held) suppress(active.consent);
        return true;
    }catch(...) {return false;}
}
void updatePedestalInput() {
    const auto revision=cancelRevision.load(std::memory_order_acquire);if(revision!=observedCancel) {observedCancel=revision;stop("selection or context changed");}
    const auto raw=read<uint16_t>(address(pedestal_rva::Held));
    const auto drained=drain; drain&=raw; if(drained) suppress(drained);
    // Another walk, a push or player input took over.
    if(strayResume && (armed || autoWalkActive() || autoWalkInputRevision()!=strayInput)) setStrayResume(false);
    // Control comes back at 2F70 (Kilika), but the script enables field
    // interaction again only at 2F7C-2F82, just before its contact entry
    // returns at 2F85. Until then the pedestal reads inactive and a new walk
    // to it is refused. So the resume waits for that return, not for frames.
    if(strayResume && strayEnded && fieldControl()) {
        setStrayResume(false);
        const bool restored=!interactionEntries(strayPedestal,EntryMask{}).empty();
        recordLog("pedestal touch ended: interaction %s",restored?"restored":"not restored");
        NavLeg leg;
        // The entry returned without enabling interaction: nothing to resume.
        if(!restored) output(StrayStopped,false,"auto-walk");
        // A walk that had arrived was pushed out of reach by the touch.
        else if(navLeg(leg) && leg.arrived) {if(!faceNavigationTarget(leg.target)) output(StrayStopped,false,"auto-walk");}
        // The outcome is spoken and counted here, so this start cannot wait for a
        // route publication in flight.
        else {startAutoWalk(false,false);strayWalk=autoWalkActive();if(!strayWalk) output(StrayStopped,false,"auto-walk");}
    }
    // A walk that starts other than by a resume is a new player walk.
    const bool unarmedWalk=!armed && autoWalkActive();
    if(unarmedWalk && !walkSeen) {if(!strayWalk) strayResumes=0;strayWalk=false;}
    walkSeen=unarmedWalk;
    if(!armed) return;
    if(active.epoch!=generation() || !context() || manual.exchange(false)) { suppress(active.consent);stop("context or manual input");return; }
    if(active.walk && autoWalkInputRevision()!=active.walkInput) {stop("walk command canceled");return;}
    // The first route is already qualified. Don't request a competing
    // approach or initiate the crossing while its observation is pending.
    if(active.walk && autoWalkEntrancePending()) return;
    watchPushCamera();
    const bool wasHeld=active.held;
    active.held=active.walk || (raw&active.consent)!=0;
    if(atDjoseGap() && (active.committed || !active.held)) {
        if(observeDjoseGap()) return;
        if(active.committed) {stop("native gap push ended");return;}
    }
    if(!active.held && !active.recovering && !(active.target.pushControl==4 && active.committed)) {
        if(wasHeld || active.owned || active.started || active.single || active.stopping) {
            const bool retry=active.target.pushControl==4 && !active.committed && active.epoch==generation() && context() && !manual.load();
            stop("push action released");
            if(retry) output(L"Pedestal assistance canceled. Request the route again, then hold the push control until completion.",false,"pedestal-push");
            return;
        }
        active.approaching=autoWalkActive(); return;
    }
    suppress(active.consent);
    const auto logical=pedestalLogicalInput(raw&~active.consent);
    if(logical&0x0fff) { stop("manual native action"); return; }
    const auto now=pedestalClock();
    if(!wasHeld && active.held) active.progress=now;
    if(active.previous && now-active.previous>600) { stop("input interrupted"); return; }
    active.previous=now;
    try {
        UtilityScript current;
        if(!pedestalScript(active.target.pushControl,current) || current.chunk!=active.script.chunk || current.allocationSerial!=active.script.allocationSerial) { stop("map changed"); return; }
        PedestalSnapshot snapshot;if(!capturePedestalSnapshot(active.script,active.target,snapshot)) {stop("unavailable native push facts");return;}
        const auto live=pedestalPlan(active.target.pushControl,active.target.pushLocal,snapshot);
        if(distanceXZ(snapshot.position,active.last)>.1) { active.last=snapshot.position; active.progress=now; }
        const auto player=playerPosition();
        if(active.target.pushControl<=2 && (!active.approachLog || now-active.approachLog>=1000) && logCaptureHandler.load()) {
            Point goal;
            if(autoWalkSteeringGoal(goal)) {
                active.approachLog=now;
                recordLog("pedestal approach: segment %u, distance %.3f",active.segment,distanceXZ(player,goal));
                recordLog("pedestal approach geometry: player %.3f %.3f %.3f, pedestal %.3f %.3f %.3f, waypoint %.3f %.3f %.3f",
                    player.x,player.y,player.z,snapshot.position.x,snapshot.position.y,snapshot.position.z,goal.x,goal.y,goal.z);
            }
        }
        active.moving=poseMoved(player);
        if(active.moving) { active.lastPlayer=player; active.progress=now; }
        if(active.target.pushControl<=2 && !active.started && !active.owned &&
            !active.approachProgress.observe(player,snapshot.position,
                std::max(active.target.zone.contactRadius,active.target.zone.obstacleRadius),active.moving)) {
            stalledApproach(live,snapshot.position);return;
        }
        if(now-active.progress>15000) {
            if(active.target.pushControl<=2 && !active.started && !active.owned) stalledApproach(live,snapshot.position);
            else stop("no progress",true);
            return;
        }
        if(active.target.pushControl==4 && active.committed) {
            // The original motion owns movement until its completion callback.
            // Key release keeps that observation, never another synthetic push.
            if(published) suppress(published);
            injected=published=0;return;
        }
        if(live.complete && active.target.pushControl<=3) {
            finishPush("destination reached"); return;
        }
        if(!live.blocked.empty() && (!active.started || active.plan.moves[active.segment].mode==PushMode::Slide)) {
            output(live.blocked.data(),false,"pedestal-push");stop("state guard changed");return;
        }
        const bool walking=autoWalkActive();
        if((logical&0xf000) && !walking && !active.approaching) { stop("manual directional input"); return; }
        if(active.target.pushControl<=2 && active.recovering) {
            if(!active.ended || !fieldControl()) return;
            const auto travel=distanceXZ(snapshot.position,active.pushFrom);
            const bool moved=travel>=.1;
            if(moved) {active.failures=active.strays=0;active.approachProgress={};}
            // Only an accepted push has an interpreter signal. Staging and
            // wrong-side touches retain their separate retry limits.
            const bool pushed=active.signal!=0;active.signal=0;
            if(travel>=1.5) active.shortPushes=0;
            else if(pushed) {
                recordLog("pedestal push stopped short: moved %.2f, player offset %.2f %.2f",
                    travel,player.x-snapshot.position.x,player.z-snapshot.position.z);
                if(++active.shortPushes>=3) {
                    output(travel<.3?L"Pedestal push did not start. Walk into the pedestal from the push side by hand.":
                        L"Pedestal push keeps stopping after a short move. Walk into the pedestal from the push side by hand.",false,"pedestal-push");
                    stop("push stopped short");return;
                }
            }
            if(++active.attempts>128 || (!pushed && !moved && (active.offSide?++active.strays>StrayTouchLimit:++active.failures>3))) {
                stop("native contact made no progress",true);return;
            }
            if(live.moves.empty()) {stop("push plan unavailable",true);return;}
            active.plan=live;active.segment=0;
            unsigned i=0;for(const auto& next:live.moves) {
                const auto bits=pedestalInputMask(next.held);
                if(pedestalLogicalInput(bits)!=next.held) {stop("invalid push mapping");return;}
                active.directions[i++]=bits;
            }
            active.started=active.ended=active.recovering=active.contact=active.approaching=active.stopping=active.offSide=active.approachFaced=false;active.requests=0;
            freshTarget(snapshot.position);active.target.zone.valid=false;active.waitingShape=true;
            // A new copied active interaction is required after producer completion.
            nav::requestNavigationScene();return;
        }
        auto& move=active.plan.moves[active.segment];
        if(move.mode==PushMode::Slide && distanceXZ(snapshot.position,move.goal)<.8 && !(active.walk && active.target.pushControl<=2)) {
            active.stopping=true;
            if(!fieldControl()) return; // Native ending animation owns control.
            if(active.segment+1==active.plan.moves.size()) {
                finishPush("destination reached"); return;
            }
            active.shortPushes=0;active.ended=false;
            ++active.segment; active.started=active.stopping=active.contact=active.approaching=active.approachFaced=false; injected=0;
            freshTarget(snapshot.position);
            active.target.zone.valid=false;
            active.waitingShape=true;
            requestNavigationAssistInstruction();
        }
        if(active.owned) {
            const auto worker=utilityWorker(active.script,active.plan.producer);
            if(read<uintptr_t>(worker+0x90)!=active.signal || !producer(worker,active.plan.producer,active.plan.entry)) {
                stop("native push signal changed"); return;
            }
            if(active.walk && active.target.pushControl<=2 &&
                (distanceXZ(snapshot.position,move.goal)<.8 || (active.target.pushControl==2 &&
                distanceXZ(snapshot.position,active.pushFrom)>=std::min(8.0,distanceXZ(active.pushFrom,move.goal))))) active.stopping=true;
            if(active.stopping) {suppress(pedestalInputMask(0xf000));injected=published=0;return;}
            if(!active.stopping && needsHeldInput()) inject(active.directions[active.segment]);
            return;
        }
        if(active.target.pushControl<=2 && active.started) return;
        if(!fieldControl()) { stop("player control unavailable"); return; }
        // Count one qualified producer completion once control has returned.
        // A release, a stray touch or a duplicate field poll cannot spend a try.
        if(active.ended) {
            active.ended=false;active.signal=0;
            const auto travel=distanceXZ(snapshot.position,active.pushFrom);
            if(travel>=1.5) active.shortPushes=0;
            else if(++active.shortPushes>=3) {
                output(travel<.3?L"Pedestal push did not start. Walk into the pedestal from the push side by hand.":
                    L"Pedestal push keeps stopping after a short move. Walk into the pedestal from the push side by hand.",false,"pedestal-push");
                stop("push stopped short");return;
            }
        }
        if(active.started && move.mode==PushMode::Scripted) return;
        freshTarget(snapshot.position);
        if(active.waitingShape) return; // Only synthetic assistance waits for copied facts; original processing continues.
        if(active.target.inactive || !active.target.zone.valid) { stop("push target inactive",true); return; }
        if(!approach()) return;
        const auto& next=active.plan.moves[active.segment];
        if(active.target.pushControl<=2 && !active.started) {
            if(!active.contact) {
                if(!enterContact()) return;
                approach();
            }
            return;
        }
        if(next.mode==PushMode::Crossing) {
            if(!active.crossing) {
                nav::requestNavigationScene();active.target.zone.valid=false;active.waitingShape=true;active.approachFaced=false;
                active.crossing=true; approach();
            }
            return;
        }
        if(next.mode==PushMode::Single) {
            if(!active.single) { inject(active.consent&(~active.consent+1u)); active.single=true; }
        } else {
            if(!active.started && !injected) announcePush();
            inject(active.directions[active.segment]);
        }
    } catch (...) { stop("unreadable native push state"); }
}
void pedestalPlayerInput(unsigned vk) {
    if(armed && !pedestalConsentVk(vk) && (vk==VK_ESCAPE || vk==VK_UP || vk==VK_DOWN || vk==VK_LEFT || vk==VK_RIGHT ||
        vk=='W' || vk=='A' || vk=='S' || vk=='D')) manual=true;
}
void pedestalKeyboardInput(const uint8_t* keys) {
    if(!armed) return;
    for(unsigned scan:{0x11u,0x1eu,0x1fu,0x20u,0xc8u,0xd0u,0xcbu,0xcdu,0x01u})
        if((keys[scan]&0x80) && !pedestalConsentKey(scan)) manual=true;
    for(unsigned scan=1;scan<256;++scan) if((keys[scan]&0x80) && pedestalMovementKey(scan)) manual=true;
}
void pedestalControllerInput(const pad::State& state) {
    if(!armed) return;
    const auto consent=pedestalConsentButtons();
    if((state.held&~consent) || std::abs(int(state.lx))>=5000 || std::abs(int(state.ly))>=5000 ||
        std::abs(int(state.rx))>=5000 || std::abs(int(state.ry))>=5000 ||
        (state.lt>=30 && !(consent&pad::bit(pad::LT))) || (state.rt>=30 && !(consent&pad::bit(pad::RT)))) manual=true;
}
void installPedestal() {
    observedCancel=cancelRevision.load(std::memory_order_acquire);
    hook(0x471d10,collected,nullptr);
    hook(pedestal_rva::Interpreter,entered,left);
    hook(0x471980,disabled,nullptr); hook(0x471a50,nullptr,restored);
    hook(0x469040,nullptr,requestStarted); hook(0x469170,finishing,finished);
    hook(0x4b8980,text,nullptr);
}
#ifdef FFX_READER_TEST
bool pedestalTargetForTest(NativeRouteTarget& target) {if(!nativeGameThread() || !armed || active.epoch!=generation()) return false;target=active.target;return true;}
bool pedestalApproachFacedForTest() {return nativeGameThread() && armed && active.approachFaced;}
#endif
}
