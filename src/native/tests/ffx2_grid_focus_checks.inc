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
    frame(Ffx2Only::PanelUpdate,panel,[&]{bytes[8]=1;});
    check(say(Ffx2Only::PanelUpdate,panel,[&]{bytes[6]=5;}).empty(),
        "a closing chooser drops queued grid focus even before deactivation");
    check(say(Ffx2Only::PanelUpdate,panel,[&]{bytes[6]=6;}).empty(),
        "unregistering the chooser never repeats the last grid on Backspace");
    bytes[6]=0;bytes[8]=0;
    check(say(Ffx2Only::PanelUpdate,panel,[]{})==L"Grid One. First help.",
        "first already-active grid observation speaks without a move");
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
    check(say(Ffx2Only::PanelUpdate,dresses,[&]{list[6]=5;}).empty(),"closing Abilities retires the chooser");
    check(say(Ffx2Only::PanelUpdate,dresses,[&]{list[6]=6;}).empty(),
        "unregistering Abilities never repeats Gunner");
    list[6]=1;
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
    put(0x16bdaf8,4u);put(roster+12,0x54000cu);put(0x54000c,uint8_t{3});
    memory[at(Ffx2Only::CharacterNames)+3*40]=encode("Brother");
    check(step([]{})==L"Brother, unavailable","mode 2 rejects character ids from 3 onward");
    check(step([]{}).empty(),"idle unavailable character stays quiet");
    check(step([&]{bytes[0x60]=2;})==L"Paine","an available character loses the unavailable suffix");
    put(0x54000c,uint8_t{0xff});
    check(step([&]{bytes[0x60]=3;}).empty(),"invalid name id never becomes an unavailable row");
    put(0x54000c,uint8_t{3});bytes[0x90]=0;
    check(step([&]{bytes[0x60]=1;}).empty(),"a hidden roster cannot announce");
    bytes[0x90]=1;
    check(step([]{})==L"Rikku","already active roster speaks after reappearing");
    bytes[0x60]=0;bytes[0x84]=0;
    check(step([&]{bytes[0x60]=1;}).empty(),"unqualified selector mode stays silent");
    bytes[0x84]=2;put(at(Ffx2Only::LastMissionFlag),uint8_t{1});
    check(step([&]{bytes[0x60]=2;}).empty(),"Last Mission cannot claim story character selection");
    put(at(Ffx2Only::LastMissionFlag),uint8_t{0});
}

void gridQuestionChecks() {
    const uintptr_t first=address(0x16c9c40),second=address(0x16c9ca0);
    const uintptr_t flags=address(0x9f5fb4),party=address(0x12bdb10);
    put(address(0x12bdb48),3u);
    for(unsigned i=0;i<3;++i) {
        put(party+4*i,0x550000u+4*i);
        put(0x550000u+4*i,static_cast<uint8_t>((i+2)%3));
    }
    memory[MenuText]=kernelTable(0x93,8,{
        {0x108b,{"\x11 uses this grid?",""}},{0x108c,{"\x11 and \x12 use this grid?",""}},
        {0x108d,{"\x11, \x12, and \x13 use this grid?",""}},{0x108e,{"Keep this layout?",""}},
        {0x1092,{"Yes",""}},{0x1093,{"No",""}}});
    // Hold a captured parent row across the complete lifetime of a question.
    setPanel(Ffx2Only::GridListPanel,0,0,7);
    frame(Ffx2Only::GridListSelect,at(Ffx2Only::GridListPanel),[]{});
    const auto parentPacket=packet;
    check(!parentPacket.empty(),"captured underlying dressphere row before modal");
    packet.clear();
    for(unsigned mask:{2u,5u,7u}) {
        auto& panel=memory[first];panel.assign(0x60,0);
        const uint32_t draw=static_cast<uint32_t>(address(0x1f1eb0));
        std::memcpy(panel.data()+0x30,&draw,4);
        const auto accept=address(0x1f3800);
        std::memcpy(panel.data()+0x34,&accept,4);
        for(unsigned i=0;i<3;++i) put(flags+4*i,(mask>>i)&1u);
        utterances.clear();
        say(Ffx2Only::PanelUpdate,first,[&]{panel[5]=1;});
        const wchar_t* prompt=mask==2?L"Yuna uses this grid?":mask==5?L"Paine and Rikku use this grid?":
            L"Paine, Yuna, and Rikku use this grid?";
        check(utterances==std::vector<std::wstring>{prompt,L"Yes"},"question uses flagged party slots in draw order, then Yes");
        utterances.clear();
        check(say(Ffx2Only::PanelUpdate,first,[&]{panel[8]=1;})==L"No" && utterances.size()==1 && interrupted,
            "moving speaks only the newly focused choice");
        check(say(Ffx2Only::PanelUpdate,first,[]{}).empty(),"held question stays quiet");
        check(say(Ffx2Only::PanelUpdate,first,[&]{panel[6]=5;}).empty(),"No closes without stale selection");
        check(say(Ffx2Only::PanelUpdate,first,[&]{panel[6]=6;}).empty(),
            "removal retains activation and No bytes but cannot reopen the prompt");
    }
    utterances.clear();packet=parentPacket;drain();
    check(utterances.empty(),"closing No retires queued speech from the underlying grid row");
    // Both addresses are reused in Equip. A stale draw pointer alone
    // cannot authorize reading a question from another panel.
    auto& reused=memory[first];reused[6]=0;reused[8]=0;
    const auto confirm=address(0x1f3800);
    std::memset(reused.data()+0x34,0,4);
    check(say(Ffx2Only::PanelUpdate,first,[]{}).empty(),"unpaired draw callback cannot claim a reused panel");
    std::memcpy(reused.data()+0x34,&confirm,4);
    const auto missing=at(Ffx2Only::CharacterNames)+80;
    const auto saved=memory[missing];memory[missing].clear();
    check(say(Ffx2Only::PanelUpdate,first,[]{}).empty(),"unready party name cannot produce a bare choice");
    memory[missing]=saved;utterances.clear();
    say(Ffx2Only::PanelUpdate,first,[&]{reused[8]=1;});
    check(utterances==std::vector<std::wstring>{L"Paine, Yuna, and Rikku use this grid?",L"No"},
        "question retries with ready names and current choice, never stale Yes");
    say(Ffx2Only::PanelUpdate,first,[&]{reused[6]=5;});
    // A rapid No can close the native panel before the worker sees the move.
    auto& firstPanel=memory[first];firstPanel[5]=1;firstPanel[6]=0;firstPanel[8]=0;
    say(Ffx2Only::PanelUpdate,first,[]{});
    utterances.clear();
    frame(Ffx2Only::PanelUpdate,first,[&]{firstPanel[8]=1;});
    frame(Ffx2Only::PanelUpdate,first,[&]{firstPanel[6]=5;firstPanel[8]=0;});
    drain();
    check(utterances.empty(),"pending No row retires on close");
    firstPanel[6]=0;
    frame(Ffx2Only::PanelUpdate,first,[]{});
    const auto opening=packet;
    frame(Ffx2Only::PanelUpdate,first,[&]{firstPanel[8]=1;});
    const auto move=packet;
    packet=opening;drain();packet=move;drain();
    check(utterances==std::vector<std::wstring>{L"Paine, Yuna, and Rikku use this grid?",L"No"},
        "a move before preparation preserves the question but drops the superseded Yes");
    firstPanel[8]=2;
    check(say(Ffx2Only::PanelUpdate,first,[]{}).empty(),"unknown choice has no guessed label");
    check(panelSay(Ffx2Only::GridListSelect,Ffx2Only::GridListPanel,0).empty(),
        "an unknown choice cannot uncover the grid behind an active dialog");
    say(Ffx2Only::PanelUpdate,first,[&]{firstPanel[6]=5;});
    auto& panel=memory[second];panel.assign(0x60,0);
    const uint32_t draw=static_cast<uint32_t>(address(0x1f2150));
    std::memcpy(panel.data()+0x30,&draw,4);
    const auto keep=address(0x1f3830);
    std::memcpy(panel.data()+0x34,&keep,4);
    utterances.clear();
    say(Ffx2Only::PanelUpdate,second,[&]{panel[5]=1;});
    check(utterances==std::vector<std::wstring>{L"Keep this layout?",L"Yes"},"layout warning uses the second question");
    check(panelSay(Ffx2Only::GridListSelect,Ffx2Only::GridListPanel,0).empty(),"background dressphere row stays quiet under the layout warning");
    say(Ffx2Only::PanelUpdate,second,[&]{panel[6]=5;});
    check(say(Ffx2Only::PanelUpdate,second,[&]{panel[6]=6;}).empty(),"layout removal cannot reopen the warning");
    check(panelSay(Ffx2Only::GridListSelect,Ffx2Only::GridListPanel,0)==L"Gunner. Ranged attacks.",
        "removed dialogs no longer cover the restored grid list");
}

void gridHelpChecks() {
    const auto node=at(Ffx2Only::GridNodePanel),mode=address(0x9f5fb0),help=at(Ffx2Only::HelpText);
    constexpr uint32_t place=0x570000,switchNodes=0x570100;
    memory[place]=encode("Place dressphere");memory[switchNodes]=encode("Switch dresspheres");
    // Actual 0b 35 button token resolved through the synthetic keyboard binding.
    put(at(Ffx2Only::InputConfig),0x580000u);put(at(Ffx2Only::IconDevice),0u);
    put(at(Ffx2Only::BindingLayout),uint8_t{0});put(0x580000+0x1a4+4*4,7u);
    const uint32_t label=0x580400;
    auto& keys=memory[at(Ffx2Only::KeyNames)];keys.assign(8*4,0);
    std::memcpy(keys.data()+4*7,&label,4);memory[label]={'K',0};
    memory[place].insert(memory[place].begin(),{0x0b,0x35,0x30});
    put(help,place);
    const auto entry=say(Ffx2Only::PanelUpdate,node,[&]{put(mode,uint8_t{3});});
    check(entry==L"K Place dressphere","edit mode speaks current help");
    check(say(Ffx2Only::PanelUpdate,node,[]{}).empty(),"idle node does not repeat help");
    check(say(Ffx2Only::PanelUpdate,node,[&]{put(help,switchNodes);})==L"Switch dresspheres","changed pointer on same node speaks new help");
    check(say(Ffx2Only::PanelUpdate,node,[&]{put(mode,uint8_t{2});}).empty(),"Auto mode leaves node help silent");
    check(say(Ffx2Only::PanelUpdate,node,[&]{put(mode,uint8_t{3});})==L"Switch dresspheres","new edit visit repeats its help");
    utterances.clear();
    frame(Ffx2Only::PanelUpdate,node,[&]{put(help,place);});
    frame(Ffx2Only::PanelUpdate,node,[&]{put(mode,uint8_t{2});});
    drain();
    check(utterances.empty(),"help captured before leaving node editing retires before speech");
    memory[label].clear();
    check(say(Ffx2Only::PanelUpdate,node,[&]{put(mode,uint8_t{3});}).empty(),
        "missing button name cannot produce incomplete control help");
    memory[label]={'K',0};
    check(say(Ffx2Only::PanelUpdate,node,[]{})==L"K Place dressphere",
        "same help pointer retries once the binding is ready");
    utterances.clear();
    say(Ffx2Only::PanelUpdate,node,[&]{put(help,switchNodes);setCursor(Ffx2Only::GridNodePanel,1);});
    check(utterances==std::vector<std::wstring>{L"Empty",L"Switch dresspheres"} && !interrupted,
        "new help follows a simultaneous node change without interrupting it");
    check(nodeSay(0)==L"Gunner","moving with the same help pointer reads only the node");
    const auto currentNode=lastOutput;
    frame(Ffx2Only::PanelUpdate,node,[&]{put(help,place);});
    check(currentNode.ticketSource && currentNode.ticketSource->load()==currentNode.ticket,
        "help changing without movement preserves the current node through output");
    drain();
    // The native dispatcher consumes mode 3 and sets 4 before updating the node.
    auto& panel=memory[node];panel.resize(0x60);panel[5]=0;panel[6]=1;panel[0x1a]=1;
    const auto confirm=address(0x1f34f0);
    std::memcpy(panel.data()+0x34,&confirm,4);
    put(mode,uint8_t{4});put(help,0x1b02305du);
    memory[MenuText]=kernelTable(0x96,8,{{0x1095,{"","\x15 Place dressphere"}},
        {0x1096,{"","\x15 Switch dresspheres, \x14 Remove dressphere, \x16 Done"}}});
    put(0x580000+0x1a4+4*5,5u);put(0x580000+0x1a4+4*6,6u);
    for(unsigned i=5;i<=7;++i) {
        const auto key=label+16*i;
        std::memcpy(keys.data()+4*i,&key,4);
        memory[key]={static_cast<uint8_t>(i==5?'X':i==6?'V':'C'),0};
    }
    utterances.clear();
    say(Ffx2Only::PanelUpdate,node,[&]{panel[5]=1;panel[8]=1;});
    check(utterances.size()==2 && utterances[0].find(L"Empty")!=std::wstring::npos &&
        utterances[1]==L"C Switch dresspheres, V Remove dressphere, X Done" && !interrupted,
        "native Rearrange activation speaks the selected node then all three bound controls");
    check(nodeSay(0)==L"Gunner","moving after Rearrange does not repeat controls");
    check(say(Ffx2Only::PanelUpdate,node,[&]{panel[0x1a]=0;})==L"C Place dressphere",
        "native placement uses the other help record even with the same global pointer");
    check(say(Ffx2Only::PanelUpdate,node,[&]{panel[6]=6;panel[8]=1;}).empty(),
        "removed node panel cannot speak stale help or selection");
}
