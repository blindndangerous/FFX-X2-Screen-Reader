// The grid chooser is a different panel from its dressphere/action list.
// Synthetic rows exercise the production PanelUpdate hook and list worker.
void gridFocusChecks() {
    constexpr uintptr_t panel=0x1ac9ac0,table=0x2900000;
    auto& bytes=memory[panel];bytes.assign(0x60,0);
    const std::uint32_t otherCallback=0x5f1b40,callback=0x5f1c10;
    std::memcpy(bytes.data()+0x38,&otherCallback,4);
    std::memcpy(bytes.data()+0x3c,&callback,4);
    bytes[0x1e]=2;
    // The fixture's dressphere-id block also spans the adjacent grid-id array.
    memory[at(Ffx2Only::PanelIds)][0x14]=1;memory[at(Ffx2Only::PanelIds)][0x15]=2;
    put(at(Ffx2Only::KernelGridText),static_cast<std::uint32_t>(table));
    memory[table]=kernelTable(2,8,{{1,{"Grid One","First help."}},{2,{"Grid Two","Second help."}}});
    check(say(Ffx2Only::PanelUpdate,panel,[&]{bytes[5]=1;})==L"Grid One. First help.",
        "grid chooser speaks first focus on activation");
    check(say(Ffx2Only::PanelUpdate,panel,[]{ }).empty(),"idle grid chooser stays silent");
    check(say(Ffx2Only::PanelUpdate,panel,[&]{bytes[8]=1;})==L"Grid Two. Second help.",
        "grid chooser Down speaks selected grid and help");
    check(say(Ffx2Only::PanelUpdate,panel,[&]{bytes[8]=0;})==L"Grid One. First help.",
        "grid chooser Up speaks selected grid and help");
    check(say(Ffx2Only::PanelUpdate,panel,[&]{bytes[4]=1;bytes[5]=0;}).empty(),
        "closing grid chooser does not announce a retired row");
    check(say(Ffx2Only::PanelUpdate,panel,[&]{bytes[4]=0;bytes[5]=1;})==L"Grid One. First help.",
        "return to grid chooser announces unchanged focus");
    check(say(Ffx2Only::PanelUpdate,panel,[&]{bytes[8]=2;}).empty(),"out-of-range grid focus is silent");
    bytes[8]=0xff;bytes[9]=0xff;
    check(say(Ffx2Only::PanelUpdate,panel,[]{ }).empty(),"negative grid focus is silent");
    bytes[8]=0;bytes[9]=0;bytes[5]=0;
    put(at(Ffx2Only::LastMissionFlag),uint8_t{1});
    check(say(Ffx2Only::PanelUpdate,panel,[&]{bytes[5]=1;}).empty(),"Last Mission cannot claim grid chooser");
    put(at(Ffx2Only::LastMissionFlag),uint8_t{0});
    bytes[5]=0;
    frame(Ffx2Only::PanelUpdate,panel,[&]{bytes[5]=1;});
    memory[table].clear();spoken.clear();drain();
    check(spoken==L"Grid One. First help.","grid text survives native table release before worker runs");
    bytes[5]=0;std::memset(bytes.data()+0x3c,0,4);
    check(say(Ffx2Only::PanelUpdate,panel,[&]{bytes[5]=1;}).empty(),"reused panel with another callback stays silent");

    const auto dresses=at(Ffx2Only::GridListPanel);
    auto& list=memory[dresses];list.assign(0x60,0);list[0x1e]=2;
    const std::uint32_t otherSelect=0xb5c360,select=0xb5c630;
    std::memcpy(list.data()+0x38,&otherSelect,4);
    std::memcpy(list.data()+0x3c,&select,4);
    put(at(Ffx2Only::MenuCharacter),0u);
    check(say(Ffx2Only::PanelUpdate,dresses,[&]{list[5]=1;})==L"Gunner. Ranged attacks.",
        "Abilities dressphere chooser speaks opening focus");
    check(say(Ffx2Only::PanelUpdate,dresses,[&]{list[8]=1;})==L"Thief. Steals items.",
        "Abilities dressphere chooser speaks Down");
    check(say(Ffx2Only::PanelUpdate,dresses,[&]{list[8]=0;})==L"Gunner. Ranged attacks.",
        "Abilities dressphere chooser speaks Up");
    check(say(Ffx2Only::PanelUpdate,dresses,[]{ }).empty(),"idle dressphere chooser stays silent");
    check(say(Ffx2Only::PanelUpdate,dresses,[&]{list[4]=1;list[5]=0;}).empty(),"departing dressphere chooser stays silent");
    check(say(Ffx2Only::PanelUpdate,dresses,[&]{list[4]=0;list[5]=1;})==L"Gunner. Ranged attacks.",
        "return from ability pane reannounces dressphere");
    // The wide Abilities pane has a separate input owner and stays hidden here.
    const auto capturedBefore=capturedPackets;
    setPhase(DressphereObject,4);
    list[5]=0;
    spoken.clear();
    frame(Ffx2Only::PanelUpdate,dresses,[&]{list[5]=1;});
    frame(Ffx2Only::DressphereListInput,DressphereObject,[]{});
    drain();
    check(capturedPackets==capturedBefore+1 && spoken==L"Gunner. Ranged attacks.",
        "dressphere chooser and hidden wide pane submit one focused row");
}

void characterFocusChecks() {
    constexpr uintptr_t input=0x785f50,object=0x530000,roster=0x16bdac0;
    const auto found=installed.find(input);
    check(found!=installed.end(),"Abilities character selector has an input hook");
    if(found==installed.end()) return;
    auto& bytes=memory[object];bytes=window(4,0);
    bytes[0x84]=2;bytes[0x45]=1;bytes[0x90]=1;
    put(0x16d5e48,static_cast<std::uint32_t>(object));put(0x16bdaf8,3u);
    for(unsigned i=0;i<3;++i) {
        put(roster+i*4,0x540000u+i*4);put(0x540000+i*4,static_cast<uint8_t>(i));
        memory[at(Ffx2Only::CharacterNames)+i*40]=encode(i==0?"Yuna":i==1?"Rikku":"Paine");
    }
    put(at(Ffx2Only::NameTableIndex),0);
    auto step=[&](auto change) {
        Event e;e.epoch=epoch;e.args[0]=object;spoken.clear();
        found->second.first(e);change();found->second.second(e);drain();return spoken;
    };
    check(step([&]{setPhase(object,6);})==L"Yuna","character selector opens with selected name");
    check(step([&]{bytes[0x60]=1;})==L"Rikku","character selector Down speaks roster name");
    check(step([&]{bytes[0x60]=2;})==L"Paine","character selector advances to third name");
    check(step([&]{bytes[0x60]=1;})==L"Rikku","character selector Up speaks restored name");
    check(step([]{}).empty(),"idle character selector stays silent");
    check(step([&]{setPhase(object,7);}).empty(),"character selection close stays silent");
    check(step([&]{setPhase(object,6);})==L"Rikku","character selection return speaks unchanged focus");
    check(step([&]{bytes[0x60]=3;}).empty(),"character selector rejects out-of-range roster index");
    bytes[0x60]=0;bytes[0x84]=0;
    check(step([&]{bytes[0x60]=1;}).empty(),"unqualified selector mode stays silent");
    bytes[0x84]=2;put(at(Ffx2Only::LastMissionFlag),uint8_t{1});
    check(step([&]{bytes[0x60]=2;}).empty(),"Last Mission cannot claim story character selection");
    put(at(Ffx2Only::LastMissionFlag),uint8_t{0});
}
