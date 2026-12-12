#pragma once

void boundedTalkHoming() {
    using namespace ffx;
    using namespace x2nav;
    const auto tick=sites.at(ffx2HookId(ffx2Rva(Ffx2Only::FieldMovement))).after;
    const auto axis=sites.at(ffx2HookId(ffx2Rva(Ffx2Only::FieldPadSample))).after;
    const auto worker=ptr(Workers),actor=ptr(Actors)+0x910;
    const auto axes=target(Ffx2Only::FieldAxes),controller=target(Ffx2Only::FieldController);
    Event event;
    const auto sample=[&] {put(axes,uint16_t{0x8080});tick(event);axis(event);};
    const auto player=[&](float x,float z=0.f) {
        put(ptr(Actors)+0xc,x);put(ptr(Actors)+0x14,z);
        put(controller+0x218,x);put(controller+0x220,z);
    };
    const auto begin=[&](float range,float center,float endpoint,bool final=true) {
        cancelWalk();std::fill(memory.begin(),memory.end(),uint8_t{});sceneData();
        event.epoch=++epoch;automatic=true;focused=true;navigationCaptureAllowed=true;
        put(worker+0xb98+0xab,uint8_t{});put(worker+0x558+0x40,range);
        put(actor+0xc,center);put(worker+0x558,center);packet.clear();spoken.clear();
        Pose pose;Targets rows{};static Floor floor;
        check(fieldPose(pose) && fieldTargets(pose,rows) && rows.count==1 && captureFloor(floor,pose.actor),
            "homing fixture captures owned floor and target");
        tick(event);owner=false;
        const auto zone=fieldEntities(pose,rows).front().zone;
        std::vector<Point> route{pose.player};
        if(!final) route.push_back({10,0,0});
        route.push_back({endpoint,0,0});
        check(offerWalk(requestWalk(),epoch,GetTickCount64(),pose,rows.rows[0],floor,
            route,zone),"homing fixture offers route");
        owner=true;sample();player(endpoint);sample();
        check(spoken.empty() && read<uint16_t>(axes)!=0x8080,"outer margin starts homing without arrival");
    };
    bool passed=true;
    for(bool small:{true,false}) {
        begin(small?5.f:40.f,small?30.f:60.f,small?26.f:22.f);
        const auto started=GetTickCount64();
        // Collision holds the player still; only the native field ticks advance.
        while(spoken.empty() && GetTickCount64()-started<1800) {Sleep(50);sample();}
        const bool arrived=spoken==L"Arrived." && read<uint16_t>(axes)==0x8080;
        std::printf("%s: %s stationary homing, speech=%ls, elapsed=%llu ms\n",
            arrived?"PASS":"FAIL",small?"range-5":"blocked-inner-margin",spoken.c_str(),GetTickCount64()-started);
        passed=passed && arrived;
    }
    check(passed,"small ranges and blocked inner margins arrive instead of Movement blocked");

    begin(40.f,60.f,22.f);
    player(25.f,11.f);sample();
    check(spoken==L"Arrived." && read<uint16_t>(axes)==0x8080,
        "one step from homing origin arrives while still outside the inner margin");

    begin(40.f,60.f,22.f);
    put(worker+0x558+0x34,3.1416f);
    for(unsigned i=0;i<8;++i) {Sleep(50);sample();}
    check(spoken.empty() && read<uint16_t>(axes)!=0x8080,"blocked homing still requires facing");
    put(worker+0x558+0x34,0.f);sample();
    check(spoken==L"Arrived.","blocked homing arrives after facing becomes valid");

    begin(40.f,60.f,22.f);
    // Small forward gains must renew progress against the center, not the old endpoint.
    // Facing away keeps arrival from masking a stale 1500-ms movement deadline.
    put(worker+0x558+0x34,3.1416f);
    const auto started=GetTickCount64();
    unsigned steps=0;
    while(GetTickCount64()-started<1700) {
        Sleep(80);player(22.f+.2f*++steps);sample();
        check(spoken.empty() && read<uint16_t>(axes)!=0x8080,"homing progress renews the movement deadline");
    }
    put(worker+0x558+0x34,0.f);sample();
    check(spoken==L"Arrived.","1500-ms homing limit arrives with ongoing progress outside the inner margin");

    begin(40.f,60.f,22.f);
    put(actor+0xc,80.f);put(worker+0x558,80.f);sample();
    check(!packet.empty(),"leaving the homing zone requests a replan");
    const auto pending=packet;packet.clear();owner=false;prepare(header,pending);owner=true;sample();
    // Skip over the new endpoint. A static target must not inherit the old homing gate.
    player(52.f);sample();
    check(spoken.empty() && read<uint16_t>(axes)!=0x8080,"adopted replan clears homing before static endpoint gating");

    // Collision holds the player outside the inner margin while the target wanders in range.
    // Each move adopts a replan; the homing bounds and the blocked timeout must still end the walk.
    for(bool facing:{true,false}) {
        begin(40.f,60.f,22.f);
        if(!facing) put(worker+0x558+0x34,3.1416f);
        const auto began=GetTickCount64();
        unsigned replans=0;
        while(spoken.empty() && GetTickCount64()-began<2500) {
            Sleep(40);
            const float center=replans&1?60.f:61.f;
            put(actor+0xc,center);put(worker+0x558,center);sample();
            if(packet.empty()) continue;
            const auto replan=packet;packet.clear();owner=false;prepare(header,replan);owner=true;sample();++replans;
        }
        const auto elapsed=GetTickCount64()-began;
        std::printf("%s replans: %u adopted, speech=%ls, elapsed=%llu ms\n",
            facing?"facing":"facing-away",replans,spoken.c_str(),elapsed);
        check(replans>=3 && read<uint16_t>(axes)==0x8080 && elapsed<=(facing?600u:1800u) &&
            spoken==(facing?L"Arrived.":L"Auto walk stopped. Movement blocked."),
            facing?"repeated replans keep the homing bounds: blocked player arrives":
                "repeated replans do not renew the blocked timeout without player progress");
    }

    begin(40.f,60.f,22.f,false);
    player(40.f);put(actor+0xc,60.5f);put(worker+0x558,60.5f);sample();
    check(spoken.empty() && read<uint16_t>(axes)!=0x8080,
        "moving target inside the inner margin cannot arrive before the final leg");
    cancelWalk();automatic=false;
}
