#pragma once
#include "events.hpp"
#include "message_speech.hpp"

namespace ffx {
// Preparation owns the revealed line. Each reader supplies the identity of
// the native page that still has focus when T is pressed.
template<class Page> struct DialogueReview {
    Page page{};
    std::wstring text;
    void remember(const Page& current,const std::wstring& line) {
        page=current;text=line;
    }
    template<class Match> void repeat(const Page& request,const speechq::Header& header,Match matches) const {
        if(matches(request,page)) emitMessageLine(text,header,"dialogue-repeat",true);
    }
};
inline void installDialogueReview(void(*repeat)(bool),bool(*available)()) {
    hotkeyChordWhen('T',false,repeat,available);
}
}
