#include "ffx2_nav_walk.hpp"
#include "ffx2_nav.hpp"
#include "log_capture.hpp"
#include "nonblocking_snapshots.hpp"
#include "mod_menu.hpp"
#include "settings.hpp"
#include "walk_octant.hpp"
#include <algorithm>
#include <limits>

#if FFX2_EXPERIMENTAL_NAVIGATION
namespace ffx::x2nav {
namespace {
struct Plan {
    unsigned request=0,epoch=0,room=0,count=0;
    ULONGLONG at=0;
    uintptr_t actor=0,root=0,triangles=0,vertices=0;
    unsigned triangleCount=0;
    float scale=0;
    int floorId=-1;
    nav::CollisionSnapshot collision;
    Target target;
    std::array<Point,96> points;
};
async::AtomicSnapshot<Plan> offered;
std::atomic<unsigned> wanted{0};
std::atomic<unsigned> revision{1};
// Serial, active plan and progress belong exclusively to the field/input owner.
unsigned serial=0,fieldEpoch=0,leg=0,fieldRoom=0,roomVisit=0;
uintptr_t fieldActor=0;
ULONGLONG lastField=0,lastGain=0;
Plan active;
double best=0;
void stop(const wchar_t* why) {
    if(cancelWalk()) output(why,false,"ffx2-auto-walk");
}
const char* changedFloor(const Plan& walk,TargetChange& change) {
    std::array<uint32_t,16> remaps;
    if(change.differs("floor root",walk.root,read<uintptr_t>(fieldAddress(Ffx2Only::FloorRoot))) ||
       change.differs("floor triangles",walk.triangles,read<uintptr_t>(fieldAddress(Ffx2Only::FloorTriangles))) ||
       change.differs("floor vertices",walk.vertices,read<uintptr_t>(fieldAddress(Ffx2Only::FloorVertices))) ||
       change.differs("floor triangle count",walk.triangleCount,read<unsigned>(fieldAddress(Ffx2Only::FloorCount))) ||
       change.differs("floor scale",walk.scale,read<float>(fieldAddress(Ffx2Only::FloorScale)))) return "floor";
    if(change.differs("collision groups available",1,
        copy(fieldAddress(Ffx2Only::CollisionGroups)+48*4,remaps.data(),sizeof remaps))) return "collision groups";
    for(unsigned i=0;i<remaps.size();++i)
        if(change.differs("collision group remap",walk.collision.remaps[i],remaps[i])) return "collision groups";
    const auto flags=read<unsigned>(walk.actor+0x1a4,~walk.collision.actorFlags);
    return ((flags ^ walk.collision.actorFlags)&nav::Group13BlockedFlag) &&
        change.differs("actor flags",walk.collision.actorFlags,flags)?"actor flags":nullptr;
}
}
bool recentField(unsigned epoch) {
    return lastField && fieldEpoch==epoch && GetTickCount64()-lastField<=250;
}
unsigned fieldRevision() {return revision.load();}
unsigned fieldRoomVisit() {return roomVisit;} // Native owner only.
void observeFieldTick(const Pose* pose,unsigned epoch) {
    if(!pose || (lastField && (!recentField(epoch) || pose->room!=fieldRoom || pose->actor!=fieldActor))) {
        if(lastField) ++revision;
        stop(L"Auto walk stopped. Field control changed.");lastField=0;
    }
    if(pose) {
        if(fieldEpoch!=epoch || fieldRoom!=pose->room) ++roomVisit;
        fieldEpoch=epoch;fieldRoom=pose->room;fieldActor=pose->actor;lastField=GetTickCount64();
    }
}
unsigned requestWalk() {
    if(!++serial) ++serial;
    wanted.store(serial);return serial;
}
bool cancelWalk() {active.request=0;return wanted.exchange(0)!=0;}
void rejectWalk(unsigned request) {if(request) wanted.compare_exchange_strong(request,0);}
bool offerWalk(unsigned request,unsigned epoch,ULONGLONG at,const Pose& pose,const Target& target,
               const Floor& floor,const std::vector<Point>& points) {
    Plan plan{};
    if(!request || wanted.load()!=request || points.size()<2 || points.size()>plan.points.size() ||
       GetTickCount64()-at>250 || generation()!=epoch) return false;
    plan.request=request;plan.epoch=epoch;plan.room=pose.room;plan.actor=pose.actor;plan.root=floor.root;
    plan.triangles=floor.triangleSource;plan.vertices=floor.vertexSource;
    plan.triangleCount=floor.triangleCount;plan.scale=floor.scale;
    plan.floorId=pose.floor;
    plan.at=at;plan.target=target;plan.collision=floor.collision;plan.count=static_cast<unsigned>(points.size());
    std::copy(points.begin(),points.end(),plan.points.begin());offered.publish(plan);return true;
}
// Both bytes have just been sampled from the native pad. The only reader of
// this pair is field movement. The next sample replaces both unconditionally.
void sampleWalkAxis(Event& e) {
    const auto request=wanted.load();
    if(!request || !nativeGameThread()) return;
    Pose pose;
    if(!recentField(e.epoch) || !setting(Setting::AutoWalk) || !gameFocused() || modMenuActive() || !fieldPose(pose) ||
       pose.room!=fieldRoom || pose.actor!=fieldActor || !pose.camera ||
       read<uint8_t>(fieldAddress(Ffx2Only::FieldAngleOverride),1) ||
       !(std::abs(read<float>(fieldAddress(Ffx2Only::FieldAngleOffset),NAN))<.01)) {
        stop(L"Auto walk stopped. Field control changed.");return;
    }
    const auto axes=fieldAddress(Ffx2Only::FieldAxes);
    const unsigned input=read<uint16_t>(axes);
    const int horizontal=input>>8,vertical=input&255;
    if(read<unsigned>(fieldAddress(Ffx2Only::FieldButtons),~0u)!=0 ||
       std::abs(horizontal-128)>16 || std::abs(vertical-128)>16) {
        stop(L"Auto walk stopped.");return;
    }
    const auto now=GetTickCount64();
    if(active.request!=request) {
        Plan p;
        if(!offered.tryRead(p) || p.request!=request) return;
        if(now-p.at>250 || distanceXZ(p.points[0],pose.player)>2) {
            stop(L"Route expired. Request the route again.");return;
        }
        active=p;leg=1;best=std::numeric_limits<double>::infinity();lastGain=now;
    }
    TargetChange change;
    const char* changed=change.differs("epoch",active.epoch,e.epoch)?"epoch":
        change.differs("room",active.room,pose.room)?"room":
        change.differs("actor",active.actor,pose.actor)?"actor":changedFloor(active,change);
    if(changed || !currentTarget(pose,active.target,&changed,&change)) {
        recordLog("FFX-2 auto walk stop: %s field=%s old=%.17g new=%.17g destination-worker=%u destination-id=%u floor-id=%d->%d",
            changed,change.field,change.before,change.after,active.target.worker,active.target.local,active.floorId,pose.floor);
        stop(L"Auto walk stopped. The destination or floor changed.");return;
    }
    auto goal=active.points[leg];
    const double d=distanceXZ(pose.player,goal);
    const bool final=leg+1==active.count;
    const auto side=[&](Point p) {const auto& t=active.target;
        return (p.x-t.position.x)*(t.end.z-t.position.z)-(p.z-t.position.z)*(t.end.x-t.position.x);};
    bool reached=d<=2;
    if(reached && final) {
        const auto& t=active.target;
        if(t.kind!=1) {
            const auto before=side(active.points[leg-1]),nowSide=side(pose.player);
            reached=before*nowSide<0 || (std::abs(before)<1e-8 && nowSide*side(goal)>0);
        } else {
            auto distance=distanceXZ(pose.player,t.talkCenter);
            const auto height=std::abs(pose.player.y-t.talkCenter.y);
            if(t.talkHeight<0) distance=std::hypot(distance,height);
            reached=distance<t.talkRange && (t.talkHeight<0 || height<t.talkHeight);
            // In reach but facing away: the game ignores Enter, so turn toward the talk center.
            if(reached && facesAway(t)) {reached=false;goal=t.talkCenter;}
        }
    }
    if(reached) {
        if(++leg==active.count) {stop(L"Arrived.");return;}
        best=std::numeric_limits<double>::infinity();lastGain=now;return;
    }
    if(d+.5<best) {best=d;lastGain=now;}
    if(now-lastGain>=1500) {stop(L"Auto walk stopped. Movement blocked.");return;}
    const double dx=goal.x-pose.player.x,dz=goal.z-pose.player.z;
    const auto octant=walkOctant(std::atan2(dx*pose.forward.z-dz*pose.forward.x,
        dx*pose.forward.x+dz*pose.forward.z)*180/3.141592653589793);
    constexpr int right[]={0,1,1,1,0,-1,-1,-1},front[]={1,1,0,-1,-1,-1,0,1};
    const auto pair=static_cast<uint16_t>(((128+right[octant]*80)<<8) | (128-front[octant]*80));
    if(!write<uint16_t>(axes,pair)) stop(L"Auto walk stopped. Field input unavailable.");
}
}
#endif
