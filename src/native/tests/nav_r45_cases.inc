#include "../butterfly_navigation.hpp"
Entity r45Pedestal() {
    Entity target;target.name=L"Pedestal";target.worker=6;target.actor=9;target.pushControl=2;target.pushLocal=6;
    auto& z=target.zone;z.valid=true;z.shape=1;z.worker=6;z.height=-1;z.contactRadius=7;
    z.contactMinY=-10;z.contactMaxY=10;z.approach={-1,0,0};return target;
}
void r45RouteCase() {
    Mesh floor;floor.openPlane=true;const auto target=r45Pedestal();
    for(double lateral:{0.0,.72}) {
        const auto route=navigationRouteOwned(floor,{-9,0,lateral},target,{target});
        check(route.size()>=2,"K15 real route exists inside axial stage");
        for(size_t i=1;i<route.size();++i)
            check(route[i].x>=route[i-1].x,"K15 route from x=-9 never backs out to axial stage");
        check(inInteractionZone(target.zone,route.back()),"K15 route ends inside push-side lane");
    }
    const auto wrong=navigationRouteOwned(floor,{9,0,0},target,{target});
    check(wrong.size()>2,"wrong-side route still goes around pedestal");
    for(size_t i=1;i+1<wrong.size();++i) {
        const auto a=wrong[i-1],b=wrong[i];
        const double dx=b.x-a.x,dz=b.z-a.z;
        if(dx*dx+dz*dz<1e-8) continue;
        const double t=std::clamp(-(a.x*dx+a.z*dz)/(dx*dx+dz*dz),0.0,1.0);
        check(std::hypot(a.x+t*dx,a.z+t*dz)>=7.05,"wrong-side transit segments clear the pedestal body");
    }
}
void r45RadiusCase() {
    const auto saved=fixtureFloor;fixtureFloor={};fixtureFloor.openPlane=true;autoWalk=true;
    auto target=r45Pedestal();player={-12,0,0};
    fixtureRouteNavAudio(navigationRouteOwned(fixtureFloor,player,target,{target}),target);
    player={-10.4,0,0};pump();NavLeg prior;check(navLeg(prior),"radius case owns route");
    for(unsigned i=0;i<8;++i) {
        auto fresh=target;
        if(!(i%2)) {
            check(buildPedestalContactZone(fresh,7,-1,-10,10,{-1,0,0}),
                "production contact builder accepts r45 fixture");
        }
        fresh.zone.contactMinY=-10-i*.2;
        fixtureUpdateNavTarget(fresh);NavLeg next;
        check(navLeg(next) && next.arrivalTicket==prior.arrivalTicket && distanceXZ(next.goal,prior.goal)<.01,
            "same-leg latch radius flip retains walk leg and ticket");
        check(next.target.zone.contactRadius==fresh.zone.contactRadius,"retained leg publishes fresh contact shape");
    }
    auto contact=target;check(buildPedestalContactZone(contact,7,-1,-10,10,{-1,0,0}),
        "production contact builder accepts off-side fixture");
    fixtureUpdateNavTarget(contact);
    player={-10.4,0,1.51};fixtureUpdateNavTarget(target);NavLeg offSide;
    check(navLeg(offSide) && offSide.arrivalTicket!=prior.arrivalTicket,
        "off-side pose rebuilds when contact shape replaces staging");
    target.position.x=8.41;target.zone.center=target.position;fixtureUpdateNavTarget(target);NavLeg moved;
    check(navLeg(moved) && moved.arrivalTicket!=prior.arrivalTicket,"completed push center move rebuilds");
    target.zone.approach={0,0,-1};fixtureUpdateNavTarget(target);NavLeg turned;
    check(navLeg(turned) && turned.arrivalTicket!=moved.arrivalTicket,"next push side rebuilds");
    clearNavRoute();fixtureFloor=saved;autoWalk=false;navDrivingArrivalTicket=0;
}
void r45ArrivalCase() {
    const auto saved=fixtureFloor;fixtureFloor={};fixtureFloor.openPlane=true;autoWalk=true;
    Entity target;target.name=L"Rebuilt talk";target.worker=55;
    target.zone.valid=target.zone.talk=true;target.zone.shape=1;target.zone.range=5;target.zone.height=5;
    player={10,0,0};fixtureRouteNavAudio({player,{3,0,0}},target);NavLeg old;check(navLeg(old),"old ticket exists");
    fixtureWalkEngaged=true;target.position.x=1;target.zone.center.x=1;fixtureUpdateNavTarget(target);
    NavLeg next;check(navLeg(next) && next.arrivalTicket!=old.arrivalTicket,"replacement has fresh ticket");
    said.clear();const auto before=arrivals;player=next.final;pump();pump();
    check(said.empty() && arrivals==before,"engaged walk cannot announce unclaimed replacement arrival");
    navDrivingArrivalTicket=next.arrivalTicket;reportNavArrival(next,true);fixtureWalkEngaged=false;pump();pump();
    check(said.size()==1 && arrivals==before+1,"replacement speaks once after native verdict");
    clearNavRoute();fixtureFloor=saved;autoWalk=false;navDrivingArrivalTicket=0;
}
void r45MaskCase() {
    const auto saved=fixtureFloor;fixtureFloor={};fixtureFloor.openPlane=true;autoWalk=true;
    auto target=r45Pedestal();player={-15,0,0};rebuildLines.clear();logCaptureHandler.store(captureRebuildLine);
    fixtureRouteNavAudio(navigationRouteOwned(fixtureFloor,player,target,{target}),target);
    target.position.x=.2;target.zone.contactMinY-=1;fixtureUpdateNavTarget(target);
    check(!rebuildLines.empty() && rebuildLines.front().find("fields 0x801,")!=std::string::npos,
        "contact height bounds use 0x800 independently of zone height");
    clearNavRoute();logCaptureHandler.store(nullptr);fixtureFloor=saved;autoWalk=false;
}
std::vector<std::string> r45RiseLines;
void r45CaptureRise(const LogCapture& packet) noexcept {
    char line[1024]{};packet.formatter(packet,line,sizeof(line));
    if(std::strstr(line,"navigation rising leg:")) r45RiseLines.emplace_back(line);
}
void r45RiseCase() {
    const auto saved=fixtureFloor;fixtureFloor={};fixtureFloor.openPlane=true;autoWalk=true;
    Entity target;target.name=L"Ramp destination";target.worker=56;target.position={0,69,3};
    player={-79.25,38.75,55.93};r45RiseLines.clear();logCaptureHandler.store(r45CaptureRise);
    fixtureRouteNavAudio({{-77.46,38.90,54.17},{-71.34,60.69,22.92},target.position},target);
    pump();pump();
    check(r45RiseLines.size()==1 && r45RiseLines.front().find("-77.46 38.90 54.17")!=std::string::npos &&
        r45RiseLines.front().find("-79.25 38.75 55.93")!=std::string::npos,
        "rising leg logs planned and actual entry once on worker");
    clearNavRoute();logCaptureHandler.store(nullptr);fixtureFloor=saved;autoWalk=false;
}
void r45Cases() {
    char selection[32]{};const char* selected=GetEnvironmentVariableA("R45_CASE",selection,sizeof(selection))?selection:nullptr;
    if(!selected || !std::strcmp(selected,"route")) r45RouteCase();
    if(!selected || !std::strcmp(selected,"radius")) r45RadiusCase();
    if(!selected || !std::strcmp(selected,"arrival")) r45ArrivalCase();
    if(!selected || !std::strcmp(selected,"mask")) r45MaskCase();
    if(!selected || !std::strcmp(selected,"rise")) r45RiseCase();
}
