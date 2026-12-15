#pragma once
// The four Equip panels reuse other menus' storage. The pair of native
// address and selection callback identifies each owner (Docs/ffx2-addresses.md).
#include "ffx2_lists.hpp"
#include "profile.hpp"

namespace ffx::ffx2menu {
inline constexpr const wchar_t* EquipSlots[]={nullptr,L"Garment Grid",L"Dressphere",L"Accessory 1",L"Accessory 2"};
struct PanelSite {ListPane pane;Ffx2Only panel,select;};
inline constexpr PanelSite PanelSites[]={
    {ListPane::Equip,Ffx2Only::EquipPanel,Ffx2Only::EquipSelect},
    {ListPane::EquipGrid,Ffx2Only::EquipGridPanel,Ffx2Only::EquipGridSelect},
    {ListPane::EquipDress,Ffx2Only::EquipDressPanel,Ffx2Only::EquipDressSelect},
    {ListPane::EquipAccessory,Ffx2Only::EquipAccessoryPanel,Ffx2Only::EquipAccessorySelect},
    {ListPane::GarmentGrids,Ffx2Only::GarmentGridChooserPanel,Ffx2Only::GarmentGridChooserCallback},
    {ListPane::AbilityDresspheres,Ffx2Only::GridListPanel,Ffx2Only::AbilityDressphereChooserCallback},
};
struct PanelEntry {
    ListPane pane=ListPane::None;
    unsigned row=0,id=0,slot=0,character=0;
    Ffx2Only table=Ffx2Only::KernelGridText;
    bool menuText=false,empty=false;
};

// 0x75c420 skips heading rows 0/2/4. Native 0x1e3770 draws menu record
// 0x106d for a zero accessory. No other family can name an accessory.
inline bool equipSlot(PanelEntry& entry,unsigned count) {
    if(count!=7) return false;
    switch(entry.row) {
    case 1:
        entry.slot=1;
        entry.id=read<unsigned>(ffx2NativeAddress(Ffx2Only::EquipGrid),~0u);
        return entry.id<64;
    case 3:
        entry.slot=2;entry.table=Ffx2Only::KernelDressphereText;
        entry.id=read<unsigned>(ffx2NativeAddress(Ffx2Only::EquipDress),~0u);
        if((entry.id>>12)!=5 && entry.id>0x21) return false;
        entry.id&=0xfff;
        return entry.id>0 && entry.id<=0x21;
    case 5: case 6:
        entry.slot=entry.row-2;
        entry.id=read<unsigned>(ffx2NativeAddress(Ffx2Only::EquipAccessories)+4*(entry.row-5),~0u);
        if(!entry.id) {entry.menuText=true;entry.id=0x106d;return true;}
        entry.table=Ffx2Only::KernelAccessoryText;
        return (entry.id>>12)==9;
    default: return false;
    }
}

inline bool panelEntry(uintptr_t panel,PanelEntry& entry) {
    for(const auto& site:PanelSites) {
        if(panel!=ffx2NativeAddress(site.panel)) continue;
        if(read<uintptr_t>(panel+0x3c)!=ffx2NativeAddress(site.select)) return false;
        entry.pane=site.pane;
        break;
    }
    if(entry.pane==ListPane::None || !ffx2MainStory() ||
       !activePanel(read<uint8_t>(panel+4,1),read<uint8_t>(panel+5),read<uint8_t>(panel+6,5))) return false;
    const auto cursor=read<int16_t>(panel+8,-1),count=read<int16_t>(panel+0x1e,0);
    if(cursor<0 || cursor>=count) return false;
    entry.row=static_cast<unsigned>(cursor);
    if(entry.pane!=ListPane::GarmentGrids) {
        entry.character=read<unsigned>(ffx2NativeAddress(Ffx2Only::MenuCharacter),~0u);
        if(entry.character>0x16) return false;
    }
    switch(entry.pane) {
    case ListPane::Equip: return equipSlot(entry,count);
    case ListPane::EquipAccessory:
        // 0x1e52ed adds one Remove row after up to 128 sorted inventory IDs.
        if(count>129 || read<int16_t>(panel+0xe,0)!=count) return false;
        if(cursor==count-1) {entry.menuText=true;entry.id=0x1071;return true;}
        entry.table=Ffx2Only::KernelAccessoryText;
        entry.id=0x9000u|read<uint8_t>(ffx2NativeAddress(Ffx2Only::EquipAccessoryIds)+cursor,0xff);
        return entry.id!=0x90ff;
    case ListPane::EquipGrid: case ListPane::GarmentGrids:
        if(count>64) return false;
        entry.id=read<uint8_t>(ffx2NativeAddress(Ffx2Only::GarmentGridChooserIds)+cursor,0xff);
        return entry.id<64;
    case ListPane::AbilityDresspheres:
        if(count>static_cast<int>(PanelIdBytes) || entry.row>=read<unsigned>(ffx2NativeAddress(Ffx2Only::PanelIdCount))) return false;
        entry.id=read<uint8_t>(ffx2NativeAddress(Ffx2Only::PanelIds)+cursor,0xff);
        entry.table=Ffx2Only::KernelDressphereText;
        return entry.id<=0x21;
    case ListPane::EquipDress: return true; // Typed node read by the shared grid parser.
    default: return false;
    }
}
}
