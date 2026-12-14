#pragma once
#include "status_review.hpp"
namespace ffx {
TextRef battleResultNumber(TextPlan&,const wchar_t* label,unsigned number);
void addBattleResultNumber(StatusBatch&,const wchar_t* label,unsigned number,bool mandatory=false);
StatusBatch beginBattleResultPage(int page,const wchar_t* title,bool present,bool replace);
}
