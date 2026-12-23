#pragma once
// Text lookups shared by the FFX-2 menu readers. Menu text (menu_txt.bin, read
// through the text spaces by 0x21e3a0) and the kernel item, ability and
// dressphere tables (0x61e3a0, the same lookup) share one layout: dword range
// count at +0, 20-byte ranges from +0xc, records holding word name and help
// offsets. Static evidence, UNVERIFIED in game; see Docs/ffx2-addresses.md.
#include "ffx2_menu_snapshot.hpp"
#include "ffx2_text.hpp"
#include <array>
#include <cstdint>

namespace ffx {
// Native-owner captures. Menu tables use the file extent; field tables end at NUL.
enum class CharsetExtent { EnglishFile, Terminated };
unsigned captureFfx2Charset(std::uint8_t* bytes,unsigned capacity,CharsetExtent extent);
inline unsigned captureFfx2Charset(std::array<std::uint8_t,ffx2menu::EnglishCharsetBytes>& bytes) {
    return captureFfx2Charset(bytes.data(),static_cast<unsigned>(bytes.size()),CharsetExtent::EnglishFile);
}
unsigned captureFfx2Encoded(uintptr_t source,std::uint8_t* bytes,unsigned capacity);
// Report referenced battle-window variables while copying control parameters.
unsigned captureFfx2Encoded(uintptr_t source,std::uint8_t* bytes,unsigned capacity,unsigned* battleValues);
bool copyUtf8Bytes(uintptr_t source,char* bytes,unsigned capacity,unsigned& length,bool allowEmpty=false);
// Native owner only. Resolve a bounded kernel-table record and its string base.
bool ffx2TableRecord(uintptr_t table,unsigned id,unsigned requiredBytes,uintptr_t& record,uintptr_t& strings);
// Native owner only. Copies the encoded name (ffx2menu::TextNameField) or help
// (ffx2menu::TextHelpField) of `id` from a loaded table. 0 when the table, its
// range or the string is unreadable, or the id is outside every range (the
// game falls back to the first range; this refuses it instead).
unsigned captureFfx2TableText(uintptr_t table,unsigned id,unsigned field,std::uint8_t* out,unsigned capacity);
// Single-label records can have only a two-byte string offset.
unsigned captureFfx2ShortLabel(uintptr_t table,unsigned id,std::uint8_t* out,unsigned capacity);
unsigned ffx2RosterId(uintptr_t rows,unsigned index);
// Last Mission command record byte offsets (static table evidence).
inline constexpr unsigned LmCommandName=0x00;
inline constexpr unsigned LmCommandSecondLabel=0x08;
inline constexpr unsigned LmCommandHelp=0x10;
// Last Mission IDs encode the table in the high nibble and record in the low
// twelve bits. Native owner only; copies the selected field from the loaded LM table.
unsigned captureFfx2LmText(std::uint16_t id,unsigned field,std::uint8_t* out,unsigned capacity);
// Native owner only. Copies word `offset` of record `id` in LM table
// `tableIndex` (0x603960).
bool ffx2LmRecordWord(unsigned tableIndex,unsigned id,unsigned offset,std::uint16_t& value);
// Native field text getters 0x20c470 and 0x399fd0. Copy the selected record.
unsigned captureFfx2CharacterName(unsigned index,std::uint8_t* out,unsigned capacity);
unsigned captureFfx2BankText(unsigned bankOffset,unsigned index,std::uint8_t* out,unsigned capacity);
unsigned captureFfx2AreaText(unsigned area,std::uint8_t* out,unsigned capacity);
// Read the signed type for one node from resource block 9 (0x1eb2a0).
bool ffx2GridNodeType(unsigned grid,unsigned node,std::int16_t& type);
// Native owner only. The loaded table of menu text space `space` (entries of
// 12 bytes at MenuTextSpaces: byte busy +0, table +8; 0x21d7c0). 0 while the
// space is busy or empty.
uintptr_t ffx2MenuTextTable(unsigned space);
// Native owner only. Copies the bound key or pad label for icon token 0b `token`
// into `icons` once. True for tokens without a button action; the decoder
// then speaks nothing for them.
bool captureFfx2Icon(std::uint8_t token,ffx2text::FieldIconNames& icons);
// Native owner only. Captures the label of every icon token in encoded `text`.
// Returns false if a bound button label was unavailable.
bool captureFfx2Icons(const std::uint8_t* text,unsigned length,ffx2text::FieldIconNames& icons);
// Preparation worker only. Parses an owned charset capture; false unless it
// is the complete English table (310 bytes, 192 glyphs, no NUL).
bool parseFfx2Charset(const std::array<std::uint8_t,ffx2menu::EnglishCharsetBytes>& bytes,unsigned size,ffx2text::Charset& out);
}
