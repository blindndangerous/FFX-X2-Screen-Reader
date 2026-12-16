// X-2 main-story battle command and displayed party data. See
// Docs/ffx2-addresses.md for the HUD call sites and native field evidence.
#if FFX2_EXPERIMENTAL_BATTLE
#include "ffx2_battle.hpp"
#include "ffx2_battle_events.hpp"
#include "ffx2_table_text.hpp"
#include "battle_review.hpp"
#include "battle_reward_snapshot.hpp"
#include "battle_status_names.hpp"
#include "profile.hpp"
#include <cstring>

namespace ffx::ffx2battle {
namespace {
constexpr unsigned MpOffset=0x3b8,StatusOffset=0x450,RowStride=0x11c;
constexpr unsigned HpPair=3,MpPair=12,CurrentHpMp=5;
struct Hud {
    unsigned epoch=0,episode=0;
    std::array<BattlePanel,3> panels{};
    std::array<BattleMeter,3> meters{};
} pending,displayed;
struct PartyCapture {
    BattleParty party;
    unsigned episode=0,charsetBytes=0;
    std::array<uint8_t,ffx2menu::EnglishCharsetBytes> charset{};
    struct Name {std::array<uint8_t,NameBytes> data{};unsigned size=0;};
    std::array<Name,3> names{};
    bool ko=false;
};

bool available() {
    return ffx2MainStory() && read<uint8_t>(ffx2NativeAddress(Ffx2Only::BattleState))==1 &&
           !ffx2BattleRewardsActive();
}
bool fresh(const Hud& hud,unsigned epoch) {
    return epoch && hud.epoch==epoch && hud.episode==episode.load();
}
uintptr_t copyAlly(unsigned index,PartyCapture::Name& name) {
    const auto actor=character(index);
    if(!actor || (read<uint16_t>(actor+IdOffset,0xffff)>>12)!=0) return 0;
    name.size=captureFfx2Encoded(actor+NameOffset,name.data.data(),NameBytes);
    return name.size?actor:0;
}
bool active(PartyCapture& s,unsigned epoch) {
    const auto id=read<uint16_t>(ffx2NativeAddress(Ffx2Only::BattleActor),0xff);
    const auto actor=copyAlly(id,s.names[0]);
    if(!actor) return false;
    if(s.party.request==BattleRead::Turn) return true;
    if(s.party.request==BattleRead::Meter) {
        if(fresh(displayed,epoch)) for(const auto& meter:displayed.meters)
            if(meter.actor==id) {s.party.meters[0]=meter;return true;}
        return false;
    }
    auto& panel=s.party.panels[0];
    panel.actor=id;panel.mask=CurrentHpMp;
    if(!copy(actor+HpOffset,&panel.values[0],4) || !copy(actor+MpOffset,&panel.values[2],4)) return false;
    s.ko=(read<uint32_t>(actor+StatusOffset)&1)!=0;
    return panel.values[0]>=0 && panel.values[2]>=0;
}
void captureParty(BattleRead request) {
    const auto epoch=generation();
    PartyCapture s;s.episode=episode.load();
    s.party.request=request;s.party.gauge=BattleGauge::Atb;
    if(request==BattleRead::Turn || request==BattleRead::Stats || request==BattleRead::Meter) {
        if(!active(s,epoch) && request!=BattleRead::Turn) return;
    } else if(request!=BattleRead::Order && fresh(displayed,epoch)) {
        for(unsigned i=0;i<s.names.size();++i) {
            const auto id=request==BattleRead::Panels?displayed.panels[i].actor:displayed.meters[i].actor;
            if(!copyAlly(id,s.names[i])) continue;
            s.party.panels[i]=displayed.panels[i];s.party.meters[i]=displayed.meters[i];
        }
    }
    s.charsetBytes=captureFfx2Charset(s.charset);
    if(s.charsetBytes || request==BattleRead::Turn) speechq::captureDomain(speechq::BattlePartyDomain,s,epoch);
}
void prepareParty(const speechq::Header& original,const std::wstring& owned) {
    PartyCapture s;
    if(!speechq::ownedSnapshot(original,owned,s) || s.episode!=episode.load()) return;
    auto header=original;header.ticketSource=&episode;header.ticket=s.episode;
    ffx2text::Charset charset;
    const bool ready=parseFfx2Charset(s.charset,s.charsetBytes,charset);
    const bool turn=s.party.request==BattleRead::Turn;
    if(!ready && !turn) return;
    BattlePartyText text;
    for(unsigned i=0;ready && i<s.names.size();++i) {
        const auto& name=s.names[i];
        if(name.size>name.data.size()) return;
        if(!name.size) continue;
        text.names[i]=ffx2text::menuLine(ffx2text::decode(name.data.data(),name.size,charset));
        if(text.names[i].empty() && !turn) return;
    }
    // Target focus also speaks a bare name. Identify the requested command
    // and answer even between ATB turns (native actor FF).
    if(turn) {
        auto& name=text.names[0];
        if(!name.empty()) name=L"Command: "+name;
        else name=s.names[0].size?L"Command unavailable.":L"No active command.";
    }
    if(s.ko) text.status=battlePermanentStatus[0];
    emitBattleReview(s.party,text,header);
}
}

void hudBefore(Event& e) {
    pending={};
    if(available()) {pending.epoch=e.epoch;pending.episode=episode.load();}
}
void hudAfter(Event& e) {
    displayed=fresh(pending,e.epoch)?pending:Hud{};
    pending={};
}
void hudRow(Event& e) {
    const auto slot=e.args[0];
    if(slot>=pending.panels.size() || !fresh(pending,e.epoch)) return;
    // Only the three numeric cases of the panel mode switch call this site.
    // The fourth page shows statuses. Never reconstruct its hidden numbers.
    const auto caller=e.caller-address(0);
    const unsigned mask=caller==0x358dbd?CurrentHpMp:caller==0x359063?HpPair:caller==0x359293?MpPair:0;
    if(!mask) return;
    const auto row=ffx2NativeAddress(Ffx2Only::BattleHudRows)+slot*RowStride;
    BattlePanel panel;
    panel.actor=read<uint16_t>(row,0xff);
    if(panel.actor>=CharacterSlots) return;
    constexpr unsigned fields[]={0x14,0x18,0x40,0x44};
    for(unsigned i=0;i<panel.values.size();++i) if(mask&(1u<<i)) {
        if(!copy(row+fields[i],&panel.values[i],4) || panel.values[i]<0) return;
    }
    panel.mask=mask;pending.panels[slot]=panel;
}
void hudGauge(Event& e) {
    const auto slot=e.args[0];
    if(e.caller!=address(0)+0x35665c || !fresh(pending,e.epoch) || slot>=pending.panels.size()) return;
    const auto actor=pending.panels[slot].actor;
    // Low byte 1 selects the separate charge gauge. Bit 8 is the ready highlight.
    const auto mode=e.args[5]&0xff;
    if(actor>=CharacterSlots || mode==1 || mode>7) return;
    auto& meter=pending.meters[slot];meter.actor=actor;
    std::memcpy(&meter.fill,&e.args[3],sizeof(float));
    std::memcpy(&meter.maximum,&e.args[4],sizeof(float));
}
void installPartyReader() {
    installBattlePartyReview(available,captureParty,prepareParty);
}
}
#endif
