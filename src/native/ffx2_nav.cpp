#include "ffx2_nav.hpp"
#if FFX2_EXPERIMENTAL_NAVIGATION
#include "ffx2_location.hpp"
#include "ffx2_nav_walk.hpp"
#include "camera_direction.hpp"
#include "mod_menu.hpp"
#include "nav_format.hpp"
#include "route_text_cap.hpp"
#include "navigation_order.hpp"
#include "process_storage.hpp"
#include "settings.hpp"
#include "speech_domains.hpp"
#include <algorithm>
#include <cstring>

namespace ffx::x2nav {
namespace {
enum class Query { List,Next,Previous,Distance,Route,Position,CategoryNext,CategoryPrevious };
struct Frame {
    Pose pose;
    Targets targets;
    Floor floor;
    Facing facing;
    Query query{};
    ULONGLONG at=0;
    unsigned epoch=0,revision=0,visit=0,walk=0;
};
struct Ticket {unsigned slot,serial;};
constexpr unsigned SlotCount=4;
ProcessStorage<std::vector<Frame>> frames;
std::array<std::atomic<unsigned>,SlotCount> tickets{};
unsigned serial=0; // Native owner, distinct from selection state on preparation.
bool installed=false;
constexpr unsigned Writing=~0u;
constexpr const wchar_t* categories[]={L"All",L"Exit",L"Event",L"Save Sphere",L"Treasure Chest",L"Shop",L"NPC",L"Object"};
struct Browser {
    unsigned epoch=0,room=0,visit=0,category=0,revision=0;
    Target selected{};
    int worker=-1;
    std::vector<Entity> previous;
};
ProcessStorage<Browser> browser;
int selectedWorker(const Browser& b,const Frame& f) {
    if(b.worker<0) return -1;
    const auto& old=b.selected;
    int found=-1;
    for(unsigned i=0;i<f.targets.count;++i) {
        const auto& t=f.targets.rows[i];
        if(t.kind!=old.kind || t.model!=old.model || t.local!=old.local || t.entry!=old.entry ||
           t.scriptLength!=old.scriptLength || t.scriptWorkers!=old.scriptWorkers ||
           t.party!=old.party || std::strncmp(t.script,old.script,sizeof t.script) || std::strcmp(t.modelKey,old.modelKey)) continue;
        if(b.revision==f.revision) {
            if(static_cast<int>(t.worker)==b.worker && t.actor==old.actor && t.header==old.header)
                return b.worker;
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
void say(const Frame& f,const speechq::Header& h,std::wstring text,bool interrupt=true) {
    if(h.generation==generation() && f.revision==fieldRevision()) speechq::emitOwned(std::move(text),h,"ffx2-navigation",false,interrupt);
}
// Readouts follow FFX navigation.cpp word for word: label, distance to one
// decimal, then a compass or clock bearing from the copied camera.
std::wstring label(const Entity& e) {return e.name.empty()?e.category:e.name;}
std::wstring bearing(const Frame& f,Point to,bool height=true,const wchar_t* clockPrefix=L"at ") {
    const Point delta{to.x-f.pose.player.x,height?to.y-f.pose.player.y:0,to.z-f.pose.player.z};
    return destinationBearing(delta,f.pose.forward,f.pose.camera,setting(Setting::ClockDirections)!=0,clockPrefix);
}
constexpr const wchar_t* Busy=L"Navigation action is unavailable or busy. Request the route again after it recovers.";
constexpr const wchar_t* Unready=L"Navigation data is unavailable. Waiting for the field to become ready.";
void retire() {
    for(unsigned i=0;i<SlotCount;++i) {
        const auto t=tickets[i].load();
        if(t && t!=Writing && frames.get()[i].epoch!=generation()) tickets[i].store(0);
    }
}
void route(const Frame& f,const Entity& target,const std::vector<Entity>& rows,const speechq::Header& h) {
    struct Refuse {unsigned request;~Refuse() {rejectWalk(request);}} refused{f.walk};
    if(!f.pose.camera) {say(f,h,L"Camera direction unavailable.");return;}
    auto mesh=decodeFloor(f.floor,f.pose.floor,f.pose.player);
    if(mesh.triangles.empty()) {
        say(f,h,label(target)+L": collision data unavailable. Direct distance "+routeSegmentText(distanceXZ(f.pose.player,target.position)/11.13,
            bearing(f,target.position),setting(Setting::PartialSteps)!=0));return;
    }
    auto zone=target.zone;
    if(zone.talk) {
        for(const auto& other:rows) if(other.worker!=target.worker && other.zone.talk &&
           distanceXZ(zone.center,other.zone.center)<=zone.range+other.zone.range)
            zone.competing.push_back(static_cast<const InteractionShape&>(other.zone));
        if(inInteractionZone(zone,f.pose.player)) {
            // FFX wording: the player may still face away, and Enter needs facing.
            const auto facing=bearing(f,zone.center,false,L"");
            if(facing==L"here" || facing==L"unknown") say(f,h,label(target)+L": within interaction range. Facing direction is unavailable at this position");
            else say(f,h,label(target)+L": within interaction range. Face "+facing);
            return;
        }
    }
    const auto points=interactionRoute(mesh,f.pose.player,zone);
    if(points.size()<2) {
        say(f,h,label(target)+(zone.valid?L": no reachable interaction zone on the connected floor":L": no connected collision route"));return;
    }
    if(f.walk) {
        const auto it=std::find_if(f.targets.rows.begin(),f.targets.rows.begin()+f.targets.count,
            [&](const Target& row){return static_cast<int>(row.worker)==target.worker;});
        if(it==f.targets.rows.begin()+f.targets.count || !offerWalk(f.walk,f.epoch,f.at,f.pose,*it,f.floor,points)) {say(f,h,Busy);return;}
        refused.request=0;
    }
    // As in FFX: route legs unless Auto walk hides them, then the walk start.
    const bool walking=setting(Setting::AutoWalk)!=0;
    if(!walking || setting(Setting::AutoWalkPath)) {
        auto directions=routeDirectionsText(points,11.13,setting(Setting::PartialSteps)!=0);
        if(walking) directions=nav::capRouteText(directions);
        say(f,h,directions.empty()?L"Inside the trigger zone":directions);
    }
    if(f.walk) say(f,h,L"Auto walking to "+label(target),!setting(Setting::AutoWalkPath));
}
void prepare(const speechq::Header& h,const std::wstring& bytes) {
    if(bytes.size()*sizeof(wchar_t)!=sizeof(Ticket)) return;
    Ticket t;std::memcpy(&t,bytes.data(),sizeof t);
    if(t.slot>=SlotCount || tickets[t.slot].load()!=t.serial) return;
    struct Release {unsigned slot;~Release(){tickets[slot].store(0);}} release{t.slot};
    const auto& f=frames.get()[t.slot];
    if(h.generation!=f.epoch || h.generation!=generation() || f.revision!=fieldRevision()) {rejectWalk(f.walk);return;}
    if(f.query==Query::Position) {
        wchar_t text[160];
        swprintf_s(text,L"Position X %.1f, Y %.1f, Z %.1f. Field heading %.0f degrees.",
            f.pose.player.x,f.pose.player.y,f.pose.player.z,
            std::fmod(f.pose.yaw*180/3.141592653589793+360.0,360.0));
        say(f,h,text);return;
    }
    auto& b=browser.get();
    if(b.epoch!=f.epoch || b.room!=f.pose.room || b.visit!=f.visit) {
        b={};b.epoch=f.epoch;b.room=f.pose.room;b.visit=f.visit;
    }
    if(b.revision!=f.revision) b.previous.clear();
    auto rows=fieldEntities(f.pose,f.targets);
    const auto key=[](const Entity& e){return std::make_pair(e.worker,e.id);};
    nav::orderEntities(rows,b.previous,key,b.worker>=0 && f.query!=Query::List);
    b.previous=rows;
    if(f.query==Query::CategoryNext || f.query==Query::CategoryPrevious) {
        constexpr unsigned count=_countof(categories);
        b.category=(b.category+(f.query==Query::CategoryNext?1:count-1))%count;b.worker=-1;
    }
    if(b.category) rows.erase(std::remove_if(rows.begin(),rows.end(),
        [&](const Entity& e){return e.category!=categories[b.category];}),rows.end());
    const auto count=static_cast<unsigned>(rows.size());
    const auto heading=b.category?std::wstring(categories[b.category])+L"s":std::wstring(categories[0]);
    const bool category=f.query==Query::CategoryNext || f.query==Query::CategoryPrevious;
    if(f.query==Query::List) say(f,h,std::to_wstring(count)+L" "+heading);
    else if(category) say(f,h,L"category: "+std::wstring(categories[b.category])+L", "+std::to_wstring(count));
    if(!count) {
        b.worker=-1;rejectWalk(f.walk);
        if(f.query==Query::Route) say(f,h,L"No entity selected");
        return;
    }
    const auto targetOf=[&](int worker) {
        return std::find_if(f.targets.rows.begin(),f.targets.rows.begin()+f.targets.count,
            [&](const Target& target){return static_cast<int>(target.worker)==worker;});
    };
    const auto selected=selectedWorker(b,f);
    b.revision=f.revision;
    auto found=std::find_if(rows.begin(),rows.end(),[&](const Entity& e){return e.worker==selected;});
    if(f.query==Query::Route && found==rows.end()) {
        b.worker=-1;rejectWalk(f.walk);say(f,h,L"No entity selected");return;
    }
    unsigned index=found==rows.end()?0:static_cast<unsigned>(found-rows.begin());
    if(f.query==Query::List) index=0;
    else if(found!=rows.end() && f.query==Query::Next) index=(index+1)%count;
    else if(f.query==Query::Previous) index=(index+count-1)%count;
    const auto& row=rows[index];b.worker=row.worker;
    b.selected=*targetOf(row.worker);
    const auto forward=f.pose.forward;
    nav::CameraScope camera(forward,{forward.z,0,-forward.x},f.pose.camera);
    if(f.query==Query::Route) {route(f,row,b.previous,h);return;}
    // List and category keys speak the heading first, then the entry, as FFX does.
    const bool indexed=f.query!=Query::Distance;
    say(f,h,label(row)+(indexed?L", ":L": ")+routeDistanceText(row.distance/11.13,true)+L" steps "+bearing(f,row.position)+
        (indexed?menuIndex(index,count):L""),f.query!=Query::List && !category);
}
bool available() {return nativeGameThread() && recentField(generation()) && !modMenuActive() && gameFocused();}
void submit(Query q) {
    if(q==Query::Route && cancelWalk()) {output(L"Auto walk stopped",false,"ffx2-navigation");return;}
    if(q!=Query::Distance) cancelWalk();
    Pose pose;
    if(!available() || !fieldPose(pose)) {output(Unready,false,"ffx2-navigation");return;}
    for(unsigned slot=0;slot<SlotCount;++slot) {
        unsigned empty=0;
        if(!tickets[slot].compare_exchange_strong(empty,Writing)) continue;
        auto& f=frames.get()[slot];f.at=GetTickCount64();f.epoch=generation();f.pose=pose;f.query=q;f.walk=0;f.revision=fieldRevision();
        f.visit=fieldRoomVisit();
        if(q!=Query::Position && !fieldTargets(pose,f.targets)) {
            tickets[slot].store(0);output(Unready,false,"ffx2-navigation");return;
        }
        if(q==Query::Route) {
            captureFloor(f.floor,pose.actor);f.facing=playerFacing();
            if(setting(Setting::AutoWalk)) f.walk=requestWalk();
        }
        if(++serial==Writing) serial=1;
        const Ticket ticket{slot,serial};
        tickets[slot].store(serial);
        if(speechq::captureDomain(speechq::Ffx2NavigationDomain,ticket,f.epoch)) return;
        rejectWalk(f.walk);tickets[slot].store(0);break;
    }
    output(Busy,false,"ffx2-navigation");
}
void movement(Event& e) {
    if(!installed || !nativeGameThread()) return;
    Pose pose;
    const bool field=fieldPose(pose) && gameFocused() && !modMenuActive();
    observeFieldTick(field?&pose:nullptr,e.epoch);
    if(field) observeFfx2Location(e.epoch,pose.room);
    else suspendFfx2Location();
}
}
}
namespace ffx {
bool ffx2FieldControlled() {return x2nav::installed && x2nav::recentField(generation());}
bool installFfx2Navigation() {
    using namespace x2nav;
    if(nativeProfile!=NativeProfile::Ffx2) return false;
    const auto movementRva=ffx2Rva(Ffx2Only::FieldMovement),padRva=ffx2Rva(Ffx2Only::FieldPadSample);
    const auto disable=ffx2Rva(Ffx2Only::DisableFieldControl);
    const uint8_t movementPrefix[]={0x55,0x8b,0xec,0x83,0xec,0x20},padPrefix[]={0x6a,0,0x6a,0,0x6a,0},
        disablePrefix[]={0x55,0x8b,0xec,0x83,0xec,0x10};
    uint8_t bytes[sizeof movementPrefix];
    if(!copy(address(0)+movementRva,bytes,sizeof bytes) || std::memcmp(bytes,movementPrefix,sizeof bytes) ||
       !copy(address(0)+padRva,bytes,sizeof bytes) || std::memcmp(bytes,padPrefix,sizeof bytes) ||
       !copy(address(0)+disable,bytes,sizeof bytes) || std::memcmp(bytes,disablePrefix,sizeof bytes)) return false;
    frames.prepare();frames.get().resize(SlotCount);browser.prepare();
    if(!hookAddress(address(0)+movementRva,ffx2HookId(movementRva),nullptr,movement) ||
       !hookAddress(address(0)+padRva,ffx2HookId(padRva),nullptr,sampleWalkAxis) ||
       !hookAddress(address(0)+disable,ffx2HookId(disable),[](Event& e){
           if(installed && nativeGameThread()) {observeFieldTick(nullptr,e.epoch);suspendFfx2Location();}
       },nullptr)) return false;
    installFfx2Location();
    speechq::registerDomain(speechq::Ffx2NavigationDomain,prepare,[](unsigned){retire();});
    speechq::registerDomainMaintenance(speechq::Ffx2NavigationDomain,retire);
    hotkeyWhen('M',[](bool shift){if(shift) submit(Query::Position);else {Pose p;if(fieldPose(p)) observeFfx2Location(generation(),p.room,true);}},available);
    hotkeyWhen(VK_OEM_3,[](bool){submit(Query::List);},available);
    hotkeyWhen(VK_OEM_4,[](bool shift){submit(shift?Query::CategoryPrevious:Query::Previous);},available);
    hotkeyWhen(VK_OEM_6,[](bool shift){submit(shift?Query::CategoryNext:Query::Next);},available);
    hotkeyWhen('P',[](bool){submit(Query::Distance);},available);
    hotkeyWhen(VK_OEM_5,[](bool){submit(Query::Route);},available);
    installed=true;return true;
}
}
#else
namespace ffx {bool installFfx2Navigation() {return false;} bool ffx2FieldControlled() {return false;}}
#endif
