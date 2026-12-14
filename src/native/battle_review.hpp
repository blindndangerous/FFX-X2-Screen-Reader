#pragma once
#include "speech_domains.hpp"
#include <array>
#include <cstdint>

namespace ffx {
enum class BattleRead {Turn,Stats,Meter,Order,Panels,Meters};
enum class BattleGauge {Overdrive,Atb};
struct BattlePanel {
    unsigned actor=255,mask=0;
    std::array<int,4> values{}; // HP, max HP, MP, max MP. One mask bit per displayed value.
};
struct BattleMeter {unsigned actor=255;float fill=0,maximum=0;};
struct BattleTurn {unsigned icon=0;int64_t order=0;};
// Readers populate only the requested data. Row zero holds the active owner
// for unshifted requests. The other reads retain the native presentation order.
struct BattleParty {
    BattleRead request=BattleRead::Turn;
    BattleGauge gauge=BattleGauge::Overdrive;
    std::array<BattlePanel,3> panels{};
    std::array<BattleMeter,3> meters{};
    unsigned turnCount=0;
    std::array<BattleTurn,32> turns{};
};
// Decoded only on preparation, using the reader's owned name/charset bytes.
struct BattlePartyText {
    std::array<std::wstring,3> names;
    std::wstring status;
    std::array<std::wstring,32> turns;
};
void installBattlePartyReview(bool(*available)(),void(*capture)(BattleRead),speechq::DomainHandler prepare);
void emitBattleReview(const BattleParty&,const BattlePartyText&,const speechq::Header&);
}
