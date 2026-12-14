#pragma once
#ifndef FFX2_EXPERIMENTAL_NAVIGATION
#define FFX2_EXPERIMENTAL_NAVIGATION 0
#endif
namespace ffx {
bool installFfx2Navigation();
// Published during bootstrap before hooks enable. A partial group stays inert.
inline bool ffx2NavigationReady=false;
void pumpFfx2Navigation();
}
