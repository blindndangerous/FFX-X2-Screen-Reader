// Original HUD draw -> accepted clipped identifying quad -> owner POD frame.
// No internal forecast enumeration, text processing, sorting or worker pointers.
#include "battle_hud.hpp"
#include "events.hpp"
#include "ready_game_text.hpp"
#include <cmath>
#include <cstring>
namespace ffx {
namespace {
struct Turn {unsigned sprite=0;float y=0;};
struct Frame {
    unsigned epoch=0,count=0,meters=0;
    std::array<Turn,32> turns{};std::array<BattleMeter,3> gauges{};
    std::array<BattlePanel,3> panels{};
} pending,displayed;
bool drawing=false,status=false,row=false,icon=false,meter=false,accepted=false,quadEligible=false;
unsigned sprite=0,quad=0,slot=0;
BattleMeter drawnMeter;
float rowY=0;
std::array<unsigned,3> statusActors{};unsigned statusCount=0;
unsigned panelCount=0,panelIndex=3,numberOrdinal=0,statusMode=255;
struct Number {bool active=false;unsigned panel=3,field=0;int value=0;} number;
uintptr_t numberClipReturn=0;
float scalar(uintptr_t bits) {const auto word=static_cast<uint32_t>(bits);float f;std::memcpy(&f,&word,4);return f;}
bool ready() {return drawing && pending.epoch==generation() && inBattle();}
void parentCall(Event&) {} // Establish the verified nearest hooked parent.
bool rectangle(const Event& e) {
    const float x0=read<float>(e.args[0],-100000),y0=read<float>(e.args[1],-100000),
        x1=read<float>(e.args[2],-100000),y1=read<float>(e.args[3],-100000);
    return std::isfinite(x0) && std::isfinite(y0) && std::isfinite(x1) && std::isfinite(y1) &&
        x1>x0 && y1>y0 && x1>0 && y1>0 && x0<512 && y0<416;
}
void frameBefore(Event&) {
    pending={};pending.epoch=generation();drawing=inBattle();status=row=icon=meter=false;number={};
}
void frameAfter(Event&) {
    if(ready())displayed=pending;else displayed={};
    drawing=status=row=icon=meter=false;
}
void rowBefore(Event& e) {
    row=ready() && e.parentRva==0x4a0520;accepted=false;
    rowY=scalar(e.args[3]);if(!std::isfinite(rowY) || std::abs(rowY)>1000000)row=false;
}
void rowAfter(Event&) {row=icon=false;}
void iconBefore(Event& e) {
    icon=ready() && row && e.parentRva==0x4a1660;quad=0;sprite=static_cast<unsigned>(e.args[0]);
    if(sprite<0x1b8 || sprite>0x1d4)icon=false;
}
void iconAfter(Event&) {icon=false;}
void texturedBefore(Event& e) {
    quadEligible=ready() && icon && e.parentRva==0x49e5d0 && e.args[0]==400;
    // Lettered enemies draw an anonymous backdrop first. Only the identifying
    // letter quad qualifies them; clipping the letter never reveals its label.
    if(quadEligible) {++quad;quadEligible=(sprite>=0x1c3 && sprite<=0x1d2)?quad==2:quad==1;}
}
void texturedAfter(Event&) {quadEligible=false;}
void clippedTexture(Event& e) {
    if(!ready() || !e.result)return;
    if(number.active && e.parentRva==0x505890 && e.caller==numberClipReturn && rectangle(e)) {
        auto& panel=pending.panels[number.panel];panel.values[number.field]=number.value;panel.mask|=1u<<number.field;
    }
    if(!icon || !quadEligible || e.parentRva!=0x503bb0 || !rectangle(e))return;
    // The caller's qualified textured quad is live on this native call stack.
    if(!accepted && ((sprite>=0x1c3 && sprite<=0x1d2)?quad==2:quad==1) && pending.count<pending.turns.size()) {
        pending.turns[pending.count++]={sprite,rowY};accepted=true;
    }
}
void statusBefore(Event& e) {
    status=ready() && e.parentRva==0x49b2d0;statusCount=slot=panelCount=0;panelIndex=3;number={};
    if(!status)return;
    // This is the native three-row table used by this exact draw, including
    // empty rows. No roster/party scan is used to manufacture visible meters.
    for(unsigned i=0;i<3;++i) {const auto id=read<uint16_t>(address(0xf3f76c)+i*2,255);if(id!=255)statusActors[statusCount++]=id;}
    statusMode=read<uint8_t>(address(0xf3d742),255);
}
void statusAfter(Event&) {status=meter=false;number={};}
void panelName(Event& e) {
    if(!ready() || !status || e.parentRva!=0x4963c0)return;
    if(panelCount>=3) {panelIndex=3;return;}
    panelIndex=panelCount++;numberOrdinal=0;
    if(panelIndex>=statusCount || e.args[0]!=statusActors[panelIndex] || e.args[0]>=18) {panelIndex=3;return;}
    pending.panels[panelIndex].actor=static_cast<unsigned>(e.args[0]);
}
void numberBefore(Event& e) {
    number={};
    if(!ready() || !status || e.parentRva!=0x4963c0 || panelIndex>=3 || numberOrdinal>=2)return;
    const auto ordinal=numberOrdinal++;
    if(statusMode!=0 && statusMode!=1 && statusMode!=3)return;
    const auto value=static_cast<int>(e.args[0]);if(value<0)return;
    const auto field=statusMode==3?ordinal*2:statusMode==1?ordinal+2:ordinal;
    number={true,panelIndex,field,value};
}
void numberAfter(Event&) {number={};}
void meterBefore(Event& e) {
    meter=ready() && status && e.parentRva==0x4963c0 && slot<statusCount;
    accepted=false;if(!meter)return;
    const auto actor=statusActors[slot++];const int maximum=read<int16_t>(address(0x21d0aa4));
    const auto fill=static_cast<int>(e.args[0]);
    if(actor>=18 || maximum<=0) {meter=false;return;}
    drawnMeter={actor,static_cast<float>(fill),static_cast<float>(maximum)};
}
void clippedPlain(Event& e) {
    if(!ready() || !meter || e.parentRva!=0x4f4b20 || !e.result || !rectangle(e) || accepted || pending.meters>=pending.gauges.size())return;
    pending.gauges[pending.meters++]=drawnMeter;accepted=true;
}
void meterAfter(Event&) {meter=false;}
struct ReviewCapture {
    BattleParty party;
    std::array<ReadyBattleName,8> names{};
    CopiedControls controls;
};
std::wstring iconName(unsigned value) {
    if(value==0x1c0) return L"Aeon";
    if(value>=0x1c3 && value<=0x1d2) {
        static constexpr const wchar_t* enemies[]={L"Enemy A",L"Enemy B",L"Enemy C",L"Enemy D",L"Enemy E",L"Enemy F",L"Enemy G",L"Enemy H"};
        return enemies[(value-0x1c3)&7];
    }
    return value==0x1d4?L"Unknown":L"Enemy";
}
void prepareHud(const speechq::Header& header,const std::wstring& owned) {
    ReviewCapture s;
    if(!speechq::ownedSnapshot(header,owned,s)) return;
    const auto& party=s.party;
    const auto context=copiedControlContext(s.controls);
    BattlePartyText text;
    if(party.request==BattleRead::Order) {
        if(party.turnCount>party.turns.size()) return;
        for(unsigned i=0;i<party.turnCount;++i) {
            const auto iconIndex=party.turns[i].icon;
            if(iconIndex>=text.turns.size()) return;
            if(text.turns[iconIndex].empty()) text.turns[iconIndex]=iconIndex<s.names.size()?
                renderReadyBattleName(s.names[iconIndex],context):iconName(iconIndex+0x1b8);
        }
    } else {
        for(unsigned i=0;i<text.names.size();++i) text.names[i]=renderReadyBattleName(s.names[i],context);
    }
    emitBattleReview(party,text,header);
}

bool installed=false;
template<Handler reader> void ifInstalled(Event& e) {if(installed) reader(e);}
}
void captureBattleHud(BattleRead request,unsigned actor,float current,float maximum) {
    ReviewCapture s;
    auto& party=s.party;party.request=request;
    const auto epoch=generation();
    const bool fresh=displayed.epoch==epoch;
    if(request==BattleRead::Order && fresh) {
        unsigned copied=0;
        for(unsigned i=0;i<displayed.count;++i) {
            const auto& turn=displayed.turns[i];
            const auto iconIndex=turn.sprite-0x1b8;
            if(iconIndex<s.names.size() && !(copied&(1u<<iconIndex))) {
                copyReadyBattleName(s.names[iconIndex],iconIndex);copied|=1u<<iconIndex;
            }
            party.turns[party.turnCount++]={iconIndex,static_cast<int64_t>(turn.y*1024)};
        }
    } else if(request==BattleRead::Panels && fresh) {
        for(unsigned i=0;i<displayed.panels.size();++i) {
            const auto& panel=displayed.panels[i];
            if(panel.actor>=18 || !panel.mask) continue;
            party.panels[i]=panel;copyReadyBattleName(s.names[i],panel.actor);
        }
    } else if(request==BattleRead::Meters && fresh) {
        for(unsigned i=0;i<displayed.meters;++i) {
            party.meters[i]=displayed.gauges[i];copyReadyBattleName(s.names[i],party.meters[i].actor);
        }
    } else if(actor<31) {
        copyReadyBattleName(s.names[0],actor);
        if(request==BattleRead::Meter) {
            party.meters[0]={actor,current,maximum};
            if(fresh) for(unsigned i=0;i<displayed.meters;++i)
                if(displayed.gauges[i].actor==actor) {party.meters[0]=displayed.gauges[i];break;}
        }
    }
    prepareCopiedControlSnapshot(s.controls);
    speechq::captureDomain(speechq::BattlePartyDomain,s,epoch);
}
void resetBattleHud() {pending={};displayed={};drawing=status=row=icon=meter=false;number={};}
void installBattleHud(void(*reader)(BattleRead)) {
    // Original 8FB940's accepted foreground glyph clip returns at +154.
    // Shadows and unrendered number preparation do not qualify a HUD value.
    numberClipReturn=address(0x4fb940)+0x154;
    installed=hook(0x4a0520,parentCall,nullptr) && hook(0x4f4b20,parentCall,nullptr) &&
        hook(0x49b2d0,ifInstalled<frameBefore>,ifInstalled<frameAfter>) &&
        hook(0x4a1660,ifInstalled<rowBefore>,ifInstalled<rowAfter>) &&
        hook(0x49e5d0,ifInstalled<iconBefore>,ifInstalled<iconAfter>) &&
        hook(0x503bb0,ifInstalled<texturedBefore>,ifInstalled<texturedAfter>) &&
        hook(0x4e5a20,nullptr,ifInstalled<clippedTexture>) &&
        hook(0x4963c0,ifInstalled<statusBefore>,ifInstalled<statusAfter>) &&
        hook(0x496050,ifInstalled<meterBefore>,ifInstalled<meterAfter>) &&
        hook(0x4e58e0,nullptr,ifInstalled<clippedPlain>) &&
        hook(0x39af20,ifInstalled<panelName>,nullptr) &&
        hook(0x505890,ifInstalled<numberBefore>,ifInstalled<numberAfter>);
    if(installed) installBattlePartyReview(inBattle,reader,prepareHud);
}
}
