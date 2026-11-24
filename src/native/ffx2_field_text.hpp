#pragma once
#include "ffx2_text.hpp"
#include <array>

// Static-only experiment. Enable explicitly for a separately authorized live check.
#ifndef FFX2_EXPERIMENTAL_FIELD_TEXT
#define FFX2_EXPERIMENTAL_FIELD_TEXT 0
#endif

namespace ffx::ffx2text {
constexpr unsigned ChoiceLimit=32;
struct FieldPage {
    std::string prompt;
    std::array<std::string,ChoiceLimit> choices;
    bool valid=false,selector=false;
    unsigned numberDigits=0; // 10 50..56: the numeric entry value is shown here
};
// One current page only: 00/01/02 terminate. Unsupported substitutions fail
// closed rather than silently deleting names, values or button instructions.
FieldPage decodeFieldPage(const std::uint8_t*,std::size_t,const Charset&);

// Table-backed name tokens of getter 0x399fd0. Value, button and other
// formatted tokens stay unresolved, so the decoder refuses their page.
enum class MacroSource {None,Character,Item,Bank};
struct FieldMacro {MacroSource source=MacroSource::None;unsigned bankOffset=0,index=0;};
FieldMacro fieldMacro(std::uint8_t code,std::uint8_t parameter);
// Numeric entry 0x392490 shows `digits` places with leading zeros.
constexpr unsigned NumberDigitLimit=8;
std::wstring numberText(std::uint32_t value,unsigned digits);
// The digit under the entry cursor; empty when the cursor is out of range.
std::wstring numberDigit(std::uint32_t value,unsigned digits,unsigned cursor);
}
namespace ffx { bool installFfx2FieldText(); }
