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

// HD chooses the device at 0x10dc54, keyboard layout at 0x10cdd4, and
// controller action +14 at 0x10cbd1.
bool captureFfx2Icon(std::uint8_t token,ffx2text::FieldIconNames& icons) {
    const int action=ffx2text::fieldIconAction(token);
    if(action<0 || icons[action][0]) return true; // The decoder rejects unknown artwork.
    unsigned device=0;
    uint8_t layout=0;
    const auto config=read<uintptr_t>(address(0)+ffx2Rva(Ffx2Only::InputConfig),0);
    if(!config || !copy(address(0)+ffx2Rva(Ffx2Only::IconDevice),&device,sizeof device) ||
       !copy(address(0)+ffx2Rva(Ffx2Only::BindingLayout),&layout,sizeof layout)) return false;
    const unsigned offset=(layout?0x2e8:0x1a4)+4*(action+(device?14:0));
    if(config>UINTPTR_MAX-offset) return false;
    const auto binding=read<unsigned>(config+offset,128);
    if(binding>=128) return false;
    const auto table=address(0)+ffx2Rva(device?Ffx2Only::PadNames:Ffx2Only::KeyNames);
    const auto source=read<uintptr_t>(table+4*binding,0);
    auto& label=icons[action];
    if(!source || source>UINTPTR_MAX-label.size()) return false;
    for(unsigned i=0;i<label.size();++i) {
        if(!copy(source+i,&label[i],1)) break;
        if(!label[i]) return label[0]!=0;
    }
    label.fill(0);
    return false;
}

bool ffx2KeyboardUsesLabel(const char* label) {
    uint8_t layout=0;
    const auto config=read<uintptr_t>(address(0)+ffx2Rva(Ffx2Only::InputConfig),0);
    if(!config || !label || !*label || !copy(address(0)+ffx2Rva(Ffx2Only::BindingLayout),&layout,sizeof layout)) return false;
    const auto table=address(0)+ffx2Rva(Ffx2Only::KeyNames);
    for(unsigned action=0;action<14;++action) {
        const unsigned offset=(layout?0x2e8:0x1a4)+4*action;
        if(config>UINTPTR_MAX-offset) return false;
        const auto binding=read<unsigned>(config+offset,128);
        if(binding>=128) continue;
        const auto source=read<uintptr_t>(table+4*binding,0);
        if(!source) continue;
        unsigned i=0;
        for(char c=0;label[i] && copy(source+i,&c,1) && c==label[i];++i) {}
        char end=1;
        if(!label[i] && copy(source+i,&end,1) && !end) return true;
    }
    return false;
}

void captureFfx2Icons(const std::uint8_t* text,unsigned length,ffx2text::FieldIconNames& icons) {
    for(unsigned at=0;at<length && text[at];) {
        const unsigned code=text[at];
        if(code==0x0b && at+1<length) captureFfx2Icon(text[at+1],icons);
        // Token widths follow ffx2text::decode.
        at+=code>=0x30 || code==1 || code==2 || code==3 || code==5?1:code==4 && at+1<length && text[at+1]<=0x2f?3:2;
    }
}

bool parseFfx2Charset(const std::array<std::uint8_t,ffx2menu::EnglishCharsetBytes>& bytes,unsigned size,ffx2text::Charset& out) {
    out={};
    return size==ffx2menu::EnglishCharsetBytes && std::find(bytes.begin(),bytes.end(),0)==bytes.end() &&
        ffx2text::parseCharset(bytes.data(),size,out) && out.glyphs.size()==ffx2menu::EnglishCharsetGlyphs;
}
}
