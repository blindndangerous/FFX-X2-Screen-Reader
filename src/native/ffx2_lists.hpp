#pragma once
// FFX-2 Items and Abilities list panes: pure helpers for the experimental
// list reader (ffx2_list_reader.cpp). All layouts are static evidence,
// UNVERIFIED in game; see Docs/ffx2-addresses.md (Native submenu investigation).
#include "ffx2_menu_snapshot.hpp"
#include "ffx2_text.hpp"
#include <array>
#include <cstddef>
#include <cstdint>
#include <string>

namespace ffx::ffx2menu {
// Items: use list (mode 0), input phase 0x37e100, rows 0x11b8e00.
// Dresspheres: the Abilities menu's wide ability pane, input phase 0x377190,
// rows 0xdba210 in 17-entry blocks per dressphere. Abilities: the ability
// list of the chosen dressphere, input phase 0x376ea0, rows 0x11bc400.
enum class ListPane : std::uint32_t {None,Items,Dresspheres,Abilities,GridList,DressphereMenu,GridNode,Bar,GarmentGrids,AbilityDresspheres,Character,GridQuestion,NodeHelp,Equip,EquipGrid,EquipDress,EquipAccessory,LearningPopup,CreatureAbility,LastMission};
struct ListLayout {unsigned inputPhase=0,stride=0,maxRows=0;};
ListLayout listLayout(ListPane);

// Bytes of the list window the help refreshes read (0x37eb30, 0x377b80,
// 0x3777e0): column byte +0x45 (count) and +0x48 (focus, negative = no
// focus), row word +0x4c, column bases +0x5c, row count dword +0x98.
constexpr unsigned ListWindowBytes=0x9c,ListRowBytes=16;
// The focused row index exactly as the game's help refresh computes it.
// False when the list is empty, nothing is focused, or the row is outside
// the count or the pane's known row array.
bool listRowIndex(ListPane,const std::uint8_t* window,std::size_t size,unsigned& index);

struct ListEntry {unsigned id=0,quantity=0,currentAp=0,maxAp=0;bool available=false,hasQuantity=false,hasProgress=false,mastered=false,learning=false;};
// Items rows are 4 bytes: word id, byte available +2, byte quantity +3.
// Wide rows are 16 bytes: visible +0, Master +2, learning +3, dword id +4,
// and AP current/max dwords +8/+12 (the latter only used on pane 2).
bool parseListEntry(ListPane,const std::uint8_t* row,std::size_t size,ListEntry&);

// Kernel text table of an id (0x79b2a0 dispatches on id >> 12): items 2
// (0x61de70), abilities 3 (0x61dfc0), dresspheres 5 (0x61de90, ids through
// 0x21), auto abilities 8 (0x61de30). Pane parsing narrows these families.
enum class KernelText : unsigned {None,Items,Abilities,Dresspheres,AutoAbilities};
KernelText kernelTextFor(unsigned id);

// Panel lists of the shared panel framework, read from the panel's selection
// callback (+0x3c), which 0x1ee590 calls when the signed cursor +8 changes and
// 0x1f0870 calls once when the panel activates. Garment Grids dressphere list:
// panel 0x16c9b80, callback 0x1f30d0. Dresspheres menu: panel 0x16c9a00,
// callback 0x75e6b0. Both index the sorted byte id list 0x9f4fc4.
constexpr unsigned PanelBytes=0x20,PanelIdBytes=0x68,DressphereRemapBytes=0x22*3*2;
// +6 becomes 5 on close and 6 on removal. +4/+5 can still look focused
// during the final PanelUpdate (0x1edc0c, 0x1edc4c).
inline bool activePanel(unsigned covered,unsigned activated,unsigned phase) {
    return !covered && activated && phase<5;
}
// actionText is the menu text id of a kind 0 list's action rows (0x1088..
// 0x108a, text space 1); otherwise id is the focused byte dressphere id.
struct PanelRow {unsigned id=0,actionText=0;};
// Panel bytes: cursor +8, kind +0xe, count +0x1e (constructor 0x1e5470).
// False when the cursor is outside the count or the id list.
bool panelRow(const std::uint8_t* panel,std::size_t size,const std::uint8_t* ids,unsigned idCount,PanelRow&);
// The dressphere text id the help helper 0x1e5920 resolves for a list id:
// 0x5000 plus the id remapped for the owning character class (0x21de90).
// False when the remapped id is outside the dressphere table (above 0x21).
bool dressphereTextId(unsigned id,unsigned menuCharacter,const std::uint8_t* remap,std::size_t size,unsigned& textId,bool equipment=false);

// Speak when the call ends in the input phase, and it began elsewhere (entry
// or return from a sub-pane) or the focused entry changed.
bool listShouldSpeak(ListPane,unsigned phaseBefore,unsigned phaseAfter,bool sameEntry);

// Owned capture of one focused entry.
struct StatusPanel {
    bool visible=false;
    std::array<std::uint8_t,8> stats{};
    struct Ability {unsigned length=0;std::array<std::uint8_t,40> name{};};
    std::array<Ability,16> abilities{};
};
// Last Mission player node: +0x10 level, HP, max HP, MP, max MP, EXP; stats
// are the 0x600f60 totals in the 0x9048 label order. toNext is -1 at level 99.
// The worn dress line keeps its name only on Overall Status (visible).
struct LmStatus {
    bool visible=false;
    std::int32_t level=0,hp=0,maxHp=0,mp=0,maxMp=0,experience=0,toNext=-1;
    std::array<std::int16_t,6> stats{};
    std::array<std::uint8_t,40> dress{};
    unsigned dressBytes=0;
    std::int32_t dressLevel=0,dressHp=0,dressMaxHp=0;
};
struct ListSnapshot {
    bool automatic=false;
    std::uint32_t pane=0,quantity=0,hasQuantity=0,nameBytes=0,helpBytes=0,charsetBytes=0;
    std::uint32_t openingRow=0,visit=0,row=0,id=0;
    uintptr_t window=0;
    std::array<std::array<std::uint8_t,40>,3> users{};
    std::array<unsigned,3> userBytes{};
    unsigned gridTicket=0,focusTicket=0,rowTicket=0;
    unsigned slot=0,unavailable=0,empty=0;
    unsigned page=0,pages=0; // Nonzero when a paged list changed page.
    std::uint32_t gridNameBytes=0,cannotPlace=0,mpCost=0;
    std::uint32_t currentAp=0,maxAp=0,hasProgress=0,mastered=0,learning=0;
    std::array<std::uint8_t,EnglishCharsetBytes> charset{};
    std::array<std::uint8_t,64> name{};
    std::array<std::uint8_t,64> gridName{};
    std::array<std::uint8_t,512> help{}; // Longest US dungeon description is 417 bytes.
    ffx2text::FieldIconNames icons{};
#if FFX2_EXPERIMENTAL_LISTS
    StatusVitals vitals;
    StatusPanel status;
    LmStatus lm;
#endif
};

// "Potion, 12. Restores 200 HP." Name only when the help is empty (the game
// clears the help line for an entry it greys out). Silent without a name.
ffx2text::MenuSpeech listSpeech(const std::string& name,bool hasQuantity,unsigned quantity,const std::string& help,bool mpCost=false,
    bool hasProgress=false,unsigned currentAp=0,unsigned maxAp=0,bool mastered=false,
    const wchar_t* slot=nullptr,bool unavailable=false,bool learning=false);
}
// ffx2_list_reader.cpp: false unless built with FFX2_EXPERIMENTAL_LISTS=1 and
// the FFX-2 profile matched every list input phase and panel callback prologue.
namespace ffx { bool installFfx2Lists(); }
