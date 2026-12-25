// Native adapter host with synthetic memory, hooks and speech preparation.
#include "../ffx2_field_text.hpp"
#include "../profile.hpp"
#include "../events.hpp"
#include "../log_capture.hpp"
#include "../settings.hpp"
#include <chrono>
#include "../speech_domains.hpp"
#include "../ffx2_gagazet.hpp"
#include <cstdio>
#include <cstring>
#include <map>

namespace {
constexpr uintptr_t Base=0x10000000,Window=0x20000000,Text=0x21000000,Charset=0x22000000;
constexpr unsigned Windows=0x18ceb20,Ready=0x39b9f0,Open=0x396280,SetText=0x396fc0,Choice=0x3926e0,Number=0x392490;
struct Listener {ffx::Handler before,after;};
std::map<unsigned,Listener> hooks;
std::map<uintptr_t,std::vector<uint8_t>> memory;
ffx::speechq::DomainHandler receiver=nullptr,missionReceiver=nullptr;
ffx::speechq::DomainHandler liftReceiver=nullptr;
struct Pending {ffx::speechq::DomainHandler handler;ffx::speechq::Header header{};std::wstring data;};
std::vector<Pending> pending;
std::vector<std::wstring> spoken;
std::vector<bool> interruptions;
std::vector<float> tones;
unsigned epoch=1, liftLogs=0;
bool accept=true;
void (*readTimer)(bool)=nullptr;
bool (*timerAvailable)()=nullptr;
int failures=0;
void expect(bool value,const char* what) {if(!value) {++failures;std::fprintf(stderr,"FAIL: %s\n",what);}}
template<class T> void put(uintptr_t base,unsigned offset,T value) {std::memcpy(memory[base].data()+offset,&value,sizeof(value));}
void invoke(unsigned rva,uintptr_t argument) {
    const auto it=hooks.find(rva);if(it==hooks.end()) {expect(false,"expected hook installed");return;}
    ffx::Event e;e.args[0]=argument;e.epoch=epoch;e.rva=ffx::ffx2HookId(rva);
    if(it->second.before) it->second.before(e);
    if(it->second.after) it->second.after(e);
}
void drain() {auto packets=std::move(pending);pending.clear();for(const auto& p:packets) if(p.handler) p.handler(p.header,p.data);}
void image() {
    memory.clear();
    const std::map<unsigned,std::vector<uint8_t>> code={
        {SetText,{0x55,0x8b,0xec,0x83,0x3d}},
        {Open,{0x55,0x8b,0xec,0x56,0x8b,0x75,0x08}},
        {Ready,{0x55,0x8b,0xec,0x81,0xec,0x14,0x01,0x00,0x00}},
        {Choice,{0x55,0x8b,0xec,0x8b,0x55,0x08,0x66,0xa1}},
        {0x3350a0,{0x55,0x8b,0xec,0xff,0x75,0x10,0xff,0x75,0x08,0xe8,0x32,0x38,0xff,0xff}},
        {Number,{0x55,0x8b,0xec,0x83,0xec,0x14}},
    };
    for(const auto& entry:code) memory[Base+entry.first]=entry.second;
    memory[Base+Windows].resize(8*4);put<uint32_t>(Base+Windows,0,Window);
    memory[Base+0x9eade0].resize(4);put<uint32_t>(Base+0x9eade0,0,Charset);
    memory[Base+0x12ef654].resize(4);
    memory[Charset].assign(0x80,'x');memory[Charset][0]=' ';memory[Charset][1]='A';memory[Charset][2]='B';memory[Charset].push_back(0);
    memory[Window].resize(0x5a0);memory[Window][0]=1;memory[Window][1]=0;
    put<uint32_t>(Window,0xf4,Text);
    memory[Text]={0x31,0x01,0x32,0};
}
}
namespace ffx {
uintptr_t address(unsigned rva) {return Base+profileRva(rva);}
bool copy(uintptr_t source,void* out,size_t size) {
    for(const auto& entry:memory) if(source>=entry.first && source-entry.first<=entry.second.size() && size<=entry.second.size()-(source-entry.first)) {
        std::memcpy(out,entry.second.data()+(source-entry.first),size);return true;
    }
    return false;
}
unsigned generation() {return epoch;}
void recordLog(const char*,...) {}
bool nativeGameThread() {return true;}
bool nativeReaderResourcesReady() noexcept {return true;}
#if FFX2_EXPERIMENTAL_FIELD_TEXT
void navAudioTimingBeep(float hz,unsigned sampleEpoch,Setting gate) {
    expect(sampleEpoch==epoch,"tone uses the observed epoch");
    if(setting(gate)) tones.push_back(hz);
}
void navAudioCancelGagazetBeep() {}
#endif
void hotkeyChordWhen(unsigned key,bool shift,void(*action)(bool),bool(*available)(),bool) {
    expect(key=='T' && !shift && !readTimer,"one plain T binding for field review");
    readTimer=action;timerAvailable=available;
}
bool hookAddress(uintptr_t target,unsigned id,Handler before,Handler after) {
    expect(target==Base+(id&0x00ffffff),"hook id retains X-2 address");hooks[id&0x00ffffff]={before,after};return true;
}
namespace speechq {
DomainHandler& route(unsigned id) {return id==Ffx2LiftDomain?liftReceiver:id==Ffx2MissionDomain?missionReceiver:receiver;}
void registerDomain(unsigned id,DomainHandler handler,DomainReset) {route(id)=handler;}
bool captureDomain(unsigned id,const void* data,unsigned bytes,const wchar_t*,unsigned,unsigned capturedEpoch) {
    if(!accept) return false;
    Pending p;p.handler=route(id);p.header.generation=capturedEpoch;p.header.queuedAt=GetTickCount64();
    p.data.assign(static_cast<const wchar_t*>(data),bytes/sizeof(wchar_t));pending.push_back(std::move(p));return true;
}
bool emitOwned(std::wstring text,const Header&,const char*,bool,bool interrupt) {
    if(text.empty()) return false;
    spoken.push_back(std::move(text));interruptions.push_back(interrupt);return true;
}
}
}
#if FFX2_EXPERIMENTAL_FIELD_TEXT
void reviewChecks() {
    image();memory[Base+0x9f68a0]={0};memory[Base+0x9c5570]={0};
    invoke(Open,0);invoke(Ready,Window);
    expect(!timerAvailable(),"T waits for the worker to remember the prompt");
    drain();spoken.clear();
    expect(timerAvailable(),"T reviews the open dialogue");
    memory[Text][0]=0x32;
    if(timerAvailable()) readTimer(false);
    expect(spoken.empty(),"T defers speech to preparation");
    drain();
    expect(spoken==std::vector<std::wstring>{L"A"} && interruptions.back(),"T repeats only the owned revealed prompt");
    spoken.clear();
    memory[Window][0]=0;expect(!timerAvailable(),"closed window releases T");memory[Window][0]=1;
    memory[Base+0x9f68a0]={1};expect(!timerAvailable(),"battle retains T");memory[Base+0x9f68a0]={0};
    put<uint32_t>(Window,0xf4,Text+2);expect(!timerAvailable(),"unprepared page cannot review old text");
    put<uint32_t>(Window,0xf4,Text);
    if(timerAvailable()) readTimer(false);
    invoke(SetText,0);drain();expect(spoken.empty() && !timerAvailable(),"replacement retires a queued review");
    memory[Text]={0x31,0x10,0x30,0x32,0};
    invoke(Ready,Window);drain();
    expect(spoken==std::vector<std::wstring>{L"A"} && !timerAvailable(),"selector without focus speaks its prompt but releases T");
    memory[Window][0x146]=1;put<uint16_t>(Window,0x144,1);
    invoke(Ready,Window);drain();expect(!timerAvailable(),"choice focus is not a dialogue review");
    image();memory[Base+0x9f68a0]={0};memory[Base+0x9c5570]={0};invoke(Open,0);invoke(Ready,Window);drain();
    expect(timerAvailable(),"a new dialogue can reclaim T after a choice");
    memory[Window][0x146]=1;put<uint16_t>(Window,0x144,1);invoke(Ready,Window);drain();
    memory[Window][0x146]=0;invoke(Ready,Window);
    expect(pending.size()==1,"losing focus recaptures the same page serial");
    drain();expect(!timerAvailable(),"a recapture cannot review the earlier version of the same page");
    invoke(Open,0);invoke(Ready,Window);drain();
    ++epoch;expect(!timerAvailable(),"load retires the current page");
    spoken.clear();image();
}
// Name tokens: character records 0xa04ffc, item text 0x9f8170, text bank 0x12d6200.
constexpr uintptr_t ItemTable=0x23000000,Bank=0x24000000,BankTable=0x25000000,AltNames=0x26000000;
constexpr uintptr_t IconConfig=0x2c000000,IconName=0x2f000000,SecondIconName=0x2f001000;
void macroImage();
void iconBindings(bool pad,bool alternate,unsigned action,unsigned nativeIndex,const char* label) {
    memory[Base+0x16bbec0].assign(4,0);put<uint32_t>(Base+0x16bbec0,0,IconConfig);
    memory[IconConfig].assign(0x400,0);
    put<uint32_t>(IconConfig,(alternate?0x2e8:0x1a4)+4*(action+(pad?14:0)),nativeIndex);
    memory[Base+0x9c59ec].assign(4,0);put<uint32_t>(Base+0x9c59ec,0,pad?1u:0u);
    memory[Base+0x9c5570].assign(1,0);memory[Base+0x9c5570][0]=alternate?1:0;
    const uintptr_t table=Base+(pad?0x9c00a0:0x9c0600);
    memory[table].assign((nativeIndex+1)*4,0);
    put<uint32_t>(table,4*nativeIndex,IconName);
    memory[IconName].assign(label,label+std::strlen(label));memory[IconName].push_back(0);
}
void iconChecks() {
    using namespace ffx;
    spoken.clear();image();macroImage();
    // Build a styled heading from a private alphabet. The binding is owned
    // at capture time, before either the page or the native key name changes.
    iconBindings(false,false,5,22,"K");
    auto& heading=memory[Text];
    heading={9,0x47,3,7,0x4c,10,0x55};
    uint8_t glyph=0x60;
    for(const char letter:std::string("Cloud Lab")) {
        memory[Charset][glyph-0x30]=static_cast<uint8_t>(letter);
        heading.push_back(glyph++);
    }
    heading.insert(heading.end(),{10,0x59,3,7,0xdc,11,0x36,0});
    invoke(Open,0);invoke(Ready,Window);
    memory[IconName]={'Z',0};heading.clear();drain();
    expect(spoken==std::vector<std::wstring>{L"Cloud Lab K"},"style operands skipped and focused key retained");

    spoken.clear();image();macroImage();iconBindings(true,true,8,12,"D-pad Up");
    memory[Text]={0x0b,0x32,0};invoke(Open,0);invoke(Ready,Window);drain();
    expect(spoken==std::vector<std::wstring>{L"D-pad Up"},"alternate pad layout and remapped action select the pad label snapshot");
    spoken.clear();image();macroImage();iconBindings(false,false,10,7,"Confirm");
    memory[Text]={0x0b,0x33,0};invoke(Open,0);invoke(Ready,Window);drain();
    expect(spoken==std::vector<std::wstring>{L"Confirm"},"icon 33 resolves through action 10 and its active key binding");

    for(bool pad:{false,true}) {
        spoken.clear();image();macroImage();iconBindings(pad,false,10,7,pad?"D-pad Right":"D");
        // The Deck uses a leading action icon, a space and a short label.
        memory[Charset][0x3a-0x30]=' ';memory[Charset][0x69-0x30]='Z';
        memory[Charset][0x7e-0x30]='o';memory[Charset][0x7c-0x30]='m';
        memory[Text]={9,0x30,3,0x0b,0x33,0x3a,0x69,0x7e,0x7e,0x7c,0};
        memory[Base+0x9f68a0]={0};memory[Base+0x9f8510]={static_cast<uint8_t>(pad?219:206),0};
        put<uint32_t>(Base+Windows,5*4,Window);memory[Window][1]=5;
        invoke(Open,5);invoke(Ready,Window);drain();
        expect(spoken==std::vector<std::wstring>{pad?L"Zoom. Press D-pad Right.":L"Zoom. Press D."},
            "Deck legend separates the active device binding from its action");
    }
    spoken.clear();image();macroImage();iconBindings(false,false,8,12,"Up");
    put<uint32_t>(IconConfig,0x1a4+4*10,7);
    put<uint32_t>(Base+0x9c0600,4*7,SecondIconName);
    memory[SecondIconName]={'R','i','g','h','t',0};memory[Text]={0x0b,0x32,0x0b,0x33,0};
    invoke(Open,0);invoke(Ready,Window);drain();
    expect(spoken==std::vector<std::wstring>{L"Up Right"},"adjacent action icons have separate captured labels");

    // Token 40 cycles through the four direction actions on screen.
    spoken.clear();image();macroImage();
    memory[IconConfig].assign(0x400,0);
    {
        const char* labels[]={"Up","Right","Down","Left"};
        iconBindings(false,false,0,20,labels[0]);
        for(unsigned action=1;action<4;++action) {
            const uintptr_t name=SecondIconName+action*0x100;
            put<uint32_t>(IconConfig,0x1a4+4*action,20+action);
            memory[Base+0x9c0600].resize((24)*4,0);
            put<uint32_t>(Base+0x9c0600,4*(20+action),name);
            memory[name].assign(labels[action],labels[action]+std::strlen(labels[action]));memory[name].push_back(0);
        }
    }
    memory[Text]={0x0b,0x40,0};invoke(Open,0);invoke(Ready,Window);drain();
    expect(spoken==std::vector<std::wstring>{L"Up/Right/Down/Left"},"cycling direction icon speaks all four bound directions");

    spoken.clear();image();macroImage();iconBindings(false,false,5,36,"");
    memory[Text]={0x0b,0x36,0};invoke(Open,0);invoke(Ready,Window);drain();
    expect(spoken.empty(),"missing key label keeps icon page silent");
    memory[IconName]={'X',0};invoke(Ready,Window);drain();
    expect(spoken==std::vector<std::wstring>{L"X"},"a newly ready binding speaks the same open page");
    spoken.clear();image();macroImage();iconBindings(false,false,5,36,"Enter");
    memory[Text]={0x0b};invoke(Open,0);invoke(Ready,Window);drain();
    expect(spoken.empty(),"truncated icon operand keeps page silent");
    spoken.clear();image();macroImage();iconBindings(false,false,5,36,"Enter");
    memory[Text]={0x31,0x07};invoke(Open,0);invoke(Ready,Window);drain();
    expect(spoken.empty(),"truncated visual-control operand keeps page silent");
}
void macroImage() {
    memory[Base+0x12bf6d4].assign(4,0);memory[Base+0xa0eb74].assign(4,0);
    memory[Base+0xa04ffc].assign(0x17*40,0);memory[Base+0xa04ffc][40]=0x31;memory[Base+0xa04ffc][41]=0x32;
    const uint32_t item[]={1,0,0,0,3,8,0x20,0x20};
    memory[ItemTable].assign(0x40,0);std::memcpy(memory[ItemTable].data(),item,sizeof item);
    memory[ItemTable].insert(memory[ItemTable].end(),{0x32,0x31,0});
    memory[Base+0x9f8170].resize(4);put<uint32_t>(Base+0x9f8170,0,ItemTable);
    memory[Base+0x12d6200].resize(4);put<uint32_t>(Base+0x12d6200,0,Bank);
    memory[Bank].assign(0x40,0);put<uint32_t>(Bank,0x2c,BankTable);
    memory[BankTable]={8,0,0,0,10,0,0,0,0x31,0,0x32,0x32,0};
    memory[AltNames].assign(80,0);memory[AltNames][40]=0x32;
}
void macroChecks() {
    using namespace ffx;
    spoken.clear();image();macroImage();
    memory[Text]={0x31,0x13,0x31,0x30,0x16,0x32,0x30,0x1e,0x31,0};
    invoke(Open,0);invoke(Ready,Window);drain();
    expect(spoken==std::vector<std::wstring>{L"AAB BA BB"},"character, item and bank names replace their tokens");
    memory[Charset][0x4a-0x30]=':';
    memory[Text]={0x13,0x31,0x03,0x32,0x13,0x31,0x03,0x31,0};invoke(Open,0);invoke(Ready,Window);drain();
    expect(spoken.size()==2 && spoken.back()==L"AB: BAB A","a leading speaker name gets a colon, later names do not");
    memory[Text]={0x31,0x13,0x31,0x03,0x32,0};invoke(Open,0);invoke(Ready,Window);drain();
    expect(spoken.size()==3 && spoken.back()==L"AAB B","a name after text is not a speaker");
    memory[Text]={0x09,0x30,0x13,0x31,0x03,0x32,0};invoke(Open,0);invoke(Ready,Window);drain();
    expect(spoken.size()==4 && spoken.back()==L"AB: B","a speaker after a layout token gets a colon");
    spoken.pop_back();spoken.pop_back();spoken.pop_back();memory[Charset][0x4a-0x30]='x';
    put<uint32_t>(Base+0x12bf6d4,0,1);put<uint32_t>(Base+0xa0eb74,0,AltNames);
    memory[Text]={0x13,0x31,0};invoke(Open,0);invoke(Ready,Window);drain();
    expect(spoken.size()==2 && spoken.back()==L"B","name table index selects the other name table");
    put<uint32_t>(Base+0x12bf6d4,0,17);invoke(Open,0);invoke(Ready,Window);drain();
    expect(spoken.size()==2,"out of range name table index keeps the page silent");
    put<uint32_t>(Base+0x12bf6d4,0,0);
    for(const auto token:std::vector<std::vector<uint8_t>>{{0x1e,0x32},{0x13,0x47},{0x12,0x30},{0x17,0x30}}) {
        memory[Text]={0x31,token[0],token[1],0};invoke(Open,0);invoke(Ready,Window);drain();
    }
    expect(spoken.size()==2,"unbounded, value and unknown tokens keep the page silent");
}
// Token 12: slot value records (pointers 0x12ef5b0, 16 bytes each) and
// button text (pointer 0x12d6298, word offsets every 4 bytes).
constexpr uintptr_t Records=0x27000000,ValueString=0x28000000,Buttons=0x29000000;
void valueImage() {
    memory[Base+0x12ef5b0].assign(8*4,0);put<uint32_t>(Base+0x12ef5b0,0,Records);
    memory[Records].assign(8*16,0);
    const std::vector<std::pair<unsigned,int32_t>> records={{1,21},{0,static_cast<int32_t>(ValueString)},{2,12},{0x2d,-5},{0xff,1},{0x33,1}};
    for(unsigned i=0;i<records.size();++i) {memory[Records][i*16+1]=static_cast<uint8_t>(records[i].first);put<int32_t>(Records,i*16+4,records[i].second);}
    memory[ValueString]={0x31,0x31,0};
    memory[Base+0x12d6298].assign(4,0);put<uint32_t>(Base+0x12d6298,0,Buttons);
    memory[Buttons]={0x08,0,0,0,0x0a,0,0,0,0x32,0x32,0,0};
}
void valueChecks() {
    using namespace ffx;
    spoken.clear();image();valueImage();
    memory[Text]={0x12,0x30,0x03,0x12,0x31,0x03,0x12,0x32,0x03,0x12,0x50,0};
    invoke(Open,0);invoke(Ready,Window);drain();
    expect(spoken==std::vector<std::wstring>{L"BA AA AB BB"},"value numbers, value text and button text replace their tokens");
    memory[Text]={0x31,0x12,0x33,0};invoke(Open,0);invoke(Ready,Window);drain();
    expect(spoken.size()==2 && spoken.back()==L"A","negative value shows 0 (glyph 0 is a space here)");
    for(const auto parameter:std::vector<uint8_t>{0x34,0x35,0x51,0x2f}) {
        memory[Text]={0x31,0x12,parameter,0};invoke(Open,0);invoke(Ready,Window);drain();
    }
    expect(spoken.size()==2,"placeholder, lookup, device placeholder and invalid parameters keep the page silent");
    macroImage();memory[Base+0x9f8174].resize(4);put<uint32_t>(Base+0x9f8174,0,ItemTable);
    memory[Records][1]=0x33;put<uint32_t>(Records,4,0x80001002);
    memory[Records][17]=0x36;put<uint32_t>(Records,20,0x1002);
    memory[Text]={0x12,0x30,0x03,0x12,0x31,0};invoke(Open,0);invoke(Ready,Window);drain();
    expect(spoken.size()==3 && spoken.back()==L"BA BA","both kernel record names use their low twelve-bit id");
    memory[Records].resize(4);memory[Records][1]=1;
    memory[Text]={0x31,0x12,0x30,0};invoke(Open,0);invoke(Ready,Window);drain();
    expect(spoken.size()==3,"unreadable numeric record never speaks a default zero");
    put<uint32_t>(Base+0x12ef5b0,0,0);memory[Text]={0x31,0x12,0x30,0};invoke(Open,0);invoke(Ready,Window);drain();
    expect(spoken.size()==3,"slot without value records stays silent");
}
void timeChecks() {
    using namespace ffx;
    spoken.clear();image();
    for(unsigned i=0;i<10;++i) memory[Charset][i]=static_cast<uint8_t>('0'+i);
    memory[Charset][0x1a]=':';
    constexpr uintptr_t Save=Base+0x9f8510;
    memory[Save].resize(0x134);put<int32_t>(Save,0x12c,61);put<int32_t>(Save,0x130,27);
    memory[Base+0xd9f315]={0};
    memory[Base+0x9eaf7d]={0};
    memory[Base+0x9eaf74].resize(4);put<uint32_t>(Base+0x9eaf74,0,0);
    memory[Base+0x942280].resize(12);const float speeds[]={1.0f,2.0f,4.0f};std::memcpy(memory[Base+0x942280].data(),speeds,sizeof speeds);
    constexpr uintptr_t SlotValues=0x2b000000;
    memory[Base+0x12ef5b0].resize(32);put<uint32_t>(Base+0x12ef5b0,0,SlotValues);
    memory[SlotValues].resize(0x78);put<int32_t>(SlotValues,0x64,125);put<int32_t>(SlotValues,0x74,7);
    memory[Text]={0x12,0xe2,0x03,0x12,0xe6,0x10,0xff,0};
    invoke(Open,0);invoke(Ready,Window);
    put<int32_t>(Save,0x12c,999);put<int32_t>(SlotValues,0x64,999);
    drain();
    expect(spoken.size()==1 && spoken.back()==L"01:01:30 02:05:07","global and slot time fields are copied on owner and formatted on worker");
    memory[Base+0xd9f315]={1};memory[Base+0x9eaf7d]={1};put<uint32_t>(Base+0x9eaf74,0,2);
    memory[Text]={0x12,0xe0,0};invoke(Open,0);invoke(Ready,Window);drain();
    expect(spoken.size()==2 && spoken.back()==L"216","native mode 1, 4x speed preserves all final digits");
    memory.erase(Base+0x9eaf7d);invoke(Open,0);invoke(Ready,Window);drain();
    expect(spoken.size()==2,"unreadable time source suppresses the page");
    for(const auto mode:{2,static_cast<int>(-1)}) {
        spoken.clear();image();memory[Base+0xd9f315]={static_cast<uint8_t>(mode)};
        memory[Save].resize(0x134);put<int32_t>(Save,0x12c,1);put<int32_t>(Save,0x130,1);
        memory[Text]={0x31,0x12,0xe0,0};invoke(Open,0);invoke(Ready,Window);drain();
        expect(spoken.empty(),"unsupported global time mode suppresses the page");
    }
}
// Numeric entry: digit count +0x14a, cursor +0x148, value +0x150, callback +0x130.
void numberImage(uint32_t value,uint8_t cursor) {
    put<uint32_t>(Window,0x130,static_cast<uint32_t>(Base+Number));memory[Window][0x14a]=4;
    memory[Window][0x148]=cursor;put<uint32_t>(Window,0x150,value);
}
void numberChecks() {
    using namespace ffx;
    spoken.clear();interruptions.clear();image();memory[Text]={0x31,0x10,0x53,0};numberImage(125,0);
    invoke(Open,0);invoke(Ready,Window);invoke(Number,0);drain();
    expect(spoken==std::vector<std::wstring>({L"A",L"0125"}) && !interruptions.back(),"numeric entry speaks prompt then the shown digits");
    invoke(Number,0);drain();expect(spoken.size()==2,"unchanged entry stays silent");
    memory[Window][0x148]=3;invoke(Number,0);drain();
    expect(spoken.size()==3 && spoken.back()==L"5" && interruptions.back(),"cursor move speaks the focused digit");
    put<uint32_t>(Window,0x150,126);invoke(Number,0);drain();
    expect(spoken.size()==4 && spoken.back()==L"0126","value change speaks the whole number");
    put<uint32_t>(Window,0x150,127);put<uint16_t>(Window,0x144,2);invoke(Number,0);drain();
    expect(spoken.size()==4,"confirmed entry stays silent");
    put<uint16_t>(Window,0x144,0);put<uint32_t>(Window,0x130,0);invoke(Number,0);drain();
    expect(spoken.size()==4,"other input callback stays silent");
    numberImage(127,4);invoke(Number,0);drain();expect(spoken.size()==4,"cursor past the digits stays silent");
    numberImage(127,0);memory[Window][0x14a]=9;invoke(Number,0);drain();expect(spoken.size()==4,"too many digits stays silent");
    numberImage(127,0);put<uint32_t>(Base+0x12ef654,0,1);invoke(Number,0);drain();expect(spoken.size()==4,"other story mode stays silent");
    memory[Base+0x9c5570]={1};invoke(Number,0);drain();expect(spoken.size()==5 && spoken.back()==L"0127","Last Mission admits numeric entry with nonzero story mode");
    put<uint32_t>(Base+0x12ef654,0,0);invoke(Open,0);invoke(Number,0);drain();
    expect(spoken.size()==6 && spoken.back()==L"0127" && !interruptions.back(),"new window lifetime speaks the whole number again");
    invoke(Number,8);drain();expect(spoken.size()==6,"invalid slot never reads a window");
}
#include "ffx2_lift_fixture.inc"
#include "ffx2_celsius_choices.inc"
#include "ffx2_gagazet_fixture.inc"
#include "ffx2_duty_calls_fixture.inc"
#include "ffx2_story_fixture.inc"
#include "ffx2_optional_fixture.inc"
#endif
int main() {
    using namespace ffx;
    nativeProfile=NativeProfile::Reference;
    expect(!installFfx2FieldText() && hooks.empty(),"FFX profile never installs X-2 field hooks");
    nativeProfile=NativeProfile::Ffx2;image();
#if !FFX2_EXPERIMENTAL_FIELD_TEXT
    expect(!installFfx2FieldText() && hooks.empty() && !receiver && !readTimer,"default build installs no experimental field hooks, timer or worker");
#else
    memory[Base+Ready][0]=0x90;
    expect(!installFfx2FieldText() && hooks.empty() && !receiver,"all signatures checked before any registration");
    image();expect(installFfx2FieldText() && hooks.size()==6 && receiver,"explicit X-2 experiment installs six verified-role hooks");
    if(hooks.size()!=6 || !receiver) return 1;
    expect(readTimer && timerAvailable && !timerAvailable(),"Gagazet time command waits for a visible mission timer");
    reviewChecks();
    invoke(Open,0);invoke(Ready,Window);
    expect(pending.size()==1,"ready page captured once");
    if(pending.size()!=1) return 1;
    const auto& captured=pending.front();
    receiver(captured.header,captured.data.substr(1));
    receiver(captured.header,captured.data+L"x");
    expect(spoken.empty(),"truncated and oversized packets stay silent");
    memory.clear();drain();
    expect(spoken==std::vector<std::wstring>{L"A"},"worker uses owned bytes after all native memory disappears; next page stays hidden");
    image();invoke(Ready,Window);drain();expect(spoken.size()==1,"idle ready callback does not repeat same native page");
    invoke(Open,0);invoke(Ready,Window);drain();expect(spoken.size()==2,"equal text speaks again for a new window lifetime");
    memory[Text]={0x31,0x10,0x30,0x31,0x10,0x31,0x32,0};
    invoke(SetText,0);memory[Window][0x146]=1;put<uint16_t>(Window,0x144,1);
    invoke(Ready,Window);drain();expect(spoken.size()==4 && spoken.back()==L"A","choice opening speaks prompt and current row only");
    memory[Window][0x148]=1;invoke(Choice,0);drain();
    expect(spoken.size()==5 && spoken.back()==L"B" && interruptions.back(),"choice move interrupts with the focused native row");
    invoke(Choice,0);drain();expect(spoken.size()==5,"idle choice callback stays silent");
    put<uint16_t>(Window,0x144,2);memory[Window][0x148]=0;invoke(Choice,0);drain();expect(spoken.size()==5,"accepted/closed selector does not announce old focus");
    put<uint16_t>(Window,0x144,1);accept=false;invoke(Choice,0);expect(pending.empty(),"full capture queue never blocks");
    accept=true;invoke(Choice,0);drain();expect(spoken.size()==6,"rejected capture does not suppress a later retry");
    invoke(Open,0);invoke(Ready,Window);++epoch;drain();expect(spoken.size()==6,"generation change rejects pending speech");
    memory[Text]={0x31,0x13,0x30,0};invoke(Open,0);invoke(Ready,Window);drain();expect(spoken.size()==6,"unresolved name suppresses whole page");
    image();memory[Window][0]=0;invoke(Open,0);invoke(Ready,Window);drain();expect(spoken.size()==6,"inactive window remains silent");
    image();put<uint32_t>(Base+0x12ef654,0,1);invoke(Open,0);invoke(Ready,Window);drain();expect(spoken.size()==6,"unsupported story mode remains silent");
    spoken.clear();image();memory[Base+0x9c5570]={1};put<uint32_t>(Base+0x12ef654,0,1);
    memory[Text]={0x31,0x10,0x30,0x31,0x10,0x31,0x32,0};memory[Window][0x146]=1;put<uint16_t>(Window,0x144,1);
    invoke(Open,0);invoke(Ready,Window);memory[Window][0x148]=1;invoke(Choice,0);drain();
    expect(spoken==std::vector<std::wstring>({L"A",L"B"}),"Last Mission admits field pages and choices with nonzero story mode");
    spoken.clear();image();memory[Base+0x9c5570]={1};put<uint32_t>(Base+0x12ef654,0,1);
    for(int frame=0;frame<4;++frame) {invoke(SetText,0);invoke(Open,0);invoke(Ready,Window);drain();}
    expect(spoken==std::vector<std::wstring>{L"A"},"Last Mission per-frame refresh of one message speaks once");
    memory[Text]={0x32,0};invoke(Open,0);invoke(Ready,Window);drain();memory[Text]={0x31,0x01,0x32,0};
    invoke(Open,0);invoke(Ready,Window);drain();
    expect(spoken==std::vector<std::wstring>({L"A",L"B",L"A"}),"another message between equal messages rearms the first");
    Sleep(200);invoke(Open,0);invoke(Ready,Window);drain();
    expect(spoken.size()==4 && spoken.back()==L"A","equal message after the refresh gap speaks again");
    spoken.clear();image();memory[Base+0x9c5570]={1};put<uint32_t>(Base+0x12ef654,0,1);
    memory[Base+0x9f2638].resize(4);put<uint32_t>(Base+0x9f2638,0,0x1000);
    const auto towerLog=[](std::vector<std::vector<uint8_t>> lines) {
        for(unsigned slot=1;slot<=lines.size();++slot) {
            const uintptr_t window=Window+slot*0x10000,text=Text+slot*0x10000;
            memory[window].assign(0x5a0,0);memory[window][0]=1;memory[window][1]=static_cast<uint8_t>(slot);
            put<uint32_t>(window,0xf4,static_cast<uint32_t>(text));memory[text]=lines[slot-1];
            put<uint32_t>(Base+Windows,slot*4,static_cast<uint32_t>(window));
            invoke(Open,slot);invoke(Ready,window);drain();
        }
    };
    const std::vector<uint8_t> a{0x31,0},b{0x32,0};
    towerLog({a});towerLog({a});towerLog({a});towerLog({b,a});towerLog({b,b,a});towerLog({b,b,a});towerLog({a,b,b,a});
    expect(spoken==std::vector<std::wstring>({L"A",L"B",L"B",L"A"}),"tower log speaks only each new newest line");
    towerLog({a,a,a,a});spoken.clear();towerLog({a,a,a,a});
    expect(spoken.empty(),"a box of four equal lines refreshes silently");
    Sleep(200);towerLog({a,a,a,a});
    expect(spoken==std::vector<std::wstring>{L"A"},"an equal line after the refresh gap speaks once");
    spoken.clear();put<uint32_t>(Base+0x9f2638,0,0);Sleep(200);towerLog({a,a,a,a});
    expect(spoken.empty(),"elevator redraw of the old box stays silent while the dungeon is clear");
    towerLog({b});expect(spoken==std::vector<std::wstring>{L"B"},"a new line still speaks while the dungeon is clear");
    spoken.clear();++epoch;put<uint32_t>(Base+0x9f2638,0,0x1000);Sleep(200);towerLog({a,a,a,a});
    expect(spoken.empty(),"the old box on a new floor stays silent");
    towerLog({b,a,a,a});expect(spoken==std::vector<std::wstring>{L"B"},"the first new line on a new floor speaks");
    spoken.clear();image();invoke(Open,8);invoke(Choice,8);drain();expect(spoken.empty(),"invalid native slot never reads a window");
    spoken.clear();image();memory[Text]={0x31,0x10,0x30,0x31,0x10,0x31,0x32,0};
    memory[Window][0x146]=1;put<uint16_t>(Window,0x144,1);
    invoke(Open,0);invoke(Ready,Window);memory[Window][0x148]=1;invoke(Choice,0);drain();
    expect(spoken==std::vector<std::wstring>({L"A",L"B"}),"rapid focus keeps the prompt and only the latest choice");
    spoken.clear();invoke(Open,0);invoke(Ready,Window);invoke(Open,0);drain();
    expect(spoken.empty(),"new same-generation lifetime retires queued old text");
    invoke(Ready,Window);put<uint16_t>(Window,0x144,2);invoke(Choice,0);drain();
    expect(spoken.empty(),"confirm retires speech still awaiting preparation");
    spoken.clear();image();
    // Field pages can address a glyph beyond the fixed 310-byte menu table.
    memory[Charset].assign(314,'x');memory[Charset][313]='Z';memory[Charset].push_back(0);
    memory[Text]={0x2c,0x99,0};invoke(Open,0);invoke(Ready,Window);drain();
    expect(spoken==std::vector<std::wstring>{L"Z"},"field charset extends through its terminating NUL");
    memory[Charset].pop_back();invoke(Open,0);invoke(Ready,Window);drain();
    expect(spoken.size()==1,"unreadable field charset terminator suppresses the page");
    iconChecks();
    macroChecks();
    valueChecks();
    timeChecks();
    numberChecks();
    celsiusChoices();
    liftChecks();
    gagazetChecks();
    dutyChecks();
    storyChecks();
    optionalChecks();
#endif
    if(failures) return 1;
    std::puts(FFX2_EXPERIMENTAL_FIELD_TEXT?"FFX-2 field reader experiment fixture passed.":"FFX-2 field reader default-off fixture passed.");
    return 0;
}
