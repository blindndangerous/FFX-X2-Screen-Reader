#include "ffx2_grid_question.hpp"
#include "ffx2_config.hpp"
#include "ffx2_encoded_copy.hpp"
#include "ffx2_field_text.hpp"
#include "ffx2_table_text.hpp"
#include "log_capture.hpp"
#include "message_speech.hpp"
#include "profile.hpp"
#include "x2_boot.hpp"

#if FFX2_EXPERIMENTAL_LISTS
namespace ffx {
namespace {
using ffx2menu::ListSnapshot;
struct Question {
    // Native-owner cursor and epoch. Only the stamps cross to the worker.
    bool visible=false,warned=false;
    int cursor=-1;
    unsigned epoch=0;
    std::atomic<unsigned> visit{0},focus{0};
};
Question questions[2];
std::atomic<unsigned> gridRowsVisit{1};
uintptr_t gridRowOwner=0; // Native owner only. Never dereferenced.
constexpr Ffx2Only QuestionPanels[]={Ffx2Only::GridQuestionPanel,Ffx2Only::GridLayoutQuestionPanel};
bool questionActive(uintptr_t panel,bool layout) {
    return ffx2menu::activePanel(read<uint8_t>(panel+4,1),read<uint8_t>(panel+5),read<uint8_t>(panel+6,5)) &&
        read<uintptr_t>(panel+0x30,0)==address(0)+(layout?0x1f2150:0x1f1eb0) &&
        read<uintptr_t>(panel+0x34,0)==address(0)+(layout?0x1f3830:0x1f3800);
}
void unknownQuestion(Question& state,bool layout,int cursor) {
    if(state.warned) return;
    state.warned=true;
    speechq::captureDomain(speechq::Ffx2ListDomain,GridCaptureFailure{1,layout,cursor},state.epoch);
}

unsigned promptRecord(ListSnapshot& s,bool layout) {
    if(layout) return 0x108e;
    unsigned n=0;
    const auto count=read<int>(ffx2NativeAddress(Ffx2Only::PartySlotCount),0);
    for(unsigned i=0;i<s.users.size();++i) {
        uint32_t flag;
        if(!copy(ffx2NativeAddress(Ffx2Only::GridUserFlags)+4*i,&flag,sizeof flag)) return 0;
        if(!flag) continue;
        // Native getter 0x362ca0 indexes this party, separate from the menu roster.
        if(static_cast<int>(i)>=count) return 0;
        const auto slot=read<uintptr_t>(ffx2NativeAddress(Ffx2Only::PartySlots)+4*i,0);
        if(!slot) return 0;
        s.userBytes[n]=captureFfx2CharacterName(read<uint8_t>(slot,0xff),s.users[n].data(),static_cast<unsigned>(s.users[n].size()));
        if(s.userBytes[n]<2) return 0;
        ++n;
    }
    return n?0x108a+n:0;
}
std::wstring questionPrompt(const ListSnapshot& s,const ffx2text::Charset& charset) {
    std::array<uint8_t,384> expanded;
    auto readByte=[&](unsigned offset,uint8_t& byte) {
        if(offset>=s.helpBytes) return false;
        byte=s.help[offset];return true;
    };
    auto replace=[&](uint8_t code,uint8_t param,uint8_t* out,unsigned capacity) {
        if(code!=0x12) return ffx2copy::KeepToken;
        const auto macro=ffx2text::fieldMacro(code,param);
        if(macro.source!=ffx2text::MacroSource::Value || macro.index>=s.users.size()) return ffx2copy::FailToken;
        const auto length=s.userBytes[macro.index];
        if(!length || length>s.users[macro.index].size()) return ffx2copy::FailToken;
        const auto written=ffx2copy::replaceWithEncoded(out,capacity,s.users[macro.index].data(),length);
        return written==ffx2copy::KeepToken?ffx2copy::FailToken:written;
    };
    const auto length=ffx2copy::copyEncoded(expanded.data(),static_cast<unsigned>(expanded.size()),ffx2copy::End::String,readByte,replace);
    return ffx2text::menuLine(ffx2text::decode(expanded.data(),length,charset));
}
}
void retireGridRow(uintptr_t panel) {
    if(panel && panel==gridRowOwner) {
        gridRowOwner=0;
        ++gridRowsVisit;
    }
}
unsigned gridRowTicket(uintptr_t panel,bool changed) {
    for(unsigned i=0;i<2;++i)
        if(questionActive(ffx2NativeAddress(QuestionPanels[i]),i!=0)) return 0;
    if(!changed && panel==gridRowOwner) return gridRowsVisit.load();
    gridRowOwner=panel;
    return ++gridRowsVisit;
}
bool currentGridRow(unsigned ticket,speechq::Header& header) {
    if(!ticket) return true; // Ordinary list outside the Garment Grid.
    header.ticketSource=&gridRowsVisit;header.ticket=ticket;
    return gridRowsVisit.load()==ticket;
}
void gridQuestionUpdate(Event& e,bool after) {
    const auto panel=e.args[0];
    const bool layout=panel==ffx2NativeAddress(QuestionPanels[1]);
    if(!layout && panel!=ffx2NativeAddress(QuestionPanels[0])) return;
    auto& state=questions[layout];
    const bool visible=ffx2MainStory() && questionActive(panel,layout);
    if(!visible || state.epoch!=e.epoch) {
        if(state.visible) {++state.visit;++state.focus;++gridRowsVisit;}
        state.cursor=-1;state.visible=false;state.warned=false;state.epoch=e.epoch;
    }
    if(!visible) return;
    if(!state.visible) {++gridRowsVisit;++gridHelpVisit;state.visible=true;}
    if(!after) return;
    const auto cursor=read<int16_t>(panel+8,-1);
    if(cursor<0 || cursor>1) {
        if(state.cursor>=0) {++state.focus;state.cursor=-2;}
        unknownQuestion(state,layout,cursor);return;
    }
    if(cursor==state.cursor) return;
    ListSnapshot s{};
    s.pane=static_cast<unsigned>(ffx2menu::ListPane::GridQuestion);
    s.visit=state.visit.load();s.id=layout;s.openingRow=state.cursor==-1;
    if(state.cursor>=0) state.cursor=-2; // Retire the old row even if copying the new one fails.
    s.focusTicket=++state.focus;
    const auto table=ffx2MenuTextTable(1);
    if(s.openingRow) {
        const auto record=promptRecord(s,layout);
        if(!record) {unknownQuestion(state,layout,cursor);return;}
        s.helpBytes=captureFfx2TableText(table,record,ffx2menu::TextNameField,s.help.data(),static_cast<unsigned>(s.help.size()));
        if(s.helpBytes<2) {unknownQuestion(state,layout,cursor);return;}
    }
    s.nameBytes=captureFfx2TableText(table,0x1092+cursor,ffx2menu::TextNameField,s.name.data(),static_cast<unsigned>(s.name.size()));
    s.charsetBytes=captureFfx2Charset(s.charset);
    if(s.nameBytes<2 || !s.charsetBytes) {unknownQuestion(state,layout,cursor);return;}
    if(speechq::captureDomain(speechq::Ffx2ListDomain,s,e.epoch)) {state.cursor=cursor;state.warned=false;}
}
void prepareGridQuestion(const ffx2menu::ListSnapshot& s,const ffx2text::Charset& charset,const speechq::Header& h) {
    if(s.id>=2 || s.visit!=questions[s.id].visit.load()) return;
    static bool awaitingRow[2]{}; // Preparation owner. The first current row follows its prompt.
    auto& state=questions[s.id];
    auto anchor=h;
    anchor.ticketSource=&questions[s.id].visit;anchor.ticket=s.visit;
    if(s.openingRow) {
        const auto prompt=questionPrompt(s,charset);
        if(prompt.empty()) {recordLog("FFX-2 grid question unresolved: layout=%u",s.id);return;}
        emitMessageLine(prompt,anchor,"ffx2-grid-prompt",true);
        awaitingRow[s.id]=true;
    }
    if(s.focusTicket!=state.focus.load()) return;
    anchor.ticketSource=&state.focus;anchor.ticket=s.focusTicket;
    const auto row=ffx2text::menuLine(ffx2text::decode(s.name.data(),s.nameBytes,charset));
    emitChoiceFocus(row,anchor,"ffx2-grid-choice",awaitingRow[s.id],true);
    awaitingRow[s.id]=false;
}
}
#endif
