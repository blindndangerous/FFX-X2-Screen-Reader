// Synthetic English glyphs with the field selector, colour and speaker
// controls used by hiku2900 messages 6/7 and hiku3000 messages 106/108/114.
void celsiusChoices() {
    image();macroImage();
    auto& font=memory[Charset];font.clear();
    for(unsigned c=32;c<160;++c) {
        if(c=='\'') font.insert(font.end(),{0xe2,0x80,0x99});
        else font.push_back(static_cast<uint8_t>(c<127?c:'x'));
    }
    font.push_back(0);
    const auto append=[](std::vector<uint8_t>& out,const char* text) {
        for(;*text;++text) out.push_back(static_cast<uint8_t>(*text-32+0x30));
    };
    put<uint32_t>(Bank,0x18,BankTable);
    auto& bank=memory[BankTable];bank.assign(80*4,0);put<uint16_t>(BankTable,0,80*4);
    put<uint16_t>(BankTable,0x32*4,80*4);append(bank,"Shinra");bank.push_back(0);
    put<uint16_t>(BankTable,0x4f*4,static_cast<uint16_t>(bank.size()));append(bank,"Barkeep");bank.push_back(0);
    const auto menu=[&](std::initializer_list<const char*> items) {
        auto& page=memory[Text];page={9,0x30,3};
        uint8_t marker=0x30;
        for(const char* item:items) {
            if(marker!=0x30) page.push_back(3);
            page.insert(page.end(),{0x10,marker++});
            if(*item=='@') {page.insert(page.end(),{0x19,0x62});++item;}
            const bool colour=*item=='!';
            if(colour) {page.insert(page.end(),{0x0a,0x71});++item;}
            append(page,item);
            if(colour) page.insert(page.end(),{0x0a,0x41});
        }
        page.push_back(0);
        spoken.clear();interruptions.clear();
        memory[Window][0x146]=1;memory[Window][0x148]=0;put<uint16_t>(Window,0x144,1);
        invoke(Open,0);invoke(Ready,Window);drain();
        invoke(Choice,0);drain();
    };
    const auto focus=[](uint8_t row) {memory[Window][0x148]=row;invoke(Choice,0);};
    menu({"!Creature Creator!","@'s Guide to Everything","Treasure Spheres","@'s Bestiary","@'s Dossiers","Done"});
    for(uint8_t row=1;row<=5;++row) {focus(row);drain();}
    expect(spoken==std::vector<std::wstring>({L"Creature Creator!",L"Shinra\u2019s Guide to Everything",
        L"Treasure Spheres",L"Shinra\u2019s Bestiary",L"Shinra\u2019s Dossiers",L"Done"}) &&
        interruptions==std::vector<bool>({false,true,true,true,true,true}),"Shinra menu speaks only the focused choice");
    menu({"The Battle Beginner's House","Using Garment Grids","Learning New Abilities",
        "Glossary of Spira","Creature Creator Tutorial","Done"});
    focus(1);focus(2);drain();
    expect(spoken==std::vector<std::wstring>({L"The Battle Beginner\u2019s House",L"Learning New Abilities"}),
        "rapid guide moves retire the superseded choice");
    menu({"The Gullstore","Rest","Nothing, thanks."});
    focus(1);drain();focus(2);drain();
    expect(spoken==std::vector<std::wstring>({L"The Gullstore",L"Rest",L"Nothing, thanks."}),
        "Barkeep offers Rest between shop and exit");
    menu({"The Gullstore","Rest","Pet Shop","Nothing, thanks."});
    focus(2);drain();focus(1);drain();
    expect(spoken==std::vector<std::wstring>({L"The Gullstore",L"Pet Shop",L"Rest"}),"expanded Cabin menu follows live rows");
    memory[Window][0x146]=0;memory[Text]={0x19,0x7f,3};
    append(memory[Text],"Shleep tight.");memory[Text].push_back(0);
    invoke(Open,0);invoke(Ready,Window);memory[Text].clear();drain();
    expect(spoken.size()==4 && spoken.back()==L"Barkeep: Shleep tight.","Rest reads only the captured reply");
}
