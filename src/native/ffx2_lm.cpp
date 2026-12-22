#include "ffx2_nav.hpp"
#if FFX2_EXPERIMENTAL_NAVIGATION
#include "ffx2_lm.hpp"
#include "ffx2_lm_text.hpp"
#include "ffx2_lm_grid.hpp"
#include "events.hpp"
#include "profile.hpp"
#include "log_capture.hpp"
#include "speech_domains.hpp"
#include "vitals_text.hpp"
#include <algorithm>
#include <cstring>

namespace ffx {
namespace {
using Key=Ffx2Only;
uintptr_t at(Key key) {return address(0)+ffx2Rva(key);}
bool installed=false;
unsigned floorEpoch=0,lastFloor=0;
uintptr_t lastDungeon=0; // Native owner only, used solely for identity.
uintptr_t lastPopup=0; // Native owner only. Never dereference a previous popup.
ULONGLONG lastPopupAt=0; // Native owner only: tick of the latest call that showed lastPopup.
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
// Dismissal keeps the pointer and active byte; the phase byte goes 1 -> 6 (probe 2026-12-22).
constexpr uint8_t PopupDismissed=6;
// The phase returns to 1 before the same popup reopens (recheck 2026-12-22),
// so a call to 0x5de7b0 can miss the dismissal. Calls are menu actions; only
// a repeat within this gap counts as a redraw of the open popup.
constexpr ULONGLONG PopupRedrawGapMs=500;
bool popupDismissed() {return read<uint8_t>(at(Key::LmPopupPhase))==PopupDismissed;}
void beforePopup(Event& e) {
    if(!active(e) || !lmDungeon()) return;
    // A dismissal between calls can rearm the same message address.
    if(lastPopup && (popupDismissed() || read<uintptr_t>(at(Key::LmPopupShown),lastPopup)!=lastPopup)) lastPopup=0;
    e.before[0]=visit.load();
    e.before[1]=read<uintptr_t>(at(Key::LmArgument));
}
void afterPopup(Event& e) {
    if(!active(e) || !lmDungeon() || unsigned(e.before[0])!=visit.load()) return;
    // 0x5dea8a publishes the same encoded pointer that 0x5de87d measures.
    const auto shown=read<uintptr_t>(at(Key::LmPopupShown),lastPopup);
    const auto now=GetTickCount64();
    if(shown==lastPopup && now-lastPopupAt<PopupRedrawGapMs) {lastPopupAt=now;return;}
    if(popupDismissed()) return;
    lastPopup=0;
    if(!shown || shown!=uintptr_t(e.before[1])) return;
    PopupLine line{visit.load(),{}};
    auto& text=line.text;
    text.size=captureFfx2Encoded(shown,text.bytes.data(),static_cast<unsigned>(text.bytes.size()));
    // Zero records a refused copy for preparation. One is an empty string.
    if(text.size && (text.size==1 || !captureFfx2Charset(text.charset))) return;
    if(speechq::captureDomain(speechq::Ffx2LmDomain,line,e.epoch)) {lastPopup=shown;lastPopupAt=now;}
}

struct Vitals {uint32_t uid,id; int level,hp,maximum;};
// While a dress is worn the HUD shows its HP (node +0x28, maximum +0x2c) and
// hits on the player name the dress UID. The head node keeps its own HP; the
// HUD returns to it when the dress is lost at 0 (probe 2026-12-22).
struct DressHp {uint32_t uid=0;int hp=0,maximum=0;};
constexpr unsigned DressLimit=8;
struct StatsView {Vitals player{};unsigned dresses=0;DressHp dress[DressLimit]{};};
static_assert(sizeof(StatsView)<=sizeof(Event::copied));
// Visits rules nodes (+0 next, +4 uid, +8 id) until visit returns false.
template<class Visit> void walkNodes(Visit visit) {
    auto node=read<uintptr_t>(at(Key::LmNodeHead));
    for(unsigned i=0;i<128 && node && node<=UINTPTR_MAX-0x30;++i) {
        uint32_t links[3]{};
        if(!copy(node,links,sizeof links) || !visit(node,links[1],links[2]&0xffff) || node==links[0]) return;
        node=links[0];
    }
}
bool statsView(StatsView& out) {
    bool found=false,valid=true;
    walkNodes([&](uintptr_t node,uint32_t uid,uint32_t id) {
        if(!found && id<=2) { // Same player predicate as 0x6006b0.
            auto& p=out.player;p.uid=uid;p.id=id;
            valid=copy(node+0x10,&p.level,3*sizeof(int)) && p.level>=1 && p.level<=99 &&
                p.maximum>0 && p.hp>=0 && p.hp<=p.maximum;
            found=true;
        } else if(((id>>12)&0xf)==5 && out.dresses<DressLimit) {
            auto& d=out.dress[out.dresses];d.uid=uid;
            if(copy(node+0x28,&d.hp,2*sizeof(int)) && d.maximum>0 && d.hp>=0 && d.hp<=d.maximum) ++out.dresses;
        }
        return valid;
    });
    return found && valid;
}
const DressHp* findDress(const StatsView& view,uint32_t uid) {
    for(unsigned i=0;i<view.dresses && i<DressLimit;++i) if(view.dress[i].uid==uid) return &view.dress[i];
    return nullptr;
}
uint32_t wornDress=0; // Native owner only: the dress whose HP last changed in a stats call.
// The HP pair the HUD shows before and after one stats call.
// Returns true when the worn dress left the list, which hands the HUD to the head.
bool hudVitals(const StatsView& old,const StatsView& now,Vitals& before,Vitals& after) {
    before=old.player;after=now.player;
    for(unsigned i=0;i<now.dresses && i<DressLimit;++i) {
        const auto* was=findDress(old,now.dress[i].uid);
        if(was && (was->hp!=now.dress[i].hp || was->maximum!=now.dress[i].maximum)) {wornDress=was->uid;break;}
    }
    if(!wornDress) return false;
    const auto* was=findDress(old,wornDress);
    const auto* is=findDress(now,wornDress);
    if(was) {before.hp=was->hp;before.maximum=was->maximum;}
    // A dress at 0 HP leaves the list after the stats call; the HUD shows the head.
    if(is && is->hp>0) {after.hp=is->hp;after.maximum=is->maximum;return false;}
    wornDress=0;return true;
}
// HP hits of one 0x5fb010 call, read from its result R ([0x1acc838]) after
// return: target blocks at R+0xf0, stride 0xe8, count R+0xec; hit j is the
// packed value and uid at +8j, hit count byte +0xc0. Empty hits have uid -1.
struct BattleHit {int value;uint8_t miss,player,critical,defeated,named;};
constexpr unsigned HitLimit=6;
struct BattleView {unsigned hits=0;BattleHit hit[HitLimit]{};LmText name;};
bool monsterHp(uint32_t uid,uint16_t& id,int& hp) {
    bool found=false;
    walkNodes([&](uintptr_t node,uint32_t at,uint32_t kind) {
        if(at!=uid) return true;
        found=copy(node+0x14,&hp,sizeof hp);id=static_cast<uint16_t>(kind);
        return false;
    });
    return found;
}
void battleView(const StatsView& view,BattleView& out) {
    const auto result=read<uintptr_t>(at(Key::LmResult));
    if(!result || result>UINTPTR_MAX-0x400) return;
    const auto blocks=std::min(read<uint32_t>(result+0xec),4u);
    uint32_t monster=~0u;
    for(unsigned b=0;b<blocks;++b) {
        const auto block=result+0xf0+b*0xe8;
        const unsigned count=std::min<unsigned>(read<uint8_t>(block+0xc0),0xc0/8);
        for(unsigned j=0;j<count && out.hits<HitLimit;++j) {
            uint32_t pair[2]{};
            if(!copy(block+8*j,pair,sizeof pair)) return;
            const auto hit=lm::unpackHit(pair[0],pair[1]);
            if(pair[1]==~0u || hit.kind) continue;
            auto& h=out.hit[out.hits++];
            h={hit.value,uint8_t(hit.miss!=0),uint8_t(pair[1]==view.player.uid || findDress(view,pair[1])),
               uint8_t(hit.critical),0,0};
            if(h.player) continue;
            uint16_t id=0;int hp=0;
            h.defeated=!monsterHp(pair[1],id,hp) || hp<=0;
            if(monster==~0u && id && out.name.capture(lm::labelId(id))) monster=pair[1];
            h.named=monster==pair[1];
        }
    }
}
std::wstring battleText(const BattleView& b) {
    std::wstring out;
    const auto name=b.name.decode();
    auto add=[&](const std::wstring& part) {if(!out.empty()) out+=L". ";out+=part;};
    for(unsigned i=0;i<b.hits && i<HitLimit;++i) {
        const auto& h=b.hit[i];
        const auto who=h.named && !name.empty()?name+L" ":std::wstring();
        const auto amount=std::to_wstring(std::abs(h.value));
        if(h.miss) {add(h.player?L"Enemy missed":L"Miss");continue;}
        const std::wstring critical=h.critical?L"Critical, ":L"";
        if(h.player) add(critical+(h.value>=0?amount+L" damage taken":L"Recovered "+amount));
        else add(critical+who+(h.value>=0?amount+L" damage":L"recovers "+amount));
        if(h.defeated && !h.player) add((who.empty()?std::wstring(L"Enemy "):who)+L"defeated");
    }
    return out;
}
struct ObservedVitals {Vitals values{};unsigned levelSerial=0,hpSerial=0,epoch=0,visit=0;};
ObservedVitals accepted; // Native owner only. Nested stat writes can share one final value.
void beforeStats(Event& e) {
    StatsView old{};
    if(active(e) && lmDungeon() && statsView(old)) {
        e.before[0]=visit.load();
        e.before[1]=accepted.levelSerial;
        e.before[2]=accepted.hpSerial;
        e.before[3]=0;
        std::memcpy(e.copied.data(),&old,sizeof old);e.copiedCount=sizeof old;
    }
}
enum StatsCall : uintptr_t {Level,Battle,HpWrite};
void beforeBattle(Event& e) {beforeStats(e);e.before[3]=Battle;}
// 0x6018b0(node, hp) writes every HP change, including the ones made after
// 0x5fb010 returns (recheck 2026-12-22). Only player and dress nodes matter.
void beforeHpWrite(Event& e) {
    if(!active(e) || !lmDungeon()) return;
    const auto id=read<uint32_t>(e.args[0]+8,~0u)&0xffff;
    if(id>2 && ((id>>12)&0xf)!=5) return;
    beforeStats(e);e.before[3]=HpWrite;
}
struct StatLine {unsigned visit; int level,hp,maximum; BattleView battle; bool dressLost=false;};
void afterStats(Event& e) {
    StatsView view{},previous{};
    if(!active(e) || e.copiedCount!=sizeof previous || !lmDungeon() ||
        unsigned(e.before[0])!=visit.load() || !statsView(view)) return;
    std::memcpy(&previous,e.copied.data(),sizeof previous);
    Vitals old{},now{};
    const bool dressLost=hudVitals(previous,view,old,now);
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
    // Steps regenerate HP through the writer; only losses speak there.
    if(e.before[3]==HpWrite && !dressLost && now.hp>=old.hp) return;
    StatLine line{visit.load(),old.level==now.level?0:now.level,
        old.hp==now.hp && old.maximum==now.maximum?-1:now.hp,now.maximum,{}};
    if(e.before[3]==Battle) battleView(view,line.battle);
    line.dressLost=dressLost;
    if((line.level || line.hp>=0 || line.battle.hits || line.dressLost) && speechq::captureDomain(speechq::Ffx2LmDomain,line,e.epoch)) {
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
        line=battleText(p.battle);
        if(p.dressLost) line+=line.empty()?L"Dress lost":L". Dress lost";
        const auto vitals=vitalChangeText(p.level,p.hp,p.maximum);
        if(!line.empty() && !vitals.empty()) line+=L". ";
        line+=vitals;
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
        level[]={0x55,0x8b,0xec,0x83,0xec,0x24},hp[]={0x55,0x8b,0xec,0x56,0x8b,0x75};
    const uint32_t relocated=static_cast<uint32_t>(at(Key::LmDungeon));
    std::memcpy(floor+1,&relocated,4);
    struct Site {Key key;const uint8_t* sig;Handler before,after;};
    const Site sites[]={{Key::LmFloorWrite,floor,floorWrite,nullptr},{Key::LmBattle,battle,beforeBattle,afterStats},
        {Key::LmLevel,level,beforeStats,afterStats},{Key::LmHpWrite,hp,beforeHpWrite,afterStats}};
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
