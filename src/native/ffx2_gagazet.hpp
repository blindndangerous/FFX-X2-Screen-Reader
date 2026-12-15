#pragma once
#include "ffx2_field_text.hpp"

#if FFX2_EXPERIMENTAL_FIELD_TEXT
namespace ffx::x2gagazet {
void install();
void observe(bool active);
bool timerPage(unsigned slot,uintptr_t source);
}
#endif
