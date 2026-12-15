#pragma once
#include "ffx2_field_text.hpp"

#if FFX2_EXPERIMENTAL_FIELD_TEXT
#include "speech_domains.hpp"
namespace ffx::x2gagazet {
void install();
void observe(bool active);
bool timerPage(unsigned slot,uintptr_t source);
void prepare(const speechq::Header&,const std::wstring&);
}
#endif
