bool r46CompletedReason=false;
void r46CaptureCompletion(const LogCapture& packet) noexcept {
    char line[512]{};packet.formatter(packet,line,sizeof(line));
    if(std::strstr(line,"pedestal assistance stopped: destination reached")) r46CompletedReason=true;
}
void r46CompletionCase() {
    legWorker=6;
    auto target=setup(2,6,{.22,-10,144.1});values[0x0c00005a]=2;
    refreshTargetZone(target,worker(6),1);armPedestal(target,true);frame(0);
    legValid=true;route={playerPosition(),target.position};
    const auto clears=completedRouteClears;r46CompletedReason=false;
    const auto old=logCaptureHandler.exchange(r46CaptureCompletion);
    values[0x0c000064]=1;frame(0);
    logCaptureHandler.store(old);
    check(!pedestalAssistanceActive() && r46CompletedReason,"Kilika completion stops for destination reached");
    check(completedRouteClears==clears+1 && !legValid,"completed push retires its route before target inactivity");
    const auto count=spoken.size();frame(0);
    check(completedRouteClears==clears+1 && spoken.size()==count,"completed push retires and speaks only once");
    for(const bool hasRoute:{true,false}) {
        target=setup(2,6,{.22,-10,144.1});values[0x0c00005a]=2;
        refreshTargetZone(target,worker(6),1);armPedestal(target,true);frame(0);
        // A different destination was selected while the native push continued.
        legWorker=9;legValid=hasRoute;route={playerPosition(),{40,-10,180}};
        const auto previousClears=completedRouteClears;
        values[0x0c000064]=1;frame(0);
        check(!pedestalAssistanceActive(),"push completes even when its route was replaced or cleared");
        check(completedRouteClears==previousClears && legValid==hasRoute && route.size()==2,
            "push completion preserves an unrelated route and leaves absent routes alone");
    }
    legWorker=6;legValid=false;route.clear();
    std::puts("PASS: completed push retires route with destination reached stop reason");
}
