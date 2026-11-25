#pragma once
#include "navigation.hpp"
#include "profile.hpp"

namespace ffx::x2nav {
inline uintptr_t fieldAddress(Ffx2Only id) { return address(0)+ffx2Rva(id); }
struct Pose {
    uintptr_t actor=0,actors=0;
    unsigned count=0,room=0;
    int floor=-1;
    float yaw=0;
    Point player,forward;
    bool camera=false;
};
struct Target {
    unsigned worker=0,local=0,kind=0,model=0;
    unsigned entry=0;
    uintptr_t record=0,actor=0,chunk=0,header=0;
    Point position,end;
    Point talkCenter;
    float talkRange=0,talkHeight=0,talkAngle=0,lineHeight=0;
    char name[16]{};
    unsigned scriptLength=0,scriptWorkers=0;
    char script[16]{};
};
struct Targets {
    unsigned count=0;
    std::array<Target,500> rows;
};
bool fieldPose(Pose&);
bool fieldTargets(const Pose&,Targets&);
bool currentTarget(const Pose&,const Target&);
std::vector<Entity> fieldEntities(const Pose&,const Targets&);
}
