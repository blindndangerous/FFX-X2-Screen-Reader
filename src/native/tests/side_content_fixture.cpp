#include "fixture_runtime.hpp"
#include "../navigation_targets.hpp"
#include "../owned_message_decoder.hpp"
#include <cstdio>
#include <cstdlib>
#include <string_view>

namespace {
void check(bool condition, const char* message) {
    if (!condition) {
        std::fprintf(stderr, "FAIL: %s\n", message);
        std::exit(1);
    }
}

void confirmTarget(const char* name, unsigned length, unsigned checksum,
                   unsigned worker, const wchar_t* expected) {
    ffx::AtelScript script;
    script.name = name;
    script.codeLength = length;
    script.checksum = checksum;
    const auto* target = ffx::navigationTarget(ffx::navigationCatalog(script), worker);
    check(target && target->entries.contains(2), "target responds to native Confirm");
    if (std::wstring_view(target->label) != expected) {
        std::fwprintf(stderr, L"Expected %ls, got %ls\n", expected, target->label);
        std::exit(1);
    }
    ++script.checksum;
    check(!ffx::navigationCatalog(script), "unknown script revision has no target override");
}
}

int main() {
    confirmTarget("mcfr0000", 46363, 0x02f4903a, 11, L"Boy");
    confirmTarget("mcfr0000", 46363, 0x02f4903a, 12, L"Father");
    confirmTarget("mcfr0000", 46363, 0x02f4903a, 13, L"Mother");
    confirmTarget("mcfr0900", 9302, 0x38ddc0e8, 7, L"Father");
    confirmTarget("mcfr0100", 78486, 0x908ca3c3, 9, L"Boy");
    confirmTarget("mcfr0100", 78486, 0x908ca3c3, 38, L"Shrine");
    confirmTarget("kino0000", 73393, 0x91d50d89, 46, L"Statue");
    confirmTarget("kino0000", 73393, 0x91d50d89, 47, L"Choice event");
    confirmTarget("nagi0400", 23254, 0x2647b9a2, 7, L"Rusty Sword");
    std::puts("PASS: Celestial shrine, statue and sword interaction targets.");
    // The native converter returns one terminated glyph per call, including
    // the ordinary space between words in partially translated Al Bhed text.
    const uint8_t converted[] = {4,4,0x67,0,0,0, 4,4,0x3a,0,0,0, 4,4,0x60,0,0,0};
    check(ffx::decodeOwnedMessage(converted, sizeof(converted), {}).prompt == L"X Q",
          "Primer conversion preserves word spacing between the displayed glyphs");
    std::puts("PASS: Al Bhed converted text preserves displayed words.");
    confirmTarget("bika0300", 59797, 0x3e3a902d, 62, L"Stone altar");
    std::puts("PASS: the West Desert altar uses its enabled Confirm interaction.");
    confirmTarget("lmyt0100", 24123, 0xb845f24b, 19, L"Temple doors");
    confirmTarget("omeg0000", 40338, 0x133f4720, 36, L"Glyph");
    confirmTarget("omeg0000", 40338, 0x133f4720, 38, L"Glyph");
    std::puts("PASS: Remiem seal and both Omega glyph interactions.");
    confirmTarget("kami0300", 56818, 0x36d996be, 67, L"Inscription");
    std::puts("PASS: the airship clue is discoverable without revealing its password.");
}
