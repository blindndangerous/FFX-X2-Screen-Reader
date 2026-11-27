#include "ffx2_field_text.hpp"
#include "ffx2_config.hpp"
#include "ffx2_table_text.hpp"
#include "x2_boot.hpp"
#include "ffx2_top_menu.hpp"
#include "profile.hpp"
#include "events.hpp"
#include "speech_domains.hpp"
#include "log_capture.hpp"
#include <atomic>
#include <cstring>

namespace ffx {
#if FFX2_EXPERIMENTAL_FIELD_TEXT
namespace {
// All offsets are from X-2's own setters, page preparer and choice callback.
// FFX uses separate window/cursor objects. See Docs/ffx2-addresses.md.
constexpr unsigned SlotLimit=8,PageOffset=0xf4,CursorState=0x144,CursorEnabled=0x146,CursorRow=0x148;
// Numeric entry 0x392490: callback +0x130, value +0x150, digit cursor +0x148,
// digit count +0x14a.
constexpr unsigned InputCallback=0x130,NumberValue=0x150,NumberDigits=0x14a,NumberView=0x158;
constexpr unsigned NoMacro=~0u,MacroBytes=256;
// Token 12: 16-byte value records per slot; button entries with offset 0xa
// show a device placeholder (VA 0xd63f68 or 0xd63f78) instead of text.
constexpr unsigned ValueRecordBytes=16,ButtonPlaceholder=0xa;
struct Packet {
    std::array<uint8_t,4096> text{};
    std::array<uint8_t,1024> charset{};
    unsigned textLength=0,charsetLength=0,slot=0,row=0,version=0,page=0;
    bool focus=false,interrupt=false;
    ULONGLONG copiedAt=0,captureMs=0;
    // Numeric entry packets carry no text.
    bool number=false,digitOnly=false;
    uint32_t value=0;unsigned digits=0,cursor=0;
    ffx2text::FieldTimes times{};
    ffx2text::FieldIconNames icons{};
};
struct Number {uintptr_t window=0;unsigned lifetime=0,value=0,cursor=0;bool set=false;};
struct Seen {
    uintptr_t window=0,source=0;
    unsigned epoch=0,lifetime=0,row=~0u,page=0;
};
// Accessed only by the hook framework's verified PInput owner, never a worker.
std::array<Seen,SlotLimit> lastQueued{};
std::array<unsigned,SlotLimit> lifetimes{};
std::array<unsigned,SlotLimit> pageSerial{};
std::array<Number,SlotLimit> lastNumber{};
std::array<std::atomic<unsigned>,SlotLimit> versions{};
// Preparation owner only. A superseded first capture cannot lose the prompt.
std::array<unsigned,SlotLimit> promptPages{};
unsigned workerEpoch=0;
uintptr_t target(Ffx2Only name) {return address(0)+ffx2Rva(name);}

unsigned copyCharset(uintptr_t source,uint8_t* out,unsigned capacity) {
    if(!source) return 0;
    for(unsigned at=0;at<capacity;++at) {
        if(!copy(source+at,out+at,1)) return 0;
        if(!out[at]) return at+1;
    }
    return 0;
}
unsigned nameText(const ffx2text::FieldMacro& macro,uint8_t* text);
bool captureFieldTime(unsigned slot,bool global,ffx2text::FieldTime& value) {
    if(ffx2text::validFieldTime(value)) return true;
    if(global) {
        const auto mode=read<uint8_t>(target(Ffx2Only::FieldTimeMode),0xff);
        uint8_t boosted=0;
        if(mode>1 || !copy(target(Ffx2Only::FieldTimeSpeedFlag),&boosted,sizeof boosted)) return false;
        const auto save=target(Ffx2Only::FieldSave);
        value.seconds=read<int32_t>(save+0x12c,-1);
        const auto frames=read<int32_t>(save+0x130,-1);
        if(value.seconds<0 || frames<0 || frames>INT32_MAX/100) return false;
        unsigned speed=1;
        if(boosted) {
            const auto choice=read<uint32_t>(target(Ffx2Only::FieldTimeSpeedIndex),~0u);
            if(choice>2) return false;
            speed=1u<<choice;
            if(read<float>(target(Ffx2Only::FieldTimeSpeeds)+choice*4)!=static_cast<float>(speed)) return false;
        }
        value.final=static_cast<int32_t>(static_cast<int64_t>(frames)*100*speed/(mode?50:90));
    } else {
        const auto records=read<uintptr_t>(target(Ffx2Only::ValueRecords)+slot*4);
        if(!records) return false;
        value.seconds=read<int32_t>(records+0x64,-1);
        value.final=read<int32_t>(records+0x74,-1);
    }
    return ffx2text::validFieldTime(value);
}
// Token 12 value record of the window slot: text, or a number's digits.
unsigned valueText(unsigned slot,unsigned index,uint8_t* text) {
    const auto records=read<uintptr_t>(target(Ffx2Only::ValueRecords)+slot*4);
    if(!records) return 0;
    const auto record=records+index*ValueRecordBytes;
    const auto type=read<uint8_t>(record+1,0xff);
    int32_t raw=0;
    if(!copy(record+4,&raw,sizeof raw)) return 0;
    if(type==0x33 || type==0x36 || (type>=0x13 && type<=0x23))
        return nameText(ffx2text::fieldValueMacro(type,static_cast<uint32_t>(raw)),text);
    const auto kind=ffx2text::fieldValueKind(type);
    if(kind==ffx2text::ValueKind::Text) return captureFfx2Encoded(static_cast<uint32_t>(raw),text,MacroBytes);
    if(kind!=ffx2text::ValueKind::Number) return 0;
    const auto digits=ffx2text::fieldValueDigits(raw,text,MacroBytes-1);
    if(digits) text[digits]=0;
    return digits?digits+1:0;
}
// Token 12 button text: word offsets every 4 bytes from the table start.
unsigned buttonText(unsigned index,uint8_t* text) {
    const auto table=read<uintptr_t>(target(Ffx2Only::ButtonText));
    const auto offset=table?read<uint16_t>(table+index*4,ButtonPlaceholder):ButtonPlaceholder;
    return offset==ButtonPlaceholder?0:captureFfx2Encoded(table+offset,text,MacroBytes);
}
// Copies the string a table-backed token shows, as getter 0x399fd0 finds
// it. Returns the length with the terminator, or 0.
unsigned nameText(const ffx2text::FieldMacro& macro,uint8_t* text) {
    using ffx2text::MacroSource;
    if(macro.source==MacroSource::Character)
        return captureFfx2CharacterName(macro.index,text,MacroBytes);
    if(macro.source==MacroSource::Item)
        return captureFfx2TableText(read<uintptr_t>(target(Ffx2Only::KernelItemText)),macro.index,ffx2menu::TextNameField,text,MacroBytes);
    if(macro.source==MacroSource::AutoAbility)
        return captureFfx2TableText(read<uintptr_t>(target(Ffx2Only::KernelAutoAbilityText)),macro.index,ffx2menu::TextNameField,text,MacroBytes);
    // The location getter bounds its index by the first offset; do the same.
    return macro.source==MacroSource::Bank?captureFfx2BankText(macro.bankOffset,macro.index,text,MacroBytes):0;
}
// Writes the resolved text over the token. NoMacro keeps the token, which
// the decoder then refuses.
unsigned resolveMacro(uint8_t code,uint8_t parameter,unsigned slot,uint8_t* out,unsigned capacity) {
    const auto macro=ffx2text::fieldMacro(code,parameter);
    if(macro.source==ffx2text::MacroSource::None) return NoMacro;
    uint8_t text[MacroBytes]{};
    unsigned length=0;
    if(macro.source==ffx2text::MacroSource::Value) length=valueText(slot,macro.index,text);
    else if(macro.source==ffx2text::MacroSource::Button) length=buttonText(macro.index,text);
    else length=nameText(macro,text);
    if(!length || length-1>capacity) return NoMacro;
    std::memcpy(out,text,length-1);
    return length-1;
}
// Copy just the labels used by this page. HD chooses the device at 0x10dc54,
// keyboard layout at 0x10cdd4, and controller action +14 at 0x10cbd1.
bool captureIcon(uint8_t token,ffx2text::FieldIconNames& icons) {
    const int action=ffx2text::fieldIconAction(token);
    if(action<0 || icons[action][0]) return true; // The decoder rejects unknown artwork.
    unsigned device=0;
    uint8_t layout=0;
    const auto config=read<uintptr_t>(target(Ffx2Only::InputConfig),0);
    if(!config || !copy(target(Ffx2Only::IconDevice),&device,sizeof device) ||
       !copy(target(Ffx2Only::BindingLayout),&layout,sizeof layout)) return false;
    const unsigned offset=(layout?0x2e8:0x1a4)+4*(action+(device?14:0));
    if(config>UINTPTR_MAX-offset) return false;
    const auto binding=read<unsigned>(config+offset,128);
    if(binding>=128) return false;
    const auto table=target(device?Ffx2Only::PadNames:Ffx2Only::KeyNames);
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
unsigned copyPage(uintptr_t source,unsigned slot,Packet& packet,uint8_t* out,unsigned capacity) {
    if(!source) return 0;
    for(unsigned at=0,from=0;at<capacity && from<capacity;) {
        if(!copy(source+from,out+at,1)) return 0;
        const auto code=out[at];
        if(code<=2) return at+1;
        unsigned width=1;
        if(code==4 || (code>=6 && code<=0x2f)) {
            if(at+1>=capacity || !copy(source+from+1,out+at+1,1)) return 0;
            width=code==4 && out[at+1]<=0x2f?3:2;
        }
        if(width>capacity-at || (width==3 && !copy(source+from+2,out+at+2,1))) return 0;
        from+=width;
        if(code==0x12 && out[at+1]>=0xe0 && out[at+1]<=0xef) {
            const bool global=out[at+1]<0xe4;
            if(!captureFieldTime(slot,global,global?packet.times.global:packet.times.slot)) return 0;
            at+=width;
            continue;
        }
        if(code==0x0b && !captureIcon(out[at+1],packet.icons)) return 0;
        const auto resolved=width==2?resolveMacro(code,out[at+1],slot,out+at,capacity-at):NoMacro;
        at+=resolved==NoMacro?width:resolved;
    }
    return 0;
}
void beginLifetime(Event& e) {
    if(e.epoch!=generation()) return;
    const auto slot=static_cast<unsigned>(e.args[0]);
    if(slot<SlotLimit) {++lifetimes[slot];++versions[slot];lastQueued[slot]={};lastNumber[slot]={};}
}
void capturePage(unsigned slot,uintptr_t window,unsigned epoch,bool choice) {
    if(epoch!=generation() || slot>=SlotLimit || !window || !nativeGameThread()) return;
    if(read<unsigned>(target(Ffx2Only::StoryMode),~0u)!=0 ||
       read<uintptr_t>(target(Ffx2Only::FieldTextWindows)+slot*4)!=window) return;
    std::array<uint8_t,0x14c> view;
    const auto started=GetTickCount64();
    if(!copy(window,view.data(),view.size()) || view[0]!=1 || view[1]!=slot) {
        if(lastQueued[slot].epoch) {++versions[slot];lastQueued[slot]={};}
        return;
    }
    uint32_t source=0;uint16_t cursor=0;
    std::memcpy(&source,view.data()+PageOffset,sizeof(source));
    std::memcpy(&cursor,view.data()+CursorState,sizeof(cursor));
    const bool focus=view[CursorEnabled]==1 && cursor==1;
    if(choice && !focus) {
        if(lastQueued[slot].epoch && lastQueued[slot].row!=~0u) {
            ++versions[slot];lastQueued[slot].row=~0u;
        }
        return;
    }
    const unsigned row=focus?view[CursorRow]:~0u;
    if(focus && row>=ffx2text::ChoiceLimit) return;
    const auto& previous=lastQueued[slot];
    const bool same=previous.epoch==epoch && previous.lifetime==lifetimes[slot] &&
        previous.window==window && previous.source==source;
    if(same && previous.row==row) return;
    Packet p;p.slot=slot;p.row=row;p.focus=focus;
    p.version=++versions[slot];p.page=same?previous.page:++pageSerial[slot];
    p.interrupt=same && previous.row!=~0u && focus;
    p.copiedAt=started;
    p.textLength=copyPage(source,slot,p,p.text.data(),static_cast<unsigned>(p.text.size()));
    p.charsetLength=copyCharset(read<uintptr_t>(target(Ffx2Only::Charset)),p.charset.data(),static_cast<unsigned>(p.charset.size()));
    if(!p.textLength || !p.charsetLength) return;
    p.captureMs=GetTickCount64()-started;
    if(speechq::captureDomain(speechq::Ffx2FieldTextDomain,p,epoch))
        lastQueued[slot]={window,source,epoch,lifetimes[slot],row,p.page};
}
void pageReady(Event& e) {
    const auto window=e.args[0];
    const auto slot=read<uint8_t>(window+1,255);
    capturePage(slot,window,e.epoch,false);
}
void choiceUpdated(Event& e) {
    const auto slot=static_cast<unsigned>(e.args[0]);
    if(slot<SlotLimit) capturePage(slot,read<uintptr_t>(target(Ffx2Only::FieldTextWindows)+slot*4),e.epoch,true);
}
// Runs after the numeric entry callback every frame; queues only changes.
void numberUpdated(Event& e) {
    const auto slot=static_cast<unsigned>(e.args[0]);
    if(e.epoch!=generation() || slot>=SlotLimit || !nativeGameThread()) return;
    if(read<unsigned>(target(Ffx2Only::StoryMode),~0u)!=0) return;
    const auto window=read<uintptr_t>(target(Ffx2Only::FieldTextWindows)+slot*4);
    std::array<uint8_t,NumberView> view;
    if(!window || !copy(window,view.data(),view.size()) || view[0]!=1 || view[1]!=slot) return;
    uint32_t callback=0,value=0;uint16_t state=0;
    std::memcpy(&callback,view.data()+InputCallback,4);std::memcpy(&value,view.data()+NumberValue,4);
    std::memcpy(&state,view.data()+CursorState,2);
    const unsigned digits=view[NumberDigits],cursor=view[CursorRow];
    if(callback!=target(Ffx2Only::FieldNumberInput) || state==2 || !digits ||
       digits>ffx2text::NumberDigitLimit || cursor>=digits) return;
    auto& last=lastNumber[slot];
    const bool same=last.set && last.window==window && last.lifetime==lifetimes[slot];
    if(same && last.value==value && last.cursor==cursor) return;
    Packet p;p.number=true;p.slot=slot;p.version=versions[slot].load();
    p.value=value;p.digits=digits;p.cursor=cursor;p.digitOnly=same && last.value==value;p.interrupt=same;
    if(speechq::captureDomain(speechq::Ffx2FieldTextDomain,p,e.epoch)) last={window,lifetimes[slot],value,cursor,true};
}
void process(const speechq::Header& header,const std::wstring& owned) {
    if(header.generation!=generation() || owned.size()*sizeof(wchar_t)!=sizeof(Packet)) return;
    Packet p;std::memcpy(&p,owned.data(),sizeof(p));
    if(p.slot>=SlotLimit || p.version!=versions[p.slot].load()) return;
    if(p.number) {
        const auto text=p.digitOnly?ffx2text::numberDigit(p.value,p.digits,p.cursor):ffx2text::numberText(p.value,p.digits);
        speechq::emitOwned(text,header,"ffx2-field-number",false,p.interrupt);
        return;
    }
    if(!p.textLength || p.textLength>p.text.size() || !p.charsetLength || p.charsetLength>p.charset.size()) return;
    ffx2text::Charset charset;
    if(!ffx2text::parseLoadedCharset(p.charset.data(),p.charsetLength,charset)) return;
    const auto page=ffx2text::decodeFieldPage(p.text.data(),p.textLength,charset,p.times,p.icons);
    recordLog("FFX-2 field text slot=%u valid=%d capture-ms=%llu preparation-age-ms=%llu",p.slot,page.valid,p.captureMs,GetTickCount64()-p.copiedAt);
    if(!page.valid || header.generation!=generation() || p.version!=versions[p.slot].load()) return;
    if(workerEpoch!=header.generation) {promptPages={};workerEpoch=header.generation;}
    const bool opening=promptPages[p.slot]!=p.page;
    // Voice qualification has no X-2 match yet. The experiment treats these
    // pages as unvoiced; do not enable it in a distributed build.
    if(opening) speechq::emitOwned(ffx2menu::wideFromUtf8(page.prompt),header,"ffx2-field-prompt");
    promptPages[p.slot]=p.page;
    if(page.selector && p.focus && p.row<page.choices.size() &&
       header.generation==generation() && p.version==versions[p.slot].load())
        speechq::emitOwned(ffx2menu::wideFromUtf8(page.choices[p.row]),header,"ffx2-field-choice",false,p.interrupt && !opening);
}
struct Site {Ffx2Only name;Handler before,after;const uint8_t* signature;unsigned size;};
}
#endif
bool installFfx2FieldText() {
#if FFX2_EXPERIMENTAL_FIELD_TEXT
    if(nativeProfile!=NativeProfile::Ffx2) return false;
    static constexpr uint8_t set[]={0x55,0x8b,0xec,0x83,0x3d},open[]={0x55,0x8b,0xec,0x56,0x8b,0x75,0x08};
    static constexpr uint8_t page[]={0x55,0x8b,0xec,0x81,0xec,0x14,0x01,0x00,0x00};
    static constexpr uint8_t choice[]={0x55,0x8b,0xec,0x8b,0x55,0x08,0x66,0xa1};
    static constexpr uint8_t number[]={0x55,0x8b,0xec,0x83,0xec,0x14};
    const Site sites[]={
        {Ffx2Only::FieldTextSet,beginLifetime,nullptr,set,sizeof(set)},
        {Ffx2Only::FieldTextOpen,beginLifetime,nullptr,open,sizeof(open)},
        {Ffx2Only::FieldTextPage,nullptr,pageReady,page,sizeof(page)},
        {Ffx2Only::FieldTextChoice,nullptr,choiceUpdated,choice,sizeof(choice)},
        {Ffx2Only::FieldNumberInput,nullptr,numberUpdated,number,sizeof(number)},
    };
    for(const auto& site:sites) {
        uint8_t bytes[9]{};
        if(!copy(target(site.name),bytes,site.size) || std::memcmp(bytes,site.signature,site.size)) return false;
    }
    speechq::registerDomain(speechq::Ffx2FieldTextDomain,process,nullptr);
    for(const auto& site:sites) if(!hookAddress(target(site.name),ffx2HookId(ffx2Rva(site.name)),site.before,site.after)) return false;
    return true;
#else
    return false;
#endif
}
}
