#include "ffx2_table_text.hpp"
#include "ffx2_config.hpp"
#include "x2_boot.hpp"
#include "runtime.hpp"
#include "profile.hpp"
#include <algorithm>
#include <cstring>

namespace ffx {
// Validate the loaded range before an owner reads any record fields.
bool ffx2TableRecord(uintptr_t table,unsigned id,unsigned requiredBytes,uintptr_t& record,uintptr_t& strings) {
    if(!table || table>UINTPTR_MAX-ffx2menu::TextHeaderBytes) return false;
    std::uint8_t header[ffx2menu::TextHeaderBytes]{};
    if(!copy(table,header,0xc)) return false;
    std::uint32_t count=0;std::memcpy(&count,header,sizeof count);
    if(!count || count>ffx2menu::MaxTextRanges || !copy(table+0xc,header+0xc,count*20)) return false;
    ffx2menu::TextRange range;std::uint32_t offset=0;
    if(!ffx2menu::findTextRange(header,0xc+count*20,id,range) || !ffx2menu::textRecordOffset(range,id,offset) ||
        requiredBytes>range.stride) return false;
    const auto end=std::uint64_t{table}+range.records+range.strings;
    if(end>UINTPTR_MAX || std::uint64_t{table}+offset+requiredBytes>end) return false;
    record=table+offset;strings=static_cast<uintptr_t>(end);return true;
}

unsigned captureFfx2TableText(uintptr_t table,unsigned id,unsigned field,std::uint8_t* out,unsigned capacity) {
    uintptr_t record=0,strings=0;
    if(field>6 || !ffx2TableRecord(table,id,8,record,strings)) return 0;
    std::uint8_t fields[8]{};
    if(!copy(record,fields,sizeof fields)) return 0;
    const unsigned offset=fields[field]|(unsigned{fields[field+1]}<<8);
    if(strings>UINTPTR_MAX-offset) return 0;
    return captureFfx2Encoded(strings+offset,out,capacity);
}

bool ffx2GridNodeType(unsigned grid,unsigned node,std::int16_t& type) {
    if(grid>=64 || node>=32) return false;
    const auto base=address(0)+ffx2Rva(Ffx2Only::GridResources);
    if(grid>(UINTPTR_MAX-base)/4) return false;
    const auto resource=read<uintptr_t>(base+grid*4,0);
    if(!resource || resource>UINTPTR_MAX-0x24) return false;
    std::uint32_t offset=0;
    if(!copy(resource+0x24,&offset,sizeof offset) || offset>UINTPTR_MAX-resource) return false;
    const auto block=read<uintptr_t>(resource+offset,0);
    if(!block || block>UINTPTR_MAX-4-32*node-2) return false;
    const auto count=read<std::uint32_t>(block,0);
    if(count<1 || count>32 || node>=count) return false;
    return copy(block+4+32*node,&type,sizeof type);
}

uintptr_t ffx2MenuTextTable(unsigned space) {
    constexpr unsigned SpaceEntryBytes=12;
    const auto entry=address(0)+ffx2Rva(Ffx2Only::MenuTextSpaces)+space*SpaceEntryBytes;
    if(read<std::uint8_t>(entry,1)!=0) return 0;
    return read<uintptr_t>(entry+8,0);
}

unsigned captureFfx2CharacterName(unsigned index,std::uint8_t* out,unsigned capacity) {
    if(index>0x16) return 0;
    const auto selection=read<int>(address(0)+ffx2Rva(Ffx2Only::NameTableIndex),-1);
    if(selection<0 || selection>16) return 0;
    auto table=selection?read<uintptr_t>(address(0)+ffx2Rva(Ffx2Only::NameTables)+(selection-1)/2*4):0;
    if(!table) table=address(0)+ffx2Rva(Ffx2Only::CharacterNames);
    if(table>UINTPTR_MAX-index*40) return 0;
    return captureFfx2Encoded(table+index*40,out,std::min(capacity,40u));
}

unsigned captureFfx2BankText(unsigned bankOffset,unsigned index,std::uint8_t* out,unsigned capacity) {
    const auto bank=read<uintptr_t>(address(0)+ffx2Rva(Ffx2Only::TextBanks));
    if(!bank || bank>UINTPTR_MAX-bankOffset) return 0;
    const auto table=read<uintptr_t>(bank+bankOffset);
    const auto first=table?read<uint16_t>(table):0;
    if(index>=static_cast<unsigned>(first)/4 || table>UINTPTR_MAX-index*4) return 0;
    const auto offset=read<uint16_t>(table+index*4);
    if(offset<first || table>UINTPTR_MAX-offset) return 0;
    return captureFfx2Encoded(table+offset,out,capacity);
}

bool parseFfx2Charset(const std::array<std::uint8_t,ffx2menu::EnglishCharsetBytes>& bytes,unsigned size,ffx2text::Charset& out) {
    out={};
    return size==ffx2menu::EnglishCharsetBytes && std::find(bytes.begin(),bytes.end(),0)==bytes.end() &&
        ffx2text::parseCharset(bytes.data(),size,out) && out.glyphs.size()==ffx2menu::EnglishCharsetGlyphs;
}
}
