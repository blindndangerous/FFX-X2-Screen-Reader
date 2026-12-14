#if FFX2_EXPERIMENTAL_BATTLE
#include "ffx2_battle_events.hpp"
#include "ffx2_battle.hpp"
#include "ffx2_config.hpp"
#include "ffx2_table_text.hpp"
#include "battle_reward_snapshot.hpp"
#include "status_review.hpp"
#include "profile.hpp"
#include <cstring>

namespace ffx::ffx2battle {
namespace {
uintptr_t at(Ffx2Only site) {return address(0)+ffx2Rva(site);}
struct Slot {
    uint8_t active,flag;
    uint16_t actor;
    uint32_t text,reserved;
    uint16_t frames,padding;
};
static_assert(sizeof(Slot)==0x10 && offsetof(Slot,frames)==0xc);
// Keep native identities on the game owner. The worker receives only
// copied text and numbers, never a queue, actor or window pointer.
struct ValueKey {
    uint32_t type=0,raw=0;
    bool operator==(const ValueKey& other) const {return type==other.type && raw==other.raw;}
};
struct Seen {
    Slot slot{};
    unsigned mask=0;
    std::array<ValueKey,2> values{};
};
std::array<Seen,8> seen{};
unsigned queueEpoch=0;
unsigned resultsEpoch=0;
bool resultsPending=false;
BattleRewardSnapshot rewards;

bool post(Packet& packet,unsigned epoch) {
    packet.episode=episode.load();
    if(packet.length && !captureFfx2Charset(packet.charset)) packet.length=0;
    if(!packet.length && !packet.popup.label) return false;
    return speechq::captureDomain(speechq::Ffx2BattleEventsDomain,packet,epoch);
}
bool readValues(unsigned slot,Seen& sample) {
    if(!sample.mask) return true;
    const auto records=read<uintptr_t>(at(Ffx2Only::ValueRecords)+(slot+8)*4);
    if(records<0x10000 || records>UINTPTR_MAX-32) return false;
    for(unsigned i=0;i<sample.values.size();++i) {
        if(!(sample.mask&(1u<<i))) continue;
        const auto record=records+0x10*i;
        auto& key=sample.values[i];
        uint8_t type=0;
        if(!copy(record+1,&type,1) || !copy(record+4,&key.raw,sizeof key.raw)) return false;
        key.type=type;
    }
    return true;
}
bool copyVariables(const Seen& sample,Packet& packet) {
    for(unsigned i=0;i<sample.values.size();++i) {
        if(!(sample.mask&(1u<<i))) continue;
        const auto key=sample.values[i];
        auto& v=packet.variables[i];v.type=key.type;
        if(key.type==1) v.number=static_cast<int32_t>(key.raw);
        if(key.type==0) {
            v.length=captureFfx2Encoded(key.raw,v.text.data(),static_cast<unsigned>(v.text.size()));
            if(!v.length) return false;
        }
    }
    return true;
}
void endResults() {
    if(resultsEpoch) closeBattleReview();
    resultsEpoch=0;resultsPending=false;
}
}
uintptr_t character(unsigned index) {
    if(index>=CharacterSlots) return 0;
    const auto base=read<uintptr_t>(at(Ffx2Only::BattleCharacters));
    return base>=0x10000 && base<=UINTPTR_MAX-(index+1)*CharacterStride?base+index*CharacterStride:0;
}
void messageTick(Event& e) {
    if(!ffx2MainStory()) return;
    if(queueEpoch!=e.epoch) {seen={};queueEpoch=e.epoch;}
    for(unsigned i=0;i<seen.size();++i) {
        Seen sample;
        auto& slot=sample.slot;
        if(!copy(at(Ffx2Only::BattleMessageQueue)+i*sizeof(slot),&slot,sizeof(slot))) continue;
        auto& previous=seen[i];
        if(!slot.active || !slot.text) {previous={};continue;}
        const auto& old=previous.slot;
        const bool held=old.active && old.text==slot.text && old.actor==slot.actor && slot.frames<=old.frames;
        if(held) {
            sample.mask=previous.mask;
            if(!readValues(i,sample)) continue;
            if(sample.values==previous.values) {previous.slot.frames=slot.frames;continue;}
        }
        // A new line supersedes the old countdown even when admission fails.
        previous={};
        Packet packet;
        packet.length=captureFfx2Encoded(slot.text,packet.text.data(),static_cast<unsigned>(packet.text.size()),&sample.mask);
        if(!packet.length || !readValues(i,sample) || !copyVariables(sample,packet)) continue;
        if(post(packet,e.epoch)) previous=sample;
    }
}
void popup(Event& e) {
    if(!ffx2MainStory()) return;
    Packet p;p.kind=Observation::Popup;
    if(e.args[0]<0x10000 || e.args[0]>UINTPTR_MAX-sizeof(p.popup) ||
       !copy(e.args[0],&p.popup,sizeof(p.popup))) return;
    if(p.popup.flags&3) {
        const auto actor=character(p.popup.target);
        if(actor) p.length=captureFfx2Encoded(actor+NameOffset,p.text.data(),NameBytes);
    }
    if(p.length || p.popup.label) post(p,e.epoch);
}
void deathBefore(Event& e) {
    if(!ffx2MainStory()) return;
    const auto actor=character(e.args[1]);
    if(!actor || !read<uint8_t>(actor+0x13) || read<uint8_t>(actor+0x1787,0xff)!=0) return;
    e.before[0]=actor;e.before[1]=episode.load();
    e.copiedCount=captureFfx2Encoded(actor+NameOffset,reinterpret_cast<uint8_t*>(e.copied.data()),NameBytes);
}
void deathAfter(Event& e) {
    if(!e.copiedCount || e.copiedCount>NameBytes || static_cast<unsigned>(e.before[1])!=episode.load()) return;
    const auto actor=character(e.args[1]);
    if(!actor || actor!=static_cast<uintptr_t>(e.before[0]) || read<uint8_t>(actor+0x1787)!=1) return;
    Packet p;p.kind=Observation::Death;p.length=e.copiedCount;
    std::memcpy(p.text.data(),e.copied.data(),p.length);post(p,e.epoch);
}
void battleStart(Event&) {
    ++episode;seen={};resetMenuFocus();endResults();
}
void resultsOpen(Event& e) {
    endResults();
    if(e.args[1]!=2 || !ffx2MainStory()) return;
    const auto base=at(Ffx2Only::BattleRewards);
    rewards={};
    uint16_t grid[2]{},dress[2]{};
    if(!copy(base,&rewards.exp,4) || !copy(base+4,&rewards.gil,4) ||
       !copy(base+0x182,grid,sizeof grid) || !copy(base+0x1a4,dress,sizeof dress)) return;
    rewards.gridCount=grid[0];rewards.dressCount=dress[0];
    rewards.gridId=grid[1];rewards.dressId=dress[1];
    if((grid[0] || dress[0]) && captureFfx2Charset(rewards.charset)) {
        if(grid[0]==1 && (grid[1]>>12)==6) rewards.gridBytes=captureFfx2TableText(read<uintptr_t>(at(Ffx2Only::KernelGridText)),
            grid[1]&0xfff,ffx2menu::TextNameField,rewards.gridName.data(),static_cast<unsigned>(rewards.gridName.size()));
        // The results getter passes character -1, bypassing the party remap.
        if(dress[0]==1 && (dress[1]>>12)==5 && (dress[1]&0xfff)<=0x21)
            rewards.dressBytes=captureFfx2TableText(read<uintptr_t>(at(Ffx2Only::KernelDressphereText)),
            dress[1]&0xfff,ffx2menu::TextNameField,rewards.dressName.data(),static_cast<unsigned>(rewards.dressName.size()));
    }
    resultsEpoch=e.epoch;resultsPending=!presentBattleRewards(rewards);
}
void resultsUpdate(Event& e) {
    if(!resultsEpoch) return;
    // State 0x18 dispatches the terminal close callback. It can remain in the
    // state word after the update function stops running.
    if(resultsEpoch!=e.epoch || !ffx2MainStory() || read<unsigned>(at(Ffx2Only::BattleResultsState),~0u)>=0x18) {
        endResults();return;
    }
    if(resultsPending) resultsPending=!presentBattleRewards(rewards);
}
void installEventOwners() {
    installBattleEventSpeech();
    installBattleReviewControls();
}
}
namespace ffx {
bool ffx2BattleRewardsActive() {return ffx2battle::resultsEpoch && ffx2battle::resultsEpoch==generation() && ffx2MainStory();}
}
#endif
