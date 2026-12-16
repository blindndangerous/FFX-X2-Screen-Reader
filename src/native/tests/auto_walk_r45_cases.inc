bool r45CancelledStop=false;
void r45CaptureStop(const LogCapture& packet) noexcept {
    if(std::strcmp(packet.format.data(),"auto walk stopped: %s") || packet.count!=1 || !packet.arguments[0].owned) return;
    const auto reason=reinterpret_cast<const char*>(packet.data.data()+packet.arguments[0].offset);
    if(!std::strcmp(reason,"cancelled")) r45CancelledStop=true;
}
void r45ContactReplay() {
    for(double angle:{-15.0,8.0,15.0,30.0}) {
        begin({-6.35,0,.72});player={-8.72,0,.72};
        const double radians=angle*3.14159265358979323846/180;
        forward={std::cos(radians),0,std::sin(radians)};
        leg.start=player;leg.target.pushControl=2;auto& z=leg.target.zone;
        z.valid=true;z.shape=1;z.height=-1;z.range=6.85;z.approach={-1,0,0};
        z.contactMinY=-10;z.contactMaxY=10;fixtureContactSteering=true;
        Point coast;unsigned updates=0,reversals=0;bool inwardSeen=false;
        // Quantized camera-space input and one bounded coast pose. This is
        // a steering model, not a replay of the game's collision physics.
        while(distanceXZ(player,{})>7 && updates++<120) {
            updateAutoWalk();const auto keys=keyboard();
            const double up=(keys[0xc8]?1.0:0.0)-(keys[0xd0]?1.0:0.0);
            const double right=(keys[0xcd]?1.0:0.0)-(keys[0xcb]?1.0:0.0);
            Point delta{up*forward.x+right*forward.z,0,up*forward.z-right*forward.x};
            const auto length=distanceXZ(delta,{});
            if(length>0) {delta.x*=.32/length;delta.z*=.32/length;coast={delta.x*.25,0,delta.z*.25};}
            else {delta=coast;coast={};}
            if(delta.x>.0001) inwardSeen=true;
            if(inwardSeen && delta.x<-.0001) ++reversals;
            player.x+=delta.x;player.z+=delta.z;clockValue+=33;
        }
        check(updates<120 && pedestalPushSide(2,{}, {50,0,0},z,player),
            "r41 offset reaches on-side contact through real digital steering and bounded coast");
        if(reversals) std::fprintf(stderr,"angle %.1f reversals %u\n",angle,reversals);
        check(reversals==0,"r41 contact steering never reverses outward");
        fixtureContactSteering=false;stopAutoWalk();
    }
}
void r45WalkCases() {
    char selection[32]{};const char* selected=GetEnvironmentVariableA("R45_CASE",selection,sizeof(selection))?selection:nullptr;
    if(!selected || !std::strcmp(selected,"ticket")) {
        begin();leg.arrivalTicket=91;stopDuringLegRead=true;updateAutoWalk();updateAutoWalk();
        check(!autoWalkActive() && navDrivingArrivalTicket==0,"off-thread stop during leg read cannot strand driving ticket");
        begin();r45CancelledStop=false;const auto oldHandler=logCaptureHandler.exchange(r45CaptureStop);
        stopAutoWalk();logCaptureHandler.store(oldHandler);
        check(r45CancelledStop,"native cancel logs auto walk stopped: cancelled");
    }
    if(!selected || !std::strcmp(selected,"octant")) {
        begin({0,0,6});leg.goal={3,0,12};leg.target.pushControl=2;auto& z=leg.target.zone;
        z.valid=true;z.shape=1;z.contactRadius=7;z.range=6.85;z.approach={0,0,-1};z.center={0,0,12};
        updateAutoWalk();check(keyboard()[0xc8]==0x80,"outer ring starts forward");
        leg.goal={6,0,12};clockValue+=33;updateAutoWalk();
        check(keyboard()[0xc8]==0x80 && keyboard()[0xcd]==0,
            "contact ring keeps octant hold at 12 units");
    }
    if(!selected || !std::strcmp(selected,"step")) {
        begin({0,0,2});leg.target.pushControl=2;auto& z=leg.target.zone;
        z.valid=true;z.shape=1;z.height=-1;z.range=6.85;z.approach={0,0,-1};z.center={0,0,8.72};
        updateAutoWalk();check(keyboard()[0xc8]==0x80,"latched contact begins inward step");
        player.z=.4;clockValue+=33;updateAutoWalk();
        check(keyboard()[0xc8]==0,"latched contact releases after native movement despite zero contactRadius");
    }
    if(!selected || !std::strcmp(selected,"replay")) r45ContactReplay();
    stopAutoWalk();
}
