#include "fixture_runtime.hpp"
// Real pedestal session and per-frame walker. Only copied worker handbacks,
// native API boundaries, input devices and speech sinks are synthetic.
#define FFX_PEDESTAL_WALK_INTEGRATION
#define main pedestalComponentFixtureEntry
#include "pedestal_fixture.cpp"
#undef main
#include "../field_controls.hpp"
#include "../navigation_intents.hpp"
#include "../text_plan.hpp"
namespace ffx {
uint64_t autoWalkClock() {return pedestalTestClock;}
std::array<unsigned,4> movementKeys() {return {0xc8,0xcb,0xd0,0xcd};}
bool swimmingGoalActive(const NativeRouteTarget&) {return false;}
void resetNavAudio() {}
namespace nav {bool settlePanelScripts() {return true;} void invalidateNavigationIntents() {}}
const char* faceNavigationTargetReason(const NativeRouteTarget& target) {return faceNavigationTarget(target)?nullptr:"unavailable";}
FieldControlsSnapshot fieldControlsForSource(unsigned,uintptr_t) {return {};}
FieldControlsClassification classifyFieldControls(const FieldControlsSnapshot&) {return FieldControlsClassification::Blocking;}
// Starts stay silent. Use the walk fixture's sink to check actual stop reasons.
#include "auto_walk_text_plan.inc"
}
namespace {
std::vector<std::string> inputDiagnostics,approachDiagnostics;
Entity beginTrace(Point player) {
    stopAutoWalk();legValid=false;delayRoute=false;
    auto target=setup(2,6,{.222,-10.005,144.104});values[0x0c00005a]=2;
    for(const auto actor:{read<uintptr_t>(worker(6)+0x9c),playerActor()}) {
        write<float>(actor+0x5c,3.5f);write<float>(actor+0x64,3.5f);
    }
    position(playerActor(),player);refreshTargetZone(target,worker(6),1);armPedestal(target,true);
    OwnedNavTarget copied;check(captureOwnedNavTarget(target,copied),"trace copied native target");
    integrationLeg={{9.112,-10.006,138.140},{.222,-10.008,133.398},{.222,-10.005,136.854},copied.native,generation(),false};
    legValid=true;startAutoWalk(false);delayRoute=true;
    return target;
}
unsigned tick() {
    pedestalTestClock+=17;updateAutoWalk();frame(0);
    pad::State input;autoWalkController(input);
    return (input.ly>0?1:0)|(input.ly<0?4:0)|(input.lx>0?8:0)|(input.lx<0?2:0);
}
unsigned pushes() {unsigned count=0;for(const auto& text:spoken) if(text.find(L"Pushing pedestal ")==0) ++count;return count;}
void inputTraceChecks() {
    beginTrace({5,-10.008,133.4});inputDiagnostics.clear();
    const auto camera=base+0x1700000;write<uintptr_t>(address(0x1f11430),camera);
    write<float>(camera+0x50,10);write<float>(camera+0x58,21);
    write<float>(camera+0x66c,10);write<float>(camera+0x674,20);
    logCaptureHandler.store([](const LogCapture& packet) noexcept {
        if(std::strstr(packet.format.data(),"pedestal input:") && packet.formatter) {
            char text[1024]{};packet.formatter(packet,text,sizeof(text));inputDiagnostics.emplace_back(text);
        }
    });
    for(unsigned i=0;i<30;++i) {
        pedestalTestClock+=33;updateAutoWalk();frame(0);
        std::array<uint8_t,256> keys{};autoWalkKeyboard(keys.data());
        pad::State pad;autoWalkController(pad);
    }
    check(inputDiagnostics.size()>5 && inputDiagnostics.size()<=20,"both emitters share the twenty-lines-per-second trace bound");
    uint64_t previous=0;
    for(const auto& line:inputDiagnostics) {
        unsigned long long time=0,dt=0,age=0;
        check(sscanf_s(line.c_str(),"pedestal input: t %llu dt %llu age %llu",&time,&dt,&age)==3 &&
            (dt==33 || (!previous && dt==0)) && age==0 && (!previous || time-previous>=50),"trace carries frame time and command age at emission");
        check(line.find("player 5.000 133.400")!=std::string::npos && line.find("target ")!=std::string::npos &&
            line.find("world ")!=std::string::npos && line.find("stick ")!=std::string::npos &&
            line.find("keys ")!=std::string::npos && line.find("yaw 0.00000 native-yaw 0.00000")!=std::string::npos,
            "trace contains pose, steering target, world command, actual axes/keys and both camera yaws");
        previous=time;
    }
    const auto count=inputDiagnostics.size();
    integrationLeg.target.pushControl=0;pedestalTestClock+=100;updateAutoWalk();
    pad::State pad;autoWalkController(pad);
    check(inputDiagnostics.size()==count,"ordinary routes do not emit pedestal input traces");
    logCaptureHandler.store(nullptr);write<uintptr_t>(address(0x1f11430),0);
    cancelPedestal();frame(0);stopAutoWalk();delayRoute=false;
}
void precisionLifecycleChecks() {
    beginTrace({5,-10.008,133.4});
    pad::State input;autoWalkController(input);
    check(!input.lx && !input.ly,"push start stays neutral before the first native input event");
    for(unsigned i=0;i<20 && !input.lx;++i) {tick();input={};autoWalkController(input);}
    check(input.lx<0 && !input.ly,"precision emits the first west pulse after draining");
    fixtureForward={1,0,0};tick();input={};autoWalkController(input);
    check(!input.lx && !input.ly,"camera turn cancels a cached pulse in the same native update");
    for(unsigned i=0;i<9;++i) {
        tick();input={};autoWalkController(input);
        check(!input.lx && !input.ly,"camera turn drains native input before the replacement direction");
    }
    tick();input={};autoWalkController(input);
    check(!input.lx && input.ly<0,"replacement pulse uses the new camera basis");
    autoWalkPlayerInput(VK_RIGHT);tick();
    check(!autoWalkActive() && spoken.size()==1 && spoken.back()==L"Auto walk stopped: player input",
        "manual movement cancels a precision pulse immediately and owns one reason");
    cancelPedestal();frame(0);stopAutoWalk();fixtureForward={0,0,1};
    beginTrace({5,-10.008,133.4});input={};autoWalkController(input);
    check(!input.lx && !input.ly,"rapid restart cannot reuse the previous pulse");
    cancelPedestal();frame(0);stopAutoWalk();delayRoute=false;
}
unsigned readRampInput(bool keyboardDevice) {
    if(keyboardDevice) {
        std::array<uint8_t,256> keys{};autoWalkKeyboard(keys.data());
        return (keys[0xc8]?1:0)|(keys[0xcb]?2:0)|(keys[0xd0]?4:0)|(keys[0xcd]?8:0);
    }
    pad::State state;autoWalkController(state);
    return (state.ly>0?1:0)|(state.lx<0?2:0)|(state.ly<0?4:0)|(state.lx>0?8:0);
}
// Installed native 82D180: independent 0..256 directional ramps change by
// 32 per field frame; magnitude below 48 is idle. Device publication adds
// one keyboard frame or two controller frames before the ramp consumes input.
Point advanceRamp(std::array<unsigned,3>& pending,std::array<double,4>& ramps,unsigned bits,unsigned frameIndex,
    unsigned latency,unsigned initial,double speed,unsigned frameMs) {
    pending[frameIndex%pending.size()]=bits;
    const unsigned consumed=frameIndex>=latency?pending[(frameIndex-latency)%pending.size()]:initial;
    for(unsigned i=0;i<ramps.size();++i) ramps[i]=std::clamp(ramps[i]+(consumed&(1u<<i)?32:-32),0.0,256.0);
    const auto x=ramps[3]-ramps[1],z=ramps[0]-ramps[2],length=std::hypot(x,z);
    const auto magnitude=length<48?0:std::min(256.0,length)/256;
    auto p=playerPosition();
    if(length) {
        const auto step=magnitude*speed*frameMs/1000;
        p.x+=(z*fixtureForward.x+x*fixtureForward.z)/length*step;
        p.z+=(z*fixtureForward.z-x*fixtureForward.x)/length*step;
    }
    position(playerActor(),p);
    return p;
}
// W30 paths skirt W6 in opposite directions. Replay the two logged
// starting poses and ring waypoints with the same native directional ramps.
void recessDetours() {
    const Point center{-20.096,-10,-30.467},recess{-42.998,-10,-19.394};
    const Point south[]={{-11.91,-10,-34.89},{-10.68,-10,-35.56},{-10.21,-10,-34.56},
        {-12.53,-10,-38.04},{-16,-10,-40.36},{-20.1,-10,-41.17},{-24.19,-10,-40.36},{-27.67,-10,-38.04}};
    const Point north[]={{-14,-10,-27.03},{-10.77,-10,-25.21},{-10.21,-10,-26.37},
        {-16,-10,-20.58},{-20.1,-10,-19.76},{-24.19,-10,-20.58},{-27.67,-10,-22.9},{-29.99,-10,-26.37}};
    static_assert(_countof(south)==_countof(north));
    unsigned contacts=0,stalls=0;
    for(const auto path:{south,north}) for(const auto latency:{1u,2u})
    for(const auto yaw:{0.,.392699081698724,1.178097245096172,2.042035224833366,3.543018381548489,5.515240436302081}) {
        stopAutoWalk();setup(2,6,center);position(playerActor(),path[0]);fixtureForward={std::sin(yaw),0,std::cos(yaw)};
        Entity target;target.worker=30;target.name=L"Side-wall storage recess 1";target.position=recess;
        target.zone.valid=target.zone.talk=true;target.zone.center=recess;
        Entity body;body.pushControl=2;body.zone.valid=true;body.zone.center=center;body.zone.contactRadius=7;
        avoidContactPedestals(target,{body});
        OwnedNavTarget copied;check(captureOwnedNavTarget(target,copied) && copied.native.zone.contactObstacle,"ordinary recess walk carries the pedestal keep-out");
        integrationLeg={path[0],path[1],recess,copied.native,generation(),false};legValid=true;startAutoWalk(false);
        std::array<unsigned,3> pending{};std::array<double,4> ramps{};
        // The rounded north start is 6.998 units from the body.
        // Match the planner's allowance for an outward first segment.
        double clearance=distanceXZ(playerPosition(),center);
        unsigned next=1;
        for(unsigned n=0;n<450 && next<_countof(south);++n) {
            pedestalTestClock+=33;updateAutoWalk();frame(0);
            if(!autoWalkActive()) break;
            const auto bits=readRampInput(latency==1);
            const auto pose=advanceRamp(pending,ramps,bits,n,latency,0,50,33);
            const auto distance=distanceXZ(pose,center);
            if(distance<=7 && distance<clearance) {
                if(!contacts) std::fprintf(stderr,"FAIL: %s delay %u yaw %.3f leg %u frame %u pose %.2f %.2f\n",path==south?"south":"north",latency,yaw,next,n,pose.x,pose.z);
                ++contacts;break;
            }
            clearance=distance;
            if(distanceXZ(pose,path[next])<=1 && ++next<_countof(south)) {
                integrationLeg.start=path[next-1];integrationLeg.goal=path[next];
            }
        }
        if(next<_countof(south)) ++stalls;
    }
    stopAutoWalk();legValid=false;fixtureForward={0,0,1};
    if(contacts || stalls) std::fprintf(stderr,"FAIL: contacts %u incomplete %u\n",contacts,stalls);
    check(!contacts,"Kilika recess detours must clear the live pedestal before the touch callback");
    check(!stalls,"Kilika recess detours must advance beyond the pedestal");
    std::puts("PASS: 24 Kilika recess detours, both approaches, six camera headings and two input latencies");
}
void rampApproach(double speed,unsigned frameMs,unsigned latency,bool keyboardDevice,double heading,bool warm) {
    fixtureForward={std::sin(heading),0,std::cos(heading)};
    beginTrace({5.332,-10.008,133.688});
    integrationLeg.start={9.112,-10.008,138.140};
    integrationLeg.goal={.222,-10.008,132.854};
    std::array<unsigned,3> pending{};std::array<double,4> ramps{};
    // Begin on the positive-X side with momentum continuing the live lateral
    // stride away from the waypoint, rather than an unrelated inward collision.
    constexpr unsigned octants[]={1,9,8,12,4,6,2,3};
    const auto east=octants[(static_cast<int>(std::round(std::atan2(fixtureForward.z,fixtureForward.x)*4/3.14159265358979323846))+8)&7];
    if(warm) {pending.fill(east);for(unsigned i=0;i<ramps.size();++i) if(east&(1u<<i)) ramps[i]=256;}
    bool touched=false;
    const auto began=pedestalTestClock;
    for(unsigned frameIndex=0;frameIndex<30000/frameMs && !touched;++frameIndex) {
        pedestalTestClock+=frameMs;updateAutoWalk();frame(0);
        check(autoWalkActive(),"native ramp approach stays active until contact");
        const auto bits=readRampInput(keyboardDevice);
        if(!frameIndex) check(!bits,"near-waypoint steering releases inherited movement before correcting direction");
        const auto p=advanceRamp(pending,ramps,bits,frameIndex,latency,warm?east:0,speed,frameMs);
        if(distanceXZ(p,{.222,-10.005,144.104})<=7) {
            if(!capturePedestalNavigationState().contact || std::abs(p.x-.222)>1.5 || p.z>=144.104)
                std::fprintf(stderr,"unsafe ramp case speed=%.1f ms=%u latency=%u keyboard=%d yaw=%.3f frame=%u p=%.3f,%.3f bits=%x\n",
                    speed,frameMs,latency,keyboardDevice,heading,frameIndex,p.x,p.z,bits);
            check(capturePedestalNavigationState().contact,"ramped movement stages before native contact");
            check(std::abs(p.x-.222)<=1.5 && p.z<144.104,"ramped movement contacts only the centred south side");
            touched=true;
        }
    }
    if(!touched) std::fprintf(stderr,"ramp case speed=%.1f ms=%u latency=%u keyboard=%d yaw=%.3f\n",speed,frameMs,latency,keyboardDevice,heading);
    check(touched && pedestalTestClock-began<30000,"native directional ramps converge within the whole approach deadline");
    check(pushes()==1 && spoken.size()==1,"ramped approach retains exactly one push announcement");
    cancelPedestal();frame(0);stopAutoWalk();delayRoute=false;fixtureForward={0,0,1};
}
void replay(const Point* samples,unsigned count) {
    beginTrace(samples[0]);bool released=false,north=false;
    const auto requests=routeRequests;
    approachDiagnostics.clear();
    logCaptureHandler.store([](const LogCapture& packet) noexcept {
        if((std::strstr(packet.format.data(),"pedestal approach:") || std::strstr(packet.format.data(),"pedestal approach geometry:")) && packet.formatter) {
            char text[1024]{};packet.formatter(packet,text,sizeof(text));approachDiagnostics.emplace_back(text);
        }
    });
    // Logged observations are one second apart. The native tick still runs
    // every 17 ms, while the worker leg deliberately stays at the old waypoint.
    for(unsigned i=1;i<count;++i) for(unsigned frameIndex=1;frameIndex<=59;++frameIndex) {
        const double t=frameIndex/59.0;
        position(playerActor(),{samples[i-1].x+(samples[i].x-samples[i-1].x)*t,-10.008,
            samples[i-1].z+(samples[i].z-samples[i-1].z)*t});
        const auto bits=tick();released|=!bits;north|=bits==1;
    }
    check(released,"trace releases the sideways stride between worker observations");
    check(routeRequests==requests,"radial entry advances without a worker route request");
    logCaptureHandler.store(nullptr);
    check(approachDiagnostics.size()>=2,"trace retains bounded approach diagnostics");
    for(size_t i=0;i+1<approachDiagnostics.size();i+=2) {
        const auto at=approachDiagnostics[i].find(", distance ");double distance=0;
        double x=0,y=0,z=0,px=0,py=0,pz=0,gx=0,gy=0,gz=0;
        check(at!=std::string::npos && sscanf_s(approachDiagnostics[i].c_str()+at,", distance %lf",&distance)==1 &&
            sscanf_s(approachDiagnostics[i+1].c_str(),"pedestal approach geometry: player %lf %lf %lf, pedestal %lf %lf %lf, waypoint %lf %lf %lf",
                &x,&y,&z,&px,&py,&pz,&gx,&gy,&gz)==9 && std::abs(distance-std::hypot(x-gx,z-gz))<.002,
            "logged progress distance measures the displayed effective steering target");
    }
    // After replaying the failed movement, let the actual output drive a
    // 10 units/second plant. The stale worker cannot decide the handoff.
    for(unsigned i=0;i<1200 && !capturePedestalNavigationState().contact;++i) {
        const auto bits=tick();const auto p=playerPosition();
        north|=bits==1;
        const double x=(bits&8?1.0:0)-(bits&2?1.0:0),z=(bits&1?1.0:0)-(bits&4?1.0:0);
        const double scale=x && z?.7071067811865476:1;
        position(playerActor(),{p.x+x*.17*scale,p.y,p.z+z*.17*scale});
    }
    check(capturePedestalNavigationState().contact && pushes()==1 && spoken.size()==1,"trace reaches contact phase once without duplicate speech despite frozen worker observations");
    check(north,"released approach recovers along the north staging axis");
    pad::State input;autoWalkController(input);
    check(!input.lx && !input.ly,"staging handoff releases movement in the same native tick");
    const auto before=playerPosition();
    for(unsigned i=0;i<12 && !input.ly;++i) {tick();autoWalkController(input);}
    check(input.ly>0 && !input.lx,"owned north contact input follows bounded native momentum drain");
    // An inward leg follows the native pose within the 0.9-unit centre
    // band. Steering across it would reintroduce lateral oscillation.
    Point goal;check(autoWalkSteeringGoal(goal) && std::abs(goal.x-before.x)<.001 &&
        std::abs(goal.x-.222)<=.9 && goal.z>before.z,
        "progress exposes the same north contact target used by the walker");
    position(playerActor(),{.222,-10.005,137.2});disable(6,4,0x274b);
    check((read<uint16_t>(address(0xf27080))&0xf000)==0x1000 && pushes()==1 && spoken.size()==1,
        "native south contact retains the original north push and one announcement");
    check(pedestalOwnsWalkStop(integrationLeg.target,"cancelled") && !pedestalOwnsWalkStop(integrationLeg.target,"player input"),
        "the native push takes over movement without cancelling the player command");
    restore();cancelPedestal();frame(0);stopAutoWalk();delayRoute=false;
}
}
void bevelleStartFixture() {
    // Round 48c 13:44:08.508. The selected route passed qualification,
    // armed W13, then returned pending-observation=1 on the start read.
    const auto start=[] {
        stopAutoWalk();
        auto target=setup(7,13,{-20.26033,-460.016,-36.25044});
        target.name=L"Rail pedestal";target.id=20639;
        write<uint8_t>(read<uintptr_t>(worker(39)),2);
        position(worker(39)+0x54c,{-30.253,-459.998,-44.302});
        position(worker(39)+0x57c,{-9.742,-459.998,-44.302});
        position(playerActor(),{-20.255,-459.998,-217.67});
        refreshTargetZone(target,worker(13),1);armPedestal(target,true);
        OwnedNavTarget copied;
        check(captureOwnedNavTarget(target,copied) && pedestalAssistanceActive(),"Bevelle entrance armed for Backslash");
        integrationLeg={playerPosition(),target.zone.center,target.zone.center,copied.native,generation(),false};
        legValid=true;const auto approved=integrationLeg;
        integrationLeg.pendingObservation=true;startAutoWalk(approved,true);
        check(!autoWalkActive() && spoken.empty(),"pending Bevelle start neither refuses nor drives");
    };
    start();
    const auto requests=routeRequests;
    check(!tick() && !tick() && routeRequests==requests && spoken.empty(),
        "the armed approach cannot request a second route or move during a held start");
    integrationLeg.pendingObservation=false;
    check(tick()==1 && autoWalkActive() && pedestalAssistanceActive() && spoken.size()==1 &&
        spoken.front()==L"Auto walking to Rail pedestal","one Backslash starts north on the first complete observation");
    check(tick()==1 && spoken.size()==1 && routeRequests==requests,"no second start or announcement");
    start();
    for(unsigned i=0;i<8;++i) check(!tick(),"an unresolved start stays still");
    check(!pedestalAssistanceActive() && spoken.size()==1 && spoken.front().find(L"Auto walk unavailable")==0,
        "the eighth unresolved update disarms Bevelle and explains the refusal once");
    integrationLeg.pendingObservation=false;
    check(!tick() && !autoWalkActive() && spoken.size()==1,"an expired entrance cannot restart");
    start();
    autoWalkPlayerInput(VK_LEFT);integrationLeg.pendingObservation=false;
    check(!tick() && !autoWalkActive() && !pedestalAssistanceActive(),"manual input cancels both owners before the next observation");
    start();
    ++integrationLeg.target.id;integrationLeg.pendingObservation=false;
    check(!tick() && !autoWalkActive() && !pedestalAssistanceActive(),"a replaced leg never inherits entrance consent");
    start();
    integrationLeg.pendingCollision=true;
    check(!tick() && !autoWalkActive() && !pedestalAssistanceActive(),"changed collision facts disarm even during publication");
    start();
    ++epoch;integrationLeg.pendingObservation=false;
    check(!tick() && !autoWalkActive() && !pedestalAssistanceActive(),"a new map cannot inherit the pending entrance");
    start();
    cancelPedestal();integrationLeg.pendingObservation=false;
    check(!tick() && !autoWalkActive(),"a retired entrance cannot resume an unassisted walk");
    start();
    check(toggleAutoWalkOff(),"Backslash cancels the held entrance");
    integrationLeg.pendingObservation=false;
    check(!tick() && !autoWalkActive() && !pedestalAssistanceActive() && spoken.size()==1 &&
        spoken.front()==L"Auto walk stopped: cancelled","no late walk or duplicate after cancellation");
    std::puts("PASS: Bevelle pending entrance, one press, no competing approach, expiry, replacement and cancellation.");
}

void macalaniaStartFixture() {
    auto target=setup(4,1,{34,39.994,12});
    values[0x0c0000c6]=4;values[0x0c000096]=4;values[0x0c000097]=4;
    position(playerActor(),{-.699,.105,-149.253});ready(target);
    OwnedNavTarget copied;check(captureOwnedNavTarget(target,copied),"Macalania first push captured");
    integrationLeg={playerPosition(),{-10.921,-1.729,-117.914},{34,39.994,3.8},copied.native,generation(),false};
    legValid=true;
    // Without a qualified route an armed push must still be disarmed.
    // The approved path below survives an overlapping steering poll.
    check(pedestalAssistanceActive(),"Macalania assistance armed before walk start");
    integrationLeg.pendingObservation=true;startAutoWalk();
    check(spoken.size()==1 && !pedestalAssistanceActive(),"first rejected start gives a reason and disarms in the same update");
    for(unsigned i=0;i<2100;++i) {pedestalTestClock+=33;updateAutoWalk();frame(0);}
    check(!autoWalkActive() && !pedestalAssistanceActive() && !toggleAutoWalkOff() && spoken.size()==1 &&
        spoken.front().find(L"Auto walk unavailable") == 0,"pending first route releases assistance and explains the refusal once");
    integrationLeg.pendingObservation=false;ready(target);spoken.clear();
    const auto approved=integrationLeg;
    integrationLeg.pendingObservation=true;startAutoWalk(approved,true);
    pad::State input;autoWalkController(input);
    check(autoWalkActive() && pedestalAssistanceActive() && !input.lx && !input.ly && spoken.size()==1,
        "an approved Macalania start keeps consent without steering on pending data");
    integrationLeg.pendingObservation=false;updateAutoWalk();autoWalkController(input);
    check(autoWalkActive() && (input.lx || input.ly) && spoken.size()==1 && spoken.front()==L"Auto walking to Pedestal",
        "the next Backslash can immediately start the same six-point route");
    stopAutoWalk();cancelPedestal();frame(0);
}

void exitControlFixtures() {
    // Both transfer orders can reach Common 005E before a route sample
    // crosses the line. Kilika W37 then runs a 60-frame event before loading.
    struct Exit {unsigned worker,pc;Point a,b;};
    constexpr Exit exits[]={
        {24,32193,{-42.480,-63.931,-346.341},{7.636,-63.931,-361.865}},
        {33,47832,{792.423,-39.998,914.540},{777.424,-39.998,811.983}},
        {37,61041,{-22.097,-11.996,297.225},{18,-11.996,297.579}}
    };
    for(const auto& exit:exits) for(bool unrelated:{false,true}) {
        const auto workerId=exit.worker;
        setup(2,6,{});
        // The log has no last pose. Model an approach normal to each
        // archived line, three units along it from the route's center.
        const double length=distanceXZ(exit.a,exit.b);
        const double dx=(exit.b.x-exit.a.x)/length,dz=(exit.b.z-exit.a.z)/length;
        const auto pose=[&](double along,double across) {
            return Point{(exit.a.x+exit.b.x)/2+dx*along-dz*across,exit.a.y,(exit.a.z+exit.b.z)/2+dz*along+dx*across};
        };
        position(playerActor(),pose(3,unrelated?-40:-2));
        integrationLeg={};auto& leg=integrationLeg;
        leg.epoch=generation();leg.goal=leg.final=pose(0,1);
        leg.target.worker=workerId;leg.target.fieldExit=true;
        auto& zone=leg.target.zone;zone.valid=zone.crossing=true;
        zone.shape=2;zone.center=exit.a;zone.end=exit.b;zone.height=10;
        write<uint16_t>(script.controller+0xc,96);
        write<uint8_t>(read<uintptr_t>(worker(workerId)),2);
        legValid=true;startAutoWalk(false);
        check(autoWalkActive(),"field exit approach starts");
        position(playerActor(),pose(3,unrelated?-39:-.5));updateAutoWalk();
        check(autoWalkActive() && spoken.empty(),"walk remains active before native takeover");
        disable(unrelated?10:workerId,4,exit.pc,workerId==37);
        check(!autoWalkActive(),"native exit callback releases movement before the map request");
        if(workerId==37 || unrelated) for(unsigned i=0;i<61;++i) {
            pedestalTestClock+=33;updateAutoWalk();frame(0);
            check(spoken.size()==unsigned(unrelated),"the next update resolves a real interruption exactly once");
        }
        Event request;dispatch(0x46fed0,true,request);updateAutoWalk();
        check(unrelated?spoken.size()==1 && spoken.front()==L"Auto walk stopped: player control disabled":spoken.empty(),
            "only the selected exit callback or same-update map request owns control loss");
        restore();frame(0);
    }
}

int main() {
    base=reinterpret_cast<uintptr_t>(VirtualAlloc(nullptr,0x2100000,MEM_COMMIT|MEM_RESERVE,PAGE_READWRITE));
    check(base!=0,"isolated trace memory");installPedestal();installAutoWalk();
    recessDetours();
    bevelleStartFixture();
    macalaniaStartFixture();
    exitControlFixtures();
    const Point at{.2215,-10,144.1042};
    setup(2,6,at);values[0x0c00005a]=2;position(playerActor(),{at.x-5.4,at.y,at.z+1});
    const Point goal{at.x,at.y,at.z+10};
    integrationLeg={playerPosition(),goal,goal,{},generation(),false};integrationLeg.target.worker=6;
    legValid=true;startAutoWalk(false);frame(0);
    for(unsigned touch=1;touch<=3;++touch) {
        check(autoWalkActive() && spoken.empty(),"a recoverable pedestal touch resumes without a stop or a second start");
        strayTouch();check(!autoWalkActive(),"contact immediately releases the walk");
        restore();frame(0);strayReturn();frame(0);
    }
    check(!autoWalkActive() && spoken.size()==1 && spoken.front()==L"Auto walk stopped: pedestal touched",
        "the pedestal alone explains its third contact without a cancellation or control-loss cue");
    // A resume that meets a route publication in flight cannot be held: the
    // stop is spoken in this update, so no walk may start after it.
    spoken.clear();startAutoWalk(false);frame(0);
    check(autoWalkActive() && spoken.empty(),"a new player walk starts after the third contact");
    strayTouch();restore();frame(0);
    integrationLeg.pendingObservation=true;strayReturn();frame(0);
    check(!autoWalkActive() && spoken.size()==1 && spoken.front()==L"Auto walk stopped: pedestal touched",
        "a resume that meets a pending leg stops with the pedestal reason");
    integrationLeg.pendingObservation=false;
    for(unsigned i=0;i<12;++i) {pedestalTestClock+=33;updateAutoWalk();frame(0);}
    check(!autoWalkActive() && spoken.size()==1,"a resume refused on a pending leg never starts a walk later");
    startAutoWalk(false);frame(0);strayTouch();restore();frame(0);strayReturn();frame(0);
    check(autoWalkActive() && spoken.size()==1,"the next player walk still resumes after a touch");
    stopAutoWalk();frame(0);spoken.clear();
    for(const auto warm:{false,true})
    for(const auto heading:{0.0,.392699081698724,1.178097245096172,2.042035224833366,3.543018381548489,5.515240436302081})
    for(const auto speed:{10.0,50.0}) for(const auto frameMs:{17u,33u}) for(const auto keyboardDevice:{false,true})
        rampApproach(speed,frameMs,keyboardDevice?1:2,keyboardDevice,heading,warm);
    inputTraceChecks();precisionLifecycleChecks();
    beginTrace({5,-10.008,133.4});
    check(autoWalkActive() && pedestalAssistanceActive(),"selection starts during an assisted pedestal approach");
    nav::cancelNavigationCommand();frame(0);tick();
    check(!autoWalkActive() && !pedestalAssistanceActive() && !legValid && spoken.empty(),
        "browsing retires pedestal assistance without a cancellation cue or restart");
    beginTrace({5,-10.008,133.4});disable(6,4,0x274b,false);restore();frame(0);
    check(!autoWalkActive() && spoken.size()==1 && spoken.front()==L"Auto walk stopped: player control disabled",
        "an unrelated takeover during a pedestal approach still belongs to Auto walk");
    const Point pass[]={{5.285,-10.007,134.055},{-4.449,-10.008,133.456},{-7.682,-10.008,132.661}};
    const Point oscillation[]={{-5.647,-10.008,133.881},{5.822,-10.008,133.467},
        {-5.549,-10.008,133.774},{5.914,-10.008,133.590}};
    replay(pass,_countof(pass));replay(oscillation,_countof(oscillation));
    beginTrace({-7.682,-10.008,132.661});
    check(pedestalOwnsWalkStop(integrationLeg.target,"pedestal stopped before handoff") &&
        pedestalOwnsWalkStop(integrationLeg.target,"pedestal waypoint replan") &&
        !pedestalOwnsWalkStop(integrationLeg.target,"cancelled") && !pedestalOwnsWalkStop(integrationLeg.target,"player input"),
        "only internal retries belong to the approach before native contact");
    auto other=integrationLeg.target;++other.worker;
    check(!pedestalOwnsWalkStop(other,"pedestal waypoint replan"),"a different worker cannot claim the stop");
    const auto requests=routeRequests;delayRoute=false;
    for(unsigned i=0;i<120;++i) tick();
    check(routeRequests>requests,"a player stopped before handoff replans within two seconds");
    check(spoken.empty(),"stationary staging recovery stays silent");
    cancelPedestal();frame(0);stopAutoWalk();
    beginTrace({5,-10.008,133.4});integrationLeg.goal={5,-10.008,133.4};
    const auto missedRequests=routeRequests;
    for(unsigned i=0;i<18;++i) tick();
    check(routeRequests>missedRequests && !autoWalkActive(),"missed nonradial waypoint queues a replan within 306 ms");
    check(spoken.empty(),"missed-waypoint recovery stays silent");
    check(toggleAutoWalkOff(),"Backslash can cancel pedestal assistance between approach legs");
    cancelPedestal();frame(0);
    check(!pedestalAssistanceActive() && spoken.size()==1 && spoken.front()==L"Auto walk stopped: cancelled",
        "cancelling a pending pedestal approach speaks exactly one reason");
    cancelPedestal();frame(0);stopAutoWalk();delayRoute=false;
    std::puts("PASS: 96 cold/warm native-ramp approach cases, six camera headings, keyboard/pad latency, 10/50u/s, bounded input trace, live-trace recovery and single speech");
}
