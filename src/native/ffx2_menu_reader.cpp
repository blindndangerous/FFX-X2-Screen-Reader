// FFX-2 top-level menu reader. Hooks the menu update (0x373170) and speaks
// the focused item when the cursor moves: the mod's English item name, then
// the help line the game shows. Addresses and evidence: profile.hpp
// (ffx2OnlyAddresses) and Docs/ffx2-addresses.md (FFX-2-only addresses).
#include "x2_boot.hpp"
#include "ffx2_text.hpp"
#include "ffx2_top_menu.hpp"
#include "field_menu_focus.hpp"
#include "ffx2_menu_snapshot.hpp"
#include "speech_domains.hpp"
#include "events.hpp"
#include "log_capture.hpp"
#include "profile.hpp"
#include "runtime.hpp"
#include "ffx2_table_text.hpp"
#include <cstring>

namespace ffx {
namespace {
using ffx2menu::TopMenuState;

uintptr_t ffx2Address(Ffx2Only name) { return address(0)+ffx2Rva(name); }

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
    ffx2menu::MenuSnapshot snapshot;
    if(!speechq::ownedSnapshot(header,owned,snapshot)) return;
    if(snapshot.charsetBytes>snapshot.charset.size() || snapshot.helpBytes>snapshot.help.size() ||
       snapshot.characterBytes>snapshot.character.size()) return;
    ffx2text::Charset charset;
    const bool ready=parseFfx2Charset(snapshot.charset,snapshot.charsetBytes,charset);
    if(snapshot.characterBytes) {
        if(!ready) return;
        const auto name=ffx2text::menuLine(ffx2text::decode(snapshot.character.data(),snapshot.characterBytes,charset));
        if(header.generation==generation() && !name.empty())
            speechq::emitOwned(name,header,"ffx2-main-character",false,true);
        return;
    }
    std::string help;
    if(ready)
        help=ffx2text::decode(snapshot.help.data(),snapshot.helpBytes,charset);
    const auto speech=ffx2menu::topMenuSpeech(snapshot.id,help);
    recordLog("FFX-2 top menu id=%u charset glyphs=%u",snapshot.id,static_cast<unsigned>(charset.glyphs.size()));
    if(header.generation==generation() && !speech.empty())
        speechq::emitOwned(speech,header,"ffx2-top-menu",false,true);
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
    if(e.before[0]==7) e.before[1]=partyCharacter();
#endif
}
void topMenuAfter(Event& e) {
    static FieldMenuVisit visit;
    const auto phase=menuPhase(e.args[0]);
    const auto prior=visit.current(e.args[0],e.epoch,e.arrival)?e.before[0]:-1;
    visit={};
    // 0x379050 maps ids to names differently when this flag is not zero; the
    // name table covers only the zero (main story) mapping.
    if((phase!=5 && phase!=7) || !ffx2MainStory()) return;
    TopMenuState after;
    unsigned id=0;
    if(!readState(after) || !ffx2menu::focusedId(after,id)) return;
    ffx2menu::MenuSnapshot snapshot{};snapshot.id=id;
    if(phase==5) {
        TopMenuState before;
        before.cursor=static_cast<unsigned>(e.before[1]);before.count=static_cast<unsigned>(e.before[2]);
        if(fieldFocusChanged(5,prior,phase,ffx2menu::cursorMoved(before,after))) captureText(snapshot);
        else {visit={e.args[0],e.epoch};return;}
    }
#if FFX2_EXPERIMENTAL_LISTS
    else if(id==1) {
        const int character=partyCharacter();
        if(character<0) return;
        if(!fieldFocusChanged(7,prior,phase,e.before[1]!=character)) {visit={e.args[0],e.epoch};return;}
        snapshot.characterBytes=captureFfx2CharacterName(static_cast<unsigned>(character),
            snapshot.character.data(),static_cast<unsigned>(snapshot.character.size()));
        if(!snapshot.characterBytes) return;
        snapshot.charsetBytes=captureFfx2Charset(snapshot.charset);
        if(!snapshot.charsetBytes) return;
    }
#endif
    else return;
    if(speechq::captureDomain(speechq::Ffx2MenuDomain,snapshot,e.epoch)) visit={e.args[0],e.epoch};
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
    return hookAddress(target,ffx2HookId(rva),topMenuBefore,topMenuAfter);
}
}
