// FFX-2 Save/Load list and popup reader. Static bindings are from
// the pinned executable; gameplay behavior remains unverified.
#include "ffx2_save_reader.hpp"
#include "events.hpp"
#include "ffx2_table_text.hpp"
#include "log_capture.hpp"
#include "profile.hpp"
#include "runtime.hpp"
#include "speech_domains.hpp"
#include <array>
#include <atomic>
#include <cstring>
#include <string>
#include <type_traits>
#include <utility>
#include <windows.h>

#ifndef FFX2_EXPERIMENTAL_LISTS
#define FFX2_EXPERIMENTAL_LISTS 0
#endif

namespace ffx {
#if FFX2_EXPERIMENTAL_LISTS
namespace {
constexpr unsigned MainStoryRows=200;
constexpr unsigned LastMissionRows=100;
constexpr unsigned ListPopulate=0x12b070,NewSaveRow=0x12adb0,ListOpen=0x12b380;
constexpr unsigned ListRefresh=0x12ac40,ListFocus=0x12afa0,SaveResult=0x12b290;
constexpr unsigned SaveQuestion=0x12b2f0,QuestionButton=0x12ac20,PopupClose=0x12ac80;
constexpr uintptr_t NewSaveLabel=0x9ef748,LmNewSaveLabel=0x9ef888;
constexpr uintptr_t PopupResultText=0x9eee68,PopupQuestionText=0x9ef2a8;
constexpr uintptr_t PopupYesText=0x9ef4a8,PopupNoText=0x9ef528,QuestionChoice=0x9eb3b8;
// Slot and location use the native buffers at 0x9ec5a0 and 0x9ec5a8.
constexpr unsigned MaxSlotBytes=4,MainLocationBytes=64,MaxLocationBytes=256,MaxPlayTimeBytes=128;
constexpr unsigned MaxLabelBytes=128,MaxPopupBytes=512,MaxButtonBytes=128;

enum class SnapshotKind : std::uint32_t {Row=1,NewSave,Result,Question,Button,Counter};
struct SaveSnapshot {
    std::uint32_t kind=0,slotBytes=0,locationBytes=0,playTimeBytes=0,counter=0;
    std::uint32_t labelBytes=0,popupBytes=0,yesBytes=0,noBytes=0,choice=0xffffffffu;
    unsigned long long listSerial=0;
    unsigned long long dialogSerial=0;
    std::array<char,MaxSlotBytes> slot{};
    std::array<char,MaxLocationBytes> location{};
    std::array<char,MaxPlayTimeBytes> playTime{};
    std::array<char,MaxLabelBytes> label{};
    std::array<char,MaxPopupBytes> popup{};
    std::array<char,MaxButtonBytes> yes{};
    std::array<char,MaxButtonBytes> no{};
};
static_assert(std::is_trivially_copyable_v<SaveSnapshot> && sizeof(SaveSnapshot)%sizeof(wchar_t)==0);

struct RowRecord {
    unsigned generation=0;
    unsigned long long listSerial=0;
    bool isNewSave=false;
    std::uint32_t slotBytes=0,locationBytes=0,playTimeBytes=0,labelBytes=0;
    std::array<char,MaxSlotBytes> slot{};
    std::array<char,MaxLocationBytes> location{};
    std::array<char,MaxPlayTimeBytes> playTime{};
    std::array<char,MaxLabelBytes> label{};
};
struct SaveListCache {
    unsigned generation=0,capacity=0;
    unsigned long long listSerial=1;
    bool focused=false;
    bool hasCounter=false;
    unsigned focusIndex=0;
    unsigned counter=0;
    unsigned long long focusSerial=0;
    bool questionOpen=false;
    bool hasChoice=false;
    unsigned long long dialogSerial=0;
    unsigned choice=0xffffffffu;
    std::array<RowRecord,MainStoryRows> rows{};
};
SaveListCache cache{};
std::atomic<unsigned long long> publishedListSerial{0};
std::atomic<unsigned long long> publishedDialogSerial{0};
std::atomic<unsigned> standardPopupSerial{0};

bool lmInstalled=false;
void alignGeneration(unsigned capacity);
bool active(const Event& event,unsigned* rowCapacity=nullptr,bool lastMissionOnly=false) {
    if(!nativeGameThread() || event.epoch!=generation())return false;
    const bool lm=lmInstalled && ffx2LastMission();
    if(!lm && (lastMissionOnly || !ffx2MainStory()))return false;
    const unsigned capacity=lm?LastMissionRows:MainStoryRows;
    alignGeneration(capacity);
    if(rowCapacity)*rowCapacity=capacity;
    return true;
}
uintptr_t ffx2Address(unsigned rva) {return address(0)+rva;}
void alignGeneration(unsigned capacity) {
    const auto current=generation();
    if(cache.generation==current && cache.capacity==capacity)return;
    cache.capacity=capacity;
    cache.generation=current;
    if(++cache.listSerial==0)cache.listSerial=1;
    publishedListSerial.store(cache.listSerial,std::memory_order_release);
    cache.focused=false;cache.hasCounter=false;cache.questionOpen=false;cache.hasChoice=false;
    cache.dialogSerial=publishedDialogSerial.fetch_add(1,std::memory_order_acq_rel)+1;
}
void expireQuestion() {
    cache.dialogSerial=publishedDialogSerial.fetch_add(1,std::memory_order_acq_rel)+1;
}
void clearList() {
    if(++cache.listSerial==0)cache.listSerial=1;
    publishedListSerial.store(cache.listSerial,std::memory_order_release);
    cache.focused=false;cache.hasCounter=false;cache.questionOpen=false;cache.hasChoice=false;expireQuestion();
    standardPopupSerial.fetch_add(1,std::memory_order_release);
}

void prepareSave(const speechq::Header& header,const std::wstring& owned) {
    SaveSnapshot snapshot{};
    if(!speechq::ownedSnapshot(header,owned,snapshot))return;
    if(snapshot.slotBytes>snapshot.slot.size()||snapshot.locationBytes>snapshot.location.size()||
       snapshot.playTimeBytes>snapshot.playTime.size()||snapshot.labelBytes>snapshot.label.size()||
       snapshot.popupBytes>snapshot.popup.size()||snapshot.yesBytes>snapshot.yes.size()||
       snapshot.noBytes>snapshot.no.size())return;
    const auto kind=static_cast<SnapshotKind>(snapshot.kind);
    if((kind==SnapshotKind::Row||kind==SnapshotKind::NewSave||kind==SnapshotKind::Counter)&&
       snapshot.listSerial!=publishedListSerial.load(std::memory_order_acquire))return;
    if((kind==SnapshotKind::Question||kind==SnapshotKind::Button)&&
       snapshot.dialogSerial!=publishedDialogSerial.load(std::memory_order_acquire))return;
    if(kind==SnapshotKind::Result && snapshot.dialogSerial!=standardPopupSerial.load(std::memory_order_acquire))return;
    std::wstring speech;
    switch(kind) {
    case SnapshotKind::Row: {
        const auto slot=wideFromUtf8({snapshot.slot.data(),snapshot.slotBytes},InvalidUtf8::Reject);
        const auto location=wideFromUtf8({snapshot.location.data(),snapshot.locationBytes},InvalidUtf8::Reject);
        const auto playTime=wideFromUtf8({snapshot.playTime.data(),snapshot.playTimeBytes},InvalidUtf8::Reject);
        if(slot.empty()||playTime.empty()||(snapshot.locationBytes&&location.empty()))return;
        // Only the main-story frontend establishes zero as Autosave.
        std::vector<std::wstring> parts;
        if(slot!=L"0") parts.push_back(L"Slot "+slot);
        else if(!snapshot.labelBytes) parts.push_back(L"Autosave");
        else recordLog("FFX-2 Last Mission save slot zero has no confirmed label");
        const auto level=wideFromUtf8({snapshot.label.data(),snapshot.labelBytes},InvalidUtf8::Reject);
        if(snapshot.labelBytes && level.empty())return;
        parts.insert(parts.end(),{location,level,playTime});
        speech=join(parts,L". ",JoinSpacing::Sentence);
        break;
    }
    case SnapshotKind::NewSave:
        speech=wideFromUtf8({snapshot.label.data(),snapshot.labelBytes},InvalidUtf8::Reject);
        break;
    case SnapshotKind::Result:
        speech=wideFromUtf8({snapshot.popup.data(),snapshot.popupBytes},InvalidUtf8::Reject);
        break;
    case SnapshotKind::Question:
        {const auto prompt=wideFromUtf8({snapshot.popup.data(),snapshot.popupBytes},InvalidUtf8::Reject);
         const auto yes=wideFromUtf8({snapshot.yes.data(),snapshot.yesBytes},InvalidUtf8::Reject);
         const auto no=wideFromUtf8({snapshot.no.data(),snapshot.noBytes},InvalidUtf8::Reject);
         if(prompt.empty()||yes.empty()||no.empty())return;
         std::vector<std::wstring> parts{prompt,yes,no};
         if(snapshot.choice==0) parts.push_back(L"Selected: "+no);
         else if(snapshot.choice==1) parts.push_back(L"Selected: "+yes);
         speech=join(parts,L". ",JoinSpacing::Sentence);}
        break;
    case SnapshotKind::Button:
        if(snapshot.choice==1) speech=wideFromUtf8({snapshot.yes.data(),snapshot.yesBytes},InvalidUtf8::Reject);
        else if(snapshot.choice==0) speech=wideFromUtf8({snapshot.no.data(),snapshot.noBytes},InvalidUtf8::Reject);
        break;
    case SnapshotKind::Counter:
        if(snapshot.counter>LastMissionRows)return;
        speech=std::to_wstring(snapshot.counter)+L"/"+std::to_wstring(LastMissionRows);
        break;
    default:return;
    }
    if(header.generation==generation()&&!speech.empty())
        speechq::emitOwned(std::move(speech),header,"ffx2-save-load",false,kind!=SnapshotKind::Counter);
}

void populationAfter(Event& event,bool lm) {
    unsigned capacity=0;
    if(!active(event,&capacity) || lm!=(capacity==LastMissionRows))return;
    const auto index=static_cast<unsigned>(event.args[0]);
    if(index>=capacity)return;
    auto& row=cache.rows[index];row.generation=0;row.listSerial=0;
    if(cache.focused&&cache.focusIndex==index)cache.focused=false;
    unsigned slotBytes=0,locationBytes=0,playTimeBytes=0,levelBytes=0;
    if(!copyUtf8Bytes(event.args[1],row.slot.data(),row.slot.size(),slotBytes)||
       !copyUtf8Bytes(event.args[2],row.location.data(),lm?MaxLocationBytes:MainLocationBytes,locationBytes,true)||
       (lm && !copyUtf8Bytes(event.args[5],row.label.data(),0x48,levelBytes))||
       !copyUtf8Bytes(event.args[7],row.playTime.data(),row.playTime.size(),playTimeBytes))return;
    row.slotBytes=slotBytes;row.locationBytes=locationBytes;row.playTimeBytes=playTimeBytes;row.labelBytes=levelBytes;
    row.isNewSave=false;row.generation=event.epoch;row.listSerial=cache.listSerial;
}
void newSaveAfter(Event& event,bool lm) {
    unsigned capacity=0;
    if(!active(event,&capacity) || lm!=(capacity==LastMissionRows))return;
    auto& row=cache.rows[0];row.generation=0;row.listSerial=0;
    if(cache.focused&&cache.focusIndex==0)cache.focused=false;
    unsigned labelBytes=0;
    row.slot[0]='0';
    if(!copyUtf8Bytes(ffx2Address(lm?LmNewSaveLabel:NewSaveLabel),row.label.data(),row.label.size(),labelBytes))return;
    row.slotBytes=1;row.labelBytes=labelBytes;row.locationBytes=row.playTimeBytes=0;
    row.isNewSave=true;row.generation=event.epoch;row.listSerial=cache.listSerial;
}
void listClearBefore(Event& event) {if(active(event))clearList();}
void focusAfter(Event& event) {
    unsigned capacity=0;
    if(!active(event,&capacity))return;
    const auto index=static_cast<unsigned>(event.args[0]);
    if(index>=capacity)return;
    const auto& row=cache.rows[index];
    if(row.generation!=event.epoch||row.listSerial!=cache.listSerial)return;
    if(cache.focused&&cache.focusIndex==index&&cache.focusSerial==cache.listSerial)return;
    SaveSnapshot snapshot{};snapshot.kind=static_cast<unsigned>(row.isNewSave?SnapshotKind::NewSave:SnapshotKind::Row);
    snapshot.listSerial=row.listSerial;snapshot.slotBytes=row.slotBytes;snapshot.locationBytes=row.locationBytes;
    snapshot.playTimeBytes=row.playTimeBytes;snapshot.labelBytes=row.labelBytes;
    std::memcpy(snapshot.slot.data(),row.slot.data(),row.slotBytes);
    std::memcpy(snapshot.location.data(),row.location.data(),row.locationBytes);
    std::memcpy(snapshot.playTime.data(),row.playTime.data(),row.playTimeBytes);
    std::memcpy(snapshot.label.data(),row.label.data(),row.labelBytes);
    if(!speechq::captureDomain(speechq::Ffx2SaveDomain,snapshot,event.epoch))return;
    cache.focused=true;cache.focusIndex=index;cache.focusSerial=cache.listSerial;
}
void counterAfter(Event& event) {
    if(!active(event,nullptr,true))return;
    if(event.args[0]>LastMissionRows)return;
    const auto value=static_cast<unsigned>(event.args[0]);
    if(cache.hasCounter&&cache.counter==value)return;
    SaveSnapshot snapshot{};snapshot.kind=static_cast<unsigned>(SnapshotKind::Counter);
    snapshot.counter=value;snapshot.listSerial=cache.listSerial;
    if(!speechq::captureDomain(speechq::Ffx2SaveDomain,snapshot,event.epoch))return;
    cache.hasCounter=true;cache.counter=value;
}
void resultAfter(Event& event) {
    if(!active(event))return;
    cache.focused=false;cache.questionOpen=false;cache.hasChoice=false;expireQuestion();
    SaveSnapshot snapshot{};snapshot.kind=static_cast<unsigned>(SnapshotKind::Result);
    snapshot.dialogSerial=standardPopupSerial.fetch_add(1,std::memory_order_acq_rel)+1;
    if(!copyUtf8Bytes(ffx2Address(PopupResultText),snapshot.popup.data(),snapshot.popup.size(),snapshot.popupBytes))return;
    speechq::captureDomain(speechq::Ffx2SaveDomain,snapshot,event.epoch);
}
void hideResultBefore(Event& event) {
    if(active(event))standardPopupSerial.fetch_add(1,std::memory_order_release);
}
void questionAfter(Event& event) {
    if(!active(event))return;
    cache.focused=false;
    cache.questionOpen=false;cache.hasChoice=false;expireQuestion();
    SaveSnapshot snapshot{};snapshot.kind=static_cast<unsigned>(SnapshotKind::Question);
    if(!copyUtf8Bytes(ffx2Address(PopupQuestionText),snapshot.popup.data(),snapshot.popup.size(),snapshot.popupBytes)||
       !copyUtf8Bytes(ffx2Address(PopupYesText),snapshot.yes.data(),snapshot.yes.size(),snapshot.yesBytes)||
       !copyUtf8Bytes(ffx2Address(PopupNoText),snapshot.no.data(),snapshot.no.size(),snapshot.noBytes))return;
    const bool confirmedOverwrite=event.args[0]==0x4d9&&
        (event.caller==ffx2Address(0x11d806)||event.caller==ffx2Address(0x11d829));
    const auto knownDefault=confirmedOverwrite?0u:0xffffffffu;
    cache.hasChoice=knownDefault<=1;cache.choice=knownDefault;cache.questionOpen=true;
    snapshot.choice=knownDefault;
    snapshot.dialogSerial=cache.dialogSerial;
    speechq::captureDomain(speechq::Ffx2SaveDomain,snapshot,event.epoch);
}
void buttonAfter(Event& event) {
    if(!active(event))return;
    if(!cache.questionOpen)return;
    const auto selected=read<std::uint32_t>(ffx2Address(QuestionChoice),0xffffffffu);
    if(selected>1)return;
    if(cache.hasChoice&&cache.choice==selected)return;
    SaveSnapshot snapshot{};snapshot.kind=static_cast<unsigned>(SnapshotKind::Button);snapshot.choice=selected;snapshot.dialogSerial=cache.dialogSerial;
    if(!copyUtf8Bytes(ffx2Address(PopupYesText),snapshot.yes.data(),snapshot.yes.size(),snapshot.yesBytes)||
       !copyUtf8Bytes(ffx2Address(PopupNoText),snapshot.no.data(),snapshot.no.size(),snapshot.noBytes))return;
    if(!speechq::captureDomain(speechq::Ffx2SaveDomain,snapshot,event.epoch))return;
    cache.hasChoice=true;cache.choice=selected;
}
void popupCloseAfter(Event& event) {
    if(!active(event))return;
    cache.questionOpen=false;cache.hasChoice=false;expireQuestion();
}

constexpr unsigned NoRelocation=0xffffffffu;
struct Site {unsigned rva;const std::uint8_t* bytes;unsigned count;unsigned relocationOffset;unsigned relocationRva;Handler before;Handler after;};
constexpr std::uint8_t PopulatePrologue[]={0x55,0x8b,0xec,0xff,0x75,0x08,0x68};
constexpr std::uint8_t NewSavePrologue[]={0x6a,0x00,0x68,0x68,0xf6,0xde,0x00};
constexpr std::uint8_t OpenPrologue[]={0x55,0x8b,0xec,0x83,0xec,0x20,0x56};
constexpr std::uint8_t RefreshPrologue[]={0x8b,0x0d,0x50,0xee,0xde,0x00};
constexpr std::uint8_t FocusPrologue[]={0x55,0x8b,0xec,0xff,0x75,0x08,0x68};
constexpr std::uint8_t CounterPrologue[]={0x55,0x8b,0xec,0x68,0xe0,0xf5,0xde,0x00};
constexpr std::uint8_t ResultPrologue[]={0x55,0x8b,0xec,0x68,0x68,0xf0,0xde,0x00};
constexpr std::uint8_t QuestionPrologue[]={0x55,0x8b,0xec,0x68,0xa8,0xf2,0xde,0x00};
constexpr std::uint8_t ButtonPrologue[]={0x8b,0x0d,0x50,0xee,0xde,0x00,0x6a,0x01};
constexpr std::uint8_t DestroyPrologue[]={0x56,0x8b,0x35,0x50,0xee,0xde,0x00};
constexpr std::uint8_t LmPopulatePrologue[]={0x55,0x8b,0xec,0xff,0x75,0x08,0x68,0,0,0,0};
const Site sites[]={
    {ListPopulate,PopulatePrologue,sizeof PopulatePrologue,NoRelocation,0,nullptr,[](Event& e){populationAfter(e,false);}},
    {NewSaveRow,NewSavePrologue,sizeof NewSavePrologue,3,0x9ef668,nullptr,[](Event& e){newSaveAfter(e,false);}},
    {ListOpen,OpenPrologue,sizeof OpenPrologue,NoRelocation,0,listClearBefore,nullptr},
    {ListRefresh,RefreshPrologue,sizeof RefreshPrologue,2,0x9eee50,listClearBefore,nullptr},
    {ListFocus,FocusPrologue,sizeof FocusPrologue,NoRelocation,0,nullptr,focusAfter},
    {SaveResult,ResultPrologue,sizeof ResultPrologue,4,0x9ef068,nullptr,resultAfter},
    {SaveQuestion,QuestionPrologue,sizeof QuestionPrologue,4,0x9ef2a8,nullptr,questionAfter},
    {QuestionButton,ButtonPrologue,sizeof ButtonPrologue,2,0x9eee50,nullptr,buttonAfter},
    {PopupClose,ButtonPrologue,sizeof ButtonPrologue,2,0x9eee50,nullptr,popupCloseAfter},
    {0x12ac60,ButtonPrologue,sizeof ButtonPrologue,2,0x9eee50,hideResultBefore,nullptr},
    {0x12b440,DestroyPrologue,sizeof DestroyPrologue,3,0x9eee50,listClearBefore,nullptr}
};
const Site lmSites[]={
    {0x12b190,LmPopulatePrologue,sizeof LmPopulatePrologue,7,0x9efa68,nullptr,[](Event& e){populationAfter(e,true);}},
    {0x12aeb0,NewSavePrologue,sizeof NewSavePrologue,3,0x9ef7c8,nullptr,[](Event& e){newSaveAfter(e,true);}},
    {0x12aff0,CounterPrologue,sizeof CounterPrologue,4,0x9ef5e0,nullptr,counterAfter},
};
template<size_t N> bool verifySites(const Site (&group)[N]) {
    for(const auto& site:group) {
        std::array<std::uint8_t,16> actual{};
        if(site.count>actual.size()||!copy(ffx2Address(site.rva),actual.data(),site.count))return false;
        for(unsigned i=0;i<site.count;++i) {
            if(site.relocationOffset!=NoRelocation&&i>=site.relocationOffset&&i<site.relocationOffset+sizeof(std::uint32_t))continue;
            if(actual[i]!=site.bytes[i])return false;
        }
        if(site.relocationOffset!=NoRelocation) {
            if(site.relocationOffset+sizeof(std::uint32_t)>site.count)return false;
            std::uint32_t operand=0;std::memcpy(&operand,actual.data()+site.relocationOffset,sizeof operand);
            if(operand!=static_cast<std::uint32_t>(ffx2Address(site.relocationRva)))return false;
        }
    }
    return true;
}
}
#endif

bool installFfx2SaveReader() {
#if FFX2_EXPERIMENTAL_LISTS
    if(nativeProfile!=NativeProfile::Ffx2||!verifySites(sites))return false;
    speechq::registerDomain(speechq::Ffx2SaveDomain,prepareSave,nullptr);
    for(const auto& site:sites) {
        if(!hookAddress(ffx2Address(site.rva),ffx2HookId(site.rva),site.before,site.after))return false;
    }
    // The startup flag can be written after bootstrap. Verify the optional
    // callbacks independently and admit LM events only after the whole set installs.
    lmInstalled=verifySites(lmSites);
    if(lmInstalled) for(const auto& site:lmSites) {
        if(!hookAddress(ffx2Address(site.rva),ffx2HookId(site.rva),site.before,site.after)) {
            lmInstalled=false;break;
        }
    }
    if(!lmInstalled)recordLog("FFX-2 Last Mission save hooks unavailable");
    return true;
#else
    return false;
#endif
}
}
