#pragma once
#include "battle_review.hpp"
namespace ffx {
void installBattleHud(void(*reader)(BattleRead));
void resetBattleHud();
void captureBattleHud(BattleRead request,unsigned actor=255,float current=0,float maximum=0);
}
