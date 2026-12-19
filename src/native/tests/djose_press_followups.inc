// The round 45 input edges are known. The missing movement callbacks,
// request and refusal flag are three alternative explanations for silence.
template<class Held,class Move>
void djosePressReplays(unsigned actors,const Held& held,const Move& move) {
    constexpr unsigned Left=0x8000,Down=0x4000,Right=0x2000,Up=0x1000;
    const auto position=[&](float x,float z) {
        set<float>(actors+0xc,x);set<float>(actors+0x14,z);
    };
    const auto releaseLeft=[&] {
        held(0);position(0,0);held(Left);move(0,0,-1.902f);held(0);
        return said.size();
    };
    const auto oneCue=[](size_t start) {
        return said.size()==start+1 && said.back().first==L"Movement blocked" && !said.back().second;
    };
    enum class Idle {NoCall,NoRequest,NoFlag};
    for(auto idle:{Idle::NoCall,Idle::NoRequest,Idle::NoFlag}) {
        const auto still=[&](unsigned bits,int frames,float x=0,float z=0) {
            if(idle==Idle::NoFlag) set<unsigned>(actors+0x194,0);
            for(int i=0;i<frames;++i) {
                held(bits);
                if(idle==Idle::NoCall) position(x,z);
                else move(x,z,idle==Idle::NoRequest?0.f:-1.902f);
            }
            if(idle==Idle::NoFlag) set<unsigned>(actors+0x194,0x200);
        };
        // Temple, lines 461-471. A long first hold and two silent pushes.
        held(0);position(0,0);auto before=said.size();
        held(Left);move(0,.019f,-1.902f,.019f);
        held(Left);move(0,.032f,-1.902f,.019f);
        for(int i=0;i<150;++i) {held(Left);move(0,.032f,-1.902f,.019f);}
        check(oneCue(before),"Temple first hold speaks once across 152 refused updates");
        for(int frames:{93,183}) {
            held(0);before=said.size();still(Left,3,0,.032f);
            check(said.size()==before,"Temple re-press leaves three input frames for travel");
            still(Left,1,0,.032f);
            check(oneCue(before),"Temple re-press speaks on input frame four");
            still(Left,frames-4,0,.032f);
            check(oneCue(before),"Temple re-press stays at one cue for the entire hold");
        }

        // Courtyard, lines 612-619. Approach the ledge on a different axis.
        held(0);position(0,0);before=said.size();
        for(int i=1;i<=76;++i) {held(Down);move(0,-i*1.902f,0,-1.902f);}
        const float z=-76*1.902f,x=-100*1.902f;
        for(int i=1;i<=100;++i) {held(Left);move(-i*1.902f,z,-1.902f,-.002f);}
        check(said.size()==before,"courtyard free approach stays quiet");
        held(Left);move(x,z+.005f,-1.902f,-.002f);
        held(Left);move(x,z+.018f,-1.902f,-.002f);
        check(oneCue(before),"courtyard ledge speaks once on contact");
        for(int i=0;i<72;++i) held(0);
        before=said.size();still(Left,93,x,z+.018f);
        check(oneCue(before),"courtyard ledge renews once after 72 released frames");

        for(int delay:{0,2}) {
            before=releaseLeft();still(Left,delay);
            for(int i=1;i<=8;++i) {held(Left);move(-i*1.902f,0,-1.902f);}
            check(said.size()==before,"a free re-press can start immediately or after two idle updates");
        }
        before=releaseLeft();
        for(int i=1;i<=3;++i) {held(Right);move(i,0,1);}
        held(0);still(Left,10,3);
        check(said.size()==before,"releasing Right elsewhere cannot relocate the Left contact");
        move(3,0);move(3,0);
        check(oneCue(before),"a new native refusal away from the release pose speaks once");
        before=releaseLeft();still(Right,1);held(0);still(Left,10);
        check(oneCue(before),"a stationary Right tap preserves the Left release pose");
        before=releaseLeft();still(Up,10);
        check(said.size()==before,"a different direction at rest still requires a refusal");
        before=releaseLeft();still(Left,4);
        check(oneCue(before),"a stationary press renews contact before the next movement call");
        for(int i=0;i<30;++i) {held(Left);move(0,0);}
        check(oneCue(before),"later refusals cannot repeat a stationary press cue");
        before=releaseLeft();held(Left);move(0,0);
        check(oneCue(before),"a first-frame refusal speaks immediately");
        still(Left,9);
        check(oneCue(before),"a first-frame refusal disarms the stationary press");

        const auto controller=read<uintptr_t>(address(0xf26ae8));
        const auto control=read<uint8_t>(controller);
        before=releaseLeft();fixtureWalking=true;still(Left,10);fixtureWalking=false;
        check(said.size()==before,"Auto walk owns a stationary press");
        before=releaseLeft();fixturePedestalDriving=true;still(Left,10);fixturePedestalDriving=false;
        check(said.size()==before,"pedestal movement owns a stationary press");
        before=releaseLeft();scene=4;still(Left,10);scene=0;
        check(said.size()==before,"menus suppress a stationary press");
        before=releaseLeft();write<uint8_t>(controller,0);still(Left,10);write<uint8_t>(controller,control);
        check(said.size()==before,"disabled field control suppresses a stationary press");
        before=releaseLeft();
        for(int i=0;i<90;++i) still(Left,1,i%2?0.f:.045f);
        check(oneCue(before),"alternating ledge jitter stays within the press tolerance");
    }

    // Lines 473-480. Model the unlogged first diagonal update as free
    // travel below the fold cutoff. The next two corrections total .051.
    auto before=releaseLeft();
    for(int i=0;i<78;++i) held(Left);
    check(oneCue(before),"the 78-frame press renews Left before the first roll");
    before=said.size();
    held(Up|Left);move(0,.06f,-1.7f,-.8f);
    held(Up|Left);move(.015f,.06f,-1.736f,-.778f);
    held(Up|Left);move(.037f,.062f,-1.812f,-.578f);
    check(oneCue(before),"the first roll speaks at the refused diagonal");
    held(Up);move(.066f,.064f,-1.881f,-.281f);
    for(int i=0;i<120;++i) {held(Up);move(.066f,.064f,-1.881f,-.281f);}
    check(oneCue(before),"lifting Left on frame three folds into the Up turn");

    // Lines 484-495. Model the two unlogged corrections at .027 each
    // to reproduce the logged displacement of -.072, -.112 from contact.
    before=said.size();
    held(Up|Left);move(.029f,.064f,-1.353f,1.337f);
    held(Up|Left);move(.029f,.032f,-1.504f,1.165f);
    held(Up|Left);move(.018f,.007f,-1.6f,1);
    held(Up|Left);move(.007f,-.018f,-1.8f,.6f);
    check(oneCue(before),"the return roll speaks at its first refused diagonal");
    held(Left);move(-.043f,-.018f,-1.87f,.3f);
    held(Left);move(-.043f,-.048f,-1.889f,.225f);
    for(int i=0;i<120;++i) {held(Left);move(-.043f,-.048f,-1.900f,-.089f);}
    check(oneCue(before),"lifting Up on frame four folds even when the next refusal comes later");

    // Lines 497-519 and both sides of the digital lift boundary.
    for(int frames:{33,8,9}) {
        releaseLeft();held(Left);move(0,0);before=said.size();
        for(int i=0;i<frames;++i) {held(Left|Up);move(0,0,-1,1);}
        check(oneCue(before),"a held diagonal speaks once before the lift");
        held(Up);move(0,0,0,1);move(0,0,0,1);
        check(said.size()==before+(frames==8?1:2),"a lift folds at eight frames and speaks at nine or 33");
    }
}
