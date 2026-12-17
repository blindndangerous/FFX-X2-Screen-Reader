bool manualStopLogged=false;
void captureManualStop(const LogCapture& packet) noexcept {
    if(std::strcmp(packet.format.data(),"pedestal assistance stopped: %s") || packet.count!=1 || !packet.arguments[0].owned) return;
    const auto reason=reinterpret_cast<const char*>(packet.data.data()+packet.arguments[0].offset);
    if(!std::strcmp(reason,"context or manual input")) manualStopLogged=true;
}
void macalaniaCancelCase() {
    const auto oldHandler=logCaptureHandler.exchange(captureManualStop);
    for(unsigned device=0;device<3;++device) {
        auto target=setup(4,1,{34,39,12});values[0x0c0000c6]=4;ready(target);
        check(pedestalAssistanceActive() && !pedestalOwnsMovement(),"idle consent leaves manual collision feedback available");
        armPedestal(target,true);walking=true;frame(0);manualStopLogged=false;
        check(pedestalAssistanceActive(),"Macalania walk arms while push consent is unheld");
        check(pedestalOwnsMovement(),"the approach owns movement before push consent");
        if(device==0) pedestalPlayerInput(VK_UP);
        if(device==1) {uint8_t keys[256]{};keys[0xc8]=0x80;pedestalKeyboardInput(keys);}
        if(device==2) {pad::State state;state.ly=6000;pedestalControllerInput(state);}
        check(!pedestalOwnsMovement(),"manual input releases collision feedback before the next pedestal update");
        walking=false;++inputRevision;frame(0);
        check(!pedestalAssistanceActive() && !walking && manualStopLogged,
            "Macalania player cancellation retires the unheld session with the manual stop reason");
        check(!capturePedestalNavigationState().armed && read<unsigned>(address(0xf27080))==0,
            "canceled Macalania session publishes neither an armed plan nor synthetic input");
        armPedestal(target,true);check(pedestalAssistanceActive(),"the next explicit request can arm immediately");
        cancelPedestal();frame(0);
    }
    logCaptureHandler.store(oldHandler);std::puts("PASS: Macalania unheld cancel state/reason on keyboard hook, raw keyboard and controller");
}
void kilikaLegTwoContactCase() {
    auto target=setup(2,6,{.22,-10,169.33});values[0x0c00005a]=2;
    const auto actor=read<uintptr_t>(worker(6)+0x9c);write<float>(actor+0x5c,5);write<float>(actor+0x64,5);
    position(playerActor(),{-8.0,-10,169.25});refreshTargetZone(target,worker(6),1);armPedestal(target,true);
    OwnedNavTarget copied;check(captureOwnedNavTarget(target,copied),"copy K15 east push");NavLeg leg;leg.target=copied.native;
    check(pedestalWalkLeg(leg,playerPosition()) && capturePedestalNavigationState().contact,"K15 repaired inward route reaches east-push latch");
    check(pedestalOwnsMovement(),"Kilika owns movement while requesting inward steering");
    pedestalWalkLeg(leg,playerPosition());check(leg.goal.x>playerPosition().x,"K15 latched leg steers east");
    position(playerActor(),{-6.77,-10,169.25});disable(6,4,0x274b);
    check(pedestalOwnsMovement(),"Kilika retains movement feedback through the native push handoff");
    check(read<uint16_t>(address(0xf27080))==0x2000,"K15 owned native touch receives east input");
    cancelPedestal();frame(0);std::puts("PASS: K15 leg 2 contact latch and native east-input ownership");
}
