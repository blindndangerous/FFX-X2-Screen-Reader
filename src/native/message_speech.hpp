#pragma once
#include "speech_domains.hpp"

namespace ffx {
// Menu selectors read the game's prompt and row verbatim. Only a focus move
// interrupts. The opening row must follow its prompt in the speech queue.
inline void emitMessageLine(const std::wstring& line,const speechq::Header& header,
                            const char* producer,bool interrupt=false) {
    speechq::emitOwned(line,header,producer,false,interrupt);
}
inline void emitChoiceFocus(const std::wstring& row,const speechq::Header& header,
                            const char* producer,bool opening,bool moved) {
    emitMessageLine(row,header,producer,!opening && moved);
}
inline void emitControlHelp(const std::wstring& line,const speechq::Header& header) {
    emitMessageLine(line,header,"field-controls");
}
}
