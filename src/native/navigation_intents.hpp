#pragma once
#include "navigation_scene.hpp"
#include "auto_walk.hpp"
#include "nav_audio.hpp"
namespace ffx::nav {
enum class Intent : unsigned {Face,Start,AssistStart,ArmAndStart,ArmAndFace,UpdatePedestal,AssistFailed,AssistReached};
void startNavigationIntents(); // Bootstrap; preallocated facts only after publication.
unsigned navigationIntentRevision();
void invalidateNavigationIntents(); // Atomic invalidation, any reset/input owner.
// Stop the walk before its pedestal or route can retire it silently.
inline void cancelNavigationCommand() {
    invalidateNavigationIntents();stopAutoWalk();cancelPedestal();clearNavRoute();
}
bool submitNavigationIntent(const Scene&,const Entity&,Intent,unsigned manual,unsigned revision,bool* busy=nullptr);
void dispatchNavigationIntents(); // Native input owner; established deferred-action boundary.
}
