#pragma once
#include "ffx2_lists.hpp"
#include "events.hpp"
#include "speech_domains.hpp"
#include <atomic>

namespace ffx {
// Native panel changes invalidate pending help even after worker preparation.
inline std::atomic<unsigned> gridHelpVisit{1};
// Small failure snapshot for the same preparation worker as grid speech.
struct GridCaptureFailure {unsigned question,id;int cursor;};
void gridQuestionUpdate(Event&,bool after);
void retireGridRow(uintptr_t panel);
unsigned gridRowTicket(uintptr_t panel,bool changed=true); // Zero while a Yes/No panel covers the grid.
bool currentGridRow(unsigned ticket,speechq::Header&);
void prepareGridQuestion(const ffx2menu::ListSnapshot&,const ffx2text::Charset&,const speechq::Header&);
}
