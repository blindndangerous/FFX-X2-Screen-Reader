#include "ffx2_nav.hpp"
#if FFX2_EXPERIMENTAL_NAVIGATION
#include "ffx2_location.hpp"
#include "ffx2_lm.hpp"
#include "ffx2_nav_walk.hpp"
#include "camera_direction.hpp"
#include "mod_menu.hpp"
#include "nav_format.hpp"
#include "nav_browser.hpp"
#include "process_storage.hpp"
#include "settings.hpp"
#include "speech_domains.hpp"
#include <algorithm>
#include <cstring>

namespace ffx::x2nav {
namespace {
using Query=nav::BrowseAction;
struct Frame {
    Pose pose;
    Targets targets;
    Floor floor;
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
struct FieldBrowser : nav::Browser {
    unsigned epoch=0,room=0,visit=0,revision=0;
    Target identity{};
};
ProcessStorage<FieldBrowser> browser;
void say(const Frame& f,const speechq::Header& h,std::wstring text,bool interrupt=true) {
    if(h.generation==generation() && f.revision==fieldRevision()) speechq::emitOwned(std::move(text),h,"ffx2-navigation",false,interrupt);
}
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
    if(mesh.triangles.empty()) {say(f,h,L"Collision data unavailable.");return;}
    auto zone=target.zone;
    if(zone.talk) {
        for(const auto& other:rows) if(other.worker!=target.worker && other.zone.talk &&
           distanceXZ(zone.center,other.zone.center)<=zone.range+other.zone.range)
            zone.competing.push_back(static_cast<const InteractionShape&>(other.zone));
        if(inInteractionZone(zone,f.pose.player)) {say(f,h,target.name+L" is within reach.");return;}
    }
    const auto points=interactionRoute(mesh,f.pose.player,zone);
    if(points.size()<2) {say(f,h,L"No connected collision route to "+target.name+L".");return;}
    const auto directions=routeDirectionsText(points,11.13,setting(Setting::PartialSteps)!=0);
    std::wstring text=target.name+L". "+directions;
    if(f.walk) {
        const auto it=std::find_if(f.targets.rows.begin(),f.targets.rows.begin()+f.targets.count,
            [&](const Target& row){return static_cast<int>(row.worker)==target.worker;});
        if(it==f.targets.rows.begin()+f.targets.count || !offerWalk(f.walk,f.epoch,f.at,f.pose,*it,f.floor,points,zone)) {
            say(f,h,L"Auto walk unavailable. Request the route again.");return;
        }
        refused.request=0;text=setting(Setting::AutoWalkPath)?L"Auto walk. "+text:L"Auto walk to "+target.name;
    }
    say(f,h,std::move(text));
}
void browseField(const Frame& f,const speechq::Header& h) {
    auto& b=browser.get();
    if(b.epoch!=f.epoch || b.room!=f.pose.room || b.visit!=f.visit) {
        b={};b.epoch=f.epoch;b.room=f.pose.room;b.visit=f.visit;
    }
    const bool sameRevision=b.revision==f.revision;
    b.refresh([&]{return fieldEntities(f.pose,f.targets);},
        [](const Entity& e){return std::make_pair(e.worker,e.id);},
        sameRevision && b.identity.kind && f.query!=Query::List);
    const int worker=reidentifiedWorker(f.targets,b.identity,sameRevision);
    b.revision=f.revision;
    const auto visible=[&](const Entity& e){return b.inCategory(e);};
    const auto matches=[&](const Entity& e){return e.worker==worker;};
    const auto forward=f.pose.forward;
    nav::CameraScope camera(forward,{forward.z,0,-forward.x},f.pose.camera);
    const auto remember=[&](const Entity& e){
        const auto end=f.targets.rows.begin()+f.targets.count;
        const auto target=std::find_if(f.targets.rows.begin(),end,[&](const Target& t){return static_cast<int>(t.worker)==e.worker;});
        b.identity=*target; // fieldEntities emits only captured workers.
    };
    const bool selected=b.browse(f.query,visible,matches,
        [&](std::wstring heading){say(f,h,std::move(heading));},
        [&](const Entity& e,unsigned count,bool interrupt,bool indexed){
            remember(e);
            say(f,h,b.rowLine(e,f.pose.player,count,indexed,[]{return true;},L"",L""),interrupt);
        },
        [&](const Entity* e,unsigned count){
            if(e) {remember(*e);route(f,*e,b.entities,h);}
            else say(f,h,count?L"Select a destination first.":nav::NoEntitySelected);
        });
    if(!selected) {b.identity={};rejectWalk(f.walk);}
}
void prepare(const speechq::Header& h,const std::wstring& bytes) {
    if(prepareWalkUpdate(h,bytes)) return;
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
    browseField(f,h);
}
bool available() {return nativeGameThread() && recentField(generation()) && !ffx2LastMission() && !modMenuActive() && gameFocused();}
bool browseAvailable() {return available() || (lmBrowserAvailable() && gameFocused() && !modMenuActive());}
void submit(Query q) {
    if(lmBrowserAvailable()) {submitLmBrowser(q);return;}
    if(q==Query::Route && cancelWalk()) {output(L"Auto walk stopped.",false,"ffx2-navigation");return;}
    if(q!=Query::Distance) cancelWalk();
    Pose pose;
    if(!available() || !fieldPose(pose)) {output(L"Field navigation unavailable.",false,"ffx2-navigation");return;}
    for(unsigned slot=0;slot<SlotCount;++slot) {
        unsigned empty=0;
        if(!tickets[slot].compare_exchange_strong(empty,Writing)) continue;
        auto& f=frames.get()[slot];f.at=GetTickCount64();f.epoch=generation();f.pose=pose;f.query=q;f.walk=0;f.revision=fieldRevision();
        f.visit=fieldRoomVisit();
        if(q!=Query::Position && !fieldTargets(pose,f.targets)) {
            tickets[slot].store(0);output(nav::NoDestinations,false,"ffx2-navigation");return;
        }
        if(q==Query::Route) {
            captureFloor(f.floor,pose.actor);
            if(setting(Setting::AutoWalk)) f.walk=requestWalk();
        }
        if(++serial==Writing) serial=1;
        const Ticket ticket{slot,serial};
        tickets[slot].store(serial);
        if(speechq::captureDomain(speechq::Ffx2NavigationDomain,ticket,f.epoch)) return;
        rejectWalk(f.walk);tickets[slot].store(0);break;
    }
    output(nav::NavigationBusy,false,"ffx2-navigation");
}
void movement(Event& e) {
    if(!installed || !nativeGameThread()) return;
    Pose pose;
    PoseFailure failure=PoseFailure::None;
    const bool field=gameFocused() && !modMenuActive() && fieldPose(pose,&failure);
    observeFieldTick(field?&pose:nullptr,e.epoch,failure);
    if(field) observeFfx2Location(e.epoch,pose.room);
    else suspendFfx2Location();
}
}
}
namespace ffx {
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
    hotkeyWhen(VK_OEM_3,[](bool){submit(Query::List);},browseAvailable);
    hotkeyWhen(VK_OEM_4,[](bool shift){submit(shift?Query::CategoryPrevious:Query::Previous);},browseAvailable);
    hotkeyWhen(VK_OEM_6,[](bool shift){submit(shift?Query::CategoryNext:Query::Next);},browseAvailable);
    hotkeyWhen('P',[](bool){submit(Query::Distance);},browseAvailable);
    hotkeyWhen(VK_OEM_5,[](bool){submit(Query::Route);},available);
    installed=true;return true;
}
}
#else
namespace ffx {bool installFfx2Navigation() {return false;}}
#endif
