#include "battle_result_rows.hpp"
#if FFX2_EXPERIMENTAL_BATTLE
#include "battle_reward_snapshot.hpp"
#endif
namespace ffx {
TextRef battleResultNumber(TextPlan& p,const wchar_t* label,unsigned number) {
    return planConcat(p,planLiteral(p,label),planInteger(p,number));
}
void addBattleResultNumber(StatusBatch& batch,const wchar_t* label,unsigned number,bool mandatory) {
    TextPlan p;prepareTextPlan(p,"battle-results",false);
    p.context[6]=mandatory;
    addStatusRow(batch,p,battleResultNumber(p,label,number));
}
StatusBatch beginBattleResultPage(int pageIndex,const wchar_t* title,bool present,bool replace) {
    auto batch=beginStatusRows(0,pageIndex,false,replace,replace);
    batch.battle=true;batch.present=present;
    {
        TextPlan heading;prepareTextPlan(heading,"battle-results",false);
        addStatusRow(batch,heading,planLiteral(heading,title));
    }
    return batch;
}
#if FFX2_EXPERIMENTAL_BATTLE
bool presentBattleRewards(const BattleRewardSnapshot& s) {
    auto batch=beginBattleResultPage(0,L"EXP, gil, and items earned.",true,true);
    addBattleResultNumber(batch,L"EXP earned: ",s.exp,true);
    addBattleResultNumber(batch,L"Gil earned: ",s.gil,true);
    auto counted=[&](const BattleRewardRow& row,bool ap) {
        if(!row.count) return;
        TextPlan p;prepareTextPlan(p,"battle-results",false);
        p.context[6]=ap;
        const auto name=planRewardName(p,{s.charset,row.name,row.size,row.id,row.count});
        const auto line=planConcat(p,name,battleResultNumber(p,ap?L". AP earned: ":L" x",row.count));
        addStatusRow(batch,p,planPair(p,TextPlanOp::IfText,name,line),0,true);
    };
    for(const auto& row:s.ap) counted(row,true);
    for(const auto& row:s.items) counted(row,false);
    auto reward=[&](const wchar_t* kind,const auto& name,unsigned size,unsigned id,unsigned count) {
        TextPlan p;prepareTextPlan(p,"battle-results",false);
        const auto label=planLiteral(p,kind);
        const auto value=planRewardName(p,{s.charset,name,size,id,count});
        const auto line=planConcat(p,label,planConcat(p,planLiteral(p,L": "),value));
        addStatusRow(batch,p,planPair(p,TextPlanOp::IfText,value,line),0,true);
    };
    if(s.gridCount) reward(L"Garment Grid",s.gridName,s.gridBytes,s.gridId,s.gridCount);
    if(s.dressCount) reward(L"Dressphere",s.dressName,s.dressBytes,s.dressId,s.dressCount);
    return finishStatusRows(batch);
}
#endif
}
