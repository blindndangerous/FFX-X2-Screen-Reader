// FFX-2 main-story Save/Load list and popup reader. Static bindings are from
// the pinned executable; gameplay behavior remains unverified.
#include "ffx2_save_reader.hpp"
#include "events.hpp"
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
constexpr unsigned ListPopulate=0x12b070,NewSaveRow=0x12adb0,ListOpen=0x12b380;
constexpr unsigned ListRefresh=0x12ac40,ListFocus=0x12afa0,SaveResult=0x12b290;
constexpr unsigned SaveQuestion=0x12b2f0,QuestionButton=0x12ac20,PopupClose=0x12ac80;
constexpr uintptr_t NewSaveLabel=0x9ef748;
constexpr uintptr_t PopupResultText=0x9eee68,PopupQuestionText=0x9ef2a8;
constexpr uintptr_t PopupYesText=0x9ef4a8,PopupNoText=0x9ef528,QuestionChoice=0x9eb3b8;
// Slot and location use the native buffers at 0x9ec5a0 and 0x9ec5a8.
constexpr unsigned MaxSlotBytes=4,MaxLocationBytes=64,MaxPlayTimeBytes=128;
constexpr unsigned MaxLabelBytes=128,MaxPopupBytes=512,MaxButtonBytes=128;

enum class SnapshotKind : std::uint32_t {Row=1,NewSave,Result,Question,Button};
struct SaveSnapshot {
    std::uint32_t kind=0,slotBytes=0,locationBytes=0,playTimeBytes=0;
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
    unsigned generation=0;
    unsigned long long listSerial=1;
    bool focused=false;
    unsigned focusIndex=0;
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

bool active(const Event& event) {
    return nativeGameThread() && event.epoch==generation() && ffx2MainStory();
}
uintptr_t ffx2Address(unsigned rva) {return address(0)+rva;}
void alignGeneration() {
    const auto current=generation();
    if(cache.generation==current)return;
    cache.generation=current;
    if(++cache.listSerial==0)cache.listSerial=1;
    publishedListSerial.store(cache.listSerial,std::memory_order_release);
    cache.focused=false;cache.questionOpen=false;cache.hasChoice=false;
    cache.dialogSerial=publishedDialogSerial.fetch_add(1,std::memory_order_acq_rel)+1;
}
void expireQuestion() {
    cache.dialogSerial=publishedDialogSerial.fetch_add(1,std::memory_order_acq_rel)+1;
}
void clearList() {
    alignGeneration();
    if(++cache.listSerial==0)cache.listSerial=1;
    publishedListSerial.store(cache.listSerial,std::memory_order_release);
    cache.focused=false;cache.questionOpen=false;cache.hasChoice=false;expireQuestion();
    standardPopupSerial.fetch_add(1,std::memory_order_release);
}

bool copyUtf8Bytes(uintptr_t source,char* out,unsigned capacity,unsigned& length,bool allowEmpty=false) {
    if(!source||source>UINTPTR_MAX-capacity)return false;
    for(unsigned i=0;i<capacity;++i) {
        char byte=0;
        if(!copy(source+i,&byte,1))return false;
        if(!byte) {length=i;return allowEmpty||i!=0;}
        out[i]=byte;
    }
    return false;
}
std::wstring decodeUtf8(const char* text,unsigned bytes) {
    if(!text||!bytes||bytes>static_cast<unsigned>(INT_MAX))return {};
    const int size=MultiByteToWideChar(CP_UTF8,MB_ERR_INVALID_CHARS,text,static_cast<int>(bytes),nullptr,0);
    if(size<=0)return {};
    std::wstring result(static_cast<size_t>(size),L'\0');
    if(MultiByteToWideChar(CP_UTF8,MB_ERR_INVALID_CHARS,text,static_cast<int>(bytes),result.data(),size)!=size)return {};
    return result;
}
void appendPart(std::wstring& out,const std::wstring& value) {
    if(value.empty())return;
    if(!out.empty()) {
        const wchar_t last=out.back();
        out+=(last==L'?'||last==L'!'||last==L'.')?L" ":L". ";
    }
    for(wchar_t c:value) {
        if(c!=L' ' || out.empty() || out.back()!=L' ') out+=c;
    }
}
void prepareSave(const speechq::Header& header,const std::wstring& owned) {
    if(header.generation!=generation()||owned.size()*sizeof(wchar_t)!=sizeof(SaveSnapshot))return;
    SaveSnapshot snapshot{};std::memcpy(&snapshot,owned.data(),sizeof snapshot);
    if(snapshot.slotBytes>snapshot.slot.size()||snapshot.locationBytes>snapshot.location.size()||
       snapshot.playTimeBytes>snapshot.playTime.size()||snapshot.labelBytes>snapshot.label.size()||
       snapshot.popupBytes>snapshot.popup.size()||snapshot.yesBytes>snapshot.yes.size()||
       snapshot.noBytes>snapshot.no.size())return;
    const auto kind=static_cast<SnapshotKind>(snapshot.kind);
    if((kind==SnapshotKind::Row||kind==SnapshotKind::NewSave)&&
       snapshot.listSerial!=publishedListSerial.load(std::memory_order_acquire))return;
    if((kind==SnapshotKind::Question||kind==SnapshotKind::Button)&&
       snapshot.dialogSerial!=publishedDialogSerial.load(std::memory_order_acquire))return;
    if(kind==SnapshotKind::Result && snapshot.dialogSerial!=standardPopupSerial.load(std::memory_order_acquire))return;
    std::wstring speech;
    switch(kind) {
    case SnapshotKind::Row: {
        const auto slot=decodeUtf8(snapshot.slot.data(),snapshot.slotBytes);
        const auto location=decodeUtf8(snapshot.location.data(),snapshot.locationBytes);
        const auto playTime=decodeUtf8(snapshot.playTime.data(),snapshot.playTimeBytes);
        if(slot.empty()||playTime.empty()||(snapshot.locationBytes&&location.empty()))return;
        appendPart(speech,slot==L"0"?L"Autosave":L"Slot "+slot);
        appendPart(speech,location);appendPart(speech,playTime);
        break;
    }
    case SnapshotKind::NewSave:
        speech=decodeUtf8(snapshot.label.data(),snapshot.labelBytes);
        break;
    case SnapshotKind::Result:
        speech=decodeUtf8(snapshot.popup.data(),snapshot.popupBytes);
        break;
    case SnapshotKind::Question:
        {const auto prompt=decodeUtf8(snapshot.popup.data(),snapshot.popupBytes);
         const auto yes=decodeUtf8(snapshot.yes.data(),snapshot.yesBytes);
         const auto no=decodeUtf8(snapshot.no.data(),snapshot.noBytes);
         if(prompt.empty()||yes.empty()||no.empty())return;
         appendPart(speech,prompt);appendPart(speech,yes);appendPart(speech,no);
         if(snapshot.choice==0)appendPart(speech,L"Selected: "+no);
         else if(snapshot.choice==1)appendPart(speech,L"Selected: "+yes);}
        break;
    case SnapshotKind::Button:
        if(snapshot.choice==1) speech=decodeUtf8(snapshot.yes.data(),snapshot.yesBytes);
        else if(snapshot.choice==0) speech=decodeUtf8(snapshot.no.data(),snapshot.noBytes);
        break;
    default:return;
    }
    if(header.generation==generation()&&!speech.empty())
        speechq::emitOwned(std::move(speech),header,"ffx2-save-load",false,true);
}

void populationAfter(Event& event) {
    if(!active(event))return;
    alignGeneration();
    const auto index=static_cast<unsigned>(event.args[0]);
    if(index>=MainStoryRows)return;
    auto& row=cache.rows[index];row.generation=0;row.listSerial=0;
    if(cache.focused&&cache.focusIndex==index)cache.focused=false;
    unsigned slotBytes=0,locationBytes=0,playTimeBytes=0;
    if(!copyUtf8Bytes(event.args[1],row.slot.data(),row.slot.size(),slotBytes)||
       !copyUtf8Bytes(event.args[2],row.location.data(),row.location.size(),locationBytes,true)||
       !copyUtf8Bytes(event.args[7],row.playTime.data(),row.playTime.size(),playTimeBytes))return;
    row.slotBytes=slotBytes;row.locationBytes=locationBytes;row.playTimeBytes=playTimeBytes;row.labelBytes=0;
    row.isNewSave=false;row.generation=event.epoch;row.listSerial=cache.listSerial;
}
void newSaveAfter(Event& event) {
    if(!active(event))return;
    alignGeneration();
    auto& row=cache.rows[0];row.generation=0;row.listSerial=0;
    if(cache.focused&&cache.focusIndex==0)cache.focused=false;
    unsigned labelBytes=0;
    row.slot[0]='0';
    if(!copyUtf8Bytes(ffx2Address(NewSaveLabel),row.label.data(),row.label.size(),labelBytes))return;
    row.slotBytes=1;row.labelBytes=labelBytes;row.locationBytes=row.playTimeBytes=0;
    row.isNewSave=true;row.generation=event.epoch;row.listSerial=cache.listSerial;
}
void listClearBefore(Event& event) {if(active(event))clearList();}
void focusAfter(Event& event) {
    if(!active(event))return;
    alignGeneration();
    const auto index=static_cast<unsigned>(event.args[0]);
    if(index>=MainStoryRows)return;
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
void resultAfter(Event& event) {
    if(!active(event))return;
    alignGeneration();cache.focused=false;cache.questionOpen=false;cache.hasChoice=false;expireQuestion();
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
    alignGeneration();cache.focused=false;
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
    alignGeneration();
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
    alignGeneration();cache.questionOpen=false;cache.hasChoice=false;expireQuestion();
}

constexpr unsigned NoRelocation=0xffffffffu;
struct Site {unsigned rva;const std::uint8_t* bytes;unsigned count;unsigned relocationOffset;unsigned relocationRva;Handler before;Handler after;};
constexpr std::uint8_t PopulatePrologue[]={0x55,0x8b,0xec,0xff,0x75,0x08,0x68};
constexpr std::uint8_t NewSavePrologue[]={0x6a,0x00,0x68,0x68,0xf6,0xde,0x00};
constexpr std::uint8_t OpenPrologue[]={0x55,0x8b,0xec,0x83,0xec,0x20,0x56};
constexpr std::uint8_t RefreshPrologue[]={0x8b,0x0d,0x50,0xee,0xde,0x00};
constexpr std::uint8_t FocusPrologue[]={0x55,0x8b,0xec,0xff,0x75,0x08,0x68};
constexpr std::uint8_t ResultPrologue[]={0x55,0x8b,0xec,0x68,0x68,0xf0,0xde,0x00};
constexpr std::uint8_t QuestionPrologue[]={0x55,0x8b,0xec,0x68,0xa8,0xf2,0xde,0x00};
constexpr std::uint8_t ButtonPrologue[]={0x8b,0x0d,0x50,0xee,0xde,0x00,0x6a,0x01};
constexpr std::uint8_t DestroyPrologue[]={0x56,0x8b,0x35,0x50,0xee,0xde,0x00};
const Site sites[]={
    {ListPopulate,PopulatePrologue,sizeof PopulatePrologue,NoRelocation,0,nullptr,populationAfter},
    {NewSaveRow,NewSavePrologue,sizeof NewSavePrologue,3,0x9ef668,nullptr,newSaveAfter},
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
bool verifySites() {
    for(const auto& site:sites) {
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
    if(nativeProfile!=NativeProfile::Ffx2||!verifySites())return false;
    speechq::registerDomain(speechq::Ffx2SaveDomain,prepareSave,nullptr);
    for(const auto& site:sites) {
        if(!hookAddress(ffx2Address(site.rva),ffx2HookId(site.rva),site.before,site.after))return false;
    }
    return true;
#else
    return false;
#endif
}
}
