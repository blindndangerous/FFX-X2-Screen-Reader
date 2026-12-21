// Native interpreter/contact callbacks, included by the sole session owner.
// The disable sites where the original contact push takes control:
// Besaid w7 entry 4 and Kilika w6 entry 4.
bool contactPushSite(unsigned control,unsigned at) {
    if(control==1) return at==0x12ab || at==0x139b || at==0x13c7 || at==0x13e1 || at==0x13ed;
    return control==2 && at==0x274b;
}
bool producer(uintptr_t worker,unsigned local,unsigned entry) {
    return worker && read<uintptr_t>(worker+4)==active.script.chunk && read<uint16_t>(worker+0x2e,0xffff)==local &&
        read<uint16_t>(read<uintptr_t>(worker+0x90)+8,0xffff)==entry;
}
bool ownsDisable(Event& event,bool consent=true) {
    if(!armed || (consent && !active.held) || active.epoch!=generation() || event.parentRva!=0x464180 || interpreterEpoch!=generation() ||
        !producer(interpreter,active.plan.producer,active.plan.entry)) return false;
    const auto at=pc(interpreter);
    switch(active.target.pushControl) {
    case 1: return at==0x12ab || at==0x139b || at==0x13c7 || at==0x13e1 || at==0x13ed;
    case 2: return at==0x274b;
    case 3: return at==0xd17c;
    case 4: return at==0xe2ad || at==0xe44a;
    case 5: {
        const unsigned sites[]={0x14540,0x14700,0x148c0,0x14a80,0x14c40};
        return active.plan.producer>=56 && active.plan.producer<=60 && at==sites[active.plan.producer-56];
    }
    case 6: {
        const unsigned sites[]={0x747e,0x75f6,0x776e,0x78e6};
        return active.plan.producer>=44 && active.plan.producer<=47 && at==sites[active.plan.producer-44];
    }
    case 7: return at==0x1c3d3 || at==0x1c407;
    default: return false;
    }
}
bool needsHeldInput() {
    const auto worker=utilityWorker(active.script,active.plan.producer);
    if(!producer(worker,active.plan.producer,active.plan.entry)) return false;
    const auto at=pc(worker);
    switch(active.target.pushControl) {
    case 1: return at>=0x12ab && at<0x1b42;
    case 2: return at>=0x274b && at<0x2c17;
    case 3: return at>=0xd17c && at<0xd346;
    case 4: return at>=0xe2ad && at<0xe2d5;
    case 7: return active.plan.phase==1 && at>=0x1c3d3 && at<0x1c407;
    default: return false;
    }
}
bool atDjoseGap() {
    return active.started && active.target.pushControl==3 && active.target.pushLocal==1 &&
        active.plan.phase==1 && active.segment+1==active.plan.moves.size() &&
        active.plan.moves[active.segment].mode==PushMode::Slide;
}
void entered(Event& e) { e.before[0]=interpreter; e.before[1]=interpreterEpoch; interpreter=e.args[0]; interpreterEpoch=generation(); }
void left(Event& e) { interpreter=static_cast<uintptr_t>(e.before[0]); interpreterEpoch=static_cast<unsigned>(e.before[1]); }
bool onPushSide() {
    PedestalSnapshot s;if(!capturePedestalSnapshot(active.script,active.target,s)) return false;
    return pedestalPushSide(active.target.pushControl,s.position,active.plan.moves[active.segment].goal,
        active.target.zone,playerPosition());
}
// An ordinary auto walk (to a sphere recess or past the pedestal) touched a
// Kilika or Besaid pedestal, and its script took control. Give the script no
// direction so the pedestal stays put, and resume the walk when that contact
// entry has returned. A manual touch keeps the player's direction.
void strayTouch(Event& e) {
    if(!walkSeen || e.parentRva!=0x464180 || interpreterEpoch!=generation() || !interpreter) return;
    for(unsigned control:{1u,2u}) {
        UtilityScript script;if(!pedestalScript(control,script)) continue;
        if(read<uintptr_t>(interpreter+4)!=script.chunk || read<uint16_t>(interpreter+0x2e,0xffff)!=(control==1?7u:6u) ||
            read<uint16_t>(read<uintptr_t>(interpreter+0x90)+8,0xffff)!=4 || !contactPushSite(control,pc(interpreter,script))) continue;
        NavLeg leg;const bool routed=navLeg(leg);
        suppress(pedestalInputMask(0xf000)); haltWalk();
        setStrayResume(routed && strayResumes<StrayResumeLimit,leg.target.worker); ++strayResumes; strayEnded=false; strayInput=autoWalkInputRevision();
        // The pointer that the finish hook and the interaction read both use.
        using Worker=uintptr_t(__cdecl*)(int); strayPedestal=reinterpret_cast<Worker>(address(0x46a7c0))(control==1?7:6);
        recordLog("pedestal touched by auto walk: %s",strayResume?"resuming the walk":"walk not resumed");
        if(!strayResume) output(StrayStopped,false,"auto-walk");
        return;
    }
}
// Records where each Kilika or Besaid contact happened and which branch took it.
// Offsets are from pushFrom, the pedestal position this touch is measured from.
void logContact(bool owned,bool contact) {
    if(active.segment>=active.plan.moves.size()) return;
    const auto p=active.pushFrom,goal=active.plan.moves[active.segment].goal,player=playerPosition();
    recordLog("pedestal contact: %s, segment goal %.2f %.2f, player offset %.2f %.2f, contact %u, failures %u, strays %u, touch %.2f",
        owned?"owned":"off side",goal.x-p.x,goal.z-p.z,player.x-p.x,player.z-p.z,
        static_cast<unsigned>(contact),active.failures,active.strays,active.touch);
}
void disabled(Event& e) {
    if(!armed) {try {strayTouch(e);} catch(...) {} return;}
    if(ownsDisable(e) && (!active.walk || onPushSide())) {
        const bool contact=active.contact;
        active.signal=read<uintptr_t>(interpreter+0x90); active.owned=active.started=true; active.offSide=active.contact=false; haltWalk();
        PedestalSnapshot snapshot;
        active.pushFrom=capturePedestalSnapshot(active.script,active.target,snapshot)?snapshot.position:active.target.position;
        // The same interpreter reads its direction immediately after disabling
        // control. Replace approach input before that read, not next frame.
        if(active.target.pushControl<=2) {
            suppress(pedestalInputMask(0xf000)|active.consent);
            inject(active.directions[active.segment]);
        }
        if(active.target.pushControl==7 && pc(interpreter)==0x1c407) {
            active.committed=true; if(published) suppress(published); published=0;
        }
        if(active.target.pushControl<=2) logContact(true,contact);
    }
    else if(active.target.pushControl<=2 && ownsDisable(e,false)) {
        // A wrong-side contact owns the game until its producer finishes.
        // Withhold direction, then require restored interaction and fresh shape.
        // Before contact it is a routing touch on the way to the push face.
        haltWalk();suppress(pedestalInputMask(0xf000));injected=published=0;
        active.started=active.recovering=true;active.ended=false;active.offSide=!active.contact;
        active.pushFrom=active.target.position;
        const auto radius=distanceXZ(playerPosition(),active.target.position);
        // Only a routing touch widens the keep-out. A touch from the contact
        // walk is a failed contact; in a live run it grew the Kilika keep-out
        // to 8.09 and the south staging ring left the floor.
        if(radius<15 && !active.contact && onPushSide()==false) {
            active.touch=std::max(active.touch,radius+.3);
            remembered={active.epoch,active.script.chunk,active.script.allocationSerial,active.target.worker,active.touch,
                active.target.pushControl,active.target.pushLocal,active.target.id};
        }
        logContact(false,active.contact);
    }
    else if(!active.held && !active.owned && ownsDisable(e,false)) {
        // An auto walk touched a Djose or Macalania pedestal before the push
        // key was held, and the original push script took control by itself.
        // Give it no direction so the pedestal stays put, and stay armed for
        // the real held push.
        haltWalk();suppress(pedestalInputMask(0xf000));
        recordLog("pedestal contact before the push key: waiting for it");
    }
    // Auto walk's next listener owns an unrelated takeover and battle resume.
    else endSession("unrelated player-control disable");
}
void restored(Event&) {
    if(!armed) return;
    active.owned=false;
    if(active.target.pushControl<=2 && active.started) {
        active.recovering=true;haltWalk();suppress(pedestalInputMask(0xf000));injected=published=0;
    }
}
// The Auto walk listener classifies the actual text after the native call.
void text(Event&) { endSession("dialogue"); }
void collected(Event&) { published=0; }
void requestStarted(Event& e) {
    if(!armed || active.epoch!=generation() || read<uintptr_t>(e.args[0]+4)!=active.script.chunk) return;
    const auto local=read<uint16_t>(e.args[0]+0x2e,0xffff),entry=read<uint16_t>(e.args[1]+8,0xffff);
    if(atDjoseGap() && local==1 && entry==10) active.committed=true;
    if(active.started && active.target.pushControl==4 && local==1 && (entry==10 || entry==12))
        active.committed=true;
    // The ride carries the pedestal away from its route and makes it inactive.
    if(active.target.pushControl==7 && active.plan.phase==0 && local==39 && entry==6) {retireRoute();stop("entrance rail push launched");}
    else if(active.held && (active.target.pushControl==5 || active.target.pushControl==6) &&
        local==active.plan.producer && entry==active.plan.entry) active.started=true;
}
void finishing(Event& e) {
    e.before[0]=e.before[3]=0;
    if(!strayResume && (!armed || active.epoch!=generation())) return;
    using Worker=uintptr_t(__cdecl*)(int);
    const auto worker=reinterpret_cast<Worker>(address(0x46a7c0))(static_cast<int>(e.args[0]));
    e.before[0]=read<uintptr_t>(worker+4); e.before[1]=read<uint16_t>(worker+0x2e,0xffff);
    e.before[2]=read<uint16_t>(read<uintptr_t>(worker+0x90)+8,0xffff);
    e.before[3]=strayResume && worker==strayPedestal && e.before[2]==4;
}
void finished(Event& e) {
    if(e.before[3] && strayResume) strayEnded=true;
    if(!armed || !active.started || active.epoch!=generation() || static_cast<uintptr_t>(e.before[0])!=active.script.chunk) return;
    const unsigned local=static_cast<unsigned>(e.before[1]),entry=static_cast<unsigned>(e.before[2]);
    if(active.target.pushControl==7 && active.plan.phase==1 && local==38 && entry==15 && !active.committed) {
        active.started=active.owned=false; active.signal=0; return;
    }
    if(active.target.pushControl<=2 && local==active.plan.producer && entry==active.plan.entry) {
        active.ended=true;active.recovering=true;return;
    }
    const bool motion=active.target.pushControl==4 && local==1 && (entry==10 || entry==12);
    const bool once=(active.target.pushControl==5 || active.target.pushControl==6 || active.target.pushControl==7) &&
        local==active.plan.producer && entry==active.plan.entry;
    if(motion || once) {
        finishPush("native push completed");
    }
}
