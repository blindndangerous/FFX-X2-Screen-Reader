#include "ffx2_nav.hpp"
#if FFX2_EXPERIMENTAL_NAVIGATION
#include "ffx2_lm.hpp"
#include "ffx2_lm_text.hpp"
#include "events.hpp"
#include "profile.hpp"
#include "camera_direction.hpp"
#include "nav_categories.hpp"
#include "process_storage.hpp"
#include "speech_domains.hpp"
#include "mod_menu.hpp"
#include "settings.hpp"
#include "log_capture.hpp"
#include <cstring>

namespace ffx {
namespace {
constexpr unsigned MapWidth=64,SlotCount=128,MapObjects=0x7770;
constexpr unsigned ObjectStride=0x40,PositionOffset=0x20;
struct MapObject {
    int16_t x,reserved,z;
    uint16_t id;
};
static_assert(sizeof(MapObject)==8 && offsetof(MapObject,id)==6);
bool copyObjects(uintptr_t root,MapObject (&slots)[SlotCount]) {
    if(!root || root>UINTPTR_MAX-MapObjects-SlotCount*ObjectStride) return false;
    for(unsigned i=0;i<SlotCount;++i)
        if(!copy(root+MapObjects+i*ObjectStride+PositionOffset,&slots[i],sizeof slots[i])) return false;
    return true;
}
struct MapSnapshot {
    MapObject slots[SlotCount];
    uint8_t explored[MapWidth*MapWidth];
    nav::BrowseAction action;
    unsigned serial,visit;
    ULONGLONG requestedAt;
};
struct NameSnapshot {unsigned serial,visit;MapObject player,object;LmText text;};
// The worker asks for one selected label. PInput copies it on the next native tick.
// A newer command supersedes an outstanding label without losing browser movement.
std::atomic<uint64_t> nameRequest{0};
std::atomic<unsigned> latestSerial{0};
unsigned latestEpoch=0,latestVisit=0; // Native owner only.
struct Selection : nav::DeferredBrowser {
    unsigned epoch=0,visit=0,serial=0;
    ULONGLONG requestedAt=0;
    speechq::Header anchor{};
};
ProcessStorage<Selection> selection;
bool onGrid(const MapObject& obj) {
    return obj.x>=0 && unsigned(obj.x)<MapWidth && obj.z>=0 && unsigned(obj.z)<MapWidth;
}
Point point(const MapObject& obj) {return {double(obj.x),0,double(obj.z)};}
unsigned category(uint16_t id) {
    switch(id>>12) {
    case 1:return 5; // NPC
    case 2:case 5:case 6:return 6; // Object
    // Exploration does not establish trap reveal. Type A is not a verified
    // mapping from a map object to a warehouse label.
    default:return 0;
    }
}
std::vector<Entity> objects(const MapSnapshot& map,Point player) {
    std::vector<Entity> rows;
    unsigned unbound=0;
    for(unsigned i=1;i<SlotCount;++i) {
        const auto& object=map.slots[i];
        const auto kind=category(object.id);
        if(!onGrid(object) || map.explored[object.x*MapWidth+object.z]!=1) continue;
        if(!kind) {
            if((object.id>>12)==7 || (object.id>>12)==10) ++unbound;
            continue;
        }
        Entity e;e.worker=i;e.id=object.id;e.category=nav::catalogCategoryName(kind);
        e.position=point(object);e.distance=distanceXZ(player,e.position);
        rows.push_back(std::move(e));
    }
    if(unbound && map.action==nav::BrowseAction::List)
        recordLog("FFX-2 Last Mission withheld %u objects without verified reveal or label",unbound);
    return rows;
}
void choose(const MapSnapshot& map,const speechq::Header& h) {
    auto& b=selection.get();
    if(b.epoch!=h.generation || b.visit!=map.visit) {
        b={};b.epoch=h.generation;b.visit=map.visit;
    }
    b.anchor=h;b.anchor.ticketSource=&latestSerial;b.anchor.ticket=map.serial;
    b.requestedAt=map.requestedAt;
    const bool found=b.select(map.action,objects(map,point(map.slots[0])),[&](std::wstring heading) {
        if(map.serial==latestSerial.load()) speechq::emitOwned(std::move(heading),b.anchor,"ffx2-navigation",false,true);
    });
    b.serial=found?map.serial:0;
    if(map.serial==latestSerial.load())
        nameRequest.store(found?(uint64_t{map.serial}<<32)|(unsigned(b.row.worker)<<16)|b.row.id:0);
}
void prepareBrowser(const speechq::Header& h,const std::wstring& data) {
    if(h.generation!=generation()) return;
    if(data.size()*sizeof(wchar_t)==sizeof(MapSnapshot)) {
        MapSnapshot map;std::memcpy(&map,data.data(),sizeof map);
        if(map.visit==lmFloorVisit()) choose(map,h);
    } else if(data.size()*sizeof(wchar_t)==sizeof(NameSnapshot)) {
        NameSnapshot p;std::memcpy(&p,data.data(),sizeof p);
        auto& b=selection.get();
        if(b.serial!=p.serial || b.epoch!=h.generation || b.visit!=p.visit || p.visit!=lmFloorVisit()) return;
        if(p.serial!=latestSerial.load()) return;
        nav::CameraScope camera({},{},false); // A direction needs the live-proven dungeon basis.
        auto line=b.describe(p.text.decode(),point(p.player),point(p.object),1.0);
        if(line.empty()) {
            recordLog("FFX-2 Last Mission object name unavailable id=0x%04x",b.row.id);
            return;
        }
        if(speechq::emitOwned(std::move(line),b.anchor,"ffx2-navigation",false,b.interrupt)) {
            const auto now=GetTickCount64();
            recordLog("FFX-2 Last Mission browser request-ms=%llu position-age-ms=%llu",now-b.requestedAt,now-h.queuedAt);
        }
    }
}
}
void retireLmBrowser() {
    ++latestSerial;
    nameRequest.store(0);
}
void installLmBrowserWorker() {
    selection.prepare();
    speechq::registerDomain(speechq::Ffx2LmBrowserDomain,prepareBrowser,nullptr);
}
void submitLmBrowser(nav::BrowseAction action) {
    if(!lmBrowserAvailable() || !gameFocused() || modMenuActive()) return;
    const auto root=lmDungeon();
    MapSnapshot map;
    map.requestedAt=GetTickCount64();
    map.serial=++latestSerial;
    if(!map.serial) map.serial=++latestSerial;
    if(!copyObjects(root,map.slots) || !onGrid(map.slots[0]) || map.slots[0].id>2 ||
        !copy(root+0x50e0,map.explored,sizeof map.explored)) {
        output(nav::NoDestinations,false,"ffx2-navigation");return;
    }
    map.action=action;map.visit=lmFloorVisit();
    const auto epoch=generation();
    if(speechq::captureDomain(speechq::Ffx2LmBrowserDomain,map,epoch)) {
        latestVisit=map.visit;latestEpoch=epoch;
    } else output(nav::NavigationBusy,false,"ffx2-navigation");
}
void pumpLmBrowserName() {
    if(!nameRequest.load()) return;
    const auto request=nameRequest.exchange(0);
    if(!request || unsigned(request>>32)!=latestSerial.load() || latestEpoch!=generation() ||
        !lmBrowserAvailable() || latestVisit!=lmFloorVisit() || !gameFocused() || modMenuActive()) return;
    const auto slot=unsigned((request>>16)&0xffff);
    const auto id=static_cast<uint16_t>(request);
    const auto root=lmDungeon();
    if(!slot || slot>=SlotCount || !root || root>UINTPTR_MAX-MapObjects-SlotCount*ObjectStride) return;
    NameSnapshot p{unsigned(request>>32),latestVisit,{},{},{}};
    const auto first=root+MapObjects+PositionOffset;
    if(!copy(first,&p.player,sizeof p.player) || !onGrid(p.player) || p.player.id>2 ||
        !copy(first+slot*ObjectStride,&p.object,sizeof p.object) || p.object.id!=id || !onGrid(p.object) ||
        read<uint8_t>(root+0x50e0+p.object.x*MapWidth+p.object.z)!=1) return;
    p.text.capture(id);
    if(!speechq::captureDomain(speechq::Ffx2LmBrowserDomain,p,latestEpoch)) {
        uint64_t empty=0;nameRequest.compare_exchange_strong(empty,request);
    }
}
}
#endif
