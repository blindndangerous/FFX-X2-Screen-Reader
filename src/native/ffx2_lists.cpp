#include "ffx2_lists.hpp"
#include "ffx2_config.hpp"
#include "field_menu_speech.hpp"
#include <utility>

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
    // The first record is the block header. 0x378d57 sets the row count to 16.
    case ListPane::Dresspheres: return {5,16,16};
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
        out.id=word(row,0);out.quantity=row[3];out.available=row[2]!=0;out.hasQuantity=true;
    } else if(pane==ListPane::Dresspheres || pane==ListPane::Abilities) {
        if(size<ListRowBytes) return false;
        out.id=dword(row,4);out.available=row[0]==1;
        if(pane==ListPane::Dresspheres && ((out.id>>12)==3 || (out.id>>12)==8)) {
            out.hasProgress=true;out.mastered=row[2]==1;
            out.learning=row[3]==1 && !out.mastered;
            out.currentAp=dword(row,8);out.maxAp=dword(row,12);
        }
    } else return false;
    const auto text=kernelTextFor(out.id);
    if(pane==ListPane::Items) return text==KernelText::Items;
    return text==KernelText::Abilities || text==KernelText::Dresspheres || text==KernelText::AutoAbilities;
}

KernelText kernelTextFor(unsigned id) {
    if(id>0xffff) return KernelText::None;
    switch(id>>12) {
    case 2: return KernelText::Items;
    case 3: return KernelText::Abilities;
    case 5: return (id&0xfff)<=0x21?KernelText::Dresspheres:KernelText::None;
    case 8: return KernelText::AutoAbilities;
    default: return KernelText::None;
    }
}

bool panelRow(const std::uint8_t* panel,std::size_t size,const std::uint8_t* ids,unsigned idCount,PanelRow& out) {
    out={};
    if(!panel || size<PanelBytes || !ids) return false;
    const int cursor=static_cast<std::int16_t>(word(panel,8)),count=static_cast<std::int16_t>(word(panel,0x1e));
    if(cursor<0 || cursor>=count) return false;
    // 0x1f30d7..0x1f30f1: kind 0 lists end in three action rows.
    if(word(panel,0xe)==0 && cursor>=count-3) {out.actionText=0x108b+cursor-count;return true;}
    if(static_cast<unsigned>(cursor)>=idCount || cursor>=static_cast<int>(PanelIdBytes)) return false;
    out.id=ids[cursor];return true;
}

bool dressphereTextId(unsigned id,unsigned current,const std::uint8_t* remap,std::size_t size,unsigned& textId,bool equipment) {
    textId=0;
    // 0x1e5920: ids 0xc..0x1b name a character (table 0x1e5998, 3 = the
    // menu's character); every other id uses the menu's character.
    constexpr std::uint8_t Owner[]={0,3,0,0,0,0,1,1,1,2,2,2,1,2,1,2,3,0,1,2};
    const auto slot=(id|0x5000u)-0x500cu;
    // The Equip/Abilities helper 0x1e59b0 has four more entries.
    unsigned character=slot<(equipment?sizeof Owner:16u)?Owner[slot]:3u;
    if(character==3) character=current;
    // 0x20c250 folds characters 3..8 onto classes 0..2; 0x210450 remaps
    // only classes 0..2 through the word table (0x21deb5).
    character&=0xff;
    const unsigned cls=character>=3 && character<=8?(character-3)/2:character;
    id&=0xfff;
    if(cls<=2) {
        const std::size_t at=(std::size_t{id}*3+cls)*2;
        if(!remap || at+2>size) return false;
        id=word(remap,at)&0xfff;
    }
    if(id>0x21) return false;
    textId=0x5000|id;return true;
}

bool listShouldSpeak(ListPane pane,unsigned phaseBefore,unsigned phaseAfter,bool sameEntry) {
    const auto input=listLayout(pane).inputPhase;
    return input && phaseAfter==input && (phaseBefore!=input || !sameEntry);
}

ffx2text::MenuSpeech listSpeech(const std::string& nameUtf8,bool hasQuantity,unsigned quantity,const std::string& helpUtf8,bool mpCost,
    bool hasProgress,unsigned currentAp,unsigned maxAp,bool mastered,const wchar_t* slot,bool unavailable,bool learning) {
    auto heading=fieldListSpeech(ffx2text::menuLine(nameUtf8),
        hasQuantity,quantity,mpCost,hasProgress,currentAp,maxAp,mastered,slot,unavailable,learning);
    if(heading.empty()) return {};
    return {std::move(heading),ffx2text::menuLine(helpUtf8)};
}
}
