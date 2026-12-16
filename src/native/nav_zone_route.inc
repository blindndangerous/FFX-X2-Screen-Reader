// Connected-floor interaction routing, included by the zone geometry owner.
std::vector<Point> interactionRoute(const Mesh& mesh,Point player,const InteractionZone& zone,bool horizontalApproach,const char** failure) {
    const auto refused=[&](const char* reason) {if(failure) *failure=reason;return std::vector<Point>{};};
    const auto accepted=[&](std::vector<Point> route) {if(failure && !route.empty()) *failure=nullptr;return route;};
    if(failure) *failure=nullptr;
    if(!zone.valid) return refused("invalid interaction zone");
    if(!mesh.events.ready) return refused("collision events unavailable");
    if(mesh.crossWater) {
        auto route=crossWaterRoute(mesh,player,zone,horizontalApproach);
        return route.empty()?refused("no cross-water interaction route"):accepted(std::move(route));
    }
    const bool horizontal=mesh.fixedHeight && horizontalApproach;
    // Swimming controls X/Z on the native component; buoyancy owns Y. These
    // approach routes do not assert native activation or change player depth.
    if(mesh.openPlane) {
        if(interactionEndpoint(zone,player,horizontal) && !(zone.crossing && zone.shape==2)) return {player,player};
        std::vector<Point> goals;
        for(auto candidate:interactionAnchors(zone,player)) {
            candidate.y=mesh.fixedHeight?player.y:mesh.planeY;
            if(zone.crossing && zone.shape==2?!lineEndpoint(zone,candidate,horizontal):!interactionEndpoint(zone,candidate,horizontal)) continue;
            goals.push_back(candidate);
        }
        std::stable_sort(goals.begin(),goals.end(),[&](Point a,Point b) { return distanceXZ(player,a)<distanceXZ(player,b); });
        if(failure) *failure=goals.empty()?"no interaction endpoint on connected floor":"interaction approach blocked";
        for(auto goal:goals) {
            nav::checkComputation();
            auto route=avoidingRoute(mesh,player,goal,zone);
            if(!route.empty() && (!(zone.crossing && zone.shape==2) || routeCrossesLine(zone,route,horizontal))) return accepted(std::move(route));
        }
        return {};
    }
    const int start=findTriangle(mesh,player); if(start<0) return refused("player outside mapped floor");
    if(interactionEndpoint(zone,player,horizontal) && !(zone.crossing && zone.shape==2)) return {player,player};
    std::vector<double> cost(mesh.triangles.size(),std::numeric_limits<double>::infinity()); cost[start]=0;
    using Entry=std::pair<double,int>;
    std::priority_queue<Entry,std::vector<Entry>,std::greater<Entry>> pending; pending.push({0,start});
    const auto anchors=interactionAnchors(zone,player);
    // Skip endpoint tests on distant triangles, but still traverse their neighbours.
    // Two extra units cover the 1.01-unit line tolerance and boundary rounding.
    const double extent=zone.shape==2?distanceXZ(zone.center,zone.end):zone.shape==3?std::hypot(zone.width,zone.depth):0;
    const double radius=extent+std::max(0.0,zone.range)+2;
    struct Goal { double cost; Point position; int triangle; };
    std::vector<Goal> goals;
    while(!pending.empty()) {
        nav::checkComputation();
        const auto [value,at]=pending.top(); pending.pop(); if(value!=cost[at]) continue;
        const auto& triangle=mesh.triangles[at];
        if(zone.contactRadius>0 || distanceXZ(onFloor(triangle,zone.center),zone.center)<=radius) for(const auto anchor:anchors) {
            auto p=onFloor(triangle,anchor); if(mesh.fixedHeight) p.y=player.y;
            if(zone.crossing && zone.shape==2?!lineEndpoint(zone,p,horizontal):!interactionEndpoint(zone,p,horizontal)) continue;
            const double candidate=value+(at==start?distanceXZ(player,p):distanceXZ(triangle.center,p));
            if(std::isfinite(candidate)) {
                goals.push_back({candidate,p,at});
            }
        }
        for(int next:triangle.neighbours) {
            if(next<0 || static_cast<size_t>(next)>=mesh.triangles.size()) continue;
            const auto& t=mesh.triangles[next]; if(!t.valid || (t.collision!=0 && t.collision!=2)) continue;
            // Edge costs are nonnegative. Only prove a portal and its event
            // direction when this edge can improve the route to its neighbour.
            if(cost[next]<=value) continue;
            const double candidate=value+distanceXZ(triangle.center,t.center);
            if(!(candidate<cost[next])) continue;
            Point portal; if(!floorPortal(triangle,t,portal)) continue;
            if(!routeEdgeAllowed(mesh,at,next,portal,at==start?&player:nullptr)) continue;
            cost[next]=candidate; pending.push({candidate,next});
        }
    }
    std::stable_sort(goals.begin(),goals.end(),[](const Goal& a,const Goal& b) { nav::checkComputation();return a.cost<b.cost; });
    // Keep the connected floor chosen above. A fresh global lookup can pick
    // a disconnected overlapping polygon at precisely the same endpoint.
    if(failure) *failure=goals.empty()?"no interaction endpoint on connected floor":"interaction approach blocked";
    for(const auto& goal:goals) {
        nav::checkComputation();
        auto route=avoidingRoute(mesh,player,goal.position,zone,goal.triangle);
        if(!route.empty() && (zone.crossing && zone.shape==2?routeCrossesLine(zone,route,horizontal):interactionEndpoint(zone,route.back(),horizontal))) return accepted(std::move(route));
    }
    return {};
}
