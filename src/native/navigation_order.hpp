#pragma once
#include "navigation.hpp"
#include <algorithm>
#include <cmath>
#include <map>
#include <set>

namespace ffx::nav {
struct EntityKey {
    bool valid=false,workerKind=false;int index=-1;unsigned id=0,pushControl=0;
    bool operator==(const EntityKey& b) const {return valid==b.valid && (!valid || (workerKind==b.workerKind && index==b.index && id==b.id && pushControl==b.pushControl));}
    bool operator<(const EntityKey& b) const {return std::tie(valid,workerKind,index,id,pushControl)<std::tie(b.valid,b.workerKind,b.index,b.id,b.pushControl);}
};
inline EntityKey ffxEntityKey(const Entity& e) {
    // Cid's dedicated model identifies one live actor in the scene. Retain
    // selection when native story staging transfers him to another worker or
    // actor slot; route/intention ownership still revalidates the fresh worker.
    if(e.actor>=0 && e.id==0x2101 && e.category==L"NPC") return {true,false,-1,e.id,0};
    return {true,e.worker>=0,e.worker>=0?e.worker:e.actor,e.id,e.pushControl};
}
template<class Key> void orderEntities(std::vector<Entity>& found,const std::vector<Entity>& previous,Key key,bool held) {
    std::map<decltype(key(Entity{})),size_t> order;
    if(held) for(size_t i=0;i<previous.size();++i) order[key(previous[i])]=i;
    std::stable_sort(found.begin(),found.end(),[&](const Entity& a,const Entity& b) {
        const auto x=order.find(key(a)),y=order.find(key(b));
        if(x!=order.end() && y!=order.end()) return x->second<y->second;
        if(x!=order.end() || y!=order.end()) return x!=order.end();
        return a.distance<b.distance;
    });
}
// Every command rescans, which builds fresh rows. Carry each row's last verdict across by key
// until the next reachability result replaces it. A request reuses verdicts only when the context
// and every target's facts are identical; any difference (a push target's contact bounds follow
// the player's live body) started over with nothing hidden, so ] or [ landed on hidden rows.
template<class Key> void keepVerdicts(std::vector<Entity>& found,const std::vector<Entity>& previous,Key key,bool sameRoomState=true) {
    // After a room state change the old verdicts are stale; rows stay listed until checked again.
    if(!sameRoomState) {for(auto& e:found) e.unreachable=false;return;}
    std::set<decltype(key(Entity{}))> hidden;
    for(const auto& e:previous) if(e.unreachable) hidden.insert(key(e));
    for(auto& e:found) e.unreachable=hidden.count(key(e))!=0;
}
// Hide unreachable trusts a background check over the modelled walk mesh. In Besaid that check
// hid trial recesses, a glyph, the chest and the pedestal that Auto walk then reached, so rows
// the player has to interact with (authored trial controls, pedestals, chests, save spheres)
// stay listed and are only described as possibly unreachable. Other rows are still hidden.
inline bool interactionRow(const Entity& e) {return e.pushControl || e.authoredTrialControl || e.category==L"Treasure Chest" || e.category==L"Save Sphere";}
// The puzzle guide's current target is never hidden either: the guide sends the player there.
inline bool hiddenAsUnreachable(const Entity& e,bool hideUnreachable,bool guideTarget=false) {return hideUnreachable && e.unreachable && !guideTarget && !interactionRow(e);}
// The default list names only what a sighted player can see. It leaves out
// trigger zones with no drawn body ("Event" rows without an actor) and
// authored secrets ("Hidden sphere recess", "Hidden glyph"). Rows the game has
// not enabled yet (exits, seals, pedestals, chests) stay listed as "currently
// inactive", and named story events ("Tidus talks to Wakka") stay, because a
// sighted player sees them or the story sends them there. The puzzle guide's
// current target is listed even when hidden, so its step is found by name.
inline bool secretRow(const Entity& e) {return e.name.rfind(L"Hidden ",0)==0;}
inline bool hiddenUntilRevealed(const Entity& e,bool guideTarget) {return !guideTarget && (secretRow(e) || (e.category==L"Event" && e.actor<0 && e.name==L"Event"));}
// A row is the guide step's target when it comes from the step's worker in the guide's script
// part, and is a push row exactly when the step pushes (the guide's own target lookup rule).
inline bool guideStepRow(unsigned part,unsigned local,bool pushRow,unsigned stepPart,unsigned stepLocal,bool pushStep) {return part==stepPart && local==stepLocal && pushRow==pushStep;}
inline const wchar_t* reachabilityNote(const Entity& e,bool hideUnreachable) {return hideUnreachable && e.unreachable?L", may be unreachable":L"";}
// Room state for reachability: the trial script values captured for each part (sphere inserted,
// wall destroyed, door opened). Walls and doors that open mid-trial change what is reachable
// without changing the map, floor or collision gates, so cached verdicts must not outlive them.
template<class Parts> unsigned roomStateToken(const Parts& parts,unsigned count) {
    unsigned hash=2166136261u;const auto mix=[&](unsigned value) {for(unsigned i=0;i<4;++i) {hash^=(value>>(i*8))&0xffu;hash*=16777619u;}};
    for(unsigned part=0;part<count && part<parts.size();++part) {
        const auto& p=parts[part];if(!p.bindingsReady) continue;mix(part);
        for(unsigned i=0;i<p.bindings.count && i<p.bindings.rows.size();++i) {const auto& row=p.bindings.rows[i];mix(row.binding);mix(row.high);mix(row.element);mix(static_cast<unsigned>(row.value));}
    }
    return hash;
}
// Index of the selected entity among the visible rows, or -1 when it is hidden or gone.
// The selected row index counts visible rows only, so it must be found again whenever
// visibility changes (Hide unreachable toggled) or "N of M" names the wrong row.
template<class Key,class Selection,class Visible> int visibleRowOf(const std::vector<Entity>& entities,const Selection& selection,Key key,Visible visible) {
    unsigned row=0;
    for(const auto& e:entities) if(visible(e)) {if(key(e)==selection) return static_cast<int>(row);++row;}
    return -1;
}
// While Hide unreachable waits for its first verdicts every row is still visible, so a spoken
// "N of M" would give the unfiltered count and change on the next press. Omit it until settled.
inline bool rowCountSettled(bool hideUnreachable,bool checking) {return !hideUnreachable || !checking;}
// After a room change the destination set fills in over several scans, so early totals
// ("2 of 11", "5 of 23") are wrong. A total is spoken once the scanned destination count has
// held for ListSettleMs in the same map generation. Every ] or [ rescans, and a rescan can count
// one destination more or less or restart the reachability check; once the room has settled, that
// must not take the totals away again, so settling is latched per map generation and the current
// count is spoken. Turning Hide unreachable on, by U or the mod menu, waits for its first check again.
constexpr unsigned long long ListSettleMs=1500;
// The Destruction Sphere area in Djose lists several "Sphere ... currently inactive" rows at one
// spot: separate script workers for the same dormant object. An inactive row with the same name
// and category as an earlier inactive row within half a unit (and two units of height) adds
// nothing to walk to, so only the first is kept. Active rows and pedestals are never merged.
inline void collapseInactiveDuplicates(std::vector<Entity>& entities) {
    std::vector<Entity> kept;kept.reserve(entities.size());
    for(auto& e:entities) {
        const bool duplicate=e.inactive && !e.pushControl && std::any_of(kept.begin(),kept.end(),[&](const Entity& k) {
            return k.inactive && !k.pushControl && k.name==e.name && k.category==e.category &&
                std::hypot(k.position.x-e.position.x,k.position.z-e.position.z)<=.5 && std::abs(k.position.y-e.position.y)<=2;
        });
        if(!duplicate) kept.push_back(std::move(e));
    }
    entities=std::move(kept);
}
// Whether losing the selected row (hidden as unreachable, or gone from a rescan) is handled and
// spoken now. While a scene, window or scripted animation holds the field (a pedestal dropping,
// a lift riding), verdicts describe a moving player, so the selection is kept and nothing is said;
// the first command after control returns rescans and reports any real loss.
inline bool selectionLossSpoken(bool fieldOpen,bool control) {return fieldOpen && control;}
// Whether a rescan may start a new reachability check. A choice prompt freezes the player, and
// a check taken then hid 11 of 19 Djose rows until the prompt closed. While a message, scene or
// scripted freeze holds the field, the rows keep their last verdicts and no check starts.
inline bool reachabilityRefreshAllowed(bool fieldOpen,bool control,bool message) {return fieldOpen && control && !message;}
struct ListStability {
    unsigned epoch=0;size_t count=0;unsigned long long since=0;bool counted=false,checked=false,hidden=false;
    void observe(unsigned scanEpoch,size_t found,unsigned long long at) {
        if(since && scanEpoch==epoch && settled(at)) counted=true;
        if(!since || scanEpoch!=epoch) {epoch=scanEpoch;count=found;since=at;counted=checked=false;}
        else if(found!=count) {count=found;since=at;}
    }
    bool settled(unsigned long long at) const {return since && at>=since && at-since>=ListSettleMs;}
    bool totals(unsigned long long at,bool hideUnreachable,bool checking) {
        if(settled(at)) counted=true;
        if(hideUnreachable!=hidden) {hidden=hideUnreachable;checked=false;}
        if(rowCountSettled(hideUnreachable,checking)) checked=true;
        return counted && (!hideUnreachable || checked);
    }
};
// Row to select when a reachability verdict hides the selected entity. The list keeps its order:
// verdicts are matched to targets by position, so reordering would drop them and the hidden row
// would come back. A negative step picks the visible row before the lost one, otherwise the row after.
template<class Key,class Lost,class Visible> int rowAfterLoss(const std::vector<Entity>& entities,const Lost& lost,Key key,Visible visible,int step) {
    unsigned before=0,count=0;bool passed=false;
    for(const auto& e:entities) if(key(e)==lost) passed=true;else if(visible(e)) {++count;if(!passed) ++before;}
    if(!count) return -1;
    return static_cast<int>(step<0?(before+count-1)%count:before%count);
}
// After a battle the destination list is rebuilt. Find the walked destination again by
// its native id, push control and spoken label, nearest to where it was; a match farther
// than five steps (55.65 units) is treated as a different object.
template<class Label> int resumeRow(const std::vector<Entity>& rows,unsigned id,unsigned pushControl,const std::wstring& name,Point position,Label label) {
    int best=-1;double nearest=55.65;
    for(size_t i=0;i<rows.size();++i) {
        const auto& e=rows[i];if(e.id!=id || e.pushControl!=pushControl || label(e)!=name) continue;
        const double distance=std::hypot(e.position.x-position.x,e.position.z-position.z);
        if(distance<=nearest) {nearest=distance;best=static_cast<int>(i);}
    }
    return best;
}
}
