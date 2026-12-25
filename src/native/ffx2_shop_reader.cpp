// FFX-2 shop selection and quantity reader. This bounded experiment hooks
// only the verified list/quantity callbacks and prepares speech from owned
// snapshots. Layouts remain unverified in gameplay.
#include "ffx2_shop_reader.hpp"
#include "ffx2_config.hpp"
#include "ffx2_table_text.hpp"
#include "x2_boot.hpp"
#include "speech_domains.hpp"
#include "events.hpp"
#include "log_capture.hpp"
#include "profile.hpp"
#include "runtime.hpp"
#include <cstring>

#ifndef FFX2_EXPERIMENTAL_LISTS
#define FFX2_EXPERIMENTAL_LISTS 0
#endif

namespace ffx {
#if FFX2_EXPERIMENTAL_LISTS
namespace {
// These FFX-2-only shop RVAs are deliberately local to this reader. The
// profile remains SHA-gated and unrelated game profiles cannot install it.
constexpr unsigned BuyInput=0x383070,SellInput=0x384270;
constexpr unsigned BuyQuantityInput=0x383fd0,SellQuantityInput=0x3842e0;
constexpr unsigned MessageDispatch=0x38a6f0,ShopLimitReturn=0x382eb3;
constexpr unsigned BuyListObject=0x12d5e20,SellListObject=0x12d5e24;
constexpr unsigned BuyQuantityObject=0x12d5e28,SellQuantityObject=0x12d5e2c;
constexpr unsigned BuyStockTable=0x12d5e18,BuyStockKey=0x12d5e0c;
// The shared command-bar hook owns both shop bars. These same objects
// hand focus to the Buy and Sell lists when their +0x48 flag becomes positive.
constexpr unsigned BuyParentWindow=ffx2menu::PrimaryBar,SellParentWindow=ffx2menu::SecondaryBar;
constexpr unsigned ItemTextTable=0x9f8170,AccessoryTextTable=0x9f8190;
constexpr unsigned SellItemRows=0xdb8e00,SellAccessoryRows=0xdb9400;
constexpr unsigned ItemOwned=0xdb9200,AccessoryOwned=0xdb9800;
constexpr unsigned GilMultiplier=0xd934a0;
constexpr unsigned BuyLimit=16,SellLimit=256;
constexpr std::size_t NameCapacity=96,HelpCapacity=256;

enum class Kind : std::uint32_t {Selection,Quantity,LimitMessage};
struct Snapshot {
    std::uint32_t kind=0,quantity=0,unitPrice=0,total=0,owned=0,equipped=0;
    std::uint32_t hasOwned=0,hasEquipped=0,nameBytes=0,helpBytes=0,charsetBytes=0;
    std::array<std::uint8_t,ffx2menu::EnglishCharsetBytes> charset{};
    std::array<std::uint8_t,NameCapacity> name{};
    std::array<std::uint8_t,HelpCapacity> help{};
};
struct Selection {unsigned phase=0,row=0,id=0,kind=0,visible=0;bool rowOwned=false,valid=false;};

uintptr_t shopAddress(unsigned rva) {return address(0)+rva;}
std::uint32_t read32(uintptr_t p,std::uint32_t fallback=0) {return read<std::uint32_t>(p,fallback);}
std::uint16_t read16(uintptr_t p,std::uint16_t fallback=0) {return read<std::uint16_t>(p,fallback);}
std::int16_t readS16(uintptr_t p,std::int16_t fallback=-1) {return read<std::int16_t>(p,fallback);}

bool validItemId(unsigned id,bool accessory) {
    return accessory ? (id>=0x9000 && id<=0x9fff) : (id>=0x2000 && id<=0x2fff);
}
uintptr_t itemTable(unsigned id) {
    if(validItemId(id,false)) return read32(shopAddress(ItemTextTable));
    if(validItemId(id,true)) return read32(shopAddress(AccessoryTextTable));
    return 0;
}

bool parentActive(bool sell) {
    const auto parent=read32(shopAddress(sell?SellParentWindow:BuyParentWindow));
    return parent && read<std::int8_t>(parent+0x48,0)>0;
}

bool buyRow(unsigned row,unsigned& id) {
    id=0;if(row>=BuyLimit) return false;
    const auto table=read32(shopAddress(BuyStockTable));
    const auto key=read32(shopAddress(BuyStockKey),0xffffffffu);
    uintptr_t record=0,strings=0;
    if(key>0xfff || !ffx2TableRecord(table,key,4+2*row,record,strings)) return false;
    id=read16(record+2+2*row);
    return (validItemId(id,false)||validItemId(id,true));
}
bool sellRow(unsigned mode,unsigned row,unsigned& id,bool& rowOwned) {
    id=0;rowOwned=false;if(row>=SellLimit || (mode!=0 && mode!=2)) return false;
    const auto rows=shopAddress(mode==0?SellItemRows:SellAccessoryRows);
    if(rows>UINTPTR_MAX-4*row) return false;
    std::uint8_t entry[4]{};if(!copy(rows+4*row,entry,sizeof entry)) return false;
    id=entry[0]|(unsigned{entry[1]}<<8);
    rowOwned=entry[2]==1;
    return entry[3]!=0 && validItemId(id,mode==2);
}

bool itemPrice(unsigned id,bool sell,std::uint32_t& price) {
    price=0;const auto table=itemTable(id);if(!table) return false;
    const bool accessory=validItemId(id,true);
    uintptr_t record=0,strings=0;
    if(!ffx2TableRecord(table,id,accessory?0x24:0x8c,record,strings)) return false;
    std::uint32_t base=0;
    if(!copy(record+(accessory?0x20:0x88),&base,sizeof base)) return false;
    if(sell) price=base>>2;
    else {
        std::uint32_t multiplier=0;
        if(!copy(shopAddress(GilMultiplier),&multiplier,sizeof multiplier)) return false;
        price=static_cast<std::uint32_t>(base*multiplier)/100;
    }
    return true;
}

bool readSelection(uintptr_t object,bool sell,Selection& out) {
    out={};if(!object || !ffx2MainStory() || !parentActive(sell)) return false;
    const auto expected=read32(shopAddress(sell?SellListObject:BuyListObject));
    if(!expected || expected!=object) return false;
    out.phase=read32(object+0x28,0xffffffffu);
    out.kind=read<std::uint8_t>(object+0x46,0xff);
    const auto count=read16(object+0x30,0xffff);
    const auto row=readS16(object+0x4c,-1);
    out.visible=read<std::uint8_t>(object+0x42,0);
    if(out.phase!=5 || out.visible!=1 || count==0 || count>(sell?SellLimit:BuyLimit) || row<0 || static_cast<unsigned>(row)>=count) return false;
    out.row=static_cast<unsigned>(row);
    if(sell) {
        if(!sellRow(out.kind,out.row,out.id,out.rowOwned)) return false;
    } else if(!buyRow(out.row,out.id)) return false;
    out.valid=true;return true;
}

void captureName(Snapshot& s,unsigned id,unsigned epoch) {
    const auto table=itemTable(id);if(!table) return;
    s.nameBytes=captureFfx2TableText(table,id,ffx2menu::TextNameField,s.name.data(),static_cast<unsigned>(s.name.size()));
    if(!s.nameBytes) return;
    // The Help bar shows this line for the focused row.
    s.helpBytes=captureFfx2TableText(table,id,ffx2menu::TextHelpField,s.help.data(),static_cast<unsigned>(s.help.size()));
    s.charsetBytes=captureFfx2Charset(s.charset);
    if(s.charsetBytes) speechq::captureDomain(speechq::Ffx2ShopDomain,s,epoch);
}

void prepareShop(const speechq::Header& header,const std::wstring& owned) {
    Snapshot s;
    if(!speechq::ownedSnapshot(header,owned,s)) return;
    if(s.nameBytes>s.name.size() || s.helpBytes>s.help.size() || s.charsetBytes>s.charset.size()) return;
    std::wstring speech;
    if(s.kind==static_cast<unsigned>(Kind::Quantity)) {
        speech=join({L"Quantity "+std::to_wstring(s.quantity),L"Total: "+std::to_wstring(s.total)+L" gil"},L". ");
    } else {
        ffx2text::Charset charset;
        if(!parseFfx2Charset(s.charset,s.charsetBytes,charset)) return;
        speech=ffx2text::menuLine(ffx2text::decode(s.name.data(),s.nameBytes,charset));
        if(speech.empty()) return;
        if(s.kind==static_cast<unsigned>(Kind::Selection)) {
            std::vector<std::wstring> parts{speech,L"Price: "+std::to_wstring(s.unitPrice)+L" gil"};
            if(s.hasOwned) parts.push_back(L"Owned: "+std::to_wstring(s.owned));
            if(s.hasEquipped) parts.push_back(L"Equipped: "+std::to_wstring(s.equipped));
            const auto help=ffx2text::menuLine(ffx2text::decode(s.help.data(),s.helpBytes,charset));
            if(!help.empty()) parts.push_back(help);
            speech=ffx::join(parts,L". ");
        } else if(s.kind!=static_cast<unsigned>(Kind::LimitMessage)) return;
    }
    if(header.generation==generation() && !speech.empty())
        speechq::emitOwned(speech,header,"ffx2-shop",false,true);
}

void captureSelection(const Selection& state,bool sell,unsigned epoch) {
    Snapshot s{};s.kind=static_cast<std::uint32_t>(Kind::Selection);
    if(!itemPrice(state.id,sell,s.unitPrice)) return;
    if(!sell || state.rowOwned) {
        const bool accessory=validItemId(state.id,true);
        const auto counts=shopAddress(accessory?AccessoryOwned:ItemOwned)+2u*(state.id&0xffu);
        std::uint8_t bytes[2]{};
        if(!copy(counts,bytes,accessory?2u:1u)) return;
        s.owned=bytes[0];s.hasOwned=1;
        if(accessory) {s.equipped=bytes[1];s.hasEquipped=1;}
    }
    captureName(s,state.id,epoch);
}

void listBefore(Event& e,bool sell) {
    Selection s;readSelection(e.args[0],sell,s);
    e.before[0]=s.valid;e.before[1]=s.phase;e.before[2]=s.row;e.before[3]=s.id;e.before[4]=s.kind;
}
void listAfter(Event& e,bool sell) {
    Selection after;if(!readSelection(e.args[0],sell,after)) return;
    const bool changed=!e.before[0] || e.before[1]!=5 || static_cast<unsigned>(e.before[2])!=after.row ||
        static_cast<unsigned>(e.before[3])!=after.id || static_cast<unsigned>(e.before[4])!=after.kind;
    if(changed) captureSelection(after,sell,e.epoch);
}
void buyBefore(Event& e){listBefore(e,false);} void buyAfter(Event& e){listAfter(e,false);}
void sellBefore(Event& e){listBefore(e,true);} void sellAfter(Event& e){listAfter(e,true);}

void quantityBefore(Event& e,bool sell) {
    if(!ffx2MainStory()) return;
    const auto expected=read32(shopAddress(sell?SellQuantityObject:BuyQuantityObject));
    const auto object=e.args[0];
    if(!object || object!=expected) return;
    const auto phase=read32(object+0x28,0xffffffffu);
    const auto quantity=readS16(object+0x4c,-1);
    e.before[0]=phase==3 && quantity>=1 && quantity<=99;
    e.before[1]=phase;e.before[2]=quantity;e.before[3]=read32(object+0x60);
}
void quantityAfter(Event& e,bool sell) {
    const auto object=e.args[0];const auto expected=read32(shopAddress(sell?SellQuantityObject:BuyQuantityObject));
    if(!ffx2MainStory() || !object || expected!=object || read32(object+0x28,0xffffffffu)!=3) return;
    const auto quantity=readS16(object+0x4c,-1);if(quantity<1 || quantity>99) return;
    const auto id=read32(object+0x60);std::uint32_t unit=0;
    if((!validItemId(id,false) && !validItemId(id,true)) || !copy(object+0x64,&unit,sizeof unit)) return;
    if(e.before[0] && e.before[1]==3 && e.before[2]==quantity && static_cast<unsigned>(e.before[3])==id) return;
    Snapshot s{};s.kind=static_cast<std::uint32_t>(Kind::Quantity);s.quantity=static_cast<unsigned>(quantity);
    s.unitPrice=unit;s.total=static_cast<std::uint32_t>(unit*s.quantity);
    speechq::captureDomain(speechq::Ffx2ShopDomain,s,e.epoch);
}
void buyQuantityBefore(Event& e){quantityBefore(e,false);} void buyQuantityAfter(Event& e){quantityAfter(e,false);}
void sellQuantityBefore(Event& e){quantityBefore(e,true);} void sellQuantityAfter(Event& e){quantityAfter(e,true);}

void limitMessageBefore(Event& e) {
    if(!ffx2MainStory() || e.caller!=shopAddress(ShopLimitReturn)) return;
    Snapshot s{};s.kind=static_cast<std::uint32_t>(Kind::LimitMessage);
    s.nameBytes=captureFfx2Encoded(e.args[0],s.name.data(),static_cast<unsigned>(s.name.size()));
    if(s.nameBytes) s.charsetBytes=captureFfx2Charset(s.charset);
    if(s.nameBytes && s.charsetBytes) speechq::captureDomain(speechq::Ffx2ShopDomain,s,e.epoch);
}

struct Hook {unsigned rva;const std::uint8_t* prologue;std::size_t bytes;Handler before,after;};
// Both list wrappers load the relocated parent window in their first mov.
constexpr std::uint8_t ListPrologue[]={0x55,0x8b,0xec,0xa1};
constexpr std::uint8_t QuantityPrologue[]={0x55,0x8b,0xec,0x51,0x53,0x56,0x57,0xe8};
constexpr std::uint8_t MessagePrologue[]={0x55,0x8b,0xec,0x6a,0x00,0xff,0x75,0x10};
const Hook Hooks[]={
    {BuyInput,ListPrologue,sizeof ListPrologue,buyBefore,buyAfter},
    {SellInput,ListPrologue,sizeof ListPrologue,sellBefore,sellAfter},
    {BuyQuantityInput,QuantityPrologue,sizeof QuantityPrologue,buyQuantityBefore,buyQuantityAfter},
    {SellQuantityInput,QuantityPrologue,sizeof QuantityPrologue,sellQuantityBefore,sellQuantityAfter},
    {MessageDispatch,MessagePrologue,sizeof MessagePrologue,limitMessageBefore,nullptr},
};
}
#endif

bool installFfx2Shop() {
#if FFX2_EXPERIMENTAL_LISTS
    if(nativeProfile!=NativeProfile::Ffx2) return false;
    for(const auto& hook:Hooks) {
        std::uint8_t actual[16]{};const auto target=address(0)+hook.rva;
        const bool parentMatches=hook.prologue!=ListPrologue ||
            read32(target+4)==shopAddress(hook.rva==BuyInput?BuyParentWindow:SellParentWindow);
        if(!parentMatches || !copy(target,actual,hook.bytes) || std::memcmp(actual,hook.prologue,hook.bytes)) {
            recordLog("FFX-2 shop hooks refused: prologue mismatch at rva=%x",hook.rva);return false;
        }
    }
    speechq::registerDomain(speechq::Ffx2ShopDomain,prepareShop,nullptr);
    bool installed=true;
    for(const auto& hook:Hooks)
        installed=hookAddress(address(0)+hook.rva,ffx2HookId(hook.rva),hook.before,hook.after)&&installed;
    return installed;
#else
    return false;
#endif
}
}
