// Decode bounded copied bytes as strict UTF-8, then ACP on invalid UTF-8.
// This is separate from native game glyph decoding.
// See ../../Docs/features/runtime/index.md#native-text-and-localization.
#include "ready_text.hpp"
#include "game_text.hpp"
namespace ffx {
std::wstring decodeReadyAscii(const uint8_t* source,unsigned length) {
    if(!source || !length || length>0x10000) return {};
    const auto* bytes=reinterpret_cast<const char*>(source);
    return wideFromUtf8({bytes,length},InvalidUtf8::SystemCodePage);
}
}
