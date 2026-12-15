// Drive the registered callbacks against the same synthetic field as the walker.
void parityChecks() {
    using Key=Ffx2Only;
    std::fill(memory.begin(),memory.end(),uint8_t{});
    sceneData();automatic=false;focused=true;navigationCaptureAllowed=true;
    Event event;event.epoch=++epoch;
    const auto tick=sites.at(ffx2HookId(ffx2Rva(Key::FieldMovement))).after;
    const auto disable=sites.at(ffx2HookId(ffx2Rva(Key::DisableFieldControl))).before;
    const auto sample=sites.at(ffx2HookId(ffx2Rva(Key::FieldPadSample))).after;
    const auto axes=target(Key::FieldAxes);
    auto move=[&] {
        packet.clear();tick(event);
        if(!packet.empty()) {owner=false;prepare(header,packet);owner=true;}
    };
    move();beacon=true;
    command(VK_OEM_3);
    check(lastAudio.active && lastAudio.beacon && lastAudio.front>.99f && lastAudio.steps>0,
        "scan starts the forward route beacon");
    command(VK_OEM_6);
    check(lastAudio.beacon && lastAudio.pan>.99f,"next destination replaces the beacon");
    put(ptr(Camera)+0x60,-1.f);put(ptr(Camera)+0x68,0.f);move();
    check(lastAudio.beacon && lastAudio.front<-.99f,"camera change puts the beacon behind");
    put(ptr(Actors)+0xc,18.f);move();move();
    check(chimes==1 && !lastAudio.beacon && spoken.find(L"route destination reached")!=spoken.npos,
        "manual arrival speaks and chimes once");
    put(ptr(Actors)+0xc,0.f);arrivalSound=false;command(VK_OEM_5);
    put(ptr(Actors)+0xc,18.f);move();
    check(chimes==1,"arrival setting silences the chime");
    put(ptr(Actors)+0xc,0.f);arrivalSound=true;command(VK_OEM_5);
    packet.clear();tick(event);const auto stale=packet;const auto oldHeader=header;
    disable(event);owner=false;prepare(oldHeader,stale);owner=true;
    check(!lastAudio.active,"withdrawal fences a queued beacon");
    move();command('P');
    check(spoken.find(L"Person 1:")==0,"same-room control return remembers selection");
    beacon=false;move();check(!lastAudio.beacon,"beacon off silences the selected route");
    walls=true;put(ptr(Actors)+0x14,-94.f);move();
    owner=false;drainWallCuesForTest();owner=true;
    check(copiedWallCues()!=0,"wall-only feedback uses the captured X-2 floor");
    disable(event);check(!copiedWallCues(),"control loss retires the wall mask");
    walls=false;put(ptr(Actors)+0x14,0.f);put(ptr(Camera)+0x60,0.f);put(ptr(Camera)+0x68,1.f);
    move();automatic=true;command(VK_OEM_5);put(axes,uint16_t{0x8080});sample(event);
    check(read<uint16_t>(axes)!=0x8080,"walk active before encounter");
    put(axes,uint16_t{0x8080});disable(event);
    put(ptr(0x9f68a0),uint8_t{4});move();sample(event);
    check(!guards.at(VK_OEM_5)() && read<uint16_t>(axes)==0x8080,"battle blocks routes and assisted axes");
    event.epoch=++epoch;put(ptr(0x9f68a0),uint8_t{});move();sample(event);
    check(read<uint16_t>(axes)==0x8080,"battle return waits for stable control");
    const auto began=GetTickCount64();
    while(GetTickCount64()-began<1600 && read<uint16_t>(axes)==0x8080) {
        Sleep(40);move();sample(event);
        check(GetTickCount64()-began>=1000 || read<uint16_t>(axes)==0x8080,"no premature resume");
    }
    if(read<uint16_t>(axes)==0x8080)
        std::printf("Resume diagnostic: pending=%d request=%u speech=%ls\n",nav::awaitingFieldWalk(),x2nav::currentWalk(),spoken.c_str());
    check(read<uint8_t>(axes+1)>128,"same room and authored destination resume after reload");
    command(VK_OEM_5);put(axes,uint16_t{0x8080});sample(event);
    check(read<uint16_t>(axes)==0x8080,"backslash cancels the resumed walk");

    // With the beacon off the camera remembers the spoken destination only
    // for this field visit. Changing rooms must retire the old voice too.
    command(VK_OEM_3);command(VK_OEM_6);
    put(ptr(Camera)+0x60,1.f);put(ptr(Camera)+0x68,0.f);move();
    check(spoken.find(L"Camera changed. Person 1 now north")!=spoken.npos,"camera cut remembers a spoken row without a route");
    beacon=true;move();
    check(lastAudio.beacon,"enabling the beacon uses the existing selection");
    put(target(Key::FieldSave),uint16_t{186});move();
    check(!lastAudio.active,"room change without a disable callback silences the previous field");
    put(target(Key::FieldSave),uint16_t{185});move();
    command(VK_OEM_5);check(spoken==L"Select a destination first.","room round trip never restores old selection");

    auto encounter=[&] {
        command(VK_OEM_3);command(VK_OEM_6);command(VK_OEM_5);
        put(axes,uint16_t{0x8080});sample(event);check(read<uint16_t>(axes)!=0x8080,"engaged before battle pump");
        put(axes,uint16_t{0x8080});put(ptr(0x9f68a0),uint8_t{5});pumpFfx2Navigation();
        check(nav::awaitingFieldWalk() && !lastAudio.active,"input pump sees battle without field ticks");
        put(ptr(0x9f68a0),uint8_t{});move();
    };
    encounter();put(axes,uint16_t{0x8080+80});sample(event);
    check(!nav::awaitingFieldWalk(),"manual movement on return cancels resume");
    encounter();put(ptr(Actors)+0xc,23.f);move();
    check(!nav::awaitingFieldWalk(),"drift beyond two steps drops resume");
    put(ptr(Actors)+0xc,0.f);move();
    encounter();put(target(Key::FieldSave),uint16_t{186});move();
    check(!nav::awaitingFieldWalk(),"a different room drops resume");
    put(target(Key::FieldSave),uint16_t{185});move();
    encounter();automatic=false;move();check(!nav::awaitingFieldWalk(),"turning Auto walk off cancels resume");
    automatic=true;command(VK_OEM_3);command(VK_OEM_6);command(VK_OEM_5);
    put(axes,uint16_t{0x8080});sample(event);
    const auto prior=chimes;
    move();check(lastAudio.beacon,"route beacon is active outside talk range");
    // The control setter fires before the actor is cleared. Its pre-hook
    // still sees a valid controller, even on a one-tick actor re-selection.
    put(target(Key::FieldController),uint8_t{139});
    const auto walking=x2nav::currentWalk();
    put(axes,uint16_t{0x8080});spoken.clear();disable(event);
    check(walking && x2nav::currentWalk()==walking && spoken.empty() && !lastAudio.active,
        "pilot-pad withdrawal holds the route, silence and neutral input");
    sample(event);
    check(read<uint16_t>(axes)==0x8080,"pad cannot steer from a pre-withdrawal pose");
    put(target(Key::ControlledActor),uintptr_t{0});move();sample(event);
    check(x2nav::currentWalk()==walking && read<uint16_t>(axes)==0x8080 && chimes==prior,
        "missing actor on the pad cannot steer or claim arrival");
    put(target(Key::ControlledActor),ptr(Actors));move();
    check(lastAudio.beacon,"same-actor recovery resumes the existing beacon");
    put(ptr(Actors)+0xc,12.f);put(axes,uint16_t{0x8080});sample(event);
    move();check(chimes==prior,"auto walk does not chime at initial range");
    disable(event);move();
    check(lastAudio.active && chimes==prior && spoken.empty(),"withdrawal inside talk range still requires a settled arrival");
    put(ptr(Actors)+0xc,27.f);
    check(waitForArrival([&] {put(axes,uint16_t{0x8080});sample(event);move();}),"walker confirms the settled talk approach");
    move();check(chimes==prior+1 && spoken==L"Arrived.","settled auto walk chimes once with one arrival line");
}
