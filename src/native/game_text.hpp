#pragma once
#include <string>
#include <string_view>

namespace ffx {
enum class InvalidUtf8 { Skip, Reject, SystemCodePage };
std::wstring wideFromUtf8(std::string_view bytes,InvalidUtf8 invalid=InvalidUtf8::Skip);
}
