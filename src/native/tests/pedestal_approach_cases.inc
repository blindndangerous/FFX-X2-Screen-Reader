// Native callback host regressions; no game process or elapsed-clock progress.
Entity approachCase(Point player) {
    auto target=setup(2,6,{49.88,-10,177.75});values[0x0c00005a]=2;
    const auto actor=read<uintptr_t>(worker(6)+0x9c);
    write<float>(actor+0x5c,5);write<float>(actor+0x64,5);
    position(playerActor(),player);refreshTargetZone(target,worker(6),1);
    armPedestal(target,true);return target;
}
bool approachProgressStopLogged=false;
void captureApproachStop(const LogCapture& packet) noexcept {
    if(std::strcmp(packet.format.data(),"pedestal assistance stopped: %s")!=0 ||
        packet.count!=1 || !packet.arguments[0].owned) return;
    const auto reason=reinterpret_cast<const char*>(packet.data.data()+packet.arguments[0].offset);
    if(std::strcmp(reason,"approach made no net progress")==0) approachProgressStopLogged=true;
}
void nativeSideApproachCase() {
    auto target=approachCase({49.11,-10,170.79});
    OwnedNavTarget copied;check(captureOwnedNavTarget(target,copied),"copy native-side target");
    NavLeg leg;leg.target=copied.native;
    check(!inInteractionZone(target.zone,playerPosition()),"recorded post-push pose is inside the staging inner boundary");
    check(pedestalWalkLeg(leg,playerPosition()) && capturePedestalNavigationState().contact,
        "a resting native push-side pose enters contact without backing out to staging");
    pedestalWalkLeg(leg,playerPosition());
    check(std::abs(leg.goal.x-playerPosition().x)<.001 && leg.goal.z>playerPosition().z,
        "contact approach walks inward inside the measured stable lateral band");
    disable(6,4,0x274b);
    check(read<uint16_t>(address(0xf27080))==0x1000,"native touch receives the planned direction in the same callback");
    cancelPedestal();frame(0);
    target=approachCase({56.84,-10,176.98});
    check(captureOwnedNavTarget(target,copied),"copy wrong-side target");leg.target=copied.native;
    check(!pedestalWalkLeg(leg,playerPosition()) && !capturePedestalNavigationState().contact,
        "a near wrong-side pose still routes around the body");
    disable(6,4,0x274b);
    check(!read<uint16_t>(address(0xf27080)),"wrong-side native touch still receives no direction");
    cancelPedestal();frame(0);
}
void lateralContactCase() {
    auto target=approachCase({51.28,-10,170.79});
    OwnedNavTarget copied;check(captureOwnedNavTarget(target,copied),"copy near-edge contact target");
    NavLeg leg;leg.target=copied.native;
    check(pedestalWalkLeg(leg,playerPosition()) && capturePedestalNavigationState().contact,
        "near-edge native-side pose enters contact");
    pedestalWalkLeg(leg,playerPosition());
    check(std::abs(leg.goal.x-target.position.x)<.001 && std::abs(leg.goal.z-playerPosition().z)<.001,
        "a lateral 1.4 touch corrects to the axis before walking inward");
    cancelPedestal();frame(0);
}
void postPushWalkRoundCase() {
    approachProgressStopLogged=false;
    const auto oldLogHandler=logCaptureHandler.exchange(captureApproachStop);
    Point at{41.6,-10,169.34};
    auto target=setup(2,6,at);values[0x0c00005a]=2;
    refreshTargetZone(target,worker(6),1);
    position(playerActor(),{at.x-target.zone.contactRadius-1,-10,at.z});
    armPedestal(target,true);frame(0);
    position(playerActor(),{at.x-target.zone.contactRadius,-10,at.z});disable(6,4,0x274b);
    at.x=49.88;target.position=at;position(read<uintptr_t>(worker(6)+0x9c),at);
    restore();complete(6,4);frame(0);
    check(capturePedestalNavigationState().armed && !capturePedestalNavigationState().contact,
        "completed east push starts a new perpendicular approach");
    refreshTargetZone(target,worker(6),1);
    OwnedNavTarget copied;check(captureOwnedNavTarget(target,copied),"copy north-leg target");
    updatePedestalOwnedTarget(copied.native);
    // A bounded moving detour circles outside the body before reaching the south side.
    for(unsigned i=0;i<300;++i) {
        const double angle=3.141592653589793-4.71238898038469*i/299;
        position(playerActor(),{at.x+9*std::cos(angle),-10,at.z+9*std::sin(angle)});
        frame(0);
        if(!capturePedestalNavigationState().armed) {
            check(approachProgressStopLogged,"post-push walk round stopped for an unexpected reason");
            check(false,"post-push walk round stopped for no net progress while moving");
        }
    }
    position(playerActor(),{at.x,-10,at.z-4.5});frame(0);frame(0);
    NavLeg leg;leg.target=copied.native;
    check(capturePedestalNavigationState().contact,
        "walk round reaches perpendicular south-side contact");
    pedestalWalkLeg(leg,playerPosition());
    check(leg.goal.z>playerPosition().z,"perpendicular contact walks inward");
    logCaptureHandler.store(oldLogHandler);
    cancelPedestal();frame(0);
}
void approachLoopCase(bool moving) {
    approachProgressStopLogged=false;
    const auto oldLogHandler=logCaptureHandler.exchange(captureApproachStop);
    approachCase({49.11,-10,170.79});
    fixtureForward=moving?Point{0,0,1}:Point{1,0,0};
    position(playerActor(),{50.96,-10,165.06});frame(0);
    const Point poses[]={{49.85,-10,167.14},{50.98,-10,165.07},{51.17,-10,166.46},{50.82,-10,165.33}};
    unsigned updates=0;
    while(capturePedestalNavigationState().armed && updates<1024) {
        if(moving) position(playerActor(),poses[updates%4]);
        frame(0);++updates;
    }
    check(!capturePedestalNavigationState().armed && !walking && updates<1024,
        moving?"oscillation stops despite player movement and an unchanged clock":"stationary assistance stops by native updates without a timer");
    const auto count=spoken.size();frame(0);
    check(count && spoken.size()==count && spoken.back().find(L"Pedestal assistance stopped. No progress") == 0 &&
        spoken.back().find(moving?L"Walk into the pedestal from the south side":L"Walk into the pedestal from the east side")!=std::wstring::npos,
        "one stalled approach cue explains why and gives the manual push side for the current camera");
    fixtureForward={0,0,1};
    check(approachProgressStopLogged,"the stop is specifically approach made no net progress");
    check(read<unsigned>(address(0xf27080))==0,"progress stop leaves no held direction");
    logCaptureHandler.store(oldLogHandler);
    cancelPedestal();frame(0);
}
void advancingApproachCase() {
    approachCase({49.88,-10,-100});
    for(unsigned i=0;i<400;++i) {
        position(playerActor(),{49.88,-10,-100+i*.6});frame(0);
        check(capturePedestalNavigationState().armed,"a long approach with net progress stays armed");
    }
    cancelPedestal();frame(0);
}
bool approachCases() {
    char selected[32]{};GetEnvironmentVariableA("FFX_R43_CASE",selected,sizeof(selected));
    if(!*selected || !std::strcmp(selected,"side")) nativeSideApproachCase();
    if(!*selected || !std::strcmp(selected,"lateral")) lateralContactCase();
    if(!*selected || !std::strcmp(selected,"round")) postPushWalkRoundCase();
    if(!*selected || !std::strcmp(selected,"loop")) approachLoopCase(true);
    if(!*selected || !std::strcmp(selected,"stationary")) approachLoopCase(false);
    if(!*selected) advancingApproachCase();
    std::puts("PASS: native-side approach, straight contact steering and bounded approach progress");
    return *selected!=0;
}
