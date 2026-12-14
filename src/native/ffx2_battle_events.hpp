#pragma once
#include "events.hpp"
#include "ffx2_menu_snapshot.hpp"
namespace ffx::ffx2battle {
enum class Observation : unsigned {Message,Popup,Death};
struct Variable {
    int32_t number=0;
    unsigned type=~0u,length=0;
    std::array<uint8_t,128> text{};
};
struct Popup {
    uint8_t target,label,hits,extra;
    uint16_t command,flags;
    int32_t hp,mp,third;
};
static_assert(sizeof(Popup)==0x14 && offsetof(Popup,hp)==8);
struct Packet {
    Observation kind=Observation::Message;
    unsigned episode=0,length=0;
    std::array<uint8_t,256> text{};
    std::array<uint8_t,ffx2menu::EnglishCharsetBytes> charset{};
    Variable variables[2]{};
    Popup popup{};
};
extern std::atomic<unsigned> episode;
void installBattleEventSpeech();
uintptr_t character(unsigned index);
void messageTick(Event&);
void popup(Event&);
void deathBefore(Event&);
void deathAfter(Event&);
void battleStart(Event&);
void resultsOpen(Event&);
void resultsUpdate(Event&);
void installEventOwners();
void resetMenuFocus();
void hudBefore(Event&);
void hudAfter(Event&);
void hudRow(Event&);
void hudGauge(Event&);
void installPartyReader();
}
