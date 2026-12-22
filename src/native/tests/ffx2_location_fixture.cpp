#include "../ffx2_location.hpp"
#include "../x2_boot.hpp"
#include "../events.hpp"
#include "../profile.hpp"
#include "../speech_domains.hpp"
#include <algorithm>
#include <cstdio>
#include <cstring>
#include <map>
#include <string>
#include <vector>

#ifndef FFX2_EXPERIMENTAL_NAVIGATION
#define FFX2_EXPERIMENTAL_NAVIGATION 0
#endif

namespace {
int checks=0,failures=0;
bool nativeOwner=true,queueAccepted=true;
unsigned epoch=7;
ffx::speechq::DomainHandler receiver=nullptr;
struct Queued {std::wstring owned;ffx::speechq::Header header{};};
std::vector<Queued> queued;
std::wstring spoken;
std::map<uintptr_t,std::vector<unsigned char>> memory;
void check(bool ok,const char* name) {++checks;if(!ok){++failures;std::fprintf(stderr,"FAIL: %s\n",name);}}
template<class T> void put(uintptr_t at,T value) {
    auto& bytes=memory[at];bytes.resize(sizeof value);std::memcpy(bytes.data(),&value,sizeof value);
}
uintptr_t bytesBase(uintptr_t at) {
    auto i=memory.upper_bound(at);if(i==memory.begin())return at;--i;
    return at-i->first<=i->second.size()?i->first:at;
}
template<class T> void write(uintptr_t at,const T& value) {
    const auto base=bytesBase(at);auto& bytes=memory[base];
    const auto offset=static_cast<std::size_t>(at-base);
    if(offset+sizeof value>bytes.size())bytes.resize(offset+sizeof value);
    std::memcpy(bytes.data()+offset,&value,sizeof value);
}
}
namespace ffx {
uintptr_t address(unsigned rva) {return 0x400000+rva;}
unsigned generation(){return epoch;}
bool nativeGameThread(){return nativeOwner;}
bool hookAddress(uintptr_t,unsigned,Handler,Handler){return false;}
bool copy(uintptr_t source,void* out,size_t count) {
    check(nativeOwner,"native memory copied on owner");
    for(const auto& entry:memory) if(source>=entry.first && source-entry.first<=entry.second.size() &&
        count<=entry.second.size()-(source-entry.first)) {
        std::memcpy(out,entry.second.data()+source-entry.first,count);return true;
    }
    return false;
}
void formatLogCapture(LogCapture&,char*,size_t){}
namespace speechq {
void registerDomain(unsigned domain,DomainHandler fn,DomainReset) {
    check(domain==Ffx2LocationDomain,"location worker domain registered");receiver=fn;
}
bool captureDomain(unsigned domain,const void* data,unsigned bytes,const wchar_t*,unsigned,unsigned current) {
    check(nativeOwner,"owned location snapshot queued by native owner");
    check(domain==Ffx2LocationDomain,"location snapshot uses location domain");
    if(!queueAccepted)return false;
    Queued item;item.owned.assign(static_cast<const wchar_t*>(data),bytes/sizeof(wchar_t));item.header.generation=current;
    queued.push_back(std::move(item));return true;
}
bool emitOwned(std::wstring text,const Header&,const char*,bool,bool) {
    check(!nativeOwner,"location decoding and speech happen on worker");spoken=std::move(text);return true;
}
}
}

namespace {
using namespace ffx;
constexpr uintptr_t Bank=0x700000,Table=0x710000,Charset=0x720000;
constexpr unsigned EncodedCapacity=256;
const std::string Glyphs=" .:,'ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789!?-()/&";
std::vector<unsigned char> charset() {
    std::vector<unsigned char> out(Glyphs.begin(),Glyphs.end());
    for(unsigned i=0;i<118;++i){out.push_back(0xc3);out.push_back(0xa9);}
    return out;
}
std::vector<unsigned char> encode(const std::string& text) {
    std::vector<unsigned char> out;
    for(char c:text)out.push_back(static_cast<unsigned char>(0x30+Glyphs.find(c)));
    out.push_back(0);return out;
}
void setWord(uintptr_t at,unsigned short value) {write(at,value);}
void setPointer(uintptr_t at,uintptr_t value) {write(at,value);}
void setup() {
    memory.clear();queued.clear();spoken.clear();
    const auto save=address(ffx2Rva(Ffx2Only::FieldSave));
    put(save+0xd6,std::uint8_t{0});setWord(save+0xe,0);
    setPointer(address(ffx2Rva(Ffx2Only::TextBanks)),Bank);setPointer(Bank+0x2c,Table);
    put(address(ffx2Rva(Ffx2Only::FieldLanguageFlags)),std::uint32_t{0});
    setPointer(address(ffx2Rva(Ffx2Only::Charset)),Charset);memory[Charset]=charset();
    std::vector<unsigned char> table(16,0);
    const unsigned short header=16;std::memcpy(table.data(),&header,2);
    const auto add=[&](unsigned index,unsigned language,const std::string& text,unsigned offset) {
        const auto at=index*4+language*2;const auto word=static_cast<unsigned short>(offset);
        std::memcpy(table.data()+at,&word,2);const auto bytes=encode(text);
        if(table.size()<offset+bytes.size())table.resize(offset+bytes.size());
        std::memcpy(table.data()+offset,bytes.data(),bytes.size());
    };
    add(0,0,"Besaid",16);add(0,1,"Zanarkand",24);
    add(1,0,"Kilika",36);add(1,1,"Luca",44);
    memory[Table]=std::move(table);
}
void drain(unsigned index=0) {
    if(index>=queued.size())return;
    nativeOwner=false;receiver(queued[index].header,queued[index].owned);nativeOwner=true;
}
}

int main() {
    using namespace ffx;
    nativeProfile=NativeProfile::Reference;
    installFfx2Location();
    check(receiver==nullptr,"non-FFX-2 profile installs no location worker");
#if FFX2_EXPERIMENTAL_NAVIGATION
    nativeProfile=NativeProfile::Ffx2;setup();installFfx2Location();
    check(receiver!=nullptr,"experimental FFX-2 profile registers location worker");
    observeFfx2Location(epoch,10);check(queued.size()==1,"first area is captured");
    const auto originalTable=memory[Table];memory[Table].assign(memory[Table].size(),0);
    drain();check(spoken==L"Besaid","worker decodes the owned native area snapshot");memory[Table]=originalTable;
    observeFfx2Location(epoch,10);check(queued.size()==1,"same epoch, room and area are deduplicated");
    observeFfx2Location(epoch,10,true);check(queued.size()==2,"repeat request recaptures the current area");
    put(address(ffx2Rva(Ffx2Only::FieldLanguageFlags)),std::uint32_t{1u<<3});
    observeFfx2Location(epoch,11);drain(2);check(spoken==L"Zanarkand","language bit selects the second offset");
    const auto save=address(ffx2Rva(Ffx2Only::FieldSave));
    put(save+0xd6,std::uint8_t{1});setWord(save+0xd4,1);
    observeFfx2Location(epoch,12);drain(3);check(spoken==L"Luca","alternate FieldSave area field is selected");
    queueAccepted=false;put(address(ffx2Rva(Ffx2Only::FieldLanguageFlags)),std::uint32_t{0});
    put(save+0xd6,std::uint8_t{0});setWord(save+0xe,1);
    observeFfx2Location(epoch,13);check(queued.size()==4,"queue refusal does not retain a false dedup marker");
    queueAccepted=true;observeFfx2Location(epoch,13);check(queued.size()==5,"queue refusal retries the same observation");
    drain(4);check(spoken==L"Kilika","retried capture is delivered");
    setWord(save+0xe,0);observeFfx2Location(epoch,19);check(queued.size()==6,"area A queues before an unreadable transition");
    memory.erase(Table);setWord(save+0xe,1);observeFfx2Location(epoch,20);
    memory[Table]=originalTable;setWord(save+0xe,0);observeFfx2Location(epoch,19);
    check(queued.size()==7,"returning to A retries after unreadable B retired the first A packet");
    drain(5);check(spoken==L"Kilika","stale first A packet is suppressed");
    drain(6);check(spoken==L"Besaid","fresh A packet is spoken after the failed B capture");
    // An older queued packet cannot speak after a newer room observation,
    // even when that newer native capture fails.
    spoken.clear();put(save+0xd6,std::uint8_t{0});setWord(save+0xe,0);
    observeFfx2Location(epoch,14);memory.erase(Table);observeFfx2Location(epoch,15);
    drain(7);check(spoken.empty(),"failed newer-room capture still retires stale packets");
    memory[Table]=originalTable;
    setWord(save+0xe,4);observeFfx2Location(epoch,16);
    check(queued.size()==8,"area index beyond the table count is rejected");
    setWord(save+0xe,0);setWord(Table,0);observeFfx2Location(epoch,17);
    check(queued.size()==8,"string offset before the table header is rejected");
    memory[Table]=originalTable;observeFfx2Location(epoch,17);
    check(queued.size()==9,"incomplete table capture retries after the source is ready");
    auto unterminated=originalTable;unterminated.resize(16+EncodedCapacity);
    std::fill(unterminated.begin()+16,unterminated.end(),std::uint8_t{0x30});memory[Table]=unterminated;
    observeFfx2Location(epoch,18);check(queued.size()==9,"unterminated encoded name is rejected");
    memory[Table]=originalTable;observeFfx2Location(epoch,18);
    check(queued.size()==10,"incomplete encoded name is retried");drain(9);
    check(spoken==L"Besaid","retried complete name is decoded on the worker");
    nativeOwner=false;observeFfx2Location(epoch,16);nativeOwner=true;
    check(queued.size()==10,"off-owner observation does not read or queue native data");
    spoken.clear();observeFfx2Location(epoch,19);suspendFfx2Location();drain(10);
    check(spoken.empty(),"control loss retires a queued announcement without a room change");
    observeFfx2Location(epoch,19);drain(11);
    check(spoken==L"Besaid","field reentry retries the interrupted room name");
    suspendFfx2Location();observeFfx2Location(epoch,19);
    check(queued.size()==12,"completed arrival stays deduplicated across a pause");
    {
        // Real US glyph rows: 0x3a space, 0x50 A, 0x70 a. Same glyph and byte counts.
        std::string us(192,'\0');us[0x3a-0x30]=' ';
        for(char c='A';c<='Z';++c)us[0x20+c-'A']=c;
        for(char c='a';c<='z';++c)us[0x40+c-'a']=c;
        unsigned singles=53;
        std::vector<unsigned char> bytes;
        for(char c:us) {
            if(c)bytes.push_back(static_cast<unsigned char>(c));
            else if(singles<Glyphs.size()){bytes.push_back('#');++singles;}
            else {bytes.push_back(0xc3);bytes.push_back(0xa9);}
        }
        memory[Charset]=bytes;
    }
    put(address(ffx2Rva(Ffx2Only::LastMissionFlag)),std::uint8_t{1});
    observeFfx2Location(epoch,21);drain(12);
    check(spoken==L"Iutycyr Tower","Last Mission names its island instead of the stale area");
#else
    nativeProfile=NativeProfile::Ffx2;setup();installFfx2Location();
    observeFfx2Location(epoch,10);check(receiver==nullptr && queued.empty(),"default build installs no location capture");
#endif
    std::printf("FFX-2 location fixture (%s): %d checks, %d failures.\n",
        FFX2_EXPERIMENTAL_NAVIGATION?"experiment":"default-off",checks,failures);
    return failures?1:0;
}
