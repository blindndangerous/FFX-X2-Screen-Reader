#include "ffx2_nav_scene.hpp"
#include "ffx2_nav.hpp"
#if FFX2_EXPERIMENTAL_NAVIGATION
#include "camera_direction.hpp"
#include "ffx2_gagazet_route.hpp"
#endif
#include "ffx2_nav_names.hpp"
#include "ffx2_table_text.hpp"
#include "ffx2_celsius_lift.hpp"
#include "x2_boot.hpp"
#include <algorithm>
#include <cmath>
#include <cstring>

namespace ffx::x2nav {
namespace {
struct Vector { float x,y,z; };
bool point(uintptr_t p,Point& result) {
    Vector v;
    if(!copy(p,&v,sizeof v) || !std::isfinite(v.x) || !std::isfinite(v.y) || !std::isfinite(v.z) ||
        v.x==-431602080.f || v.y==-431602080.f || v.z==-431602080.f) return false;
    result={v.x,v.y,v.z};return true;
}
bool liveActor(const Pose& s,uintptr_t actor) {
    return s.actors && actor>=s.actors && actor<=UINTPTR_MAX-0x90f && (actor-s.actors)%0x910==0 &&
        (actor-s.actors)/0x910<s.count && read<uint8_t>(actor+2)!=0;
}
// mtgz1200 player crossings run the tutorials in slot 1. They mark the
// approach, not an input window or a safe landing on the opposite side.
const wchar_t* tutorialLine(const Target& t) {
    if(!FFX2_EXPERIMENTAL_NAVIGATION) return nullptr;
    if(t.kind!=5 || t.entry!=2 || !scriptIs(t,"mtgz1200",96297,107)) return nullptr;
    switch(t.local) {
    case 56:return L"Jump point";
    case 58:return L"Climb point";
    case 60:return L"Drop point";
    default:return nullptr;
    }
}
constexpr uint8_t ActionIcon=0x36;
bool sharesDoorway(const Target& jump,const Target& named) {
    // Both return callbacks in open0200 request Dock 1, entrance 1. The
    // alternate kind-2 line serves a different route. Compare live spans too.
    if(jump.local!=20 || named.local!=22 || named.kind!=5 || jump.chunk!=named.chunk ||
        !scriptIs(jump,"open0200",14241,26) || !scriptIs(named,"open0200",14241,26)) return false;
    // Compare the spans themselves. Two nearby midpoints alone could belong
    // to perpendicular exits, a different level, or non-overlapping doors.
    const auto dx=jump.end.x-jump.position.x,dz=jump.end.z-jump.position.z;
    const double length=std::hypot(dx,dz),other=distanceXZ(named.position,named.end);
    if(length==0 || other==0) return false;
    const auto along=[&](Point p){return ((p.x-jump.position.x)*dx+(p.z-jump.position.z)*dz)/length;};
    const auto across=[&](Point p){return std::abs((p.x-jump.position.x)*dz-(p.z-jump.position.z)*dx)/length;};
    const double a=along(named.position),b=along(named.end);
    const double overlap=std::min(length,std::max(a,b))-std::max(0.,std::min(a,b));
    constexpr double depth=2*11.13; // Return endpoints lie 6.4 and 13.0 units from this line; alternate exceeds two steps.
    return std::abs(a-b)>=.9*other && overlap>=.5*std::min(length,other) &&
        std::max(across(named.position),across(named.end))<=depth &&
        std::abs(jump.position.y+jump.end.y-named.position.y-named.end.y)<=2.;
}
// 0x324f30 resolves the first four groups from the controller's live counts.
// Only these groups can hold a talk actor or a Luca crossing line.
struct Layout {
    uintptr_t base=0;
    unsigned total=0,counts[4]{};
};
bool workers(Layout& out) {
    const auto ctrl=fieldAddress(Ffx2Only::FieldController);
    const auto total=read<uint16_t>(ctrl+0xc);
    uint16_t groups[3]{};
    if(!total || total>500 || !copy(ctrl+0x14,groups,sizeof groups)) return false;
    unsigned tails=groups[0]+groups[1]+groups[2];
    out.base=read<uintptr_t>(ctrl+0x1c);
    if(tails>total || !out.base || out.base>UINTPTR_MAX-total*0xb98u) return false;
    out.total=total;
    out.counts[0]=total-tails;out.counts[1]=groups[1];out.counts[2]=groups[0];out.counts[3]=groups[2];
    return true;
}
constexpr unsigned strides[]={0xb98,0x558,0x5b8,0x2e8};
uintptr_t workerAt(const Layout& layout,unsigned index) {
    auto p=layout.base;
    for(unsigned g=0;g<4;++g) {
        if(index<layout.counts[g]) return p+index*strides[g];
        p+=layout.counts[g]*strides[g];index-=layout.counts[g];
    }
    return 0;
}
// 0x32c890 clears ControlledActor before withdrawing control. 0x32cc47
// can even set the control bit with that pointer still null. Resolve only
// the current player slot (0x320cd7), as checked by 0x32caf0..0x32cb10.
uintptr_t withdrawnPlayer() {
    Layout layout;
    const auto index=read<uint16_t>(fieldAddress(Ffx2Only::FieldController)+0xa,0xffff);
    if(!workers(layout) || index>=layout.total) return 0;
    const auto w=workerAt(layout,index);
    if(!w || read<uint8_t>(read<uintptr_t>(w))!=1 || read<uint16_t>(w+0x2e,0xffff)!=index ||
       read<uint8_t>(w+0xaa)!=1 || read<int>(w+0x40,-1)==-1) return 0;
    return read<uintptr_t>(w+0x9c);
}
bool rectangle(unsigned kind) {return kind==3 || kind==6;}
bool monitored(unsigned kind) {return kind==5 || kind==6;}
bool enabled(uintptr_t w,unsigned kind,unsigned entry=0) {
    const auto state=read<uint16_t>(w+0x34);
    if(!(state&0x80)) return false;
    const auto flags=read<uint8_t>(w+0xab);
    if(kind==3 && entry==2) return (flags&1)!=0; // 0x321648, no associated actor.
    if(kind==3 && entry==5) return (flags&0x28)==0x28; // Inside and enter, 0x32f736.
    if(kind==6 || (kind==3 && entry==6)) return (flags&0x20)!=0; // Enter, 0x32f7d6 or 0x32f736.
    return kind!=1?(flags&0x10)!=0:
        (flags&1) && !(state&0x220) && !(read<uint8_t>(w+0x36)&8) && read<uint8_t>(w+0xaa)==1;
}
// At 0x32f5c0 a non-null override replaces the type's default callback table.
unsigned callback(uintptr_t worker,uintptr_t header,unsigned kind,unsigned expected) {
    uintptr_t table;
    if(!copy(worker+0x44,&table,sizeof table)) return 0xffff;
    const auto count=read<uint16_t>(header+8);
    const bool lift=kind==3 && expected==5;
    // 0x3215e9 and 0x321612 dispatch the lift action and its entering prompt.
    if(lift && (count<=6 || (table && read<uint16_t>(table+10,0xffff)!=6))) return 0xffff;
    // Monitored boxes enter on channel 5, whose default is entry 2, not Talk.
    const bool enter=kind==6 || (kind==3 && expected==6);
    const unsigned channel=enter?5:lift?3:kind==1 || (kind==3 && expected==2)?0:4;
    const auto entry=table?read<uint16_t>(table+2*channel,0xffff):expected;
    return entry<count?entry:0xffff;
}
bool playerTrigger(const Target& t) {
    if(!monitored(t.kind)) return true;
    // 0x322820 uses the controller's previous/current player positions for 0xffff,
    // or resolves a specific worker. Extra monitors belong to other actors.
    // Type 6 uses the same monitor at 0x3223be for a rotated rectangle.
    uint16_t monitor;
    return copy(t.record+0x284+0x28,&monitor,sizeof monitor) && (monitor==0xffff ||
        monitor==read<uint16_t>(fieldAddress(Ffx2Only::FieldController)+0xa,0xffff));
}
uintptr_t geometry(const Target& target) {
    return target.record+(monitored(target.kind)?0x284:0x558);
}
bool talkBody(const Target& row,uintptr_t& start,unsigned& remaining) {
    const auto entries=read<unsigned>(row.header+0x20),code=read<unsigned>(row.chunk+0x30);
    const auto length=read<unsigned>(row.chunk);
    if(!entries || entries>0x800000-(row.entry+1)*4 || !code || code>0x800000 ||
       !length || length>0x800000-code || row.chunk>UINTPTR_MAX-0x800000) return false;
    const auto pc=read<unsigned>(row.chunk+entries+row.entry*4,length);
    // Empty Luca talk callbacks consist solely of ATEL return (0x3c).
    if(pc>=length) return false;
    start=row.chunk+code+pc;remaining=length-pc;
    return read<uint8_t>(start,0x3c)!=0x3c;
}
float talkReach(uintptr_t g) {
    return read<float>(g+0x40,NAN)+read<float>(fieldAddress(Ffx2Only::FieldController)+0x1f0,NAN);
}
bool talkShape(Target& row) {
    // 0x3210ff..0x321149 tests range squared, height and the worker's talk gates.
    const auto g=row.record+0x558;
    row.talkRange=talkReach(g);
    row.talkHeight=read<float>(g+0x2c,NAN);row.talkAngle=read<float>(g+0x3c,NAN);
    return point(g,row.talkCenter) && std::isfinite(row.talkRange) && row.talkRange>0 &&
        std::isfinite(row.talkHeight) && row.talkHeight!=0 && std::isfinite(row.talkAngle) && row.talkAngle>0;
}
bool readActorTarget(const Pose& s,Target& row) {
    row.actor=read<uintptr_t>(row.record+0x9c);
    if(row.actor==s.actor || !liveActor(s,row.actor) || !point(row.actor+0xc,row.position)) return false;
    row.model=read<uint16_t>(row.actor);
    const auto name=read<uintptr_t>(row.actor+4);
    // Model keys are short ASCII identifiers (e.g. n303 in Ch_SetRot).
    // Stop at NUL, including for keys adjacent to an inaccessible page.
    for(unsigned i=0;name && i<sizeof(row.modelKey)-1;++i) {
        char c=0;
        if(!copy(name+i,&c,1) || !c) break;
        if(!((c>='a' && c<='z') || (c>='A' && c<='Z') || (c>='0' && c<='9') || c=='_')) break;
        row.modelKey[i]=c;
    }
    return true;
}
}
BattleState battleState() {
    uint8_t phase=0;
    if(!nativeGameThread() || !copy(fieldAddress(Ffx2Only::BattlePhase),&phase,1) || phase>0x27)
        return BattleState::Unknown;
    return phase?BattleState::Battle:BattleState::Field;
}
bool fieldPose(Pose& s,PoseFailure* failure,PoseUse use) {
    if(failure) *failure=PoseFailure::None;
    const auto fail=[&](PoseFailure issue) {
        if(failure) *failure=issue;
        return false;
    };
    if(!nativeGameThread() || !nativeReaderResourcesReady() || !ffx2FieldWorld()) return fail(PoseFailure::Unavailable);
    if(battleState()!=BattleState::Field) return fail(PoseFailure::Unavailable);
    const auto ctrl=fieldAddress(Ffx2Only::FieldController);
    const auto state=read<uint8_t>(ctrl);
    const bool controller=use==PoseUse::PilotPad?(state==137 || state==139):(state&3)==3;
    if(!controller || read<uint16_t>(ctrl+0x1a,0xffff)!=0)
        return fail(PoseFailure::Controller);
    s.actors=read<uintptr_t>(fieldAddress(Ffx2Only::FieldActors));
    s.count=read<unsigned>(fieldAddress(Ffx2Only::FieldActorCount));
    if(!copy(fieldAddress(Ffx2Only::ControlledActor),&s.actor,sizeof s.actor)) return fail(PoseFailure::Unavailable);
    s.viaPlayerWorker=!s.actor && use==PoseUse::PilotPad;
    if(s.viaPlayerWorker) {
        s.actor=withdrawnPlayer();
        if(!s.actor) return fail(PoseFailure::PlayerWorker);
    }
    if(!s.actor) return fail(PoseFailure::NullActor);
    if(s.count>128 || !liveActor(s,s.actor)) return fail(PoseFailure::InactiveActor);
    if(!point(s.actor+0xc,s.player)) return fail(PoseFailure::Position);
    if(!copy(s.actor+0x158,&s.yaw,sizeof s.yaw) || !std::isfinite(s.yaw)) return fail(PoseFailure::Yaw);
    s.room=read<uint16_t>(fieldAddress(Ffx2Only::FieldSave),0xffff);
    if(s.room==0xffff) return fail(PoseFailure::Room);
    s.floor=read<int16_t>(s.actor+0x838,-1);
    const auto cam=read<uintptr_t>(fieldAddress(Ffx2Only::FieldCamera));
    Point at,eye;s.camera=false;
    if(cam && cam<=UINTPTR_MAX-0x7ac-sizeof(Vector) && point(cam+0x60,at) && point(cam+0x7ac,eye)) {
        const double dx=at.x-eye.x,dz=at.z-eye.z,length=std::hypot(dx,dz);
        if(length>.001) {s.forward={dx/length,0,dz/length};s.camera=true;}
    }
    return true;
}
bool fieldTargets(const Pose& s,Targets& out) {
    Layout layout;out.count=0;out.charsetBytes=0;out.action={};bool needsCharset=false,needsAction=false;
    if(!nativeGameThread() || !workers(layout)) return false;
    unsigned first=0;
#if FFX2_EXPERIMENTAL_NAVIGATION
    Target guide{};
    if(ruins::capture(s,layout.base,guide)) {
        out.rows[out.count++]=guide;first=1;
        const auto action=ruins::stops[guide.entry].action;
        needsAction=action==ruins::Hold || action==ruins::Release;
    }
#endif
    for(unsigned i=first;i<layout.total;++i) {
        const auto w=workerAt(layout,i),header=read<uintptr_t>(w),chunk=read<uintptr_t>(w+4);
        if(!chunk || header<chunk || header-chunk>=0x800000) continue;
        Target row{};row.kind=read<uint8_t>(header);
        if(row.kind!=1 && row.kind!=2 && row.kind!=5 && !(FFX2_EXPERIMENTAL_NAVIGATION && rectangle(row.kind))) continue;
        if(row.kind!=3 && !enabled(w,row.kind)) continue;
        row.worker=i;row.record=w;row.chunk=chunk;row.header=header;row.local=read<uint16_t>(w+0x2e,0xffff);
        row.scriptWorkers=read<uint16_t>(chunk+0x34);
        if(row.local>=row.scriptWorkers || row.local>=500 ||
           read<unsigned>(chunk+0x38+row.local*4,~0u)!=header-chunk) continue;
        const auto off=read<unsigned>(chunk+0xc);
        if(off && off<=0x800000 && chunk<=UINTPTR_MAX-off-sizeof row.script &&
           copy(chunk+off,row.script,sizeof row.script)) row.scriptLength=read<unsigned>(chunk);
        unsigned expected=row.kind==1 || monitored(row.kind)?2:4;
#if FFX2_EXPERIMENTAL_NAVIGATION
        if(row.kind==3) {
            expected=boxEntry(row);
            if(!enabled(w,row.kind,expected)) continue;
        }
#endif
        row.entry=callback(w,header,row.kind,expected);
        if(row.entry==0xffff || (row.kind!=1 && row.entry!=expected)) continue;
        if(row.kind==1) {
            uintptr_t talk=0;unsigned remaining=0;
            if(!talkBody(row,talk,remaining) || !readActorTarget(s,row) || !talkShape(row)) continue;
            captureTalkName(row,talk,remaining);
            needsCharset|=row.labelBytes>1;
        } else {
            const auto g=geometry(row);
            row.lineHeight=read<float>(g+0x1c,NAN);
            if(!row.scriptLength || !playerTrigger(row) || !std::isfinite(row.lineHeight) ||
               !point(g,row.position) || !point(g+0x30,row.end)) continue;
#if FFX2_EXPERIMENTAL_NAVIGATION
            // The chapter-one route already owns these names and the reachable
            // approach. Copy the enabled control's actual center for Confirm.
            if(first && row.chunk==guide.chunk && row.kind==3 && row.entry==2 &&
               (row.local==17 || row.local==18) && scriptIs(row,"mtgz1400",11916,50)) {
                if(row.local==ruins::switchLocal(guide)) {
                    auto& marker=out.rows[0];
                    marker.talkCenter=row.position;
                    marker.talkHeight=row.lineHeight;
                    marker.talkAngle=read<float>(g+0x3c,NAN);
                    marker.talkRange=talkReach(g);
                }
                continue;
            }
#endif
            // Rectangles overlay the second endpoint with half width, rotation and half depth.
            if(rectangle(row.kind)) {
                if(row.end.x<=0 || row.end.z<=0) continue;
                if(row.kind==3 && row.entry==2) {
                    row.talkCenter=row.position;
                    row.talkRange=talkReach(g);
                    if(!std::isfinite(row.talkRange) || row.talkRange<0) continue;
                    needsAction=true; // A raised control names the climb button.
                }
            } else if(distanceXZ(row.position,row.end)<.001) continue;
            needsAction|=tutorialLine(row)!=nullptr;
        }
        out.rows[out.count++]=row;
    }
    if(needsCharset) out.charsetBytes=captureFfx2Charset(out.charset);
    if(needsAction) {
        ffx2text::FieldIconNames icons{};
        if(captureFfx2Icon(ActionIcon,icons)) out.action=icons[ffx2text::fieldIconAction(ActionIcon)];
    }
    return true;
}
static bool validateTarget(const Pose& s,const Target& row,const char** why,TargetChange* change,Target* refreshed,
                           PilotTalkState* pad) {
    const char* unused=nullptr;
    auto& reason=why?*why:unused;
    TargetChange ignored;
    auto& detail=change?*change:ignored;
    // Only the walk owner may refresh a moving talk actor. Bound horizontal
    // displacement to two navigation steps; vertical/identity guards stay exact.
    const double drift=!pad && refreshed && row.kind==1 && (row.modelKey[0]=='n' || row.modelKey[0]=='c')?2*11.13:.1;
    const auto moved=[&](const char* xz,const char* y,Point before,Point after) {
        const auto distance=distanceXZ(before,after);
        return (distance>drift && detail.differs(xz,0,distance)) ||
            (std::abs(before.y-after.y)>.1 && detail.differs(y,before.y,after.y));
    };
    Layout layout;reason="target worker";
    if(detail.differs("worker layout available",1,workers(layout)) ||
       detail.differs("destination worker present",1,row.worker<layout.total) ||
       detail.differs("destination worker address",row.record,workerAt(layout,row.worker)) ||
       detail.differs("target header",row.header,read<uintptr_t>(row.record)) ||
       detail.differs("target chunk",row.chunk,read<uintptr_t>(row.record+4)) ||
       detail.differs("destination id",row.local,read<uint16_t>(row.record+0x2e,0xffff))) return false;
    const bool boxTalk=row.kind==3 && row.entry==2;
    if(pad) {
        // The pad can disable talk before expiry. Missing data is still a rejection.
        const auto w=row.record;
        if(detail.differs("talk state available",1,copy(w+0x34,&pad->state,sizeof pad->state) &&
            copy(w+0x36,&pad->flags36,1) && copy(w+0xaa,&pad->aa,1) && copy(w+0xab,&pad->ab,1))) return false;
    } else if(detail.differs("target enabled",1,enabled(row.record,row.kind,row.entry))) return false;
    if(detail.differs("target callback",row.entry,callback(row.record,row.header,row.kind,row.kind==1?2:row.entry))) return false;
    if(rectangle(row.kind) && (detail.differs("box type",row.kind,read<uint8_t>(row.header)) ||
       (boxTalk && detail.differs("box talk range",row.talkRange,talkReach(geometry(row)))))) return false;
    Point pos,end;auto latest=row;
    if(row.kind==1) {
        auto shape=row;reason="talk shape";
        if(detail.differs("talk shape available",1,talkShape(shape)) ||
           moved("talk center XZ displacement","talk center Y",row.talkCenter,shape.talkCenter) ||
           detail.differs("talk range",row.talkRange,shape.talkRange) ||
           detail.differs("talk height",row.talkHeight,shape.talkHeight) ||
           detail.differs("talk angle",row.talkAngle,shape.talkAngle)) return false;
        latest.talkCenter=shape.talkCenter;
        reason="target actor";
        if(detail.differs("target actor",row.actor,read<uintptr_t>(row.record+0x9c)) ||
           detail.differs("target actor live",1,liveActor(s,row.actor)) ||
           detail.differs("target model",row.model,read<uint16_t>(row.actor)) ||
           detail.differs("target position available",1,point(row.actor+0xc,pos))) return false;
        if(row.party>=0 && (detail.differs("worker party id",row.party,read<int>(row.record+0x40,-1)) ||
            detail.differs("actor party id",row.party,read<int>(row.actor+0x198,-1)))) return false;
    } else if(reason="target line";detail.differs("target player line",1,playerTrigger(row)) ||
              detail.differs("target line height",row.lineHeight,read<float>(geometry(row)+0x1c,NAN)) ||
              detail.differs("target position available",1,point(geometry(row),pos)) ||
              detail.differs("target line end available",1,point(geometry(row)+0x30,end)) ||
              moved("target line end XZ displacement","target line end Y",row.end,end)) return false;
    reason="target position";
    if(moved("target position XZ displacement","target position Y",row.position,pos)) return false;
    latest.position=pos;if(refreshed) *refreshed=latest;
    reason=nullptr;return true;
}
bool currentTarget(const Pose& s,const Target& row,const char** why,TargetChange* change,Target* refreshed) {
#if FFX2_EXPERIMENTAL_NAVIGATION
    if(row.kind==RuinsGuide) {
        Target fresh{};
        if(!ruins::capture(s,read<uintptr_t>(fieldAddress(Ffx2Only::FieldController)+0x1c),fresh) ||
           fresh.record!=row.record || fresh.chunk!=row.chunk || fresh.header!=row.header ||
           fresh.actor!=row.actor || fresh.entry!=row.entry) {
            if(why) *why="ledge changed";
            return false;
        }
        if(refreshed) *refreshed=row;
        return true;
    }
#endif
    return validateTarget(s,row,why,change,refreshed,nullptr);
}
bool pilotPadTarget(const Pose& s,Target& row,TargetChange& change,PilotTalkState& talk) {
    if(change.differs("pilot room",182,s.room) || change.differs("pilot kind",1,row.kind) ||
       change.differs("pilot tag",1,row.bridgePilot)) return false;
    // Use the live model position for the five-step limit, even within stationary drift.
    return validateTarget(s,row,nullptr,&change,&row,&talk);
}
TalkView captureTalkView() {
    // 0x3211e7 calls 0x349a10 with the player worker's facing at geometry +0x34,
    // the talk angle and the controller position +0x218/+0x220. The bearing to
    // the talk center less the facing, wrapped to one turn, must stay under the angle.
    // Unreadable facing data never holds back arrival.
    Layout layout;
    const auto ctrl=fieldAddress(Ffx2Only::FieldController);
    const auto index=read<uint16_t>(ctrl+0xa,0xffff);
    if(!workers(layout) || index>=layout.total) return {};
    const auto w=workerAt(layout,index);
    const auto kind=read<uint8_t>(read<uintptr_t>(w),4);
    if(!w || kind==4) return {};
    TalkView view;
    view.facing=read<float>(w+(monitored(kind)?0x284:0x558)+0x34,NAN);
    view.valid=std::isfinite(view.facing) && point(ctrl+0x218,view.player);
    return view;
}
Facing talkFacing(const TalkView& view,const Target& row) {
    if(!view.valid || (row.kind!=1 && row.kind!=RuinsGuide) ||
       !std::isfinite(row.talkAngle) || !(row.talkAngle>0)) return Facing::Unknown;
    const auto delta=std::atan2(row.talkCenter.z-view.player.z,row.talkCenter.x-view.player.x)-view.facing;
    const auto angle=std::abs(std::remainder(delta,2*3.14159265358979323846));
    return angle<row.talkAngle?Facing::Toward:Facing::Away;
}
int reidentifiedWorker(const Targets& targets,const Target& old,bool sameRevision) {
    if(!old.kind) return -1;
    int found=-1;
    for(unsigned i=0;i<targets.count;++i) {
        const auto& t=targets.rows[i];
        if(t.kind!=old.kind || t.model!=old.model || t.local!=old.local || t.entry!=old.entry ||
           t.scriptLength!=old.scriptLength || t.scriptWorkers!=old.scriptWorkers ||
           t.party!=old.party || std::strncmp(t.script,old.script,sizeof t.script) || std::strcmp(t.modelKey,old.modelKey)) continue;
        if(sameRevision) {
            if(t.worker==old.worker && t.actor==old.actor && t.header==old.header)
                return static_cast<int>(t.worker);
            continue;
        }
        if(!t.scriptLength || !t.script[0]) continue;
        // On control return native storage can be rebuilt. Only a unique
        // matching script/local and model may take over the old selection.
        if(found>=0) return -1;
        found=static_cast<int>(t.worker);
    }
    return found;
}
static std::wstring actionKey(const Targets& targets) {
    if(!targets.action.front() || targets.action.back()) return {};
    return wideFromUtf8(targets.action.data());
}
static void approachKey(Entity& e,const Targets& targets,bool release) {
    const auto key=actionKey(targets);
    if(!key.empty()) e.name+=release?L". Approach without holding "+key:L". Hold "+key+L" on approach";
}
static void dropKey(Entity& e,const std::wstring& key) {
    if(!key.empty()) e.name+=L". Hold "+key+L" with Up and Right to jump across. Release "+key+L" for the chest";
}
#if FFX2_EXPERIMENTAL_NAVIGATION
static void chestApproach(Entity& e,const Pose& pose,const Targets& targets,const ruins::Stop& stop) {
    const auto key=actionKey(targets);
    e.zone.range=.5;
    // Before the turn the route still runs along the upper walkway. Keep
    // the tutorial name and identity, and describe both choices at its end.
    if(pose.floor<477) {
        e.name=L"Drop point";
        dropKey(e,key);
        return;
    }
    // Both sides of 478/511 share X 4.61..7.14. Approach the middle of
    // the lane, then aim straight through the nearest part of the lip.
    if(std::abs(pose.player.z-e.position.z)<4) e.position.x=std::clamp(pose.player.x,4.62,7.13);
    e.zone.center=e.position;
    if(key.empty()) return;
    // Keep a camera direction out of the moving beacon's remembered name.
    // At zero distance give the actual push, even if P would say "here".
    e.name+=L". Hold "+key;
    const auto push=cameraDirectionLabel({stop.dx,0,stop.dz},pose.forward,pose.camera);
    if(stop.dz>0 && (!std::wcscmp(push,L"east") || !std::wcscmp(push,L"northeast")))
        e.name+=L" with Up and Right";
    else if(pose.camera && inInteractionZone(e.zone,pose.player)) e.name+=std::wstring(L" and move ")+push;
    else e.name+=L" on approach";
}
#endif
std::vector<Entity> fieldEntities(const Pose& s,const Targets& targets,[[maybe_unused]] bool finishBase) {
    std::vector<Entity> rows;
    ffx2text::Charset charset;
    if(targets.charsetBytes) parseFfx2Charset(targets.charset,targets.charsetBytes,charset);
#if FFX2_EXPERIMENTAL_NAVIGATION
    const auto* guide=targets.count && targets.rows[0].kind==RuinsGuide?&targets.rows[0]:nullptr;
    const auto* stop=guide?&ruins::stops[guide->entry]:nullptr;
#endif
    for(unsigned i=0;i<targets.count;++i) {
        const auto& t=targets.rows[i];Entity e;e.worker=t.worker;e.id=t.model;e.position=t.position;
#if FFX2_EXPERIMENTAL_NAVIGATION
        if(t.kind==RuinsGuide) {
            if(!stop || stop->local) continue; // Require the enabled native line below.
            e.name=stop->name;e.category=L"Event";
            // Plan to the near rim only. Aim slightly through it so P still
            // gives a direction when standing against the wall.
            e.zone.valid=true;e.zone.shape=1;e.zone.range=1.5;e.zone.height=4;e.zone.center=t.position;
            // A wider goal stops one face early on the stairs and outside
            // the controls' 10.5-unit interaction radius at the elevator.
            if(stop->action==ruins::Walk) e.zone.range=.5;
            else if(t.entry==ruins::GapJump || t.entry==ruins::ChestReturn) chestApproach(e,s,targets,*stop);
            else {
                if(finishBase && t.entry>=ruins::Base6 && t.entry<ruins::Base13 && t.entry!=ruins::BaseReturn) {
                    e.name=std::wstring(L"To ")+ruins::stops[ruins::nextBase(t.entry)].name;
                    e.name+=t.entry<=ruins::Base7?L". Finish this jump":L". Finish this climb";
                }
                approachKey(e,targets,stop->action==ruins::Release);
                e.position.x+=2*stop->dx;e.position.z+=2*stop->dz;
            }
        } else
#endif
        if(t.kind!=1) {
#if FFX2_EXPERIMENTAL_NAVIGATION
            if(stop && guide->chunk==t.chunk && t.local==stop->local && stop->local &&
               (stop->local>=61 ? t.kind==5 && t.entry==2 : t.kind==2 && t.entry==4)) {
                e.name=stop->name;e.category=stop->action==ruins::ExitLine?L"Exit":L"Event";
            } else if(stop && tutorialLine(t)) continue;
            else
#endif
            if(const auto name=tutorialLine(t)) {
                e.name=name;e.category=L"Event";
                if(t.local==60) dropKey(e,actionKey(targets));
                else approachKey(e,targets,false);
            } else if(!nameFieldTrigger(t,e)) continue;
            if(rectangle(t.kind)) {
                auto& z=e.zone;z.shape=3;z.valid=true;z.worker=t.worker;z.center=t.position;
                z.width=t.end.x;z.angle=t.end.y;z.depth=t.end.z;z.height=t.lineHeight;
                z.talk=t.kind==3 && t.entry==2;z.crossing=!z.talk;z.range=t.talkRange;
                if(z.talk) e.climbKey=actionKey(targets);
            } else {
                if(t.kind==2 && std::any_of(targets.rows.begin(),targets.rows.begin()+targets.count,
                    [&](const Target& named){return sharesDoorway(t,named);})) continue;
                e.position={(t.position.x+t.end.x)/2,(t.position.y+t.end.y)/2,(t.position.z+t.end.z)/2};
                e.zone.shape=2;e.zone.center=t.position;e.zone.end=t.end;e.zone.crossing=true;e.zone.valid=true;e.zone.height=t.lineHeight;
            }
        } else {
            e.zone.valid=true;e.zone.shape=1;e.zone.center=t.talkCenter;e.zone.worker=t.worker;
            e.zone.range=t.talkRange;e.zone.height=t.talkHeight;e.zone.viewAngle=t.talkAngle;e.zone.talk=true;
            nameTalkEntity(t,charset,e);
            if(t.local==2 && t.entry==2 && scriptIs(t,"open0200",14241,26) && std::strcmp(t.modelKey,"c008")==0) {
                e.category=L"NPC";e.name=L"Moogle";
            }
        }
        e.distance=distanceXZ(s.player,e.position);rows.push_back(std::move(e));
    }
    return rows;
}
}
