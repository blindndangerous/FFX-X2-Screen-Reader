#pragma once
#include "navigation.hpp"
#include <algorithm>
#include <cmath>
namespace ffx {
inline InteractionZone& resetPedestalContactZone(Entity& target) {
    auto& zone=target.zone;
    zone={};zone.worker=target.worker;zone.shape=1;zone.center=target.position;
    return zone;
}
inline bool buildPedestalContactZone(Entity& target,double radius,double height,
    double minY,double maxY,Point side) {
    auto& zone=resetPedestalContactZone(target);
    zone.range=radius-.15;zone.height=height;
    zone.contactMinY=minY;zone.contactMaxY=maxY;zone.approach=side;
    zone.valid=std::isfinite(radius) && radius>.5;
    return zone.valid;
}
// The contact callback and its inward approach use the same native side limits.
inline double pedestalPushSideEdge(unsigned control) {return control==1?2.3:2;}
inline bool pedestalPushSide(unsigned control,Point pedestal,Point goal,
    const NativeInteractionZone& zone,Point player) {
    if(player.y<zone.contactMinY || player.y>zone.contactMaxY) return false;
    const double edge=pedestalPushSideEdge(control);
    const double x=player.x-pedestal.x,z=player.z-pedestal.z;
    return std::abs(goal.x-pedestal.x)>=std::abs(goal.z-pedestal.z)?
        (goal.x>pedestal.x?-x:x)>edge && std::abs(z)<edge-.5:
        (goal.z>pedestal.z?-z:z)>edge && std::abs(x)<edge-.5;
}
inline Point pedestalContactGoal(const NativeRouteTarget& target,Point player) {
    Point goal;
    const auto side=target.zone.approach;
    const double along=(player.x-target.position.x)*side.x+(player.z-target.position.z)*side.z;
    const double radius=std::max(0.0,std::min(target.zone.range-.5,along-.5));
    goal={target.position.x+side.x*radius,target.position.y,target.position.z+side.z*radius};
    // Keep lateral contact inside the side lane. Digital steering can
    // drift farther out before the native touch reads the direction.
    if(side.x) goal.z=player.z;
    else goal.x=player.x;
    // Correct across the side before moving inward again. Following the
    // drifting pose laterally lets camera-quantized input leave the lane.
    const double offset=(player.x-target.position.x)*side.z-
        (player.z-target.position.z)*side.x;
    // K15's recorded lateral tap and coast span 1.65 units. A .9-unit
    // deadband contains half that span, so correction can settle without
    // reversing. It remains inside the narrowest native side lane (1.5).
    if(std::abs(offset)>.9) {
        goal={target.position.x+side.x*along,player.y,
            target.position.z+side.z*along};
    }
    return goal;
}
// Native-owned, fixed-size progress across route replacement and waypoint churn.
// A detour may spend two initial approach distances plus a full keep-out circuit.
// Motionless/unavailable approach gets at most 240 non-moving input observations.
// Moving detours spend the travel allowance instead of the observation bound.
// Only a new best distance (half a unit) renews these bounds; no clock is used.
struct PedestalApproachProgress {
    Point previous;
    double best=-1,travel=0,allowance=0;
    unsigned observations=0;
    bool observe(Point player,Point pedestal,double radius,bool moving) {
        const double distance=std::hypot(distanceXZ(player,pedestal),player.y-pedestal.y);
        if(!std::isfinite(distance)) return false;
        if(best<0) {
            previous=player;best=distance;
            allowance=std::max(32.0,2*distance+6.283185307179586*(radius+4));
        }
        travel+=std::hypot(distanceXZ(player,previous),player.y-previous.y);previous=player;
        if(distance<best-.5) {best=distance;travel=0;observations=0;}
        else if(!moving) ++observations;
        return travel<=allowance && observations<=240;
    }
};
}
