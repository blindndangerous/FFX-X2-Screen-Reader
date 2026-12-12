#include "fixture_runtime.hpp"
#include "../walk_arrival.hpp"
#include "../walk_progress.hpp"
#include "../walk_octant.hpp"
#include <cassert>
#include <cmath>

namespace ffx {
double distanceXZ(Point a,Point b) {return std::hypot(a.x-b.x,a.z-b.z);}
}

int main() {
    using namespace ffx;
    ArrivalHoming home;
    home.start({},0);
    home.observe({.1,0,0},299);
    assert(home.boundedEnd({},false,299)==HomingEnd::None);
    assert(home.boundedEnd({},false,300)==HomingEnd::Blocked);
    assert(home.boundedEnd({11.13,0,0},false,1500)==HomingEnd::DistanceLimit);
    assert(home.boundedEnd({11.13,0,0},true,1500)==HomingEnd::Close);
    home.observe({1,0,0},1499);
    assert(home.boundedEnd({1,0,0},false,1500)==HomingEnd::Deadline);
    home.start({1,0,0},2000);
    assert(home.boundedEnd({1,0,0},false,2000)==HomingEnd::None);
    home.settle(2001);
    assert(!home.settled(2300));
    assert(!home.settled(2301,3));
    assert(home.settled(2301,3));

    TalkArrival talk;
    assert(talk.step({},true,true,true,true,0)==TalkStep::Hold);
    assert(talk.step({},true,true,true,false,299)==TalkStep::Home);
    assert(talk.step({},true,true,true,true,300)==TalkStep::Hold);
    assert(talk.step({},true,true,true,true,599)==TalkStep::Hold);
    assert(talk.step({},true,true,true,true,600)==TalkStep::Arrived);
    assert(talk.step({},false,true,false,true,601)==TalkStep::FollowRoute);
    assert(talk.step({},true,true,false,true,2101)==TalkStep::Home);

    WalkMotion motion;
    motion.observe({.1,0,0},.1,1800);
    assert(!motion.stalled(1800,0));
    assert(motion.stalled(1801,0));
    motion.observe({.2,0,0},.2,1801);
    assert(!motion.stalled(3602,3603));

    WalkOctant steering;
    assert(steering.choose(0,0)==0);
    assert(steering.choose(-40,249)==0);
    assert(steering.choose(-40,250)==7);
    assert(steering.choose(-14,501)==7);
    assert(steering.choose(0,501)==0);
    assert(steering.choose(45,502,false)==1);

    WalkProgress route;
    route.start({10,0,0},{},0);
    assert(!route.fieldBlocked({},10,0));
    assert(!route.fieldBlocked({},8,1499));
    assert(route.fieldBlocked({},7,1500));
    route.start({10,0,0},{},0);
    assert(!route.fieldBlocked({},10,0));
    assert(!route.fieldBlocked({1,0,0},9,1499));
    assert(!route.fieldBlocked({1,0,0},9,1500));
    assert(route.fieldBlocked({1,0,0},9,2999));
    route.start({10,0,0},{},0);
    assert(!route.routeBlocked({},route.goal,false,0));
    assert(!route.routeBlocked({},route.goal,false,14999));
    assert(route.routeBlocked({},route.goal,false,15000));
}
