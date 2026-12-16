#pragma once
#include <array>
#include <cstdint>

namespace ffx::ffx2menu {
// Static archive evidence: the pinned English charset file is 310 bytes.
// No game pointer survives capture; a failed copy leaves the label only.
constexpr unsigned EnglishCharsetBytes=310;
constexpr unsigned EnglishCharsetGlyphs=192;
// 0x38a6a0/0x38b2a0 and 0x38b390/0x38b2f0 publish these two owners.
constexpr unsigned PrimaryBar=0x18ce804,SecondaryBar=0x18ce800;
struct MenuSnapshot {
    bool automatic=false;
    unsigned id=0,charsetBytes=0,helpBytes=0,characterBytes=0;
    std::array<std::uint8_t,40> character;
    std::array<std::uint8_t,EnglishCharsetBytes> charset;
    std::array<std::uint8_t,256> help;
};
}
