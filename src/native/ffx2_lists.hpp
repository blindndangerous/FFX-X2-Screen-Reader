#pragma once
// FFX-2 Items and Abilities list panes: pure helpers for the experimental
// list reader (ffx2_list_reader.cpp). All layouts are static evidence,
// UNVERIFIED in game; see Docs/ffx2-addresses.md (Native submenu investigation).
#include "ffx2_menu_snapshot.hpp"
#include <array>
#include <cstddef>
#include <cstdint>
#include <string>

namespace ffx::ffx2menu {
// Items: use list (mode 0), input phase 0x37e100, rows 0x11b8e00.
// Dresspheres: the Abilities menu's dressphere pane, input phase 0x377190,
// rows 0x11ba210 in 17-entry blocks per character. Abilities: the ability
// list of the chosen dressphere, input phase 0x376ea0, rows 0x11bc400.
enum class ListPane : std::uint32_t {None,Items,Dresspheres,Abilities};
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

struct ListEntry {unsigned id=0,quantity=0;bool available=false,hasQuantity=false;};
// Items rows are 4 bytes: word id, byte quantity +2, byte available +3.
// Dressphere and ability rows are 16 bytes: byte available +0, dword id +4.
bool parseListEntry(ListPane,const std::uint8_t* row,std::size_t size,ListEntry&);

// Kernel text table of an id (0x79b2a0 dispatches on id >> 12): items 2
// (0x61de70), abilities 3 (0x61dfc0), dresspheres 5 (0x61de90, only ids up
// to 0x21). 0 for any other kind.
enum class KernelText : unsigned {None,Items,Abilities,Dresspheres};
KernelText kernelTextFor(unsigned id);

// Speak when the call ends in the input phase, and it began elsewhere (entry
// or return from a sub-pane) or the focused entry changed.
bool listShouldSpeak(ListPane,unsigned phaseBefore,unsigned phaseAfter,bool sameEntry);

// Owned capture of one focused entry.
struct ListSnapshot {
    std::uint32_t pane=0,quantity=0,hasQuantity=0,nameBytes=0,helpBytes=0,charsetBytes=0;
    std::array<std::uint8_t,EnglishCharsetBytes> charset{};
    std::array<std::uint8_t,64> name{};
    std::array<std::uint8_t,256> help{};
};

// "Potion, 12. Restores 200 HP." Name only when the help is empty (the game
// clears the help line for an entry it greys out). Silent without a name.
std::wstring listSpeech(const std::string& name,bool hasQuantity,unsigned quantity,const std::string& help);
}
// ffx2_list_reader.cpp: false unless built with FFX2_EXPERIMENTAL_LISTS=1 and
// the FFX-2 profile matched every list input phase prologue.
namespace ffx { bool installFfx2Lists(); }
