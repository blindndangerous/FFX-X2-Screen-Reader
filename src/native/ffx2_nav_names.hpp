#pragma once
#include "ffx2_nav_scene.hpp"
#include "ffx2_text.hpp"

namespace ffx::x2nav {
// Native owner. The span starts at this worker's active Talk entry.
void captureTalkName(Target&,uintptr_t code,unsigned length);
// Preparation worker. Only captured bytes are accessible here.
void nameTalkEntity(const Target&,const ffx2text::Charset&,Entity&);
}
