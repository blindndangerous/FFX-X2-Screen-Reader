#pragma once
#include "ffx2_lists.hpp"
#include "events.hpp"
#include "speech_domains.hpp"
#include <atomic>

namespace ffx {
// Native panel changes invalidate pending help even after worker preparation.
inline std::atomic<unsigned> gridHelpVisit{1};
void gridQuestionUpdate(Event&,bool after);
unsigned gridRowTicket(); // Zero while a Yes/No panel covers the grid.
bool currentGridRow(unsigned ticket,speechq::Header&);
void prepareGridQuestion(const ffx2menu::ListSnapshot&,const ffx2text::Charset&,const speechq::Header&);
}
