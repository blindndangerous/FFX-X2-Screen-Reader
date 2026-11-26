// FFX-2 battle command menu and target reader (EXPERIMENTAL, static evidence
// only). Four hooks:
// - 0x350fe0 opens the top command menu for the actor whose turn it is. The
//   next command line starts with that actor's name: the turn cue.
// - 0x35d100 copies the focused command's help into the info bar. Every
//   command list (top menu, ability and item lists) calls it each input tick,
//   so speech is deduplicated by command id.
// - 0x35cc10 builds the target groups for (actor, command).
// - 0x3604c0 handles target input and rewrites the target mask each tick;
//   after it, a changed mask speaks the targeted names, with HP for allies.
// Built only with FFX2_EXPERIMENTAL_BATTLE=1 until a live test confirms the
// hooks and offsets. See Docs/ffx2-addresses.md (Battle command menu and targets).
#include "ffx2_battle.hpp"
#include "ffx2_config.hpp"
#include "ffx2_lists.hpp"
#include "ffx2_table_text.hpp"
#include "x2_boot.hpp"
#include "speech_domains.hpp"
#include "events.hpp"
#include "log_capture.hpp"
#include "profile.hpp"
#include "runtime.hpp"
#include <cstring>

#ifndef FFX2_EXPERIMENTAL_BATTLE
#define FFX2_EXPERIMENTAL_BATTLE 0
#endif

namespace ffx {
#if FFX2_EXPERIMENTAL_BATTLE
namespace {
using namespace ffx2battle;
constexpr std::uint32_t NoMask=0;
CommandFocus focus;
bool turnPending=false;
std::uint32_t lastMask=NoMask;

uintptr_t ffx2Address(Ffx2Only name) {return address(0)+ffx2Rva(name);}

uintptr_t character(unsigned index) {
    if(index>=CharacterSlots) return 0;
    const auto base=read<uintptr_t>(ffx2Address(Ffx2Only::BattleCharacters),0);
    return base?base+index*CharacterStride:0;
}
unsigned characterName(unsigned index,std::uint8_t* out) {
    const auto chr=character(index);
    return chr?captureFfx2Encoded(chr+NameOffset,out,NameBytes):0;
}
// Battle commands name items (0x2xxx, 0x61de70) and abilities (0x3xxx,
// 0x61dfc0) through the same kernel tables the menu lists use.
uintptr_t commandTable(unsigned id) {
    switch(ffx2menu::kernelTextFor(id)) {
    case ffx2menu::KernelText::Items: return read<uintptr_t>(ffx2Address(Ffx2Only::KernelItemText),0);
    case ffx2menu::KernelText::Abilities: return read<uintptr_t>(ffx2Address(Ffx2Only::KernelAbilityText),0);
    default: return 0;
    }
}

void prepareBattle(const speechq::Header& header,const std::wstring& owned) {
    if(header.generation!=generation() || owned.size()*sizeof(wchar_t)!=sizeof(Snapshot)) return;
    Snapshot s;std::memcpy(&s,owned.data(),sizeof s);
    if(s.actorBytes>s.actor.size() || s.nameBytes>s.name.size() || s.helpBytes>s.help.size() || s.targetCount>MaxTargets) return;
    ffx2text::Charset charset;
    if(!parseFfx2Charset(s.charset,s.charsetBytes,charset)) return;
    std::wstring speech;
    if(s.kind==static_cast<std::uint32_t>(Kind::Command)) {
        speech=commandSpeech(ffx2text::decode(s.actor.data(),s.actorBytes,charset),
            ffx2text::decode(s.name.data(),s.nameBytes,charset),ffx2text::decode(s.help.data(),s.helpBytes,charset));
    } else if(s.kind==static_cast<std::uint32_t>(Kind::Target)) {
        std::vector<TargetText> targets;
        for(unsigned i=0;i<s.targetCount;++i) {
            const auto& t=s.targets[i];
            if(t.nameBytes>t.name.size()) return;
            targets.push_back({ffx2text::decode(t.name.data(),t.nameBytes,charset),t.ally!=0,t.hp,t.maxHp});
        }
        speech=targetSpeech(targets);
    }
    recordLog("FFX-2 battle kind=%u",s.kind);
    if(header.generation==generation() && !speech.empty())
        speechq::emitOwned(speech,header,"ffx2-battle",false,true);
}

bool capture(Snapshot& s,unsigned epoch) {
    s.charsetBytes=captureFfx2Charset(s.charset);
    return s.charsetBytes && speechq::captureDomain(speechq::Ffx2BattleDomain,s,epoch);
}

void openBefore(Event&) {turnPending=true;focus.reset();}

void helpBefore(Event& e) {
    if(!ffx2MainStory()) return;
    const unsigned id=static_cast<unsigned>(e.args[0]&0xffff);
    const bool turn=turnPending,moved=focus.changed(id);
    if(!moved && !turn) return;
    turnPending=false;
    Snapshot s;s.kind=static_cast<std::uint32_t>(Kind::Command);
    if(turn) s.actorBytes=characterName(read<std::uint16_t>(ffx2Address(Ffx2Only::BattleActor),0xffff),s.actor.data());
    if(const auto table=commandTable(id)) {
        s.nameBytes=captureFfx2TableText(table,id,ffx2menu::TextNameField,s.name.data(),static_cast<unsigned>(s.name.size()));
        if(s.nameBytes) s.helpBytes=captureFfx2TableText(table,id,ffx2menu::TextHelpField,s.help.data(),static_cast<unsigned>(s.help.size()));
    } else recordLog("FFX-2 battle command id=%x has no kernel text",id);
    if(s.actorBytes || s.nameBytes) capture(s,e.epoch);
}

// Target selection began: forget the last mask so the first one speaks, and
// let the command line speak again when the menu comes back.
void targetInitBefore(Event&) {lastMask=NoMask;focus.reset();}

void targetAfter(Event& e) {
    if(!ffx2MainStory()) return;
    const auto mask=read<std::uint32_t>(ffx2Address(Ffx2Only::BattleTargetMask),0);
    if(!mask) {lastMask=NoMask;return;}
    if(mask==lastMask) return;
    lastMask=NoMask;
    Snapshot s;s.kind=static_cast<std::uint32_t>(Kind::Target);
    std::array<unsigned,MaxTargets> indices{};
    const auto count=targetIndices(mask,indices);
    for(unsigned i=0;i<count;++i) {
        const auto index=indices[i];
        auto& t=s.targets[s.targetCount];
        const auto chr=character(index);
        if(!chr) continue;
        t.nameBytes=captureFfx2Encoded(chr+NameOffset,t.name.data(),NameBytes);
        if(!t.nameBytes) continue;
        std::uint16_t id=0;
        if(!copy(chr+IdOffset,&id,sizeof id)) continue;
        t.ally=(id>>12)==0;
        if(t.ally && (!copy(chr+HpOffset,&t.hp,sizeof t.hp) || !copy(chr+MaxHpOffset,&t.maxHp,sizeof t.maxHp))) continue;
        ++s.targetCount;
    }
    if(s.targetCount && capture(s,e.epoch)) lastMask=mask;
}

struct BattleHook {Ffx2Only site;const std::uint8_t* prologue;std::size_t size;Handler before,after;};
constexpr std::uint8_t OpenPrologue[]={0x55,0x8b,0xec,0x56,0x8b,0x75,0x08};
constexpr std::uint8_t HelpPrologue[]={0x55,0x8b,0xec,0x51,0x56,0x68,0x00,0x01,0x00,0x00};
constexpr std::uint8_t TargetInitPrologue[]={0x55,0x8b,0xec,0x66,0x8b,0x45,0x08};
// The next instruction compares an absolute address that moves with the image.
constexpr std::uint8_t TargetInputPrologue[]={0x55,0x8b,0xec,0x83,0xec,0x08};
const BattleHook Hooks[]={
    {Ffx2Only::BattleCommandOpen,OpenPrologue,sizeof OpenPrologue,openBefore,nullptr},
    {Ffx2Only::BattleCommandHelp,HelpPrologue,sizeof HelpPrologue,helpBefore,nullptr},
    {Ffx2Only::BattleTargetInit,TargetInitPrologue,sizeof TargetInitPrologue,targetInitBefore,nullptr},
    {Ffx2Only::BattleTargetInput,TargetInputPrologue,sizeof TargetInputPrologue,nullptr,targetAfter},
};
}
#endif

bool installFfx2Battle() {
#if FFX2_EXPERIMENTAL_BATTLE
    if(nativeProfile!=NativeProfile::Ffx2) return false;
    for(const auto& hook:Hooks) {
        std::uint8_t actual[16]{};
        const auto rva=ffx2Rva(hook.site);
        if(!copy(address(0)+rva,actual,hook.size) || std::memcmp(actual,hook.prologue,hook.size)) {
            recordLog("FFX-2 battle hooks refused: prologue mismatch at rva=%x",rva);return false;
        }
    }
    speechq::registerDomain(speechq::Ffx2BattleDomain,prepareBattle,nullptr);
    bool installed=true;
    for(const auto& hook:Hooks) {
        const auto rva=ffx2Rva(hook.site);
        installed=hookAddress(address(0)+rva,ffx2HookId(rva),hook.before,hook.after) && installed;
    }
    return installed;
#else
    return false;
#endif
}
}
