// hiku2900 entry 2 at +0x3b and entries 4/5 at 0x130d6/0x1337e.
// Replay the literal push and show operation against the real handler listener.
void liftChecks() {
    using namespace ffx;
    constexpr unsigned show=0x3350a0;
    const auto listener=hooks.find(show);
    expect(listener!=hooks.end() && listener->second.before,"Celsius sprite-show reader installed");
    if(listener==hooks.end() || !listener->second.before) return;
    logCaptureHandler.store(+[](const LogCapture& capture) noexcept {
        if(std::strstr(capture.format.data(),"elevator open")) ++liftLogs;
    });
    image();macroImage();spoken.clear();interruptions.clear();
    constexpr uintptr_t worker=0x31000000,chunk=0x32000000,args=0x33000000;
    memory[worker].resize(0x30);memory[chunk].resize(0x500);memory[args].resize(0x68);
    put<uintptr_t>(worker,0,chunk+0x200);put<uintptr_t>(worker,4,chunk);put<uint16_t>(worker,0x2e,21);
    put<unsigned>(chunk,0,84310);put<unsigned>(chunk,0xc,0x100);put<uint16_t>(chunk,0x34,56);
    put<unsigned>(chunk,0x38+21*4,0x200);put<unsigned>(chunk,0x22c,0x300);memory[chunk][0x200]=4;
    std::memcpy(memory[chunk].data()+0x100,"hiku2900",9);
    const auto showLiteral=[&](std::array<uint8_t,6> code) {
        expect(code[0]==0xae && code[3]==0xd8 && code[4]==0x0f && code[5]==0x80,"push literal then 800f");
        put<unsigned>(args,0,1);put<unsigned>(args,4,code[1]+256u*code[2]);memory[args][0x54]=1;
        Event event;event.args[0]=worker;event.args[2]=args;event.epoch=epoch;
        listener->second.before(event);
        expect(memory[args][0]==1,"native argument stack left intact");
    };
    const std::array<uint8_t,6> setup={0xae,0,0,0xd8,0x0f,0x80},deck={0xae,0x0b,0,0xd8,0x0f,0x80},
        cabin={0xae,0x0d,0,0xd8,0x0f,0x80},engine={0xae,0x0c,0,0xd8,0x0f,0x80},cancel={0xae,0x0e,0,0xd8,0x0f,0x80};
    const std::string glyphs=" .:,'ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789!?-()/&";
    memory[Charset].assign(glyphs.begin(),glyphs.end());
    for(unsigned i=0;i<118;++i) memory[Charset].insert(memory[Charset].end(),{0xc3,0xa9});
    memory[Base+0x9ffce0].assign(4,0);
    auto& bank=memory[BankTable];bank.assign(214*4,0);put<uint16_t>(BankTable,0,214*4);
    unsigned id=210;
    for(const std::string floor:{"Deck","Bridge","Cabin","Engine Room"}) {
        put<uint16_t>(BankTable,id++*4,static_cast<uint16_t>(bank.size()));
        for(char c:"Celsius - "+floor) bank.push_back(static_cast<uint8_t>(0x30+glyphs.find(c)));
        bank.push_back(0);
    }
    setSetting(Setting::MenuIndex,1);
    using Clock=std::chrono::steady_clock;
    const auto start=Clock::now();
    showLiteral(setup);showLiteral(deck);
    const auto copied=Clock::now();drain();
    const auto prepared=Clock::now();
    const auto milliseconds=[](auto span){return std::chrono::duration<double,std::milli>(span).count();};
    std::printf("Lift cold open (ms): capture %.3f, through prepared speech %.3f\n",
        milliseconds(copied-start),milliseconds(prepared-start));
    showLiteral(deck);drain();
    showLiteral(cabin);drain();showLiteral(engine);drain();showLiteral(cancel);drain();
    expect(spoken==std::vector<std::wstring>({L"Deck, 1 of 4",L"Cabin, 2 of 4",L"Engine Room, 3 of 4",L"Cancel, 4 of 4"}),
        "Bridge full menu opens, moves, cancels and ignores redraw");
    spoken.clear();showLiteral(setup);showLiteral(cabin);drain();showLiteral(engine);drain();showLiteral(cancel);drain();
    showLiteral(setup);showLiteral(cabin);drain();
    expect(spoken==std::vector<std::wstring>({L"Cabin, 1 of 3",L"Engine Room, 2 of 3",L"Cancel, 3 of 3",L"Cabin, 1 of 3"}),
        "short menu excludes Deck and reopening speaks first row again");
    expect(liftLogs==3,"one diagnostic per open");
    spoken.clear();memory[chunk][0x100]='x';showLiteral(setup);showLiteral(deck);drain();
    expect(spoken.empty() && liftLogs==3,"unknown script ignored");
    memory[chunk][0x100]='h';put<uint16_t>(worker,0x2e,20);showLiteral(setup);showLiteral(deck);drain();
    expect(spoken.empty(),"other worker in a known room stays silent");
    put<uint16_t>(worker,0x2e,40);put<unsigned>(chunk,0x38+40*4,0x200);
    put<unsigned>(chunk,0,80679);put<uint16_t>(chunk,0x34,68);
    std::memcpy(memory[chunk].data()+0x100,"hiku3000",9);
    showLiteral(setup);showLiteral(cancel);drain();showLiteral(engine);drain();showLiteral(cabin);drain();
    expect(spoken==std::vector<std::wstring>({L"Bridge, 1 of 3",L"Engine Room, 2 of 3",L"Cancel, 3 of 3"}),
        "Cabin short loop starts on marker e and cancels on d");
    setSetting(Setting::MenuIndex,0);spoken.clear();
    const auto burst=Clock::now();
    showLiteral(setup);showLiteral(deck);showLiteral(cancel);showLiteral(engine);showLiteral(cabin);
    const auto queued=Clock::now();drain();
    expect(spoken==std::vector<std::wstring>({L"Deck",L"Bridge",L"Engine Room",L"Cancel"}),
        "rapid full Cabin loop with menu indexing off");
    std::printf("Lift warm open and three moves (ms): capture %.3f, through last prepared speech %.3f\n",
        milliseconds(queued-burst),milliseconds(Clock::now()-burst));
    spoken.clear();showLiteral(setup);showLiteral(deck);++epoch;drain();
    expect(spoken.empty(),"map generation retires queued floor");
    logCaptureHandler.store(nullptr);
}
