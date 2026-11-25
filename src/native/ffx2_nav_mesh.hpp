#pragma once

#include "owned_mesh_decoder.hpp"
#include <array>
#include <cstdint>

namespace ffx::x2nav {
constexpr unsigned MaxFloorRows=32767;

struct Floor {
    // captureFloor publishes counts only after it fills the corresponding spans.
    std::array<RawNavigationTriangle,MaxFloorRows> triangles;
    std::array<RawNavigationVertex,MaxFloorRows> vertices;
    unsigned triangleCount=0,vertexCount=0;
    float scale=0;
    nav::CollisionSnapshot collision{};
    uintptr_t actor=0,root=0,floorData=0,triangleSource=0,vertexSource=0;
    bool ready=false;
};
static_assert(std::is_trivially_copyable_v<Floor> && std::is_trivially_destructible_v<Floor>);

bool captureFloor(Floor&,uintptr_t controlledActor);
Mesh decodeFloor(const Floor&,int playerTriangle,Point player);
}
