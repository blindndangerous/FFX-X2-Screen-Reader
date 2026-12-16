// Walk consent, native contact recovery and routing regressions.
void walkConsentTests() {
    auto target=setup(1,7,{-14.4117,40,-65.6});values[0x5c0000cc]=1;
    refreshTargetZone(target,worker(7),1);armPedestal(target,true);
    frame(0);
    check(capturePedestalNavigationState().held && walking,"walk command supplies contact consent without the push key");
    position(playerActor(),{target.position.x,40,target.position.z+3});
    disable(7,4,0x12ab);
    check(read<uint16_t>(address(0xf27080))==0x1000,"walk consent hands direction to the same native contact interpreter");
    check(frame(0x8000)==0x1000,"owned push replaces an old held direction instead of combining it");
    const auto before=routeRequests;
    restore();for(unsigned i=0;i<30;++i) frame(0);
    check(capturePedestalNavigationState().armed && routeRequests==before,"restored control alone cannot restart a contact walk");
    complete(7,4);frame(0);
    check(routeRequests==before,"producer completion still requires refreshed interaction shape");
    refreshTargetZone(target,worker(7),1);target.inactive=true;
    OwnedNavTarget owned;check(captureOwnedNavTarget(target,owned),"copy inactive interaction");
    updatePedestalOwnedTarget(owned.native);frame(0);
    check(routeRequests==before,"inactive copied interaction cannot restart after producer completion");
    target.inactive=false;check(captureOwnedNavTarget(target,owned),"copy restored interaction");
    updatePedestalOwnedTarget(owned.native);frame(0);
    check(routeRequests==before+1 && walking,"restored interaction and fresh shape resume once without a frame delay");
    stopAutoWalk();frame(0);
    check(!capturePedestalNavigationState().armed,"explicit stop retires walk consent and cannot resurrect it");

    target=setup(2,6,{.2215,-10,144.1042});values[0x0c00005a]=2;
    position(playerActor(),{target.position.x,-10,target.position.z-5});
    refreshTargetZone(target,worker(6),1);armPedestal(target,true);
    check(captureOwnedNavTarget(target,owned),"copy contact staging target");
    position(playerActor(),{target.position.x,-10,target.position.z-15});
    NavLeg leg;leg.target=owned.native;leg.arrived=true;leg.goal=leg.final=playerPosition();
    // A staging arrival outside the endpoint ends this walk; the
    // pedestal owner then asks for a fresh approach from the native pose.
    check(!pedestalWalkLeg(leg,playerPosition()) && leg.arrived,"a staging arrival outside the endpoint ends the walk for a fresh approach");
    position(playerActor(),{target.position.x,-10,target.position.z-5});leg.arrived=false;leg.goal=leg.final=playerPosition();
    check(pedestalWalkLeg(leg,playerPosition()) && capturePedestalNavigationState().contact,
        "current native pose enters contact before copied waypoint arrival");
    pedestalWalkLeg(leg,playerPosition());
    NativeRouteTarget contact;
    check(pedestalTargetForTest(contact),"contact target remains owned");
    Point slope=leg.goal;slope.y+=3;
    // Live Kilika step 15 stopped in its first leg with a planar contact
    // circle. The contact sphere keeps this pose outside,
    // so approach() does not halt a walk still pressing into the pedestal.
    check(!inInteractionZone(contact.zone,slope),"contact stays a sphere below a raised pedestal origin");
    contact.zone.contactMaxY=slope.y-1;
    check(!inInteractionZone(contact.zone,slope),"contact still respects native vertical overlap bounds");
    check(leg.goal.x==playerPosition().x && leg.goal.z<target.position.z && leg.goal.z>playerPosition().z,
        "contact steering keeps the player's lateral offset and aims inside the touch radius");
    position(playerActor(),{target.position.x+7,-10,target.position.z});disable(6,4,0x274b);
    check(!read<uint16_t>(address(0xf27080)) && capturePedestalNavigationState().touch==0,
        "wrong-side contact withholds native push; a contact-walk touch teaches no keep-out");
    restore();complete(6,4);frame(0);
    position(playerActor(),{target.position.x+7,-10,target.position.z});disable(6,4,0x274b);
    check(capturePedestalNavigationState().touch>=7,"a routing touch remembers its radius");
    restore();complete(6,4);frame(0);
    refreshTargetZone(target,worker(6),1);check(captureOwnedNavTarget(target,owned),"copy recovery staging");
    updatePedestalOwnedTarget(owned.native);NativeRouteTarget learned;
    check(pedestalTargetForTest(learned) && learned.zone.obstacleRadius>=7,"fresh staging retains the learned keep-out");
    cancelPedestal();
    check(capturePedestalNavigationState().touch>=7,"learned keep-out survives canceled routes in the same script allocation");
    armPedestal(target,true);
    frame(0);stopAutoWalk();frame(0);
    check(!capturePedestalNavigationState().armed,"cancellation also wins after learned contact recovery");

    target=setup(1,7,{-14.4117,40,-65.6});values[0x5c0000cc]=1;
    position(playerActor(),{40,40,0});refreshTargetZone(target,worker(7),1);
    delayRoute=true;armPedestal(target,true);frame(0);
    const auto queued=routeRequests;for(unsigned i=0;i<50;++i) frame(0);
    check(routeRequests==queued,"pending worker request never retries on elapsed updates");
    // A refused leg (live Kilika: published while the push cycle settled)
    // asks again on the next update, until the request bound runs out.
    check(pedestalAssistResult(autoWalkInputRevision(),false) && capturePedestalNavigationState().armed,"a rejected worker request keeps the approach armed");
    frame(0);check(routeRequests==queued+1,"a rejected worker request is asked again on the next update");
    unsigned retries=1;while(pedestalAssistResult(autoWalkInputRevision(),false)) {frame(0);++retries;}
    check(retries==7 && routeRequests==queued+7 && !capturePedestalNavigationState().armed,"repeated rejections retire the approach at the request bound");
    delayRoute=false;
    // Live Kilika step 15: the approach walk ended on its own ("route lost")
    // away from the push face, and nothing asked for another route.
    target=setup(2,6,{.2215,-10,144.1042});values[0x0c00005a]=2;
    position(playerActor(),{target.position.x,-10,target.position.z-15});
    refreshTargetZone(target,worker(6),1);armPedestal(target,true);frame(0);
    check(walking,"the approach walk starts away from the push face");
    const auto asked=routeRequests;frame(0);
    check(routeRequests==asked,"a running approach walk is not asked again");
    walking=false;position(playerActor(),{target.position.x+1,-10,target.position.z-15});frame(0);
    check(routeRequests==asked && !walking,"an ended approach walk is not asked again while the pose still moves");
    frame(0);
    check(routeRequests==asked+1 && walking,"an approach walk that ended on its own is asked again once the pose rests");
    cancelPedestal();
    // Live round 38: the walk started from the accepted request and lost its
    // route in the same input poll, before this session saw it running.
    armPedestal(target,true);delayRoute=true;frame(0);
    const auto accepted=routeRequests;walking=true;
    check(!pedestalAssistResult(autoWalkInputRevision(),true),"an accepted approach request needs no retry");
    walking=false;frame(0);
    check(routeRequests==accepted+1 && capturePedestalNavigationState().armed,"an approach walk that ended before the session saw it is asked again");
    delayRoute=false;cancelPedestal();
    target=setup(2,6,{.2215,-10,144.1042});values[0x0c00005a]=1;
    position(playerActor(),{target.position.x,-10,target.position.z-5});
    refreshTargetZone(target,worker(6),1);armPedestal(target,true);frame(0);
    position(playerActor(),{target.position.x,-10,target.position.z-3});disable(6,4,0x274b);
    position(read<uintptr_t>(worker(6)+0x9c),{target.position.x,-10,target.position.z+8.1});
    check(frame(0)==0,"short Kilika push releases direction from measured travel");
    restore();complete(6,4);frame(0);
    const auto replanned=capturePedestalNavigationState();
    check(replanned.armed && replanned.plan.moves.front().goal.z==170 && replanned.plan.moves.size()==3,
        "completed short contact replans from the actual pedestal pose");
    cancelPedestal();frame(0);
}
void shortPushTests() {
    for(double travel:{0.,.8}) {
        Point at{.2215,-10,144.1042};
        auto target=setup(2,6,at);values[0x0c00005a]=2;
        position(playerActor(),{at.x,-10,at.z-5});
        refreshTargetZone(target,worker(6),1);armPedestal(target,true);
        for(unsigned i=0;i<3;++i) {
            position(playerActor(),{at.x,-10,at.z-5});frame(0);frame(0);
            position(playerActor(),{at.x,-10,at.z-3});disable(6,4,0x274b);
            check(read<uint16_t>(address(0xf27080))==0x1000,"a short push starts on the intended face");
            at.z+=travel;target.position=at;position(read<uintptr_t>(worker(6)+0x9c),at);
            spoken.clear();restore();complete(6,4);frame(0);
            if(i<2) {
                check(capturePedestalNavigationState().armed && spoken.empty(),"two short pushes retry silently");
                refreshTargetZone(target,worker(6),1);OwnedNavTarget owned;
                check(captureOwnedNavTarget(target,owned),"copy the refreshed push face");
                updatePedestalOwnedTarget(owned.native);
            }
        }
        check(!capturePedestalNavigationState().armed && spoken.size()==1 && spoken.back()==(travel==0?
            L"Pedestal push did not start. Walk into the pedestal from the push side by hand.":
            L"Pedestal push keeps stopping after a short move. Walk into the pedestal from the push side by hand."),
            "three short Kilika pushes speak one reason and manual recovery");
        frame(0);
    }
}
// Live Kilika step 15: a walk-only push touched the pedestal while it
// routed round to the push face, and the fourth such touch ended the session.
void strayContactTests() {
    Point at{.2215,-10,144.1042};
    auto target=setup(2,6,at);values[0x0c00005a]=2;
    position(playerActor(),{at.x,-10,at.z-5});
    refreshTargetZone(target,worker(6),1);armPedestal(target,true);frame(0);
    OwnedNavTarget owned;
    const auto touch=[&](bool contact,bool push=false,double side=7) {
        if(contact) {
            // The pose must rest for one update before contact latches.
            position(playerActor(),{at.x,-10,at.z-5});frame(0);
            NavLeg leg;leg.target=owned.native;leg.goal=leg.final=playerPosition();pedestalWalkLeg(leg,playerPosition());
            check(capturePedestalNavigationState().contact,"staging pose enters contact");
        }
        position(playerActor(),{at.x+side,-10,at.z});disable(6,4,0x274b);
        if(push) {at.z+=1;target.position=at;position(read<uintptr_t>(worker(6)+0x9c),at);}
        restore();complete(6,4);frame(0);
        refreshTargetZone(target,worker(6),1);
        if(captureOwnedNavTarget(target,owned)) updatePedestalOwnedTarget(owned.native);
        return capturePedestalNavigationState().armed;
    };
    for(unsigned i=0;i<5;++i) check(touch(false),"walk-only staging touches do not exhaust the contact bound");
    check(touch(false,true),"a touch that moved the pedestal keeps the session");
    // Touches counted until the stop, including it: StrayTouchLimit (8) + 1.
    unsigned touches=1;while(touches<20 && touch(false)) ++touches;
    check(touches==9,"pedestal movement resets strays, and StrayTouchLimit+1 staging touches stop");
    check(!spoken.empty() && spoken.back()==L"Pedestal assistance stopped","the stray bound says why it stopped");

    at={.2215,-10,144.1042};target=setup(2,6,at);values[0x0c00005a]=2;
    position(playerActor(),{at.x,-10,at.z-5});
    refreshTargetZone(target,worker(6),1);armPedestal(target,true);
    check(captureOwnedNavTarget(target,owned),"copy contact staging target");
    // Live Kilika step 15, leg 3: a touch from the contact walk widened the keep-out to
    // 8.09 and the south staging ring left the Kilika floor.
    const auto learned=capturePedestalNavigationState().touch;
    check(touch(true,false,8) && capturePedestalNavigationState().touch==learned,
        "a wrong-side touch from the contact walk keeps the learned keep-out");
    for(unsigned i=0;i<2;++i) check(touch(true),"wrong-side touches after contact count as failed contacts");
    spoken.clear();
    check(!touch(true) && !spoken.empty() && spoken.back()==L"Pedestal assistance stopped","the fourth wrong-side touch after contact still stops");
    cancelPedestal();frame(0);
}
// Live Kilika step 15: after the east leg the pedestal turns north.
// The staging route to the south side reaches the push lane sideways, along
// the floor edge. Contact latched on the first frame inside the staging zone,
// the run carried the player past the lane, and four contact walks in a row
// touched off the push side.
void legTurnTests() {
    Point at{41.6,-10,169.34};
    auto target=setup(2,6,at);values[0x0c00005a]=2;
    refreshTargetZone(target,worker(6),1);
    check(target.zone.approach.x==-1 && target.zone.approach.z==0,"the east leg stages on the west side");
    const double body=target.zone.contactRadius;
    position(playerActor(),{at.x-body-1,-10,at.z});
    armPedestal(target,true);frame(0);
    check(capturePedestalNavigationState().plan.moves.size()==2 && capturePedestalNavigationState().contact,
        "a resting pose in the west staging zone latches contact for the east leg");
    position(playerActor(),{at.x-body,-10,at.z});disable(6,4,0x274b);
    check(read<uint16_t>(address(0xf27080))==0x2000,"the west face push is owned and holds east");
    at.x=49.88;target.position=at;position(read<uintptr_t>(worker(6)+0x9c),at);
    restore();complete(6,4);frame(0);
    auto state=capturePedestalNavigationState();
    check(state.armed && !state.contact && state.plan.moves.size()==1 && state.plan.moves[0].held==0x1000,
        "the finished east leg turns the plan north and leaves contact");
    refreshTargetZone(target,worker(6),1);
    check(target.zone.contactRadius>0 && target.zone.approach.x==0 && target.zone.approach.z==-1,"the north leg stages on the south side");
    OwnedNavTarget owned;check(captureOwnedNavTarget(target,owned),"copy the south staging target");
    updatePedestalOwnedTarget(owned.native);
    const auto requests=routeRequests;frame(0);
    check(routeRequests==requests+1 && walking && !route.empty() && inInteractionZone(target.zone,route.back()),
        "the leg turn walks to the south staging zone before contact");
    const Point lane=route.back();
    // 0.8 units per update, near the live run speed, west to east across the lane.
    unsigned released=0;
    for(int step=-4;step<=4;++step) {
        position(playerActor(),{lane.x+step*.8,lane.y,lane.z});const Point pose=playerPosition();
        NavLeg leg;leg.target=owned.native;leg.goal=leg.final=lane;
        const bool held=pedestalWalkLeg(leg,pose);frame(0);
        check(held==inInteractionZone(target.zone,pose),"only a pose inside the staging zone releases the walk input");
        if(held) ++released;
        check(!capturePedestalNavigationState().contact && walking,"a pose that crosses the push lane at run speed does not latch contact");
    }
    check(released>=2,"the sideways run crossed the staging zone");
    // The walk steps back into the lane and the pose comes to rest there.
    const Point rest{lane.x+.6,lane.y,lane.z};position(playerActor(),rest);
    NavLeg leg;leg.target=owned.native;leg.goal=leg.final=lane;
    check(pedestalWalkLeg(leg,rest) && !capturePedestalNavigationState().contact,"the update that moves the pose into the lane still waits");
    frame(0);pedestalWalkLeg(leg,rest);
    check(capturePedestalNavigationState().contact,"a pose at rest in the push lane latches contact");
    pedestalWalkLeg(leg,rest);
    check(std::abs(leg.goal.x-rest.x)<.01 && leg.goal.z<at.z && leg.goal.z>rest.z && std::abs(rest.x-at.x)<1.5,
        "the contact walk starts inside the push lane and heads north");
    position(playerActor(),{rest.x,-10,at.z-body});disable(6,4,0x274b);
    check(read<uint16_t>(address(0xf27080))==0x1000,"the south face push after the turn is owned and holds north");
    restore();cancelPedestal();frame(0);
}
// Live Kilika 2026-12-04 step 15: the floor ends 9.35 south of the pedestal.
// A learned keep-out too wide for that strip must not empty the staging route.
void narrowFloorTests() {
    const auto triangle=[](Point a,Point b,Point c) {
        Triangle t;t.valid=true;t.points[0]=a;t.points[1]=b;t.points[2]=c;
        t.center={(a.x+b.x+c.x)/3,0,(a.z+b.z+c.z)/3};for(auto& n:t.neighbours) n=-1;return t;
    };
    Mesh floor;
    floor.triangles={triangle({-40,0,-9.35},{40,0,-9.35},{-40,0,40}),triangle({40,0,-9.35},{40,0,40},{-40,0,40})};
    floor.triangles[0].neighbours[1]=1;floor.triangles[1].neighbours[2]=0;
    InteractionZone zone;zone.valid=true;zone.shape=1;zone.height=-1;zone.contactRadius=7;zone.approach={0,0,-1};
    const Point player{-2.4,0,-7.41};
    const auto staged=[&](double keep) {
        zone.obstacle={};zone.obstacleRadius=keep;
        const auto path=interactionRoute(floor,player,zone);
        if(path.empty() || !inInteractionZone(zone,path.back())) return false;
        for(const auto& p:path) if(distanceXZ(p,zone.center)<7.04) return false;
        return true;
    };
    check(staged(0) && staged(7.3),"the south staging route fits the narrow floor with the usual keep-out");
    check(staged(8.09),"a keep-out wider than the floor falls back to the pedestal body");
}
// An ordinary auto walk (to the sphere recess) touched the Kilika pedestal.
// klyt1000 w6 entry 4: 274B disables control, 2751-2757 field interaction;
// 2F70 restores control, 2F7C-2F82 interaction, and 2F85 returns. The
// wait(5) between them means updates always pass before the return.
void strayTouch() { disable(6,4,0x274b); write<uint8_t>(worker(6)+0xab,0); }
void strayReturn(bool interaction=true) { write<uint8_t>(worker(6)+0xab,interaction?0x7f:0); complete(6,4); }
void strayWalkTests() {
    const Point at{.2215,-10,144.1042};
    setup(2,6,at); values[0x0c00005a]=2; position(playerActor(),{at.x-5.4,at.y,at.z+1});
    legValid=true; legArrived=false; legGoal={at.x,at.y,at.z+10}; walking=true; frame(0);
    write<uint16_t>(address(0xf27080),0x2000); strayTouch();
    check((read<uint16_t>(address(0xf27080))&0xf000)==0 && !walking,"an auto walk touching the Kilika pedestal gives its script no direction");
    check(navContactHoldWorker==6 && capturePedestalNavigationState().contactHoldWorker==6,"a pending stray resume keeps the touched route target through its inactive script");
    auto started=starts; restore(); for(unsigned i=0;i<40;++i) frame(0);
    check(starts==started && !walking && navContactHoldWorker==6 && capturePedestalNavigationState().contactHoldWorker==6,"control back without field interaction does not resume, however many updates pass");
    complete(5,4); complete(6,3); frame(0);
    check(starts==started && !walking,"another worker or another entry returning does not resume");
    control(false); strayReturn(); frame(0);
    check(starts==started && !walking,"the returned contact entry still waits for field control");
    control(true); frame(0);
    check(starts==started+1 && walking && navContactHoldWorker<0 && capturePedestalNavigationState().contactHoldWorker<0,"the interrupted walk resumes when its contact entry returns with interaction");
    // Live Kilika: every resume rerouted, so the next waypoint differed at
    // each of nine touches. The limit counts touches per player walk.
    legGoal={at.x+3,at.y,at.z+8};
    strayTouch(); restore(); frame(0); started=starts; strayReturn(); frame(0);
    check(starts==started+1 && walking,"a second touch in the same walk resumes again");
    legGoal={at.x+6,at.y,at.z+6}; spoken.clear();
    strayTouch(); restore(); frame(0); started=starts; strayReturn(); frame(0);
    check(starts==started && !walking && spoken.size()==1 && spoken[0]==L"Auto walk stopped: pedestal touched",
        "a third touch in one walk stops it and says why, though each resume rerouted");
    walking=true; frame(0);
    strayTouch(); restore(); frame(0); started=starts; strayReturn(); frame(0);
    check(starts==started+1 && walking,"a new walk the player starts resumes again");
    legArrived=true; frame(0);
    strayTouch(); restore(); frame(0); auto faced=faces; started=starts; strayReturn(); frame(0);
    check(faces==faced+1 && starts==started,"an interrupted walk that had arrived faces its target instead");
    legArrived=false;
    // 2F12-2F27: the entry can return with its interaction left off.
    walking=true; frame(0); strayTouch(); restore(); frame(0); started=starts; spoken.clear(); strayReturn(false); frame(0);
    check(starts==started && !walking && navContactHoldWorker<0 && capturePedestalNavigationState().contactHoldWorker<0 && spoken.size()==1 && spoken[0]==L"Auto walk stopped: pedestal touched",
        "a contact entry that returns without interaction stops the walk and says why");
    write<uint8_t>(worker(6)+0xab,0x7f); frame(0); check(starts==started,"a stopped resume does not start later");
    walking=true; frame(0); strayTouch(); restore(); frame(0); ++inputRevision; started=starts; strayReturn(); frame(0);
    check(starts==started && !walking && navContactHoldWorker<0 && capturePedestalNavigationState().contactHoldWorker<0,"player input after the touch cancels the resume and its route hold");
    walking=false; frame(0);
    write<uint16_t>(address(0xf27080),0x2000); disable(6,4,0x274b);
    check((read<uint16_t>(address(0xf27080))&0xf000)==0x2000,"a manual touch keeps the player's direction");
    restore(); complete(6,4); frame(0); check(starts==started,"a manual touch resumes nothing"); legValid=false;
}
