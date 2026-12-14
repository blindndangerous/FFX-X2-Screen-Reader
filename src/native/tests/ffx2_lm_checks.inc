namespace lmFixture {
using K=Ffx2Only;
void install() {
    uint8_t floor[]={0xb8,0,0,0,0,0x99};
    const uint32_t relocated=static_cast<uint32_t>(ptr(0x9f2638));
    std::memcpy(floor+1,&relocated,4);
    const uint8_t battle[]={0x55,0x8b,0xec,0x83,0xec,0x58},level[]={0x55,0x8b,0xec,0x83,0xec,0x24};
    std::memcpy(reinterpret_cast<void*>(ptr(0x1b85f0)),floor,sizeof floor);
    std::memcpy(reinterpret_cast<void*>(ptr(0x1fb010)),battle,sizeof battle);
    check(!installFfx2LastMission(),"incomplete signatures refuse LM readers");
    std::memcpy(reinterpret_cast<void*>(ptr(0x1feac0)),level,sizeof level);
    check(installFfx2LastMission(),"install relocated dungeon hooks");
}
void drain() {
    if(packet.empty()) return;
    auto bytes=std::move(packet);packet.clear();
    owner=false;receivers.at(packetDomain)(header,bytes);owner=true;
}
template<class Fn> void call(K key,Fn native) {
    packet.clear();spoken.clear();Event e{};e.epoch=epoch;
    const auto site=sites.at(ffx2HookId(ffx2Rva(key)));
    if(site.before) site.before(e);
    native();
    if(site.after) site.after(e);
    drain();
}
uintptr_t table(unsigned type,unsigned first,unsigned last,unsigned stride) {
    const auto p=ptr(0x940000+type*0x2000);
    put(ptr(0x9f6388)+4*type,p);
    const uint32_t tableHeader[]={1,0,0,first,last,stride,(last-first+1)*stride,32};
    std::memcpy(reinterpret_cast<void*>(p),tableHeader,sizeof tableHeader);return p+32;
}
void floors(uintptr_t root) {
    auto floor=table(8,1,80,2);
    for(unsigned i=0;i<80;++i) {put(floor+i*2,uint16_t(i*2));put(floor+160+i*2,uint8_t(0x31+i%26));}
    const std::string alphabet=" ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789!?,/:.()-@_";
    auto font=alphabet;
    for(unsigned i=0;i<118;++i) font+="\xc3\xa9";
    std::memcpy(reinterpret_cast<void*>(ptr(0x930000)),font.data(),font.size());put(target(K::Charset),ptr(0x930000));
    put(ptr(0x9f2638),root);put(ptr(0xa49740),2u);
    call(K::LmFloorWrite,[]{});check(spoken.empty(),"main game ignores dungeon hooks");
    put(ptr(0x9c5570),uint8_t{1});
    for(unsigned i=1;i<=80;++i) {
        put(ptr(0xa49740),2*i);call(K::LmFloorWrite,[]{});
        check(spoken==std::wstring(1,wchar_t(L'A'+(i-1)%26)),"whole floor comes from its loaded record");
    }
    call(K::LmFloorWrite,[]{});check(spoken.empty(),"repeated setter is silent");
    put(ptr(0xa49740),3u);call(K::LmFloorWrite,[]{});check(spoken.empty(),"unmapped half floor is silent");
    put(ptr(0xa49740),162u);call(K::LmFloorWrite,[]{});check(spoken.empty(),"unbound floor number stays silent");
    put(ptr(0xa49740),2u);navigationCaptureAllowed=false;call(K::LmFloorWrite,[]{});
    navigationCaptureAllowed=true;call(K::LmFloorWrite,[]{});
    check(spoken==L"A","refused floor capture is retried");
}
void commands() {
    const auto cmd=table(3,19,19,0x44);
    const unsigned fields[]={LmCommandName,LmCommandSecondLabel,LmCommandHelp};
    for(unsigned i=0;i<3;++i) {
        put(cmd+i*8,uint16_t(i*2));put(cmd+0x44+i*2,uint8_t(0x31+i));
    }
    uint8_t out[4]{};
    for(unsigned i=0;i<3;++i) {
        check(captureFfx2LmText(0x3013,fields[i],out,sizeof out)==2 && out[0]==0x31+i,
            "command ID 19 has distinct name, second label and help");
        check(!captureFfx2LmText(0x3014,fields[i],out,sizeof out) && !captureFfx2LmText(0xb013,fields[i],out,sizeof out),
            "absent record and unknown type do not fall back");
    }
    check(!captureFfx2LmText(0x3013,2,out,sizeof out),"an unknown command parameter is not text");
    put(cmd-16,20u);
    check(!captureFfx2LmText(0x3013,0,out,sizeof out),"one record cannot cover a two-record range");
    put(cmd-16,19u);
    put(cmd-4,0u);
    check(!captureFfx2LmText(0x3013,0,out,sizeof out),"a record overlapping the header is invalid");
}
void browse(unsigned key,bool shift=false) {
    packet.clear();spoken.clear();speechCalls.clear();keys.at(key)(shift);drain();
    pumpLmBrowserName();drain();
}
void browser(uintptr_t root) {
    const auto item=table(2,0x24,0x24,8),monster=table(1,1,1,8);
    put(item+8,uint8_t{0x31});put(monster+8,uint8_t{0x32});
    const auto obj=[&](unsigned slot,unsigned id,int x,int z,bool explored) {
        const auto entry=root+0x7770+slot*0x40;
        put(entry+0x26,uint16_t(id));put(entry+0x20,int16_t(x));put(entry+0x24,int16_t(z));
        if(x>=0 && x<64 && z>=0 && z<64) put(root+0x50e0+x*64+z,uint8_t(explored));
    };
    obj(0,1,2,2,true);obj(1,0x1001,5,6,true);obj(127,0x2024,2,3,true);
    obj(2,0x2024,1,0,false);obj(3,0x1001,-1,1,true);
    check(guards.at(VK_OEM_3)() && guards.at(VK_OEM_6)() && guards.at('P')() && !guards.at(VK_OEM_5)(),
        "only the browser keys activate in the dungeon");
    browse(VK_OEM_3);headingAndRow(L"2 All",L"A, 1.0 steps unknown","explored destinations nearest first, including last slot");
    browse(VK_OEM_6);oneSpeech(L"B, 5.0 steps unknown, 2 of 2","next dungeon object");
    browse('P');oneSpeech(L"B: 5.0 steps unknown","distance uses grid units");
    browse(VK_OEM_4);oneSpeech(L"A, 1.0 steps unknown, 1 of 2","previous dungeon object");
    keys.at('P')(false);drain();speechCalls.clear();
    obj(127,0x2024,2,5,true);pumpLmBrowserName();drain();
    oneSpeech(L"A: 3.0 steps unknown","selected distance uses the latest visible position");
    keys.at('P')(false);drain();speechCalls.clear();
    obj(127,0x2024,2,6,false);pumpLmBrowserName();drain();
    check(speechCalls.empty(),"movement into an unexplored cell before name capture retires the row");
    obj(127,0x2024,2,3,true);
    put(ptr(0x9f6388)+8,uintptr_t{0});
    browse('P');check(speechCalls.empty(),"an unresolved ID cannot produce a guessed category row");
    put(ptr(0x9f6388)+8,item-32);
    obj(4,0x7001,2,3,true);obj(5,0xa001,2,3,true);
    browse(VK_OEM_3);headingAndRow(L"2 All",L"A, 1.0 steps unknown","unproven trap reveal and other-object names stay silent");
    obj(4,0,0,0,false);obj(5,0,0,0,false);
    keys.at('P')(false);drain();speechCalls.clear();
    navigationCaptureAllowed=false;pumpLmBrowserName();drain();
    navigationCaptureAllowed=true;pumpLmBrowserName();drain();
    oneSpeech(L"A: 1.0 steps unknown","a refused name packet is retried on the next tick");
    keys.at('P')(false);drain();speechCalls.clear();
    put(ptr(0xa49740),4u);call(K::LmFloorWrite,[]{});
    speechCalls.clear();pumpLmBrowserName();drain();
    check(speechCalls.empty(),"the new floor retires an outstanding label");
    browse(VK_OEM_6,true);check(spoken==L"category: Exit, 0","same category cycle as field browser");
    browse(VK_OEM_4,true);
    for(unsigned i=1;i<128;++i) obj(i,0x2024,int(i%64),int(i/64),true);
    for(unsigned pass=0;pass<2;++pass) {
        const auto start=std::chrono::steady_clock::now();
        browse(VK_OEM_3);
        check(speechCalls.size()==2 && speechCalls[0].text==L"127 All","busy floor yields all populated slots");
        std::printf("LM 127 objects %s key through first named row %.3f ms (synchronous fixture owners)\n",
            pass?"warm":"cold",std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-start).count());
    }
    // Each key advances selection even when the next native name pump hasn't run.
    for(unsigned i=0;i<3;++i) {keys.at(VK_OEM_6)(false);drain();}
    speechCalls.clear();pumpLmBrowserName();drain();
    check(speechCalls.size()==1 && spoken.find(L"4 of 127")!=spoken.npos,"rapid navigation speaks the latest selected row");
}
void vitals(uintptr_t root) {
    const auto node=ptr(0x970000),player=node+0x100;
    put(ptr(0x16caa48),node);put(node,player);put(node+8,0x1001u);
    put(player+4,17u);put(player+8,2u);put(player+0x10,5);put(player+0x14,50);put(player+0x18,60);
    call(K::LmBattle,[&]{put(player+0x14,19);});check(spoken==L"HP 19/60","post-attack HP from first player node");
    call(K::LmBattle,[]{});check(spoken.empty(),"unchanged HP silent");
    call(K::LmBattle,[&]{put(player+0x14,50);});check(spoken==L"HP 50/60","healing updates current HP");
    call(K::LmBattle,[&]{put(player+0x14,19);put(player+4,18u);});check(spoken.empty(),"replaced UID has no comparable HP");
    call(K::LmLevel,[&]{put(player+0x10,6);});check(spoken==L"Level 6","post-level change");
    call(K::LmLevel,[&]{put(player+0x10,7);put(player+0x18,61);});check(spoken==L"Level 7. HP 19/61","max HP and level change together");
    const auto stats=sites.at(ffx2HookId(ffx2Rva(K::LmBattle)));
    Event outer{},inner{};outer.epoch=inner.epoch=epoch;
    speechCalls.clear();packet.clear();stats.before(outer);stats.before(inner);put(player+0x14,11);
    stats.after(inner);drain();stats.after(outer);drain();
    check(speechCalls.size()==1 && spoken==L"HP 11/61","nested hooks speak one final HP change");
    speechCalls.clear();stats.before(outer);put(player+0x10,8);stats.before(inner);put(player+0x14,17);
    stats.after(inner);drain();stats.after(outer);drain();
    check(speechCalls.size()==2 && speechCalls.front().text==L"HP 17/61" && spoken==L"Level 8",
        "a nested HP announcement cannot swallow an outer level change");
    call(K::LmBattle,[&]{put(player+0x14,10);put(ptr(0x9f2638),uintptr_t{0});});
    check(spoken.empty(),"leaving a dungeon during battle retires the HP update");
    put(ptr(0x9f2638),root);
    put(node,node);call(K::LmBattle,[&]{put(player+0x14,0);});check(spoken.empty(),"cyclic list fails closed");
    put(node,uintptr_t{0xfffffff0});call(K::LmBattle,[]{});check(spoken.empty(),"wrapped next pointer is rejected");
    put(ptr(0x9f2638),uintptr_t{0});check(!lmBrowserAvailable(),"outside dungeon keys pass through");
    check(!guards.at('P')() && !guards.at(VK_OEM_3)(),"dungeon keys pass through outside a dungeon");
    put(ptr(0x9c5570),uint8_t{0});
}
void run() {
    install();
    logCaptureHandler=[](const LogCapture& p) noexcept {
        check(!owner,"dungeon diagnostics belong to preparation");
        char text[512];p.formatter(p,text,sizeof text);logged=text;
    };
    const auto root=ptr(0x910000);
    floors(root);commands();browser(root);vitals(root);
    logCaptureHandler=nullptr;
}
}
