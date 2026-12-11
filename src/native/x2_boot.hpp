#pragma once
#include "ffx2_menu_snapshot.hpp"
#include <cstdint>
// FFX-2 support is off by default. Without FFX2_SUPPORT=1 the DLL treats
// FFX-2.exe like any other unverified executable and installs no game hook.
// build_dinput8.bat --ffx2 sets it.
#ifndef FFX2_SUPPORT
#define FFX2_SUPPORT 0
#endif
namespace ffx {
// FFX-2 boot: the hash matched Steam FFX-2.exe. Logs and queues one startup
// line on the bootstrap worker. Installs no hook and reads no game memory.
void announceFfx2Boot();
// MinHook plus the keyboard input hooks, F8/F11, the map load boundaries and
// the top-level menu reader.
// Throws if an address is unverified.
bool startFfx2Input(bool& initializedHooks);
// reader.cpp: hooks the verified FFX-2 map request and map load as resource
// scopes that invalidate pending speech.
void installFfx2LoadBoundaries();
// ffx2_menu_reader.cpp: hooks the top-level menu update and speaks the
// focused item on cursor moves. False when the hook was not installed.
bool installFfx2TopMenu();
// Title sprites: false unless FFX2_EXPERIMENTAL_TITLE=1.
bool installFfx2Title();
// Native map-load completion retires the one-shot title Load-return exception.
void resetFfx2TitleLoadReturn();
// ffx2_menu_reader.cpp: native-owner copies shared by the FFX-2 menu readers.
// Bounded terminated encoded text; 0 when unreadable or longer than capacity.
unsigned captureFfx2Encoded(uintptr_t source,std::uint8_t* bytes,unsigned capacity);
// The loaded English charset file (exact known extent); 0 when absent.
unsigned captureFfx2Charset(std::array<std::uint8_t,ffx2menu::EnglishCharsetBytes>& bytes);
}
