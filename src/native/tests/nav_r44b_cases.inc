void manualTalkArrivalCase() {
    const auto saved=fixtureFloor;fixtureFloor={};fixtureFloor.openPlane=true;autoWalk=true;
    Entity target;target.name=L"Manual talk target";target.worker=47;
    target.zone.valid=target.zone.talk=true;target.zone.shape=1;target.zone.range=5;target.zone.height=5;
    fixtureDriveRoute=false;navDrivingArrivalTicket=0;
    for(bool enabled:{false,true}) {
        autoWalk=enabled;
        player={10,0,0};fixtureRouteNavAudio({player,{3,0,0}},target);said.clear();
        const auto before=arrivals;player={3,0,0};pump();pump();pump();
        check(said.size()==1 && arrivals==before+1,"manual talk arrival speaks and tones once");
        player={10,0,0};pump();pump();NavLeg leg;
        check(navLeg(leg) && leg.arrived && !published.beacon && said.size()==1 && arrivals==before+1,
            "walking out after a manual arrival cannot restart the beacon or repeat the arrival");
        clearNavRoute();
    }
    fixtureFloor=saved;autoWalk=false;fixtureDriveRoute=true;
}
void cancelledTalkArrivalCase() {
    const auto saved=fixtureFloor;fixtureFloor={};fixtureFloor.openPlane=true;autoWalk=true;
    Entity target;target.name=L"Cancelled talk target";target.worker=48;
    target.zone.valid=target.zone.talk=true;target.zone.shape=1;target.zone.range=5;target.zone.height=5;
    player={10,0,0};fixtureRouteNavAudio({player,{3,0,0}},target);said.clear();
    NavLeg leg;check(navLeg(leg) && navDrivingArrivalTicket==leg.arrivalTicket,"walk owns talk route before input cancellation");
    navDrivingArrivalTicket=0; // Native player-input stop retires its ticket while route stays available.
    const auto before=arrivals;player={3,0,0};pump();pump();pump();
    check(said.size()==1 && arrivals==before+1,"hand-finished cancelled route speaks and tones once");
    clearNavRoute();fixtureFloor=saved;autoWalk=false;
}
void movedTalkTargetAfterVerdictCase() {
    const auto saved=fixtureFloor;fixtureFloor={};fixtureFloor.openPlane=true;autoWalk=true;
    Entity target;target.name=L"Moving talk target";target.worker=49;
    target.zone.valid=target.zone.talk=true;target.zone.shape=1;target.zone.range=5;target.zone.height=5;
    player={10,0,0};fixtureRouteNavAudio({player,{3,0,0}},target);said.clear();
    player={3,0,0};pump();pump();NavLeg old;
    check(navLeg(old) && old.arrived,"old moving-target route reaches its native handoff");
    reportNavArrival(old,true);
    player={10,0,0};target.position.x=1;target.zone.center.x=1;fixtureUpdateNavTarget(target);
    NavLeg fresh;check(navLeg(fresh) && fresh.arrivalTicket!=old.arrivalTicket,"moving target receives a new route ticket");
    const auto before=arrivals;player=fresh.final;pump();pump();pump();
    check(said.size()==1 && arrivals==before+1,"replacement talk route speaks and tones once after old verdict");
    navDrivingArrivalTicket=0;clearNavRoute();fixtureFloor=saved;autoWalk=false;
}
namespace {
std::vector<std::string> rebuildLines;
void captureRebuildLine(const LogCapture& packet) noexcept {
    char line[1024]{};packet.formatter(packet,line,sizeof(line));
    if(std::strstr(line,"pedestal route rebuild")) rebuildLines.emplace_back(line);
}
}
void rebuildDiagnosticCase() {
    const auto saved=fixtureFloor;fixtureFloor={};fixtureFloor.openPlane=true;autoWalk=true;
    Entity target;target.name=L"Moving pedestal";target.worker=50;target.pushControl=2;
    target.position={.22,-10,169.33};auto& z=target.zone;
    z.valid=true;z.shape=1;z.center=target.position;z.height=-1;
    z.contactRadius=7;z.contactMinY=-20.4;z.contactMaxY=7.6;z.approach={-1,0,0};
    player={-10.76,-10,169.25};rebuildLines.clear();logCaptureHandler.store(captureRebuildLine);
    fixtureRouteNavAudio({player,{-11.03,-10,169.33},{-7.03,-10,169.33}},target);
    for(unsigned i=1;i<=6;++i) {target.position.x=.22+i*.2;fixtureUpdateNavTarget(target);}
    clearNavRoute();logCaptureHandler.store(nullptr);
    unsigned detailed=0,suppressed=0;
    for(const auto& line:rebuildLines) {
        if(line.find("target changed")!=std::string::npos) {
            ++detailed;check(line.find("fields 0x1,")!=std::string::npos,"rebuild log identifies position-only change");
        }
        if(line.find("suppressed: 2")!=std::string::npos) ++suppressed;
    }
    check(detailed==4 && suppressed==1,"rebuild cap logs four details and one suppressed count on route stop");
    fixtureFloor=saved;autoWalk=false;
}
