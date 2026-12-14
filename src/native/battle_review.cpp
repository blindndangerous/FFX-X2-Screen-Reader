#include "battle_review.hpp"
#include "events.hpp"
#include "vitals_text.hpp"
#include <algorithm>
#include <cmath>

namespace ffx {
namespace {
bool (*available)()=nullptr;
void (*capture)(BattleRead)=nullptr;

template<BattleRead request> void review(bool) {
    if(available()) capture(request);
}

std::wstring panelVital(const BattlePanel& panel,unsigned field) {
    const bool current=(panel.mask&(1u<<field))!=0,maximum=(panel.mask&(2u<<field))!=0;
    if(!current && !maximum) return {};
    if(current && maximum) return resourcePairText(field!=0,panel.values[field],panel.values[field+1]);
    const auto label=field==0?(current?L"HP ":L"Maximum HP "):(current?L"MP ":L"Maximum MP ");
    return label+std::to_wstring(panel.values[field+!current]);
}

std::wstring panelText(const std::wstring& name,const BattlePanel& panel) {
    const auto values=join({panelVital(panel,0),panelVital(panel,2)},L" ");
    return values.empty()?std::wstring{}:name+L" "+values;
}

std::wstring meterText(const std::wstring& name,const BattleMeter& meter,BattleGauge gauge) {
    if(!std::isfinite(meter.fill) || !std::isfinite(meter.maximum) || meter.maximum<=0) return {};
    const auto percent=std::lround(std::clamp(100.0*meter.fill/meter.maximum,0.0,100.0));
    return name+(gauge==BattleGauge::Atb?L" ATB ":L" Overdrive ")+std::to_wstring(percent)+L"%";
}

std::wstring turnOrder(const BattleParty& party,const BattlePartyText& text) {
    if(!party.turnCount || party.turnCount>party.turns.size()) return L"No turn order displayed";
    // Sort copied presentation coordinates on preparation, never on
    // the native render/input owner. Repeated turns stay separate.
    auto rows=party.turns;
    std::stable_sort(rows.begin(),rows.begin()+party.turnCount,[](const auto& a,const auto& b){return a.order<b.order;});
    std::vector<std::wstring> names;
    for(unsigned i=0;i<party.turnCount;++i)
        if(rows[i].icon<text.turns.size()) names.push_back(text.turns[rows[i].icon]);
    return L"Turn order: "+join(names);
}
}

void installBattlePartyReview(bool(*context)(),void(*reader)(BattleRead),speechq::DomainHandler prepare) {
    available=context;capture=reader;
    speechq::registerDomain(speechq::BattlePartyDomain,prepare,nullptr);
    // Dialogue's plain T chord and the Sphere Grid's O remain independent.
    hotkeyWhen('T',review<BattleRead::Turn>,context);
    hotkeyWhen('H',review<BattleRead::Stats>,context);
    hotkeyChordWhen('O',false,review<BattleRead::Meter>,context);
    hotkeyChordWhen('T',true,review<BattleRead::Order>,context);
    hotkeyChordWhen('H',true,review<BattleRead::Panels>,context);
    hotkeyChordWhen('O',true,review<BattleRead::Meters>,context);
}

void emitBattleReview(const BattleParty& party,const BattlePartyText& text,const speechq::Header& header) {
    const char* producer=nullptr;
    std::wstring speech;
    switch(party.request) {
    case BattleRead::Turn:
        producer="battle-turn-hotkey";speech=text.names[0];break;
    case BattleRead::Stats:
        producer="battle-active-stats";speech=panelText(text.names[0],party.panels[0]);
        if(!speech.empty() && !text.status.empty()) speech+=L". Status: "+text.status;
        break;
    case BattleRead::Meter:
        producer=party.gauge==BattleGauge::Atb?"battle-atb-meter":"battle-overdrive-meter";
        speech=meterText(text.names[0],party.meters[0],party.gauge);break;
    case BattleRead::Order:
        producer="battle-turn-order";speech=turnOrder(party,text);break;
    case BattleRead::Panels:
    case BattleRead::Meters: {
        const bool vitals=party.request==BattleRead::Panels;
        const bool atb=party.gauge==BattleGauge::Atb;
        producer=vitals?"battle-visible-vitals":atb?"battle-visible-atb":"battle-visible-overdrive";
        std::vector<std::wstring> rows;
        for(unsigned i=0;i<text.names.size();++i)
            rows.push_back(vitals?panelText(text.names[i],party.panels[i]):meterText(text.names[i],party.meters[i],party.gauge));
        speech=join(rows);
        if(speech.empty()) speech=vitals?L"No HP or MP panels displayed":
            atb?L"No ATB meters displayed":L"No Overdrive meters displayed";
        break;
    }
    }
    if(!speech.empty()) speechq::emitOwned(std::move(speech),header,producer,false,true);
}
}
