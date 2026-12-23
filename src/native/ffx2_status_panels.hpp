#pragma once
#include "ffx2_lists.hpp"
#include "ffx2_status.hpp"

namespace ffx::ffx2menu {
// Shared selector input 0x385f50 and draw 0x3866d0. Only Party Members
// accepts input in phase 5 and has a second column or a party-side cursor.
struct CharacterFocus {
    unsigned mode=0,id=0,column=0,side=0,index=0;
    bool extra=false,hideDetail=false;
    std::uint64_t position() const {
        return (std::uint64_t{column}<<32)|(side<<16)|index;
    }
};

inline bool selectedCharacter(uintptr_t window,CharacterFocus& focus) {
    if(window<0x10000 || window>UINTPTR_MAX-ListWindowBytes || !ffx2MainStory() ||
       read<uintptr_t>(ffx2NativeAddress(Ffx2Only::CharacterSelectWindow))!=window ||
       read<unsigned>(window+0x90)!=1) return false;
    focus.mode=read<unsigned>(window+0x84,~0u);
    const unsigned columns=focus.mode?1u:2u;
    focus.column=read<std::uint8_t>(window+0x48,0xff);
    if(focus.mode>3 || read<unsigned>(window+0x28)!=(focus.mode?6u:5u) ||
       read<std::uint8_t>(window+0x45)!=columns || focus.column>=columns) return false;
    const auto slot=window+12*focus.column;
    focus.side=read<unsigned>(slot+0x5c,~0u);
    if(focus.side>(focus.mode?0u:1u)) return false;
    const auto rows=focus.side?Ffx2Only::PartySlots:Ffx2Only::CharacterRoster;
    const auto size=focus.side?Ffx2Only::PartySlotCount:Ffx2Only::CharacterRosterCount;
    const auto count=read<unsigned>(ffx2NativeAddress(size));
    focus.index=read<unsigned>(slot+(focus.side?0x64:0x60),~0u);
    if(!count || count>14 || focus.index>count) return false;
    // 0x362d10 excludes hidden slots from the party-side movement range.
    if(focus.side && focus.index>=read<unsigned>(ffx2NativeAddress(Ffx2Only::PartyCursorCount))) return false;
    // 0x3869ae checks the first selection even when column two owns input.
    if(!focus.mode && focus.column && read<unsigned>(window+0x5c)==0)
        focus.hideDetail=read<unsigned>(window+0x60,~0u)==read<unsigned>(ffx2NativeAddress(Ffx2Only::CharacterRosterCount));
    if(focus.index==count) {
        // 0x385fe8 uses a menu record for the final roster action.
        focus.extra=!focus.mode && !focus.side;
        focus.id=0x1035;
        return focus.extra;
    }
    focus.id=ffx2RosterId(ffx2NativeAddress(rows),focus.index);
    return focus.id<=0x16;
}

inline uintptr_t statusAbilityTable(unsigned id) {
    switch(id>>12) {
    case 3: return read<uintptr_t>(ffx2NativeAddress(Ffx2Only::KernelAbilityText));
    case 4: return read<uintptr_t>(ffx2NativeAddress(Ffx2Only::KernelMonsterCommandText));
    case 8: return read<uintptr_t>(ffx2NativeAddress(Ffx2Only::KernelAutoAbilityText));
    default: return 0;
    }
}

// Bounded displayed names only. Both list families resolve through 0x225130.
// A name with an unknown family, truncated token or missing table is omitted.
inline void captureStatusAbilities(StatusPanel& out,uintptr_t ids,unsigned count,unsigned first) {
    if(ids<0x10000 || ids>UINTPTR_MAX-16 || count>8) return;
    std::uint16_t rows[8]{};
    if(!count || !copy(ids,rows,count*sizeof(rows[0]))) return;
    for(unsigned i=0;i<count;++i) {
        auto& ability=out.abilities[first+i];
        ability.length=captureFfx2TableText(statusAbilityTable(rows[i]),rows[i],0,
            ability.name.data(),static_cast<unsigned>(ability.name.size()));
    }
}

inline bool creaturePanel(uintptr_t panel) {
    return panel>=0x10000 && panel<=UINTPTR_MAX-ListWindowBytes &&
        read<uintptr_t>(panel+0x10)==ffx2NativeAddress(Ffx2Only::CreatureStatusDraw);
}

// The Creature module publishes the new selection after resolving the
// roster. Reject a stale panel and retry on the next input observation.
inline bool captureCreatureStatus(unsigned id,StatusPanel& out) {
    const auto panel=read<uintptr_t>(ffx2NativeAddress(Ffx2Only::CreatureStatusWindow));
    if(!creaturePanel(panel) || read<unsigned>(panel+0x28)!=2 || read<unsigned>(panel+0x5c)!=15 ||
       read<unsigned>(ffx2NativeAddress(Ffx2Only::CreatureSelection),~0u)!=id) return false;
    out.visible=copy(playerRecord(id)+0x2d,out.stats.data(),out.stats.size());
    const auto commands=read<unsigned>(ffx2NativeAddress(Ffx2Only::CreatureCommandCount));
    if(commands && commands<=8 && read<unsigned>(panel+0x68+4*(commands-1))==15)
        captureStatusAbilities(out,ffx2NativeAddress(Ffx2Only::CreatureCommands),commands,0);
    if(read<unsigned>(panel+0x60)==15)
        captureStatusAbilities(out,ffx2NativeAddress(Ffx2Only::CreatureAutoAbilities),
            read<unsigned>(ffx2NativeAddress(Ffx2Only::CreatureAutoCount)),8);
    return true;
}

// 0x36ed5d draws two columns from the same word that 0x370270 uses for
// help. Confirm at 0x36cf6d requires the current four-slot match in 0x36f860.
struct CreatureAbility {
    unsigned character=0,row=0,id=0;
    bool unavailable=false;
};
inline bool creatureAbility(uintptr_t panel,CreatureAbility& focus) {
    if(!ffx2MainStory() || read<uintptr_t>(ffx2NativeAddress(Ffx2Only::CreatureStatusWindow))!=panel ||
       !creaturePanel(panel) || read<unsigned>(panel+0x28)!=4 || read<std::uint8_t>(panel+0x42)!=1 ||
       read<unsigned>(panel+0x94)!=1) return false;
    focus.character=read<unsigned>(ffx2NativeAddress(Ffx2Only::CreatureSelection),~0u);
    focus.row=read<std::uint16_t>(panel+0x4c,0xffff);
    if(focus.character<15 || focus.character>22 || focus.row>=16) return false;
    const bool automatic=focus.row>=8;
    const auto count=read<unsigned>(ffx2NativeAddress(automatic?Ffx2Only::CreatureAutoCount:Ffx2Only::CreatureCommandCount),~0u);
    if(count>8) return false;
    const auto index=focus.row%8;
    const auto ids=ffx2NativeAddress(automatic?Ffx2Only::CreatureAutoAbilities:Ffx2Only::CreatureCommands);
    focus.id=index<count?read<std::uint16_t>(ids+2*index,0xffff):0xff;
    if(focus.id==0xff) return true;
    if(focus.id==0xffff) return false;
    const auto learned=ffx2NativeAddress(Ffx2Only::CreatureLearned)+focus.character*0xe38+(automatic?8:0);
    std::uint16_t slots[4]{};
    if(!copy(learned,slots,sizeof slots)) return false;
    focus.unavailable=true;
    for(auto id:slots) if(id==focus.id) focus.unavailable=false;
    return true;
}

// Passive panels are covered by the interactive picker. Match draw ownership
// and steady phase, not the input-active flag of the topmost panel.
inline bool statusPanelReady(Ffx2Only site,Ffx2Only draw) {
    const auto panel=ffx2NativeAddress(site);
    return read<unsigned char>(panel+6)==1 && read<uintptr_t>(panel+0x30)==ffx2NativeAddress(draw);
}

inline void captureEquipmentStatus(unsigned character,StatusPanel& out) {
    if(!statusPanelReady(Ffx2Only::DressphereMenuPanel,Ffx2Only::StatusDraw)) return;
    const auto dress=equippedDress(character);
    if(dress<=0x5000) return; // 0x75d229 draws dashes.
    // 0x20c170 uses 0x20c1dc for the part index. 0x2113f0 only redirects
    // the three heroines and keeps the base record for index two.
    if(character<=2 && dress>=0x5010 && dress<=0x5017) {
        const auto part=(dress-0x5010)%3;
        if(part<2) character=3+2*character+part;
    }
    out.visible=copy(playerRecord(character)+0x2d,out.stats.data(),out.stats.size());
    const auto lists=ffx2NativeAddress(Ffx2Only::StatusAbilityLists);
    if(statusPanelReady(Ffx2Only::GridNodePanel,Ffx2Only::StatusCommandDraw))
        captureStatusAbilities(out,read<uintptr_t>(lists),read<unsigned>(lists+8),0);
    if(statusPanelReady(Ffx2Only::GarmentGridChooserPanel,Ffx2Only::StatusAutoDraw))
        captureStatusAbilities(out,read<uintptr_t>(lists+4),read<unsigned>(lists+12),8);
}

// Preparation worker only. Preserve native help and the name-only headline.
inline void appendStatus(ffx2text::MenuSpeech& speech,const ListSnapshot& s,const ffx2text::Charset& charset) {
    auto& detail=speech.description;
    auto append=[&](const std::wstring& line) {
        if(line.empty()) return;
        if(!detail.empty()) detail+=detail.back()==L'.'?L" ":L". ";
        detail+=line;
    };
    if(s.pane==static_cast<unsigned>(ListPane::Character)) append(vitalsDetail(s.vitals,charset));
    const auto& v=s.lm;
    std::wstring dress;
    if(v.dressLevel>0) {
        if(v.dressBytes && v.dressBytes<=v.dress.size())
            dress=ffx2text::menuLine(ffx2text::decode(v.dress.data(),v.dressBytes,charset))+L" ";
        dress+=L"Lv. "+std::to_wstring(v.dressLevel)+L", HP "+std::to_wstring(v.dressHp)+L"/"+std::to_wstring(v.dressMaxHp);
    }
    if(!v.visible) append(dress);
    if(v.visible) {
        append(L"Level "+std::to_wstring(v.level)+L", HP "+std::to_wstring(v.hp)+L"/"+std::to_wstring(v.maxHp)+
            L", MP "+std::to_wstring(v.mp)+L"/"+std::to_wstring(v.maxMp));
        append(dress);
        // Labels 0x9048 to 0x904d.
        constexpr const wchar_t* names[]={L"Physical Att.",L"Magic",L"Physical Def.",L"Magic Def.",L"Accuracy",L"Evasion"};
        std::wstring stats;
        for(unsigned i=0;i<std::size(names);++i) {
            if(i) stats+=L", ";
            stats+=names[i];stats+=L" ";stats+=std::to_wstring(v.stats[i]);
        }
        append(stats);
        append(L"EXP "+std::to_wstring(v.experience));
        if(v.toNext>=0) append(L"EXP to next level "+std::to_wstring(v.toNext));
    }
    if(!s.status.visible) return;
    // Native label order at 0x9b62f8 and 0x36e4bb, values at 0x75d275 and 0x362881.
    constexpr unsigned order[]={0,1,4,6,2,3,5,7};
    constexpr const wchar_t* names[]={L"Strength",L"Defense",L"Agility",L"Evasion",L"Magic",L"Magic Defense",L"Accuracy",L"Luck"};
    std::wstring stats;
    for(unsigned i=0;i<std::size(order);++i) {
        if(i) stats+=L", ";
        stats+=names[i];stats+=L" ";stats+=std::to_wstring(s.status.stats[order[i]]);
    }
    append(stats);
    std::wstring abilities;
    for(const auto& ability:s.status.abilities) {
        if(ability.length<2 || ability.length>ability.name.size()) continue;
        const auto name=ffx2text::menuLine(ffx2text::decode(ability.name.data(),ability.length,charset));
        if(name.empty()) continue;
        abilities+=abilities.empty()?L"Abilities. ":L", ";
        abilities+=name;
    }
    append(abilities);
}
}
