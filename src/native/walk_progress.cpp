#include "walk_progress.hpp"

namespace ffx {
void WalkMotion::observe(Point player,double delta,uint64_t now) {
    if(delta>.1) {last=player;since=now;}
}
bool WalkMotion::stalled(uint64_t now,uint64_t unstickUntil) const {
    return now-since>1800 && now>=unstickUntil;
}
void WalkProgress::credit(Point player,uint64_t now) {
    creditedPlayer=player;
    gained=now;
}
bool WalkProgress::advanced(Point player) const {return distanceXZ(creditedPlayer,player)>.1;}
void WalkProgress::start(Point destination,Point player,uint64_t now) {
    goal=destination;
    best=-1;
    credit(player,now);
}
void WalkProgress::rebase(Point player,Point destination,bool moved,double reachedRadius,uint64_t now) {
    const double previousDistance=distanceXZ(player,goal);
    if(moved && (previousDistance<=reachedRadius || previousDistance<best)) credit(player,now);
    goal=destination;
    best=distanceXZ(player,goal);
}
void WalkProgress::adopt(Point player,Point destination,uint64_t now) {
    // A refreshed waypoint alone cannot renew a stationary player's deadline.
    rebase(player,destination,advanced(player),-1,now);
}
void WalkProgress::nextWaypoint(Point player,Point destination,uint64_t now) {
    if(advanced(player)) credit(player,now);
    goal=destination;
    best=-1;
}
bool WalkProgress::blocked(Point player,double distance,double gain,uint64_t timeout,bool canCredit,uint64_t now) {
    if(best<0 || distance<best-gain) {
        best=distance;
        if(canCredit) credit(player,now);
    }
    return now-gained>=timeout;
}
bool WalkProgress::routeBlocked(Point player,Point destination,bool moved,uint64_t now) {
    if(distanceXZ(goal,destination)>.1) rebase(player,destination,moved,1.5,now);
    return blocked(player,distanceXZ(player,destination),1,15000,true,now);
}
bool WalkProgress::fieldBlocked(Point player,double distance,uint64_t now) {
    return blocked(player,distance,.5,1500,advanced(player),now);
}
}
