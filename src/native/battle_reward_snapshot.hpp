#pragma once
#include "ffx2_menu_snapshot.hpp"
#include <array>

namespace ffx {
struct BattleRewardName {
    std::array<uint8_t,ffx2menu::EnglishCharsetBytes> charset{};
    std::array<uint8_t,96> name{};
    unsigned size=0,id=0,count=0;
};
struct BattleRewardRow {
    decltype(BattleRewardName::name) name{};
    unsigned size=0,id=0,count=0;
};
struct BattleRewardSnapshot {
    unsigned exp=0,gil=0,gridCount=0,dressCount=0,gridId=0,dressId=0,gridBytes=0,dressBytes=0;
    decltype(BattleRewardName::charset) charset{};
    decltype(BattleRewardName::name) gridName{},dressName{};
    std::array<BattleRewardRow,9> ap{};
    std::array<BattleRewardRow,24> items{};
};
struct TextPlan;
unsigned planRewardName(TextPlan&,const BattleRewardName&);
bool presentBattleRewards(const BattleRewardSnapshot&);
bool ffx2BattleRewardsActive();
void installBattleReviewControls();
}
