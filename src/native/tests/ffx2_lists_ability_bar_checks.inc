void abilityChecks() {
    setPhase(DressphereObject,4);
    check(say(Ffx2Only::DressphereListInput,DressphereObject,[]{setPhase(DressphereObject,5);})==L"Gunner. Ranged attacks.",
        "opening Abilities speaks the focused dressphere");
    queuedAt+=33;setPhase(DressphereObject,4);
    check(say(Ffx2Only::DressphereListInput,DressphereObject,[]{setPhase(DressphereObject,5);}).empty(),"Abilities opening echo at 33 ms is quiet");
    check(say(Ffx2Only::DressphereListInput,DressphereObject,[]{setRow(DressphereObject,1);})==L"Thief. Steals items.","dressphere move");
    setRow(DressphereObject,0);
    check(say(Ffx2Only::DressphereListInput,DressphereObject,[]{put(at(Ffx2Only::AbilityCharacter),std::uint8_t{2});})==
        L"Songstress. Dances and songs.","character switch reads the next block");
    put(at(Ffx2Only::AbilityCharacter),std::uint8_t{0x80});
    check(say(Ffx2Only::DressphereListInput,DressphereObject,[]{setRow(DressphereObject,1);}).empty(),"no character stays silent");
    put(at(Ffx2Only::AbilityCharacter),std::uint8_t{1});setRow(DressphereObject,0);
    setPhase(AbilityObject,4);
    check(say(Ffx2Only::AbilityListInput,AbilityObject,[]{setPhase(AbilityObject,5);})==L"Trigger Happy. Attack many times.",
        "opening the ability list speaks the first ability");
    // Help icon 0b 33 is action 10. Keyboard layout 0 binds it at InputConfig +0x1a4+40.
    constexpr uintptr_t Bindings=0x2f00000,KeyLabel=0x2f10000;
    put(at(Ffx2Only::InputConfig),static_cast<std::uint32_t>(Bindings));
    memory[Bindings].assign(0x400,0);std::memcpy(memory[Bindings].data()+0x1a4+40,"\x07\0\0\0",4);
    put(at(Ffx2Only::IconDevice),0u);put(at(Ffx2Only::BindingLayout),std::uint8_t{0});
    auto& keys=memory[at(Ffx2Only::KeyNames)];keys.assign(32,0);
    const auto label=static_cast<std::uint32_t>(KeyLabel);std::memcpy(keys.data()+28,&label,4);
    memory[KeyLabel]={'D',0};
    const auto abilityHelp=memory[AbilityText];
    memory[AbilityText]=kernelTable(0x1ff,0x30,{{0x3010,{"Trigger Happy","Press \x1c repeatedly."}}});
    setPhase(AbilityObject,4);
    check(say(Ffx2Only::AbilityListInput,AbilityObject,[]{setPhase(AbilityObject,5);})==L"Trigger Happy. Press D repeatedly.",
        "ability help speaks the bound key of its button icon");
    memory[AbilityText]=abilityHelp;
    abilityTextReads=autoTextReads=0;
    check(say(Ffx2Only::AbilityListInput,AbilityObject,[]{setRow(AbilityObject,1);}).empty() && abilityTextReads==0,
        "unavailable opposite-pane ability is hidden before name or help reads");
    wideRow(Ffx2Only::AbilityRows,0x400,2,0x8052,true);setRow(AbilityObject,0);
    check(say(Ffx2Only::AbilityListInput,AbilityObject,[]{setRow(AbilityObject,1);})==L"Darkproof. Protects from darkness.",
        "opposite wide pane reads an available auto ability without AP progress");
    wideRow(Ffx2Only::AbilityRows,0x400,0,0x7010,true);setRow(AbilityObject,1);
    check(say(Ffx2Only::AbilityListInput,AbilityObject,[]{setRow(AbilityObject,0);}).empty(),"id outside known text kinds stays silent");
    // Replace the pane-two dressphere records with the reported mixed ability rows.
    auto& rows=memory[at(Ffx2Only::DressphereRows)];
    auto progressRow=[&](unsigned index,unsigned id,bool available,bool mastered,unsigned current,unsigned maximum) {
        const auto offset=index*16;rows[offset]=available;rows[offset+2]=mastered;
        std::memcpy(rows.data()+offset+4,&id,4);std::memcpy(rows.data()+offset+8,&current,4);
        std::memcpy(rows.data()+offset+12,&maximum,4);
    };
    progressRow(17,0x3012,false,false,0,30);progressRow(19,0x3013,false,false,0,30);
    progressRow(21,0x8052,true,false,0,30);progressRow(23,0x8018,true,false,0,80);
    progressRow(25,0x3011,true,true,80,80);
    auto& dressWindow=memory[DressphereObject];dressWindow=window(4,9);
    abilityTextReads=autoTextReads=0;
    setRow(DressphereObject,0);
    check(say(Ffx2Only::DressphereListInput,DressphereObject,[]{setPhase(DressphereObject,5);})==L"Empty slot" && abilityTextReads==0,
        "an unrevealed learning slot never reads Quarter Pounder or its help");
    check(say(Ffx2Only::DressphereListInput,DressphereObject,[]{}).empty(),"held empty slot stays silent");
    check(say(Ffx2Only::DressphereListInput,DressphereObject,[]{setRow(DressphereObject,1);})==L"Empty slot" &&
        abilityTextReads==0 && autoTextReads==0,
        "a second blank slot speaks without exposing Scattershot or its help");
    check(say(Ffx2Only::DressphereListInput,DressphereObject,[]{setRow(DressphereObject,2);})==L"Darkproof. 0/30 AP. Protects from darkness.",
        "pane two reports Darkproof AP progress");
    check(say(Ffx2Only::DressphereListInput,DressphereObject,[]{setRow(DressphereObject,3);})==L"Trigger Happy Lv.2. 0/80 AP. Fires multiple shots.",
        "pane two decodes the 0x8018 level token and reports AP progress");
    setSetting(Setting::AutoDetail,0);
    check(say(Ffx2Only::DressphereListInput,DressphereObject,[]{setRow(DressphereObject,2);})==L"Darkproof. 0/30 AP",
        "Autodetail Off keeps ability progress");
    setSetting(Setting::AutoDetail,1);
    check(say(Ffx2Only::DressphereListInput,DressphereObject,[]{setRow(DressphereObject,4);})==L"Cheap Shot. Master. Hits a weak point.",
        "mastered pane-two ability speaks Master instead of AP progress");
    check(say(Ffx2Only::DressphereListInput,DressphereObject,[]{setRow(DressphereObject,3);})==L"Trigger Happy Lv.2. 0/80 AP. Fires multiple shots.",
        "moving back restores pane-two progress speech");
    check(say(Ffx2Only::ItemsInput,AbilityObject,[]{setRow(AbilityObject,1);}).empty(),"a pane never reads another pane's window");
    auto& blocks=memory[at(Ffx2Only::CharacterBlocks)];
    blocks.resize(64);blocks[2*21]=31;
    rows.resize(32*17*16);
    const unsigned last=31*17+15;
    progressRow(last,0x8052,true,false,12,30);
    dressWindow=window(5,16);dressWindow[0x5c]=1;setRow(DressphereObject,7);
    put(at(Ffx2Only::AbilityCharacter),uint8_t{21});
    const auto input=Ffx2Only::DressphereListInput;
    check(say(input,DressphereObject,[]{})==L"Darkproof. 12/30 AP. Protects from darkness.",
        "index 21 reaches the last learnable row in block 31");
    // The same column advances by two. Replay the Warrior cursor at 72, 74 and 76.
    put(at(Ffx2Only::AbilityCharacter),uint8_t{1});blocks[2]=4;dressWindow[0x5c]=0;
    progressRow(72,0x3010,true,false,0,20);progressRow(74,0,false,false,0,0);progressRow(76,0x3011,true,true,80,80);
    setSetting(Setting::AutoDetail,0);
    check(say(input,DressphereObject,[]{setRow(DressphereObject,2);})==L"Trigger Happy. 0/20 AP","first visible ability");
    check(say(input,DressphereObject,[]{setRow(DressphereObject,3);})==L"Empty slot",
        "a zero placeholder replaces the previous ability");
    check(say(input,DressphereObject,[]{setRow(DressphereObject,4);})==L"Cheap Shot. Master","next visible ability");
    setSetting(Setting::AutoDetail,1);put(at(Ffx2Only::AbilityCharacter),uint8_t{21});dressWindow[0x5c]=1;setRow(DressphereObject,7);
    say(input,DressphereObject,[]{});
    auto& learning=rows[last*16+3];
    check(say(input,DressphereObject,[&]{learning=1;})==L"Darkproof. Learning. 12/30 AP. Protects from darkness.",
        "learning selection changes without moving the cursor");
    check(say(input,DressphereObject,[]{}).empty(),"unchanged learning row stays silent");
    // Native phase 7 selects the success template. Phase 9 opens it for display.
    const uint32_t popup=0x2f20000;
    // 0x107a has emphasis around value slot 1 (0a 43 12 31 0a 41).
    memory[popup]=encode("Will learn ");
    memory[popup].pop_back();
    memory[popup].insert(memory[popup].end(),{0x0a,0x43,0x12,0x31,0x0a,0x41,0x31,0});
    std::memcpy(dressWindow.data()+0x24,&popup,4);dressWindow[0x80]=1;
    setPhase(DressphereObject,7);
    check(say(input,DressphereObject,[]{setPhase(DressphereObject,9);}).empty(),"no learning announcement before reveal");
    check(say(input,DressphereObject,[]{setPhase(DressphereObject,10);})==L"Will learn Darkproof.",
        "learning popup expands the native template with the revealed ability");
    check(say(input,DressphereObject,[]{}).empty(),"held popup stays silent");
    setPhase(DressphereObject,9);
    progressRow(last,0x3035,true,false,0,30);
    memory[AbilityText]=kernelTable(0x1ff,0x30,{{0x3035,{"Enchanted Ammo","Inflict magical damage on one enemy."}}});
    check(say(input,DressphereObject,[]{setPhase(DressphereObject,10);})==L"Will learn Enchanted Ammo.",
        "command ability popup uses the same value slot as an auto ability");
    check(say(input,DressphereObject,[]{setPhase(DressphereObject,5);})==
        L"Enchanted Ammo. Learning. 0/30 AP. Inflict magical damage on one enemy.","dismissal restores the learning row once");
    check(say(input,DressphereObject,[]{}).empty(),"held learning row does not repeat");
    memory[AbilityText]=abilityHelp;
    progressRow(last,0x8052,true,false,12,30);
    setPhase(DressphereObject,9);memory[popup]=encode("Wrong \x11.");
    check(say(input,DressphereObject,[]{setPhase(DressphereObject,10);}).empty(),"slot zero is not the bound learning value");
    memory[popup]=encode("Will learn \x12.");
    setPhase(DressphereObject,9);dressWindow[0x80]=0;
    check(say(input,DressphereObject,[]{setPhase(DressphereObject,10);}).empty(),"refusal is not a learning confirmation");
    dressWindow[0x80]=1;
    rows[last*16+2]=1;
    check(say(input,DressphereObject,[]{}).empty(),"mastered row never confirms learning");
    rows[last*16+2]=0;rows[last*16]=0;
    check(say(input,DressphereObject,[]{}).empty(),"hidden row never confirms learning");
    rows[last*16]=1;
    frame(input,DressphereObject,[]{});
    check(!packet.empty(),"learning confirmation is pending before dismissal");
    check(say(input,DressphereObject,[]{setPhase(DressphereObject,11);}).empty(),"closing the popup retires delayed confirmation");
    setPhase(DressphereObject,5);
    frame(input,DressphereObject,[&]{learning=0;});
    check(!packet.empty(),"a change of the learning marker is captured");
    check(say(input,DressphereObject,[&]{rows[last*16]=0;})==L"Empty slot",
        "hidden row replaces delayed AP speech with only the empty slot label");
    rows[last*16]=1;
    check(say(input,DressphereObject,[&]{blocks[42]=32;}).empty(),"invalid block never crosses into other records");
    blocks[42]=31;
    check(say(input,DressphereObject,[]{put(at(Ffx2Only::AbilityCharacter),uint8_t{32});}).empty(),
        "index past the dispatch table rejected");
    put(at(Ffx2Only::AbilityCharacter),uint8_t{1});
}

// The panel framework calls the selection callback after the cursor moves.
std::wstring panelSay(Ffx2Only select,Ffx2Only panel,int cursor) {
    return say(select,at(panel),[&]{setCursor(panel,cursor);});
}

void barChecks() {
    constexpr uintptr_t Bar=0x3000000,Labels=0x3100000;
    put(0x1cce804,Bar);
    auto& bar=memory[Bar];bar.assign(0x100,0);
    const char* labels[][2]={{"Use","Use an item."},{"Sort","Sort items."},{"Key Items","View key items."}};
    for(unsigned i=0;i<3;++i) {
        const auto label=static_cast<std::uint32_t>(Labels+0x100*i),help=label+0x80;
        memory[label]=encode(labels[i][0]);memory[help]=encode(labels[i][1]);
        std::memcpy(bar.data()+0x5c+12*i,&label,4);std::memcpy(bar.data()+0x60+12*i,&help,4);
    }
    bar[0x30]=3;
    const auto state=[&](unsigned s){std::memcpy(memory[Bar].data()+0x28,&s,4);};
    const auto cursor=[&](std::int16_t c){std::memcpy(memory[Bar].data()+0x4c,&c,2);};
    state(1);cursor(0);
    check(say(Ffx2Only::BarInput,Bar,[&]{state(5);})==L"Use. Use an item.","focusing the bar speaks its entry and help");
    check(say(Ffx2Only::BarInput,Bar,[]{}).empty(),"an idle bar frame stays silent");
    check(say(Ffx2Only::BarInput,Bar,[&]{cursor(1);})==L"Sort. Sort items.","Right speaks the next entry");
    check(say(Ffx2Only::BarInput,Bar,[&]{cursor(2);})==L"Key Items. View key items.","Right speaks Key Items");
    check(say(Ffx2Only::BarInput,Bar,[&]{cursor(0);})==L"Use. Use an item.","wrapping Left speaks the first entry");
    check(say(Ffx2Only::BarInput,Bar,[&]{state(6);}).empty(),"confirming leaves the bar silent");
    state(5);
    check(say(Ffx2Only::BarInput,Bar,[]{})==L"Use. Use an item.","already active bar reads restored focus");
    put(at(Ffx2Only::LastMissionFlag),uint8_t{1});
    check(say(Ffx2Only::BarInput,Bar,[&]{cursor(1);}).empty(),"Last Mission cannot use the main-story bar");
    put(at(Ffx2Only::LastMissionFlag),uint8_t{0});
    bar[0x48]=1;
    check(say(Ffx2Only::BarInput,Bar,[&]{cursor(2);}).empty(),"inactive parent bar cannot interrupt its list");
    bar[0x48]=0;
    state(5);cursor(5);
    check(say(Ffx2Only::BarInput,Bar,[&]{cursor(4);}).empty(),"a cursor past the count speaks nothing");

    // The native window spans 128 slots. Only non-0xff records increment the count.
    auto& list=memory[ItemsObject];list=window(2,128);list[0x46]=2;
    auto& slots=memory[at(Ffx2Only::AccessoryRows)];slots.assign(128*4,0);
    for(unsigned i=0;i<128;++i) slots[4*i]=0xff;
    const auto used=address(0x12bf504);
    put(used,0u);
    memory[Labels]=encode("Examine");memory[Labels+0x80]=encode("View and rearrange accessories.");
    state(7);cursor(-1);bar[0x30]=2;bar[0x48]=1;
    const auto enter=[] {return say(Ffx2Only::ItemsInput,ItemsObject,[]{setPhase(ItemsObject,4);});};
    check(enter()==L"No accessories.","empty Accessories speaks only list focus, independent of the hidden bar");
    check(enter().empty() && say(Ffx2Only::BarInput,Bar,[]{}).empty(),"empty Accessories stays quiet at rest");
    frame(Ffx2Only::ItemsInput,ItemsObject,[]{setPhase(ItemsObject,0x15);});
    check(say(Ffx2Only::BarInput,Bar,[&]{state(5);cursor(0);bar[0x48]=0;})==L"Examine. View and rearrange accessories.",
        "Backspace speaks Examine when the bar takes focus");
    check(say(Ffx2Only::BarInput,Bar,[]{}).empty(),"restored Examine speaks once");
    check(say(Ffx2Only::BarInput,Bar,[&]{cursor(1);})==L"Sort. Sort items.","moving off Examine still speaks Sort");
    check(say(Ffx2Only::BarInput,Bar,[&]{cursor(0);})==L"Examine. View and rearrange accessories.","Left restores Examine");
    state(7);cursor(0);bar[0x48]=1;
    check(enter()==L"No accessories.","reopening empty Accessories re-arms speech");
    setRow(ItemsObject,1);
    check(enter().empty(),"moving between unused slots does not repeat an empty list");
    put(used,1u);slots[12]=1;slots[13]=0x90;slots[15]=2;
    check(enter().empty(),"an unused slot in a populated list is not an empty inventory");
    memory.erase(used);
    check(enter().empty(),"an unreadable count cannot prove an empty inventory");
    put(used,0u);slots[12]=0xff;slots[13]=slots[15]=0;
    list[0x84]=1;
    check(enter().empty(),"inactive Accessories cannot speak");
    list[0x84]=0;
    list[0x46]=6;
    check(enter().empty(),"other inventory modes never borrow the Accessories label");
    list[0x46]=2;setRow(ItemsObject,0);
    frame(Ffx2Only::ItemsInput,ItemsObject,[]{});
    check(!packet.empty(),"first observed active empty list captures focus");
    check(say(Ffx2Only::ItemsInput,ItemsObject,[]{setPhase(ItemsObject,0x15);}).empty(),
        "leaving the empty list retires delayed output");
    list=window(2,0);list[0x46]=2;
    check(enter()==L"No accessories.","zero capacity is also empty without borrowing Examine");
}

void shopBarChecks() {
    constexpr uintptr_t mainBar=0x3200000,sellBar=0x3300000,labels=0x3400000;
    auto makeBar=[&](uintptr_t object,unsigned first,unsigned count) {
        const char* rows[][2]={{"Buy","Buy goods."},{"Sell","Sell goods."},{"Done","Leave."},
            {"Items","Sell items."},{"Accessories","Sell accessories."}};
        auto& bar=memory[object];bar.assign(0x100,0);bar[0x28]=5;bar[0x44]=1;
        bar[0x30]=static_cast<uint8_t>(count);
        for(unsigned i=0;i<count;++i) {
            const uintptr_t name=labels+(first+i)*256,help=name+128;
            memory[name]=encode(rows[first+i][0]);memory[help]=encode(rows[first+i][1]);
            std::memcpy(bar.data()+0x5c+12*i,&name,4);std::memcpy(bar.data()+0x60+12*i,&help,4);
        }
    };
    makeBar(mainBar,0,3);makeBar(sellBar,3,2);
    put(0x1cce804,mainBar);put(0x1cce800,sellBar);
    auto& parent=memory[mainBar];auto& child=memory[sellBar];
    auto focus=[&](uintptr_t object,uint8_t cursor) {
        return say(Ffx2Only::BarInput,object,[&]{memory[object][0x4c]=cursor;});
    };
    check(focus(mainBar,0)==L"Buy. Buy goods.","first active shop frame speaks Buy");
    check(focus(mainBar,0).empty(),"held Buy stays silent");
    setSetting(Setting::AutoDetail,0);
    check(focus(mainBar,1)==L"Sell","Autodetail Off omits shop command help");
    setSetting(Setting::AutoDetail,1);
    check(focus(mainBar,2)==L"Done. Leave.","shop bar wraps to Done");
    check(focus(mainBar,1)==L"Sell. Sell goods.","shop bar speaks Sell");
    parent[0x28]=7;parent[0x48]=1;
    check(focus(sellBar,0)==L"Items. Sell items.","Sell sub-bar gets independent focus");
    check(focus(mainBar,1).empty() && focus(sellBar,0).empty(),"hidden parent does not rearm the child");
    check(focus(sellBar,1)==L"Accessories. Sell accessories.","sub-bar reads its own help");
    child[0x28]=8;check(focus(sellBar,1).empty(),"cancel leaves the sub-bar silent");
    parent[0x28]=5;parent[0x48]=0;
    check(focus(mainBar,1)==L"Sell. Sell goods.","return from Sell restores parent focus");
    child[0x28]=5;put(0x1cce800,uintptr_t{0});
    check(focus(sellBar,0).empty(),"retired sub-bar is silent");
    makeBar(mainBar,0,2);parent[0x28]=3;
    const uintptr_t done=labels+512,leave=done+128;
    std::memcpy(parent.data()+0x68,&done,4);std::memcpy(parent.data()+0x6c,&leave,4);
    check(say(Ffx2Only::BarInput,mainBar,[&]{parent[0x28]=5;})==L"Buy. Buy goods.","two-entry shop opens");
    frame(Ffx2Only::BarInput,mainBar,[&]{parent[0x4c]=1;});
    memory[done].clear();memory[leave].clear();spoken.clear();drain();
    check(spoken==L"Done. Leave.","two-entry shop owns Done and help through native release");
}

