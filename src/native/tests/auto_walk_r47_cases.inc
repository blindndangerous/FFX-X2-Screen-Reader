// Round 43 K15 leg 2: recorded offset and quantized lateral/coast distances.
// This drives the production walker; collision and inertia below are a model.
void r47WalkCases() {
    for(const Point offset:{Point{-7.70,0,-.88},Point{-8.66,0,.73},Point{-7.70,0,.95},Point{-7.70,0,-.95},Point{-7.70,0,2.6},Point{-7.70,0,-2.6},Point{-7.70,0,1.4},Point{-7.70,0,-1.4}}) {
        const double initialOffset=offset.z;
        begin({-6.13,-10,169.33});player={.22+offset.x,-10,169.33+initialOffset};
        const double radians=9*3.14159265358979323846/180;
        forward={std::cos(radians),0,std::sin(radians)};
        leg.start=player;leg.target.pushControl=2;leg.target.position={.22,-10,169.33};
        auto& z=leg.target.zone;z.valid=true;z.shape=1;z.height=-1;z.range=6.85;
        z.center=leg.target.position;z.approach={-1,0,0};z.contactMinY=-20;z.contactMaxY=8;
        stopAutoWalk();startAutoWalk(false);
        fixtureContactSteering=true;Point coast;unsigned coastFrame=0,updates=0;
        while(distanceXZ(player,leg.target.position)>7 && updates++<120) {
            updateAutoWalk();check(autoWalkActive(),"K15 replay stays inside active route context");const auto keys=keyboard();
            const double up=(keys[0xc8]?1.0:0.0)-(keys[0xd0]?1.0:0.0);
            const double right=(keys[0xcd]?1.0:0.0)-(keys[0xcb]?1.0:0.0);
            Point delta{up*forward.x+right*forward.z,0,up*forward.z-right*forward.x};
            const auto length=distanceXZ(delta,{});
            if(length>0) {coast={delta.x/length,0,delta.z/length};delta={coast.x*.47,0,coast.z*.47};coastFrame=2;}
            else if(coastFrame) {const double step=coastFrame--==2?.72:.47;delta={coast.x*step,0,coast.z*step};}
            player.x+=delta.x;player.z+=delta.z;clockValue+=33;
        }
        std::printf("r47 K15 initial lateral %.2f: updates %u final offset %.2f %.2f\n",
            initialOffset,updates,player.x-.22,player.z-169.33);
        check(updates<120 && pedestalPushSide(2,leg.target.position,{50,-10,169.33},z,player),
            "r43 K15 contact reaches native side without lateral oscillation");
        fixtureContactSteering=false;stopAutoWalk();
    }
}
