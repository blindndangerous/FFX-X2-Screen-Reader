#pragma once
#include "ffx2_nav_mesh.hpp"
#include "ffx2_nav_scene.hpp"
namespace ffx::x2nav {
unsigned requestWalk();
bool cancelWalk();
void rejectWalk(unsigned request);
bool offerWalk(unsigned request,unsigned epoch,ULONGLONG captured,const Pose&,const Target&,const Floor&,const std::vector<Point>&);
void sampleWalkAxis(Event&);
void observeFieldTick(const Pose*,unsigned epoch);
bool recentField(unsigned epoch);
unsigned fieldRevision();
unsigned fieldRoomVisit();
}
