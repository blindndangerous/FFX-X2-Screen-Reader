#include "ffx2_gagazet.hpp"

#if FFX2_EXPERIMENTAL_FIELD_TEXT
#include "events.hpp"
#include "profile.hpp"
#include "speech_domains.hpp"
#include <atomic>
#include <cstring>

namespace ffx::x2gagazet {
namespace {
constexpr auto target=ffx2NativeAddress;
constexpr unsigned TimerSlot=3,PageOffset=0xf4;
enum class Scene { None, Ruins, Interior, Summit };
enum class Kind { None, Start, Time, Complete };
struct Notice {
    Kind kind=Kind::None;
    unsigned seconds=0,serial=0;
    bool fraction=false,requested=false;
};
struct State {
    Scene scene=Scene::None;
    Kind kind=Kind::None;
    unsigned epoch=0,seconds=0;
    bool fraction=false;
};
State last; // Native input owner only.
bool installed=false;
std::atomic<unsigned> serial{};

// The first local of each of these three scripts is an actor. Verify the
// worker back-reference as well as the script extents before using the HUD.
Scene scene() {
    const auto controller=target(Ffx2Only::FieldController);
    const auto worker=read<uintptr_t>(controller+0x1c);
    if(!worker || worker>UINTPTR_MAX-0x30 || read<uint16_t>(worker+0x2e,0xffff)!=0) return Scene::None;
    const auto chunk=read<uintptr_t>(worker+4),header=read<uintptr_t>(worker);
    constexpr unsigned Limit=0x800000;
    if(!chunk || chunk>UINTPTR_MAX-Limit || header<chunk || header-chunk>Limit-0x34 ||
       read<unsigned>(chunk+0x38,~0u)!=header-chunk || read<uint16_t>(header)!=1) return Scene::None;
    const auto count=read<uint16_t>(chunk+0x34);
    const auto length=read<unsigned>(chunk),offset=read<unsigned>(chunk+0xc);
    char name[9]{};
    if(!offset || offset>Limit-sizeof name || !copy(chunk+offset,name,sizeof name)) return Scene::None;
    if(count==107 && length==96297 && !std::memcmp(name,"mtgz1200",9)) return Scene::Ruins;
    if(count==50 && length==11916 && !std::memcmp(name,"mtgz1400",9)) return Scene::Interior;
    if(count==18 && length==9507 && !std::memcmp(name,"mtgz1500",9)) return Scene::Summit;
    return Scene::None;
}
bool clockText(uintptr_t source) {
    constexpr uint8_t marker[]={3,9,0x30,3,0x0a,0x88,0x12,0xe2,0};
    uint8_t bytes[sizeof marker];
    return source && source<=UINTPTR_MAX-sizeof bytes && copy(source,bytes,sizeof bytes) &&
        !std::memcmp(bytes,marker,sizeof marker);
}
bool field() {
    return installed && nativeProfile==NativeProfile::Ffx2 && nativeGameThread() && nativeReaderResourcesReady() &&
        ffx2MainStory() && read<uint8_t>(target(Ffx2Only::BattlePhase),0xff)==0;
}
bool timer(State& s) {
    // CALL 0262 initializes this clock. CALL 0264(4) sets countdown mode 6.
    struct Clock {int32_t seconds,frames,mode;} value;
    if(!copy(target(Ffx2Only::FieldSave)+0x12c,&value,sizeof value) || value.mode!=6 ||
       value.seconds<0 || value.seconds>360 || value.frames<0 || value.frames>=90) return false;
    const auto window=read<uintptr_t>(target(Ffx2Only::FieldTextWindows)+TimerSlot*4);
    if(!window || window>UINTPTR_MAX-PageOffset-4 || read<uint8_t>(window)!=1 ||
       read<uint8_t>(window+1)!=TimerSlot || !clockText(read<uintptr_t>(window+PageOffset))) return false;
    s.scene=scene();
    if(s.scene!=Scene::Ruins && s.scene!=Scene::Interior) return false;
    s.kind=Kind::Time;s.seconds=static_cast<unsigned>(value.seconds);s.fraction=value.frames>0;
    return true;
}
bool banner(State& s) {
    // Effect 718 shares an atlas across several results. Bit 8 starts
    // dismissal. Neither the loaded effect nor an ATEL request alone suffices.
    const auto effect=target(Ffx2Only::FieldEffect);
    if(read<int>(effect)!=718 || read<int>(effect+4,-1)==-1) return false;
    const auto flags=read<unsigned>(target(Ffx2Only::FieldEffectFlags),~0u)&0x1ff;
    s.scene=scene();
    if(s.scene==Scene::Ruins && flags==0x40) s.kind=Kind::Start;
    if(s.scene==Scene::Summit && flags==0x20) s.kind=Kind::Complete;
    return s.kind!=Kind::None;
}
bool crossed(const State& s) {
    if(!s.seconds && !s.fraction) return last.seconds || last.fraction;
    constexpr unsigned marks[]={300,240,180,120,60,30,10,5};
    for(auto mark:marks) if(last.seconds>mark && s.seconds<=mark) return true;
    return false;
}
bool submit(const State& s,bool requested) {
    Notice n{s.kind,s.seconds,serial.load(),s.fraction,requested};
    return speechq::captureDomain(speechq::Ffx2MissionDomain,n,s.epoch);
}
bool available() {
    State s;
    return field() && timer(s);
}
void query(bool) {
    State s;s.epoch=generation();
    if(field() && timer(s)) submit(s,true);
}
std::wstring remaining(const Notice& n) {
    if(!n.seconds) return n.fraction?L"Less than a second remaining.":L"Time's up.";
    const auto minutes=n.seconds/60,seconds=n.seconds%60;
    std::wstring text;
    if(minutes) text=std::to_wstring(minutes)+(minutes==1?L" minute ":L" minutes ");
    if(seconds) text+=std::to_wstring(seconds)+(seconds==1?L" second ":L" seconds ");
    return text+L"remaining.";
}
}
bool timerPage(unsigned slot,uintptr_t source) {
    if(slot!=TimerSlot || !field() || !clockText(source)) return false;
    const auto id=scene();
    return id==Scene::Ruins || id==Scene::Interior;
}
void observe(bool active) {
    State now;now.epoch=generation();
    if(active && field() && !banner(now)) timer(now);
    const bool changed=now.epoch!=last.epoch || now.kind!=last.kind || now.scene!=last.scene;
    if(changed) ++serial;
    if(now.kind!=Kind::None && (changed || (now.kind==Kind::Time && crossed(now))) && !submit(now,false)) return;
    last=now;
}
void prepare(const speechq::Header& header,const std::wstring& owned) {
    Notice n;
    if(!speechq::ownedSnapshot(header,owned,n) || n.serial!=serial.load()) return;
    std::wstring text;
    switch(n.kind) {
    case Kind::Start:text=L"Mission time.";break;
    case Kind::Complete:text=L"Mission complete.";break;
    case Kind::Time:text=L"Mission timer. "+remaining(n);break;
    default:return;
    }
    speechq::emitOwned(std::move(text),header,"ffx2-gagazet",false,n.requested);
}
void install() {
    // Scoped chord leaves the normal battle turn binding in place.
    speechq::registerDomain(speechq::Ffx2MissionDomain,prepare,nullptr);
    hotkeyChordWhen('T',false,query,available);
    installed=true;
}
}
#endif
