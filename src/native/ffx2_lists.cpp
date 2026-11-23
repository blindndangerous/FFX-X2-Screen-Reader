#include "ffx2_lists.hpp"
#include "ffx2_config.hpp"

namespace ffx::ffx2menu {
namespace {
unsigned word(const std::uint8_t* b,std::size_t at) {return b[at]|(unsigned{b[at+1]}<<8);}
std::uint32_t dword(const std::uint8_t* b,std::size_t at) {return word(b,at)|(std::uint32_t{word(b,at+2)}<<16);}
}

ListLayout listLayout(ListPane pane) {
    switch(pane) {
    // Items: phase 2 (0x37e785) and 3 (0x37e7a0) set phase 4; the row array
    // ends where the mode 2 array begins (0x11b9400).
    case ListPane::Items: return {4,4,0x180};
    // Dresspheres: phase 4 (0x3772a8) and 0x10 (0x377230) set phase 5;
    // 17 entries per character block (0x377bb9).
    case ListPane::Dresspheres: return {5,16,17};
    // Abilities: phase 4 (0x376f9e) sets phase 5. The array bound is not
    // known; 64 rows is a guard, not evidence.
    case ListPane::Abilities: return {5,16,64};
    default: return {};
    }
}

bool listRowIndex(ListPane pane,const std::uint8_t* window,std::size_t size,unsigned& index) {
    index=0;
    const auto layout=listLayout(pane);
    if(!layout.maxRows || !window || size<ListWindowBytes) return false;
    const auto focus=static_cast<std::int8_t>(window[0x48]);
    const unsigned columns=window[0x45];
    const auto row=static_cast<std::int16_t>(word(window,0x4c));
    const auto count=dword(window,0x98);
    // The game forwards help only for focus >= 0 (0x37ebec), then clamps it.
    if(focus<0 || !columns || columns>2 || row<0 || !count) return false;
    const unsigned column=static_cast<unsigned>(focus)<columns?static_cast<unsigned>(focus):columns-1;
    const std::uint64_t at=std::uint64_t{dword(window,0x5c+4*column)}+2u*static_cast<unsigned>(row);
    if(at>=count || at>=layout.maxRows) return false;
    index=static_cast<unsigned>(at);return true;
}

bool parseListEntry(ListPane pane,const std::uint8_t* row,std::size_t size,ListEntry& out) {
    out={};
    if(!row) return false;
    if(pane==ListPane::Items) {
        if(size<4) return false;
        out={word(row,0),row[2],row[3]!=0,true};
    } else if(pane==ListPane::Dresspheres || pane==ListPane::Abilities) {
        if(size<8) return false;
        out={dword(row,4),0,row[0]!=0,false};
    } else return false;
    return kernelTextFor(out.id)!=KernelText::None;
}

KernelText kernelTextFor(unsigned id) {
    if(id>0xffff) return KernelText::None;
    switch(id>>12) {
    case 2: return KernelText::Items;
    case 3: return KernelText::Abilities;
    case 5: return (id&0xfff)<=0x21?KernelText::Dresspheres:KernelText::None;
    default: return KernelText::None;
    }
}

bool listShouldSpeak(ListPane pane,unsigned phaseBefore,unsigned phaseAfter,bool sameEntry) {
    const auto input=listLayout(pane).inputPhase;
    return input && phaseAfter==input && (phaseBefore!=input || !sameEntry);
}

std::wstring listSpeech(const std::string& nameUtf8,bool hasQuantity,unsigned quantity,const std::string& helpUtf8) {
    auto speech=menuLine(nameUtf8);
    if(speech.empty()) return {};
    if(hasQuantity) speech+=L", "+std::to_wstring(quantity);
    const auto help=menuLine(helpUtf8);
    if(!help.empty()) speech+=L". "+help;
    return speech;
}
}
