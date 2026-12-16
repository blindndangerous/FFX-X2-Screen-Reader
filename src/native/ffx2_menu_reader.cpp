// FFX-2 top-level menu reader. Hooks the menu update (0x373170) and speaks
// the focused item when the cursor moves: the mod's English item name, then
// the help line the game shows. Addresses and evidence: profile.hpp
// (ffx2OnlyAddresses) and Docs/ffx2-addresses.md (FFX-2-only addresses).
#include "x2_boot.hpp"
#include "ffx2_text.hpp"
#include "ffx2_top_menu.hpp"
#include "field_menu_focus.hpp"
#include "ffx2_menu_snapshot.hpp"
#include "ffx2_menu_speech.hpp"
#include "speech_domains.hpp"
#include "events.hpp"
#include "log_capture.hpp"
#include "profile.hpp"
#include "runtime.hpp"
#include "ffx2_table_text.hpp"
#if FFX2_EXPERIMENTAL_LISTS
#include "ffx2_status.hpp"
#endif
#include <cstring>

namespace ffx {
namespace {
using ffx2menu::TopMenuState;
#if FFX2_EXPERIMENTAL_LISTS
FieldMenuFocus partyFocus;
#endif

uintptr_t ffx2Address(Ffx2Only name) { return address(0)+ffx2Rva(name); }

// EscMenuHelpTextRefresh queues 0xa5270 with the selected help record.
// Both native home tables start with the same five (help, page, row) triples.
// No key prediction or borrowed movie/record pointer crosses the callback.
namespace overlay {
constexpr unsigned Rows=5,Opened=Rows,Closed=Rows+1,Unknown=~0u;
struct Focus {unsigned row,ticket;};
std::atomic<unsigned> revision{0};
bool ready=false,visible=false;
unsigned epoch=0,last=Unknown;

void observe(Event& e) {
    if(!ready || !nativeGameThread() || e.epoch!=generation() || !ffx2MainStory()) return;
    const auto movie=read<uintptr_t>(ffx2Address(Ffx2Only::EscMovie));
    const bool setter=e.rva==ffx2HookId(ffx2Rva(Ffx2Only::EscVisibility));
    if(!movie || movie>UINTPTR_MAX-0x70 || (setter && e.ecx!=movie)) return;
    const auto shown=read<uint8_t>(movie+0x70,0xff);
    if(shown>1) return;
    if(epoch!=e.epoch) {epoch=e.epoch;visible=false;last=Unknown;++revision;}
    unsigned row=Unknown;
    if(setter) {
        if(visible==(shown!=0)) return;
        visible=shown!=0;row=visible?Opened:Closed;
    } else {
        if(!shown) return;
        visible=true;
        for(auto key:{Ffx2Only::EscHome,Ffx2Only::EscAlternateHome}) {
            const auto offset=e.args[0]-ffx2Address(key);
            if(offset>=Rows*8 || offset%8) continue;
            const auto index=static_cast<unsigned>(offset/8);
            if(read<unsigned>(e.args[0])==0x4fc+2*index &&
               read<unsigned>(e.args[0]+4)==(1u|(index<<16))) row=index;
        }
    }
    if(last==row && !e.arrival) return;
    const Focus focus{row,++revision};
    last=Unknown;
    if(row!=Unknown && speechq::captureDomain(speechq::Ffx2MenuDomain,focus,e.epoch)) last=row;
}
void prepare(const speechq::Header& h,const std::wstring& owned) {
    Focus focus;
    if(!speechq::ownedSnapshot(h,owned,focus) || focus.ticket!=revision.load() || focus.row>Closed) return;
    constexpr const wchar_t* labels[]={L"Resume",L"System settings",L"Special features",L"Change parameters",
                                       L"Quit",L"System menu opened",L"System menu closed"};
    auto current=h;current.ticketSource=&revision;current.ticket=focus.ticket;
    ffx2menu::emitFocus({labels[focus.row],{}},false,current,"ffx2-system-menu");
}
bool install() {
    const auto help=ffx2Rva(Ffx2Only::EscHelp),show=ffx2Rva(Ffx2Only::EscVisibility);
    const uint8_t a[]={0x55,0x8b,0xec,0x8b,0x4d,0x08,0x56};
    const uint8_t b[]={0x55,0x8b,0xec,0x8a,0x45,0x08,0x88,0x41,0x70};
    uint8_t bytes[sizeof b];
    return copy(address(0)+help,bytes,sizeof a) && !std::memcmp(bytes,a,sizeof a) &&
        copy(address(0)+show,bytes,sizeof b) && !std::memcmp(bytes,b,sizeof b) &&
        hookAddress(address(0)+help,ffx2HookId(help),nullptr,observe) &&
        hookAddress(address(0)+show,ffx2HookId(show),nullptr,observe);
}
}

bool readState(TopMenuState& state) {
    state.cursor=read<std::uint32_t>(ffx2Address(Ffx2Only::TopMenuCursor),0xffffffffu);
    state.count=read<std::uint32_t>(ffx2Address(Ffx2Only::TopMenuCount),0);
    if(!state.count || state.count>ffx2menu::TopMenuCapacity) return false;
    std::uint32_t entries[ffx2menu::TopMenuCapacity*2]{};
    if(!copy(ffx2Address(Ffx2Only::TopMenuItems),entries,sizeof entries)) return false;
    for(unsigned i=0;i<ffx2menu::TopMenuCapacity;++i) state.ids[i]=entries[i*2];
    return true;
}

void captureText(ffx2menu::MenuSnapshot& snapshot) {
    snapshot.charsetBytes=captureFfx2Charset(snapshot.charset);
    const auto text=read<uintptr_t>(ffx2Address(Ffx2Only::HelpText),0);
    snapshot.helpBytes=captureFfx2Encoded(text,snapshot.help.data(),static_cast<unsigned>(snapshot.help.size()));
}

void prepareMenu(const speechq::Header& header,const std::wstring& owned) {
    if(owned.size()*sizeof(wchar_t)==sizeof(overlay::Focus)) {overlay::prepare(header,owned);return;}
    ffx2menu::MenuSnapshot snapshot;
    if(!speechq::ownedSnapshot(header,owned,snapshot)) return;
    if(snapshot.closed) {
        ffx2menu::emitFocus({L"Main menu closed",{}},false,header,"ffx2-top-menu");
        return;
    }
    if(snapshot.charsetBytes>snapshot.charset.size() || snapshot.helpBytes>snapshot.help.size() ||
       snapshot.characterBytes>snapshot.character.size()) return;
    ffx2text::Charset charset;
    const bool ready=parseFfx2Charset(snapshot.charset,snapshot.charsetBytes,charset);
#if FFX2_EXPERIMENTAL_LISTS
    if(snapshot.characterBytes) {
        if(!ready) return;
        if(snapshot.characterTicket!=partyFocus.revision.load()) return;
        auto current=header;
        current.ticketSource=&partyFocus.revision;current.ticket=snapshot.characterTicket;
        const ffx2text::MenuSpeech speech{
            ffx2text::menuLine(ffx2text::decode(snapshot.character.data(),snapshot.characterBytes,charset)),
            ffx2menu::vitalsDetail(snapshot.vitals,charset)};
        ffx2menu::emitFocus(speech,snapshot.automatic,current,"ffx2-main-character");
        return;
    }
#endif
    std::string help;
    if(ready)
        help=ffx2text::decode(snapshot.help.data(),snapshot.helpBytes,charset);
    const auto speech=ffx2menu::topMenuSpeech(snapshot.id,help);
    recordLog("FFX-2 top menu id=%u charset glyphs=%u",snapshot.id,static_cast<unsigned>(charset.glyphs.size()));
    ffx2menu::emitFocus(speech,snapshot.automatic,header,"ffx2-top-menu");
}

int menuPhase(uintptr_t object) {
    return object>=0x10000 && object<=UINTPTR_MAX-0x20 ? read<int>(object+0x1c,-1) : -1;
}

#if FFX2_EXPERIMENTAL_LISTS
// 0x37324a enters White Magic's party selection. 0x374db3 draws the
// cursor and 0x373c81 obtains the displayed id from 0x362cd0, including
// hidden/empty sentinels. The Abilities chooser uses a different roster.
int partyCharacter() {
    const auto base=address(0);
    const auto slot=read<unsigned>(base+0x12bef10,~0u);
    if(slot>=3 || read<uint8_t>(base+0x12beef0)!=1) return -1;
    const auto id=read<uint8_t>(base+0x12bdb54+slot,0xff);
    return id<=0x16 ? id : -1;
}
#endif

void topMenuBefore(Event& e) {
    e.before[0]=menuPhase(e.args[0]);
    if(e.before[0]==5) {
        e.before[1]=read<int>(ffx2Address(Ffx2Only::TopMenuCursor),-1);
        e.before[2]=read<int>(ffx2Address(Ffx2Only::TopMenuCount),0);
    }
#if FFX2_EXPERIMENTAL_LISTS
    if(e.before[0]!=7) partyFocus.leave(e.args[0]);
#endif
}
void topMenuAfter(Event& e) {
    static FieldMenuVisit visit;
    const auto phase=menuPhase(e.args[0]);
    const auto prior=visit.current(e.args[0],e.epoch,e.arrival)?e.before[0]:-1;
    visit={};
#if FFX2_EXPERIMENTAL_LISTS
    if(phase!=7) partyFocus.leave(e.args[0]);
#endif
    // The top-level Cancel branch at 0x3732c5 commits phase 0x16 at
    // 0x373302. A submenu or character selection takes a different branch.
    if(e.before[0]==5 && phase==0x16 && ffx2MainStory()) {
        ffx2menu::MenuSnapshot closed{};closed.closed=true;
        speechq::captureDomain(speechq::Ffx2MenuDomain,closed,e.epoch);
        return;
    }
    // 0x379050 maps ids to names differently when this flag is not zero; the
    // name table covers only the zero (main story) mapping.
    TopMenuState after;
    unsigned id=0;
    if((phase!=5 && phase!=7) || !ffx2MainStory() || !readState(after) || !ffx2menu::focusedId(after,id)) {
#if FFX2_EXPERIMENTAL_LISTS
        partyFocus.leave(e.args[0]);
#endif
        return;
    }
    ffx2menu::MenuSnapshot snapshot{};snapshot.id=id;
    if(phase==5) {
        TopMenuState before;
        before.cursor=static_cast<unsigned>(e.before[1]);before.count=static_cast<unsigned>(e.before[2]);
        if(fieldFocusChanged(5,prior,phase,ffx2menu::cursorMoved(before,after))) captureText(snapshot);
        else {visit={e.args[0],e.epoch};return;}
    }
#if FFX2_EXPERIMENTAL_LISTS
    else {
        const int character=id==1?partyCharacter():-1;
        if(character<0) {partyFocus.leave(e.args[0]);return;}
        if(!partyFocus.changed(e.args[0],e.epoch,e.arrival,id,static_cast<unsigned>(character))) return;
        snapshot.characterTicket=partyFocus.revision.load();
        snapshot.characterBytes=captureFfx2CharacterName(static_cast<unsigned>(character),
            snapshot.character.data(),static_cast<unsigned>(snapshot.character.size()));
        if(!snapshot.characterBytes) return;
        snapshot.charsetBytes=captureFfx2Charset(snapshot.charset);
        if(!snapshot.charsetBytes) return;
        ffx2menu::captureVitals(static_cast<unsigned>(character),snapshot.vitals);
        if(ffx2menu::captureFocus(speechq::Ffx2MenuDomain,snapshot,e.epoch)) partyFocus.visit={e.args[0],e.epoch};
        return;
    }
#else
    else return;
#endif
    if(ffx2menu::captureFocus(speechq::Ffx2MenuDomain,snapshot,e.epoch)) visit={e.args[0],e.epoch};
}

// 0x373170 starts push ebp; mov ebp,esp; push ecx; push ebx; call rel32.
bool prologueMatches(uintptr_t target) {
    const std::uint8_t expected[]={0x55,0x8b,0xec,0x51,0x53,0xe8};
    std::uint8_t actual[sizeof expected]{};
    return copy(target,actual,sizeof actual) && !std::memcmp(actual,expected,sizeof expected);
}
}

bool installFfx2TopMenu() {
    if(nativeProfile!=NativeProfile::Ffx2) return false;
    const auto rva=ffx2Rva(Ffx2Only::TopMenuUpdate);
    const auto target=address(0)+rva;
    if(!prologueMatches(target)) { recordLog("FFX-2 top menu hook refused: prologue mismatch at rva=%x",rva); return false; }
    speechq::registerDomain(speechq::Ffx2MenuDomain,prepareMenu,nullptr);
    overlay::ready=overlay::install();
    if(!overlay::ready) recordLog("FFX-2 system menu reader unavailable");
    return hookAddress(target,ffx2HookId(rva),topMenuBefore,topMenuAfter);
}
}
