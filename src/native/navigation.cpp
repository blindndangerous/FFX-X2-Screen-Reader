#include "navigation.hpp"
#include "floor_panels.hpp"
#include "navigation_order.hpp"
#include "nav_resume.hpp"
#include "airship_map.hpp"
#include "navigation_scene.hpp"
#include "navigation_targets.hpp"
#include "navigation_observations.hpp"
#include "navigation_intents.hpp"
#include "navigation_cancel.hpp"
#include "intent_cancel_text.hpp"
#include "route_text_cap.hpp"
#include "camera_direction.hpp"
#include "process_storage.hpp"
#include "reachability.hpp"
#include "reachability_shared.hpp"
#include "nav_format.hpp"
#include "nav_audio.hpp"
#include "bevelle_rail.hpp"
#include "auto_walk.hpp"
#include "sphere_grid.hpp"
#include "settings.hpp"
#include "pedestal.hpp"
#include "pedestal_rvas.hpp"
#include "field_controls.hpp"
#include "controller.hpp"
#include "bevelle_rail.hpp"
#include "butterfly_navigation.hpp"
#include "swimming_navigation.hpp"
#include "map_transition.hpp"
#include "wall_cues.hpp"
#include "movement_slide.hpp"
#include "text_plan.hpp"
#include "puzzle_guide_owned.hpp"
#include "puzzle_guide_targets.hpp"
#include "utilities.hpp"
#include "dev_pipe.hpp"
#ifdef FFX_DEV_UTILITIES
#include "scene_snapshot.hpp"
#include <filesystem>
#endif
#include <algorithm>
#include <cwctype>
#include <string>
#include <atomic>
#include <cmath>
#include <cstring>
#include <deque>
#include <map>
#include <optional>
namespace ffx {
namespace nav {
void stageFieldPassages(const Scene& copiedScene,const Mesh& mesh,std::vector<Entity>& entities) {
    if(nativeGameThread() || copiedScene.epoch!=generation() || copiedScene.count>SceneWorkers || copiedScene.partCount>SceneParts ||
        !copiedScene.allowed || !copiedScene.control || !copiedScene.controlled || (mesh.triangles.empty() && !mesh.openPlane)) return;
    struct Context {const Scene& scene;const Mesh& mesh;std::vector<Entity>& entities;unsigned part;};
    for(unsigned part=0;part<copiedScene.partCount;++part) {
        Context context{copiedScene,mesh,entities,part};
        visitReadyAtelScript(copiedScene.parts[part].span,[](const AtelScript& script,void* opaque) {
            auto& c=*static_cast<Context*>(opaque);if(!navigationCatalog(script)) return;
            auto& rows=c.entities;
            const bool feather=script.name=="nagi0000";
            const bool statue=script.name=="kino0000";
            unsigned destinationLocal,viaLocal;
            if(feather) {destinationLocal=101;viaLocal=26;}
            else if(statue) {destinationLocal=46;viaLocal=44;}
            else if(script.name=="hiku0000") {destinationLocal=25;viaLocal=29;}
            else if(script.name=="hiku2000") {destinationLocal=13;viaLocal=17;}
            else return;
            const auto findRow=[&](unsigned local,const wchar_t* category) {
                return std::find_if(rows.begin(),rows.end(),[&](const Entity& e) {
                    if(e.worker<0 || static_cast<unsigned>(e.worker)>=c.scene.count || e.inactive || !e.zone.valid || e.category!=category) return false;
                    const auto& w=c.scene.workers[e.worker];
                    return w.valid && w.global==static_cast<unsigned>(e.worker) && w.part==c.part && w.local==local;
                });
            };
            const auto destination=findRow(destinationLocal,statue?L"Object":L"Exit");
            const auto via=findRow(viaLocal,statue?L"Event":feather?L"Object":L"Exit");
            if(destination==rows.end() || via==rows.end() || (feather && !via->zone.talk)) return;
            // Keep the direct target whenever it is reachable. Otherwise
            // route every consumer to the actual, reachable boarding action.
            if(!navigationRouteOwned(c.mesh,c.scene.player,*destination,rows).empty() ||
                navigationRouteOwned(c.mesh,c.scene.player,*via,rows).empty()) return;
            if(statue || feather) {
                Entity staged=*via;
                staged.name=destination->name;
                staged.category=destination->category;
                staged.id=destination->id;
                staged.viaForWorker=destination->worker;
                staged.onwardInstruction=statue?L"Press Confirm at the lift to ride up. Then request the route again.":
                    L"Press Confirm at the chocobo feather to jump. Then request the route again.";
                *destination=std::move(staged);
            } else {
                via->name=L"Elevator up toward the deck. Confirm to ride, then select the deck exit again";
                rows.erase(destination);
            }
        },&context);
    }
}
}
namespace {
constexpr double UnitsPerStep=11.13;
// Destination readouts use compass words, or a camera clock position with height
// when Clock directions is on. Route legs always keep compass words. After a
// distance the clock reads "at 2 o'clock" so the hour is not heard as a number.
std::wstring destinationDirection(Point from,Point to,unsigned language,bool withDistance=true) {
    const Point delta{to.x-from.x,to.y-from.y,to.z-from.z};
    if(!setting(Setting::ClockDirections)) return direction({delta.x,0,delta.z});
    Point forward,right;const bool valid=cameraBasis(forward,right);
    return destinationClockText(delta,forward,valid,language,withDistance);
}
const wchar_t* categories[]={L"All",L"Exit",L"Event",L"Save Sphere",L"Treasure Chest",L"Shop",L"NPC",L"Object"};
struct EntityKey {
    bool valid=false,workerKind=false;int index=-1;unsigned id=0,pushControl=0;
    bool operator==(const EntityKey& b) const {return valid==b.valid && (!valid || (workerKind==b.workerKind && index==b.index && id==b.id && pushControl==b.pushControl));}
    bool operator<(const EntityKey& b) const {return std::tie(valid,workerKind,index,id,pushControl)<std::tie(b.valid,b.workerKind,b.index,b.id,b.pushControl);}
};
EntityKey key(const Entity& e) {
    // Cid's dedicated model identifies one live actor in the scene. Retain
    // selection when native story staging transfers him to another worker or
    // actor slot; route/intention ownership still revalidates the fresh worker.
    if(e.actor>=0 && e.id==0x2101 && e.category==L"NPC") return {true,false,-1,e.id,0};
    // Keep the selected destination as its boarding region gives way to the
    // far-bank control. The steering intent still validates the physical worker.
    const int worker=e.viaForWorker>=0?e.viaForWorker:e.worker;
    return {true,worker>=0,worker>=0?worker:e.actor,e.id,e.pushControl};
}
struct Pending {speechq::Header header;nav::QueryObservation query;std::optional<QueuedPuzzleTarget> direct;};
struct Owned {
    speechq::Header header{};
    nav::Scene observation;Mesh mesh;std::vector<Entity> entities;std::deque<Pending> pending;
    std::map<int,std::wstring> areas;nav::AreaNameDemand names;
    nav::ListStability list;EntityKey selection;unsigned epoch=0,revision=0,requested=0,category=0,selected=0;int step=1;bool ready=false,haveMesh=false;
    nav::NativeGeometryContext meshContext;
    std::array<bool,nav::SceneActors> moving{};
    int activeHuntStarter=-1;
};
ProcessStorage<Owned> storage;
std::atomic<bool> interested{false};
struct HeldDirection {
    int x=0,y=0;
    bool stick=false;
    unsigned overlap=0;
    bool active() const {return x || y;}
};
HeldDirection heldDirection;
Point overlapOrigin{}; // Player pose when the current digital diagonal began.
bool slideHook=false;
nav::SlideCapture slide;
struct MovementBlock {
    Point position,direction;
    HeldDirection held;
    bool walking,released=false,turned=false;
    double excludedForward=0,lateralOrigin=0;
    nav::SlideContacts slides{};
#ifdef FFX_DEV_UTILITIES
    bool tracedRefusal=false;
    double advance=0;
#endif
};
std::optional<MovementBlock> blocked;
bool refusedWalkStep=false,walkMoved=false;
unsigned walkInput=0;
std::atomic<unsigned> canceledWalkInput{~0u};
Owned& owned() {return storage.get();}
bool visible(const Entity& e) {
    const auto& s=owned();
    if(s.category && e.category!=categories[s.category]) return false;
    // A verified closed gate is not excused by the guide target.
    const bool target=!e.progressionBlocked && ownedGuideStepTarget(s.observation,e);
    return !nav::hiddenUntilRevealed(e,target) && !nav::hiddenAsUnreachable(e,setting(Setting::HideUnreachable)!=0,target);
}
std::vector<const Entity*> filtered() {
    std::vector<const Entity*> rows;for(const auto& e:owned().entities) if(visible(e)) rows.push_back(&e);
    return rows;
}
std::wstring label(const Entity& e) {return e.name.empty()?e.category:e.name;}
std::wstring decimal(double value) {wchar_t text[40]{};swprintf_s(text,L"%.1f",value);return text;}
void emit(const Pending& event,std::wstring text,const char* producer,bool interrupt=true) {speechq::emitOwned(std::move(text),event.header,producer,false,interrupt);}
// Runs on the game thread (updateAutoWalk from native input): no lock, no allocation.
nav::ResumeMailbox resumeTarget;
bool resumeAutoWalk(const NativeRouteTarget& target) {
    resumeTarget.publish(target,autoWalkReroutePending());
    interested.store(true,std::memory_order_release);
    return nav::submitNavigationQuery(nav::Query::Resume);
}
#ifdef FFX_DEV_UTILITIES
// Development pipe select/walk text. Game-thread publisher, preparation reader.
nav::ResumeMailbox testTarget;
std::string devUtf8(const std::wstring& text) {
    std::string out;for(const auto c:text) {
        if(c<0x80) out+=static_cast<char>(c);
        else if(c<0x800) {out+=static_cast<char>(0xc0|(c>>6));out+=static_cast<char>(0x80|(c&0x3f));}
        else {out+=static_cast<char>(0xe0|(c>>12));out+=static_cast<char>(0x80|((c>>6)&0x3f));out+=static_cast<char>(0x80|(c&0x3f));}
    }
    return out;
}
std::wstring devLower(std::wstring text) {for(auto& c:text) c=static_cast<wchar_t>(std::towlower(c));return text;}
// "scene dump <name>": the game thread publishes the name and bumps the
// request; the preparation owner writes its copied Scene on its next ready
// observation. Files go to %FFX_EVIDENCE_ROOT%\scenes (outside Git).
nav::ResumeMailbox dumpName;std::atomic<unsigned> dumpRequested{0};unsigned dumpServed=0;
std::filesystem::path devEvidenceRoot() {
    wchar_t value[1024];auto length=GetEnvironmentVariableW(L"FFX_EVIDENCE_ROOT",value,1024);
    if(length && length<1024) return value;
    length=GetEnvironmentVariableW(L"LOCALAPPDATA",value,1024);
    return length && length<1024?std::filesystem::path(value)/L"FFX-SR"/L"evidence":std::filesystem::path(L".");
}
void serviceSceneDump(const nav::Scene& observation,const std::vector<Entity>& entities) {
    const auto want=dumpRequested.load(std::memory_order_acquire);if(want==dumpServed) return;
    dumpServed=want;nav::ResumeRequest request;
    if(!dumpName.take(request)) {devPipeEvent("scene","err dump name not received");return;}
    AtelIdentity identity;char script[12]{};unsigned checksum=0;
    if(observation.partCount && readyAtelIdentity(observation.parts[0].span.chunk,identity) && identity.span.serial==observation.parts[0].span.serial) {
        std::memcpy(script,identity.name,sizeof(script)-1);checksum=identity.checksum;
    }
    std::error_code error;const auto folder=devEvidenceRoot()/L"scenes";std::filesystem::create_directories(folder,error);
    const auto file=folder/(std::wstring(request.name.data())+L".ffxscene");
    if(!writeSceneSnapshot(file.wstring(),observation,script,checksum)) {devPipeEvent("scene",("err cannot write "+devUtf8(file.wstring())).c_str());return;}
    // Sidecar: the scanned destinations, for reading without a loader.
    std::FILE* text=nullptr;auto sidecar=file;sidecar.replace_extension(L".txt");
    if(!_wfopen_s(&text,sidecar.c_str(),L"wb") && text) {
        std::fprintf(text,"room=%u script=%s checksum=0x%08x player=%.3f %.3f %.3f entities=%zu\n",observation.room,script,checksum,
            observation.player.x,observation.player.y,observation.player.z,entities.size());
        for(std::size_t i=0;i<entities.size();++i) {const auto& e=entities[i];
            std::fprintf(text,"%zu id=0x%x worker=%d local=%u inactive=%d push=%u pos=%.3f %.3f %.3f name=%s\n",i,e.id,e.worker,
                e.worker>=0 && static_cast<unsigned>(e.worker)<observation.count?observation.workers[e.worker].local:0u,e.inactive?1:0,e.pushControl,
                e.position.x,e.position.y,e.position.z,devUtf8(e.name).c_str());
        }
        std::fclose(text);
    }
    devPipeEvent("scene",("dump room="+std::to_string(observation.room)+" script="+script+" entities="+std::to_string(entities.size())+
        " bytes="+std::to_string(sizeof(SceneSnapshotHeader)+sizeof(nav::Scene))+" path="+devUtf8(file.wstring())).c_str());
}
#endif
void lockSelected() {
    auto& s=owned();const auto rows=filtered();s.selection=s.selected<rows.size()?key(*rows[s.selected]):EntityKey{};interested.store(true,std::memory_order_release);
}
// A selected guide sphere step routes the pedestal to the socket face it
// names, using the sphere recess zone, instead of to a push position. A
// selected reset tile step lets auto walk reach the tile.
void guideTargets(const nav::Scene& observation,std::vector<Entity>& found) {
    for(auto& e:found) {
        if(e.inactive && ownedGuideTargetsTile(observation,e)) {
            // Djose's inactive reset tile row (worker 67) has no valid entry
            // region. Stepping on the tile works, so aim at a small circle
            // on the tile itself.
            if(!e.zone.valid) e.zone=guideTileZone(e);
            if(e.zone.valid) e.inactive=false;
            continue;
        }
        Point face;if(!e.pushControl || !ownedGuidePedestalFace(observation,e,face)) continue;
        const auto recess=std::find_if(found.begin(),found.end(),[&](const Entity& r) {return r.worker==e.worker && !r.pushControl && r.name==L"Pedestal sphere recess";});
        if(recess==found.end() || !recess->zone.valid) continue;
        if(face.x!=0 || face.z!=0) recess->zone.approach=face;
        // A Djose recess zone without the pedestal obstacle lets a walk to
        // the east socket touch the west push face and transfer control.
        // Keep the pedestal body out of the route.
        const auto obstacle=e.zone.obstacle;const double radius=e.zone.obstacleRadius;
        e.zone=recess->zone;e.inactive=recess->inactive;
        if(radius>0 && !(e.zone.obstacleRadius>0)) {e.zone.obstacle=obstacle;e.zone.obstacleRadius=radius;}
    }
}
std::wstring instruction(const Entity& target) {
    if(auto guided=ownedGuidePedestalStep(owned().observation,target);!guided.empty()) return guided;
    auto& s=owned();PedestalPlan plan;if(!nav::scenePedestalPlan(s.observation,target,plan)) return L"The current pedestal state is unavailable.";
    return ownedPedestalInstruction(s.observation,target,plan);
}
void announce(const Pending& event,bool interrupt=true,bool index=true) {
    auto& s=owned();const auto rows=filtered();if(rows.empty()) return;if(s.selected>=rows.size()) s.selected=0;
    const auto& target=*rows[s.selected];const auto player=s.observation.player;
    auto text=label(target)+(target.swimDepth?L". "+nav::sceneSwimmingInstruction(s.observation):(index?L", ":L": ")+decimal(distanceXZ(player,target.position)/UnitsPerStep)+L" steps "+destinationDirection(player,target.position,s.observation.languageIndex));
    if(target.inactive) text+=L", currently inactive";text+=nav::reachabilityNote(target,setting(Setting::HideUnreachable)!=0);if(target.pushControl) {const auto side=describePedestalSide(target.position,player);if(!side.empty()) text+=L". "+side;}
    // Totals wait until the room's destination set and reachability verdicts have settled.
    if(index && s.list.totals(setting(Setting::HideUnreachable)!=0,ownedReachabilityChecking()))
        text+=menuIndex(s.selected,static_cast<unsigned>(rows.size()));
    noteNavCameraTarget(target);
    emit(event,std::move(text),"navigation-selection",interrupt);
}
void intent(const Pending& event,const Entity& target,nav::Intent kind) {
    const auto failAssist=[&] {
        if((kind==nav::Intent::AssistStart || kind==nav::Intent::AssistReached || kind==nav::Intent::AssistFailed) &&
            event.query.manual==autoWalkInputRevision() && event.query.intentRevision==nav::navigationIntentRevision()) cancelPedestal();
    };
    const auto refusal=nav::intentRefusalText(owned().observation.controlled);
    if(refusal && kind!=nav::Intent::AssistFailed) {failAssist();emit(event,refusal,"navigation-action-refused",false);return;}
    bool busy=false;
    if(!nav::submitNavigationIntent(owned().observation,target,kind,event.query.manual,event.query.intentRevision,&busy)) {
        failAssist();
        emit(event,busy?L"Navigation busy. Press again.":L"Navigation action unavailable. Request the route again.",
            busy?"navigation-pressure":"navigation-action-refused",false);
    }
}
void beacon(const Pending&) {
    auto& s=owned();if(!setting(Setting::Beacon) || navRouteKnown() || !s.selection.valid || !s.observation.allowed) return;
    const auto rows=filtered();if(s.selected>=rows.size()) return;const auto& target=*rows[s.selected];if(target.inactive) return;
    const auto points=navigationRouteOwned(s.mesh,s.observation.player,target,s.entities);if(!points.empty()) routeNavAudio(points,target);
}
void pathfind(const Pending& event,bool assist=false,bool quiet=false) {
    auto& s=owned();const auto rows=filtered();const Entity* selected=nullptr;
    if(assist) {for(const auto& e:s.entities) if(s.observation.pedestal.armed && e.worker==s.observation.pedestal.worker && e.id==s.observation.pedestal.id && e.pushControl==s.observation.pedestal.control && e.pushLocal==s.observation.pedestal.local) {selected=&e;break;}}
    else if(s.selected<rows.size()) selected=rows[s.selected];
    if(!selected) {
        if(!assist) emit(event,L"No entity selected","navigation-path");
        else intent(event,Entity{},nav::Intent::AssistFailed);
        return;
    }
    const auto target=*selected;const auto player=s.observation.player;
    if(s.mesh.panels.required && !panelFactsUsable(s.mesh.panels,GetTickCount64())) {resetNavAudio();emit(event,noSafePanelRoute,"navigation-action-refused");return;}
    if(!s.mesh.events.ready) {resetNavAudio();if(assist) intent(event,target,nav::Intent::AssistFailed);emit(event,L"Navigation data is unavailable. Waiting for the field to become ready.","navigation-data-unavailable");return;}
    if(!assist) {
        const auto& o=s.observation;
        if(const auto refusal=nav::routeStartRefusal(setting(Setting::AutoWalk)!=0,o.allowed,o.control,o.controlled,o.message,o.visibleMessage)) {
            recordLog("auto walk refused before route: window=%d message=%d visible-message=%d allowed=%d control=%d controlled=%d battle=%d age-ms=%llu",o.window,o.message?1:0,o.visibleMessage?1:0,o.allowed?1:0,o.control?1:0,o.controlled?1:0,o.battle?1:0,GetTickCount64()-o.capturedAt);
            emit(event,refusal,"navigation-action-refused");return;
        }
    }
    if(!assist) lockSelected();if(target.hazardous) {emit(event,label(target)+L": avoid this butterfly","navigation-path");return;}
    const bool movingWalk=!assist && target.category==L"NPC" && !target.inactive && setting(Setting::AutoWalk) && target.actor>=0 &&
        static_cast<unsigned>(target.actor)<s.moving.size() && s.moving[target.actor];
    const bool inactiveWalk=!assist && target.inactive && setting(Setting::AutoWalk);
    if(target.swimDepth) {
        const auto points=navigationRouteOwned(s.mesh,player,target,s.entities);auto text=nav::sceneSwimmingInstruction(s.observation);
        if(!points.empty()) {routeNavAudio(points,target);const auto directions=routeDirectionsText(points,UnitsPerStep,setting(Setting::PartialSteps)!=0);if(!directions.empty()) text+=L". "+directions;}
        else {resetNavAudio();if(target.swimReady) text+=L". No connected underwater route is available";}
        emit(event,std::move(text),"navigation-path");if(setting(Setting::AutoWalk) && !points.empty()) intent(event,target,nav::Intent::Start);return;
    }
    if(target.pushControl && !target.zone.valid) {if(!assist) emit(event,label(target)+L": pedestal collision data unavailable","navigation-path");else intent(event,target,nav::Intent::AssistFailed);return;}
    if(target.zone.valid && !target.zone.crossing && navigationTargetReached(target,player)) {
        if(assist) {intent(event,target,nav::Intent::AssistReached);return;}
        if(target.butterfly) {emit(event,label(target)+(target.butterflyStart?L": within start range":L": within catching range"),"navigation-facing");return;}
        if(setting(Setting::AutoWalk) && !inactiveWalk && !movingWalk) intent(event,target,target.pushControl?nav::Intent::ArmAndFace:nav::Intent::Face);
        if(target.pushControl) {const auto guided=ownedGuidePedestalStep(s.observation,target);
            emit(event,label(target)+(guided.empty()?(target.pushControl==3?L": route destination reached. ":L": at the push position. ")+instruction(target):L": "+guided),"navigation-facing");return;}
        const auto facing=direction({target.zone.center.x-player.x,0,target.zone.center.z-player.z});
        if(target.onwardInstruction) {
            std::wstring text;
            if(facing!=L"here" && facing!=L"unknown") text=L"Face "+destinationDirection(player,target.zone.center,s.observation.languageIndex,false)+L". ";
            text+=target.onwardInstruction;emit(event,std::move(text),"navigation-facing");return;
        }
        if(facing==L"here" || facing==L"unknown") emit(event,label(target)+L": within interaction range. Facing direction is unavailable at this position","navigation-facing");
        else emit(event,label(target)+L": within interaction range. "+(target.inactive?L"Currently inactive. ":L"")+
            L"Face "+destinationDirection(player,target.zone.center,s.observation.languageIndex,false),"navigation-facing");return;
    }
    if(s.mesh.triangles.empty() && !s.mesh.openPlane) {
        resetNavAudio();emit(event,label(target)+L": collision data unavailable. Direct distance "+routeSegmentText(distanceXZ(player,target.position)/UnitsPerStep,
            destinationDirection(player,target.position,s.observation.languageIndex),setting(Setting::PartialSteps)!=0),"navigation-path");
        if(assist) intent(event,target,nav::Intent::AssistFailed);return;
    }
    const int start=findTriangle(s.mesh,player),end=target.zone.valid?start:findTriangle(s.mesh,target.position);
    if(start<0 || end<0) {resetNavAudio();emit(event,label(target)+(start<0?L": player is outside the mapped floor":L": destination is outside the mapped floor"),"navigation-path");if(assist) intent(event,target,nav::Intent::AssistFailed);return;}
    const char* failure=nullptr;
    auto points=navigationRouteOwned(s.mesh,player,target,s.entities,&failure);
    if(movingWalk) {
        emit(event,nav::movingRouteText(label(target),routeDirectionsText(points,UnitsPerStep,setting(Setting::PartialSteps)!=0)),"navigation-action-refused");return;
    }
    if(inactiveWalk) {
        recordLog("auto walk refused: destination inactive worker=%d id=%u",target.worker,target.id);
        emit(event,nav::inactiveRouteText(label(target),routeDirectionsText(points,UnitsPerStep,setting(Setting::PartialSteps)!=0)),"navigation-action-refused");return;
    }
    if(points.empty() && s.mesh.panels.required) {resetNavAudio();emit(event,noSafePanelRoute,"navigation-action-refused");return;}
    if(points.empty()) {
        auto safe=target;avoidContactPedestals(safe,s.entities);const auto& z=safe.zone;
        recordLog("navigation route refused: %s; worker %d actor %d id %u push %u, player %.3f %.3f %.3f, triangles %u events %u",
            failure?failure:"no connected collision route",target.worker,target.actor,target.id,target.pushControl,player.x,player.y,player.z,
            static_cast<unsigned>(s.mesh.triangles.size()),static_cast<unsigned>(s.mesh.events.ready));
        recordLog("navigation refused zone: worker %d shape %u valid %u talk %u crossing %u, center %.3f %.3f %.3f, range %.3f height %.3f width %.3f depth %.3f angle %.3f",
            target.worker,z.shape,unsigned(z.valid),unsigned(z.talk),unsigned(z.crossing),z.center.x,z.center.y,z.center.z,z.range,z.height,z.width,z.depth,z.angle);
        recordLog("navigation refused bounds: worker %d y %.3f %.3f, obstacle %.3f %.3f %.3f radius %.3f contact %.3f, approach %.3f %.3f, competitors %u",
            target.worker,z.contactMinY,z.contactMaxY,z.obstacle.x,z.obstacle.y,z.obstacle.z,z.obstacleRadius,z.contactRadius,z.approach.x,z.approach.z,static_cast<unsigned>(z.competing.size()));
        if(target.zone.valid) for(const auto& row:interactionRouteDiagnostics(s.mesh,player,target,s.entities)) recordLog("%s",row.c_str());
        resetNavAudio();emit(event,label(target)+(target.zone.valid?L": no reachable interaction zone on the connected floor":L": no connected collision route"),"navigation-path");if(assist) intent(event,target,nav::Intent::AssistFailed);return;
    }
    const auto diagnostic=interactionRouteDiagnostics(s.mesh,player,target,s.entities,points);
    if(!diagnostic.empty()) {
        recordLog("route-diagnostic request=%u epoch=%u collision=%u data-age-ms=%llu",event.query.serial,s.observation.epoch,s.observation.collisionSerial,GetTickCount64()-s.observation.capturedAt);
        for(const auto& row:diagnostic) recordLog("%s",row.c_str());
    }
    // A panel route already ends at a checked stop; an extension could cross an active panel.
    if(!assist && setting(Setting::AutoWalk) && !s.mesh.panels.required) extendInteractionApproach(s.mesh,target,points);
    routeNavAudio(points,target);
    // Butterfly routes guide manual movement. Their touch zones can move
    // between the route observation and a native movement request.
    const bool walk=setting(Setting::AutoWalk) && !target.butterfly;
    if(!assist && !quiet && (!walk || setting(Setting::AutoWalkPath) || target.onwardInstruction)) {auto directions=routeDirectionsText(points,UnitsPerStep,setting(Setting::PartialSteps)!=0);
        if(walk) directions=nav::capRouteText(directions);
        auto text=target.onwardInstruction?(directions.empty()?std::wstring(target.onwardInstruction):directions+L". "+target.onwardInstruction):
            target.viaForWorker>=0?(directions.empty()?target.name:directions+L". "+target.name):directions.empty()?std::wstring(L"Inside the trigger zone"):directions;
        if(target.butterfly && setting(Setting::AutoWalk)) text+=L". Follow the butterfly route manually";
        emit(event,std::move(text),"navigation-path");}
    if(walk) intent(event,target,assist?nav::Intent::AssistStart:target.pushControl?nav::Intent::ArmAndStart:nav::Intent::Start);
}
void execute(const Pending& event) {
    auto& s=owned();const auto query=event.query.query;
    // Log the exact unresolved Baaj state only for explicit list/distance/path
    // commands. Background pose/resource refreshes never produce this dump.
    // All data is already owned; no getter or native pointer is used here.
    if(s.observation.room==196 && (query==nav::Query::Scan || query==nav::Query::Next || query==nav::Query::Previous ||
        query==nav::Query::Distance || query==nav::Query::Path || query==nav::Query::Filter)) {
        const auto& observation=s.observation;
        recordLog("Baaj state query=%u epoch=%u copied-bank=%u copied-flags=%d native-ready=%u native-flags=%d activated-count=%d",
            event.query.serial,observation.epoch,observation.saved.valid,observation.saved.valid?static_cast<int>(observation.saved.bytes[0xa70]):-1,
            observation.baajFactsReady,observation.baajTreasureFlags,observation.baajActivatedCount);
        for(const auto& entity:s.entities) if(entity.worker>=0 && static_cast<unsigned>(entity.worker)<observation.count) {
            const auto& fact=observation.workers[entity.worker];if(fact.type!=6 || fact.local<30 || fact.local>35) continue;
            recordLog("Baaj seal local=%u global=%u captured-channels=%u inactive=%u zone-valid=%u x=%.3f y=%.3f z=%.3f",
                fact.local,fact.global,fact.interactions.channels,entity.inactive,entity.zone.valid,entity.position.x,entity.position.y,entity.position.z);
        }
    }
    switch(query) {
    case nav::Query::Scan: {
        s.selection={};s.selected=0;clearNavRoute();nav::orderEntities(s.entities,{},key,false);
        if(nav::reachabilityRefreshAllowed(s.observation.allowed,s.observation.control,s.observation.message)) requestOwnedReachability(s.observation,s.entities,true);
        const auto rows=filtered();
        emit(event,std::to_wstring(rows.size())+L" "+categories[s.category]+(s.category?L"s":L""),"navigation-scan");
        if(!rows.empty()) {announce(event,false);lockSelected();beacon(event);}break;
    }
    case nav::Query::Next:case nav::Query::Previous: {
        const int delta=event.query.query==nav::Query::Next?1:-1;clearNavRoute();
        if(event.query.shift) {s.category=(s.category+delta+_countof(categories))%_countof(categories);s.selected=0;const auto rows=filtered();emit(event,L"category: "+std::wstring(categories[s.category])+L", "+std::to_wstring(rows.size()),"navigation-category");if(!rows.empty()) announce(event,false);}
        else {const auto rows=filtered();if(rows.empty()) break;s.step=delta;s.selected=(s.selected+delta+rows.size())%rows.size();announce(event);}
        lockSelected();beacon(event);break;
    }
    case nav::Query::Distance:announce(event,true,false);break;
    case nav::Query::Path:pathfind(event);break;
#ifdef FFX_DEV_UTILITIES
    case nav::Query::TestSelect:case nav::Query::TestWalk: {
        const bool walk=query==nav::Query::TestWalk;nav::ResumeRequest request;
        if(!testTarget.take(request)) {devPipeEvent("target","err mailbox busy");emit(event,L"Test selection not received","navigation-path",false);break;}
        const auto wanted=devLower(request.name.data());const auto rows=filtered();unsigned row=0;
        while(row<rows.size() && devLower(label(*rows[row])).find(wanted)==std::wstring::npos) ++row;
        if(wanted.empty() || row==rows.size()) {
            devPipeEvent("target",("err not found text="+devUtf8(request.name.data())+" rows="+std::to_string(rows.size())).c_str());
            emit(event,L"No destination matches "+std::wstring(request.name.data()),"navigation-selection");break;
        }
        s.selected=row;clearNavRoute();lockSelected();
        const auto& target=*rows[row];
        devPipeEvent("target",((walk?"walk":"select")+std::string(" index=")+std::to_string(row+1)+" total="+std::to_string(rows.size())+
            " id="+std::to_string(target.id)+" worker="+std::to_string(target.worker)+" inactive="+std::to_string(target.inactive?1:0)+
            " label="+devUtf8(label(target))).c_str());
        if(walk) pathfind(event);else announce(event);
        break;
    }
#endif
    case nav::Query::Resume: {
        if(event.query.manual!=autoWalkInputRevision() || event.query.intentRevision!=nav::navigationIntentRevision()) break;
        nav::ResumeRequest request;
        if(!resumeTarget.take(request)) {emit(event,L"Auto walk not resumed","navigation-path",false);break;}
        const std::wstring name=request.name.data();
        const int found=nav::resumeRow(s.entities,request,label);
        const auto rows=filtered();unsigned row=0;
        while(found>=0 && row<rows.size() && rows[row]!=&s.entities[found]) ++row;
        if(found<0 || row==rows.size()) {emit(event,L"Auto walk not resumed: "+name+L" not found","navigation-path",false);break;}
        s.selected=row;lockSelected();pathfind(event,false,request.quiet!=0);break;
    }
    case nav::Query::Filter:
        adjustSetting(Setting::HideUnreachable,1);requestOwnedReachability(s.observation,s.entities);
        // The row index counts visible rows only; find the selected destination again so "N of M"
        // and the locked selection follow it rather than whatever row now has its old number.
        if(s.selection.valid) {
            int row=nav::visibleRowOf(s.entities,s.selection,key,visible);
            if(row<0) row=nav::rowAfterLoss(s.entities,s.selection,key,visible,s.step);
            s.selected=row<0?0u:static_cast<unsigned>(row);
        }else if(s.selected>=filtered().size()) s.selected=0;
        emit(event,L"Hide unreachable destinations: "+settingValue(Setting::HideUnreachable)+(setting(Setting::HideUnreachable)?(ownedReachabilityChecking()?L". Checking reachability":L". Reachability unavailable; destinations remain listed"):L". "+std::to_wstring(filtered().size())+L" destinations"),"navigation-filter");
        if(!filtered().empty()) {announce(event,false);lockSelected();}break;
    case nav::Query::Beacon:beacon(event);break;
    case nav::Query::AssistRoute:pathfind(event,true);break;
    case nav::Query::AssistInstruction: {
        for(const auto& e:s.entities) if(e.worker==s.observation.pedestal.worker && e.pushControl==s.observation.pedestal.control && e.id==s.observation.pedestal.id) {emit(event,instruction(e),"pedestal-push-turn",false);break;}break;
    }
    case nav::Query::GuideStep:case nav::Query::GuideNext:case nav::Query::GuidePrevious:case nav::Query::GuideExpected:case nav::Query::GuidePath:case nav::Query::GuideCompleted:case nav::Query::GuideTileCompleted: {
        if(event.query.policyRevision!=ownedPuzzleGuideRevision()) break;
        const auto action=static_cast<OwnedGuideAction>(static_cast<unsigned>(event.query.query)-static_cast<unsigned>(nav::Query::GuideStep));
        // A guide row in the open mod menu is captured with ModalOpen, and the
        // queue drops non-menu speech while the menu is open. Answer as the
        // menu; game-driven completion refreshes keep the utility producer.
        const bool asked=event.query.query!=nav::Query::GuideCompleted && event.query.query!=nav::Query::GuideTileCompleted;
        const char* producer=asked && (event.header.context&speechq::ModalOpen)?"mod-menu":"utility-reply";
        try {const auto text=puzzleGuideOwned(action,s.observation,s.mesh,s.entities,event.header,event.query.manual,event.query.intentRevision,event.query.local,event.query.chunk,event.query.resourceSerial);if(!text.empty()) {consoleReplyReady(text.c_str(),text.size());emit(event,text,producer);}}
        catch(const std::exception& error) {const auto* reason=error.what();emit(event,L"Utility stopped: "+std::wstring(reason,reason+std::strlen(reason))+L".",producer);}
        break;
    }
#ifdef FFX_DEV_UTILITIES
    case nav::Query::GuideSeek: {
        if(event.query.policyRevision!=ownedPuzzleGuideRevision()) break;
        try {const auto text=puzzleGuideOwned(OwnedGuideAction::Seek,s.observation,s.mesh,s.entities,event.header,event.query.manual,event.query.intentRevision,event.query.local);if(!text.empty()) {consoleReplyReady(text.c_str(),text.size());emit(event,text,"utility-reply");}}
        catch(const std::exception& error) {const auto* reason=error.what();emit(event,L"Utility stopped: "+std::wstring(reason,reason+std::strlen(reason))+L".","utility-reply");}
        break;
    }
#endif
    case nav::Query::GuideTarget: {
        if(!event.direct || event.query.policyRevision!=ownedPuzzleGuideRevision()) break;
        bool matching=false;for(unsigned part=0;part<s.observation.partCount;++part) if(s.observation.parts[part].span.chunk==event.direct->chunk && s.observation.parts[part].span.serial==event.direct->serial) {matching=true;break;}
        if(!matching) {emit(event,L"Command cancelled because the field script changed.","utility-reply");break;}
        const auto route=puzzleTargetPathOwned(s.observation,s.mesh,s.entities,event.direct->target,event.direct->finish,event.query.manual,event.query.intentRevision);
        const auto text=event.direct->prefix.empty()?route:event.direct->prefix+(route.empty()?L"":L" ")+route;
        if(!text.empty()) {consoleReplyReady(text.c_str(),text.size());emit(event,text,"utility-reply");}break;
    }
    default:break;
    }
}
void processPending() {
    auto& s=owned();if(!s.ready) return;
    if(s.observation.collisionSerial!=navCollisionSerial()) {nav::requestNavigationScene();nav::navigationWaitingForData(true);return;}
    nav::CameraScope camera(s.observation.forward,s.observation.right,s.observation.cameraValid);
    nav::ComputationScope computation(nav::navigationRevisionCounter(),s.revision);
    for(unsigned count=0;count<128 && !s.pending.empty();++count) {
        const auto event=s.pending.front();if(event.query.epoch!=generation() || event.query.revision!=nav::navigationObservationRevision()) {s.pending.pop_front();continue;}
        if(event.query.requested>s.requested) break;s.pending.pop_front();execute(event);
    }
    nav::navigationWaitingForData(!s.pending.empty());
}
void resetOwned(unsigned) {
    releaseOwnedGuideRefresh();
    if(!storage.ready()) return;auto& s=owned();s.entities.clear();s.pending.erase(std::remove_if(s.pending.begin(),s.pending.end(),[&](const Pending& event) {return event.query.epoch!=generation() || event.query.revision!=nav::navigationObservationRevision();}),s.pending.end());s.areas.clear();s.names={};s.selection={};s.list={};s.epoch=0;s.revision=0;s.ready=s.haveMesh=false;s.selected=0;s.mesh={};interested=false;retireOwnedReachability();
    s.activeHuntStarter=-1;
}
void receiveQuery(const speechq::Header& header,const nav::QueryObservation& query) {
    auto& s=owned();if(s.pending.size()>=128) {if(query.query==nav::Query::GuideTarget) {QueuedPuzzleTarget retired;takePuzzleGuideTarget(query.local,query.resourceSerial,retired);}speechq::emitOwned(L"Navigation busy. Press again.",header,"navigation-pressure",false,false);return;}
    Pending event{header,query,{}};
    if(query.query==nav::Query::GuideTarget) {event.direct.emplace();if(!takePuzzleGuideTarget(query.local,query.resourceSerial,*event.direct)) {speechq::emitOwned(L"Navigation action is unavailable or retired. Request the route again.",header,"utility-reply",false,false);return;}}
    s.pending.push_back(std::move(event));processPending();
}
unsigned actorModel(const nav::Scene& s,unsigned i) {uint16_t model=0;std::memcpy(&model,s.actors[i].bytes.data(),2);return model;}
Point actorPoint(const nav::Scene& s,unsigned i) {float p[3]{};std::memcpy(p,s.actors[i].bytes.data()+0xc,sizeof(p));return {p[0],p[1],p[2]};}
void observeMotion(const nav::Scene& before,const nav::Scene& now,std::array<bool,nav::SceneActors>& moving) {
    moving.fill(false);
    if(before.epoch!=now.epoch || before.revision!=now.revision || before.controller!=now.controller || before.primary!=now.primary ||
        before.observationSerial==now.observationSerial) return;
    for(unsigned i=0;i<std::min(before.count,now.count);++i) {
        const auto& a=before.workers[i];const auto& b=now.workers[i];
        if(!a.valid || !b.valid || a.actor<0 || a.actor!=b.actor || a.global!=b.global || a.local!=b.local || a.header!=b.header ||
            a.part>=before.partCount || b.part>=now.partCount || static_cast<unsigned>(a.actor)>=std::min(before.actorCount,now.actorCount)) continue;
        const auto& x=before.parts[a.part].span;const auto& y=now.parts[b.part].span;
        if(x.chunk!=y.chunk || x.serial!=y.serial) continue;
        moving[b.actor]=nav::destinationMoving(actorModel(before,a.actor),actorPoint(before,a.actor),before.capturedAt,
            actorModel(now,b.actor),actorPoint(now,b.actor),now.capturedAt);
    }
}
void receiveScene(const speechq::Header& header,const nav::SceneObservation& captured) {
    auto& s=owned();const auto& observation=captured.scene;
    if(observation.collisionSerial!=navCollisionSerial()) {nav::requestNavigationScene();return;}
    if((s.revision && s.revision!=observation.revision) || (s.epoch && s.epoch!=observation.epoch)) resetOwned(observation.epoch);
    observeMotion(s.observation,observation,s.moving);
    s.header=header;s.observation=observation;s.epoch=observation.epoch;s.revision=observation.revision;s.requested=captured.requested;s.ready=false;
    for(unsigned part=0;part<observation.partCount;++part) {
        const auto& fact=observation.parts[part];AtelIdentity identity;
        if(fact.bindingsExpected && !fact.identityReady && readyAtelIdentity(fact.span.chunk,identity) && identity.span.serial==fact.span.serial) {nav::requestNavigationScene();nav::navigationWaitingForData(true);return;}
    }
    nav::ComputationScope computation(nav::navigationRevisionCounter(),observation.revision);
    nav::CameraScope camera(observation.forward,observation.right,observation.cameraValid);const auto controls=copiedControlContext(observation.controls);
    for(unsigned i=0;i<observation.areaNameCount;++i) {const auto& name=observation.areaNames[i];const auto text=decodeOwnedBytes(name.bytes.data(),name.length,OwnedTextMode::Terminated,controls);s.areas[name.index]=text.empty()?std::wstring{}:text.front();}
    bool missing=false,overflow=false;auto names=s.names;names.epoch=s.epoch;names.revision=s.revision;
    std::vector<Entity> found;int activeHuntStarter=-1;
    const bool ready=nav::scanNavigationScene(observation,found,[&](int index) {
        if(index<0) return std::wstring{};const auto present=s.areas.find(index);if(present!=s.areas.end()) return present->second;
        missing=true;for(unsigned i=0;i<names.count;++i) if(names.indices[i]==index) return std::wstring{};
        if(names.count<names.indices.size()) names.indices[names.count++]=index;else overflow=true;return std::wstring{};
    },[&](int index) {return nav::scenePersonName(observation,index,controls);},&activeHuntStarter);
    if(!ready) {nav::navigationWaitingForData(true);return;}
    if(overflow) {for(const auto& event:s.pending) emit(event,L"Navigation names exceed the supported observation capacity. The command is unavailable.","navigation-data-unavailable",false);s.pending.clear();nav::navigationWaitingForData(false);return;}
    if(missing) {if(names.count!=s.names.count) {s.names=names;nav::requestNavigationAreaNames(names);}nav::navigationWaitingForData(true);return;}
    refreshOwnedPuzzleGuide(observation);avoidContactPedestals(found);guideTargets(observation,found);
    const auto& geometry=observation.geometry;
    const bool sameMesh=s.haveMesh && reach::sameGeometry(s.meshContext.geometry,geometry.geometry) && s.meshContext.swimming==geometry.swimming && s.meshContext.waterBake==geometry.waterBake && s.meshContext.waterCrossings==geometry.waterCrossings && nav::sameRouteEvents(s.meshContext.events,geometry.events) &&
        s.meshContext.collision.actorFlags==geometry.collision.actorFlags && s.meshContext.collision.actorIsControlled==geometry.collision.actorIsControlled &&
        s.meshContext.collision.remaps==geometry.collision.remaps && (!geometry.swimming || (s.meshContext.floor==geometry.floor && s.meshContext.player.y==geometry.player.y));
    if(!sameMesh) {s.mesh=nav::decodeNavigationSceneMesh(observation);s.haveMesh=true;}
    s.mesh.panels=readFloorPanels(observation);
    s.mesh.player=geometry.player;s.mesh.playerTriangle=geometry.floor;
    nav::stageFieldPassages(observation,s.mesh,found);nav::collapseInactiveDuplicates(found);
    if(activeHuntStarter!=s.activeHuntStarter && activeHuntStarter>=0 && s.selection.workerKind && s.selection.index==activeHuntStarter) s.selection={};
    s.activeHuntStarter=activeHuntStarter;
    nav::orderEntities(found,s.entities,key,s.selection.valid);
    const bool sameRows=found.size()==s.entities.size() && std::equal(found.begin(),found.end(),s.entities.begin(),
        [](const Entity& a,const Entity& b) {return key(a)==key(b);});
    const bool checkingAllowed=nav::reachabilityRefreshAllowed(observation.allowed,observation.control,observation.message);
    if(checkingAllowed) {
        s.list.observe(observation.epoch,sameRows);
        if(s.list.requestConfirmation()) nav::requestNavigationScene();
    }
    const bool sameFacts=reach::sameContext(s.meshContext,geometry);
    const bool samePausedRoom=!checkingAllowed && s.meshContext.roomState==geometry.roomState &&
        reach::sameGeometry(s.meshContext.geometry,geometry.geometry) && nav::sameRouteEvents(s.meshContext.events,geometry.events) &&
        s.meshContext.collision.remaps==geometry.collision.remaps;
    nav::keepVerdicts(found,s.entities,key,sameFacts || samePausedRoom);
    s.entities=std::move(found);s.selected=0;
    s.meshContext=geometry;
    if(checkingAllowed) requestOwnedReachability(observation,s.entities);
    else retireOwnedReachability();
    auto rows=filtered();bool kept=false;for(unsigned i=0;i<rows.size();++i) if(s.selection.valid && key(*rows[i])==s.selection) {s.selected=i;kept=true;break;}
    const bool lostSelection=s.selection.valid && !kept && nav::selectionLossSpoken(observation.allowed,observation.control);
    const bool absent=lostSelection && std::none_of(s.entities.begin(),s.entities.end(),[&](const Entity& e) {return key(e)==s.selection;});
    s.ready=true;
#ifdef FFX_DEV_UTILITIES
    serviceSceneDump(observation,s.entities);
#endif
    const std::wstring pedestal=s.selected<rows.size() && rows[s.selected]->pushControl?instruction(*rows[s.selected]):std::wstring{};
    const bool hadRoute=navRouteKnown();updateOwnedNavAudio(observation,s.mesh,s.entities,header,pedestal,activeHuntStarter);
    if(lostSelection && !(hadRoute && absent && navRouteKnown())) {
        s.selection={};
        if(hadRoute && navRouteKnown()) loseNavRoute(L"destination unavailable");
        else if(!hadRoute) speechq::emitOwned(L"Target lost: destination unavailable",header,"navigation-target-lost",false,false);
    }
    if(observation.pedestal.armed && observation.control) for(const auto& e:s.entities) if(e.worker==observation.pedestal.worker && e.id==observation.pedestal.id && e.pushControl==observation.pedestal.control) {nav::submitNavigationIntent(observation,e,nav::Intent::UpdatePedestal,autoWalkInputRevision(),nav::navigationIntentRevision());break;}
    processPending();
}
void maintenance() {
    retirePuzzleGuideTargets();
    if(!storage.ready()) return;auto& s=owned();if(s.revision && s.revision!=nav::navigationObservationRevision()) {resetOwned(generation());return;}
    if(s.ready && applyOwnedReachability(s.observation,s.entities)) {
        const auto rows=filtered();s.selected=0;bool kept=false;for(unsigned i=0;i<rows.size();++i) if(s.selection.valid && key(*rows[i])==s.selection) {s.selected=i;kept=true;break;}
        if(s.selection.valid && !kept && !nav::selectionLossSpoken(s.observation.allowed,s.observation.control)) recordLog("navigation selection hidden while the game holds the field; kept until control returns");
        else if(s.selection.valid && !kept) {
            // Keep the list order so the verdict stays matched to its row, and move to the neighbour in the direction of travel.
            std::wstring name;for(const auto& e:s.entities) if(key(e)==s.selection) {name=label(e);break;}
            const int next=nav::rowAfterLoss(s.entities,s.selection,key,visible,s.step);s.selection={};
            if(navRouteKnown()) loseNavRoute(L"destination unreachable");
            else speechq::emitOwned(name.empty()?L"Target lost: destination unreachable":name+L" is unreachable",s.header,"navigation-target-lost",false,false);
            if(next>=0) {const Pending event{s.header,{},{}};s.selected=static_cast<unsigned>(next);announce(event,false);lockSelected();beacon(event);}
        }
    }
}
void enqueue(nav::Query query,bool shift=false,bool cancel=false) {
    if(cancel) nav::cancelNavigationCommand();
    nav::submitNavigationQuery(query,shift);
}
void pathKey(bool shift) {
    // Backslash again during a walk stops it rather than re-reading and restarting the route.
    if(!shift && toggleAutoWalkOff()) {
        // Momentum can still issue moves until the next physical input poll.
        nav::invalidateNavigationIntents();cancelPedestal();clearNavRoute();
        // Canceling an active push can retire a second movement mask.
        canceledWalkInput.store(autoWalkInputRevision(),std::memory_order_release);return;
    }
    if(inBattle()) output(L"Field navigation is unavailable in battle",true,"navigation-path");
    else if(!interested.load(std::memory_order_acquire) && !nav::navigationDataPending()) output(L"No entity selected",true,"navigation-path");
    else if(scene && setting(Setting::AutoWalk))
        output(nav::routeStartRefusal(true,false,false,false,false,false),true,"navigation-action-refused");
    else enqueue(nav::Query::Path,shift,true);
}
void gilKey(bool) {using Getter=unsigned(__cdecl*)();const auto value=reinterpret_cast<Getter>(address(0x384f40))();TextPlan plan;prepareTextPlan(plan,"current-gil");plan.headline=planConcat(plan,planInteger(plan,value),planLiteral(plan,L" Gil"));commitTextPlan(plan);}
void capture(Event&) {
    // The same free-search flag used by M owns movement on every entry route.
    // Field loops cannot use its cursor as a walking actor. Other mod sounds
    // (including explicit F8 previews) retain their independent event gates.
    const bool now=airshipNavigationUiActive();
    setFieldAudioAllowed(!now);
    if(now) return;
    captureNavCamera();
    nav::captureRequestedNavigationScene(true);captureWallCues();nav::dispatchNavigationIntents();
}
bool observationNeeded() {return interested.load(std::memory_order_acquire) || nav::navigationDataPending() || navRouteKnown() || ownedGuideRefreshDeferred();}
void actorEvent(Event&) {finishMapArrival();if(observationNeeded()) nav::requestNavigationScene();}
#ifdef FFX_DEV_UTILITIES
void traceMovementInput(const char* reason) {
    recordLog("producer=navigation-blocked mode=manual event=input reason=%s held=%d,%d previous=%d,%d",
        reason,heldDirection.x,heldDirection.y,blocked->held.x,blocked->held.y);
}
#endif
constexpr double halfOctantCos=.9238795325112867; // 22.5 degrees
constexpr unsigned digitalOverlapFrames=8; // About 267 ms at 30 input updates per second.
bool turnedFrom(const HeldDirection& prior,const HeldDirection& current=heldDirection) {
    if(prior.x==current.x && prior.y==current.y) return false;
    const double dot=double(prior.x)*current.x+double(prior.y)*current.y;
    return dot<std::hypot(prior.x,prior.y)*std::hypot(current.x,current.y)*halfOctantCos;
}
bool pedestalMovement() {
    return navContactHoldWorker.load(std::memory_order_acquire)>=0 || pedestalOwnsMovement();
}
bool canceledWalkCoasting() {
    return canceledWalkInput.load(std::memory_order_acquire)==autoWalkInputRevision();
}
bool manualFieldMovement() {
    return !scene && !inBattle() && !airshipNavigationUiActive() && !autoWalkActive() &&
        !pedestalMovement() && !canceledWalkCoasting() && !nativeFieldControlReason();
}
// Collision can report a pinned actor's corrections as accepted travel on
// every update of a hold. Compare where the actor went across the last
// updates with the distance it asked for. A bounce stays inside that share.
// Round 47 logged 0.51 for one bounce at full request and nothing for an
// oblique hold, so a wider bounce is tested across a longer window.
constexpr unsigned pinnedWindows[]={8,16,32}; // About 0.27, 0.53 and 1.07 s at 30 movement updates per second.
constexpr unsigned pinnedHistory=32;
constexpr double pinnedShare=.05;
// One free run update covers 1.9. A lift after less net travel than this
// still belongs to the refused diagonal.
constexpr double foldTravel=.6;
struct PinnedHold {
    HeldDirection held{};
    Point start[pinnedHistory]{};
    double request[pinnedHistory]{};
    unsigned count=0;

    bool update(const Event& e,Point player,double requested,bool manual) {
        if(!manual || !heldDirection.active() || !e.before[1] || !(requested>.05)) {
            count=0;
            return false;
        }
        if(!count || turnedFrom(held)) {count=0;held=heldDirection;}
        start[count%pinnedHistory]={e.values[0],e.values[1],e.values[2]};
        request[count%pinnedHistory]=requested;
        ++count;
        for(unsigned window:pinnedWindows) {
            if(count<window) break;
            const auto& origin=start[(count-window)%pinnedHistory];
            double asked=0,extent=distanceXZ(player,origin);
            for(unsigned i=1;i<=window;++i) {
                const auto at=(count-i)%pinnedHistory;
                asked+=request[at];
                extent=std::max(extent,distanceXZ(start[at],origin));
            }
            if(extent<asked*pinnedShare) return true;
        }
        return false;
    }
};
PinnedHold pinnedHold;
#ifdef FFX_DEV_UTILITIES
constexpr double pressTravel=.05;
// The press and its first collision can overlap. Keep both samples on
// the game thread and send only the completed scalar snapshot to the worker.
struct PressSample {
    enum Kind {Press,Diagonal,FirstHold} kind=Press;
    HeldDirection held{},latched{};
    Point start{};
    double net=0,extent=0,asked=0,firstDiagonal=-1;
    double firstX=0,firstZ=0,lastX=0,lastZ=0,maxRequest=0,maxAccepted=0;
    unsigned frames=0,moves=0,flagged=0,requested=0;
    int firstTravel=-1,pinned=-1;
    bool control=false;

    void begin(Kind type,Point player) {
        *this={type,heldDirection,{},player};
        frames=1;
        if(blocked && !blocked->walking) latched=blocked->held;
    }
    void movement(const Event& e,double request,double accepted,bool pinnedNow) {
        if(!frames) return;
        lastX=e.values[3];lastZ=e.values[4];
        if(!moves) {
            firstX=lastX;firstZ=lastZ;
            if(frames==1 && held.x && held.y) firstDiagonal=accepted;
        }
        ++moves;
        if(e.before[1]) ++flagged;
        if(request>.05) ++requested;
        asked+=request;
        maxRequest=std::max(maxRequest,request);
        maxAccepted=std::max(maxAccepted,accepted);
        if(pinnedNow && pinned<0) pinned=static_cast<int>(frames);
    }
    void finish();
    // A press sample covers the pinned window. It ends early only after
    // travel that can reach another obstruction.
    void input(Point player) {
        if(!frames) return;
        net=distanceXZ(player,start);
        extent=std::max(extent,net);
        if(frames==1 && held.x && held.y && !moves) firstDiagonal=net;
        if(firstTravel<0 && net>=pressTravel) firstTravel=static_cast<int>(frames);
        if(!heldDirection.active() || (kind!=FirstHold &&
            (net>=UnitsPerStep*.1 || turnedFrom(held) || frames>=40))) finish();
        else ++frames;
    }
};
PressSample pressSample,firstHold;

// This record exceeds recordLog's 16 scalar arguments. Use its existing
// bounded packet and worker formatter without enlarging every log entry.
void formatPressSample(const LogCapture& packet,char* output,size_t capacity) {
    PressSample s;
    std::memcpy(&s,packet.data.data(),sizeof(s));
    char latched[40]="none";
    if(s.latched.active()) sprintf_s(latched,"%d,%d",s.latched.x,s.latched.y);
    _snprintf_s(output,capacity,_TRUNCATE,
        "producer=navigation-blocked mode=manual event=press-sample kind=%s held=%d,%d latched=%s "
        "frames=%u firstTravel=%d idle=%u moves=%u flagged=%u requested=%u firstRequest=%.3f,%.3f "
        "lastRequest=%.3f,%.3f firstMagnitude=%.3f maxRequest=%.3f maxAccepted=%.3f net=%.3f extent=%.3f asked=%.3f "
        "firstDiagonal=%.3f control=%d pinned=%d",
        s.kind==PressSample::FirstHold?"first-hold":s.kind==PressSample::Diagonal?"diagonal":"press",
        s.held.x,s.held.y,latched,s.frames,s.firstTravel,s.firstTravel<0?s.frames:unsigned(s.firstTravel-1),
        s.moves,s.flagged,s.requested,s.firstX,s.firstZ,s.lastX,s.lastZ,std::hypot(s.firstX,s.firstZ),s.maxRequest,s.maxAccepted,s.net,
        s.extent,s.asked,s.firstDiagonal,s.control,s.pinned);
}
void PressSample::finish() {
    if(const auto handler=logCaptureHandler.load(std::memory_order_acquire)) {
        control=manualFieldMovement();
        LogCapture packet;
        static_assert(std::is_trivially_copyable_v<PressSample> && sizeof(PressSample)<=LogDataLimit);
        GetSystemTimeAsFileTime(&packet.timestamp);
        packet.formatter=formatPressSample;
        packet.used=sizeof(*this);packet.byteCost=packet.used+16;
        std::memcpy(packet.data.data(),this,sizeof(*this));
        handler(packet);
    }
    frames=0;
}
void samplePressInput(const HeldDirection& previous) {
    // A second digital key can arrive long after the first press sample
    // closed. Capture the first diagonal update even if the actor slides.
    const bool diagonal=!heldDirection.stick && heldDirection.x && heldDirection.y &&
        (previous.x!=heldDirection.x || previous.y!=heldDirection.y);
    const bool fresh=heldDirection.active() && !previous.active();
    if(!pressSample.frames && !firstHold.frames && !fresh && !diagonal) return;
    if(!logCaptureHandler.load(std::memory_order_acquire)) return;
    const auto player=playerPosition();
    pressSample.input(player);
    firstHold.input(player);
    if((fresh || diagonal) && manualFieldMovement())
        pressSample.begin(fresh?PressSample::Press:PressSample::Diagonal,player);
}
#endif
// The native aggregate sees both keyboard bindings and the D-pad. Observe
// releases here even when there is no movement call between two presses.
void fieldMovementInput(Event&) {
    if(!nativeGameThread()) return;
    uint16_t held=0;
    if(!copy(address(pedestal_rva::Held),&held,sizeof(held))) return;
    const unsigned bits=held>>12; // Up, Right, Down, Left.
    int x=0,y=0;
    if(!fieldMovementStick(x,y) && !bits && heldDirection.stick) return;
    const auto previous=heldDirection;
    // Use the manual takeover threshold to start, half for a clear release.
    const int threshold=heldDirection.stick?2500:5000;
    if(std::abs(x)>=threshold || std::abs(y)>=threshold) heldDirection={x,y,true};
    else heldDirection={int((bits>>1)&1)-int((bits>>3)&1),int(bits&1)-int((bits>>2)&1)};
    // Count from the key change, not from an eventual collision. A long
    // diagonal approach must allow a new turn immediately on reaching a wall.
    if(!heldDirection.stick && heldDirection.x && heldDirection.y) {
        if(previous.x!=heldDirection.x || previous.y!=heldDirection.y) {
            heldDirection.overlap=digitalOverlapFrames;
            overlapOrigin=playerPosition();
        } else if(previous.overlap) heldDirection.overlap=previous.overlap-1;
    }
    // A release ends the push even when no movement update runs before the next press.
    if(!heldDirection.active()) pinnedHold.count=0;
#ifdef FFX_DEV_UTILITIES
    samplePressInput(previous);
#endif
    if(!blocked || blocked->walking || !blocked->held.active()) return;
    if(!heldDirection.active()) {
        if(!previous.active()) return;
        blocked->released=true;
#ifdef FFX_DEV_UTILITIES
        traceMovementInput("release");
#endif
        return;
    }
    if(blocked->released) {
#ifdef FFX_DEV_UTILITIES
        if(!previous.active()) traceMovementInput("press");
#endif
        return;
    }
    if(blocked->turned) return;
    // Overlapping keys can give several diagonal field updates before one
    // key lifts. The diagonal already spoke for this turn. Jitter against
    // the wall is not travel, so measure from where the diagonal began.
    const bool lift=!previous.stick && previous.x && previous.y && !heldDirection.stick &&
        (!heldDirection.x || !heldDirection.y) && (heldDirection.x==previous.x || heldDirection.y==previous.y);
    if(previous.overlap && lift &&
        (blocked->slides.hits || distanceXZ(playerPosition(),overlapOrigin)<foldTravel)) {
#ifdef FFX_DEV_UTILITIES
        traceMovementInput("settled");
#endif
        blocked->held=heldDirection;
        return;
    }
    // The two key-ups can straddle one poll. Keep the diagonal latched
    // until the next input sample confirms a cardinal or a full release.
    if(lift && slideHook) return;
    // A player can probe along a wall and turn back before the next refusal.
    blocked->turned=turnedFrom(blocked->held);
#ifdef FFX_DEV_UTILITIES
    if(blocked->turned) traceMovementInput("turn");
#endif
}
enum class Contact {Same,First,Press,Turn,RequestedTurn,Forward,Edge};
Contact manualContact(MovementBlock& block,Point player,const Event& e,double requested,bool refused,bool native) {
    if(refused && heldDirection.active()) {
        if(block.released || !block.held.active()) return Contact::Press;
        if(block.turned) {
            // A direct digital reversal still sends decaying requests into
            // the old wall. Wait for the mover to change direction or wall.
            if(native && !heldDirection.stick && !block.held.stick &&
                heldDirection.x==-block.held.x && heldDirection.y==-block.held.y &&
                block.direction.x*e.values[3]+block.direction.z*e.values[4]>0 &&
                !slide.contacts.newEdge(block.slides,true)) return Contact::Same;
            return Contact::Turn;
        }
    }
    // A slide can travel arbitrarily far along a wall. Follow its local
    // seams so a long curve and either side of a retry stay one contact.
    if(native) {
        if(!refused) return Contact::Same;
        // A failed vertex read still proves contact. Learn its identity
        // silently once readable instead of announcing the hit twice.
        if((!block.slides.hits || block.slides.known()) && slide.contacts.newEdge(block.slides,true))
            return Contact::Edge;
        if(slide.contacts.newEdge(block.slides)) block.slides=slide.contacts;
        return Contact::Same;
    }
    auto& axis=block.direction;
    const double rx=e.values[3],rz=e.values[4];
    // A camera-relative hold can acquire a new world axis. Count the first
    // free stride, but never infer a cut from a refused or deflected request.
    if(!refused && block.held.active() && !block.released && !block.turned && requested>.05 &&
        axis.x*rx+axis.z*rz<requested*halfOctantCos) {
        const double mx=player.x-e.values[0],mz=player.z-e.values[2];
        const double along=(mx*rx+mz*rz)/requested;
        if(along>=requested*.5 && along>=std::hypot(mx,mz)*halfOctantCos) {
            axis={rx/requested,0,rz/requested};
            const double x=e.values[0]-block.position.x,z=e.values[2]-block.position.z;
            block.excludedForward=x*axis.x+z*axis.z;
            block.lateralOrigin=x*axis.z-z*axis.x;
        }
    }
    const double dx=player.x-block.position.x,dz=player.z-block.position.z;
    const double forward=dx*axis.x+dz*axis.z,lateral=dx*axis.z-dz*axis.x;
    // Even a shallow slide can travel far along the requested axis.
    // Restart the measurement outside the pose tolerance, but never lower
    // the forward baseline for collision push-back.
    if(std::abs(lateral-block.lateralOrigin)>.1) {
        block.lateralOrigin=lateral;
        block.excludedForward=std::max(block.excludedForward,forward);
    }
    if(!refused) return Contact::Same;
#ifdef FFX_DEV_UTILITIES
    block.advance=forward-block.excludedForward;
#endif
    if(!heldDirection.active()) {
        if(block.held.active()) return Contact::Same; // Coasting after a release.
        if(axis.x*e.values[3]+axis.z*e.values[4]<requested*halfOctantCos) return Contact::RequestedTurn;
    }
    // Test at the next refusal, after a ledge bounce can return to its
    // starting point. Require at least a tenth of a spoken step in free travel.
    // A reversal may change the axis twice in one bounce. The original
    // contact still has to be behind us by a meaningful distance.
    constexpr double travel=UnitsPerStep*.1;
    if(forward-block.excludedForward>=travel && distanceXZ(player,block.position)>=travel) return Contact::Forward;
    block.excludedForward=std::max(block.excludedForward,forward);
    return Contact::Same;
}
#ifdef FFX_DEV_UTILITIES
void traceMovementBlock(Contact contact,bool walking,Point player,const Event& e,double accepted,bool pinned,const char* suppressed=nullptr) {
    // Only the diagnostic is throttled. recordLog copies a bounded packet
    // for the log worker, which handles formatting and file access.
    // Keep every cue and input edge. Sample one repeated refusal per
    // contact. Unlatched assistance has no contact to carry that limit.
    if(suppressed) {
        if(blocked) {
            if(blocked->tracedRefusal) return;
            blocked->tracedRefusal=true;
        } else {
            static ULONGLONG last=0;
            const auto now=GetTickCount64();
            if(last && now-last<100) return;
            last=now;
        }
    }
    const char* reason=walking?"consecutive-refusals":"first";
    if(contact==Contact::Press) reason="new-press";
    if(contact==Contact::Turn) reason="turn";
    if(contact==Contact::RequestedTurn) reason="requested-turn";
    if(contact==Contact::Forward) reason="forward";
    if(contact==Contact::Edge) reason="edge";
    const auto prior=blocked.value_or(MovementBlock{player});
    const double dx=player.x-prior.position.x,dz=player.z-prior.position.z;
    recordLog("producer=navigation-blocked mode=%s event=%s reason=%s held=%d,%d previous=%d,%d request=%.3f,%.3f accepted=%.3f delta=%.3f,%.3f advance=%.3f axis=%.3f,%.3f pinned=%d",
        walking?"auto":"manual",suppressed?"suppressed":"cue",suppressed?suppressed:reason,
        heldDirection.x,heldDirection.y,prior.held.x,prior.held.y,e.values[3],e.values[4],
        accepted,dx,dz,prior.advance,prior.direction.x,prior.direction.z,pinned);
}
#endif
#if defined(FFX_DEV_UTILITIES) || defined(FFX_READER_TEST)
void traceSlide(const Event& e,Point player,unsigned flags,Contact contact) {
    const auto hits=slide.contacts.hits;
    if(!logCaptureHandler.load() || (!hits && !e.before[3] && !heldDirection.active())) return;
    const auto* changed=contact==Contact::Edge?slide.contacts.newEdge(blocked->slides,true):nullptr;
    const auto edge=changed?*changed:hits?slide.contacts.edges[0]:nav::SlideEdge{};
    recordLog("producer=navigation-blocked event=slide hits=%u corner=%d request=%.3f,%.3f delta=%.3f,%.3f "
        "edge=%d,%d,%d/%d,%d,%d s=%.6f flagsBefore=0x%x flagsAfter=0x%x collisionMode=%u",
        hits,hits==4,e.values[3],e.values[4],player.x-e.values[0],player.z-e.values[2],
        edge.a[0],edge.a[1],edge.a[2],edge.b[0],edge.b[1],edge.b[2],read<float>(address(0xf01a50)),
        static_cast<unsigned>(e.before[2]),flags,read<unsigned>(address(slide_rva::CollisionMode)));
}
#endif
void movementBefore(Event& e) {
    slide.player=0;
    e.before[3]=slide.contacts.hits;
    slide.contacts.hits=0;
    if(inBattle() || scene || airshipNavigationUiActive()) return;const auto player=playerActor();if(!player || !read<uint16_t>(player+2)) return;
    e.before[0]=player;e.values[0]=read<float>(player+0xc);e.values[1]=read<float>(player+0x10);e.values[2]=read<float>(player+0x14);e.values[3]=read<float>(player+0x4c);e.values[4]=read<float>(player+0x54);
    e.before[2]=read<unsigned>(player+0x194);e.before[1]=(e.before[2]&0x200)!=0;
    if(slideHook && player==read<uintptr_t>(address(0xf00740))) slide.player=player;
}
void movementAfter(Event& e) {
    slide.player=0;
    if(inBattle() || scene || airshipNavigationUiActive() || !e.before[0] || static_cast<uintptr_t>(e.before[0])!=playerActor()) return;
    const auto player=playerPosition();const double requested=std::hypot(e.values[3],e.values[4]),accepted=distanceXZ(player,{e.values[0],e.values[1],e.values[2]});
    // Only a new blocked pose reads the copied leg. A read on every movement
    // update spent the held copy that the walk's own read relies on.
    const bool walking=autoWalkActive();
    // Any stop, including arrival, can leave its injected keys in the native
    // held aggregate. Only physical input after the last walking update
    // makes a refusal manual.
    if(walkMoved && !walking) canceledWalkInput.store(walkInput,std::memory_order_release);
    walkMoved=walking;
    if(walking) walkInput=autoWalkInputRevision();
    const auto flags=slideHook?read<unsigned>(static_cast<uintptr_t>(e.before[0])+0x194):0;
    // A push is applied inside the mover. Prefer any actual edge hit,
    // including one on the second pass, to the actor displacement.
    // Bit 0x20 can outlast the push. A free step with the requested pose
    // provides no actor correction and must not feed the pinned history.
    const bool npc=slideHook && !walking && !slide.contacts.hits && (flags&0x20) &&
        (player.x!=e.values[0]+e.values[3] || player.z!=e.values[2]+e.values[4]);
    const bool native=slideHook && !walking && !npc;
    const bool obstructed=!native && e.before[1] && requested>.05 && accepted<std::min(.05,requested*.02);
    // An assisted push can take several refused steps into the pedestal
    // before handoff. Only stray touches publish a contact hold.
    const bool pedestal=pedestalMovement();
    const bool coasting=!walking && canceledWalkCoasting();
    // A single refused step can precede a recoverable pedestal handoff.
    // Confirm it on the next movement only for assisted steering.
    const bool manual=!walking && !pedestal && !coasting && (!slideHook || heldDirection.active());
    const bool sustained=obstructed && (manual || (walking && !pedestal && refusedWalkStep));
    refusedWalkStep=walking && obstructed && !pedestal;
    // A pinned manual hold counts as refused even when no single update does.
    const bool pinned=pinnedHold.update(e,player,requested,manual && !native);
    const bool hit=native && manual && e.before[1] && slide.contacts.hits;
    const bool refused=hit || sustained || pinned;
    if(blocked && (blocked->walking!=walking || pedestal || coasting || (walking && !sustained))) blocked.reset();
    auto contact=blocked?Contact::Same:Contact::First;
    if(blocked && !walking) contact=manualContact(*blocked,player,e,requested,refused,native);
#if defined(FFX_DEV_UTILITIES) || defined(FFX_READER_TEST)
    if(slideHook) traceSlide(e,player,flags,contact);
#endif
#ifdef FFX_DEV_UTILITIES
    if(refused && contact==Contact::First && !walking && heldDirection.active() && !firstHold.frames && logCaptureHandler.load())
        firstHold.begin(PressSample::FirstHold,{e.values[0],e.values[1],e.values[2]});
    pressSample.movement(e,requested,accepted,pinned);
    firstHold.movement(e,requested,accepted,pinned);
#endif
    // A script can also hit an edge. Require player control for native
    // manual contact and for the displacement window.
    if(refused && contact!=Contact::Same && ((sustained && !npc) || !nativeFieldControlReason())) {
        NavLeg leg;
        const bool settling=walking && navLeg(leg) && (leg.arrived || leg.pendingObservation) && inInteractionZone(leg.target.zone,player);
#ifdef FFX_DEV_UTILITIES
        if(!settling) traceMovementBlock(contact,walking,player,e,accepted,pinned);
#endif
        const Point axis=requested>0?Point{e.values[3]/requested,0,e.values[4]/requested}:Point{};
        MovementBlock next{player,axis,heldDirection,walking};
        if(hit) {
            next.slides=slide.contacts;
            if(contact==Contact::Edge) next.slides.rememberCorner(blocked->slides);
        }
        blocked=next;
        if(!settling) output(L"Movement blocked",false,"navigation-blocked");
#ifdef FFX_DEV_UTILITIES
        else traceMovementBlock(contact,walking,player,e,accepted,pinned,"arrival");
    } else if(obstructed || pinned || hit) {
        const char* reason=pedestal?"pedestal":coasting?"canceled-walk":!refused?"first-assisted-refusal":
            contact!=Contact::Same?"control":blocked && blocked->released?"released":"same-contact";
        traceMovementBlock(contact,walking,player,e,accepted,pinned,reason);
#endif
    }
    if(observationNeeded()) nav::requestNavigationScene();captureWallCues();
}
void wallBefore(Event& e) {if(e.args[0]>64) return;using Getter=unsigned(__cdecl*)(unsigned);e.before[0]=reinterpret_cast<Getter>(address(0x43e960))(static_cast<unsigned>(e.args[0]));e.before[1]=1;}
void collisionChanged(Event&) {
    // Invalidate copied legs before another input poll can reuse their mask.
    // Only a fresh scene can publish a route for this new collision state.
    navCollisionRevision.fetch_add(1,std::memory_order_acq_rel);pauseNavRouteAudio();refreshNavCollision();
}
void wallAfter(Event& e) {if(!e.before[1] || inBattle()) return;using Getter=unsigned(__cdecl*)(unsigned);if(static_cast<unsigned>(e.before[0])!=reinterpret_cast<Getter>(address(0x43e960))(static_cast<unsigned>(e.args[0]))) collisionChanged(e);}
void panelScriptBefore(Event& e) {
    if(!nativeGameThread()) return;
    // The first Dome scene can be captured inside a call that began before
    // its chunk was known. Mark the scope even then, without reading a worker.
    e.before[0]=1;e.before[1]=floorPanelScriptActive.exchange(true);
    const auto chunk=floorPanelChunk.load(std::memory_order_acquire);
    if(!chunk) return;
    uintptr_t owner=0;uint16_t local=0;
    const bool known=copy(e.args[0]+4,&owner,sizeof(owner)) && owner &&
        (owner!=chunk || copy(e.args[0]+0x2e,&local,sizeof(local)));
    // Other callers, including the pedestal scripts, can change the same
    // pattern bindings.
    e.before[2]=chunk;e.before[3]=known;
}
void panelScriptAfter(Event& e) {
    if(!e.before[0]) return;
    // The native input gate stays closed through the entire nested call.
    // Compare the current state once before later movement can use it.
    if(e.before[2]) nav::panelScriptFinished(e.before[3]!=0);
    floorPanelScriptActive.store(e.before[1]!=0,std::memory_order_release);
}
void interactionBefore(Event& e) {e.before[0]=read<uint8_t>(e.args[0]+0xab);}
void interactionAfter(Event& e) {if(observationNeeded() && e.before[0]!=read<uint8_t>(e.args[0]+0xab)) {
    const auto chunk=floorPanelChunk.load(std::memory_order_acquire);
    if(chunk && ((e.before[0]^read<uint8_t>(e.args[0]+0xab))&0x20) && read<uintptr_t>(e.args[0]+4)==chunk)
        floorPanelRevision.fetch_add(1,std::memory_order_acq_rel);
    nav::requestNavigationScene();
}}
}
void navigationReachabilityChanged() {if(interested.load()) nav::requestNavigationScene();}
void refreshNavigation() {enqueue(nav::Query::Refresh);}
#ifdef FFX_DEV_UTILITIES
bool devNavigationSelect(const wchar_t* text,bool walk) {
    if(!nativeGameThread()) return false;
    if(walk) nav::cancelNavigationCommand();
    NativeRouteTarget target{};wcsncpy_s(target.name.data(),target.name.size(),text,_TRUNCATE);testTarget.publish(target);interested.store(true,std::memory_order_release);
    return nav::submitNavigationQuery(walk?nav::Query::TestWalk:nav::Query::TestSelect);
}
bool devNavigationDump(const wchar_t* name) {
    if(!nativeGameThread()) return false;
    NativeRouteTarget target{};wcsncpy_s(target.name.data(),target.name.size(),name,_TRUNCATE);dumpName.publish(target);dumpRequested.fetch_add(1,std::memory_order_release);
    interested.store(true,std::memory_order_release);nav::requestNavigationScene();return true;
}
#endif
void refreshSelectedBeacon() {enqueue(nav::Query::Beacon);}
bool requestNavigationAssistRoute() {return nav::submitNavigationQuery(nav::Query::AssistRoute);}
void requestNavigationAssistInstruction() {enqueue(nav::Query::AssistInstruction);}
void resetNavigation() {
#ifdef FFX_DEV_UTILITIES
    pressSample={};firstHold={};
#endif
    heldDirection={};overlapOrigin={};pinnedHold={};slide={};blocked.reset();refusedWalkStep=walkMoved=false;canceledWalkInput=~0u;
    if(floorPanelChunk.exchange(0)) floorPanelRevision.fetch_add(1);
    floorPanelScriptActive=false;floorPanelScriptDirty=false;
    nav::invalidateNavigationIntents();nav::resetNavigationObservations();resetReachability();
    suspendAutoWalk();cancelPedestal();resetNavigationScripts();resetNavAudio();interested=false;
}
void prepareNavigationScriptRetirement();void prepareNavRetirement();
void installNavigation() {
    storage.prepare();startPuzzleGuideTargets();prepareNavigationScriptRetirement();prepareNavRetirement();installReachability();
    // Qualified pedestal contacts own Common 005E before the generic control-loss listener.
    installPedestal();installAutoWalk();installBevelleRail();setAutoWalkResume(resumeAutoWalk);nav::startNavigationIntents();
    nav::startNavigationObservations(receiveQuery,receiveScene,resetOwned);speechq::registerDomainMaintenance(12,maintenance);onReachabilityPrepared(speechq::notifyPreparation);
    hotkey('U',[](bool shift) {enqueue(nav::Query::Filter,shift);});hotkey('G',gilKey);hotkey('M',[](bool) {announceCurrentMap();});
    hook(map_transition::EnableControl,nullptr,actorEvent);hook(0x225930,nullptr,capture);
    for(unsigned rva:{0x425010u,0x42b500u,0x426770u}) hook(rva,nullptr,actorEvent);
    hook(0x382730,nullptr,[](Event&) {setFieldAudioAllowed(!inBattle() && !airshipNavigationUiActive());resetBattle();if(interested.load()) nav::requestNavigationScene();});
    hook(0x471d10,nullptr,fieldMovementInput);
    hook(0x43e9e0,wallBefore,wallAfter);hook(0x43d3b0,movementBefore,movementAfter);hook(0x45bf70,interactionBefore,interactionAfter);hook(0x45c140,interactionBefore,interactionAfter);
    slideHook=nativeProfile==NativeProfile::Installed && extendedAddresses.count(slide_rva::Enter) &&
        hook(slide_rva::Enter,[](Event& e){slide.enter(e);},nullptr);
    recordLog("navigation wall contact: native-slide=%d",slideHook);
    hook(0x43ea00,nullptr,collisionChanged);hook(0x464180,panelScriptBefore,panelScriptAfter);
    hotkey(VK_OEM_3,[](bool shift) {enqueue(nav::Query::Scan,shift,true);});hotkey(VK_OEM_6,[](bool shift) {if(!inBattle()) enqueue(nav::Query::Next,shift,true);});hotkey(VK_OEM_4,[](bool shift) {if(!inBattle()) enqueue(nav::Query::Previous,shift,true);});
    hotkey('P',[](bool shift) {if(!inBattle()) enqueue(nav::Query::Distance,shift);});hotkey(VK_OEM_5,[](bool shift) {if(sphereGridOpen()) spherePathKey(shift);else pathKey(shift);});
}
#ifdef FFX_READER_TEST
bool navigationSelectedForTest(Entity& target) {if(nativeGameThread() || !owned().ready) return false;const auto rows=filtered();if(owned().selected>=rows.size()) return false;target=*rows[owned().selected];return true;}
unsigned navigationPendingForTest() {return static_cast<unsigned>(owned().pending.size());}
// Synthetic destinations on the captured field; execute and maintenance stay real.
bool navigationResumeForTest(const NativeRouteTarget& target,const std::vector<Entity>& entities,bool routeReady,bool quiet) {
    if(nativeGameThread() || !owned().ready || entities.empty()) return false;
    auto& s=owned();s.entities=entities;s.selected=0;lockSelected();
    s.mesh={};s.mesh.openPlane=true;s.mesh.events=s.observation.geometry.events;s.mesh.events.ready=routeReady;
    s.observation.geometryValid=true;retireOwnedReachability();requestOwnedReachability(s.observation,s.entities);
    resumeTarget.publish(target,quiet);
    Pending event{s.header,{},{}};event.query.query=nav::Query::Resume;
    event.query.manual=autoWalkInputRevision();event.query.intentRevision=nav::navigationIntentRevision();
    execute(event);return true;
}
#endif
}
