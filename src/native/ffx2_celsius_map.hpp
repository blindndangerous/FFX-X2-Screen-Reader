#pragma once
#include "speech_domains.hpp"

namespace ffx::celsius {
bool installMap();
void prepareMap(const speechq::Header&,const std::wstring&);
}
