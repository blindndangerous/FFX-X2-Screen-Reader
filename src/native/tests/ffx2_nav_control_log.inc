// The native callback owns only a bounded packet; formatting happens after it returns.
void controlStopLogs() {
    using namespace ffx;
    using namespace x2nav;
    static LogCapture captured;
    static unsigned captures=0;
    const auto axes=target(Ffx2Only::FieldAxes),ctrl=target(Ffx2Only::FieldController);
    const auto reset=[&] {
        cancelWalk();std::fill(memory.begin(),memory.end(),uint8_t{});sceneData();
        ++epoch;automatic=true;focused=true;Pose pose;check(fieldPose(pose),"control log pose");
        observeFieldTick(&pose,epoch);requestWalk();spoken.clear();captures=0;put(axes,uint16_t{0x8080});
    };
    const auto verify=[&](const char* detail) {
        check(captures==1,"field control stop captures one owned log packet");
        owner=false;char text[1024];captured.formatter(captured,text,sizeof text);owner=true;
        check(std::strstr(text,"FFX-2 auto walk stop:") && std::strstr(text,detail),"field control log names the failed condition and values");
        check(spoken==L"Auto walk stopped. Field control changed." && read<uint16_t>(axes)==0x8080,
            "diagnostics preserve stop speech and neutral input");
    };
    logCaptureHandler=[](const LogCapture& p) noexcept {captured=p;++captures;};
    reset();observeFieldTick(nullptr,epoch);verify("observeFieldTick field=pose old=1 new=0");
    observeFieldTick(nullptr,epoch);check(captures==1,"idle field observations do not repeat stop logs");
    reset();Pose pose;check(fieldPose(pose),"room-change pose");++pose.room;
    observeFieldTick(&pose,epoch);verify("observeFieldTick field=room old=185 new=186");
    reset();Event event;event.epoch=epoch;focused=false;sampleWalkAxis(event);
    verify("sampleWalkAxis field=gameFocused old=1 new=0");
    reset();event.epoch=epoch;put(target(Ffx2Only::FieldAngleOverride),uint8_t{1});sampleWalkAxis(event);
    verify("sampleWalkAxis field=angle override old=0 new=1");
    reset();event.epoch=epoch;put(target(Ffx2Only::FieldAngleOffset),.5f);sampleWalkAxis(event);
    verify("sampleWalkAxis field=angle offset old=0 new=0.5");
    reset();event.epoch=epoch;put(ctrl+0x1a,uint16_t{7});sampleWalkAxis(event);
    verify("sampleWalkAxis field=fieldPose old=1 new=0");
    check(captured.count<=LogArgumentLimit,"control diagnostic fits bounded logger");
    owner=false;char text[1024];captured.formatter(captured,text,sizeof text);owner=true;
    check(std::strstr(text,"controller-state=3 controller-flags=7"),"failed pose retains raw controller values");
    logCaptureHandler=nullptr;cancelWalk();automatic=false;
}
