// FFX-2 battle command menu and target reader (EXPERIMENTAL, static evidence
// only). The command and target hooks are listed below.
// - 0x350fe0 opens the top command menu for the actor whose turn it is. The
//   next command line starts with that actor's name: the turn cue.
// - 0x35d100 copies the focused command's help into the info bar. Every
//   command list (top menu, ability and item lists) calls it each input tick,
//   so speech is deduplicated by command id.
// - 0x35cc10 builds the target groups for (actor, command).
// - 0x3604c0 handles target input and rewrites the target mask each tick;
//   after it, a changed mask speaks the targeted names, with HP for allies.
// - 0x1e4ca0 from 0x1f5c18 draws the battle grid title; 0x1f4460 retires a closed grid.
// Built only with FFX2_EXPERIMENTAL_BATTLE=1 until a live test confirms the
// hooks and offsets. See Docs/ffx2-addresses.md (Battle command menu and targets).
#include "ffx2_battle.hpp"
#include "ffx2_menu_speech.hpp"
#include "ffx2_battle_events.hpp"
#include "ffx2_config.hpp"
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

unsigned characterName(unsigned index,std::uint8_t* out) {
    const auto chr=character(index);
    return chr?captureFfx2Encoded(chr+NameOffset,out,NameBytes):0;
}
// The active battle grid owns these samples. Only the preparation worker
// remembers which heading it has delivered. A close retires queued nodes.
struct GridFocus {
    unsigned epoch=0,grid=64,character=3,equipped=0,node=32,dress=0;
    bool locked=false;
};
GridFocus lastGrid;
std::atomic<unsigned> gridVersion{0};
unsigned gridVisit=0,spokenVisit=0,spokenEpoch=0;
void prepareBattle(const speechq::Header& original,const std::wstring& owned) {
    Snapshot s;
    if(!speechq::ownedSnapshot(original,owned,s) || s.episode!=episode.load()) return;
    auto header=original;header.ticketSource=&episode;header.ticket=s.episode;
    if(s.actorBytes>s.actor.size() || s.nameBytes>s.name.size() || s.helpBytes>s.help.size() || s.targetCount>MaxTargets) return;
    if(s.kind==static_cast<unsigned>(Kind::Refused)) {
        const auto cost=s.cost.amount();
#ifdef FFX_DEV_UTILITIES
        static unsigned remaining=16;
        if(remaining) {
            --remaining;
            recordLog("FFX-2 refused command=%x MP=%u cost=%u",s.command,s.cost.mp,cost);
        }
#endif
        speechq::emitOwned(s.cost.mp<cost?L"Not enough MP.":L"Unavailable.",header,"ffx2-battle",false,true);
        return;
    }
    ffx2text::Charset charset;
    if(!parseFfx2Charset(s.charset,s.charsetBytes,charset)) return;
    if(s.unboundCommand!=~0u) recordLog("FFX-2 battle command id=%x has no kernel text",s.unboundCommand);
    if(s.kind==static_cast<std::uint32_t>(Kind::Command)) {
        // Trigger Happy uses 0b 33. If HD has no usable label, name the
        // logical control without guessing a keyboard binding.
        auto& shoulder=s.icons[ffx2text::fieldIconAction(0x33)];
        if(shoulder.back() || !shoulder[std::strspn(shoulder.data()," \t\r\n")])
            strcpy_s(shoulder.data(),shoulder.size(),"the right shoulder button");
        const auto command=commandSpeech(ffx2text::decode(s.actor.data(),s.actorBytes,charset),
            s.command==0xff?"Empty":ffx2text::decode(s.name.data(),s.nameBytes,charset),
            ffx2text::decode(s.help.data(),s.helpBytes,charset,s.icons),s.stock.available(),s.cost.amount());
        ffx2menu::emitFocus(command,s.automatic,header,"ffx2-battle");
        return;
    }
    std::wstring speech;
    if(s.kind==static_cast<std::uint32_t>(Kind::Target)) {
        std::vector<TargetText> targets;
        for(unsigned i=0;i<s.targetCount;++i) {
            const auto& t=s.targets[i];
            if(t.nameBytes>t.name.size()) return;
            targets.push_back({ffx2text::decode(t.name.data(),t.nameBytes,charset),t.ally!=0,t.hp,t.maxHp});
        }
        speech=targetSpeech(targets);
    }
    if(s.kind==static_cast<unsigned>(Kind::Grid)) {
        if(s.gridVersion!=gridVersion.load()) return;
        const auto decode=[&](const auto& bytes,unsigned length) {
            return wideFromUtf8(ffx2text::decode(bytes.data(),length,charset));
        };
        std::vector<std::wstring> parts;
        if(s.gridVisit!=spokenVisit || header.generation!=spokenEpoch) {
            const auto heading=decode(s.name,s.nameBytes),equipped=decode(s.actor,s.actorBytes);
            if(heading.empty() || equipped.empty()) return;
            parts.push_back(heading);
            parts.push_back(L"Current dressphere: "+equipped);
        }
        if(s.node<32) {
            auto label=s.locked?std::wstring(L"Locked"):s.helpBytes?decode(s.help,s.helpBytes):std::wstring(L"Empty");
            if(label.empty()) return;
            parts.push_back(L"Node "+std::to_wstring(s.node+1));
            parts.push_back(label);
        }
        speech=join(parts,L". ");
        if(header.generation==generation() && s.gridVersion==gridVersion.load() && !speech.empty() &&
           speechq::emitOwned(speech,header,"ffx2-battle-grid",false,true)) {
            spokenVisit=s.gridVisit;spokenEpoch=header.generation;
        }
        return;
    }
    if(header.generation==generation() && !speech.empty())
        speechq::emitOwned(speech,header,"ffx2-battle",false,true);
}

bool capture(Snapshot& s,unsigned epoch) {
    s.episode=episode.load();
    s.charsetBytes=captureFfx2Charset(s.charset);
    return s.charsetBytes && ffx2menu::captureFocus(speechq::Ffx2BattleDomain,s,epoch);
}

void openBefore(Event&) {turnPending=true;focus.reset();}

void captureCost(Snapshot& s,uintptr_t table,unsigned index) {
    uintptr_t record=0,strings=0;
    if((s.command>>12)!=3 || !ffx2TableRecord(table,s.command,0x27,record,strings)) return;
    // +0x14 bit 28 selects HP instead. Keep unreadable costs out of speech.
    const auto actor=character(index);
    SkillCost cost;
    if(!actor || (read<unsigned>(record+0x14,~0u)&0x10000000) ||
       !copy(record+0x26,&cost.base,1) || !cost.base || !copy(record+0xe,&cost.category,1) ||
       !copy(actor+0x434,&cost.status,4) || !copy(actor+0x650,&cost.abilities,1) ||
       !copy(actor+0x654,&cost.passives,2)) return;
    if(s.kind==static_cast<unsigned>(Kind::Refused) && !read<uint8_t>(ffx2Address(Ffx2Only::BattleFreeCost),1))
        cost.mp=read<unsigned>(actor+MpOffset,~0u);
    s.cost=cost;
}

void checkAfter(Event& e) {
    // The native validator also runs for automatic selection. Only these
    // confirm branches play the refusal sound (3) when validation fails.
    if(e.result || !ffx2MainStory()) return;
    switch(e.caller-address(0)) {
    case 0x35091a:case 0x3514c6:case 0x351dd7:case 0x351e8d:case 0x351f00:break;
    default:return;
    }
    if(e.args[0]!=read<uint16_t>(ffx2Address(Ffx2Only::BattleActor),0xffff) ||
       e.args[0]>=CharacterSlots || (e.args[1]>>12)!=3) return;
    Snapshot s;s.kind=static_cast<unsigned>(Kind::Refused);s.command=e.args[1];s.episode=episode.load();
    captureCost(s,commandTable(s.command),e.args[0]);
    speechq::captureDomain(speechq::Ffx2BattleDomain,s,e.epoch);
}

void helpBefore(Event& e) {
    if(!ffx2MainStory()) return;
    const unsigned id=static_cast<unsigned>(e.args[0]&0xffff);
    const bool turn=turnPending,moved=focus.changed(id);
    if(!moved && !turn) return;
    turnPending=false;
    Snapshot s;s.kind=static_cast<std::uint32_t>(Kind::Command);s.command=id;
    const auto actor=read<uint16_t>(ffx2Address(Ffx2Only::BattleActor),0xffff);
    if(turn) s.actorBytes=characterName(actor,s.actor.data());
    if(id==0xff) {capture(s,e.epoch);return;}
    if(const auto table=commandTable(id)) {
        captureCost(s,table,actor);
        s.nameBytes=captureFfx2TableText(table,id,ffx2menu::TextNameField,s.name.data(),static_cast<unsigned>(s.name.size()));
        if(s.nameBytes) s.helpBytes=captureFfx2TableText(table,id,ffx2menu::TextHelpField,s.help.data(),static_cast<unsigned>(s.help.size()));
        captureFfx2Icons(s.help.data(),s.helpBytes,s.icons);
        auto& stock=s.stock;
        if(s.nameBytes && (id>>12)==2 &&
           copy(ffx2Address(Ffx2Only::BattleItemIds),stock.ids.data(),sizeof stock.ids) &&
           copy(ffx2Address(Ffx2Only::BattleItemCounts),stock.counts.data(),sizeof stock.counts) &&
           copy(ffx2Address(Ffx2Only::BattleReservedItem),&stock.reserved,sizeof stock.reserved))
            stock.item=static_cast<uint16_t>(id);
    } else s.unboundCommand=id;
    if(s.actorBytes || s.nameBytes || s.unboundCommand!=~0u) capture(s,e.epoch);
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

bool gridInteractive() {
    return read<unsigned>(ffx2Address(Ffx2Only::BattleGridActive))==1 &&
           read<unsigned>(ffx2Address(Ffx2Only::BattleGridPhase))==1 && ffx2MainStory();
}
void gridTickAfter(Event&) {
    if(lastGrid.grid<64 && !gridInteractive()) {lastGrid={};++gridVersion;}
}
unsigned gridDressName(unsigned character,unsigned dress,uint8_t* out,unsigned capacity) {
    if(character>=3 || dress>0x21) return 0;
    const auto remap=ffx2Address(Ffx2Only::DressphereTextRemap)+2*(3*dress+character);
    const unsigned id=read<uint16_t>(remap,0xffff)&0xfff;
    if(id>0x21) return 0;
    return captureFfx2TableText(read<uintptr_t>(ffx2Address(Ffx2Only::KernelDressphereText)),
        id,ffx2menu::TextNameField,out,capacity);
}
void gridTitleBefore(Event& e) {
    // 0x1f5c09 pushes the grid ID only after the title's opening animation.
    if(e.caller!=address(0)+0x1f5c18 || !gridInteractive()) return;
    GridFocus next;
    next.epoch=e.epoch;next.grid=static_cast<unsigned>(e.args[2]);
    next.character=read<unsigned>(ffx2Address(Ffx2Only::BattleGridCharacter),3);
    next.equipped=read<unsigned>(ffx2Address(Ffx2Only::BattleGridDress),~0u);
    if(next.grid>=64 || next.character>=3 || next.equipped<0x5000 || next.equipped>0x5021) return;
    const auto panel=ffx2Address(Ffx2Only::BattleGridPanel);
    if(read<uint16_t>(panel+0xe,0xffff)!=next.grid) return;
    if(read<uint8_t>(ffx2Address(Ffx2Only::BattleGridSpecial),1)==0 &&
       read<uint8_t>(ffx2Address(Ffx2Only::BattleGridOverride),1)==0) {
        const unsigned node=read<uint16_t>(panel+8,32);
        int16_t type=0;
        if(node<32 && ffx2GridNodeType(next.grid,node,type)) {
            next.locked=type!=0; // 0x1f579f routes this node to the refusal sound.
            if(next.locked) next.node=node;
            else {
                const auto nodes=read<uintptr_t>(ffx2Address(Ffx2Only::GridNodes));
                const unsigned offset=32*next.grid+node;
                if(nodes && nodes<=UINTPTR_MAX-offset) {
                    next.dress=read<uint8_t>(nodes+offset,0xff);
                    if(next.dress<=0x21) next.node=node;
                }
            }
        }
    }
    const bool opening=next.epoch!=lastGrid.epoch || next.grid!=lastGrid.grid ||
        next.character!=lastGrid.character || next.equipped!=lastGrid.equipped;
    if(!opening && next.node==lastGrid.node && next.dress==lastGrid.dress && next.locked==lastGrid.locked) return;
    Snapshot s;s.kind=static_cast<unsigned>(Kind::Grid);
    s.nameBytes=captureFfx2TableText(read<uintptr_t>(ffx2Address(Ffx2Only::KernelGridText)),
        next.grid,ffx2menu::TextNameField,s.name.data(),static_cast<unsigned>(s.name.size()));
    s.actorBytes=gridDressName(next.character,next.equipped&0xfff,s.actor.data(),static_cast<unsigned>(s.actor.size()));
    if(!s.nameBytes || !s.actorBytes) return;
    s.node=next.node;s.locked=next.locked;
    if(next.node<32 && next.dress) {
        s.helpBytes=gridDressName(next.character,next.dress,s.help.data(),static_cast<unsigned>(s.help.size()));
        if(!s.helpBytes) return;
    }
    s.gridVisit=gridVisit+opening;s.gridVersion=++gridVersion;
    if(capture(s,e.epoch)) {lastGrid=next;gridVisit=s.gridVisit;}
}

// MinHook can keep the preceding callbacks queued after one target fails.
// No callback may touch a battle owner until the entire batch is attached.
bool battleInstalled=false;
template<Handler reader> constexpr Handler ifInstalled=installedHandler<battleInstalled,reader>;
struct BattleHook {Ffx2Only site;const std::uint8_t* prologue;std::size_t size;Handler before,after;};
constexpr uint8_t CheckPrologue[]={0x55,0x8b,0xec,0x51,0x56,0x8b,0x75,0x0c,0x81,0xfe,0xff,0,0,0};
constexpr std::uint8_t OpenPrologue[]={0x55,0x8b,0xec,0x56,0x8b,0x75,0x08};
constexpr std::uint8_t HelpPrologue[]={0x55,0x8b,0xec,0x51,0x56,0x68,0x00,0x01,0x00,0x00};
constexpr std::uint8_t TargetInitPrologue[]={0x55,0x8b,0xec,0x66,0x8b,0x45,0x08};
// The next instruction compares an absolute address that moves with the image.
constexpr std::uint8_t TargetInputPrologue[]={0x55,0x8b,0xec,0x83,0xec,0x08};
constexpr std::uint8_t GridTitlePrologue[]={0x55,0x8b,0xec,0x83,0xec,0x08,0x56,0x57};
constexpr std::uint8_t GridTickOpcode[]={0x83,0x3d};
constexpr uint8_t HudFrame[]={0x55,0x8b,0xec,0x83,0xec,8,0x83,0x3d};
constexpr uint8_t HudRow[]={0x55,0x8b,0xec,0x83,0xec,0x14,0x53,0x56,0x8b,0x75,8};
constexpr uint8_t HudGauge[]={0x55,0x8b,0xec,0xff,0x75,0x1c,0xd9,0x45,0x18,0x83,0xec,8};
const BattleHook Hooks[]={
    {Ffx2Only::BattleHudFrame,HudFrame,sizeof HudFrame,ifInstalled<hudBefore>,ifInstalled<hudAfter>},
    {Ffx2Only::BattleHudRow,HudRow,sizeof HudRow,ifInstalled<hudRow>,nullptr},
    {Ffx2Only::BattleHudGauge,HudGauge,sizeof HudGauge,ifInstalled<hudGauge>,nullptr},
    {Ffx2Only::BattleGridTitle,GridTitlePrologue,sizeof GridTitlePrologue,ifInstalled<gridTitleBefore>,nullptr},
    {Ffx2Only::BattleGridTick,GridTickOpcode,sizeof GridTickOpcode,nullptr,ifInstalled<gridTickAfter>},
    {Ffx2Only::BattleCommandCheck,CheckPrologue,sizeof CheckPrologue,nullptr,ifInstalled<checkAfter>},
    {Ffx2Only::BattleCommandOpen,OpenPrologue,sizeof OpenPrologue,ifInstalled<openBefore>,nullptr},
    {Ffx2Only::BattleCommandHelp,HelpPrologue,sizeof HelpPrologue,ifInstalled<helpBefore>,nullptr},
    {Ffx2Only::BattleTargetInit,TargetInitPrologue,sizeof TargetInitPrologue,ifInstalled<targetInitBefore>,nullptr},
    {Ffx2Only::BattleTargetInput,TargetInputPrologue,sizeof TargetInputPrologue,nullptr,ifInstalled<targetAfter>},
};
constexpr uint8_t MessageLoad[]={0x8a,0x15};
constexpr uint8_t MessageTest[]={0x84,0xd2,0x74,0x1f};
constexpr uint8_t PopupFrame[]={0x55,0x8b,0xec,0x83,0xec,0x2c,0xa1};
constexpr uint8_t DeathFrame[]={0x55,0x8b,0xec,0x83,0xec,0x10,0x53,0x56,0x57,0xff,0x75,0x08,0x33,0xdb};
constexpr uint8_t StartFrame[]={0x55,0x8b,0xec,0x83,0xec,0x08,0x53,0x8b,0x5d,0x08,0x56,0x57,0x85,0xdb,0x75,0x0e};
constexpr uint8_t ResultsFrame[]={0x55,0x8b,0xec,0x83,0xec,0x14,0xc6,0x05};
constexpr uint8_t ResultsCalls[]={0x53,0x56,0x57,0xe8,0xa8,0xae,0,0,0xe8,0xc3,0xae,0,0};
constexpr uint8_t EnqueueFrame[]={0x55,0x8b,0xec,0xe8,0x38,0xae,0xea,0xff,0x83,0xf8,1,0x75,0x27};
constexpr uint8_t ActionFrame[]={0x55,0x8b,0xec,0x83,0xec,0x68,0xa1};
constexpr uint8_t StatusFrame[]={0x55,0x8b,0xec,0x83,0xec,0x20,0x53,0x8b,0x5d,8,0x56,0x57};
constexpr uint8_t DressFrame[]={0x55,0x8b,0xec,0x0f,0xb6,0x45,8,0x50,0xe8,0x43,0xf5,0xfe,0xff};
constexpr uint8_t ApFrame[]={0x55,0x8b,0xec,0x51,0x53,0x56,0x57,0x8b,0x7d,8,0x81,0xe7,0xff,0,0,0};
const BattleHook EventHooks[]={
    {Ffx2Only::BattleEnqueue,EnqueueFrame,sizeof EnqueueFrame,ifInstalled<readyBefore>,ifInstalled<readyAfter>},
    {Ffx2Only::BattleApplyResult,ActionFrame,sizeof ActionFrame,ifInstalled<actionBefore>,ifInstalled<actionAfter>},
    {Ffx2Only::BattleRefreshStatus,StatusFrame,sizeof StatusFrame,ifInstalled<statusBefore>,ifInstalled<statusAfter>},
    {Ffx2Only::BattleCommitDress,DressFrame,sizeof DressFrame,ifInstalled<dressBefore>,ifInstalled<dressAfter>},
    {Ffx2Only::BattleGrantAp,ApFrame,sizeof ApFrame,ifInstalled<apBefore>,ifInstalled<apAfter>},
    {Ffx2Only::BattleMessageTick,MessageLoad,sizeof MessageLoad,ifInstalled<messageTick>,nullptr},
    {Ffx2Only::BattlePopup,PopupFrame,sizeof PopupFrame,ifInstalled<popup>,nullptr},
    {Ffx2Only::BattleDeath,DeathFrame,sizeof DeathFrame,ifInstalled<deathBefore>,ifInstalled<deathAfter>},
    {Ffx2Only::BattleStart,StartFrame,sizeof StartFrame,nullptr,ifInstalled<battleStart>},
    {Ffx2Only::BattleResultsOpen,ResultsFrame,sizeof ResultsFrame,nullptr,ifInstalled<resultsOpen>},
    {Ffx2Only::BattleResultsUpdate,ResultsCalls,sizeof ResultsCalls,nullptr,ifInstalled<resultsUpdate>},
};
bool matches(const BattleHook& hook) {
    std::uint8_t actual[16]{};
    const auto site=ffx2Address(hook.site);
    if(hook.size<=sizeof actual && copy(site,actual,hook.size) && !std::memcmp(actual,hook.prologue,hook.size) &&
       (hook.site!=Ffx2Only::BattleResultsOpen || read<uint8_t>(site+12,1)==0)) return true;
    recordLog("FFX-2 battle hooks refused: prologue mismatch at rva=%x",ffx2Rva(hook.site));
    return false;
}
bool attach(const BattleHook& hook) {
    const auto rva=ffx2Rva(hook.site);
    return hookAddress(address(0)+rva,ffx2HookId(rva),hook.before,hook.after);
}
}
void ffx2battle::resetMenuFocus() {
    focus.reset();turnPending=false;lastMask=NoMask;lastGrid={};++gridVersion;
}
#endif

bool installFfx2Battle() {
#if FFX2_EXPERIMENTAL_BATTLE
    if(nativeProfile!=NativeProfile::Ffx2) return false;
    for(const auto& hook:Hooks) if(!matches(hook)) return false;
    for(const auto& hook:EventHooks) if(!matches(hook)) return false;
    const auto tick=ffx2Address(Ffx2Only::BattleGridTick);
    if(read<uintptr_t>(tick+2)!=ffx2Address(Ffx2Only::BattleGridActive) || read<uint8_t>(tick+6,1)!=0) return false;
    const auto load=ffx2Address(Ffx2Only::BattleMessageTick);
    uint8_t test[sizeof MessageTest]{};
    if(read<uintptr_t>(load+2)!=ffx2Address(Ffx2Only::BattleMessageQueue) ||
       !copy(load+6,test,sizeof test) || std::memcmp(test,MessageTest,sizeof test)) return false;
    for(const auto& hook:Hooks) if(!attach(hook)) return false;
    for(const auto& hook:EventHooks) if(!attach(hook)) return false;
    speechq::registerDomain(speechq::Ffx2BattleDomain,prepareBattle,nullptr);
    ffx2battle::installEventOwners();
    ffx2battle::installPartyReader();
    battleInstalled=true;
    return true;
#else
    return false;
#endif
}
}
