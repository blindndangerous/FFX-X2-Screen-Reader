#include "fixture_runtime.hpp"
#include "../text_plan.hpp"
#include "../events.hpp"
#include "../settings.hpp"
#include "test_copied_controls.hpp"
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>
namespace ffx {
bool copy(uintptr_t p,void* out,size_t n) {std::memcpy(out,reinterpret_cast<void*>(p),n);return true;}
unsigned generation() {return 1;}
int setting(Setting s) {return s==Setting::Speech?1:0;}
std::wstring join(const std::vector<std::wstring>& parts,const wchar_t* separator) {
    std::wstring result;for(auto& part:parts) {if(!result.empty()) result+=separator;result+=part;}return result;
}
bool output(const std::wstring&,bool,const char*) {return true;}
bool outputDialogue(const std::wstring&,bool,const char*,bool) {return true;}
bool hook(unsigned,Handler,Handler) {return false;}
void log(const char*,...) {}
void emitSelectionDetailOwned(std::wstring,SelectionDetailToken,bool,const speechq::Header&) {}
void appendSelectionDetailOwned(std::wstring,SelectionDetailToken) {}
std::wstring menuIndex(unsigned,unsigned) {return {};}
}
#include "test_speech_domains.hpp"
namespace ffx::speechq { void notifyPreparation() noexcept {} }
namespace {
void check(bool value,const char* text) {if(!value) {std::printf("FAIL: %s\n",text);std::exit(1);}}
// Production ailment selection and localization are exercised by the reader fixture.
std::wstring target(const wchar_t* suffix) {
    ffx::TextPlan p;ffx::prepareTextPlan(p,"battle-target");
    const auto ailments=*suffix?ffx::planLiteral(p,suffix):0;
    const auto row=ffx::planBattleTarget(p,ffx::planLiteral(p,L"Kimahri"),340,340,1,ailments);
    return ffx::renderTextPlan(p,row,{});
}
}
int main() {
    check(target(L"")==L"Kimahri: HP 340/340","no ailment adds no suffix");
    check(target(L"poison")==L"Kimahri: HP 340/340, poison","poison follows HP");
    check(target(L"curse, doom, 2 turns")==L"Kimahri: HP 340/340, curse, doom, 2 turns","localized status suffix follows vitals");
    const auto vitals=[](int current,int maximum,unsigned kind) {
        ffx::TextPlan p;ffx::prepareTextPlan(p,"battle-target");
        return ffx::renderTextPlan(p,ffx::planBattleTarget(p,ffx::planLiteral(p,L"Kimahri"),current,maximum,kind),{});
    };
    check(vitals(340,340,0)==L"Kimahri","kind 0 is name only");
    check(vitals(120,340,3)==L"Kimahri: HP 120","kind 3 is current HP without the undrawn maximum");
    check(vitals(9,18,4)==L"Kimahri: MP 9","kind 4 is current MP without the undrawn maximum");
    check(vitals(9,18,2)==L"Kimahri: MP 9/18","kind 2 keeps the drawn MP maximum");
    std::puts("PASS: battle target vitals and copied ailment suffix.");
}
