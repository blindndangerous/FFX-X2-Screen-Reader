// Live round 47 Bevelle: the entrance rail launch stopped assistance but kept
// the route to the pedestal. The ride moved the pedestal 140.77 units and made
// it inactive, and the route reported "Route lost: destination inactive".
void r48RailLaunchCase() {
    for(const bool owned:{true,false}) {
        auto target=setup(7,13,{-20.26033,-460.016,-36.25044});
        write<uint8_t>(read<uintptr_t>(worker(39)),2);
        position(worker(39)+0x54c,{-30.253,-459.998,-44.302});
        position(worker(39)+0x57c,{-9.742,-459.998,-44.302});
        refreshTargetZone(target,worker(13),1);
        position(playerActor(),{-20.255,-459.998,-217.67});
        armPedestal(target,true);startAutoWalk();frame(0);
        position(playerActor(),target.zone.center);frame(0);
        check(walking && capturePedestalNavigationState().crossing,"hands-off rail walk reaches the entrance crossing");
        // The other route belongs to a destination selected during the crossing.
        legWorker=owned?13:9;legValid=true;route={playerPosition(),target.position};
        const auto clears=completedRouteClears;const auto count=spoken.size();
        request(39,6);
        check(frame(0)==0 && !walking && !capturePedestalNavigationState().armed,"entrance rail launch ends assistance");
        if(owned) check(completedRouteClears==clears+1 && !legValid,"entrance rail launch retires the route to its pedestal");
        else check(completedRouteClears==clears && legValid && route.size()==2,"entrance rail launch preserves an unrelated route");
        check(spoken.size()==count,"entrance rail launch speaks nothing");
    }
    legWorker=6;legValid=false;route.clear();
    std::puts("PASS: entrance rail launch retires its route before the ride makes the pedestal inactive");
}
