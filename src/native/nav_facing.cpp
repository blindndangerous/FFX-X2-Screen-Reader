#include "navigation.hpp"
#include <cmath>
namespace ffx {
namespace {
template<class Target> const char* faceTargetFailure(const Target& target) {
    // ChSetRotY (82B230) updates both facing and movement direction. The
    // angle matches ChGetDir2Point (88B3A0): atan2(delta Z, delta X).
    const auto actor=playerActor();
    const auto player=playerPosition();
    if(!actor || !read<uint16_t>(actor+2)) return "actor invalid";
    if(actor!=read<uintptr_t>(address(0xf00740))) return "actor not controlled";
    if(target.inactive) return "target inactive";
    if(!target.zone.valid) return "zone invalid";
    if(target.zone.crossing) return "zone crossing";
    if(!inInteractionZone(target.zone,player)) return "outside zone";
    const auto center=target.pushControl?target.position:target.zone.center;
    const double x=center.x-player.x,z=center.z-player.z;
    if(!std::isfinite(x) || !std::isfinite(z) || std::hypot(x,z)<.001) return "facing degenerate";
    using Face=void(__cdecl*)(uintptr_t,float);
    reinterpret_cast<Face>(address(0x42b230))(actor,static_cast<float>(std::atan2(z,x)));
    recordLog("navigation facing applied: worker %d actor %d id %u, player %.3f %.3f %.3f, center %.3f %.3f %.3f, radians %.6f",
        target.worker,target.actor,target.id,player.x,player.y,player.z,center.x,center.y,center.z,std::atan2(z,x));
    return nullptr;
}
}
bool faceNavigationTarget(const Entity& target) {return !faceTargetFailure(target);}
bool faceNavigationTarget(const NativeRouteTarget& target) {return !faceTargetFailure(target);}
const char* faceNavigationTargetReason(const NativeRouteTarget& target) {return faceTargetFailure(target);}
}
