#include "ffx2_table_text.hpp"
#include "ffx2_encoded_copy.hpp"
#include "ffx2_config.hpp"
#include "x2_boot.hpp"
#include "runtime.hpp"
#include "profile.hpp"
#include <algorithm>
#include <cstring>

namespace ffx {
// Copy a terminated encoded string without reading past its terminator. Control
// parameters may contain NUL; this copies their widths without decoding text.
unsigned captureFfx2Encoded(uintptr_t source,std::uint8_t* bytes,unsigned capacity,unsigned* battleValues) {
    if(battleValues) *battleValues=0;
    if(!source || !bytes || source>UINTPTR_MAX-capacity) return 0;
    // Refuse an incomplete string; retain the known item label.
    return ffx2copy::copyEncoded(bytes,capacity,ffx2copy::End::String,
        [source](unsigned offset,uint8_t& value) {return copy(source+offset,&value,1);},
        [battleValues](uint8_t code,uint8_t parameter,uint8_t*,unsigned) {
            if(battleValues && code==0x12 && parameter>=0x30 && parameter<=0x31)
                *battleValues|=1u<<(parameter-0x30);
            return ffx2copy::KeepToken;
        });
}
unsigned captureFfx2Encoded(uintptr_t source,std::uint8_t* bytes,unsigned capacity) {
    return captureFfx2Encoded(source,bytes,capacity,nullptr);
}

namespace {
// Return bytes copied, including NUL, or zero for an incomplete string.
unsigned copyTerminated(uintptr_t source,std::uint8_t* bytes,unsigned capacity) {
    if(!source || !bytes || source>UINTPTR_MAX-capacity) return 0;
    for(unsigned at=0;at<capacity;++at) {
        if(!copy(source+at,bytes+at,1)) return 0;
        if(!bytes[at]) return at+1;
    }
    return 0;
}
}

unsigned captureFfx2Charset(std::uint8_t* bytes,unsigned capacity,CharsetExtent extent) {
    const auto source=read<uintptr_t>(address(0)+ffx2Rva(Ffx2Only::Charset),0);
    if(extent==CharsetExtent::Terminated) return copyTerminated(source,bytes,capacity);
    // Menu decoding excludes loader padding and rejects embedded NUL.
    return capacity==ffx2menu::EnglishCharsetBytes && source && bytes && copy(source,bytes,capacity)?capacity:0;
}

bool copyUtf8Bytes(uintptr_t source,char* bytes,unsigned capacity,unsigned& length,bool allowEmpty) {
    const unsigned size=copyTerminated(source,reinterpret_cast<std::uint8_t*>(bytes),capacity);
    if(!size) return false;
    length=size-1;
    return allowEmpty || length!=0;
}

namespace {
// Validate the loaded range before an owner reads any record fields.
bool tableRecord(uintptr_t table,unsigned id,unsigned requiredBytes,bool lm,
    uintptr_t& record,uintptr_t& strings) {
    if(!table || table>UINTPTR_MAX-ffx2menu::TextHeaderBytes) return false;
    std::uint8_t header[ffx2menu::TextHeaderBytes]{};
    if(!copy(table,header,0xc)) return false;
    std::uint32_t count=0;std::memcpy(&count,header,sizeof count);
    if(!count || count>ffx2menu::MaxTextRanges || !copy(table+0xc,header+0xc,count*20)) return false;
    const unsigned minimumStride=lm?2u:8u;
    ffx2menu::TextRange range;std::uint32_t offset=0;
    if(!ffx2menu::findTextRange(header,0xc+count*20,id,range,minimumStride) ||
        !ffx2menu::textRecordOffset(range,id,offset,minimumStride) ||
        requiredBytes>range.stride) return false;
    if(lm && (range.last>0xfff || range.records<0xc+count*20 ||
        (range.last-range.first+1)*range.stride>range.strings)) return false;
    const auto end=std::uint64_t{table}+range.records+range.strings;
    if(end>UINTPTR_MAX || std::uint64_t{table}+offset+requiredBytes>end) return false;
    record=table+offset;strings=static_cast<uintptr_t>(end);return true;
}

unsigned captureTableField(uintptr_t table,unsigned id,unsigned field,bool lm,
    std::uint8_t* out,unsigned capacity) {
    uintptr_t record=0,strings=0;
    // Keep the main-story eight-byte read and its failure boundary intact.
    std::uint8_t fields[LmCommandHelp+2]{};
    const unsigned bytes=lm?field+2:8;
    if(field>sizeof fields-2 || bytes>sizeof fields || !tableRecord(table,id,bytes,lm,record,strings) ||
        !copy(record,fields,bytes)) return 0;
    const unsigned offset=fields[field]|(unsigned{fields[field+1]}<<8);
    if(strings>UINTPTR_MAX-offset) return 0;
    return captureFfx2Encoded(strings+offset,out,capacity);
}
}

bool ffx2TableRecord(uintptr_t table,unsigned id,unsigned requiredBytes,uintptr_t& record,uintptr_t& strings) {
    return tableRecord(table,id,requiredBytes,false,record,strings);
}

unsigned captureFfx2TableText(uintptr_t table,unsigned id,unsigned field,std::uint8_t* out,unsigned capacity) {
    if(field>6) return 0;
    return captureTableField(table,id,field,false,out,capacity);
}

unsigned captureFfx2ShortLabel(uintptr_t table,unsigned id,std::uint8_t* out,unsigned capacity) {
    return captureTableField(table,id,0,true,out,capacity);
}
#if FFX2_EXPERIMENTAL_NAVIGATION || FFX2_EXPERIMENTAL_LISTS
namespace {
// 0x603960 indexes the loaded table array at 0xdf6388.
uintptr_t lmTable(unsigned tableIndex) {
    const auto module=address(0);
    const auto rva=ffx2Rva(Ffx2Only::LmTables);
    if(module>UINTPTR_MAX-rva) return 0;
    const auto tableArray=module+rva;
    if(tableIndex>(UINTPTR_MAX-tableArray)/sizeof(uintptr_t)) return 0;
    return read<uintptr_t>(tableArray+tableIndex*sizeof(uintptr_t),0);
}
}

unsigned captureFfx2LmText(std::uint16_t id,unsigned field,std::uint8_t* out,unsigned capacity) {
    const unsigned tableIndex=id>>12;
    // The word at +4 is a parameter on items and commands. Only resolve
    // verified string fields, even when another word fits in the record.
    const bool effect=tableIndex==5 || tableIndex==6 || tableIndex==7;
    // Player +4 is the Status row 1 description (0x579310).
    if(tableIndex>10 || !(field==0 || (field==4 && (effect || tableIndex==0 || tableIndex==9)) ||
        (field==8 && (effect || tableIndex==2)) ||
        (tableIndex==3 && (field==LmCommandSecondLabel || field==LmCommandHelp)))) return 0;
    return captureTableField(lmTable(tableIndex),id&0x0fff,field,true,out,capacity);
}

bool ffx2LmRecordWord(unsigned tableIndex,unsigned id,unsigned offset,std::uint16_t& value) {
    uintptr_t record=0,strings=0;
    return offset<=ffx2menu::MaxTextStride-2 && tableRecord(lmTable(tableIndex),id,offset+2,true,record,strings) &&
        copy(record+offset,&value,sizeof value);
}
#endif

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

unsigned ffx2RosterId(uintptr_t rows,unsigned index) {
    const auto record=read<uintptr_t>(rows+4*index);
    return record>=0x10000?read<uint8_t>(record,0xff):0xff;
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

namespace {
unsigned captureFfx2BankEntry(unsigned bankOffset,unsigned index,unsigned language,
    std::uint8_t* out,unsigned capacity) {
    const auto bank=read<uintptr_t>(address(0)+ffx2Rva(Ffx2Only::TextBanks));
    if(!bank || bank>UINTPTR_MAX-bankOffset) return 0;
    const auto table=read<uintptr_t>(bank+bankOffset);
    const auto first=table?read<uint16_t>(table):0;
    if(index>=static_cast<unsigned>(first)/4) return 0;
    const auto entryOffset=index*4+language*2;
    if(table>UINTPTR_MAX-entryOffset-sizeof(std::uint16_t)) return 0;
    const auto offset=read<uint16_t>(table+entryOffset);
    if(offset<first || table>UINTPTR_MAX-offset) return 0;
    return captureFfx2Encoded(table+offset,out,capacity);
}
}

unsigned captureFfx2BankText(unsigned bankOffset,unsigned index,std::uint8_t* out,unsigned capacity) {
    return captureFfx2BankEntry(bankOffset,index,0,out,capacity);
}

unsigned captureFfx2AreaText(unsigned area,std::uint8_t* out,unsigned capacity) {
    std::uint32_t flags=0;
    if(!copy(address(0)+ffx2Rva(Ffx2Only::FieldLanguageFlags),&flags,sizeof flags)) return 0;
    return captureFfx2BankEntry(0x2c,area,(flags>>3)&1u,out,capacity);
}

// HD chooses the device at 0x10dc54, keyboard layout at 0x10cdd4, and
// controller action +14 at 0x10cbd1.
bool captureFfx2Icon(std::uint8_t token,ffx2text::FieldIconNames& icons) {
    if(token==ffx2text::DirectionIcon) {
        for(const auto direction:ffx2text::DirectionTokens) if(!captureFfx2Icon(direction,icons)) return false;
        return true;
    }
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

bool captureFfx2Icons(const std::uint8_t* text,unsigned length,ffx2text::FieldIconNames& icons) {
    bool complete=true;
    for(unsigned at=0;at<length && text[at];) {
        const unsigned code=text[at];
        if(code==0x0b && at+1<length && !captureFfx2Icon(text[at+1],icons)) complete=false;
        // Token widths follow ffx2text::decode.
        at+=code>=0x30 || code==1 || code==2 || code==3 || code==5?1:code==4 && at+1<length && text[at+1]<=0x2f?3:2;
    }
    return complete;
}

bool parseFfx2Charset(const std::array<std::uint8_t,ffx2menu::EnglishCharsetBytes>& bytes,unsigned size,ffx2text::Charset& out) {
    out={};
    return size==ffx2menu::EnglishCharsetBytes && std::find(bytes.begin(),bytes.end(),0)==bytes.end() &&
        ffx2text::parseCharset(bytes.data(),size,out) && out.glyphs.size()==ffx2menu::EnglishCharsetGlyphs;
}
}
