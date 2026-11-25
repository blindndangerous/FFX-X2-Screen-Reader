#pragma once
#include <cmath>
namespace ffx {
inline int walkOctant(double degrees) {
    return (static_cast<int>(std::round(degrees/45))+8)&7;
}
}
