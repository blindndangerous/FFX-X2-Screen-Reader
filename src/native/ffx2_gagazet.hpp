#pragma once
#include "ffx2_field_text.hpp"

#if FFX2_EXPERIMENTAL_FIELD_TEXT
namespace ffx::x2gagazet {
void install();
bool reviewAvailable();
bool reviewHud();
void observe(bool active);
bool ownsHud(unsigned slot,uintptr_t source);
bool jumpPrompt(unsigned slot,uintptr_t source);
void timingCue(float hz,unsigned epoch,std::uint64_t queuedAt);
}
#endif
