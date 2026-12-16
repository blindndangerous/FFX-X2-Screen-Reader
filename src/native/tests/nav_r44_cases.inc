void animatedContactBoundsCase() {
    const auto saved=fixtureFloor;fixtureFloor={};fixtureFloor.openPlane=true;autoWalk=true;
    Entity target;target.name=L"Pedestal";target.worker=6;target.pushControl=2;
    target.position={.22,-10,169.33};auto& z=target.zone;
    z.valid=true;z.shape=1;z.center=target.position;z.height=-1;
    z.contactRadius=7;z.contactMinY=-20.4;z.contactMaxY=7.6;z.approach={-1,0,0};
    player={-10.76,-10,169.25};
    fixtureRouteNavAudio({player,{-11.03,-10,169.33},{-7.03,-10,169.33}},target);
    pump();NavLeg leg;
    check(navLeg(leg) && leg.goal.x>-8,"K15 leg 2 advances from outer stage to inward endpoint");
    for(unsigned i=0;i<12;++i) {
        fixtureTarget.zone.contactMinY=i%2?-20.4:-18.4;
        fixtureTarget.zone.contactMaxY=i%2?7.6:7.8;
        pump();check(navLeg(leg),"K15 retains a usable route through animated bounds");
        check(leg.goal.x>-8,"K15 animated height bounds must not reset to the outer staging waypoint");
        check(leg.target.zone.contactMinY==fixtureTarget.zone.contactMinY,"K15 retained route publishes fresh contact eligibility");
        if(leg.arrived) break;
        if(player.x<-8.2) player.x+=.4;
    }
    check(inInteractionZone(fixtureTarget.zone,player),"K15 leg 2 reaches the native push-side staging zone");
    player={-10.76,-10,169.25};fixtureRouteNavAudio({player,{-11.03,-10,169.33},{-7.03,-10,169.33}},target);
    fixtureTarget.zone.contactMinY=-5;pump();check(navLeg(leg) && !inInteractionZone(leg.target.zone,{-8,-10,169.33}),
        "fresh height bounds still reject contact on the wrong level");
    fixtureTarget.zone.approach={0,0,-1};pump();check(navLeg(leg) && leg.final.z<163,
        "a real direction change still rebuilds the contact route");
    clearNavRoute();fixtureFloor=saved;autoWalk=false;
    std::puts("PASS: K15 leg 2 retained inward route, fresh eligibility, contact pose and direction replan");
}
void arrivalBeforeNativeCase() {
    const auto saved=fixtureFloor;fixtureFloor={};fixtureFloor.openPlane=true;autoWalk=true;
    Entity target;target.name=L"Upper recess";target.worker=37;
    auto& z=target.zone;z.valid=z.talk=true;z.shape=1;z.range=5;z.height=5;
    player={10,0,0};fixtureRouteNavAudio({player,{3,0,0}},target);said.clear();
    NavLeg driving;check(navLeg(driving),"driven arrival has a route ticket");navDrivingArrivalTicket=driving.arrivalTicket;
    player={3,0,0};pump();pump();NavLeg leg;
    check(navLeg(leg) && leg.arrived,"arrival candidate is ready for native handoff");
    check(said.empty(),"copied arrival must not announce success before native facing validation");
    const auto before=arrivals;reportNavArrival(leg,false);pump();
    check(said.empty() && arrivals==before,"native arrival rejection produces no success speech or cue");
    const auto stale=leg;navDrivingArrivalTicket=0;player={10,0,0};fixtureRouteNavAudio({player,{3,0,0}},target);
    check(navLeg(driving),"replacement arrival has a route ticket");navDrivingArrivalTicket=driving.arrivalTicket;
    player={3,0,0};pump();pump();reportNavArrival(stale,true);pump();
    check(said.empty() && navLeg(leg) && leg.arrivalTicket!=stale.arrivalTicket,"old-route success cannot confirm a new arrival");
    reportNavArrival(leg,true);pump();pump();
    check(said.size()==1 && arrivals==before+1,"native-confirmed arrival emits success exactly once");
    navDrivingArrivalTicket=0;clearNavRoute();fixtureFloor=saved;autoWalk=false;
    std::puts("PASS: arrival receipt rejects failure and stale routes; one success after native confirmation");
}
