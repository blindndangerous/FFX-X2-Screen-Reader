#pragma once
#include "ffx2_menu_snapshot.hpp"
#include <cstdint>
// The normal build and --ffx2 share the basic reader. An explicit
// FFX2_SUPPORT=0 leaves FFX-2.exe without game hooks.
#ifndef FFX2_SUPPORT
#define FFX2_SUPPORT 1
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
}
