#include "ffx2_nav.hpp"
#if FFX2_EXPERIMENTAL_NAVIGATION
#include "ffx2_lm.hpp"
#include "ffx2_lm_text.hpp"
#include "events.hpp"
#include "profile.hpp"
#include "log_capture.hpp"
#include "speech_domains.hpp"
#include "vitals_text.hpp"
#include <cstring>

namespace ffx {
namespace {
using Key=Ffx2Only;
uintptr_t at(Key key) {return address(0)+ffx2Rva(key);}
bool installed=false;
unsigned floorEpoch=0,lastFloor=0;
uintptr_t lastDungeon=0; // Native owner only, used solely for identity.
uintptr_t lastPopup=0; // Native owner only. Never dereference a previous popup.
std::atomic<unsigned> visit{1};
struct FloorLine {unsigned visit,raw; LmText text;};
void changeVisit() {
    ++visit;
    lastPopup=0;
    retireLmBrowser();
}
bool active(Event& e) {return installed && nativeGameThread() && e.epoch==generation() && ffx2LastMission();}
void floorWrite(Event& e) {
    if(!active(e)) return;
    if(!lmDungeon()) return;
    unsigned raw=0;
    if(!copy(at(Key::LmArgument),&raw,sizeof raw)) return;
    if(raw!=lastFloor) {changeVisit();lastFloor=raw;}
    // 0x5f726b scales the stored integer by 0.5. Half/secret records need live confirmation.
    static unsigned submitted=0;
    const auto current=visit.load();
    if(submitted==current) return;
    FloorLine line{current,raw,{}};
    const bool mapped=raw>=2 && raw<=160 && raw%2==0;
    const bool ready=mapped && line.text.capture(static_cast<uint16_t>(0x8000+raw/2));
    if(speechq::captureDomain(speechq::Ffx2LmDomain,line,e.epoch) && (!mapped || ready)) submitted=current;
}

struct PopupLine {unsigned visit;LmText text;};
void beforePopup(Event& e) {
    if(!active(e) || !lmDungeon()) return;
    // A dismissal between calls can rearm the same message address.
    if(lastPopup && read<uintptr_t>(at(Key::LmPopupShown),lastPopup)!=lastPopup) lastPopup=0;
    e.before[0]=visit.load();
    e.before[1]=read<uintptr_t>(at(Key::LmArgument));
}
void afterPopup(Event& e) {
    if(!active(e) || !lmDungeon() || unsigned(e.before[0])!=visit.load()) return;
    // 0x5dea8a publishes the same encoded pointer that 0x5de87d measures.
    const auto shown=read<uintptr_t>(at(Key::LmPopupShown),lastPopup);
    if(shown==lastPopup) return;
    lastPopup=0;
    if(!shown || shown!=uintptr_t(e.before[1])) return;
    PopupLine line{visit.load(),{}};
    auto& text=line.text;
    text.size=captureFfx2Encoded(shown,text.bytes.data(),static_cast<unsigned>(text.bytes.size()));
    // Zero records a refused copy for preparation. One is an empty string.
    if(text.size && (text.size==1 || !captureFfx2Charset(text.charset))) return;
    if(speechq::captureDomain(speechq::Ffx2LmDomain,line,e.epoch)) lastPopup=shown;
}

struct Vitals {uint32_t uid,id; int level,hp,maximum;};
bool playerVitals(Vitals& out) {
    auto node=read<uintptr_t>(at(Key::LmNodeHead));
    for(unsigned i=0;i<128 && node && node<=UINTPTR_MAX-0x1c;++i) {
        uint32_t links[3]{};
        if(!copy(node,links,sizeof links)) return false;
        if((links[2]&0xffff)<=2) { // Same player predicate as 0x6006b0.
            out.uid=links[1];out.id=links[2]&0xffff;
            return copy(node+0x10,&out.level,3*sizeof(int)) && out.level>=1 && out.level<=99 &&
                out.maximum>0 && out.hp>=0 && out.hp<=out.maximum;
        }
        if(node==links[0]) break;
        node=links[0];
    }
    return false;
}
struct ObservedVitals {Vitals values{};unsigned levelSerial=0,hpSerial=0,epoch=0,visit=0;};
ObservedVitals accepted; // Native owner only. Nested stat writes can share one final value.
void beforeStats(Event& e) {
    Vitals old{};
    if(active(e) && lmDungeon() && playerVitals(old)) {
        e.before[0]=visit.load();
        e.before[1]=accepted.levelSerial;
        e.before[2]=accepted.hpSerial;
        std::memcpy(e.copied.data(),&old,sizeof old);e.copiedCount=sizeof old;
    }
}
struct StatLine {unsigned visit; int level,hp,maximum;};
void afterStats(Event& e) {
    Vitals now{},old{};
    if(!active(e) || e.copiedCount!=sizeof old || !lmDungeon() ||
        unsigned(e.before[0])!=visit.load() || !playerVitals(now)) return;
    std::memcpy(&old,e.copied.data(),sizeof old);
    if(old.uid!=now.uid || old.id!=now.id) return;
    // Compare only the parts actually announced by a nested call. An inner
    // heal can see an outer level change before that level has been spoken.
    if(e.epoch==accepted.epoch && accepted.visit==visit.load() &&
       accepted.values.uid==now.uid && accepted.values.id==now.id) {
        if(unsigned(e.before[1])!=accepted.levelSerial) old.level=accepted.values.level;
        if(unsigned(e.before[2])!=accepted.hpSerial) {
            old.hp=accepted.values.hp;old.maximum=accepted.values.maximum;
        }
    }
    StatLine line{visit.load(),old.level==now.level?0:now.level,
        old.hp==now.hp && old.maximum==now.maximum?-1:now.hp,now.maximum};
    if((line.level || line.hp>=0) && speechq::captureDomain(speechq::Ffx2LmDomain,line,e.epoch)) {
        accepted.values.uid=now.uid;accepted.values.id=now.id;accepted.epoch=e.epoch;accepted.visit=line.visit;
        if(line.level) {++accepted.levelSerial;accepted.values.level=now.level;}
        if(line.hp>=0) {++accepted.hpSerial;accepted.values.hp=now.hp;accepted.values.maximum=now.maximum;}
    }
}
void prepare(const speechq::Header& h,const std::wstring& bytes) {
    if(h.generation!=generation()) return;
    std::wstring line;
    unsigned capturedVisit=0;
    if(bytes.size()*sizeof(wchar_t)==sizeof(FloorLine)) {
        FloorLine p;std::memcpy(&p,bytes.data(),sizeof p);
        capturedVisit=p.visit;
        if(p.visit!=visit.load()) return;
        line=p.text.decode();
        if(line.empty()) recordLog("FFX-2 Last Mission floor name unavailable raw=%u",p.raw);
    } else if(bytes.size()*sizeof(wchar_t)==sizeof(PopupLine)) {
        PopupLine p;std::memcpy(&p,bytes.data(),sizeof p);
        if(p.visit!=visit.load()) return;
        if(!p.text.size) {
            recordLog("FFX-2 Last Mission popup capture refused (unreadable or incomplete within %u bytes)",
                static_cast<unsigned>(p.text.bytes.size()));
            return;
        }
        capturedVisit=p.visit;
        line=p.text.decode();
    } else if(bytes.size()*sizeof(wchar_t)==sizeof(StatLine)) {
        StatLine p;std::memcpy(&p,bytes.data(),sizeof p);
        if(p.visit!=visit.load()) return;
        capturedVisit=p.visit;
        line=vitalChangeText(p.level,p.hp,p.maximum);
    }
    if(line.empty()) return;
    auto anchor=h;anchor.ticketSource=&visit;anchor.ticket=capturedVisit;
    speechq::emitOwned(std::move(line),anchor,"ffx2-last-mission");
}
}
unsigned lmFloorVisit() {return visit.load();}
uintptr_t lmDungeon() {
    const auto root=read<uintptr_t>(at(Key::LmDungeon));
    const auto epoch=generation();
    if(floorEpoch!=epoch || lastDungeon!=root) {
        changeVisit();floorEpoch=epoch;lastDungeon=root;lastFloor=0;
    }
    return root;
}
bool installFfx2LastMission() {
    if(nativeProfile!=NativeProfile::Ffx2) return false;
    uint8_t floor[]={0xb8,0,0,0,0,0x99},battle[]={0x55,0x8b,0xec,0x83,0xec,0x58},
        level[]={0x55,0x8b,0xec,0x83,0xec,0x24};
    const uint32_t relocated=static_cast<uint32_t>(at(Key::LmDungeon));
    std::memcpy(floor+1,&relocated,4);
    struct Site {Key key;const uint8_t* sig;Handler before,after;};
    const Site sites[]={{Key::LmFloorWrite,floor,floorWrite,nullptr},{Key::LmBattle,battle,beforeStats,afterStats},
        {Key::LmLevel,level,beforeStats,afterStats}};
    for(const auto& s:sites) {
        uint8_t prefix[6];
        if(!copy(at(s.key),prefix,sizeof prefix) || std::memcmp(prefix,s.sig,sizeof prefix)) return false;
    }
    for(const auto& s:sites)
        if(!hookAddress(at(s.key),ffx2HookId(ffx2Rva(s.key)),s.before,s.after)) return false;
    uint8_t popup[sizeof lm::PopupCode];
    if(!copy(at(Key::LmPopup),popup,sizeof popup) || std::memcmp(popup,lm::PopupCode,sizeof popup) ||
       !hookAddress(at(Key::LmPopup),ffx2HookId(ffx2Rva(Key::LmPopup)),beforePopup,afterPopup))
        recordLog("FFX-2 Last Mission popup listener unavailable");
    speechq::registerDomain(speechq::Ffx2LmDomain,prepare,nullptr);
    installLmBrowserWorker();
    installed=true;return true;
}
bool lmBrowserAvailable() {
    return installed && nativeGameThread() && ffx2LastMission() && lmDungeon()!=0;
}
}
#endif
