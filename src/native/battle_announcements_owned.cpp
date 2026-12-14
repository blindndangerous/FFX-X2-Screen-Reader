#if FFX2_EXPERIMENTAL_BATTLE
#include "ffx2_battle_events.hpp"
#include "ffx2_table_text.hpp"
#include "battle_speech.hpp"
#include "log_capture.hpp"

namespace ffx::ffx2battle {
std::atomic<unsigned> episode{1};
namespace {
void prepare(const speechq::Header& header,const std::wstring& owned) {
    Packet p;
    if(!speechq::ownedSnapshot(header,owned,p) || p.episode!=episode.load() || p.length>p.text.size()) return;
    auto ticket=header;ticket.ticketSource=&episode;ticket.ticket=p.episode;
    if(p.kind==Observation::Popup && p.popup.label)
        recordLog("FFX-2 battle popup label=%u",static_cast<unsigned>(p.popup.label));
    if(!p.length) return;
    ffx2text::Charset charset;
    if(!parseFfx2Charset(p.charset,static_cast<unsigned>(p.charset.size()),charset)) return;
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
    if(name.empty()) return;
    if(p.kind==Observation::Death) speechq::emitOwned(name+battleKoSuffix,ticket,"battle-ko",false,false);
    else if(p.kind==Observation::Popup) {
        for(unsigned mp=0;mp<=1;++mp) if(p.popup.flags&(1u<<mp)) {
            const auto value=mp?p.popup.mp:p.popup.hp;
            speechq::emitOwned(battleDamageText(name,value,mp!=0,value<0),ticket,"battle-damage",false,false);
        }
    }
}
}
void installBattleEventSpeech() {
    speechq::registerDomain(speechq::Ffx2BattleEventsDomain,prepare,nullptr);
}
}
#endif
