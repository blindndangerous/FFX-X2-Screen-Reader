#pragma once
#ifndef FFX2_EXPERIMENTAL_NAVIGATION
#define FFX2_EXPERIMENTAL_NAVIGATION 0
#endif
namespace ffx {
bool installFfx2Navigation();
// Native owner only. True while the player walks the field: the movement hook
// saw field control this generation within the last 250 ms. Always false when
// FFX-2 navigation is not built or not installed.
bool ffx2FieldControlled();
}
