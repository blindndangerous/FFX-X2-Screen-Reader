#include "ffx2_table_text.hpp"
#include "ffx2_config.hpp"
#include "x2_boot.hpp"
#include "runtime.hpp"
#include "profile.hpp"
#include <algorithm>
#include <cstring>

namespace ffx {
// The range header and the record are copied from the loaded table, then the
// string by its terminator.
unsigned captureFfx2TableText(uintptr_t table,unsigned id,unsigned field,std::uint8_t* out,unsigned capacity) {
    if(!table || field>6) return 0;
    std::uint8_t header[ffx2menu::TextHeaderBytes]{};
    if(!copy(table,header,0xc)) return 0;
    std::uint32_t count=0;std::memcpy(&count,header,sizeof count);
    if(!count || count>ffx2menu::MaxTextRanges || !copy(table+0xc,header+0xc,count*20)) return 0;
    ffx2menu::TextRange range;std::uint32_t record=0;
    if(!ffx2menu::findTextRange(header,0xc+count*20,id,range) || !ffx2menu::textRecordOffset(range,id,record)) return 0;
    std::uint8_t fields[8]{};
    if(!copy(table+record,fields,sizeof fields)) return 0;
    const unsigned offset=fields[field]|(unsigned{fields[field+1]}<<8);
    return captureFfx2Encoded(table+ffx2menu::textStringsOffset(range)+offset,out,capacity);
}

uintptr_t ffx2MenuTextTable(unsigned space) {
    constexpr unsigned SpaceEntryBytes=12;
    const auto entry=address(0)+ffx2Rva(Ffx2Only::MenuTextSpaces)+space*SpaceEntryBytes;
    if(read<std::uint8_t>(entry,1)!=0) return 0;
    return read<uintptr_t>(entry+8,0);
}

bool parseFfx2Charset(const std::array<std::uint8_t,ffx2menu::EnglishCharsetBytes>& bytes,unsigned size,ffx2text::Charset& out) {
    out={};
    return size==ffx2menu::EnglishCharsetBytes && std::find(bytes.begin(),bytes.end(),0)==bytes.end() &&
        ffx2text::parseCharset(bytes.data(),size,out) && out.glyphs.size()==ffx2menu::EnglishCharsetGlyphs;
}
}
