#if FFX2_EXPERIMENTAL_BATTLE
#include "ffx2_battle_events.hpp"
#include "ffx2_scan.hpp"
#include "vitals_text.hpp"
#include "ffx2_table_text.hpp"
#include "battle_speech.hpp"
#include "battle_status_names.hpp"
#include "log_capture.hpp"

namespace ffx::ffx2battle {
std::atomic<unsigned> episode{1};
namespace {
void unavailable(const Packet& p) {
    recordLog("FFX-2 battle unresolved kind=%u actor=%u target=%u id=%x",
        static_cast<unsigned>(p.kind),p.actor,p.target,p.id);
}
void status(const Packet& p,const std::wstring& name,const speechq::Header& header) {
    const auto& old=p.oldStatus;
    const auto& now=p.newStatus;
    // KO and its cleanup belong to the death latch. Compare presence only,
    // so extending an existing effect does not announce another gain.
    if(now.flags&1) return;
    std::vector<std::wstring> changes;
    if(old.flags&1) changes.push_back(L"revived");
    const auto changed=old.flags^now.flags;
    if(changed&0x20) changes.push_back(std::wstring(battlePermanentStatus[3])+((now.flags&0x20)?L"":L" cured"));
    const wchar_t* const timed[]={battleTemporalStatus[3],battleTemporalStatus[4],battleTemporalStatus[5],
        battleTemporalStatus[10],battleTemporalStatus[11],battleTemporalStatus[12],L"stop"};
    unsigned unknown=0;
    for(unsigned i=0;i<now.timed.size();++i) {
        if((old.timed[i]!=0)==(now.timed[i]!=0)) continue;
        if(i>=_countof(timed)) {unknown|=1u<<i;continue;}
        changes.push_back(std::wstring(timed[i])+(now.timed[i]?L"":L" ended"));
    }
    if((changed&~0x21u) || unknown)
        recordLog("FFX-2 battle unresolved status actor=%u flags=%x timed=%x",p.actor,changed&~0x21u,unknown);
    if(!changes.empty()) speechq::emitOwned(name+L": "+join(changes),header,"battle-status",false,false);
}
void prepareScan(speechq::Header header,const ScanSnapshot& s) {
    if(s.version!=scanVersion.load() || s.episode!=episode.load()) return;
    ffx2text::Charset charset;
    if(!parseFfx2Charset(s.charset,static_cast<unsigned>(s.charset.size()),charset)) return;
    const auto decode=[&](const auto& bytes,unsigned length) {
        return length && length<=bytes.size()?ffx2text::menuLine(ffx2text::decode(bytes.data(),length,charset)):std::wstring{};
    };
    const auto label=[&](const ScanLabel& l){return decode(l.bytes,l.length);};
    const auto name=label(s.name);
    if(name.empty()) return;
    std::wstring line=L"Scan. "+battleTargetText(name,s.hp,s.maxHp,1)+L". "+resourcePairText(true,s.mp,s.maxMp);
    const auto type=label(s.classification);
    if(!type.empty()) line+=L". Classification: "+type;
    for(unsigned i=0;i<s.elements.size();++i) {
        const auto element=label(s.elements[i]),effect=label(s.effects[i]);
        if(!element.empty() && !effect.empty()) line+=L". "+element+L": "+effect;
    }
    const auto strip=[&](const ScanStrip& icons,const wchar_t* heading) {
        bool first=true;
        for(const auto& icon:icons) {
            const auto text=label(icon.name);
            if(text.empty()) continue;
            line+=first?heading:L", ";first=false;
            line+=text;
            if(icon.magnitude) line+=L" "+std::to_wstring(icon.magnitude);
        }
    };
    strip(s.status,L". Status: ");
    strip(s.immune,L". Immune: ");
    const auto description=decode(s.description,s.length);
    if(!description.empty()) line+=L". "+description;
    header.ticketSource=&scanVersion;header.ticket=s.version;
    emitBattleMessage(std::move(line),header);
}
void prepare(const speechq::Header& header,const std::wstring& owned) {
    static_assert(sizeof(ScanSnapshot)!=sizeof(Packet),"Battle payloads are dispatched by size");
    if(owned.size()*sizeof(wchar_t)==sizeof(ScanSnapshot)) {
        ScanSnapshot scan;
        if(speechq::ownedSnapshot(header,owned,scan)) prepareScan(header,scan);
        return;
    }
    Packet p;
    if(!speechq::ownedSnapshot(header,owned,p) || p.episode!=episode.load() || p.length>p.text.size()) return;
    auto ticket=header;ticket.ticketSource=&episode;ticket.ticket=p.episode;
    if(p.kind==Observation::GameOver) {
        speechq::emitOwned(L"Game over.",ticket,"ffx2-game-over",false,true);
        return;
    }
    if(p.kind==Observation::Popup && p.popup.label && (p.popup.label!=1 || !p.length)) {
        recordLog("FFX-2 battle popup label=%u",static_cast<unsigned>(p.popup.label));
#ifdef FFX_DEV_UTILITIES
        static unsigned remaining=12;
        if(remaining) {
            --remaining;
            recordLog("FFX-2 unresolved popup target=%u command=%x flags=%x hits=%u",
                p.target,p.id,unsigned(p.popup.flags),unsigned(p.popup.hits));
        }
#endif
    }
    if(!p.length) {if(!p.popup.label) unavailable(p);return;}
    ffx2text::Charset charset;
    if(!parseFfx2Charset(p.charset,static_cast<unsigned>(p.charset.size()),charset)) {unavailable(p);return;}
    if(p.kind==Observation::Message) {
        std::array<std::string,2> values;
        for(unsigned i=0;i<values.size();++i) {
            const auto& v=p.variables[i];
            if(v.type!=~0u && v.type>1) {
                recordLog("FFX-2 battle variable index=%u type=%u",i,v.type);
                return;
            }
            if(v.type==1) values[i]=std::to_string(v.number);
            else if(v.type==0 && v.length<=v.text.size()) values[i]=ffx2text::decode(v.text.data(),v.length,charset);
        }
        auto text=ffx2text::menuLine(ffx2text::decode(p.text.data(),p.length,charset,{},&values));
        if(!text.empty()) emitBattleMessage(std::move(text),ticket);
        return;
    }
    auto name=ffx2text::menuLine(ffx2text::decode(p.text.data(),p.length,charset));
    if(name.empty()) {unavailable(p);return;}
    if(p.kind==Observation::Ready) speechq::emitOwned(name+L" ready",ticket,"battle-ready",false,false);
    else if(p.kind==Observation::LevelUp) emitBattleMessage(name+L": Level up.",ticket);
    else if(p.kind==Observation::Status) status(p,name,ticket);
    else if(p.kind==Observation::Action || p.kind==Observation::Spherechange) {
        const auto label=[&](const Variable& v) {
            return v.length && v.length<=v.text.size()?
                ffx2text::menuLine(ffx2text::decode(v.text.data(),v.length,charset)):std::wstring{};
        };
        const auto command=label(p.variables[0]),target=label(p.variables[1]);
        if(command.empty() || (p.kind==Observation::Action && target.empty())) {unavailable(p);return;}
        const auto line=p.kind==Observation::Action?command+L" on "+target:L"Spherechange to "+command;
        speechq::emitOwned(name+L": "+line,ticket,"battle-action",false,false);
    }
    else if(p.kind==Observation::Death) speechq::emitOwned(name+battleKoSuffix,ticket,"battle-ko",false,false);
    else if(p.kind==Observation::Popup) {
        if(p.popup.label==1) speechq::emitOwned(name+L": Miss",ticket,"battle-damage",false,false);
        for(unsigned mp=0;mp<=1;++mp) if(p.popup.flags&(1u<<mp)) {
            const auto value=mp?p.popup.mp:p.popup.hp;
            const auto gain=p.afterHp-p.beforeHp;
            const bool actual=!mp && value<0 && p.beforeHp!=~0u && p.afterHp>=p.beforeHp &&
                gain<=-static_cast<int64_t>(value);
#ifdef FFX_DEV_UTILITIES
            static unsigned remaining=8;
            if(remaining && !mp && value<0) {
                --remaining;
                recordLog("FFX-2 healing target=%u command=%x popup=%d before=%u after=%u paired=%d",
                    p.target,p.id,value,p.beforeHp,p.afterHp,int(actual));
            }
#endif
            speechq::emitOwned(battleDamageText(name,actual?static_cast<int>(gain):value,mp!=0,value<0),
                ticket,"battle-damage",false,false);
        }
    }
}
}
void installBattleEventSpeech() {
    speechq::registerDomain(speechq::Ffx2BattleEventsDomain,prepare,nullptr);
}
}
#endif
