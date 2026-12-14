// Run the production results worker, selection detail, and registered hotkeys
// against an owned synthetic reward. Never call an FFX native getter in X-2.
#include "../battle_reward_snapshot.hpp"
#include "../status_review.hpp"
#include "../profile.hpp"
#include "../ffx2_battle_events.hpp"
#include "../settings.hpp"
#include "test_copied_controls.hpp"
#include "test_speech_domains.hpp"
#include <cstdio>
#include <cstdlib>

namespace {
struct Key {void(*handler)(bool);bool(*available)();};
Key keys[256]{};
std::vector<std::wstring> spoken;
bool native=true,automatic=false,active=true;
void require(bool ok,const char* message) {
    if(!ok) {std::fprintf(stderr,"FAIL: %s\n",message);std::exit(1);}
}
void drain() {
    spoken.clear();native=false;ffx::drainSpeechDomainsForTest();native=true;
}
void press(unsigned vk,const wchar_t* expected) {
    const auto key=keys[vk];
    require(key.handler && key.available && key.available(),"results key is bound and available");
    key.handler(false);drain();
    require(spoken.size()==1 && spoken[0]==expected,"review speech matches selected row");
}
}
namespace ffx {
namespace ffx2battle {std::atomic<unsigned> episode{1};}
std::atomic<int> scene{0};
unsigned generation() {return 1;}
int setting(Setting s) {return s==Setting::Speech || (s==Setting::AutoDetail && automatic);}
uintptr_t address(unsigned) {std::abort();}
bool copy(uintptr_t,void*,size_t) {std::abort();}
bool hook(unsigned,Handler,Handler) {std::abort();}
bool outputDialogue(const std::wstring& text,bool,const char*,bool) {
    require(!native,"results speech stays on worker");spoken.push_back(text);return true;
}
std::wstring menuIndex(unsigned,unsigned) {std::abort();}
bool battleResultsReviewActive() {require(native,"results availability stays on game owner");return active;}
void refreshBattleResultReview() {}
void installGridStatus() {std::abort();}
TextRef planPlayerName(TextPlan&,int) {std::abort();}
TextRef planRecordName(TextPlan&,unsigned,unsigned) {std::abort();}
TextRef planMenuText(TextPlan&,int,unsigned) {std::abort();}
TextRef planEquippedItemName(TextPlan&,unsigned,bool) {std::abort();}
bool helpMenuContext() {std::abort();}
bool escMenuActive() {std::abort();}
bool sphereGridOpen() {std::abort();}
bool readCopiedTextDetail() {return false;}
void resetCopiedTextDetail() {}
void hotkeyWhen(unsigned vk,void(*handler)(bool),bool(*available)()) {
    require(vk<256 && !keys[vk].handler,"review key registered once");keys[vk]={handler,available};
}
}
int main() {
    using namespace ffx;
    nativeProfile=NativeProfile::Ffx2;
    installTextPlans();installBattleReviewControls();
    BattleRewardSnapshot reward;
    reward.exp=123;reward.gil=45;
    reward.gridCount=reward.dressCount=1;
    unsigned pos=0;
    for(unsigned i=0;i<74;++i) reward.charset[pos++]=i==1?'B':'A';
    for(unsigned i=0;i<118;++i) {reward.charset[pos++]=0xc3;reward.charset[pos++]=0xa9;}
    reward.gridName[0]=0x30;reward.gridBytes=2;
    reward.dressName[0]=0x31;reward.dressBytes=2;
    const auto opening=reward;
    const std::wstring heading=L"EXP, gil, and items earned.";
    const std::wstring totals=L"EXP earned: 123. Gil earned: 45";
    const auto full=totals+L". Garment Grid: A. Dressphere: B";
    require(presentBattleRewards(reward),"page accepted");
    reward={};drain();
    require(spoken==std::vector<std::wstring>{heading,totals},"Autodetail Off speaks only heading and original totals");
    press('I',(heading+L" "+full).c_str());
    press(VK_DOWN,L"EXP earned: 123");press(VK_RIGHT,L"Gil earned: 45");
    press(VK_OEM_PERIOD,L"Garment Grid: A");press(VK_OEM_COMMA,L"Gil earned: 45");
    press(VK_UP,L"EXP earned: 123");press(VK_LEFT,heading.c_str());
    press(VK_UP,L"Dressphere: B");
    closeBattleReview();drain();
    require(!keys['I'].available() && !keys[VK_UP].available() && !readSelectionDetail(),"close releases movement and details");
    automatic=true;
    require(presentBattleRewards(opening),"automatic page accepted");drain();
    require(spoken==std::vector<std::wstring>{heading,full},"Autodetail On includes both award names");
    closeBattleReview();drain();
    require(presentBattleRewards(opening),"late page accepted");
    closeBattleReview();drain();
    require(spoken==std::vector<std::wstring>{heading,full},"fast Confirm preserves accepted totals like FFX");
    require(presentBattleRewards(opening),"old encounter page accepted");
    ++ffx2battle::episode;closeBattleReview();drain();
    require(spoken.empty(),"next encounter cannot replay a queued page");
    reward.gridCount=1; // Missing name data must not create a guessed row.
    require(presentBattleRewards(reward),"empty award page accepted");drain();
    require(spoken==std::vector<std::wstring>{heading,L"EXP earned: 0. Gil earned: 0"},"zero totals have no invented items");
    std::puts("PASS: X-2 reward presentation, review keys, cursor, Autodetail, exit and stale page retirement.");
}
