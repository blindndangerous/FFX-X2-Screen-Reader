#include "../interaction_region.hpp"
void r46ResetTileCases() {
    // Retained mcyt0500 W47 entry 0 positions the upper tile at (11,0,-105)
    // and sets all three half extents to 3. The reference/channel are copied
    // player-entry prerequisites; this is not a captured round-42 mesh.
    std::array<uint8_t,0x4c> bytes{};
    const auto put=[&](unsigned at,float value) {std::memcpy(bytes.data()+at,&value,sizeof(value));};
    put(0,11);put(8,-105);put(0x1c,3);put(0x30,3);put(0x38,3);
    const int16_t reference=-1;std::memcpy(bytes.data()+0x28,&reference,sizeof(reference));
    const auto zone=playerEntryRegion(bytes,0x20);
    Mesh mesh;mesh.triangles={triangle({-20,0,-130},{50,0,-130},{-20,0,-60})};
    const Point player{0,0,-110};const char* failure=nullptr;
    const auto route=interactionRoute(mesh,player,zone,false,&failure);
    check(!route.empty() && inInteractionZone(zone,route.back()) && !failure,
        "upper reset tile remains a reachable walk-in region, not a pedestal contact shape");
    auto high=zone;high.center.y=high.end.y=40;
    check(interactionRoute(mesh,player,high,false,&failure).empty(),"reset tile on another floor must fail safely");
    check(failure && !std::strcmp(failure,"no interaction endpoint on connected floor"),
        "reset tile failure names missing connected endpoint");
    mesh.events.ready=false;
    check(interactionRoute(mesh,player,zone,false,&failure).empty() && failure &&
        !std::strcmp(failure,"collision events unavailable"),"unready floor reports its actual refusal");
    std::puts("PASS: reset tile connected-floor success and exact refusal reasons (synthetic mesh)");
}
