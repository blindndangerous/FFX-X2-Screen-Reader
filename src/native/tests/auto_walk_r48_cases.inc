// Live rounds 46 and 47, Macalania step 5 (room 239): the logged legs, camera
// and leg advance poses. This drives the production walker. The key ramp of
// one eighth an update, the 1.9 stride and the missing collision are a model.
struct CornerRun {unsigned updates=0,released=0;bool firstReleased=false,crossed=false,reached=false;double clearance=1e9;};
CornerRun r48CornerRun(Point start,Point goal,Point final,Point pose,bool lateAdvance=false) {
    const Point axis{-0.96101629780593079,0,0.27649172745560086};
    const double diagonal=std::sqrt(.5),stride=1.9;
    const Point descent{diagonal*(axis.x+axis.z),0,diagonal*(axis.z-axis.x)}; // Up and Right held
    const unsigned leadIn=12;double travelled=0;
    for(unsigned k=1;k<=leadIn;++k) {const double held=std::min(1.0,k*.125);travelled+=stride*std::min(1.0,held*std::sqrt(2.0));}
    begin(final);forward=axis;
    player={pose.x-travelled*descent.x,pose.y,pose.z-travelled*descent.z};
    leg.start=player;leg.goal={pose.x+40*descent.x,pose.y,pose.z+40*descent.z};
    stopAutoWalk();startAutoWalk(false);
    double up=0,right=0;bool keyDown=false;
    const auto move=[&] {
        const auto keys=keyboard();
        const double wantUp=(keys[0xc8]?1.0:0.0)-(keys[0xd0]?1.0:0.0),wantRight=(keys[0xcd]?1.0:0.0)-(keys[0xcb]?1.0:0.0);
        keyDown=wantUp || wantRight;
        up+=std::clamp(wantUp-up,-.125,.125);right+=std::clamp(wantRight-right,-.125,.125);
        const double size=std::max(1.0,std::hypot(up,right));
        player.x+=stride*(up*forward.x+right*forward.z)/size;player.z+=stride*(up*forward.z-right*forward.x)/size;clockValue+=33;
    };
    for(unsigned i=0;i<leadIn;++i) {updateAutoWalk();move();}
    check(distanceXZ(player,pose)<.01,"Macalania replay reaches the logged leg advance pose at a full run");
    // The published leg can turn one update after the pose was observed.
    if(lateAdvance) {updateAutoWalk();move();}
    leg.start=start;leg.goal=goal;leg.final=final;
    // Ramp foot edge from mesh 424a673a, triangles 173, 131, 136, 675 and 304.
    const Point foot[]={{-81.4,0,52.9},{-75.4,0,52.2},{-71.7,0,51.3}};
    const double x=goal.x-start.x,z=goal.z-start.z,length=std::hypot(x,z);
    CornerRun run;
    while(run.updates<600 && !run.reached) {
        updateAutoWalk();check(autoWalkActive(),"Macalania replay keeps the walk engaged");move();
        if(!run.updates) run.firstReleased=!keyDown;
        ++run.updates;if(!keyDown) ++run.released;
        for(int i=0;i<2;++i) if(player.x>=foot[i].x && player.x<=foot[i+1].x) {
            const double edge=foot[i].z+(foot[i+1].z-foot[i].z)*(player.x-foot[i].x)/(foot[i+1].x-foot[i].x);
            run.clearance=std::min(run.clearance,player.z-edge);
            if(player.z<edge) run.crossed=true;
        }
        run.reached=((player.x-start.x)*x+(player.z-start.z)*z)/length>=20;
    }
    stopAutoWalk();
    return run;
}
void r48WalkCases() {
    const Point final{-22.994,40.883,-54.586};
    struct Replay {const char* name;Point start,goal,pose;bool late;} replays[]={
        {"ticket 7 leg 4",{-77.455,38.897,54.175},{.827,39.994,23.554},{-78.650,38.995,56.777},false},
        {"ticket 7 leg 4, advance one update late",{-77.455,38.897,54.175},{.827,39.994,23.554},{-78.650,38.995,56.777},true},
        {"ticket 8 leg 2",{-75.624,39.125,53.744},{-5.203,39.994,23.689},{-75.829,39.206,54.545},false},
        {"ticket 8 leg 2, advance one update late",{-75.624,39.125,53.744},{-5.203,39.994,23.689},{-75.829,39.206,54.545},true}};
    for(const auto& replay:replays) {
        const auto run=r48CornerRun(replay.start,replay.goal,final,replay.pose,replay.late);
        std::printf("r48 Macalania %s: updates %u, released %u, ramp foot clearance %.2f, crossed %d, reached %d\n",
            replay.name,run.updates,run.released,run.clearance,run.crossed,run.reached);
        check(run.firstReleased,"a run past a hairpin waypoint releases before it turns back");
        check(!run.crossed,"the return to a hairpin leg never crosses the ramp foot");
        check(run.reached,"the walk goes on along the hairpin leg");
    }
    // A turn under 90 degrees leaves the actor ahead of the new leg start.
    const Point axis{-0.96101629780593079,0,0.27649172745560086};
    const double diagonal=std::sqrt(.5),turn=60*3.14159265358979323846/180;
    const Point descent{diagonal*(axis.x+axis.z),0,diagonal*(axis.z-axis.x)};
    const Point start{-77.455,38.897,54.175},pose{start.x+2.86*descent.x,start.y,start.z+2.86*descent.z};
    const Point gentle{start.x+80*(descent.x*std::cos(turn)-descent.z*std::sin(turn)),start.y,start.z+80*(descent.x*std::sin(turn)+descent.z*std::cos(turn))};
    const auto run=r48CornerRun(start,gentle,gentle,pose);
    std::printf("r48 gentle turn: updates %u, released %u, reached %d\n",run.updates,run.released,run.reached);
    check(!run.released && run.reached,"a turn under 90 degrees keeps running");
    // A leg advances within one unit of its waypoint (nav_cues.cpp), so a run
    // meets a turn while still short of it and behind the start of the new leg.
    for(const double degrees:{30.0,60.0,100.0}) {
        const double angle=degrees*3.14159265358979323846/180;
        const Point before{start.x-.9*descent.x,start.y,start.z-.9*descent.z};
        const Point turned{start.x+80*(descent.x*std::cos(angle)-descent.z*std::sin(angle)),start.y,
            start.z+80*(descent.x*std::sin(angle)+descent.z*std::cos(angle))};
        const auto early=r48CornerRun(start,turned,turned,before);
        std::printf("r48 %.0f degree turn met 0.9 short: updates %u, released %u, first released %d, reached %d\n",
            degrees,early.updates,early.released,early.firstReleased,early.reached);
        check(!early.firstReleased && early.reached,"a run still short of its waypoint does not step back at the turn");
        // Past 90 degrees the modelled key ramp then carries the run beyond
        // the waypoint, which is the overrun the hairpin replays cover.
        if(degrees<90) check(!early.released,"a run short of a gentle turn keeps running");
    }
}
// Live round 47, Kilika step 10: one start in 44 answered "the route changed"
// and the identical retry walked. The second leg read met a publication or
// observation in flight; the start now waits for it for a bounded time.
void r48StartCases() {
    const std::wstring refused=L"Auto walk unavailable: the route changed. Request the path again.";
    const auto request=[](const auto& pending) {begin();stopAutoWalk();speech.clear();pending();startAutoWalk();};
    const auto walking=[] {return autoWalkActive() && speech.size()==1 && speech.back().find(L"Auto walking to ")==0;};
    request([] {leg.pendingObservation=true;});
    check(!autoWalkActive() && speech.empty(),"a start that meets a route publication in flight waits without speech");
    leg.pendingObservation=false;updateAutoWalk();
    check(walking() && keyboard()[0xc8]==0x80,"the held start walks on the next complete read");
    updateAutoWalk();check(walking(),"the resumed walk announces once");
    request([] {navRouteObservationPending=true;});
    updateAutoWalk();updateAutoWalk();check(!autoWalkActive() && speech.empty(),"a pending observation holds the start");
    navRouteObservationPending=false;updateAutoWalk();check(walking(),"the start resumes when the observation completes");
    request([] {leg.collisionSerial=navCollisionSerial()+1;});
    updateAutoWalk();check(!autoWalkActive() && speech.empty(),"a pending collision copy holds the start");
    leg.collisionSerial=navCollisionSerial();updateAutoWalk();check(walking(),"the start resumes on the matching collision copy");
    request([] {leg.pendingObservation=true;});
    for(unsigned i=0;i<7;++i) updateAutoWalk();
    check(!autoWalkActive() && speech.empty(),"the hold lasts seven further native input updates");
    updateAutoWalk();check(!autoWalkActive() && speech.size()==1 && speech.back()==refused,"the eighth update refuses once");
    leg.pendingObservation=false;frames(30);check(!autoWalkActive() && speech.size()==1,"an expired hold never starts later");
    // The pedestal touch resume reports its own outcome at once.
    begin();stopAutoWalk();speech.clear();leg.pendingObservation=true;startAutoWalk(false,false);
    leg.pendingObservation=false;frames(30);
    check(!autoWalkActive() && speech.empty(),"a start that opts out of the hold is refused in its call and never starts later");
    startAutoWalk(false,false);check(autoWalkActive() && speech.empty(),"a start that opts out of the hold walks on a complete read");
    // An overlapped read returns the previous leg: its facts wait for a complete read.
    request([] {leg.pendingObservation=true;leg.arrived=true;leg.target.inactive=true;});
    check(speech.empty(),"a pending read is not judged by its other flags");
    leg.pendingObservation=leg.arrived=leg.target.inactive=false;updateAutoWalk();check(walking(),"the complete read decides the start");
    request([] {leg.pendingObservation=true;});
    leg.pendingObservation=false;leg.target.inactive=true;updateAutoWalk();
    check(!autoWalkActive() && speech.size()==1 && speech.back()==refused,"a complete read of an inactive destination refuses once");
    request([] {leg.target.inactive=true;});check(speech.size()==1 && speech.back()==refused,"an inactive destination refuses in the same update");
    request([] {leg.arrived=true;});check(speech.size()==1 && speech.back()==refused,"an arrived leg refuses in the same update");
    request([] {known=false;});check(speech.size()==1 && speech.back()==refused,"a missing leg refuses in the same update");
    request([] {known=false;navRouteObservationPending=true;});
    check(speech.size()==1 && speech.back()==refused,"a pending observation without a leg refuses in the same update");
    navRouteObservationPending=false;
    request([] {leg.pendingObservation=true;menu=true;});
    menu=false;check(!autoWalkActive(),"an unsafe start is never held");
    leg.pendingObservation=false;frames(3);check(!autoWalkActive(),"an unsafe start stays refused");
    request([] {leg.pendingObservation=true;});
    autoWalkPlayerInput(VK_LEFT);leg.pendingObservation=false;updateAutoWalk();
    check(!autoWalkActive() && speech.size()==1 && speech.back()==L"Auto walk stopped: player input","movement input during the hold cancels the start and says why");
    frames(3);check(!autoWalkActive() && speech.size()==1,"a start cancelled by input stays cancelled");
    request([] {leg.pendingObservation=true;});
    stopAutoWalk();leg.pendingObservation=false;frames(3);
    check(!autoWalkActive() && speech.empty(),"a stop request during the hold ends it without a second line");
    request([] {leg.pendingObservation=true;});
    ++epoch;leg.pendingObservation=false;updateAutoWalk();
    check(!autoWalkActive() && speech.size()==1 && speech.back()==L"Auto walk stopped: map changed","a map change during the hold ends it and says why");
    request([] {leg.pendingObservation=true;});
    leg.pendingObservation=false;startAutoWalk();check(walking(),"a new request replaces a held start");
    frames(3);check(walking(),"the replaced hold never starts a second walk");
    // The no-progress reroute stops its walk without speech, so a start that
    // cannot continue it must report that stop.
    const std::wstring stalled=L"Auto walk stopped: no progress";
    const auto stall=[] {for(unsigned i=0;i<160;++i) {clockValue+=100;updateAutoWalk();}};
    setAutoWalkResume(onResume);
    begin();resumes=0;stall();speech.clear();
    check(resumes==1 && autoWalkReroutePending(),"no progress requests the fresh route");
    leg.pendingObservation=true;startAutoWalk();check(!autoWalkActive() && speech.empty(),"a rerouted start waits for a publication in flight");
    leg.pendingObservation=false;updateAutoWalk();check(autoWalkActive() && speech.empty(),"the held reroute continues the walk silently");
    begin();resumes=0;stall();speech.clear();
    leg.target.inactive=true;startAutoWalk();
    check(!autoWalkActive() && speech.size()==1 && speech.back()==stalled,"a refused reroute reports the stopped walk");
    begin();resumes=0;stall();speech.clear();
    leg.pendingObservation=true;startAutoWalk();frames(8);
    check(!autoWalkActive() && speech.size()==1 && speech.back()==stalled,"a reroute held past its bound reports the stopped walk");
    begin();resumes=0;stall();speech.clear();
    leg.arrived=true;startAutoWalk();check(!autoWalkActive() && speech.empty(),"a reroute that finds the destination reached stays quiet");
    begin();resumes=0;stall();speech.clear();
    battle=true;startAutoWalk();battle=false;
    check(!autoWalkActive() && speech.size()==1 && speech.back()==L"Auto walk stopped: battle started","a reroute refused by the field state reports that state");
    // Each stall flips the side step side an odd number of times and later
    // cases expect the first side, so the stalls here come in pairs.
    begin();resumes=0;stall();speech.clear();
    leg.pendingObservation=true;startAutoWalk();autoWalkPlayerInput(VK_LEFT);leg.pendingObservation=false;updateAutoWalk();
    check(!autoWalkActive() && speech.size()==1 && speech.back()==L"Auto walk stopped: player input","movement input during a held reroute says why the walk ended");
    setAutoWalkResume(nullptr);
    begin();stopAutoWalk();speech.clear();
    std::puts("PASS: a start that meets a route publication in flight waits for the complete read");
}
