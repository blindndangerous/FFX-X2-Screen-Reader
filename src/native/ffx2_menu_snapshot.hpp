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
// 0x20c250 maps the six special-form ids to their owners.
inline unsigned playerClass(unsigned id) {
    return id>=3 && id<=8?(id-3)/2:id;
}
struct StatusVitals {
    std::int32_t hp=0,mp=0,maxHp=0,maxMp=0,experience=0;
    std::uint8_t growth=0,base=0;
    std::uint16_t dressBytes=0;
    std::array<std::uint8_t,64> dress{};
};
struct MenuSnapshot {
    bool automatic=false,closed=false;
    unsigned id=0,charsetBytes=0,helpBytes=0,characterBytes=0;
    std::array<std::uint8_t,40> character;
    std::array<std::uint8_t,EnglishCharsetBytes> charset;
    std::array<std::uint8_t,256> help;
#if FFX2_EXPERIMENTAL_LISTS
    StatusVitals vitals;
    unsigned characterTicket=0;
#endif
};
}
