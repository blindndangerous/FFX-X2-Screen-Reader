// Production shop hook and worker exercised over synthetic native memory.
#include "../ffx2_shop_reader.hpp"
#include "../ffx2_config.hpp"
#include "../events.hpp"
#include "../log_capture.hpp"
#include "../profile.hpp"
#include "../speech_domains.hpp"
#include "../x2_boot.hpp"
#include <cstdio>
#include <cstring>
#include <functional>
#include <map>
#include <string>
#include <vector>

#ifndef FFX2_EXPERIMENTAL_LISTS
#define FFX2_EXPERIMENTAL_LISTS 0
#endif

namespace {
uintptr_t Base=0x400000;
constexpr uintptr_t ItemTable=0x500000,AccessoryTable=0x600000,StockTable=0x700000;
constexpr uintptr_t ParentBuy=0x710000,ParentSell=0x711000,BuyWindow=0x720000,SellWindow=0x721000;
constexpr uintptr_t BuyQuantity=0x722000,SellQuantity=0x723000,Charset=0x730000;
constexpr unsigned Buy=0x383070,Sell=0x384270,BuyQty=0x383fd0,SellQty=0x3842e0,Message=0x38a6f0;
constexpr unsigned BuyList=0x12d5e20,SellList=0x12d5e24,BuyQtyGlobal=0x12d5e28,SellQtyGlobal=0x12d5e2c;
constexpr unsigned StockGlobal=0x12d5e18,StockKeyGlobal=0x12d5e0c;
constexpr unsigned ParentBuyGlobal=0x18ce804,ParentSellGlobal=0x18ce800;
constexpr unsigned ItemTableGlobal=0x9f8170,AccessoryTableGlobal=0x9f8190;
constexpr unsigned SellItems=0xdb8e00,SellAccessories=0xdb9400,ItemOwned=0xdb9200,AccessoryOwned=0xdb9800,Multiplier=0xd934a0;
constexpr uintptr_t GilCaller=0x382eb3,GilText=0x740000;
int checks=0,failures=0;
bool nativeOwner=true,queueAccepted=true;
unsigned epoch=7;
std::map<uintptr_t,std::vector<std::uint8_t>> memory;
std::map<uintptr_t,std::pair<ffx::Handler,ffx::Handler>> hooks;
ffx::speechq::DomainHandler receiver=nullptr;
ffx::speechq::Header queuedHeader{};
std::wstring queued,spoken;
void check(bool ok,const char* name){++checks;if(!ok){++failures;std::fprintf(stderr,"FAIL: %s\n",name);}}
uintptr_t at(unsigned rva){return Base+rva;}
uintptr_t at(ffx::Ffx2Only name){return Base+ffx::ffx2Rva(name);}
template<class T> void put(uintptr_t address,T value){auto& bytes=memory[address];bytes.resize(sizeof value);std::memcpy(bytes.data(),&value,sizeof value);}
void region(uintptr_t address,const std::vector<std::uint8_t>& bytes){memory[address]=bytes;}
std::vector<std::uint8_t> charset(){
    const std::string ascii=" .:,'ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789!?-()/&";
    std::vector<std::uint8_t> bytes(ascii.begin(),ascii.end());for(unsigned i=0;i<118;++i){bytes.push_back(0xc3);bytes.push_back(0xa9);}return bytes;
}
std::vector<std::uint8_t> encode(const std::string& text){
    const std::string ascii=" .:,'ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789!?-()/&";
    std::vector<std::uint8_t> out;for(char c:text)out.push_back(static_cast<std::uint8_t>(0x30+ascii.find(c)));out.push_back(0);return out;
}
std::vector<std::uint8_t> kernelTable(unsigned last,unsigned stride,const std::map<unsigned,std::string>& names){
    const std::uint32_t records=0x20,strings=(last+1)*stride;
    std::vector<std::uint8_t> table(records+strings+4096,0);
    const std::uint32_t header[]={1,0,0,0,last,stride,strings,records};std::memcpy(table.data(),header,sizeof header);
    unsigned cursor=0;
    // "Name|Help" fills the name word (+0) and the help word (+4).
    for(const auto& [id,entry]:names){
        const auto record=records+(id&0xfff)*stride;const auto bar=entry.find('|');
        const std::string fields[]={entry.substr(0,bar),bar==std::string::npos?std::string{}:entry.substr(bar+1)};
        for(unsigned field=0;field<2;++field){
            const auto text=encode(fields[field]);const auto offset=static_cast<std::uint16_t>(cursor);
            std::memcpy(table.data()+record+4*field,&offset,2);
            std::memcpy(table.data()+strings+records+cursor,text.data(),text.size());cursor+=static_cast<unsigned>(text.size());
        }
    }
    return table;
}
void setPrologues(){
    const std::uint32_t buyAbs=static_cast<std::uint32_t>(Base+0x18ce804),sellAbs=static_cast<std::uint32_t>(Base+0x18ce800);
    std::vector<std::uint8_t> a={0x55,0x8b,0xec,0xa1},b=a;
    for(unsigned i=0;i<4;++i){a.push_back(static_cast<std::uint8_t>(buyAbs>>(8*i)));b.push_back(static_cast<std::uint8_t>(sellAbs>>(8*i)));}
    region(at(Buy),a);region(at(Sell),b);
    for(unsigned r:{BuyQty,SellQty})region(at(r),{0x55,0x8b,0xec,0x51,0x53,0x56,0x57,0xe8});
    region(at(Message),{0x55,0x8b,0xec,0x6a,0x00,0xff,0x75,0x10});
}
void setup(){
    memory.clear();hooks.clear();queued.clear();spoken.clear();receiver=nullptr;setPrologues();
    put(at(ffx::Ffx2Only::StoryMode),std::uint32_t{0});put(at(ffx::Ffx2Only::LastMissionFlag),std::uint8_t{0});
    put(at(ffx::Ffx2Only::Charset),static_cast<std::uint32_t>(Charset));region(Charset,charset());
    put(at(ParentBuyGlobal),static_cast<std::uint32_t>(ParentBuy));put(at(ParentSellGlobal),static_cast<std::uint32_t>(ParentSell));
    put(ParentBuy+0x48,std::int8_t{1});put(ParentSell+0x48,std::int8_t{1});
    put(at(BuyList),static_cast<std::uint32_t>(BuyWindow));put(at(SellList),static_cast<std::uint32_t>(SellWindow));
    put(at(BuyQtyGlobal),static_cast<std::uint32_t>(BuyQuantity));put(at(SellQtyGlobal),static_cast<std::uint32_t>(SellQuantity));
    for(auto [object,phase]:{std::pair{BuyWindow,5u},std::pair{SellWindow,5u},std::pair{BuyQuantity,3u},std::pair{SellQuantity,3u}}){
        put(object+0x28,phase);put(object+0x30,std::uint16_t{3});put(object+0x42,std::uint8_t{1});
        put(object+0x46,std::uint8_t{0});put(object+0x4c,std::int16_t{0});
    }
    std::vector<std::uint8_t> stock(0x40+2*34,0);const std::uint32_t sh[]={1,0,0,0,1,34,2*34,0x40};
    std::memcpy(stock.data(),sh,sizeof sh);const auto rec=0x40+34;std::uint16_t id=0x2001;
    std::memcpy(stock.data()+rec+2,&id,2);id=0x2002;std::memcpy(stock.data()+rec+4,&id,2);
    id=0x9001;std::memcpy(stock.data()+rec+6,&id,2);id=0x2001;std::memcpy(stock.data()+rec+2+2*15,&id,2);region(StockTable,stock);
    put(at(StockGlobal),static_cast<std::uint32_t>(StockTable));put(at(StockKeyGlobal),std::uint32_t{1});
    region(ItemTable,kernelTable(2,0x8c,{{0x2001,"Potion|Restores 200 HP."},{0x2002,"Hi-Potion"}}));
    region(AccessoryTable,kernelTable(2,0x24,{{0x9001,"Ring"}}));
    put(at(ItemTableGlobal),static_cast<std::uint32_t>(ItemTable));put(at(AccessoryTableGlobal),static_cast<std::uint32_t>(AccessoryTable));
    auto rows=std::vector<std::uint8_t>(256*4,0);const std::uint8_t item[]={1,0x20,1,1},accessory[]={1,0x90,1,1};
    std::memcpy(rows.data(),item,4);std::memcpy(rows.data()+16*4,item,4);region(at(SellItems),rows);
    std::memcpy(rows.data(),accessory,4);for(unsigned row:{15u,16u,255u})std::memcpy(rows.data()+row*4,accessory,4);region(at(SellAccessories),rows);
    std::uint32_t basePrice=1234;std::memcpy(memory[ItemTable].data()+0x20+1*0x8c+0x88,&basePrice,4);
    basePrice=456;std::memcpy(memory[ItemTable].data()+0x20+2*0x8c+0x88,&basePrice,4);
    basePrice=800;std::memcpy(memory[AccessoryTable].data()+0x20+1*0x24+0x20,&basePrice,4);
    std::vector<std::uint8_t> owned(512,0);owned[2]=3;region(at(ItemOwned),owned);owned[2]=2;owned[3]=1;region(at(AccessoryOwned),owned);
    put(at(Multiplier),std::uint32_t{100});
    put(BuyQuantity+0x60,std::uint32_t{0x2001});put(BuyQuantity+0x64,std::uint32_t{1234});put(BuyQuantity+0x4c,std::int16_t{1});
    put(SellQuantity+0x60,std::uint32_t{0x2001});put(SellQuantity+0x64,std::uint32_t{308});put(SellQuantity+0x4c,std::int16_t{1});
    region(GilText,encode("No gil"));
}
void drain(){
    decltype(memory) saved;memory.swap(saved);nativeOwner=false;
    if(receiver&&!queued.empty())receiver(queuedHeader,queued);
    memory.swap(saved);nativeOwner=true;queued.clear();
}
std::wstring runHook(unsigned rva,uintptr_t object,const std::function<void()>& change={}){
    auto it=hooks.find(at(rva));
    if(it==hooks.end()||!it->second.first){check(false,"fixture called an uninstalled shop hook");return{};}
    ffx::Event e;e.rva=rva;e.epoch=epoch;e.args[0]=object;it->second.first(e);if(change)change();if(it->second.second)it->second.second(e);
    drain();auto text=spoken;spoken.clear();return text;
}
std::wstring enterList(unsigned rva,uintptr_t object){
    put(object+0x28,std::uint32_t{4});
    return runHook(rva,object,[=]{put(object+0x28,std::uint32_t{5});});
}
}

namespace ffx {
uintptr_t address(unsigned rva){return rva?Base+rva:Base;}
unsigned generation(){return epoch;}
bool copy(uintptr_t source,void* out,size_t size){
    check(nativeOwner,"game memory is only copied on native hook owner");
    for(const auto& [at,bytes]:memory)if(source>=at&&source-at<=bytes.size()&&size<=bytes.size()-(source-at)){
        std::memcpy(out,bytes.data()+(source-at),size);return true;}return false;
}
bool hookAddress(uintptr_t target,unsigned id,Handler before,Handler after){
    check(target==address(id&0x00ffffffu),"hook target follows relocated module base");hooks[target]={before,after};return true;
}
bool outputAt(const std::wstring&,bool,const char*,unsigned){return true;}
void formatLogCapture(LogCapture&,char*,size_t){}
void recordLog(const char*,...){ }
namespace speechq {
void registerDomain(unsigned domain,DomainHandler fn,DomainReset){check(domain==Ffx2ShopDomain,"shop registers dedicated worker domain");receiver=fn;}
bool captureDomain(unsigned domain,const void* data,unsigned bytes,const wchar_t*,unsigned,unsigned current){
    check(nativeOwner,"snapshot queued on native owner");check(domain==Ffx2ShopDomain,"snapshot uses shop domain");
    if(!queueAccepted)return false;
    queued.assign(static_cast<const wchar_t*>(data),bytes/sizeof(wchar_t));queuedHeader.generation=current;return true;
}
bool emitOwned(std::wstring text,const Header&,const char*,bool,bool){check(!nativeOwner,"shop text assembled on preparation worker");spoken=std::move(text);return true;}
}
}

namespace {
#if FFX2_EXPERIMENTAL_LISTS
void tests(){
    using namespace ffx;using namespace ffx::speechq;
    nativeProfile=NativeProfile::Reference;Base=0x400000;hooks.clear();
    check(!installFfx2Shop()&&hooks.empty(),"unverified FFX profile never installs the shop reader");
    nativeProfile=NativeProfile::Ffx2;setup();
    check(installFfx2Shop()&&hooks.size()==5&&receiver,"matching profile and all five prologues install hooks and worker");
    spoken.clear();put(BuyWindow+0x28,std::uint32_t{4});
    auto text=runHook(Buy,BuyWindow,[&]{put(BuyWindow+0x28,std::uint32_t{5});});
    check(text==L"Potion. Price: 1234 gil. Owned: 3. Restores 200 HP.","buy list speaks item, computed gil price, owned count and help line");
    put(BuyWindow+0x4c,std::int16_t{0});text=runHook(Buy,BuyWindow,[&]{put(BuyWindow+0x4c,std::int16_t{1});});
    check(text.find(L"Hi-Potion")!=std::wstring::npos,"buy row change speaks post-callback selection");
    put(BuyWindow+0x30,std::uint16_t{16});put(BuyWindow+0x4c,std::int16_t{15});
    check(enterList(Buy,BuyWindow).find(L"Potion")!=std::wstring::npos,"buy row 15 is valid in its 16-slot stock block");
    put(BuyWindow+0x30,std::uint16_t{17});put(BuyWindow+0x4c,std::int16_t{16});
    check(enterList(Buy,BuyWindow).empty(),"buy row 16 exceeds the 16-slot stock bound");
    put(BuyWindow+0x30,std::uint16_t{3});put(BuyWindow+0x4c,std::int16_t{0});
    check(runHook(Buy,BuyWindow,[&]{put(BuyWindow+0x4c,std::int16_t{-1});}).empty(),"negative buy row suppressed");
    put(BuyWindow+0x4c,std::int16_t{0});put(BuyWindow+0x28,std::uint32_t{6});
    check(runHook(Buy,BuyWindow).empty(),"cancel/closed phase suppressed");put(BuyWindow+0x28,std::uint32_t{5});
    put(BuyWindow+0x42,std::uint8_t{0});check(enterList(Buy,BuyWindow).empty(),"hidden buy row suppressed");put(BuyWindow+0x42,std::uint8_t{1});
    put(BuyWindow+0x46,std::uint8_t{0});put(BuyWindow+0x4c,std::int16_t{1});
    auto hiPotion=memory[ItemTable];std::uint32_t zeroPrice=0;std::memcpy(hiPotion.data()+0x20+2*0x8c+0x88,&zeroPrice,4);region(ItemTable,hiPotion);
    text=enterList(Buy,BuyWindow);check(text.find(L"Hi-Potion. Price: 0 gil")!=std::wstring::npos,"zero price stays explicit and does not infer a purchase");
    put(BuyWindow+0x4c,std::int16_t{2});text=enterList(Buy,BuyWindow);
    check(text.find(L"Ring. Price: 800 gil")!=std::wstring::npos,"buy accessory uses its own record and price field");
    put(BuyWindow+0x30,std::uint16_t{4});put(BuyWindow+0x4c,std::int16_t{3});
    check(enterList(Buy,BuyWindow).empty(),"unstocked row id is suppressed");put(BuyWindow+0x30,std::uint16_t{3});
    put(BuyWindow+0x4c,std::int16_t{0});put(ParentBuy+0x48,std::int8_t{0});
    check(enterList(Buy,BuyWindow).empty(),"inactive parent window suppresses selection");put(ParentBuy+0x48,std::int8_t{1});
    auto listPtr=memory[at(BuyList)];put(at(BuyList),std::uint32_t{BuyWindow+4});
    check(enterList(Buy,BuyWindow).empty(),"selection from a different shop list object is suppressed");
    std::memcpy(memory[at(BuyList)].data(),listPtr.data(),listPtr.size());
    put(BuyWindow+0x28,std::uint32_t{6});check(runHook(Buy,BuyWindow).empty(),"cancel remains silent");
    put(BuyWindow+0x28,std::uint32_t{4});text=runHook(Buy,BuyWindow,[&]{put(BuyWindow+0x28,std::uint32_t{5});});
    check(text.find(L"Potion")!=std::wstring::npos,"re-entry after cancel speaks the focused row once");
    put(SellWindow+0x28,std::uint32_t{4});put(SellWindow+0x46,std::uint8_t{0});
    text=runHook(Sell,SellWindow,[&]{put(SellWindow+0x28,std::uint32_t{5});});
    check(text.find(L"Potion. Price: 308 gil")!=std::wstring::npos&&text.find(L"Owned: 3")!=std::wstring::npos,"sell item price and guarded owned count");
    put(SellWindow+0x46,std::uint8_t{2});text=enterList(Sell,SellWindow);
    check(text.find(L"Ring. Price: 200 gil")!=std::wstring::npos&&text.find(L"Equipped: 1")!=std::wstring::npos,"sell accessory and optional equipped count");
    put(SellWindow+0x30,std::uint16_t{256});put(SellWindow+0x4c,std::int16_t{16});
    text=enterList(Sell,SellWindow);check(text.find(L"Ring")!=std::wstring::npos,"sell row 16 is supported within the 256-row physical table bound");
    put(SellWindow+0x4c,std::int16_t{15});check(enterList(Sell,SellWindow).find(L"Ring")!=std::wstring::npos,"sell row 15 is supported");
    put(SellWindow+0x4c,std::int16_t{255});check(enterList(Sell,SellWindow).find(L"Ring")!=std::wstring::npos,"sell row 255 is supported at the physical bound");
    put(SellWindow+0x4c,std::int16_t{256});check(enterList(Sell,SellWindow).empty(),"sell row beyond the physical 256-row bound suppressed");
    put(SellWindow+0x30,std::uint16_t{2});put(SellWindow+0x4c,std::int16_t{0});
    put(BuyQuantity+0x4c,std::int16_t{2});text=runHook(BuyQty,BuyQuantity,[&]{put(BuyQuantity+0x4c,std::int16_t{3});});
    check(text==L"Quantity 3. Total: 3702 gil","buy quantity update speaks changed amount and total");
    put(BuyQuantity+0x4c,std::int16_t{2});text=runHook(BuyQty,BuyQuantity,[&]{put(BuyQuantity+0x4c,std::int16_t{1});});
    check(text==L"Quantity 1. Total: 1234 gil","buy quantity lower endpoint accepted");
    put(BuyQuantity+0x4c,std::int16_t{98});text=runHook(BuyQty,BuyQuantity,[&]{put(BuyQuantity+0x4c,std::int16_t{99});});
    check(text==L"Quantity 99. Total: 122166 gil","buy quantity upper endpoint accepted");
    put(BuyQuantity+0x4c,std::int16_t{100});check(runHook(BuyQty,BuyQuantity).empty(),"quantity above 99 suppressed");
    put(BuyQuantity+0x4c,std::int16_t{0});check(runHook(BuyQty,BuyQuantity).empty(),"zero quantity suppressed");
    put(SellQuantity+0x4c,std::int16_t{1});text=runHook(SellQty,SellQuantity,[&]{put(SellQuantity+0x4c,std::int16_t{2});});
    check(text==L"Quantity 2. Total: 616 gil","sell quantity update speaks total from unit price");
    put(SellQuantity+0x4c,std::int16_t{98});text=runHook(SellQty,SellQuantity,[&]{put(SellQuantity+0x4c,std::int16_t{99});});
    check(text==L"Quantity 99. Total: 30492 gil","sell quantity upper endpoint accepted");
    put(BuyQuantity+0x28,std::uint32_t{4});check(runHook(BuyQty,BuyQuantity).empty(),"quantity confirmation does not invent success speech");
    auto msg=hooks.find(at(Message));check(msg!=hooks.end()&&msg->second.first,"shared error callback is hooked");
    if(msg!=hooks.end()){Event e;e.epoch=epoch;e.args[0]=GilText;e.caller=at(GilCaller);msg->second.first(e);drain();
        check(spoken==L"No gil","exact insufficient-gil caller copies game text");spoken.clear();e.caller=at(GilCaller+1);msg->second.first(e);drain();check(spoken.empty(),"other shared-message callers are ignored");}
    check(runHook(Sell,SellWindow).empty(),"idle sell focus stays silent");
    put(SellWindow+0x46,std::uint8_t{0});memory[at(SellItems)][2]=0;
    check(enterList(Sell,SellWindow)==L"Potion. Price: 308 gil. Restores 200 HP.","sell item with hidden stock omits the count");
    memory[at(SellItems)][3]=0;
    check(enterList(Sell,SellWindow).empty(),"undrawn sell name and price are silent");
    put(BuyQuantity+0x4c,std::int16_t{1});put(BuyQuantity+0x64,0u);put(BuyQuantity+0x28,2u);
    check(runHook(BuyQty,BuyQuantity,[&]{put(BuyQuantity+0x28,3u);})==L"Quantity 1. Total: 0 gil","quantity entry speaks first amount and zero total");
    check(runHook(BuyQty,BuyQuantity).empty(),"unchanged quantity stays silent");
    check(runHook(BuyQty,BuyQuantity,[&]{put(BuyQuantity+0x28,6u);}).empty(),"quantity cancellation stays silent");
    auto savedCharset=memory[Charset];memory[Charset][100]=0xff;
    check(enterList(Buy,BuyWindow).empty(),"malformed charset suppresses decoded shop speech");region(Charset,savedCharset);
    queueAccepted=false;put(BuyWindow+0x28,std::uint32_t{4});
    check(runHook(Buy,BuyWindow,[&]{put(BuyWindow+0x28,std::uint32_t{5});}).empty(),"queue pressure drops the owned packet without native speech");queueAccepted=true;
    // Queue a packet, retire it, then dispatch it on the worker.
    auto buyHook=hooks.at(at(Buy));Event stale;stale.epoch=epoch;stale.args[0]=BuyWindow;put(BuyWindow+0x28,std::uint32_t{4});
    buyHook.first(stale);put(BuyWindow+0x28,std::uint32_t{5});buyHook.second(stale);
    check(!queued.empty(),"stale-generation check starts with a queued packet");
    ++epoch;drain();check(spoken.empty(),"generation change drops stale shop packet");
    // One mismatch must prevent all hooks from installing.
    Base=0x500000;setup();memory[at(Buy)][0]=0;check(!installFfx2Shop()&&hooks.empty(),"mismatched relocated prologue refuses installation");
    // The prologue absolute operands relocate with the executable base.
    Base=0x600000;setup();check(installFfx2Shop()&&hooks.size()==5,"relocated module prologues install against the relocated base");
    // Short native ranges/records or absent name/price bytes do not produce a row.
    auto shortTable=memory[ItemTable];std::uint32_t shortStride=0x24;std::memcpy(shortTable.data()+20,&shortStride,4);region(ItemTable,shortTable);
    check(enterList(Buy,BuyWindow).empty(),"item record stride too short refuses price and name");
    setup();installFfx2Shop();auto missing=memory[ItemTable];missing.resize(0x134);region(ItemTable,missing);
    check(enterList(Buy,BuyWindow).empty(),"missing native item fields suppress row speech");
    // Main-story hash gate is complemented by its runtime story-mode guard.
    setup();installFfx2Shop();put(at(Ffx2Only::StoryMode),std::uint32_t{1});
    check(enterList(Buy,BuyWindow).empty(),"non-main-story mode suppresses shop selection speech");
}
#else
void tests(){
    using namespace ffx;nativeProfile=NativeProfile::Ffx2;setup();
    check(!installFfx2Shop()&&hooks.empty()&&!receiver,"default build keeps the shop reader off");
}
#endif
}
int main(){tests();std::printf("FFX-2 shop fixture: %d checks, %d failures.\n",checks,failures);return failures?1:0;}
