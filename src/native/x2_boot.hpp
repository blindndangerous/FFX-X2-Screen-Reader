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
// focused item on entry, return and movement. False if no hook was installed.
bool installFfx2TopMenu();
// Title sprites are enabled with FFX2_SUPPORT unless explicitly disabled.
bool installFfx2Title();
// Native map-load completion retires the one-shot title Load-return exception.
void resetFfx2TitleLoadReturn();
}
