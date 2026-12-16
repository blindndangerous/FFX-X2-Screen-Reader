#include "../navigation.hpp"
#include <array>
#include <cstdio>
#include <cstdlib>
#include <cstring>

namespace ffx {
std::array<uint8_t,16> actorBytes{};
uintptr_t actor=reinterpret_cast<uintptr_t>(actorBytes.data()),controlled=actor;
Point pose{0,0,0};
bool inside=true;
unsigned applied=0;
void __cdecl applyFacing(uintptr_t,float) {++applied;}
uintptr_t address(unsigned rva) {
    if(rva==0xf00740) return reinterpret_cast<uintptr_t>(&controlled);
    if(rva==0x42b230) return reinterpret_cast<uintptr_t>(applyFacing);
    return 0;
}
bool copy(uintptr_t source,void* destination,size_t size) {
    if(!source) return false;
    std::memcpy(destination,reinterpret_cast<const void*>(source),size);
    return true;
}
uintptr_t playerActor() {return actor;}
Point playerPosition() {return pose;}
bool inInteractionZone(const NativeInteractionZone&,Point) {return inside;}
bool inInteractionZone(const InteractionZone&,Point) {return inside;}
}

void check(bool value,const char* message) {
    if(!value) {std::fprintf(stderr,"FAIL: %s\n",message);std::exit(1);}
}
int main() {
    using namespace ffx;
    actorBytes[2]=1;
    NativeRouteTarget target;target.zone.valid=true;target.zone.center={0,0,10};
    actor=0;
    check(std::strcmp(faceNavigationTargetReason(target),"actor invalid")==0,"null actor has its own failure reason");
    actor=reinterpret_cast<uintptr_t>(actorBytes.data());controlled=actor+8;
    check(std::strcmp(faceNavigationTargetReason(target),"actor not controlled")==0,"uncontrolled actor has its own failure reason");
    controlled=actor;inside=false;
    check(std::strcmp(faceNavigationTargetReason(target),"outside zone")==0,"failed interaction predicate is outside zone");
    inside=true;pose=target.zone.center;
    check(std::strcmp(faceNavigationTargetReason(target),"facing degenerate")==0,"zero facing vector has its own reason");
    pose={0,0,0};
    check(faceNavigationTargetReason(target)==nullptr && applied==1,"valid facing still applies exactly once");
    std::puts("PASS: native facing reports the failing guard and preserves successful facing.");
}
