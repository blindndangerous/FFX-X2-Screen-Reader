// FFX-2 Items and Abilities list reader (EXPERIMENTAL, static evidence only).
// Hooks three list input phases and speaks the focused entry when the pane
// opens, when it returns from a sub-pane and when the focus moves: the kernel
// name, the quantity for items, then the help line the game shows for that
// entry (0x37eb30, 0x377b80 and 0x3777e0 pass the same id to 0x3943d0).
// Also hooks the selection callbacks of two panel lists, the Garment Grids
// dressphere list (0x1f30d0) and the Dresspheres menu (0x75e6b0), and speaks
// the dressphere name and help, or a Garment Grids action row. The Garment
// Grids node panel has no selection callback, so the shared per-panel update
// 0x1f0870 is wrapped for that one panel: it speaks the node's dressphere or
// "Empty" when the panel activates, the node moves or the node changes.
// Built only with FFX2_EXPERIMENTAL_LISTS=1 until a live test confirms the
// windows, rows and phases. See Docs/ffx2-addresses.md (Native submenu
// investigation).
#include "ffx2_lists.hpp"
#include "ffx2_menu_speech.hpp"
#include "ffx2_celsius_map.hpp"
#include "ffx2_grid_question.hpp"
#include "message_speech.hpp"
#include "field_menu_speech.hpp"
#include "ffx2_equipment_reader.hpp"
#include "ffx2_config.hpp"
#include "ffx2_submenus.hpp"
#include "ffx2_table_text.hpp"
#include "x2_boot.hpp"
#include "speech_domains.hpp"
#include "events.hpp"
#include "log_capture.hpp"
#include "profile.hpp"
#include "runtime.hpp"
#include <cstring>
#if FFX2_EXPERIMENTAL_LISTS
#include "ffx2_status_panels.hpp"
#include "ffx2_lm_menu.hpp"
#endif

namespace ffx {
#if FFX2_EXPERIMENTAL_LISTS
namespace {
constexpr auto ffx2Address=ffx2NativeAddress;
using ffx2menu::ListEntry;
using ffx2menu::ListPane;
using ffx2menu::ListSnapshot;
FieldMenuFocus listFocus;
constexpr unsigned PhaseOffset=0x28,BlockRows=17,DressBlockCount=32,MenuTextSpace=1;

struct PaneSite {ListPane pane;Ffx2Only input,window,rows;};
constexpr PaneSite Sites[]={
    {ListPane::Items,Ffx2Only::ItemsInput,Ffx2Only::ItemsWindow,Ffx2Only::ItemRows},
    {ListPane::Dresspheres,Ffx2Only::DressphereListInput,Ffx2Only::DressphereListWindow,Ffx2Only::DressphereRows},
    {ListPane::Abilities,Ffx2Only::AbilityListInput,Ffx2Only::AbilityListWindow,Ffx2Only::AbilityRows},
};
const PaneSite& siteFor(ListPane pane) {
    for(const auto& site:Sites) if(site.pane==pane) return site;
    return Sites[0];
}
std::uint32_t readPhase(uintptr_t window) {return read<std::uint32_t>(window+PhaseOffset,0xffffffffu);}

// The dressphere pane's rows start at block [0xd62e78 + 2 * character] * 17
// (0x377baa..0x377bc0).
bool rowBlock(ListPane pane,unsigned& first) {
    first=0;
    if(pane!=ListPane::Dresspheres) return true;
    const auto character=read<std::int8_t>(ffx2Address(Ffx2Only::AbilityCharacter),-1);
    // 0x378eb0..0x378ecf searches all 32 entries, including specials.
    if(character<0 || static_cast<unsigned>(character)>=DressBlockCount) return false;
    const auto block=read<std::uint8_t>(ffx2Address(Ffx2Only::CharacterBlocks)+2u*static_cast<unsigned>(character),0xff);
    if(block>=DressBlockCount) return false;
    first=block*BlockRows;return true;
}

// These modes share the input callback. Key Items opens a second window over
// the primary list. Each alternate row array is cleared as 256 four-byte rows.
struct ItemModeSite {unsigned mode,family;Ffx2Only owner,rows;};
constexpr ItemModeSite ItemModes[]={
    {2,9,Ffx2Only::ItemsWindow,Ffx2Only::AccessoryRows},
    {4,3,Ffx2Only::ItemsWindow,Ffx2Only::FieldAbilityRows},
    {6,7,Ffx2Only::KeyItemWindow,Ffx2Only::KeyItemRows},
};
bool alternateItem(unsigned mode,uintptr_t window,unsigned index,ListEntry& entry) {
    for(const auto& site:ItemModes) {
        if(site.mode!=mode) continue;
        if(index>=256 || read<uintptr_t>(ffx2Address(site.owner),0)!=window) return false;
        std::uint8_t row[4];
        if(!copy(ffx2Address(site.rows)+4*index,row,sizeof row)) return false;
        const unsigned id=row[0]+256u*row[1];
        if((id>>12)!=site.family || (mode==6 && !row[3])) return false;
        // 0x37f810 draws accessory stock. 0x37fa6a draws nonzero MP cost.
        // Key items only draw a name; the help callback checks their +3 flag.
        entry.id=id;entry.quantity=row[3];entry.available=mode!=2 || row[3]!=0;
        entry.hasQuantity=mode==2 || (mode==4 && row[3]!=0);
        return true;
    }
    return false;
}

// The focused entry of the claimed window, paired with its help refresh.
bool readEntry(ListPane pane,uintptr_t window,ListEntry& entry,unsigned& row) {
    const auto& site=siteFor(pane);
    if(!window || !ffx2MainStory()) return false;
    const bool primary=read<uintptr_t>(ffx2Address(site.window),0)==window;
    if(!primary && (pane!=ListPane::Items || read<uintptr_t>(ffx2Address(Ffx2Only::KeyItemWindow),0)!=window)) return false;
    std::uint8_t bytes[ffx2menu::ListWindowBytes]{};
    if(!copy(window,bytes,sizeof bytes)) return false;
    std::uint32_t inactive=0;std::memcpy(&inactive,bytes+0x84,sizeof inactive);
    if(pane==ListPane::Items && inactive==1) return false;
    unsigned index=0,first=0;
    if(!ffx2menu::listRowIndex(pane,bytes,sizeof bytes,index) || !rowBlock(pane,first)) return false;
    row=first+index;
    if(pane==ListPane::Items && bytes[0x46]) return alternateItem(bytes[0x46],window,index,entry);
    if(!primary) return false;
    const auto stride=ffx2menu::listLayout(pane).stride;
    std::uint8_t data[ffx2menu::ListRowBytes]{};
    if(!copy(ffx2Address(site.rows)+row*stride,data,stride)) return false;
    // 0x377bd3 suppresses the ability and its help when byte zero is clear.
    // The cursor is still on a slot. Discard its hidden ID and AP entirely.
    if(pane==ListPane::Dresspheres && !data[0]) {entry={};return true;}
    return ffx2menu::parseListEntry(pane,data,stride,entry) && (pane==ListPane::Items || entry.available);
}

Ffx2Only textTable(unsigned id) {
    if((id>>12)==9) return Ffx2Only::KernelAccessoryText;
    if((id>>12)==7) return Ffx2Only::KernelKeyItemText;
    switch(ffx2menu::kernelTextFor(id)) {
    case ffx2menu::KernelText::Abilities: return Ffx2Only::KernelAbilityText;
    case ffx2menu::KernelText::Dresspheres: return Ffx2Only::KernelDressphereText;
    case ffx2menu::KernelText::AutoAbilities: return Ffx2Only::KernelAutoAbilityText;
    default: return Ffx2Only::KernelItemText;
    }
}

void prepareList(const speechq::Header& source,const std::wstring& owned) {
    auto header=source;
    ListSnapshot s;
    if(!speechq::ownedSnapshot(header,owned,s)) {
        GridCaptureFailure failure;
        if(!speechq::ownedSnapshot(header,owned,failure)) return;
        if(failure.question) recordLog("FFX-2 grid question unavailable: layout=%u cursor=%d",failure.id,failure.cursor);
        else recordLog("FFX-2 grid edit help unavailable: grid=%u node=%d",failure.id,failure.cursor);
        return;
    }
    if(s.rowTicket) {
        if(s.rowTicket!=listFocus.revision.load()) return;
        header.ticketSource=&listFocus.revision;header.ticket=s.rowTicket;
    }
    // A modal can retire a prepared grid row before the output worker plays it.
    if(!currentGridRow(s.gridTicket,header)) return;
    if(s.nameBytes>s.name.size() || s.helpBytes>s.help.size() || s.gridNameBytes>s.gridName.size()) return;
    ffx2text::Charset charset;
    // Empty nodes can speak without a charset when they carry no grid heading or help.
    const bool gridNode=s.pane==static_cast<std::uint32_t>(ListPane::GridNode);
    const bool empty=gridNode && !s.nameBytes;
    if((!empty || s.gridNameBytes || s.helpBytes) && !parseFfx2Charset(s.charset,s.charsetBytes,charset)) return;
    if(s.pane==static_cast<unsigned>(ListPane::GridQuestion)) {
        prepareGridQuestion(s,charset,header);return;
    }
    const bool helpOnly=s.pane==static_cast<unsigned>(ListPane::NodeHelp);
    auto speakHelp=[&] {
        if(s.focusTicket!=gridHelpVisit.load()) return;
        header.ticketSource=&gridHelpVisit;header.ticket=s.focusTicket;
        emitControlHelp(ffx2text::menuLine(ffx2text::decode(s.help.data(),s.helpBytes,charset,s.icons)),header);
    };
    if(helpOnly) {speakHelp();return;}
    ffx2text::MenuSpeech speech;
    if(gridNode) {
        const auto heading=wideFromUtf8(ffx2text::decode(s.gridName.data(),s.gridNameBytes,charset));
        const auto node=empty?std::wstring(L"Empty"):wideFromUtf8(ffx2text::decode(s.name.data(),s.nameBytes,charset));
        speech.headline=join({heading,node,s.cannotPlace?L"Cannot place a dressphere.":L""},L". ");
    } else if(s.pane==static_cast<unsigned>(ListPane::LearningPopup)) {
        const std::array<std::string,2> values{"",ffx2text::decode(s.name.data(),s.nameBytes,charset)};
        speech.headline=ffx2text::menuLine(ffx2text::decode(s.help.data(),s.helpBytes,charset,s.icons,&values));
    } else if(s.pane==static_cast<unsigned>(ListPane::LastMission) && s.id==0x9047) {
        speech.headline=L"Unavailable";
    } else if(s.pane==static_cast<unsigned>(ListPane::LastMission) && s.id==lm::ConfirmPrompt) {
        speech.headline=join({ffx2text::menuLine(ffx2text::decode(s.help.data(),s.helpBytes,charset)),
            wideFromUtf8(ffx2text::decode(s.name.data(),s.nameBytes,charset))},L" ");
    } else if(s.empty && s.pane==static_cast<unsigned>(ListPane::LastMission)) {
        speech.headline=L"Empty";
    } else if(s.empty && s.pane==static_cast<unsigned>(ListPane::Dresspheres)) {
        speech.headline=L"Empty slot";
    } else if(s.empty && s.pane==static_cast<unsigned>(ListPane::Items)) {
        speech.headline=L"No accessories.";
    } else {
        if(s.slot>=std::size(ffx2menu::EquipSlots)) return;
        std::wstring abilitySlot;
        if(s.pane==static_cast<unsigned>(ListPane::CreatureAbility)) {
            if(s.row>=16) return;
            abilitySlot=(s.row<8?L"Ability ":L"Auto-ability ")+std::to_wstring(s.row%8+1);
        }
        speech=ffx2menu::listSpeech(s.empty?"Empty":ffx2text::decode(s.name.data(),s.nameBytes,charset),
            s.hasQuantity!=0,s.quantity,ffx2text::decode(s.help.data(),s.helpBytes,charset,s.icons),s.mpCost!=0,
            s.hasProgress!=0,s.currentAp,s.maxAp,s.mastered!=0,
            abilitySlot.empty()?ffx2menu::EquipSlots[s.slot]:abilitySlot.c_str(),s.unavailable!=0,s.learning!=0);
        ffx2menu::appendStatus(speech,s,charset);
    }
    if(s.pages && s.pane==static_cast<unsigned>(ListPane::LastMission))
        speech.headline=L"Page "+std::to_wstring(s.page)+L" of "+std::to_wstring(s.pages)+L". "+speech.headline;
    recordLog("FFX-2 list pane=%u row=%u id=%u",s.pane,s.row,s.id);
    // Both reported entry echoes arrived 33 ms apart. Only coalesce consecutive
    // opening observations of the same row, window and rendered contents.
    struct Opening {unsigned epoch=0,pane=0,visit=0,row=0,id=0;uintptr_t window=0;ULONGLONG at=0;ffx2text::MenuSpeech line;};
    static Opening previous; // preparation worker
    if(s.openingRow && previous.epoch==header.generation && previous.window==s.window &&
       previous.pane==s.pane && previous.visit==s.visit && previous.row==s.row && previous.id==s.id &&
       header.queuedAt-previous.at<=50 && previous.line.headline==speech.headline &&
       previous.line.description==speech.description) return;
    if(ffx2menu::emitFocus(speech,s.automatic,header,"ffx2-list")) {
        if(s.openingRow) previous={header.generation,s.pane,s.visit,s.row,s.id,s.window,header.queuedAt,std::move(speech)};
        else previous={};
        if(gridNode && s.helpBytes) speakHelp();
    }
}

// Name, then the help line when wanted, then the charset; silent without a name.
bool submitRow(ListSnapshot& s,unsigned epoch) {
    s.charsetBytes=captureFfx2Charset(s.charset);
    if(!s.charsetBytes || !ffx2menu::captureFocus(speechq::Ffx2ListDomain,s,epoch)) return false;
    if(s.rowTicket) listFocus.visit={s.window,epoch};
    return true;
}
void captureText(ListSnapshot& s,uintptr_t table,unsigned id,bool help,unsigned epoch) {
    if(s.pane==static_cast<unsigned>(ListPane::GridList) || s.pane==static_cast<unsigned>(ListPane::GarmentGrids)) {
        s.gridTicket=gridRowTicket(s.window);
        if(!s.gridTicket) return;
    }
    if(s.empty) {submitRow(s,epoch);return;}
    s.nameBytes=captureFfx2TableText(table,id,ffx2menu::TextNameField,s.name.data(),static_cast<unsigned>(s.name.size()));
    if(s.nameBytes<2) return;
    if(help) s.helpBytes=captureFfx2TableText(table,id,ffx2menu::TextHelpField,s.help.data(),static_cast<unsigned>(s.help.size()));
    captureFfx2Icons(s.help.data(),s.helpBytes,s.icons);
    submitRow(s,epoch);
}

// Phase 7 selects template 0x107a and binds the name to bank 0, slot 1 (12 31).
// Phase 9 actually opens the message. +0x80 is zero on the refusal path.
void learningPopup(Event& e) {
    const auto window=e.args[0];
    ListEntry entry;unsigned row=0;
    if(!readEntry(ListPane::Dresspheres,window,entry,row) || !entry.hasProgress || entry.mastered ||
       read<unsigned>(window+0x80)!=1) {listFocus.leave(window);return;}
    if(!listFocus.changed(window,e.epoch,e.arrival,row,entry.id,static_cast<unsigned>(ListPane::LearningPopup))) return;
    ListSnapshot s{};s.pane=static_cast<unsigned>(ListPane::LearningPopup);s.window=window;s.row=row;s.id=entry.id;
    unsigned values=0;
    s.helpBytes=captureFfx2Encoded(read<uintptr_t>(window+0x24),s.help.data(),static_cast<unsigned>(s.help.size()),&values);
    if(!s.helpBytes || values!=(1u<<1)) return;
    s.rowTicket=listFocus.revision.load();
    captureText(s,read<uintptr_t>(ffx2Address(textTable(entry.id))),entry.id,false,e.epoch);
}
bool emptyAccessories(Event& e) {
    const auto window=e.args[0];
    if(!window || window>UINTPTR_MAX-ffx2menu::ListWindowBytes || !ffx2MainStory() ||
       read<uintptr_t>(ffx2Address(Ffx2Only::ItemsWindow))!=window || read<uint8_t>(window+0x46)!=2 ||
       read<unsigned>(window+0x84,1)) return false;
    // +0x98 is capacity (0x21db2a), including unused 0xff slots. Only
    // populated rows increment the counter at 0x37d5aa. The bar owns no focus.
    const auto capacity=read<unsigned>(window+0x98,~0u);
    if(capacity && (capacity!=128 || read<unsigned>(ffx2Address(Ffx2Only::AccessoryCount),~0u)!=0)) return false;
    if(!listFocus.changed(window,e.epoch,e.arrival,0,0,static_cast<unsigned>(ListPane::Items))) return true;
    ListSnapshot s{};s.pane=static_cast<unsigned>(ListPane::Items);s.empty=1;
    s.window=window;s.rowTicket=listFocus.revision.load();
    submitRow(s,e.epoch);
    return true;
}
template<ListPane Pane> void listBefore(Event& e) {
    ListEntry entry;unsigned row=0;
    const bool ok=readEntry(Pane,e.args[0],entry,row);
    e.before[0]=static_cast<intptr_t>(readPhase(e.args[0]));
    e.before[1]=ok;
    e.before[2]=static_cast<intptr_t>(row);
    e.before[3]=static_cast<intptr_t>(entry.id);
}
template<ListPane Pane> void listAfter(Event& e) {
    const auto phase=readPhase(e.args[0]);
    const auto input=ffx2menu::listLayout(Pane).inputPhase;
    const auto beforePhase=static_cast<unsigned>(e.before[0]);
    static unsigned visit=0; // Native input owner, one counter per pane.
    ListEntry entry;unsigned row=0;
    if constexpr(Pane==ListPane::Dresspheres) {
        if(phase==10) {learningPopup(e);return;}
    }
    if(phase!=input || !readEntry(Pane,e.args[0],entry,row)) {
        if constexpr(Pane==ListPane::Items) {
            if(phase==input && emptyAccessories(e)) return;
        }
        listFocus.leave(e.args[0]);
        if(beforePhase==input && e.before[1]) ++visit;
        return;
    }
    const bool same=e.before[1] && static_cast<unsigned>(e.before[2])==row && static_cast<unsigned>(e.before[3])==entry.id;
    // 0x37888f..0x3788a2 clamps current AP to the word-sized cost.
    const auto state=(std::uint64_t{static_cast<unsigned>(Pane)}<<40) |
        (std::uint64_t{entry.learning}<<33) | (std::uint64_t{entry.mastered}<<32) |
        (std::uint64_t{entry.currentAp}<<16) | (entry.hasProgress?entry.maxAp:entry.quantity);
    const bool changed=listFocus.changed(e.args[0],e.epoch,e.arrival,row,entry.id,state);
    if(!changed && !ffx2menu::listShouldSpeak(Pane,beforePhase,phase,same)) return;
    ListSnapshot s{};
    s.pane=static_cast<std::uint32_t>(Pane);s.quantity=entry.quantity;s.hasQuantity=entry.hasQuantity;
    s.window=e.args[0];s.row=row;s.id=entry.id;
    s.visit=visit;s.rowTicket=listFocus.revision.load();
    s.openingRow=beforePhase!=input || !e.before[1];
    if constexpr(Pane==ListPane::Dresspheres) {
        if(!entry.available) {s.empty=true;submitRow(s,e.epoch);return;}
    }
    s.learning=entry.learning;
    s.hasProgress=entry.hasProgress;s.currentAp=entry.currentAp;s.maxAp=entry.maxAp;s.mastered=entry.mastered;
    s.mpCost=Pane==ListPane::Items && (entry.id>>12)==3 && read<std::uint8_t>(e.args[0]+0x46,0)==4;
    // An entry the game greys out gets no help line (0x37eb80, 0x377820).
    captureText(s,read<uintptr_t>(ffx2Address(textTable(entry.id)),0),entry.id,entry.available,e.epoch);
}

// The dressphere text id 0x1e5920 would show for a byte id and the menu character.
bool dressphereText(unsigned id,unsigned& textId,bool equipment=false) {
    std::uint8_t remap[ffx2menu::DressphereRemapBytes]{};
    const auto character=read<std::uint32_t>(ffx2Address(Ffx2Only::MenuCharacter),0xffffffffu);
    return copy(ffx2Address(Ffx2Only::DressphereTextRemap),remap,sizeof remap) &&
        ffx2menu::dressphereTextId(id,character,remap,sizeof remap,textId,equipment);
}

// Panel lists speak from the selection callback's return: the game called it
// because the cursor moved or the panel activated, and it read the same id.
template<ListPane Pane,Ffx2Only Panel> void panelAfter(Event& e) {
    const auto panel=e.args[0];
    if(panel!=ffx2Address(Panel) || !ffx2MainStory()) return;
    retireGridRow(panel);
    std::uint8_t bytes[ffx2menu::PanelBytes]{},ids[ffx2menu::PanelIdBytes]{};
    const auto count=read<std::uint32_t>(ffx2Address(Ffx2Only::PanelIdCount),0xffffffffu);
    ffx2menu::PanelRow row;
    if(count>sizeof ids || !copy(panel,bytes,sizeof bytes) || !copy(ffx2Address(Ffx2Only::PanelIds),ids,sizeof ids) ||
        !ffx2menu::panelRow(bytes,sizeof bytes,ids,count,row)) return;
    ListSnapshot s{};s.pane=static_cast<std::uint32_t>(Pane);s.window=panel;
    // Action rows show their menu text as the help line (0x1f30fa); speak it once.
    if(row.actionText) {captureText(s,ffx2MenuTextTable(MenuTextSpace),row.actionText,false,e.epoch);return;}
    unsigned textId=0;
    if(dressphereText(row.id,textId))
        captureText(s,read<uintptr_t>(ffx2Address(Ffx2Only::KernelDressphereText),0),textId,true,e.epoch);
}

// Node panel bytes and the 32 node bytes of its grid (+0xe), parsed by the
// same owner as the offline fixture (0x1eb9e0 reads one byte per node).
bool readNode(uintptr_t panel,ffx2menu::GridSelection& node,unsigned& active) {
    std::uint8_t bytes[ffx2menu::PanelBytes]{},nodes[32]{};
    if(!copy(panel,bytes,sizeof bytes)) return false;
    active=ffx2menu::activePanel(bytes[4],bytes[5],bytes[6]);
    const unsigned grid=bytes[0xe]|(unsigned{bytes[0xf]}<<8);
    const auto table=read<uintptr_t>(ffx2Address(Ffx2Only::GridNodes),0);
    return table && grid<64 && table<=UINTPTR_MAX-(grid+1)*32 && copy(table+grid*32,nodes,sizeof nodes) &&
        ffx2menu::parseGridSelection(bytes,sizeof bytes,nodes,node);
}
intptr_t nodeKey(const ffx2menu::GridSelection& n) {return static_cast<intptr_t>((n.grid<<16)|(n.node<<8)|n.dressphere);}

// 0x1f0870 runs for every registered panel each frame; other panels leave at
// the first compare. +4 is nonzero while a panel is inactive; the update sets
// +5 on the first active frame, after calling the (null) selection callback.
void nodeBefore(Event& e) {
    if(e.args[0]!=ffx2Address(Ffx2Only::GridNodePanel) || !ffx2MainStory()) return;
    ffx2menu::GridSelection node;unsigned active=0;
    const bool ok=readNode(e.args[0],node,active);
    e.before[0]=1;e.before[1]=ok && active;e.before[2]=ok?nodeKey(node):-1;
}
void captureNodeSelection(const Event& e,const ffx2menu::GridSelection& node,ListSnapshot& s) {
    const bool gridChanged=!e.before[1] || ((static_cast<unsigned>(e.before[2])>>16)!=node.grid);
    if(gridChanged) s.gridNameBytes=captureFfx2TableText(
        read<uintptr_t>(ffx2Address(Ffx2Only::KernelGridText),0),node.grid,
        ffx2menu::TextNameField,s.gridName.data(),static_cast<unsigned>(s.gridName.size()));
    if(node.populated) {
        unsigned textId=0;
        if(dressphereText(node.dressphere,textId))
            s.nameBytes=captureFfx2TableText(read<uintptr_t>(ffx2Address(Ffx2Only::KernelDressphereText),0),
                textId,ffx2menu::TextNameField,s.name.data(),static_cast<unsigned>(s.name.size()));
        if(!s.nameBytes) return;
    }
    std::int16_t type=0;
    s.cannotPlace=ffx2GridNodeType(node.grid,node.node,type) && type!=0;
}
void nodeAfter(Event& e) {
    if(e.args[0]!=ffx2Address(Ffx2Only::GridNodePanel)) return;
    static uintptr_t announcedHelp=0; // Native panel owner, reset on each edit visit.
    static unsigned helpEpoch=0,helpVisit=0;
    static bool warned=false;
    const auto retireHelp=[] {
        if(announcedHelp) ++gridHelpVisit;
        announcedHelp=0;warned=false;
    };
    ffx2menu::GridSelection node;unsigned active=0;
    if(!e.before[0] || !ffx2MainStory() || !readNode(e.args[0],node,active) || !active) {
        retireGridRow(e.args[0]);retireHelp();return;
    }
    // 0x1f2997 promotes the node panel then changes mode 3 to 4 BEFORE
    // PanelUpdate. Use the editor's switch/place word and its own help record.
    const auto mode=read<uint8_t>(ffx2Address(Ffx2Only::GridEditMode));
    const auto action=read<uint16_t>(e.args[0]+0x1a,0xffff);
    const bool editor=mode==4 && action<=1 && read<uintptr_t>(e.args[0]+0x34)==address(0)+0x1f34f0;
    const auto help=editor?0x1095u+action:mode==3?read<uintptr_t>(ffx2Address(Ffx2Only::HelpText)):0;
    if(!help || !e.before[1] || helpEpoch!=e.epoch || helpVisit!=gridHelpVisit.load() ||
       (announcedHelp && announcedHelp!=help)) retireHelp();
    helpEpoch=e.epoch;
    helpVisit=gridHelpVisit.load();
    const bool changed=!e.before[1] || e.before[2]!=nodeKey(node);
    if(!changed && help==announcedHelp) return;
    ListSnapshot s{};
    s.gridTicket=gridRowTicket(e.args[0],changed);
    if(!s.gridTicket) return;
    if(help!=announcedHelp) {
        const auto capacity=static_cast<unsigned>(s.help.size());
        s.helpBytes=editor?captureFfx2TableText(ffx2MenuTextTable(MenuTextSpace),help,
            ffx2menu::TextHelpField,s.help.data(),capacity):captureFfx2Encoded(help,s.help.data(),capacity);
        if(s.helpBytes<2 || !captureFfx2Icons(s.help.data(),s.helpBytes,s.icons)) {
            if(!warned) speechq::captureDomain(speechq::Ffx2ListDomain,
                GridCaptureFailure{0,node.grid,static_cast<int>(node.node)},e.epoch);
            warned=true;s.helpBytes=0;
        }
        s.focusTicket=helpVisit;
    }
    if(!changed && !s.helpBytes) return;
    s.pane=static_cast<unsigned>(changed?ListPane::GridNode:ListPane::NodeHelp);
    if(changed) captureNodeSelection(e,node,s);
    if(changed && node.populated && !s.nameBytes) {
        if(!s.helpBytes) return;
        s.pane=static_cast<unsigned>(ListPane::NodeHelp);
    }
    s.charsetBytes=captureFfx2Charset(s.charset);
    if(speechq::captureDomain(speechq::Ffx2ListDomain,s,e.epoch) && s.helpBytes && s.charsetBytes) {
        announcedHelp=help;warned=false;
    }
}

// Shared command bar input 0x38ab20: Items Use/Sort/Key Items, shop Buy/Sell/Done
// and the Sell sub-bar. State +0x28 is 5 only while the bar takes Left/Right;
// each move stores the help of entry +0x4c (signed word) through 0x365a50.
// Entry i holds its label pointer at +0x5c+12*i and help pointer at +0x60+12*i;
// the word at +0x30 counts entries.
constexpr unsigned BarEntryLimit=8;
bool barWindow(uintptr_t bar) {
    return bar>=0x10000 && bar<=UINTPTR_MAX-(0x5c+12*BarEntryLimit);
}
bool submitCommand(uintptr_t bar,unsigned cursor,ListSnapshot& s,unsigned epoch) {
    const auto entry=bar+0x5c+12*cursor;
    s.pane=static_cast<unsigned>(ListPane::Bar);s.row=cursor;
    s.nameBytes=captureFfx2Encoded(read<uintptr_t>(entry),s.name.data(),static_cast<unsigned>(s.name.size()));
    if(s.nameBytes<2) return false;
    s.helpBytes=captureFfx2Encoded(read<uintptr_t>(entry+4),s.help.data(),static_cast<unsigned>(s.help.size()));
    captureFfx2Icons(s.help.data(),s.helpBytes,s.icons);
    return submitRow(s,epoch);
}
void barBefore(Event& e) {
    if(!barWindow(e.args[0])) return;
    e.before[0]=readPhase(e.args[0]);
    e.before[1]=read<std::int16_t>(e.args[0]+0x4c,-1);
    e.before[2]=read<std::uint16_t>(e.args[0]+0x30);
    e.before[3]=read<std::int8_t>(e.args[0]+0x48,-1);
}
void barAfter(Event& e) {
    const auto bar=e.args[0];
    if(!barWindow(bar) || !ffx2MainStory()) return;
    // Both callbacks run while the Sell sub-bar is open. An inactive parent
    // must neither take focus nor rearm the child on each input tick.
    static FieldMenuVisit primary,secondary;
    FieldMenuVisit* visit=nullptr;
    if(read<uintptr_t>(address(0)+ffx2menu::PrimaryBar)==bar) visit=&primary;
    else if(read<uintptr_t>(address(0)+ffx2menu::SecondaryBar)==bar) visit=&secondary;
    else return;
    const auto phase=readPhase(bar);
    const auto cursor=read<std::int16_t>(bar+0x4c,-1);
    const auto count=read<std::uint16_t>(bar+0x30,0);
    const auto state=read<std::int8_t>(bar+0x48,-1);
    if(count>BarEntryLimit || state>0 || read<uint8_t>(bar+0x41,1)) {*visit={};return;}
    const bool changed=!visit->current(bar,e.epoch,e.arrival) || e.before[0]!=static_cast<intptr_t>(phase) ||
        e.before[1]!=cursor || e.before[2]!=count || e.before[3]!=state;
    if(!commandBarFocused(phase,cursor,count,state,changed)) {
        if(changed || phase!=5) *visit={};
        return;
    }
    *visit={};
    ListSnapshot s{};
    if(submitCommand(bar,static_cast<unsigned>(cursor),s,e.epoch)) *visit={bar,e.epoch};
}

// 0x75c490 uses the same node memory as grid editing, but for the
// currently equipped grid. Require its selection callback and resource type.
bool readPanel(uintptr_t panel,ffx2menu::PanelEntry& entry) {
    if(!ffx2menu::panelEntry(panel,entry)) return false;
    if(entry.pane!=ListPane::EquipDress) return true;
    ffx2menu::GridSelection node;unsigned active=0;
    int16_t type=0;
    if(!readNode(panel,node,active) || !active ||
       node.grid!=read<unsigned>(ffx2Address(Ffx2Only::CurrentGrid),~0u) ||
       !ffx2GridNodeType(node.grid,node.node,type) || type!=0) return false;
    entry.id=node.dressphere;entry.empty=!node.populated;
    entry.table=Ffx2Only::KernelDressphereText;
    return entry.id<=0x21;
}
void panelUpdateBefore(Event& e) {
    const auto panel=e.args[0];
    if(listFocus.visit.window==panel && (!read<uint8_t>(panel+5) || read<uint8_t>(panel+4,1)))
        listFocus.leave(panel);
    if(ffx2LastMission()) {
        lm::observed={};
        if(panel>=lm::panelAt(3) && panel<=lm::panelAt(lm::Confirm))
            e.before[0]=read<uint16_t>(panel+8,0xffff);
        return;
    }
    gridQuestionUpdate(e,false);
    nodeBefore(e);
}
void dungeonAfter(Event& e) {
    const auto panel=e.args[0];
    unsigned row=0,pageRows=0,rows=0;
    const auto* binding=lm::active(panel,row,pageRows,rows);
    if(!binding) {listFocus.leave(panel);return;}
    const auto root=read<uintptr_t>(ffx2Address(Ffx2Only::LmDungeon));
    if(!root || root>UINTPTR_MAX-0x104f0) {listFocus.leave(panel);return;}
    const auto id=lm::selection(binding->number,row,e,root);
    if(!id) {
        // A stationary dynamic list makes no new lookup. Only an actual
        // cursor change or close should retire a still-current utterance.
        if(listFocus.row!=row || listFocus.state!=root || binding->number==16) listFocus.leave(panel);
        return;
    }
    const bool opening=!listFocus.visit.current(panel,e.epoch,e.arrival);
    const auto previousRow=listFocus.row;
    if(!listFocus.changed(panel,e.epoch,e.arrival,row,id,root)) return;
    ListSnapshot s{};
    s.window=panel;s.row=row;s.id=id;s.rowTicket=listFocus.revision.load();
    if(pageRows && !opening && previousRow/pageRows!=row/pageRows) {
        s.page=row/pageRows+1;s.pages=(rows+pageRows-1)/pageRows;
    }
    s.pane=static_cast<unsigned>(ListPane::LastMission);
    const auto key=static_cast<uint16_t>(id);
    if(id==lm::EmptyRow) {
        s.empty=1;
        submitRow(s,e.epoch);
        return;
    }
    if(binding->number==lm::Confirm) {
        // The prompt leads only the first row of each visit.
        s.nameBytes=captureFfx2TableText(ffx2MenuTextTable(1),0x1092+row,ffx2menu::TextNameField,s.name.data(),static_cast<unsigned>(s.name.size()));
        if(s.nameBytes<2) return;
        if(opening) s.helpBytes=captureFfx2LmText(key,0,s.help.data(),static_cast<unsigned>(s.help.size()));
        submitRow(s,e.epoch);
        return;
    }
    s.nameBytes=captureFfx2LmText(key,0,s.name.data(),static_cast<unsigned>(s.name.size()));
    if(s.nameBytes<2) return;
    // Status rows 1 to 6 draw the short +4 text of the player and worn slots.
    const bool status=binding->number==22;
    const auto field=(key>>12)==9 || (status && row>=1 && row<=6)?4u:8u;
    if(status && row==0) lm::playerStatus(root,s.lm);
    if(status && row==2 && (key>>12)==5) lm::dressRow(root,s.lm);
    s.helpBytes=captureFfx2LmText(key,field,s.help.data(),static_cast<unsigned>(s.help.size()));
    submitRow(s,e.epoch);
}
void panelUpdateAfter(Event& e) {
    if(ffx2LastMission()) {dungeonAfter(e);return;}
    gridQuestionUpdate(e,true);
    nodeAfter(e);
    const auto panel=e.args[0];
    ffx2menu::PanelEntry entry;
    if(!readPanel(panel,entry)) {
        listFocus.leave(panel);
        // The edit list submits from its nested +0x3c callback. Keep its
        // ticket until the panel stops taking input, just like node focus.
        if(panel==ffx2Address(Ffx2Only::GarmentGridChooserPanel) ||
           (panel==ffx2Address(Ffx2Only::GridListPanel) && !ffx2menu::activePanel(
            read<uint8_t>(panel+4,1),read<uint8_t>(panel+5),read<uint8_t>(panel+6,5)))) retireGridRow(panel);
        return;
    }
    const auto state=(std::uint64_t{entry.character}<<32)|static_cast<unsigned>(entry.pane);
    if(!listFocus.changed(panel,e.epoch,e.arrival,entry.row,entry.id,state)) return;
    unsigned id=entry.id;
    if(!entry.empty && entry.table==Ffx2Only::KernelDressphereText && !dressphereText(id,id,true)) return;
    ListSnapshot s{};s.pane=static_cast<unsigned>(entry.pane);s.window=panel;s.row=entry.row;s.id=id;
    s.rowTicket=listFocus.revision.load();s.slot=entry.slot;s.empty=entry.empty;
    if(!entry.empty && entry.pane!=ListPane::GarmentGrids)
        ffx2menu::captureEquipmentStatus(entry.character,s.status);
    const auto table=entry.menuText?ffx2MenuTextTable(MenuTextSpace):read<uintptr_t>(ffx2Address(entry.table),0);
    // For creatures the game can select alternate help fields. Keep their
    // names without borrowing a party member's description.
    // The Remove command also has native help (0x1e58f7, record 0x1071).
    const bool help=entry.menuText?entry.pane==ListPane::EquipAccessory:
        entry.pane==ListPane::GarmentGrids || entry.character<3;
    captureText(s,table,id,help,e.epoch);
}

// Equip and Abilities construct selector modes 1 and 2 (0x380ab0, 0x3768cb).
// Party Members uses phase 5. The other modes use phase 6.
void characterBefore(Event& e) {
    const auto phase=readPhase(e.args[0]);
    if(phase!=5 && phase!=6) listFocus.leave(e.args[0]);
}
void characterAfter(Event& e) {
    const auto window=e.args[0];
    ffx2menu::CharacterFocus focus;
    if(!ffx2menu::selectedCharacter(window,focus)) {listFocus.leave(window);return;}
    if(!listFocus.changed(window,e.epoch,e.arrival,focus.mode,focus.id,focus.position())) return;
    ListSnapshot s{};s.pane=static_cast<unsigned>(ListPane::Character);s.id=focus.id;s.window=window;
    s.row=focus.index;
    s.rowTicket=listFocus.revision.load();
    if(focus.extra) {captureText(s,ffx2MenuTextTable(MenuTextSpace),focus.id,false,e.epoch);return;}
    // 0x38647b..0x3864c4 applies opposite tests to Abilities and Creature.
    s.unavailable=(focus.mode==2 && focus.id>=3) || (focus.mode==3 && focus.id<3);
    if(focus.mode==3) {
        if(!ffx2menu::captureCreatureStatus(focus.id,s.status)) return;
    } else if(!focus.hideDetail) ffx2menu::captureVitals(focus.id,s.vitals);
    s.nameBytes=captureFfx2CharacterName(focus.id,s.name.data(),static_cast<unsigned>(s.name.size()));
    if(s.nameBytes>=2) submitRow(s,e.epoch);
}

void creatureBefore(Event& e) {
    if(readPhase(e.args[0])!=4) listFocus.leave(e.args[0]);
}
void creatureAfter(Event& e) {
    const auto window=e.args[0];
    ffx2menu::CreatureAbility focus;
    if(!ffx2menu::creatureAbility(window,focus)) {listFocus.leave(window);return;}
    const auto state=focus.character*2+static_cast<unsigned>(focus.unavailable);
    if(!listFocus.changed(window,e.epoch,e.arrival,focus.row,focus.id,state)) return;
    ListSnapshot s{};s.pane=static_cast<unsigned>(ListPane::CreatureAbility);s.id=focus.id;
    s.window=window;s.row=focus.row;s.unavailable=focus.unavailable;s.empty=focus.id==0xff;
    s.rowTicket=listFocus.revision.load();
    captureText(s,ffx2menu::statusAbilityTable(focus.id),focus.id,true,e.epoch);
}

bool listsInstalled=false;
template<Handler reader> constexpr Handler guarded=installedHandler<listsInstalled,reader>;
struct ListHook {Ffx2Only input;const std::uint8_t* prologue;std::size_t size;Handler before,after;};
// Each prologue ends in the call to the input getter 0x37b250.
constexpr std::uint8_t ItemsPrologue[]={0x55,0x8b,0xec,0x83,0xec,0x08,0x53,0x56,0x57,0xe8};
constexpr std::uint8_t DressphereListPrologue[]={0x55,0x8b,0xec,0x51,0x53,0x56,0x57,0xe8};
constexpr std::uint8_t AbilityListPrologue[]={0x55,0x8b,0xec,0x53,0x56,0xe8};
// The selection callbacks load the panel argument first.
constexpr std::uint8_t GridListPrologue[]={0x55,0x8b,0xec,0x8b,0x4d,0x08,0x56};
constexpr std::uint8_t DressphereMenuPrologue[]={0x55,0x8b,0xec,0x56,0x8b,0x75,0x08};
constexpr std::uint8_t PanelUpdatePrologue[]={0x55,0x8b,0xec,0x83,0xec,0x08,0x53,0x8b,0x5d,0x08,0x56};
// 0x38ab20 ends in the call to the input getter 0x37b250.
constexpr std::uint8_t BarPrologue[]={0x55,0x8b,0xec,0x56,0x57,0xe8};
constexpr std::uint8_t CharacterPrologue[]={0x55,0x8b,0xec,0x51,0xe8};
constexpr std::uint8_t CreaturePrologue[]={0x55,0x8b,0xec,0xe8,0xe8,0xf2,0xda,0xff};
const ListHook Hooks[]={
    {Ffx2Only::ItemsInput,ItemsPrologue,sizeof ItemsPrologue,guarded<listBefore<ListPane::Items>>,guarded<listAfter<ListPane::Items>>},
    {Ffx2Only::DressphereListInput,DressphereListPrologue,sizeof DressphereListPrologue,
        guarded<listBefore<ListPane::Dresspheres>>,guarded<listAfter<ListPane::Dresspheres>>},
    {Ffx2Only::AbilityListInput,AbilityListPrologue,sizeof AbilityListPrologue,
        guarded<listBefore<ListPane::Abilities>>,guarded<listAfter<ListPane::Abilities>>},
    {Ffx2Only::GridListSelect,GridListPrologue,sizeof GridListPrologue,
        nullptr,guarded<panelAfter<ListPane::GridList,Ffx2Only::GridListPanel>>},
    {Ffx2Only::DressphereMenuSelect,DressphereMenuPrologue,sizeof DressphereMenuPrologue,
        nullptr,guarded<panelAfter<ListPane::DressphereMenu,Ffx2Only::DressphereMenuPanel>>},
    {Ffx2Only::PanelUpdate,PanelUpdatePrologue,sizeof PanelUpdatePrologue,guarded<panelUpdateBefore>,guarded<panelUpdateAfter>},
    {Ffx2Only::BarInput,BarPrologue,sizeof BarPrologue,guarded<barBefore>,guarded<barAfter>},
    {Ffx2Only::CharacterSelectInput,CharacterPrologue,sizeof CharacterPrologue,guarded<characterBefore>,guarded<characterAfter>},
    {Ffx2Only::CreatureStatusInput,CreaturePrologue,sizeof CreaturePrologue,guarded<creatureBefore>,guarded<creatureAfter>},
};
}
#endif

bool installFfx2Lists() {
#if FFX2_EXPERIMENTAL_LISTS
    if(nativeProfile!=NativeProfile::Ffx2) return false;
    for(const auto& hook:Hooks) {
        std::uint8_t actual[16]{};
        const auto rva=ffx2Rva(hook.input);
        if(!copy(address(0)+rva,actual,hook.size) || std::memcmp(actual,hook.prologue,hook.size)) {
            recordLog("FFX-2 list hooks refused: prologue mismatch at rva=%x",rva);return false;
        }
    }
    for(const auto& hook:Hooks) {
        const auto rva=ffx2Rva(hook.input);
        if(!hookAddress(address(0)+rva,ffx2HookId(rva),hook.before,hook.after)) return false;
    }
    speechq::registerDomain(speechq::Ffx2ListDomain,prepareList,nullptr);
    listsInstalled=true;
    uint8_t message[6];lm::messageSignature(message);
    if(!lm::listen(Ffx2Only::LmMessage,message)) recordLog("FFX-2 Last Mission exit listener unavailable");
    if(!lm::listen(Ffx2Only::LmObjectText,lm::ObjectCode)) recordLog("FFX-2 Last Mission inventory listener unavailable");
    if(!lm::listen(Ffx2Only::LmLookup,lm::LookupCode)) recordLog("FFX-2 Last Mission command listener unavailable");
    if(!celsius::installMap()) recordLog("FFX-2 Mission Select reader unavailable");
    return true;
#else
    return false;
#endif
}
}
