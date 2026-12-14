#pragma once
#include "navigation.hpp"

namespace ffx {
inline constexpr uint64_t WalkFieldGapMs=600;
struct WalkMotion {
    Point last;
    uint64_t since=0;
    void observe(Point player,double delta,uint64_t now);
    bool stalled(uint64_t now,uint64_t unstickUntil) const;
};
struct WalkProgress {
    Point goal,creditedPlayer;
    uint64_t gained=0;
    double best=-1;
    void start(Point destination,Point player,uint64_t now);
    void adopt(Point player,Point destination,uint64_t now);
    void nextWaypoint(Point player,Point destination,uint64_t now);
    bool routeBlocked(Point player,Point destination,bool moved,uint64_t now);
    bool fieldBlocked(Point player,double distance,uint64_t now);
private:
    void rebase(Point player,Point destination,bool moved,double reachedRadius,uint64_t now);
    bool advanced(Point player) const;
    void credit(Point player,uint64_t now);
    bool blocked(Point player,double distance,double gain,uint64_t timeout,bool canCredit,uint64_t now);
};
}
