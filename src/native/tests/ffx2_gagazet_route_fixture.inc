// One local-0 player and one optional line. The floor packets come from the installed VBF.
void ruinsScene(bool interior,uint16_t face,uint32_t flags,bool path=false) {
    using K=Ffx2Only;
    const auto ctrl=target(K::FieldController),w=ptr(Workers),c=ptr(Chunk),vars=ptr(0x490000);
    put(ctrl+0x1c,w);put(ctrl+0x2c,vars);put(ctrl+0xc,uint16_t{1});
    put(ctrl+0x14,uint16_t{0});put(ctrl+0x18,uint16_t{0});
    put(vars+0xa00,uint16_t{700});put(vars+0x99,flags);
    put(target(K::FieldSave),static_cast<uint16_t>(path?207:interior?210:179));
    put(c,path?11433u:interior?11916u:96297u);put(c+0x34,static_cast<uint16_t>(path?21:interior?50:107));
    put(c+0x38,0x280u);put(c+0x280,uint16_t{1});put(c+0x288,uint16_t{20});
    std::memcpy(reinterpret_cast<void*>(c+0x200),path?"mtgz1700":interior?"mtgz1400":"mtgz1200",9);
    put(w,c+0x280);put(w+4,c);put(w+0x2e,uint16_t{0});put(w+0x9c,ptr(Actors));
    put(ptr(Actors)+0x838,face);
    put(target(K::FloorCount),path?204:interior?3031:1492);
    put(ptr(Root)+0x38,static_cast<int16_t>(path?204:interior?3031:1492));
    put(ptr(Root)+0xa,static_cast<int16_t>(path?157:interior?1828:1264));
    put(target(K::FloorScale),path?43.984036f:interior?35.572144f:39.060284f);
    put(target(K::InputConfig),ptr(0x440000));put(ptr(0x440000)+0x1a4+5*4,51u);
    put(target(K::KeyNames)+51*4,ptr(0x441000));put(ptr(0x441000),'Z');
}
void ruinsLandings() {
    using namespace x2nav;
    Targets targets{};
    Pose pose{};
    const auto scan=[&](uint16_t face,uint32_t flags) {
        ruinsScene(false,face,flags);
        check(fieldPose(pose) && fieldTargets(pose,targets),"capture player with retired tutorial line");
        owner=false;auto rows=fieldEntities(pose,targets);owner=true;
        return rows;
    };
    auto rows=scan(1348,1);
    check(rows.size()==1 && rows[0].name==L"Jump point. Hold Z on approach","tutorial dismissal still guides first jump");
    const auto before=targets.rows[0];
    check(currentTarget(pose,before),"guide remains current on same ledge");
    rows=scan(549,1);
    check(rows.size()==1 && rows[0].name==L"Climb point. Hold Z on approach" && !currentTarget(pose,before),
        "jump landing retires only jump and retains climb after popup");
    targets.rows[1]=targets.rows[0];targets.rows[1].kind=5;targets.rows[1].local=60;
    targets.rows[1].entry=2;targets.rows[1].worker=1;targets.count=2;
    owner=false;rows=fieldEntities(pose,targets);owner=true;
    check(rows.size()==1 && rows[0].name==L"Climb point. Hold Z on approach",
        "an enabled later tutorial cannot preempt the current physical move");
    rows=scan(473,1);
    check(rows.size()==1 && rows[0].name==L"Drop point. Approach without holding Z","retain drop after popup");
    rows=scan(482,1);
    check(rows.size()==1 && rows[0].name==L"Gap jump. Hold Z on approach","chest ledge advances to gap jump");
    check(scan(65535,1).empty() && scan(1492,1).empty(),"invalid or missing face cannot guess a ledge");
    check(scan(267,1).empty(),"no Base route before elevator");
    check(scan(1204,15).empty(),"no invented eastern crossing when line 64 is disabled");
    check(scan(983,0x562ff).empty(),"no invented summit path when exit 52 is disabled");
    check(scan(267,15).size()==1,"Base route after elevator");
    put(ptr(0x490000)+0xa00,uint16_t{1501});
    check(fieldTargets(pose,targets) && fieldEntities(pose,targets).empty(),"later chapter cannot inherit mission guidance");
    ruinsScene(false,267,15);put(target(Ffx2Only::FieldController)+0x2c,uintptr_t{0});
    check(fieldTargets(pose,targets) && fieldEntities(pose,targets).empty(),"missing flag bank fails closed");
    ruinsScene(false,267,15);put(ptr(Chunk),96296u);
    check(fieldTargets(pose,targets) && fieldEntities(pose,targets).empty(),"different script cannot inherit a floor");
    ruinsScene(false,267,15);put(target(Ffx2Only::FloorCount),9);
    check(fieldTargets(pose,targets) && fieldEntities(pose,targets).empty(),"different floor fails closed");
    put(target(Ffx2Only::InputConfig),uintptr_t{0});put(ptr(Actors)+0x838,int16_t{0});
    sceneData();
}

void replayRuins(const char* filename) {
    using namespace x2nav;
    std::ifstream file(filename,std::ios::binary);
    const auto take=[&](void* dest,size_t bytes) {
        file.read(static_cast<char*>(dest),bytes);check(file.good(),"complete mission replay packet");
    };
    uint32_t faces,vertices,count;
    float scale;
    take(&faces,4);take(&vertices,4);take(&scale,4);take(&count,4);
    const bool interior=faces==3031,path=faces==204;
    check((path?vertices==157:interior?vertices==1828:faces==1492 && vertices==1264) && count>0 && count<160,"mission mesh identity");
    const auto tri=ptr(0x500000),vtx=ptr(0x600000),data=ptr(Root)+0x30;
    put(data+0xc,tri);put(ptr(Root)+0x18,vtx);put(target(Ffx2Only::FloorTriangles),tri);
    put(target(Ffx2Only::FloorVertices),vtx);
    take(reinterpret_cast<void*>(tri),16*faces);take(reinterpret_cast<void*>(vtx),8*vertices);
    double cold[3]{},warm[3]{};
    for(unsigned i=0;i<count;++i) {
        uint16_t face,local,kind,isExit;
        uint32_t flags;float coordinates[9];char expected[96]{};
        take(&face,2);take(&local,2);take(&kind,2);take(&isExit,2);take(&flags,4);
        take(coordinates,sizeof coordinates);take(expected,sizeof expected);
        check(expected[0] && !expected[95] && face<faces,"bounded mission replay case");
        ruinsScene(interior,face,flags,path);put(target(Ffx2Only::FloorScale),scale);
        std::memcpy(reinterpret_cast<void*>(ptr(Actors)+0xc),coordinates,12);
        if(local) {
            const auto c=ptr(Chunk),line=ptr(Workers)+0xb98,ctrl=target(Ffx2Only::FieldController);
            put(ctrl+0xc,uint16_t{2});put(ctrl+(kind==5?0x18:0x14),uint16_t{1});
            put(c+0x38+4*local,0x2c0u);put(c+0x2c0,kind);put(c+0x2c8,uint16_t{8});
            put(line,c+0x2c0);put(line+4,c);put(line+0x2e,local);
            put(line+0x34,uint16_t{0x80});put(line+0xab,uint8_t{0x10});
            const auto geometry=line+(kind==5?0x284:0x558);
            put(geometry+0x28,uint16_t{0xffff});put(geometry+0x1c,5.f);
            std::memcpy(reinterpret_cast<void*>(geometry),coordinates+3,12);
            std::memcpy(reinterpret_cast<void*>(geometry+0x30),coordinates+6,12);
        }
        std::printf("Face %u, flags %06x, %s. ",face,flags,expected);std::fflush(stdout);
        Event e;e.epoch=epoch;sites.at(ffx2HookId(ffx2Rva(Ffx2Only::FieldMovement))).after(e);
        const std::wstring name(expected,expected+std::strlen(expected));
        const auto measure=[&](unsigned key,unsigned slot) {
            const auto start=std::chrono::steady_clock::now();
            command(key);
            const auto elapsed=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-start).count();
            auto& worst=(i?warm:cold)[slot];
            if(elapsed>worst) worst=elapsed;
        };
        measure(VK_OEM_3,0);
        headingAndRow(L"1 All",(name+L",").c_str(),"one visible mission approach");
        measure('P',1);check(spoken.find(name+L": ")==0,"distance retains the same approach");
        measure(VK_OEM_5,2);std::printf("%ls\n",spoken.c_str());
        check(spoken.find(name+L". ")==0,"connected approach on installed mesh");
        Pose pose{};Targets rows{};
        check(fieldPose(pose) && fieldTargets(pose,rows),"recapture route");
        owner=false;const auto entities=fieldEntities(pose,rows);owner=true;
        check(entities.size()==1 && entities.front().category==(isExit?L"Exit":L"Event"),"correct route category");
    }
    std::printf("Ruins %u faces, list/P/route ms through owned speech, immediate worker drain. "
        "First %.3f/%.3f/%.3f, subsequent max %.3f/%.3f/%.3f.\n",
        faces,cold[0],cold[1],cold[2],warm[0],warm[1],warm[2]);
}
