#if FFX2_EXPERIMENTAL_BATTLE
#include "ffx2_scan.hpp"
#include "ffx2_battle.hpp"
#include "ffx2_table_text.hpp"
#include "profile.hpp"
#include "speech_domains.hpp"

namespace ffx::ffx2battle {
namespace {
// Filled by 0x35b430. Use the displayed snapshot, never combatant HP.
struct Panel {
    uint8_t active,phase;
    uint16_t extent,actor,mode;
    unsigned hp,maxHp,mp,maxMp;
    uint8_t effects[6];
};
static_assert(offsetof(Panel,effects)==0x18);
unsigned shownEpoch=0,shownActor=CharacterSlots;

void label(ScanLabel& out,uintptr_t table,unsigned id) {
    out.length=captureFfx2ShortLabel(table,id,out.bytes.data(),static_cast<unsigned>(out.bytes.size()));
}
void details(ScanSnapshot& s,const Panel& panel,uintptr_t base) {
    const auto description=read<uintptr_t>(base+0x1ac);
    if(description) s.length=captureFfx2Encoded(description,s.description.data(),static_cast<unsigned>(s.description.size()));
    const auto type=read<unsigned>(base+0x1b0);
    if(type) label(s.classification,read<uintptr_t>(ffx2NativeAddress(Ffx2Only::ScanClasses)),type&0xfff);
    if(read<uint8_t>(ffx2NativeAddress(Ffx2Only::BattleLabelsBusy),1)) return;
    const auto table=read<uintptr_t>(ffx2NativeAddress(Ffx2Only::BattleLabels));
    for(unsigned i=0;i<s.elements.size();++i) {
        if(panel.effects[i]>=4) continue;
        label(s.elements[i],table,0x11+i);
        label(s.effects[i],table,0x19+panel.effects[i]);
    }
}
}
void closeScan() {
    if(shownEpoch) {++scanVersion;shownEpoch=0;shownActor=CharacterSlots;}
}
void observeScan(unsigned epoch,bool running) {
    const auto base=ffx2NativeAddress(Ffx2Only::ScanPanel);
    Panel panel{};
    // 0x357e40 requires the interactive phase and visible window. The
    // target name is drawn only at full extent (0x357f32).
    if(!running || !copy(base,&panel,offsetof(Panel,effects)+sizeof panel.effects) ||
       panel.active!=1 || panel.phase!=4 || panel.extent!=0x1000 ||
       !read<unsigned>(ffx2NativeAddress(Ffx2Only::ScanVisible)) || panel.actor>=CharacterSlots) {
        closeScan();return;
    }
    if(shownEpoch==epoch && shownActor==panel.actor) return;
    closeScan();
    const auto actor=character(panel.actor);
    if(!actor || !panel.maxHp || panel.hp>panel.maxHp || panel.mp>panel.maxMp ||
       panel.maxHp>INT32_MAX || panel.maxMp>INT32_MAX) return;
    ScanSnapshot s;
    s.name.length=captureFfx2Encoded(actor+NameOffset,s.name.bytes.data(),NameBytes);
    if(!s.name.length || !captureFfx2Charset(s.charset)) return;
    s.hp=panel.hp;s.maxHp=panel.maxHp;s.mp=panel.mp;s.maxMp=panel.maxMp;
    s.version=scanVersion.load();s.episode=episode.load();
    details(s,panel,base);
    if(speechq::captureDomain(speechq::Ffx2BattleEventsDomain,s,epoch)) {
        shownEpoch=epoch;shownActor=panel.actor;
    }
}
}
#endif
