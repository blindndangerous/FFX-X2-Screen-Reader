#if FFX2_EXPERIMENTAL_BATTLE
#include "ffx2_battle_events.hpp"
#include "ffx2_scan.hpp"
#include "ffx2_battle.hpp"
#include "ffx2_config.hpp"
#include "ffx2_lists.hpp"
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
bool resultsPending=false,watchOutcome=false;
std::array<uint8_t,3> levelMarkers{};
unsigned promptPhase=0;
BattleRewardSnapshot rewards;
struct ApCapture {
    BattleRewardRow row;
    unsigned last=0;
    bool failed=false;
};
std::array<ApCapture,9> earned{};
unsigned apEpoch=0;

// One target per application. The native result calls death at 0x242d29,
// then the optional popup at 0x242df3. Hold only the confirmed latch and
// copied name until that result returns, even when it skips the popup.
struct ResultState {
    unsigned epoch=0,target=CharacterSlots,length=0;
    unsigned ally=CharacterSlots,command=0,hp=0;
    uintptr_t actor=0;
    std::array<uint8_t,NameBytes> name{};
};
ResultState result;

bool post(Packet& packet,unsigned epoch) {
    packet.episode=episode.load();
    if(packet.length && !captureFfx2Charset(packet.charset)) packet.length=0;
    const bool accepted=speechq::captureDomain(speechq::Ffx2BattleEventsDomain,packet,epoch);
    return accepted && packet.length!=0; // A diagnostic cannot consume a retriable queue line.
}
void postKo(unsigned epoch,unsigned actor,const void* name,unsigned length) {
    Packet p;p.kind=Observation::Death;p.actor=actor;p.length=length;
    std::memcpy(p.text.data(),name,length);post(p,epoch);
}
void unresolved(const Event& e,Observation kind,unsigned actor,unsigned id=0) {
    Packet p;p.kind=kind;p.actor=actor;p.id=id;
    post(p,e.epoch);
}
bool running() {
    return ffx2MainStory() && read<uint8_t>(at(Ffx2Only::BattleState))==1;
}
// Keep both halves on the same native invocation. The actor address never
// crosses the worker boundary or survives the corresponding return.
uintptr_t beginAlly(Event& e,Observation kind) {
    if(!ffx2MainStory()) return 0;
    // Reward AP can arrive after the running phase. Its two callers use
    // the same actor counter for action AP and the end-of-battle grant.
    if(kind!=Observation::Ap && read<uint8_t>(at(Ffx2Only::BattleState))!=1) return 0;
    const auto actor=character(e.args[0]);
    uint16_t id=0;
    if(!actor || !copy(actor+IdOffset,&id,sizeof id)) {unresolved(e,kind,e.args[0]);return 0;}
    if(id>>12) return 0;
    e.before[0]=actor;e.before[1]=episode.load();e.before[2]=id;
    return actor;
}
uintptr_t sameAlly(const Event& e,Observation kind) {
    if(!e.before[0] || static_cast<unsigned>(e.before[1])!=episode.load() || !running()) return 0;
    const auto actor=character(e.args[0]);
    if(actor && actor==static_cast<uintptr_t>(e.before[0]) &&
       read<uint16_t>(actor+IdOffset,0xffff)==e.before[2]) return actor;
    unresolved(e,kind,e.args[0]);return 0;
}
void postActor(Packet& p,const Event& e,uintptr_t actor) {
    p.actor=e.args[0];
    if(actor) p.length=captureFfx2Encoded(actor+NameOffset,p.text.data(),NameBytes);
    post(p,e.epoch);
}
void captureLabel(Variable& label,uintptr_t table,unsigned id) {
    label.length=captureFfx2TableText(table,id,ffx2menu::TextNameField,
        label.text.data(),static_cast<unsigned>(label.text.size()));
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
    promptPhase=0;
}
}
uintptr_t character(unsigned index) {
    if(index>=CharacterSlots) return 0;
    const auto base=read<uintptr_t>(at(Ffx2Only::BattleCharacters));
    return base>=0x10000 && base<=UINTPTR_MAX-(index+1)*CharacterStride?base+index*CharacterStride:0;
}
// Battle commands name items (0x2xxx, 0x61de70) and abilities (0x3xxx,
// 0x61dfc0) through the same kernel tables the menu lists use.
uintptr_t commandTable(unsigned id) {
    if((id>>12)==4) return read<uintptr_t>(at(Ffx2Only::KernelMonsterCommandText));
    switch(ffx2menu::kernelTextFor(id)) {
    case ffx2menu::KernelText::Items: return read<uintptr_t>(at(Ffx2Only::KernelItemText));
    case ffx2menu::KernelText::Abilities: return read<uintptr_t>(at(Ffx2Only::KernelAbilityText));
    default: return 0;
    }
}
void readyBefore(Event& e) {
    if(!beginAlly(e,Observation::Ready)) return;
    if(!copy(at(Ffx2Only::BattleReadyQueue),e.copied.data(),CharacterSlots*4)) {
        e.before[0]=0;unresolved(e,Observation::Ready,e.args[0]);
    }
}
void readyAfter(Event& e) {
    // 35d000 leaves the chosen slot in EAX, or 31 if full. Require the
    // actual FF-to-queued transition, not just entry to the routine.
    const auto actor=sameAlly(e,Observation::Ready);
    if(!actor || e.result>=CharacterSlots || (e.copied[e.result]&0xff)!=0xff) return;
    uint16_t entry=0;
    if(!copy(at(Ffx2Only::BattleReadyQueue)+4*e.result,&entry,sizeof entry)) {
        unresolved(e,Observation::Ready,e.args[0]);return;
    }
    if(entry!=(0x100u|e.args[0])) return;
    Packet p;p.kind=Observation::Ready;postActor(p,e,actor);
}
void actionBefore(Event& e) {
    e.before[0]=episode.load();
    if(result.epoch==e.epoch && (result.target!=CharacterSlots || result.actor)) {
        // Preserve an enclosing result if another application runs inside it.
        static_assert(sizeof(result)<=sizeof e.copied);
        std::memcpy(e.copied.data(),&result,sizeof result);
        e.copiedCount=sizeof result;
    }
    result={};
    // One application per target. 0xff is a periodic effect. Category 5
    // belongs to the job commit below, never the grid selection.
    const auto id=e.args[6];
    if(id==0xff || (id>>12)==5 || !running()) return;
    const auto actor=character(e.args[0]),target=character(e.args[2]);
    Packet p;p.kind=Observation::Action;p.id=id;p.target=e.args[2];
    if(!actor || !target || actor!=e.args[1] || target!=e.args[3]) {
        postActor(p,e,0);return;
    }
    // The item popup can contain nominal healing. Pair the ally's HP
    // with the popup inside this application only, never an earlier HUD.
    if(read<uint16_t>(target+IdOffset,0xffff)<0x1000 && copy(target+HpOffset,&result.hp,4)) {
        result.epoch=e.epoch;result.ally=p.target;result.command=id;result.actor=target;
    }
    captureLabel(p.variables[0],commandTable(id),id);
    auto& name=p.variables[1];
    name.length=captureFfx2Encoded(target+NameOffset,name.text.data(),NameBytes);
    postActor(p,e,actor);
}
void statusBefore(Event& e) {
    const auto actor=beginAlly(e,Observation::Status);
    if(!actor) return;
    uint8_t present=0;
    if(!copy(actor+0x1784,&present,sizeof present)) unresolved(e,Observation::Status,e.args[0]);
    if(!present) {e.before[0]=0;return;}
    if(!copy(actor+0x434,e.copied.data(),sizeof(EffectiveStatus))) {
        e.before[0]=0;unresolved(e,Observation::Status,e.args[0]);
    }
}
void statusAfter(Event& e) {
    const auto actor=sameAlly(e,Observation::Status);
    if(!actor) return;
    EffectiveStatus now;
    if(!copy(actor+0x434,&now,sizeof now)) {unresolved(e,Observation::Status,e.args[0]);return;}
    if(!std::memcmp(e.copied.data(),&now,sizeof now)) return;
    Packet p;p.kind=Observation::Status;p.newStatus=now;
    std::memcpy(&p.oldStatus,e.copied.data(),sizeof now);
    postActor(p,e,actor);
}
void dressBefore(Event& e) {
    const auto actor=beginAlly(e,Observation::Spherechange);
    if(actor) e.before[3]=read<uint16_t>(actor+0x86a,0xffff);
}
void dressAfter(Event& e) {
    const auto actor=sameAlly(e,Observation::Spherechange);
    if(!actor) return;
    const unsigned old=static_cast<unsigned>(e.before[3]),id=read<uint16_t>(actor+0x86a,0xffff);
    if(old<0x5000 || old>0x5021 || id<0x5000 || id>0x5021) {
        unresolved(e,Observation::Spherechange,e.args[0],id);return;
    }
    if(old==id) return;
    Packet p;p.kind=Observation::Spherechange;p.id=id;
    // 2408f4 already applied the character remap before staging +86e.
    captureLabel(p.variables[0],read<uintptr_t>(at(Ffx2Only::KernelDressphereText)),id);
    postActor(p,e,actor);
}
void apBefore(Event& e) {
    if(e.args[0]>=earned.size()) return;
    const auto actor=beginAlly(e,Observation::Ap);
    if(!actor) return;
    if(apEpoch!=e.epoch) {earned={};apEpoch=e.epoch;}
    auto& sample=earned[e.args[0]];
    if(sample.failed) {e.before[0]=0;return;}
    if(!copy(actor+0x670,e.copied.data(),4)) {
        e.before[0]=0;sample.failed=true;unresolved(e,Observation::Ap,e.args[0]);
    }
}
void apAfter(Event& e) {
    if(!e.before[0] || static_cast<unsigned>(e.before[1])!=episode.load() || apEpoch!=e.epoch) return;
    const auto actor=character(e.args[0]);
    auto& sample=earned[e.args[0]];
    auto& row=sample.row;
    unsigned current=0;
    if(!actor || actor!=static_cast<uintptr_t>(e.before[0]) || read<uint16_t>(actor+IdOffset,0xffff)!=e.before[2] ||
       !copy(actor+0x670,&current,4) || current<e.copied[0] ||
       (row.size && (row.id!=static_cast<unsigned>(e.before[2]) || sample.last!=e.copied[0]))) {
        sample.failed=true;unresolved(e,Observation::Ap,e.args[0]);return;
    }
    if(current==e.copied[0]) return;
    if(!row.size) {
        row.id=static_cast<unsigned>(e.before[2]);
        row.size=captureFfx2Encoded(actor+NameOffset,row.name.data(),NameBytes);
        if(!row.size) {sample.failed=true;unresolved(e,Observation::Ap,e.args[0]);return;}
    }
    sample.last=current;row.count+=current-e.copied[0];
}
void messageTick(Event& e) {
    observeScan(e.epoch,running() && !resultsEpoch);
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
       !copy(e.args[0],&p.popup,sizeof(p.popup))) {unresolved(e,Observation::Popup,0xff);return;}
    p.target=p.popup.target;p.id=p.popup.command;
    if(!(p.popup.flags&3) && !p.popup.label) return;
    const auto actor=character(p.target);
    if(actor) p.length=captureFfx2Encoded(actor+NameOffset,p.text.data(),NameBytes);
    if((p.popup.flags&1) && p.popup.hp<0 && actor && actor==result.actor &&
       result.epoch==e.epoch && result.ally==p.target && result.command==p.id &&
       e.caller==address(0)+0x242df8 && e.parentRva==ffx2HookId(ffx2Rva(Ffx2Only::BattleApplyResult)) &&
       copy(actor+HpOffset,&p.afterHp,4)) p.beforeHp=result.hp;
    post(p,e.epoch);
}
void deathBefore(Event& e) {
    if(!ffx2MainStory()) return;
    const auto actor=character(e.args[1]);
    uint8_t used=0,latch=0;
    if(!actor || !copy(actor+0x13,&used,1) || !copy(actor+0x1787,&latch,1)) {
        unresolved(e,Observation::Death,e.args[1]);return;
    }
    if(!used || latch) return;
    e.before[0]=actor;e.before[1]=episode.load();
    e.copiedCount=captureFfx2Encoded(actor+NameOffset,reinterpret_cast<uint8_t*>(e.copied.data()),NameBytes);
}
void deathAfter(Event& e) {
    if(!e.before[0] || e.copiedCount>NameBytes || static_cast<unsigned>(e.before[1])!=episode.load()) return;
    const auto actor=character(e.args[1]);
    uint8_t latch=0;
    if(!actor || actor!=static_cast<uintptr_t>(e.before[0]) || !copy(actor+0x1787,&latch,1)) {
        unresolved(e,Observation::Death,e.args[1]);return;
    }
    if(latch!=1) return;
    if(e.caller==address(0)+0x242d2e && e.parentRva==ffx2HookId(ffx2Rva(Ffx2Only::BattleApplyResult))) {
        result.epoch=e.epoch;result.target=e.args[1];result.length=e.copiedCount;
        std::memcpy(result.name.data(),e.copied.data(),e.copiedCount);
        return;
    }
    postKo(e.epoch,e.args[1],e.copied.data(),e.copiedCount);
}
void actionAfter(Event& e) {
    const auto ko=result;result={};
    if(static_cast<unsigned>(e.before[0])!=episode.load()) return;
    if(e.copiedCount==sizeof result) std::memcpy(&result,e.copied.data(),sizeof result);
    if(ko.epoch==e.epoch && ko.target==e.args[2]) postKo(e.epoch,ko.target,ko.name.data(),ko.length);
}
// Input continues through the loss animation even after command and HUD
// callbacks stop. Only a successful BattleStart hook arms this observation.
void observeBattleOutcome(unsigned epoch) {
    if(!watchOutcome) return;
    const auto phase=read<uint8_t>(at(Ffx2Only::BattleState));
    if(phase<0x1c || phase>0x26 || !ffx2MainStory()) return;
    // 0x21e898 stores the result. Only defeat (1) with the ordinary
    // game-over path enabled commits the flag at 0x21e960.
    const auto outcome=at(Ffx2Only::BattleOutcome);
    if(read<uint8_t>(outcome)!=1 || read<uint8_t>(outcome+2)!=1) return;
    Packet p;p.kind=Observation::GameOver;p.episode=episode.load();
    if(speechq::captureDomain(speechq::Ffx2BattleEventsDomain,p,epoch)) watchOutcome=false;
}
void battleStart(Event&) {
    closeScan();
    ++episode;result={};seen={};earned={};apEpoch=0;resetMenuFocus();endResults();watchOutcome=true;
}
namespace {
struct RewardList {
    uint16_t count,ids[8],amounts[8];
};
static_assert(sizeof(RewardList)==0x22);
void captureItems(const Event& e,uintptr_t base) {
    // 2249ac dispatches by high nibble. The three result lists retain
    // full item, accessory and key item IDs, in that order.
    constexpr Ffx2Only tables[]={Ffx2Only::KernelItemText,Ffx2Only::KernelAccessoryText,Ffx2Only::KernelKeyItemText};
    constexpr unsigned categories[]={2,9,7};
    for(unsigned i=0;i<_countof(tables);++i) {
        RewardList list{};
        if(!copy(base+0x11c+i*sizeof list,&list,sizeof list) || list.count>8) {
            unresolved(e,Observation::Reward,i,list.count);continue;
        }
        if(!list.count) continue;
        const auto table=read<uintptr_t>(at(tables[i]));
        for(unsigned j=0;j<list.count;++j) {
            auto& row=rewards.items[i*8+j];
            row.id=list.ids[j];row.count=list.amounts[j];
            if(!row.count || row.count>99 || (row.id>>12)!=categories[i]) {
                unresolved(e,Observation::Reward,i,row.id);row={};continue;
            }
            row.size=captureFfx2TableText(table,row.id,ffx2menu::TextNameField,row.name.data(),
                static_cast<unsigned>(row.name.size()));
        }
    }
}
}
void resultsOpen(Event& e) {
    closeScan();
    endResults();
    if(e.args[1]!=2 || !ffx2MainStory()) return;
    // Observe the native reset at 0x371560. A banner already at 15 on
    // entry belongs to the previous results, even after a queue retry.
    for(unsigned i=0;i<levelMarkers.size();++i)
        levelMarkers[i]=read<uint8_t>(at(Ffx2Only::ResultLevelMarkers)+i,0xff);
    const auto base=at(Ffx2Only::BattleRewards);
    rewards={};
    uint16_t grid[2]{},dress[2]{};
    if(!copy(base,&rewards.exp,4) || !copy(base+4,&rewards.gil,4)) {
        unresolved(e,Observation::Reward,0);return;
    }
    if(!copy(base+0x182,dress,sizeof dress)) unresolved(e,Observation::Reward,3);
    if(!copy(base+0x1a4,grid,sizeof grid)) unresolved(e,Observation::Reward,4);
    rewards.gridCount=grid[0];rewards.dressCount=dress[0];
    rewards.gridId=grid[1];rewards.dressId=dress[1];
    if(apEpoch==e.epoch) for(unsigned i=0;i<earned.size();++i)
        if(!earned[i].failed) rewards.ap[i]=earned[i].row;
    captureItems(e,base);
    if(captureFfx2Charset(rewards.charset)) {
        if(grid[0]==1 && (grid[1]>>12)==6) rewards.gridBytes=captureFfx2TableText(read<uintptr_t>(at(Ffx2Only::KernelGridText)),
            grid[1]&0xfff,ffx2menu::TextNameField,rewards.gridName.data(),static_cast<unsigned>(rewards.gridName.size()));
        // The results getter passes character -1, bypassing the party remap.
        if(dress[0]==1 && (dress[1]>>12)==5 && (dress[1]&0xfff)<=0x21)
            rewards.dressBytes=captureFfx2TableText(read<uintptr_t>(at(Ffx2Only::KernelDressphereText)),
            dress[1]&0xfff,ffx2menu::TextNameField,rewards.dressName.data(),static_cast<unsigned>(rewards.dressName.size()));
    }
    watchOutcome=false;
    resultsEpoch=e.epoch;resultsPending=!presentBattleRewards(rewards);
}
// The result renderer indexes the first three roster entries. A marker
// starts at FF, resets to zero on level gain and saturates at 15 on skip.
static void resultLevels(unsigned epoch) {
    const unsigned count=read<unsigned>(at(Ffx2Only::ResultMemberCount));
    if(!count || count>levelMarkers.size() || count>read<unsigned>(at(Ffx2Only::CharacterRosterCount))) return;
    for(unsigned i=0;i<count;++i) {
        const auto frame=read<uint8_t>(at(Ffx2Only::ResultLevelMarkers)+i,0xff);
        if(frame>15) continue;
        if(levelMarkers[i]==0xff || (!frame && levelMarkers[i])) {
            const auto id=ffx2RosterId(at(Ffx2Only::CharacterRoster),i);
            Packet p;p.kind=Observation::LevelUp;
            p.length=captureFfx2CharacterName(id,p.text.data(),NameBytes);
            if(!p.length || !post(p,epoch)) continue;
        }
        levelMarkers[i]=frame;
    }
}
void resultsUpdate(Event& e) {
    if(!resultsEpoch) return;
    // State 0x18 dispatches the terminal close callback. It can remain in the
    // state word after the update function stops running.
    const auto phase=read<unsigned>(at(Ffx2Only::BattleResultsState),~0u);
    if(resultsEpoch!=e.epoch || !ffx2MainStory() || phase>=0x18) {
        endResults();return;
    }
    if(resultsPending) resultsPending=!presentBattleRewards(rewards);
    if(resultsPending) return;
    if(phase==9 || phase==13 || phase==14) resultLevels(e.epoch);
    // The first prompt may be Next or Exit. Read the same text as the draw
    // routine only while the corresponding Confirm state owns it.
    if((phase!=14 && phase!=19) || !read<uint16_t>(at(Ffx2Only::ResultPromptVisible))) {
        promptPhase=0;return;
    }
    if(promptPhase!=phase) {
        Packet p;
        p.length=captureFfx2Encoded(read<uintptr_t>(at(Ffx2Only::ResultPrompt)),p.text.data(),static_cast<unsigned>(p.text.size()));
        if(p.length && post(p,e.epoch)) promptPhase=phase;
    }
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
