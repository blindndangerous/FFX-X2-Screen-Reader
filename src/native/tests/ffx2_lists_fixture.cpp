// FFX-2 Items and Abilities lists: pure row, entry and speech rules, then the
// experimental hooks over synthetic memory. Built twice: default (no hooks)
// and with FFX2_EXPERIMENTAL_LISTS=1. Names and help lines are synthetic
// stand-ins for the kernel tables; the charset is synthetic, never the game's.
#include "../ffx2_lists.hpp"
#include "../ffx2_config.hpp"
#include "../x2_boot.hpp"
#include "../events.hpp"
#include "../profile.hpp"
#include "../speech_domains.hpp"
#include "test_selection_details.hpp"
#include <cstdio>
#include <cstring>
#include <map>
#include <string>
#include <vector>

#ifndef FFX2_EXPERIMENTAL_LISTS
#define FFX2_EXPERIMENTAL_LISTS 0
#endif

namespace {
int checks=0,failures=0;
bool nativeOwner=true;
unsigned nativeOutputs=0,epoch=7,hooks=0;
unsigned abilityTextReads=0,autoTextReads=0;
std::map<uintptr_t,std::pair<ffx::Handler,ffx::Handler>> installed;
ffx::speechq::DomainHandler receiver=nullptr;
ffx::speechq::Header anchor{};
std::wstring packet,spoken;
bool interrupted=false;
ULONGLONG queuedAt=1000;
std::map<uintptr_t,std::vector<unsigned char>> memory;
void check(bool ok,const char* name) {++checks;if(!ok){++failures;std::fprintf(stderr,"FAIL: %s\n",name);}}
template<class T> void put(uintptr_t at,T value) {
    auto& bytes=memory[at];bytes.resize(sizeof value);std::memcpy(bytes.data(),&value,sizeof value);
}
}
namespace ffx {
uintptr_t address(unsigned rva) {return 0x400000+rva;}
unsigned generation(){return epoch;}
bool copy(uintptr_t source,void* out,size_t count) {
    check(nativeOwner,"worker never reads game memory");
    const uintptr_t autoText=0x2800000;
    const auto autoEnd=autoText+memory[autoText].size();
    if(source<autoEnd && source+count>autoText) ++autoTextReads;
    const uintptr_t abilityText=0x2100000;
    const auto abilityEnd=abilityText+memory[abilityText].size();
    if(source<abilityEnd && source+count>abilityText) ++abilityTextReads;
    for(const auto& entry:memory) if(source>=entry.first && source-entry.first<=entry.second.size() &&
        count<=entry.second.size()-(source-entry.first)) {
        std::memcpy(out,entry.second.data()+source-entry.first,count);return true;
    }
    return false;
}
bool hookAddress(uintptr_t target,unsigned,Handler before,Handler after){++hooks;installed[target]={before,after};return true;}
bool outputAt(const std::wstring&,bool,const char*,unsigned){++nativeOutputs;return true;}
void formatLogCapture(LogCapture&,char*,size_t){}
namespace speechq {
void registerDomain(unsigned domain,DomainHandler fn,DomainReset){check(domain==Ffx2ListDomain,"list worker domain");receiver=fn;}
bool captureDomain(unsigned domain,const void* data,unsigned bytes,const wchar_t*,unsigned,unsigned current) {
    check(nativeOwner,"snapshot enqueued by native owner");
    check(domain==Ffx2ListDomain,"list snapshot domain");
    packet.assign(static_cast<const wchar_t*>(data),bytes/sizeof(wchar_t));anchor.generation=current;anchor.queuedAt=queuedAt;return true;
}
bool emitOwned(std::wstring text,const Header&,const char*,bool,bool interrupt) {
    check(!nativeOwner,"speech assembled on preparation worker");spoken=std::move(text);interrupted=interrupt;return true;
}
}
}

namespace {
using namespace ffx;
using namespace ffx::ffx2menu;
// 74 one-byte glyphs then 118 two-byte glyphs: the measured 310-byte,
// 192-glyph shape. Encoded byte = 0x30 + glyph index.
const std::string Ascii=" .:,'ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789!?-()/&";
std::vector<unsigned char> charset() {
    std::vector<unsigned char> bytes(Ascii.begin(),Ascii.end());
    for(unsigned i=0;i<118;++i) {bytes.push_back(0xc3);bytes.push_back(0xa9);}
    return bytes;
}
std::vector<unsigned char> encode(const std::string& text) {
    std::vector<unsigned char> out;
    for(char c:text) {
        if(c=='\x1b') {out.push_back(0x0b);out.push_back(0x89);continue;}
        if(c=='\x1c') {out.push_back(0x0b);out.push_back(0x33);continue;}
        out.push_back(static_cast<unsigned char>(0x30+Ascii.find(c)));
    }
    out.push_back(0);return out;
}
// One-range kernel table read by 0x61e3a0, with a record stride longer than
// menu text (item records reach +0x88).
std::vector<unsigned char> kernelTable(unsigned last,unsigned stride,const std::map<unsigned,std::pair<std::string,std::string>>& entries) {
    const std::uint32_t records=0x20,strings=(last+1)*stride;
    std::vector<unsigned char> table(records+strings,0);
    const std::uint32_t header[]={1,0,0,0,last,stride,strings,records};
    std::memcpy(table.data(),header,sizeof header);
    std::vector<unsigned char> text;
    auto add=[&](const std::string& s){const auto at=static_cast<std::uint16_t>(text.size());auto e=encode(s);text.insert(text.end(),e.begin(),e.end());return at;};
    for(const auto& [id,pair]:entries) {
        const auto name=add(pair.first),help=add(pair.second);
        std::memcpy(table.data()+records+(id&0xfff)*stride,&name,2);std::memcpy(table.data()+records+(id&0xfff)*stride+4,&help,2);
    }
    table.insert(table.end(),text.begin(),text.end());
    return table;
}
uintptr_t at(Ffx2Only key) {return address(ffx2Rva(key));}
void setGridResource(unsigned grid,std::uint32_t resource) {
    std::memcpy(memory[at(Ffx2Only::GridResources)].data()+grid*4,&resource,4);
}
constexpr uintptr_t ItemsObject=0x500000,DressphereObject=0x510000,AbilityObject=0x520000;
// Item records span 0x11800 bytes, so the tables sit 1 MiB apart.
constexpr uintptr_t ItemText=0x2000000,AbilityText=0x2100000,DressphereText=0x2200000,AutoAbilityText=0x2800000;
std::vector<unsigned char> window(unsigned phase,unsigned count) {
    std::vector<unsigned char> w(0x9c,0);
    std::memcpy(w.data()+0x28,&phase,4);w[0x45]=1;std::memcpy(w.data()+0x98,&count,4);
    return w;
}
void setRow(uintptr_t object,unsigned row) {const auto r=static_cast<std::uint16_t>(row);std::memcpy(memory[object].data()+0x4c,&r,2);}
void setPhase(uintptr_t object,unsigned phase) {std::memcpy(memory[object].data()+0x28,&phase,4);}
void itemRow(unsigned index,unsigned id,unsigned quantity,bool available) {
    auto& rows=memory[at(Ffx2Only::ItemRows)];rows.resize(0x600);
    rows[index*4]=static_cast<unsigned char>(id);rows[index*4+1]=static_cast<unsigned char>(id>>8);
    rows[index*4+2]=available;rows[index*4+3]=static_cast<unsigned char>(quantity);
}
void wideRow(Ffx2Only key,std::size_t bytes,unsigned index,unsigned id,bool available) {
    auto& rows=memory[at(key)];rows.resize(bytes);
    rows[index*16]=available;std::memcpy(rows.data()+index*16+4,&id,4);
}
// Panel bytes: signed cursor +8, kind +0xe, count +0x1e.
void setPanel(Ffx2Only key,int cursor,unsigned kind,unsigned count) {
    auto& p=memory[at(key)];p.assign(PanelBytes,0);
    const auto c=static_cast<std::int16_t>(cursor);std::memcpy(p.data()+8,&c,2);
    std::memcpy(p.data()+0xe,&kind,2);std::memcpy(p.data()+0x1e,&count,2);
}
void setCursor(Ffx2Only key,int cursor) {const auto c=static_cast<std::int16_t>(cursor);std::memcpy(memory[at(key)].data()+8,&c,2);}
// Synthetic remap: every id maps to itself, except 0xd, which names a
// different dressphere per character class, and 0x20, which leaves the table.
std::vector<unsigned char> remapTable() {
    std::vector<unsigned char> remap(DressphereRemapBytes);
    for(unsigned id=0;id<0x22;++id) for(unsigned cls=0;cls<3;++cls) {
        unsigned value=0x5000|id;
        if(id==0xd) value=cls==0?0x500c:cls==1?0x501a:0x501b;
        if(id==0x20) value=0x5022;
        std::memcpy(remap.data()+(id*3+cls)*2,&value,2);
    }
    return remap;
}
constexpr uintptr_t MenuText=0x2300000,GridNodeBytes=0x2400000,GridResourceBytes=0x2500000,GridBlocks=0x2600000;
// Node panel: +4 inactive, +5 activated, node +8, grid +0xe, type 2, 32 nodes.
// Grid 1 holds Gunner, an empty node, remapped id 0xd and an id past the table.
void setupNodes() {
    memory[at(Ffx2Only::PanelUpdate)]={0x55,0x8b,0xec,0x83,0xec,0x08,0x53,0x8b,0x5d,0x08,0x56,0x80};
    auto& p=memory[at(Ffx2Only::GridNodePanel)];p.assign(PanelBytes,0);
    p[0xe]=1;p[0x18]=2;p[0x1e]=32;
    memory[GridNodeBytes].assign(96,0);
    const unsigned char nodes[]={4,0,0xd,0x30};std::memcpy(memory[GridNodeBytes].data()+32,nodes,sizeof nodes);
    memory[GridNodeBytes][64]=0xc;
    put(at(Ffx2Only::GridNodes),static_cast<std::uint32_t>(GridNodeBytes));
    memory[GridResourceBytes].assign(0x28,0);
    const std::uint32_t blockOffset=0x80;std::memcpy(memory[GridResourceBytes].data()+0x24,&blockOffset,4);
    put(GridResourceBytes+blockOffset,static_cast<std::uint32_t>(GridBlocks));
    auto& blocks=memory[GridBlocks];blocks.assign(4+32*32,0);const std::uint32_t count=32;std::memcpy(blocks.data(),&count,4);
    const std::int16_t locked=1;std::memcpy(blocks.data()+4+32*2,&locked,2);
    memory[at(Ffx2Only::GridResources)].assign(64*4,0);setGridResource(1,static_cast<std::uint32_t>(GridResourceBytes));
    put(at(Ffx2Only::KernelGridText),static_cast<std::uint32_t>(0x2700000));
    memory[0x2700000]=kernelTable(63,8,{{1,{"Floral Fallal Grid",""}},{2,{"Standard Grid",""}}});
}
void setupPanels() {
    setupNodes();
    memory[at(Ffx2Only::GridListSelect)]={0x55,0x8b,0xec,0x8b,0x4d,0x08,0x56};
    memory[at(Ffx2Only::DressphereMenuSelect)]={0x55,0x8b,0xec,0x56,0x8b,0x75,0x08};
    memory[at(Ffx2Only::PanelIds)].assign(PanelIdBytes,0);
    const unsigned char ids[]={4,5,0xc,0xd};std::memcpy(memory[at(Ffx2Only::PanelIds)].data(),ids,sizeof ids);
    put(at(Ffx2Only::PanelIdCount),4u);
    setPanel(Ffx2Only::GridListPanel,0,0,7);setPanel(Ffx2Only::DressphereMenuPanel,0,1,4);
    memory[at(Ffx2Only::DressphereTextRemap)]=remapTable();
    put(at(Ffx2Only::MenuCharacter),0u);
    // Text space 1 (entry +12): busy byte +0, table +8.
    memory[at(Ffx2Only::MenuTextSpaces)].assign(24,0);
    std::memcpy(memory[at(Ffx2Only::MenuTextSpaces)].data()+20,&MenuText,4);
    memory[MenuText]=kernelTable(0x8f,8,{{0x1088,{"Change Grid",""}},{0x1089,{"Remove",""}},{0x108a,{"Sort",""}}});
}
void setupMemory() {
    memory[at(Ffx2Only::ItemsInput)]={0x55,0x8b,0xec,0x83,0xec,0x08,0x53,0x56,0x57,0xe8};
    memory[at(Ffx2Only::DressphereListInput)]={0x55,0x8b,0xec,0x51,0x53,0x56,0x57,0xe8};
    memory[at(Ffx2Only::AbilityListInput)]={0x55,0x8b,0xec,0x53,0x56,0xe8};
    memory[at(Ffx2Only::BarInput)]={0x55,0x8b,0xec,0x56,0x57,0xe8};
    put(at(Ffx2Only::StoryMode),0u);
    put(at(Ffx2Only::LastMissionFlag),uint8_t{0});
    memory[ItemsObject]=window(4,5);put(at(Ffx2Only::ItemsWindow),static_cast<std::uint32_t>(ItemsObject));
    itemRow(0,0x2000,41,true);itemRow(2,0x2001,1,true);itemRow(4,0x2002,6,false);
    memory[DressphereObject]=window(5,3);put(at(Ffx2Only::DressphereListWindow),static_cast<std::uint32_t>(DressphereObject));
    put(at(Ffx2Only::AbilityCharacter),std::uint8_t{1});
    memory[at(Ffx2Only::CharacterBlocks)]={0,0x50,1,0x50,2,0x50};
    wideRow(Ffx2Only::DressphereRows,0x1b00,17,0x5004,true);wideRow(Ffx2Only::DressphereRows,0x1b00,19,0x5005,true);
    wideRow(Ffx2Only::DressphereRows,0x1b00,34,0x5006,true);
    memory[AbilityObject]=window(5,3);put(at(Ffx2Only::AbilityListWindow),static_cast<std::uint32_t>(AbilityObject));
    wideRow(Ffx2Only::AbilityRows,0x400,0,0x3010,true);wideRow(Ffx2Only::AbilityRows,0x400,2,0x3011,false);
    memory[ItemText]=kernelTable(0x1ff,0x8c,{{0x2000,{"Potion","Restores HP."}},{0x2001,{"Hi-Potion","Restores more HP."}},
        {0x2002,{"Phoenix Down","Revives one ally."}}});
    memory[AbilityText]=kernelTable(0x1ff,0x30,{{0x3010,{"Trigger Happy","Attack many times."}},{0x3011,{"Cheap Shot","Hits a weak point."}},
        {0x3012,{"Quarter Pounder","Hidden help."}},{0x3013,{"Scattershot","Hidden help."}}});
    memory[DressphereText]=kernelTable(0x21,0x14,{{0x5004,{"Gunner","Ranged attacks."}},{0x5005,{"Thief","Steals items."}},
        {0x5006,{"Songstress","Dances and songs."}},{0x500c,{"Floral Fallal","Yuna only."}},
        {0x501a,{"Machina Maw","Rikku only."}},{0x500d,{"Dark Knight","Unmapped id."}},{0x501b,{"Full Throttle","Paine only."}}});
    memory[AutoAbilityText]=kernelTable(0xfff,8,{{0x8018,{"Trigger Happy \x1b","Fires multiple shots."}},
        {0x8052,{"Darkproof","Protects from darkness."}}});
    put(at(Ffx2Only::KernelItemText),static_cast<std::uint32_t>(ItemText));
    put(at(Ffx2Only::KernelAbilityText),static_cast<std::uint32_t>(AbilityText));
    put(at(Ffx2Only::KernelDressphereText),static_cast<std::uint32_t>(DressphereText));
    put(at(Ffx2Only::KernelAutoAbilityText),static_cast<std::uint32_t>(AutoAbilityText));
    memory[0x600000]=charset();put(at(Ffx2Only::Charset),0x600000u);
    setupPanels();
}

void pureChecks() {
    std::vector<unsigned char> w=window(4,3);unsigned index=99;
    check(listRowIndex(ListPane::Items,w.data(),w.size(),index) && index==0,"first row");
    w[0x4c]=1;check(listRowIndex(ListPane::Items,w.data(),w.size(),index) && index==2,"row step is two entries");
    w[0x4c]=2;check(!listRowIndex(ListPane::Items,w.data(),w.size(),index),"row past the count refused");
    w[0x4c]=0;w[0x48]=0x80;check(!listRowIndex(ListPane::Items,w.data(),w.size(),index),"negative focus has no help, so no row");
    w[0x48]=1;w[0x45]=2;w[0x60]=1;check(listRowIndex(ListPane::Items,w.data(),w.size(),index) && index==1,"second column base");
    w[0x48]=5;check(listRowIndex(ListPane::Items,w.data(),w.size(),index) && index==1,"focus clamps to the last column");
    w=window(5,40);w[0x4c]=9;check(!listRowIndex(ListPane::Dresspheres,w.data(),w.size(),index),"dressphere block holds 17 rows");
    w=window(4,0);check(!listRowIndex(ListPane::Items,w.data(),w.size(),index),"empty list refused");
    check(!listRowIndex(ListPane::None,w.data(),w.size(),index),"unknown pane refused");
    const unsigned char item[]={0x01,0x20,0,7};ListEntry entry;
    check(parseListEntry(ListPane::Items,item,4,entry) && entry.id==0x2001 && entry.quantity==7 && !entry.available && entry.hasQuantity,
        "item row: id, quantity, greyed");
    const unsigned char wide[]={1,0,0,0,0x10,0x30,0,0,0,0,0,0,80,0,0,0};
    check(parseListEntry(ListPane::Abilities,wide,sizeof wide,entry) && entry.id==0x3010 && entry.available && !entry.hasQuantity,"ability row");
    const unsigned char autoAbility[]={1,0,0,0,0x52,0x80,0,0,0,0,0,0,30,0,0,0};
    check(parseListEntry(ListPane::Dresspheres,autoAbility,sizeof autoAbility,entry) && entry.id==0x8052 && entry.available && entry.hasProgress && entry.maxAp==30,
        "wide auto-ability row has pane-two progress");
    check(parseListEntry(ListPane::Abilities,autoAbility,sizeof autoAbility,entry) && !entry.hasProgress,
        "opposite wide pane accepts auto abilities without pane-two progress");
    unsigned char dressphereRow[16]={1,0,1,0,4,0x50,0,0,0,0,0,0,0x7b,0,0,0};
    check(parseListEntry(ListPane::Dresspheres,dressphereRow,sizeof dressphereRow,entry) && entry.id==0x5004 && !entry.hasProgress,
        "dressphere ids keep their existing name/help behavior without AP progress");
    check(parseListEntry(ListPane::Abilities,dressphereRow,sizeof dressphereRow,entry) && entry.id==0x5004 && !entry.hasProgress,
        "opposite pane keeps family-five dressphere names");
    check(!parseListEntry(ListPane::Items,autoAbility,sizeof autoAbility,entry),"auto-ability family is not accepted as an item");
    const unsigned char other[]={1,0,0,0,0x10,0x70,0,0,0,0,0,0,0,0,0,0};check(!parseListEntry(ListPane::Abilities,other,sizeof other,entry),"unknown text kind refused");
    check(kernelTextFor(0x5021)==KernelText::Dresspheres && kernelTextFor(0x5022)==KernelText::None,"dressphere ids end at 0x21");
    check(listShouldSpeak(ListPane::Items,2,4,true) && listShouldSpeak(ListPane::Items,3,4,true),"entry and return speak");
    check(listShouldSpeak(ListPane::Items,4,4,false) && !listShouldSpeak(ListPane::Items,4,4,true),"moves speak, idle does not");
    check(!listShouldSpeak(ListPane::Items,4,0x13,false) && !listShouldSpeak(ListPane::Abilities,4,4,false),"other phases silent");
    std::uint8_t panel[PanelBytes]{};const std::uint8_t ids[]={4,5};PanelRow row;
    panel[8]=1;panel[0x1e]=5;
    check(panelRow(panel,sizeof panel,ids,2,row) && row.id==5 && !row.actionText,"panel row reads the id list");
    panel[8]=2;check(panelRow(panel,sizeof panel,ids,2,row) && row.actionText==0x1088,"kind 0 ends in action rows");
    panel[0xe]=1;check(!panelRow(panel,sizeof panel,ids,2,row),"other kinds have no action rows");
    panel[8]=0xff;panel[9]=0xff;check(!panelRow(panel,sizeof panel,ids,2,row),"negative cursor refused");
    check(!panelRow(panel,PanelBytes-1,ids,2,row),"short panel refused");
    unsigned textId=0;
    check(dressphereTextId(4,0,nullptr,0,textId)==false,"missing remap refused");
    check(listSpeech("Potion",true,12,"Restores HP.")==L"Potion, 12. Restores HP.","item line");
    check(listSpeech("Gunner",false,0," ")==L"Gunner" && listSpeech("",true,2,"x").empty(),"empty parts left out");
}

#if FFX2_EXPERIMENTAL_LISTS
// One input-phase call of `key`'s hook: `change` runs where the game updates.
template<class F> void frame(Ffx2Only key,uintptr_t object,F change) {
    const auto& hook=installed[at(key)];
    Event e;e.epoch=epoch;e.args[0]=object;
    if(hook.first) hook.first(e);
    change();hook.second(e);
}
void drain() {
    nativeOwner=false;
    if(receiver && !packet.empty()) receiver(anchor,packet);
    packet.clear();nativeOwner=true;
}
template<class F> std::wstring say(Ffx2Only key,uintptr_t object,F change) {spoken.clear();frame(key,object,change);drain();return spoken;}
std::wstring itemMove(unsigned from,unsigned to) {
    setRow(ItemsObject,from);return say(Ffx2Only::ItemsInput,ItemsObject,[&]{setRow(ItemsObject,to);});
}

void itemChecks() {
    setPhase(ItemsObject,2);
    check(say(Ffx2Only::ItemsInput,ItemsObject,[]{setPhase(ItemsObject,4);})==L"Potion, 41. Restores HP.","opening Items speaks Potion quantity 41 from byte +3");
    queuedAt+=33;setPhase(ItemsObject,2);
    check(say(Ffx2Only::ItemsInput,ItemsObject,[]{setPhase(ItemsObject,4);}).empty(),"second opening sample at 33 ms is quiet");
    memory[ItemsObject][0x84]=1;
    check(say(Ffx2Only::ItemsInput,ItemsObject,[]{memory[ItemsObject][0x84]=0;}).empty(),
        "newly ready copy of the opening row stays quiet");
    check(say(Ffx2Only::ItemsInput,ItemsObject,[]{setPhase(ItemsObject,3);}).empty(),"leaving Items stays quiet");
    check(say(Ffx2Only::ItemsInput,ItemsObject,[]{setPhase(ItemsObject,4);})==L"Potion, 41. Restores HP.",
        "a real return speaks even inside the echo interval");
    queuedAt+=150;setPhase(ItemsObject,2);
    check(say(Ffx2Only::ItemsInput,ItemsObject,[]{setPhase(ItemsObject,4);})==L"Potion, 41. Restores HP.","later reopening speaks the same first row");
    check(nativeOutputs==0 && interrupted,"hook emits nothing itself; navigation interrupts");
    check(say(Ffx2Only::ItemsInput,ItemsObject,[]{}).empty(),"idle frame stays silent");
    check(itemMove(0,1)==L"Hi-Potion, 1. Restores more HP.","row move speaks name, quantity and help");
    check(itemMove(1,2)==L"Phoenix Down, 6","greyed item has no help line");
    setPhase(ItemsObject,3);
    check(say(Ffx2Only::ItemsInput,ItemsObject,[]{setPhase(ItemsObject,4);})==L"Phoenix Down, 6","return from a sub-pane repeats the item");
    setRow(ItemsObject,0);frame(Ffx2Only::ItemsInput,ItemsObject,[]{setRow(ItemsObject,1);});
    const auto text=memory[ItemText];memory[ItemText].assign(text.size(),0);
    drain();check(spoken==L"Hi-Potion, 1. Restores more HP.","worker uses the owned snapshot");memory[ItemText]=text;
    // Gates: each keeps the reader silent.
    setPhase(ItemsObject,0x13);check(itemMove(0,1).empty(),"confirm phase stays silent");setPhase(ItemsObject,4);
    memory[ItemsObject][0x46]=1;check(itemMove(0,1).empty(),"unbound item mode stays silent");memory[ItemsObject][0x46]=0;
    memory[ItemsObject][0x84]=1;check(itemMove(0,1).empty(),"inactive pane stays silent");memory[ItemsObject][0x84]=0;
    put(at(Ffx2Only::ItemsWindow),0x123456u);check(itemMove(0,1).empty(),"unclaimed window stays silent");
    put(at(Ffx2Only::ItemsWindow),static_cast<std::uint32_t>(ItemsObject));
    put(at(Ffx2Only::StoryMode),1u);check(itemMove(0,1).empty(),"other story mode stays silent");put(at(Ffx2Only::StoryMode),0u);
    put(at(Ffx2Only::LastMissionFlag),uint8_t{1});check(itemMove(0,1).empty(),"Last Mission item menu stays silent");
    put(at(Ffx2Only::LastMissionFlag),uint8_t{0});
    memory[ItemsObject][0x48]=0xff;check(itemMove(0,1).empty(),"no focus stays silent");memory[ItemsObject][0x48]=0;
    put(at(Ffx2Only::KernelItemText),0u);check(itemMove(0,1).empty(),"missing text table stays silent");
    put(at(Ffx2Only::KernelItemText),static_cast<std::uint32_t>(ItemText));
    put(at(Ffx2Only::Charset),0u);check(itemMove(0,1).empty(),"missing charset stays silent");put(at(Ffx2Only::Charset),0x600000u);
    check(itemMove(0,1)==L"Hi-Potion, 1. Restores more HP.","reader recovers after gates clear");
    setRow(ItemsObject,1);frame(Ffx2Only::ItemsInput,ItemsObject,[]{setRow(ItemsObject,0);});++epoch;spoken.clear();drain();
    check(spoken.empty(),"retired observation stays silent");
}

void otherItemChecks() {
    constexpr uintptr_t keyWindow=0x530000, accessoryTable=0x2900000, keyTable=0x2a00000;
    memory[accessoryTable]=kernelTable(2,0x24,{{0x9001,{"Ring","Raises defense."}}});
    memory[keyTable]=kernelTable(2,0x10,{{0x7002,{"Pass","Opens a gate."}}});
    put(address(0x9f8190),static_cast<uint32_t>(accessoryTable));
    put(address(0xa12044),static_cast<uint32_t>(keyTable));
    put(address(0x12bf518),static_cast<uint32_t>(keyWindow));
    auto enter=[](uintptr_t object) {
        setPhase(object,2);
        return say(Ffx2Only::ItemsInput,object,[=]{setPhase(object,4);});
    };
    auto& w=memory[ItemsObject];w=window(2,256);w[0x46]=2;
    auto& accessories=memory[address(0xdb9400)];accessories.assign(1024,0xff);
    auto row=[](std::vector<unsigned char>& rows,unsigned i,unsigned id,unsigned flag,unsigned value) {
        rows[i*4]=static_cast<unsigned char>(id);rows[i*4+1]=static_cast<unsigned char>(id>>8);
        rows[i*4+2]=static_cast<unsigned char>(flag);rows[i*4+3]=static_cast<unsigned char>(value);
    };
    row(accessories,0,0x9001,0,7);
    check(enter(ItemsObject)==L"Ring, 7. Raises defense.","accessory shows stock from +3 and help");
    row(accessories,255,0x9001,1,0);w[0x45]=2;w[0x48]=1;w[0x60]=1;
    check(itemMove(0,127)==L"Ring, 0","last accessory shows zero stock without help");
    check(itemMove(127,128).empty(),"accessory past table end stays silent");
    w=window(2,2);w[0x46]=4;
    auto& abilities=memory[address(0xdb9a00)];abilities.assign(8,0);
    row(abilities,0,0x3010,0,8);row(abilities,1,0x3011,1,0);
    check(enter(ItemsObject)==L"Trigger Happy, 8 MP. Attack many times.","field ability cost and help even when unaffordable");
    w[0x45]=2;w[0x60]=1;
    check(say(Ffx2Only::ItemsInput,ItemsObject,[&]{w[0x48]=1;})==L"Cheap Shot. Hits a weak point.","zero MP cost is omitted as drawn");
    row(abilities,1,0xff,1,8);
    check(enter(ItemsObject).empty(),"ability placeholder stays silent");
    row(abilities,1,0x9001,1,8);
    check(enter(ItemsObject).empty(),"wrong ability family stays silent");
    memory[keyWindow]=window(2,2);memory[keyWindow][0x46]=6;
    auto& keys=memory[address(0xdb9e00)];keys.assign(8,0);
    row(keys,0,0x7002,1,1);row(keys,1,0x7001,1,0);
    check(enter(keyWindow)==L"Pass. Opens a gate.","secondary key-item window has no quantity");
    memory[keyWindow][0x45]=2;memory[keyWindow][0x60]=1;
    check(say(Ffx2Only::ItemsInput,keyWindow,[=]{memory[keyWindow][0x48]=1;}).empty(),"undrawn key stays silent");
    w[0x46]=6;setRow(ItemsObject,0);w[0x48]=0;
    check(enter(ItemsObject).empty(),"primary window cannot claim the key item");
    memory[keyWindow][0x48]=0;memory[keyWindow][0x84]=1;
    check(enter(keyWindow).empty(),"inactive secondary window stays silent");
    memory[keyWindow][0x84]=0;
    check(say(Ffx2Only::ItemsInput,keyWindow,[=]{setPhase(keyWindow,0x16);}).empty(),"cancel suppresses retired key item");
    w=window(4,5);
}

void abilityChecks() {
    setPhase(DressphereObject,4);
    check(say(Ffx2Only::DressphereListInput,DressphereObject,[]{setPhase(DressphereObject,5);})==L"Gunner. Ranged attacks.",
        "opening Abilities speaks the focused dressphere");
    queuedAt+=33;setPhase(DressphereObject,4);
    check(say(Ffx2Only::DressphereListInput,DressphereObject,[]{setPhase(DressphereObject,5);}).empty(),"Abilities opening echo at 33 ms is quiet");
    check(say(Ffx2Only::DressphereListInput,DressphereObject,[]{setRow(DressphereObject,1);})==L"Thief. Steals items.","dressphere move");
    setRow(DressphereObject,0);
    check(say(Ffx2Only::DressphereListInput,DressphereObject,[]{put(at(Ffx2Only::AbilityCharacter),std::uint8_t{2});})==
        L"Songstress. Dances and songs.","character switch reads the next block");
    put(at(Ffx2Only::AbilityCharacter),std::uint8_t{0x80});
    check(say(Ffx2Only::DressphereListInput,DressphereObject,[]{setRow(DressphereObject,1);}).empty(),"no character stays silent");
    put(at(Ffx2Only::AbilityCharacter),std::uint8_t{1});setRow(DressphereObject,0);
    setPhase(AbilityObject,4);
    check(say(Ffx2Only::AbilityListInput,AbilityObject,[]{setPhase(AbilityObject,5);})==L"Trigger Happy. Attack many times.",
        "opening the ability list speaks the first ability");
    // Help icon 0b 33 is action 10. Keyboard layout 0 binds it at InputConfig +0x1a4+40.
    constexpr uintptr_t Bindings=0x2f00000,KeyLabel=0x2f10000;
    put(at(Ffx2Only::InputConfig),static_cast<std::uint32_t>(Bindings));
    memory[Bindings].assign(0x400,0);std::memcpy(memory[Bindings].data()+0x1a4+40,"\x07\0\0\0",4);
    put(at(Ffx2Only::IconDevice),0u);put(at(Ffx2Only::BindingLayout),std::uint8_t{0});
    auto& keys=memory[at(Ffx2Only::KeyNames)];keys.assign(32,0);
    const auto label=static_cast<std::uint32_t>(KeyLabel);std::memcpy(keys.data()+28,&label,4);
    memory[KeyLabel]={'D',0};
    const auto abilityHelp=memory[AbilityText];
    memory[AbilityText]=kernelTable(0x1ff,0x30,{{0x3010,{"Trigger Happy","Press \x1c repeatedly."}}});
    setPhase(AbilityObject,4);
    check(say(Ffx2Only::AbilityListInput,AbilityObject,[]{setPhase(AbilityObject,5);})==L"Trigger Happy. Press D repeatedly.",
        "ability help speaks the bound key of its button icon");
    memory[AbilityText]=abilityHelp;
    abilityTextReads=autoTextReads=0;
    check(say(Ffx2Only::AbilityListInput,AbilityObject,[]{setRow(AbilityObject,1);}).empty() && abilityTextReads==0,
        "unavailable opposite-pane ability is hidden before name or help reads");
    wideRow(Ffx2Only::AbilityRows,0x400,2,0x8052,true);setRow(AbilityObject,0);
    check(say(Ffx2Only::AbilityListInput,AbilityObject,[]{setRow(AbilityObject,1);})==L"Darkproof. Protects from darkness.",
        "opposite wide pane reads an available auto ability without AP progress");
    wideRow(Ffx2Only::AbilityRows,0x400,0,0x7010,true);setRow(AbilityObject,1);
    check(say(Ffx2Only::AbilityListInput,AbilityObject,[]{setRow(AbilityObject,0);}).empty(),"id outside known text kinds stays silent");
    // Replace the pane-two dressphere records with the reported mixed ability rows.
    auto& rows=memory[at(Ffx2Only::DressphereRows)];
    auto progressRow=[&](unsigned index,unsigned id,bool available,bool mastered,unsigned current,unsigned maximum) {
        const auto offset=index*16;rows[offset]=available;rows[offset+2]=mastered;
        std::memcpy(rows.data()+offset+4,&id,4);std::memcpy(rows.data()+offset+8,&current,4);
        std::memcpy(rows.data()+offset+12,&maximum,4);
    };
    progressRow(17,0x3012,false,false,0,30);progressRow(19,0x3013,false,false,0,30);
    progressRow(21,0x8052,true,false,0,30);progressRow(23,0x8018,true,false,0,80);
    progressRow(25,0x3011,true,true,80,80);
    auto& dressWindow=memory[DressphereObject];dressWindow=window(4,9);
    abilityTextReads=autoTextReads=0;
    setRow(DressphereObject,0);
    check(say(Ffx2Only::DressphereListInput,DressphereObject,[]{setPhase(DressphereObject,5);}).empty() && abilityTextReads==0,
        "hidden Quarter Pounder has no name or help read");
    check(say(Ffx2Only::DressphereListInput,DressphereObject,[]{setRow(DressphereObject,1);}).empty() && abilityTextReads==0,
        "hidden Scattershot has no name or help read");
    check(say(Ffx2Only::DressphereListInput,DressphereObject,[]{setRow(DressphereObject,2);})==L"Darkproof. 0/30 AP. Protects from darkness.",
        "pane two reports Darkproof AP progress");
    check(say(Ffx2Only::DressphereListInput,DressphereObject,[]{setRow(DressphereObject,3);})==L"Trigger Happy Lv.2. 0/80 AP. Fires multiple shots.",
        "pane two decodes the 0x8018 level token and reports AP progress");
    check(say(Ffx2Only::DressphereListInput,DressphereObject,[]{setRow(DressphereObject,4);})==L"Cheap Shot. Master. Hits a weak point.",
        "mastered pane-two ability speaks Master instead of AP progress");
    check(say(Ffx2Only::DressphereListInput,DressphereObject,[]{setRow(DressphereObject,3);})==L"Trigger Happy Lv.2. 0/80 AP. Fires multiple shots.",
        "moving back restores pane-two progress speech");
    check(say(Ffx2Only::ItemsInput,AbilityObject,[]{setRow(AbilityObject,1);}).empty(),"a pane never reads another pane's window");
}

// The panel framework calls the selection callback after the cursor moves.
std::wstring panelSay(Ffx2Only select,Ffx2Only panel,int cursor) {
    return say(select,at(panel),[&]{setCursor(panel,cursor);});
}

void panelChecks() {
    check(panelSay(Ffx2Only::GridListSelect,Ffx2Only::GridListPanel,0)==L"Gunner. Ranged attacks.","Garment Grids list speaks a dressphere");
    check(panelSay(Ffx2Only::GridListSelect,Ffx2Only::GridListPanel,2)==L"Floral Fallal. Yuna only.","owner table picks Yuna");
    check(panelSay(Ffx2Only::GridListSelect,Ffx2Only::GridListPanel,4)==L"Change Grid","first action row speaks its menu text");
    check(panelSay(Ffx2Only::GridListSelect,Ffx2Only::GridListPanel,6)==L"Sort","last action row");
    check(panelSay(Ffx2Only::GridListSelect,Ffx2Only::GridListPanel,7).empty(),"cursor past the count stays silent");
    check(panelSay(Ffx2Only::DressphereMenuSelect,Ffx2Only::DressphereMenuPanel,1)==L"Thief. Steals items.","Dresspheres menu speaks");
    check(panelSay(Ffx2Only::DressphereMenuSelect,Ffx2Only::DressphereMenuPanel,3)==L"Floral Fallal. Yuna only.","menu character 0");
    put(at(Ffx2Only::MenuCharacter),6u);
    check(panelSay(Ffx2Only::DressphereMenuSelect,Ffx2Only::DressphereMenuPanel,3)==L"Machina Maw. Rikku only.","character 6 folds to class 1");
    put(at(Ffx2Only::MenuCharacter),2u);
    check(panelSay(Ffx2Only::DressphereMenuSelect,Ffx2Only::DressphereMenuPanel,3)==L"Full Throttle. Paine only.","character 2");
    put(at(Ffx2Only::MenuCharacter),9u);
    check(panelSay(Ffx2Only::DressphereMenuSelect,Ffx2Only::DressphereMenuPanel,3)==L"Dark Knight. Unmapped id.","character 9 skips the remap");
    put(at(Ffx2Only::MenuCharacter),0u);
    memory[at(Ffx2Only::PanelIds)][0]=0x20;
    check(panelSay(Ffx2Only::DressphereMenuSelect,Ffx2Only::DressphereMenuPanel,0).empty(),"remap outside the table stays silent");
    memory[at(Ffx2Only::PanelIds)][0]=4;
    // Gates: each keeps the reader silent.
    check(say(Ffx2Only::DressphereMenuSelect,at(Ffx2Only::GridListPanel),[]{}).empty(),"a callback never reads another panel");
    put(at(Ffx2Only::StoryMode),1u);
    check(panelSay(Ffx2Only::DressphereMenuSelect,Ffx2Only::DressphereMenuPanel,0).empty(),"other story mode stays silent");
    put(at(Ffx2Only::StoryMode),0u);
    put(at(Ffx2Only::PanelIdCount),0x69u);
    check(panelSay(Ffx2Only::DressphereMenuSelect,Ffx2Only::DressphereMenuPanel,0).empty(),"oversized id count stays silent");
    put(at(Ffx2Only::PanelIdCount),4u);
    memory[at(Ffx2Only::MenuTextSpaces)][12]=1;
    check(panelSay(Ffx2Only::GridListSelect,Ffx2Only::GridListPanel,5).empty(),"busy text space stays silent");
    memory[at(Ffx2Only::MenuTextSpaces)][12]=0;
    check(panelSay(Ffx2Only::GridListSelect,Ffx2Only::GridListPanel,5)==L"Remove","reader recovers after gates clear");
}

std::wstring nodeSay(int node) {
    const auto panel=at(Ffx2Only::GridNodePanel);
    return say(Ffx2Only::PanelUpdate,panel,[&]{setCursor(Ffx2Only::GridNodePanel,node);});
}
void nodeChecks() {
    const auto panel=at(Ffx2Only::GridNodePanel);auto& p=memory[panel];
    check(say(Ffx2Only::PanelUpdate,panel,[&]{p[5]=1;})==L"Floral Fallal Grid. Gunner","activation speaks grid then node");
    check(say(Ffx2Only::PanelUpdate,panel,[&]{}) .empty(),"active idle frame does not repeat grid or node");
    check(nodeSay(0).empty(),"idle node frame stays silent");
    check(nodeSay(1)==L"Empty","empty node says Empty");
    put(at(Ffx2Only::MenuCharacter),1u);check(nodeSay(2)==L"Machina Maw. Cannot place a dressphere.","locked node names dressphere then placement restriction");
    const std::int16_t placeable=0;std::memcpy(memory[GridBlocks].data()+4+32*2,&placeable,2);
    setCursor(Ffx2Only::GridNodePanel,0);
    check(nodeSay(2)==L"Machina Maw","zero status on the same node allows placement");
    const std::int16_t locked=1;std::memcpy(memory[GridBlocks].data()+4+32*2,&locked,2);
    put(at(Ffx2Only::MenuCharacter),0u);
    check(say(Ffx2Only::PanelUpdate,panel,[&]{memory[GridNodeBytes][34]=5;})==L"Thief. Cannot place a dressphere.","locked node keeps placement restriction after content changes");
    check(nodeSay(3).empty(),"id past the dressphere table stays silent");
    // Gates: each keeps the reader silent.
    check(say(Ffx2Only::PanelUpdate,at(Ffx2Only::GridListPanel),[]{}).empty(),"other panels pass through");
    p[4]=1;check(nodeSay(0).empty(),"inactive node panel stays silent");p[4]=0;
    put(at(Ffx2Only::StoryMode),1u);check(nodeSay(1).empty(),"other story mode stays silent");put(at(Ffx2Only::StoryMode),0u);
    p[0x18]=3;check(nodeSay(0).empty(),"Dresspheres child display at the same address is not a node panel");p[0x18]=2;
    p[0xe]=3;check(nodeSay(1).empty(),"grid past the node bytes stays silent");p[0xe]=1;
    check(nodeSay(32).empty(),"node past capacity stays silent");
    // Resource status is optional; missing or malformed data never invents a lock.
    setCursor(Ffx2Only::GridNodePanel,0);
    setGridResource(1,0u);
    check(nodeSay(2)==L"Thief","missing grid resource omits status");
    const std::uint32_t badResource=0x2800000;setGridResource(1,badResource);
    memory[badResource].assign(0x28,0);const std::uint32_t badOffset=0xfffffff0;std::memcpy(memory[badResource].data()+0x24,&badOffset,4);
    setCursor(Ffx2Only::GridNodePanel,0);
    check(nodeSay(2)==L"Thief","malformed resource omits status");
    setGridResource(1,static_cast<std::uint32_t>(GridResourceBytes));
    check(say(Ffx2Only::PanelUpdate,panel,[&]{p[0xe]=2;setCursor(Ffx2Only::GridNodePanel,0);})==
        L"Standard Grid. Floral Fallal","grid change speaks localized grid then current node");
    check(nodeSay(1)==L"Empty","same-grid move omits repeated grid name");
    check(say(Ffx2Only::PanelUpdate,panel,[&]{p[0xe]=1;setCursor(Ffx2Only::GridNodePanel,0);})==
        L"Floral Fallal Grid. Gunner","returning to a grid announces it again");
    p[5]=0;check(say(Ffx2Only::PanelUpdate,panel,[&]{p[5]=1;setCursor(Ffx2Only::GridNodePanel,0);})==
        L"Floral Fallal Grid. Gunner","reactivation announces the grid again");
}

// Items Use/Sort/Key Items bar: state +0x28, cursor +0x4c, count +0x30,
// entry i label +0x5c+12*i and help +0x60+12*i.
void barChecks() {
    constexpr uintptr_t Bar=0x3000000,Labels=0x3100000;
    auto& bar=memory[Bar];bar.assign(0x100,0);
    const char* labels[][2]={{"Use","Use an item."},{"Sort","Sort items."},{"Key Items","View key items."}};
    for(unsigned i=0;i<3;++i) {
        const auto label=static_cast<std::uint32_t>(Labels+0x100*i),help=label+0x80;
        memory[label]=encode(labels[i][0]);memory[help]=encode(labels[i][1]);
        std::memcpy(bar.data()+0x5c+12*i,&label,4);std::memcpy(bar.data()+0x60+12*i,&help,4);
    }
    bar[0x30]=3;
    const auto state=[&](unsigned s){std::memcpy(memory[Bar].data()+0x28,&s,4);};
    const auto cursor=[&](std::int16_t c){std::memcpy(memory[Bar].data()+0x4c,&c,2);};
    state(1);cursor(0);
    check(say(Ffx2Only::BarInput,Bar,[&]{state(5);})==L"Use. Use an item.","focusing the bar speaks its entry and help");
    check(say(Ffx2Only::BarInput,Bar,[]{}).empty(),"an idle bar frame stays silent");
    check(say(Ffx2Only::BarInput,Bar,[&]{cursor(1);})==L"Sort. Sort items.","Right speaks the next entry");
    check(say(Ffx2Only::BarInput,Bar,[&]{cursor(0);})==L"Use. Use an item.","wrapping Left speaks the first entry");
    check(say(Ffx2Only::BarInput,Bar,[&]{state(6);}).empty(),"confirming leaves the bar silent");
    state(5);cursor(5);
    check(say(Ffx2Only::BarInput,Bar,[&]{cursor(4);}).empty(),"a cursor past the count speaks nothing");
}

void hookChecks() {
    nativeProfile=NativeProfile::Ffx2;
    setupMemory();
    auto& prologue=memory[at(Ffx2Only::AbilityListInput)];
    prologue[3]=0x51;check(!installFfx2Lists() && !hooks && !receiver,"one prologue mismatch installs nothing");prologue[3]=0x53;
    check(installFfx2Lists() && hooks==7 && receiver,"verified prologues install seven hooks and the worker");
    itemChecks();
    otherItemChecks();
    abilityChecks();
    panelChecks();
    nodeChecks();
    barChecks();
}
#endif
}

int main() {
    pureChecks();
    nativeProfile=NativeProfile::Reference;
    check(!installFfx2Lists() && !hooks && !receiver,"FFX profile installs no list reader or worker");
#if FFX2_EXPERIMENTAL_LISTS
    hookChecks();
#else
    nativeProfile=NativeProfile::Ffx2;setupMemory();
    check(!installFfx2Lists() && !hooks && !receiver,"default build installs no list hook even under FFX-2");
#endif
    std::printf("FFX-2 list fixture (%s): %d checks, %d failures.\n",FFX2_EXPERIMENTAL_LISTS?"experiment":"default-off",checks,failures);
    return failures?1:0;
}
