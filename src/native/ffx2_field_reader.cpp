#include "ffx2_field_text.hpp"
#include "ffx2_gagazet.hpp"
#include "ffx2_encoded_copy.hpp"
#include "message_speech.hpp"
#include "dialogue_review.hpp"
#include "process_storage.hpp"
#include "ffx2_celsius_lift.hpp"
#include "ffx2_config.hpp"
#include "ffx2_table_text.hpp"
#include "x2_boot.hpp"
#include "profile.hpp"
#include "events.hpp"
#include "speech_domains.hpp"
#include "log_capture.hpp"
#include <algorithm>
#include <atomic>
#include <cctype>
#include <cmath>
#include <cstring>

namespace ffx {
#if FFX2_EXPERIMENTAL_FIELD_TEXT
namespace {
constexpr auto target=ffx2NativeAddress;
// All offsets are from X-2's own setters, page preparer and choice callback.
// FFX uses separate window/cursor objects. See Docs/ffx2-addresses.md.
constexpr unsigned SlotLimit=8,PageOffset=0xf4,CursorState=0x144,CursorEnabled=0x146,CursorRow=0x148;
// Numeric entry 0x392490: callback +0x130, value +0x150, digit cursor +0x148,
// digit count +0x14a.
constexpr unsigned InputCallback=0x130,NumberValue=0x150,NumberDigits=0x14a,NumberView=0x158;
constexpr unsigned NoMacro=ffx2copy::KeepToken,MacroBytes=256;
// Token 12: 16-byte value records per slot; button entries with offset 0xa
// show a device placeholder (VA 0xd63f68 or 0xd63f78) instead of text.
constexpr unsigned ValueRecordBytes=16,ButtonPlaceholder=0xa;
struct Packet {
    std::array<uint8_t,4096> text{};
    std::array<uint8_t,1024> charset{};
    // Last Mission shop selectors have blank rows; the row text is in the
    // windows drawn beside them (columns, one page each).
    std::array<uint8_t,2048> columns{};
    std::array<unsigned,8> columnLengths{};
    // Lines a column is drawn below the selector; its row lines sit higher.
    std::array<int,8> columnShift{};
    unsigned textLength=0,charsetLength=0,slot=0,row=0,version=0,page=0,room=0;
    unsigned speaker=0; // End of a leading speaker name in text, or 0.
    unsigned valueTokens=0; // 12 30..df value variables in the main page.
    int guards=-1; // Kilika checkpoint guards in rooms 70-71, or -1.
    bool focus=false,interrupt=false,jump=false,lastMission=false;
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
// Last Mission re-sets a floor message about once a frame while it stays on
// screen, with a fresh lifetime each time (probe 2026-12-22: ~30 captures a
// second until the next message; an identical new message followed a gap of
// about 300 ms). Equal text inside the gap is that refresh, not new feedback.
constexpr ULONGLONG LmRefreshGapMs=150;
struct LmShown {uint64_t hash=0;unsigned length=0,epoch=0;ULONGLONG seen=0;};
std::array<LmShown,SlotLimit> lmShown{};
// The tower message log shows its four newest lines in slots 1 to 4, newest
// in slot 1. A new line re-sets every slot and moves each old line down one
// slot (recheck 2026-12-22). Only slot 1 is new: it speaks when its text
// changes, when a lower slot takes the old text of the slot above it, or
// after a refresh gap. The gap covers a box of four equal lines, where no
// slot changes (recheck2 2026-12-22, r-65).
// The lines survive a floor change, and the elevator redraws them while the
// dungeon pointer is clear (recheck2 19:43:38). The first slot 1 copy of a
// new generation is a refresh, and in that gap old lines stay silent.
constexpr unsigned LogFirst=1,LogLast=4;
struct TowerLog {std::array<uint64_t,LogLast+1> seen{},before{};unsigned epoch=0;ULONGLONG at=0;bool held=false;};
TowerLog towerLog; // Native owner only.
Packet heldLine; // Native owner only: a slot 1 copy equal to the line it replaced.
bool logSlot(unsigned slot) {return slot>=LogFirst && slot<=LogLast;}
bool towerLogSlot(unsigned slot) {
    return logSlot(slot) && read<uintptr_t>(target(Ffx2Only::LmDungeon),0)!=0;
}
bool staleLogLine(unsigned slot,uint64_t hash) {
    return logSlot(slot) && hash && std::find(towerLog.seen.begin()+LogFirst,towerLog.seen.end(),hash)!=towerLog.seen.end();
}
// Returns the slot 1 copy to queue, or nullptr for a line already spoken.
const Packet* towerLogLine(unsigned slot,uint64_t hash,unsigned epoch,ULONGLONG now,const Packet& p) {
    auto& log=towerLog;
    if(log.epoch!=epoch) {log.epoch=epoch;log.held=false;log.at=now;}
    if(slot==LogFirst) {
        const bool refresh=now-log.at<LmRefreshGapMs;
        log.at=now;
        log.before=log.seen;log.seen[slot]=hash;
        log.held=hash==log.before[slot];
        if(!log.held || !refresh) {log.held=false;return &p;}
        heldLine=p;return nullptr;
    }
    log.seen[slot]=hash;
    if(!log.held || hash==log.before[slot] || hash!=log.before[slot-1]) return nullptr;
    log.held=false;return &heldLine;
}
uint64_t textHash(const uint8_t* text,unsigned length) {
    uint64_t hash=1469598103934665603ull;
    for(unsigned i=0;i<length;++i) hash=(hash^text[i])*1099511628211ull;
    return hash;
}
std::array<std::atomic<unsigned>,SlotLimit> versions{};
struct Review {unsigned slot=SlotLimit,version=0;};
bool sameReview(Review a,Review b) {return a.slot==b.slot && a.version==b.version;}
Review currentDialogue;
std::atomic<Review> rememberedDialogue{Review{}};
static_assert(std::atomic<Review>::is_always_lock_free);
ProcessStorage<DialogueReview<Review>> dialogue;
// Preparation owner only. A superseded first capture cannot lose the prompt.
std::array<unsigned,SlotLimit> promptPages{};
unsigned workerEpoch=0;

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
    if(macro.source==MacroSource::Accessory)
        return captureFfx2TableText(read<uintptr_t>(target(Ffx2Only::KernelAccessoryText)),macro.index,ffx2menu::TextNameField,text,MacroBytes);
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
    return ffx2copy::replaceWithEncoded(out,capacity,text,length);
}
bool fieldTextModeAllowed() {
    return read<unsigned>(target(Ffx2Only::StoryMode),~0u)==0 || ffx2LastMission();
}
// Dialogue pages open with a speaker line: a party name (13 xx) or a
// dictionary name (19 xx), then 03. Event text has 3566 and 3925 of them.
// A colon after the name keeps it apart from the line it introduces. The
// worker adds it to its own copy; page checks keep the captured layout.
unsigned markSpeaker(uint8_t* out,unsigned length,unsigned capacity,unsigned speaker) {
    constexpr uint8_t Colon=0x4a; // ':' in ffx2sjistbl_us.bin
    if(!speaker || speaker+2>=length || out[speaker]!=0x03 || length>=capacity) return length;
    std::memmove(out+speaker+1,out+speaker,length-speaker);
    out[speaker]=Colon;
    return length+1;
}
// True when [from, to) holds only two-byte layout tokens. Choice pages
// open with 09 30 before the speaker name (Lulu's rest prompt, Besaid).
bool onlyLayout(const uint8_t* from,const uint8_t* to) {
    while(from<to && *from>=6 && *from<=0x2f && to-from>=2) from+=2;
    return from==to;
}
unsigned copyPage(uintptr_t source,unsigned slot,Packet& packet,uint8_t* out,unsigned capacity);
// Word +a of a window. The F4.5 shop list, prices and blank-row selector
// share 2; its owner and prompt windows have 4 (recheck4 2026-12-23).
constexpr unsigned WindowGroup=0x0a,WindowY=0x18;
// Floor 5.5 shop: the list and prices start one 18-unit line below the
// selector, under their headers. Owner and prompt windows are group 4. The
// sell prices are group 2 beside a group 0 selector (recheck4 2026-12-23).
constexpr uint16_t SpeakerGroup=4;
constexpr float ColumnLineHeight=18.0f,ColumnReach=2*ColumnLineHeight;
constexpr unsigned TableValueTokens=3;
struct Selector {unsigned slot=SlotLimit;uintptr_t window=0;};
uintptr_t openWindow(unsigned slot) {
    const auto window=read<uintptr_t>(target(Ffx2Only::FieldTextWindows)+slot*4);
    return window && read<uint8_t>(window)==1 && read<uint8_t>(window+1,255)==slot?window:0;
}
// The open window with an enabled cursor. The tower log has none.
Selector openSelector() {
    for(unsigned slot=0;slot<SlotLimit;++slot) {
        const auto window=openWindow(slot);
        if(window && read<uint8_t>(window+CursorEnabled)==1 && read<uint16_t>(window+CursorState)==1) return {slot,window};
    }
    return {};
}
// A menu keeps its cursor enabled while it closes for a confirm bar; outside
// menus every window clears it (recheck4 2026-12-23).
bool menuShown() {
    for(unsigned slot=0;slot<SlotLimit;++slot) {
        const auto window=read<uintptr_t>(target(Ffx2Only::FieldTextWindows)+slot*4);
        if(window && read<uint8_t>(window+CursorEnabled)==1) return true;
    }
    return false;
}
// A column is another open non-speaker window starting near the selector.
bool columnOf(const Selector& selector,unsigned slot,uintptr_t window) {
    if(selector.slot>=SlotLimit || slot==selector.slot || read<uint16_t>(window+WindowGroup)==SpeakerGroup) return false;
    const auto offset=read<float>(window+WindowY)-read<float>(selector.window+WindowY);
    return offset>=-ColumnReach && offset<=ColumnReach;
}
void copyColumns(const Selector& selector,Packet& p) {
    unsigned used=0;
    const auto selectorY=read<float>(selector.window+WindowY);
    for(unsigned slot=0;slot<SlotLimit;++slot) {
        const auto window=openWindow(slot);
        if(!window || !columnOf(selector,slot,window)) continue;
        const auto length=copyPage(read<uintptr_t>(window+PageOffset),slot,p,p.columns.data()+used,
            static_cast<unsigned>(p.columns.size())-used);
        p.columnLengths[slot]=length;used+=length;
        const auto shift=(read<float>(window+WindowY)-selectorY)/ColumnLineHeight;
        p.columnShift[slot]=static_cast<int>(shift<0?shift-0.5f:shift+0.5f);
    }
}
unsigned copyPage(uintptr_t source,unsigned slot,Packet& packet,uint8_t* out,unsigned capacity) {
    if(!source || source>UINTPTR_MAX-capacity) return 0;
    packet.speaker=0;packet.valueTokens=0;
    return ffx2copy::copyEncoded(out,capacity,ffx2copy::End::Page,
        [source](unsigned offset,uint8_t& value) { return copy(source+offset,&value,1); },
        [&](uint8_t code,uint8_t parameter,uint8_t* destination,unsigned available) {
            if(code==0x12 && parameter>=0xe0 && parameter<=0xef) {
                const bool global=parameter<0xe4;
                return captureFieldTime(slot,global,global?packet.times.global:packet.times.slot)
                    ? ffx2copy::KeepToken : ffx2copy::FailToken;
            }
            if(code==0x12 && parameter>=0x30 && parameter<0xe0) ++packet.valueTokens;
            if(code==0x0b && !captureFfx2Icon(parameter,packet.icons)) return ffx2copy::FailToken;
            const auto written=resolveMacro(code,parameter,slot,destination,available);
            if((code==0x13 || code==0x19) && written && written<ffx2copy::FailToken && onlyLayout(out,destination))
                packet.speaker=static_cast<unsigned>(destination-out)+written;
            return written;
        });
}
void beginLifetime(Event& e) {
    if(e.epoch!=generation()) return;
    const auto slot=static_cast<unsigned>(e.args[0]);
    if(slot<SlotLimit) {++lifetimes[slot];++versions[slot];lastQueued[slot]={};lastNumber[slot]={};}
}
unsigned storyRoom() {
    return ffx2MainStory() && !read<uint8_t>(target(Ffx2Only::BattlePhase),1)
        ?read<uint16_t>(target(Ffx2Only::FieldSave)):0;
}
// A Kilika checkpoint answer depends on how many guards stand there: odd
// Carved Monkey, even Craven Monkey (klyt0000 messages 59-60, 64-65). The
// choices hold no count. Guards are models 8277-8279 (n085-n087). Live
// 2026-12-25 at all five asks: the group stood 22-61 units from the player
// and the nearest other guard 70 units away.
int checkpointGuards() {
    const auto actors=read<uintptr_t>(target(Ffx2Only::FieldActors));
    const auto count=read<unsigned>(target(Ffx2Only::FieldActorCount));
    if(!actors || !count || count>Ffx2ActorLimit) return -1;
    // The checkpoint scene clears ControlledActor. Field actor 0 is then the
    // party lead (live at all five asks).
    auto player=read<uintptr_t>(target(Ffx2Only::ControlledActor));
    if(player<actors || (player-actors)%Ffx2ActorStride || (player-actors)/Ffx2ActorStride>=count) player=actors;
    float at[3];
    if(!copy(player+0xc,at,sizeof at) || !std::isfinite(at[0]) || !std::isfinite(at[2])) return -1;
    int guards=0;
    for(unsigned i=0;i<count;++i) {
        const auto actor=actors+i*Ffx2ActorStride;
        const auto model=read<uint16_t>(actor);
        if(actor==player || model<8277 || model>8279 || !read<uint8_t>(actor+2)) continue;
        float pos[3];
        if(copy(actor+0xc,pos,sizeof pos) && std::isfinite(pos[0]) && std::isfinite(pos[2]) &&
           std::hypot(pos[0]-at[0],pos[2]-at[2])<=66) ++guards;
    }
    return guards;
}
void capturePage(unsigned slot,uintptr_t window,unsigned epoch,bool choice) {
    if(epoch!=generation() || slot>=SlotLimit || !window || !nativeGameThread()) return;
    if(!fieldTextModeAllowed() ||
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
    // The changing slot 3 HUD has one speech owner.
    if(x2gagazet::ownsHud(slot,source)) return;
    Packet p;p.slot=slot;p.row=row;p.focus=focus;
    p.room=storyRoom();
    if(p.room==70 || p.room==71) p.guards=checkpointGuards();
    p.lastMission=ffx2LastMission();
    p.jump=x2gagazet::jumpPrompt(slot,source);
    p.version=++versions[slot];p.page=same?previous.page:++pageSerial[slot];
    p.interrupt=same && previous.row!=~0u && focus;
    p.copiedAt=started;
    const auto selector=p.lastMission?openSelector():Selector{};
    // Columns first: copyPage resets the main page's speaker mark.
    if(focus && selector.slot==slot) copyColumns(selector,p);
    p.textLength=copyPage(source,slot,p,p.text.data(),static_cast<unsigned>(p.text.size()));
    p.charsetLength=captureFfx2Charset(p.charset.data(),static_cast<unsigned>(p.charset.size()),CharsetExtent::Terminated);
    if(!p.textLength || !p.charsetLength) return;
    p.captureMs=GetTickCount64()-started;
    auto& shown=lmShown[slot];
    const bool lastMission=!focus && p.lastMission;
    const auto hash=lastMission?textHash(p.text.data(),p.textLength):0;
    // The selector reads its columns row by row. Columns fill before the
    // selector opens; Floor 5.5 shop lists, prices and icons draw each row
    // from 12 3n values (recheck4 2026-12-23).
    if(lastMission && (columnOf(selector,slot,window) || p.valueTokens>=TableValueTokens)) return;
    // An open menu redraws its prompt on every cursor move; equal text stays quiet.
    const bool menuOpen=lastMission && menuShown();
    if(lastMission && !menuOpen && towerLogSlot(slot)) {
        lastQueued[slot]={window,source,epoch,lifetimes[slot],row,p.page};
        const auto* line=towerLogLine(slot,hash,epoch,started,p);
        if(!line) return;
        // A refused copy lets the next slot 1 refresh retry the line.
        if(!speechq::captureDomain(speechq::Ffx2FieldTextDomain,*line,epoch)) {towerLog.seen[LogFirst]=0;return;}
        currentDialogue=Review{line->slot,line->version};
        return;
    }
    if(lastMission && shown.epoch==epoch && shown.hash==hash && shown.length==p.textLength &&
       (started-shown.seen<LmRefreshGapMs || menuOpen)) {shown.seen=started;return;}
    if(lastMission && staleLogLine(slot,hash)) return;
    if(speechq::captureDomain(speechq::Ffx2FieldTextDomain,p,epoch)) {
        if(lastMission) shown={hash,p.textLength,epoch,started};
        lastQueued[slot]={window,source,epoch,lifetimes[slot],row,p.page};
        currentDialogue=focus?Review{}:Review{slot,p.version};
    }
}
bool openDialogue() {
    if(!nativeGameThread() || !nativeReaderResourcesReady() || currentDialogue.slot>=SlotLimit ||
       !sameReview(currentDialogue,rememberedDialogue.load()) ||
       currentDialogue.version!=versions[currentDialogue.slot].load() || !ffx2MainStory() ||
       read<uint8_t>(target(Ffx2Only::BattlePhase),1)) return false;
    const auto& page=lastQueued[currentDialogue.slot];
    if(page.epoch!=generation() || !page.window || !page.source ||
       read<uintptr_t>(target(Ffx2Only::FieldTextWindows)+4*currentDialogue.slot)!=page.window) return false;
    return read<uint8_t>(page.window)==1 && read<uint8_t>(page.window+1,255)==currentDialogue.slot &&
        read<uintptr_t>(page.window+PageOffset)==page.source && !read<uint8_t>(page.window+CursorEnabled,1) &&
        read<uintptr_t>(page.window+InputCallback)!=target(Ffx2Only::FieldNumberInput);
}
void reviewField(bool) {
    if(!x2gagazet::reviewHud() && openDialogue())
        speechq::captureDomain(speechq::Ffx2FieldTextDomain,currentDialogue,generation());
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
    if(!fieldTextModeAllowed()) return;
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
    if((slot==3 || slot==2) && digits==4) p.room=storyRoom();
    p.value=value;p.digits=digits;p.cursor=cursor;p.digitOnly=same && last.value==value;p.interrupt=same;
    if(speechq::captureDomain(speechq::Ffx2FieldTextDomain,p,e.epoch)) last={window,lifetimes[slot],value,cursor,true};
}
// US story pages. Work only on the captured, resolved page. Asterisks
// and stars can be entirely silent at normal punctuation settings.
float storyPrompt(const Packet& p,std::wstring& prompt) {
    if(p.jump) return 1320;
    const auto* text=p.text.data();
    const unsigned length=p.textLength-1;
    // Deck page 111. Keep the device-specific action name, including
    // remapped keys. A spoken verb also works with punctuation disabled.
    if((p.room==206 || p.room==219) && p.slot==5 && length==10 &&
       text[3]==0x0b && text[4]==0x33 && text[5]==0x3a) {
        const auto action=prompt.rfind(L" Zoom");
        if(action!=std::wstring::npos && action>0 && action+5==prompt.size())
            prompt=L"Zoom. Press "+prompt.substr(0,action)+L".";
    }
    if(p.room==121 && p.slot==1 && length==26 && text[20]==0x4a && text[21]==0x3a) {
        std::wstring digits;
        for(unsigned i=22;i<26;++i) {
            if(i>22) digits+=L", ";
            if(text[i]==0x44) digits+=i==22?L"Missing":L"missing";
            else if(text[i]>=0x30 && text[i]<=0x39) digits+=wchar_t(L'0'+text[i]-0x30);
            else return 0;
        }
        prompt=L"Collected ciphers. "+digits+L".";
    }
    if((p.room==121 || p.room==190) && !p.slot && text[0]==9 && text[1]==0x30 && text[2]==3) {
        if(length==18 && text[17]==0x3b) return 1320;
        if(length==19 && text[18]==0x48) return 330;
    }
    if(((p.room>=120 && p.room<=126) || p.room==136) && !p.slot && text[0]==9 && text[1]==0x30 && text[2]==3) {
        if(length==19 && text[3]==0x52 && text[4]==0x7e && text[18]==0x3b) return 1320;
        if(length==13 && text[3]==0x63 && text[4]==0x58 && text[12]==0x3b) return 330;
    }
    if(p.room==96 || p.room==98) {
        if(p.slot<=2 && length==5 && text[3]==0x0b &&
           ((text[0]==9 && text[1]==0x30 && text[2]==3) || (text[0]==3 && text[1]==9 && text[2]==0x30))) return 1320;
        if(p.slot==1 && length==14 && text[3]==0x58 && text[4]==0x7d && text[9]==0x5f) return 1100;
    }
    if(p.room==205 && p.slot==1 && text[3]==0x0b && text[4]==0x37) {
        if(length==18) return 880;
        if(length==16) return 1320;
    }
    if(p.room==70 && p.slot==3 && length==10 && text[3]==0x0b && text[4]==0x36) return 1320;
    if((p.room==77 || p.room==309 || p.room==53) && !p.slot && text[3]==0x0b && text[4]==0x35) {
        if(length==8) return 1100;
        if(length==10) return 660;
    }
    if(p.room==245 && length>=9 && length<=45 && text[3]==0x91 && text[length-1]==0x91) {
        for(size_t i=prompt.find(L'\u2605');i!=std::wstring::npos;i=prompt.find(L'\u2605')) {
            if(i<2 || prompt[i-2]==L' ') break;
            prompt.erase(i,1);
            prompt.insert(i-2,L"high ");
        }
    }
    return 0;
}
std::wstring numberSpeech(const Packet& p) {
    const bool places=(p.slot==3 && (p.room==121 || p.room==190)) || (p.slot==2 && p.room==100);
    if(!places) return p.digitOnly?ffx2text::numberDigit(p.value,p.digits,p.cursor):ffx2text::numberText(p.value,p.digits);
    auto digits=ffx2text::numberText(p.value,p.digits);
    if(p.cursor>=digits.size()) return {};
    std::wstring result;
    if(!p.digitOnly) {
        for(auto digit:digits) {if(!result.empty()) result+=L" ";result+=digit;}
        result+=L". ";
    }
    return result+L"Digit "+std::to_wstring(p.cursor+1)+L" of 4. "+digits[p.cursor]+L".";
}
// The text each column draws on the selector line, joined left to right.
std::string columnRow(const Packet& p,const ffx2text::Charset& charset,unsigned line) {
    std::string result;
    unsigned at=0;
    for(unsigned slot=0;slot<p.columnLengths.size();++slot) {
        const auto length=p.columnLengths[slot];
        if(!length || at+length>p.columns.size()) {at+=length;continue;}
        const auto column=ffx2text::decodeFieldPage(p.columns.data()+at,length,charset);
        at+=length;
        const auto index=static_cast<long long>(line)-p.columnShift[slot];
        if(!column.valid || index<0 || index>=static_cast<long long>(column.lines.size())) continue;
        const auto& text=column.lines[static_cast<size_t>(index)];
        // The row icon column draws glyphs, not words.
        if(std::none_of(text.begin(),text.end(),[](unsigned char c){return std::isalnum(c)!=0;})) continue;
        if(!result.empty()) result+=", ";
        result+=text;
    }
    return result;
}
void process(const speechq::Header& header,const std::wstring& owned) {
    Review request;
    if(speechq::ownedSnapshot(header,owned,request)) {
        if(request.slot>=SlotLimit || request.version!=versions[request.slot].load()) return;
        auto output=header;output.ticketSource=&versions[request.slot];output.ticket=request.version;
        dialogue.get().repeat(request,output,sameReview);
        return;
    }
    Packet p;
    if(!speechq::ownedSnapshot(header,owned,p)) return;
    if(p.slot>=SlotLimit || p.version!=versions[p.slot].load()) return;
    if(p.number) {
        speechq::emitOwned(numberSpeech(p),header,"ffx2-field-number",false,p.interrupt);
        return;
    }
    if(!p.textLength || p.textLength>p.text.size() || !p.charsetLength || p.charsetLength>p.charset.size()) return;
    ffx2text::Charset charset;
    if(!ffx2text::parseLoadedCharset(p.charset.data(),p.charsetLength,charset)) return;
    auto text=p.text;
    const auto length=markSpeaker(text.data(),p.textLength,static_cast<unsigned>(text.size()),p.speaker);
    const auto page=ffx2text::decodeFieldPage(text.data(),length,charset,p.times,p.icons);
    recordLog("FFX-2 field text slot=%u valid=%d capture-ms=%llu preparation-age-ms=%llu",p.slot,page.valid,p.captureMs,GetTickCount64()-p.copiedAt);
    if(!page.valid || header.generation!=generation() || p.version!=versions[p.slot].load()) return;
    if(workerEpoch!=header.generation) {promptPages={};workerEpoch=header.generation;}
    const bool opening=promptPages[p.slot]!=p.page;
    // Voice qualification has no X-2 match yet. The experiment treats these
    // pages as unvoiced; do not enable it in a distributed build.
    // A Last Mission shop row marker page decodes to a lone glyph.
    const bool worded=!p.lastMission ||
        std::any_of(page.prompt.begin(),page.prompt.end(),[](unsigned char c){return std::isalnum(c)!=0;});
    if(opening && !page.prompt.empty() && worded) {
        auto prompt=wideFromUtf8(page.prompt);
        const auto cue=storyPrompt(p,prompt);
        if(p.guards>0 && page.selector &&
           std::count_if(page.choices.begin(),page.choices.end(),[](const std::string& c){return !c.empty();})==4)
            prompt=std::to_wstring(p.guards)+(p.guards==1?L" guard. ":L" guards. ")+prompt;
        if((p.room==96 || p.room==98) && cue==1320 && GetTickCount64()-p.copiedAt>100) return;
        x2gagazet::timingCue(cue,header.generation,p.copiedAt);
        if(!page.selector && !p.focus && !cue) {
            const Review pageId{p.slot,p.version};
            dialogue.get().remember(pageId,prompt);
            rememberedDialogue.store(pageId);
        }
        emitMessageLine(prompt,header,"ffx2-field-prompt");
    }
    promptPages[p.slot]=p.page;
    if(page.selector && p.focus && p.row<page.choices.size() &&
       header.generation==generation() && p.version==versions[p.slot].load()) {
        auto choice=page.choices[p.row];
        // A blank table row: the game answers "This row is empty!" on confirm.
        if(choice.empty()) choice=columnRow(p,charset,page.choiceLines[p.row]);
        if(choice.empty() && std::any_of(p.columnLengths.begin(),p.columnLengths.end(),[](unsigned n){return n!=0;}))
            choice="Empty";
        emitChoiceFocus(wideFromUtf8(choice),header,"ffx2-field-choice",opening,p.interrupt);
    }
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
    dialogue.prepare();
    speechq::registerDomain(speechq::Ffx2FieldTextDomain,process,nullptr);
    for(const auto& site:sites) if(!hookAddress(target(site.name),ffx2HookId(ffx2Rva(site.name)),site.before,site.after)) return false;
    if(!celsius::installReader()) recordLog("FFX-2 elevator sprite reader unavailable");
    x2gagazet::install();
    // Scoped chord leaves the normal battle turn binding in place.
    installDialogueReview(reviewField,[]{return x2gagazet::reviewAvailable() || openDialogue();});
    return true;
#else
    return false;
#endif
}
}
