// Exercise native input, focus retirement, the owned snapshot and preparation together.
void statusChecks() {
    const auto input=Ffx2Only::CharacterSelectInput;
    constexpr uintptr_t object=0x530000;
    auto& w=memory[object];w=window(6,0);w[0x90]=1;w[0x84]=1;
    put(at(Ffx2Only::CharacterSelectWindow),object);
    const auto player=address(0xa006c0);
    auto& record=memory[player];record.assign(0x80,0);
    record[0x14]=12;record[0x1c]=80;record[0x20]=7;record[0x24]=100;record[0x28]=30;
    record[0x35]=91;record[0x36]=4;record[0x37]=0x50;
    for(unsigned i=0;i<8;++i) record[0x2d+i]=static_cast<uint8_t>(10+i);
    constexpr uintptr_t growth=0x2d00000;
    put(address(0x9f816c),growth);
    auto& data=memory[growth];data=kernelTable(2,16,{});
    data[0x20+5]=10; // Level 2 at 2 EXP, level 3 at 12 EXP.
    const auto select=[&]{return say(input,object,[]{});};
    using Clock=std::chrono::steady_clock;
    setSetting(Setting::AutoDetail,0);
    const auto start=Clock::now();
    frame(input,object,[]{});
    const auto captured=Clock::now();
    setSetting(Setting::AutoDetail,1);
    record[0x1c]=0;data[0x25]=0;spoken.clear();drain();
    const auto prepared=Clock::now();
    check(spoken==L"Yuna" && speechq::repeatLine==L"Yuna. Gunner, level 3, HP 80/100, MP 7/30",
        "F11 has native level, dress and vitals captured before the backing data and setting changed");
    check(select().empty(),"idle status stays silent");
    w[0x84]=2;data[0x25]=10;record[0x14]=11;
    check(select()==L"Yuna. Gunner, level 2, HP 0/100, MP 7/30","KO and below-threshold EXP in Abilities");
    w[0x84]=0;w[0x45]=2;w[0x28]=5;
    check(select()==L"Yuna. Gunner, level 2, HP 0/100, MP 7/30","Party Members roster uses phase five");
    w[0x48]=1;w[0x68]=1;w[0x70]=1;
    put(at(Ffx2Only::PartySlotCount),2u);put(at(Ffx2Only::PartySlots)+4,0x540000u);
    put(address(0x12bdb64),1u);
    check(select().empty(),"a slot past the displayed party count is not a valid focus");
    put(address(0x12bdb64),2u);
    check(select()==L"Yuna. Gunner, level 2, HP 0/100, MP 7/30","same person in the second column is new focus");
    w[0x70]=2;check(select().empty(),"reject a party index outside the second array");
    w[0x70]=1;w[0x48]=2;check(select().empty(),"no stale character while confirming");
    const auto savedText=memory[MenuText];
    memory[MenuText]=kernelTable(0x90,8,{{0x1035,{"Action",""}}});
    w[0x48]=0;w[0x60]=4;
    check(select()==L"Action","the extra Party Members row uses a menu record without status");
    w[0x48]=1;check(select()==L"Yuna","the first column action suppresses the detail pane");
    memory[MenuText]=savedText;w[0x60]=0;
    w[0x48]=0;w[0x45]=1;w[0x28]=6;w[0x84]=1;
    record[0x36]=0;data[0x25]=0;
    check(select()==L"Yuna","blank dress and invalid growth never expose hidden vitals or invented level");
    w[0x84]=2;record[0x36]=4;record[0x1c]=101;
    check(select()==L"Yuna. Gunner, MP 7/30","invalid HP pair cannot hide valid MP");
    record[0x1c]=80;
    const std::wstring stats=L"Strength 10, Defense 11, Agility 14, Evasion 16, Magic 12, Magic Defense 13, Accuracy 15, Luck 17";
    constexpr uintptr_t panel=0x560000;
    auto& p=memory[panel];p=window(2,0);p[0x5c]=15;p[0x60]=15;
    const auto draw=address(0x36e260);std::memcpy(p.data()+0x10,&draw,4);
    put(address(0x12bed04),panel);put(address(0x962cf4),1u);
    w[0x84]=3;
    check(select().empty(),"Creature waits for its own displayed character to match the roster");
    put(address(0x962cf4),0u);
    p[0x68]=15;put(address(0x12bde24),1u);put(address(0x12bed00),1u);
    put(address(0x12bece0),uint16_t{0x3010});put(address(0x12becf0),uint16_t{0x8052});
    check(select()==L"Yuna, unavailable. "+stats+L". Abilities. Trigger Happy, Darkproof",
        "Creature has opposite availability and draws stats and abilities without selector vitals");
    w[0x60]=1;put(address(0x962cf4),1u);
    frame(input,object,[]{});w[0x28]=7;
    check(select().empty(),"closing retires pending status speech");
    const auto hook=installed.find(address(0x36ce10));
    check(hook!=installed.end(),"Creature status ability cursor has its own input callback");
    if(hook!=installed.end()) {
        const auto ability=[&](unsigned row) {
            Event e;e.args[0]=panel;e.epoch=epoch;spoken.clear();
            hook->second.first(e);setRow(panel,row);hook->second.second(e);drain();
            return spoken;
        };
        put(address(0x962cf4),15u);p[0x42]=1;p[0x94]=1;p[0x28]=4;
        auto& learned=memory[address(0x9f8538+15*0xe38)];learned.assign(16,0xff);
        learned[0]=0x10;learned[1]=0x30;
        setSetting(Setting::AutoDetail,0);
        check(ability(0)==L"Ability 1: Trigger Happy" && speechq::repeatLine==L"Ability 1: Trigger Happy. Attack many times.",
            "active Creature ability has help on F11");
        check(ability(0).empty(),"steady ability slot is quiet");
        setSetting(Setting::AutoDetail,1);
        check(ability(8)==L"Auto-ability 1: Darkproof, unavailable. Protects from darkness.",
            "column switch uses auto abilities and the native refusal test");
        check(ability(9)==L"Auto-ability 2: Empty","outside drawn count reads the slot without stale names");
        check(ability(16).empty(),"invalid ability row rejected");
        p[0x42]=0;check(ability(0).empty(),"hidden ability cursor stays silent");
        p[0x42]=1;p[0x28]=2;check(ability(0).empty(),"inactive ability page stays silent");
    }

    const auto slots=address(0x16c9b20),status=address(0x16c9a00);
    const auto callback=address(0x75c420);std::memcpy(memory[slots].data()+0x3c,&callback,4);
    auto& side=memory[status];side.assign(0x60,0);side[6]=1;
    const auto statsDraw=address(0x75d200);std::memcpy(side.data()+0x30,&statsDraw,4);
    const auto focus=[&](uint8_t row){return say(Ffx2Only::PanelUpdate,slots,[&]{memory[slots][8]=row;});};
    check(focus(3)==L"Dressphere: Gunner. Ranged attacks. "+stats,"Equip appends the verified stat order after existing help");
    auto& part=memory[player+3*0x80];part.assign(0x80,0);part[0x2d]=64;
    record[0x36]=0x10;
    check(focus(5).find(L"Strength 64, Defense 0")!=std::wstring::npos,"special-form left part follows the stat getter");
    record[0x36]=0x11;part.clear();
    check(focus(3)==L"Dressphere: Gunner. Ranged attacks.","a missing right part cannot borrow base stats");
    record[0x36]=4;
    auto& actions=memory[address(0x16c9a60)];
    const auto previousNode=actions;
    actions.assign(0x60,0);actions[6]=1;
    const auto actionsDraw=address(0x75c6a0);std::memcpy(actions.data()+0x30,&actionsDraw,4);
    put(address(0x1665b34),0x590000u);put(address(0x1665b3c),2u);
    put(0x590000,0x301000ffu);
    check(focus(5)==L"Accessory 1: Ring. Raises defense. "+stats+L". Abilities. Trigger Happy",
        "Equip skips a blank ability slot without borrowing AP");
    actions[6]=6;focus(3);
    side[6]=5;
    check(focus(5)==L"Accessory 1: Ring. Raises defense.","retiring stat panel does not leak into a valid row");
    side[6]=1;side[0x31]=0;
    check(focus(3)==L"Dressphere: Gunner. Ranged attacks.","reused side panel needs its draw callback");
    std::memcpy(side.data()+0x30,&statsDraw,4);actions[6]=1;
    auto& automatic=memory[address(0x16c9ac0)];const auto previousGrid=automatic;
    const auto autoDraw=address(0x75c9c0);automatic.assign(0x60,0);automatic[6]=1;
    std::memcpy(automatic.data()+0x30,&autoDraw,4);
    put(address(0x1665b38),0x590100u);put(address(0x1665b3c),8u);put(address(0x1665b40),8u);
    for(unsigned i=0;i<2;++i) {
        auto& ids=memory[0x590000+i*0x100];ids.assign(16,0);
        for(unsigned n=0;n<8;++n) {ids[2*n]=i?0x52:0x10;ids[2*n+1]=i?0x80:0x30;}
    }
    const auto busy=Clock::now();
    const auto full=focus(5);
    const auto warm=Clock::now();
    check(full.find(L"Trigger Happy, Trigger Happy")!=std::wstring::npos &&
        full.find(L"Darkproof, Darkproof")!=std::wstring::npos,"both full banks reach one owned line");
    for(unsigned n=0;n<16;++n) frame(Ffx2Only::PanelUpdate,slots,[&]{memory[slots][8]=n%2?5:3;});
    const auto older=packet;
    const auto last=Clock::now();
    frame(Ffx2Only::PanelUpdate,slots,[&]{memory[slots][8]=3;});
    const auto queued=Clock::now();
    const auto latest=packet;packet=older;spoken.clear();drain();
    check(spoken.empty(),"rapid movement drops stale status before decode");
    packet=latest;drain();
    const auto ready=Clock::now();
    check(spoken.find(L"Dressphere: Gunner.")==0,"latest full panel survives rapid moves");
    const auto ms=[](auto d){return std::chrono::duration<double,std::milli>(d).count();};
    std::printf("Status fixture ms: opening capture %.3f, prepared %.3f, full banks %.3f, 16 moves %.3f, last move %.3f, snapshot age %.3f\n",
        ms(captured-start),ms(prepared-start),ms(warm-busy),ms(last-warm),ms(ready-last),ms(ready-queued));
    automatic=previousGrid;
    actions=previousNode;memory.erase(player);
}
