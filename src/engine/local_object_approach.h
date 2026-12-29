// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "local_exterior_path.h"
#include "local_obstacle_pocket.h"
#include <optional>

namespace swgb {
enum class LocalApproachStart { Any, Exterior, ExteriorOrSharedHull, IndependentPoint };

// 4aac07 tests the point before loading terrain or collecting nearby obstacles.
inline bool localPointWithinMoveRange(LocalPathPoint start,LocalPathPoint goal,float radius,float range) {
    const double dx=double(start[0])-goal[0], dy=double(start[1])-goal[1];
    const double reach=double(radius)+range;
    return dx*dx+dy*dy<=reach*reach;
}

// 4aaea9 queries the point with flag 0x20. A registered rectangle within
// half the mover's radius becomes the range target of the exterior search.
inline const LocalPathRect *localPointRangeObstacle(LocalPathPoint goal,float radius,
                                                     const std::vector<LocalPathRect> &bounds) {
    const float margin=radius*.5f;
    for (const auto &box:bounds) {
        if (goal[0]>=box[0]-margin && goal[0]<=box[2]+margin &&
            goal[1]>=box[1]-margin && goal[1]<=box[3]+margin) return &box;
    }
    return nullptr;
}

inline bool localPointStartsInTargetRange(LocalPathPoint start, LocalPathPoint goal,
        float radius,float range,const std::vector<LocalPathRect> &bounds) {
    const auto *box=localPointRangeObstacle(goal,radius,bounds);
    if (!box) return false;
    const float dx=std::max({0.f,(*box)[0]-start[0],start[0]-(*box)[2]});
    const float dy=std::max({0.f,(*box)[1]-start[1],start[1]-(*box)[3]});
    // Starts inside the expanded rectangle run the interior search first.
    return (dx>radius || dy>radius) && std::hypot(dx,dy)<=radius+range+.0001f;
}

// 4abe40 searches a connected obstacle hull containing both the mover and its
// requested waypoint. An object-targeted movement child can finish at any node
// within reach of its target; the waypoint itself may be occupied.
inline LocalPocketSearch localObjectApproachPath(LocalPathPoint start, LocalPathPoint goal,
        const LocalPathRect &limits, float moverRadius, const std::vector<LocalPathRect> &bounds,
        const LocalPathRect &targetBounds, float range = 0.f,
        const std::vector<LocalPathRect> &blockedTiles = {},
        LocalApproachStart allowedStart=LocalApproachStart::Any,
        std::vector<LocalPathRect> expanded={},LocalSearchWindow *window=nullptr,bool blockedWaypoint=false,
        bool returningToStump=false) {
    expanded.reserve(bounds.size() + blockedTiles.size());
    if (expanded.empty()) for (const auto &b : bounds)
        expanded.push_back({b[0]-moverRadius,b[1]-moverRadius,b[2]+moverRadius,b[3]+moverRadius});
    // The map contributes row strips to the merged hull. Only registered
    // objects contribute interior faces and participate in smoothing.
    for (const auto &b : blockedTiles)
        expanded.push_back({b[0]-moverRadius,b[1]-moverRadius,b[2]+moverRadius,b[3]+moverRadius});
    const auto groups=localObstacleComponents(expanded);
    // An object registered in the tile grid can share a boundary with the origin of its next local leg.
    const bool solidGoal=std::any_of(blockedTiles.begin(),blockedTiles.end(),[&](const auto &box) {
        return localRectContains(box,goal);
    });
    const auto containsStart=solidGoal ? localHullContainsByRay : localHullContains;
    std::vector<local_exterior::Polygon> polygons;
    std::optional<size_t> origin, destination;
    for (const auto &group:groups) {
        std::vector<LocalPathRect> boxes;
        for (size_t j:group) boxes.push_back(expanded[j]);
        auto hull=localObstacleHull(boxes);
        if (!origin && containsStart(hull,start)) origin=polygons.size();
        if (!destination && localHullContains(hull,goal)) destination=polygons.size();
        polygons.push_back(std::move(hull));
    }
    const bool independentPoint=allowedStart==LocalApproachStart::IndependentPoint;
    if (independentPoint) {
        if (!origin && !destination) {
            auto path=localExteriorSearch(start,goal,moverRadius,bounds,polygons,{},nullptr,&start,{},window);
            const bool partial=!path.empty() && path.back()!=goal;
            return {std::move(path),false,partial};
        }
        allowedStart=origin ? LocalApproachStart::Any : LocalApproachStart::Exterior;
    }
    if (allowedStart==LocalApproachStart::ExteriorOrSharedHull)
        allowedStart=origin && origin==destination ? LocalApproachStart::Any : LocalApproachStart::Exterior;
    if ((!origin && !destination) || (origin && allowedStart==LocalApproachStart::Exterior)) return {};
    const auto objectFaces=[&](size_t group) {
        std::vector<LocalPathRect> faces;
        for (size_t j:groups[group])
            if (j<bounds.size()) faces.push_back(expanded[j]);
        return faces;
    };
    const auto clear = [&](LocalPathPoint a, LocalPathPoint b) {
        return local_exterior::clearSegment(a,b,bounds,moverRadius*.5f);
    };
    const LocalRangeTarget target{targetBounds,range};
    // A partial interior route competes with a path that leaves and reenters the hull (4ab0b3).
    LocalPocketSearch interior;
    if (origin && origin==destination) {
        interior=searchLocalPocket(start,goal,limits,moverRadius,objectFaces(*origin),polygons[*origin],
                                   true,false,clear,nullptr,&target);
        if (!interior.partial && !interior.noCloserNode) return interior;
    }
    const auto escapes=[&](size_t group,LocalPathPoint from,LocalPathPoint to,bool nudge) {
        std::vector<std::vector<LocalPathPoint>> routes;
        searchLocalPocket(from,to,limits,moverRadius,objectFaces(group),polygons[group],
                          true,false,clear,nullptr,nullptr,&routes,nudge);
        return routes;
    };
    const auto coversGoal=[&](const LocalPathRect &rect) {
        return goal[0]>=rect[0] && goal[0]<rect[2] && goal[1]>=rect[1] && goal[1]<rect[3];
    };
    const bool pointTarget=targetBounds==LocalPathRect{goal[0],goal[1],goal[0],goal[1]};
    if (pointTarget && !origin && localPointStartsInTargetRange(start,goal,moverRadius,range,bounds))
        return {};
    const bool covered=std::any_of(bounds.begin(),bounds.end(),coversGoal);
    const bool openGoal=!covered &&
        std::none_of(blockedTiles.begin(),blockedTiles.end(),coversGoal);
    const bool buriedApproach=destination && !origin && covered &&
        (pointTarget ? (range>0.f || allowedStart==LocalApproachStart::Exterior) : !coversGoal(targetBounds));
    if (allowedStart==LocalApproachStart::Exterior && !(pointTarget && (openGoal || buriedApproach))) return {};
    // 4ab330 adds reachable entry points to the destination hull.
    auto goalExits=destination ? escapes(*destination,goal,start,false) : std::vector<std::vector<LocalPathPoint>>{};
    if (destination) {
        auto &hull=polygons[*destination];
        for (const auto &route:goalExits) {
            const auto p=route.back();
            for (size_t i=0;i<hull.size();++i) {
                const auto a=hull[i], b=hull[(i+1)%hull.size()];
                const float dot=(p[0]-a[0])*(p[0]-b[0])+(p[1]-a[1])*(p[1]-b[1]);
                if (dot>=0.f || std::abs(local_exterior::cross(a,b,p))>.0001f) continue;
                hull.insert(hull.begin()+i+1,p);
                break;
            }
        }
    }
    const bool goalInsideObject=destination && std::any_of(groups[*destination].begin(),groups[*destination].end(),
        [&](size_t i) {return i<bounds.size() && localRectContains(expanded[i],goal);});
    auto exteriorTarget=target;
    if (pointTarget && range>0.f) {
        if (const auto *box=localPointRangeObstacle(goal,moverRadius,bounds))
            exteriorTarget.bounds=*box;
    }
    LocalGoalExit goalExit=LocalGoalExit::Complete;
    // 4abd51 reports a clipped last segment as partial. 4abab9 also keeps a
    // point order partial when its substitute obstacle came within range.
    const auto partialExteriorRoute=[&] {
        return goalExit==LocalGoalExit::Trimmed ||
            (pointTarget && goalExit==LocalGoalExit::ReachedRange && exteriorTarget.bounds!=target.bounds);
    };
    if (origin) {
        auto exits=escapes(*origin,start,goal,true);
        if (exits.empty()) {
            // 4aaa20 returns status 3 when the mover cannot leave its hull.
            // Its best interior node may still be present in the output path.
            if (interior.partial) interior.exhausted=true;
            return interior;
        }
        // 4abbef compares the closest exterior node with the interior search's partial endpoint.
        // A capped search between disconnected hulls keeps the nearest visited waypoint.
        const bool otherTargetHull=window && !pointTarget && destination && origin!=destination;
        const auto *best=interior.partial ? &interior.path.back() : (blockedWaypoint || otherTargetHull) ? &start : nullptr;
        auto route=localExteriorSearch(start,goal,moverRadius,bounds,polygons,exits,&exteriorTarget,best,goalExits,window,goalInsideObject,&goalExit);
        if (goalExit==LocalGoalExit::ReturnedToStart) return {{},false,false,true};
        if (route.empty()) return interior;
        const auto end=route.back();
        if (partialExteriorRoute() ||
            (end!=goal && !exteriorTarget.reached(end,moverRadius))) {
            // 4abded drops a partial chain that made no progress toward the requested waypoint.
            const auto distanceSquared=[&](LocalPathPoint p) {
                const float dx=p[0]-goal[0],dy=p[1]-goal[1];
                return dx*dx+dy*dy;
            };
            if (distanceSquared(end)>=distanceSquared(start)) return {{},true};
            return {std::move(route),false,true};
        }
        return {std::move(route),false};
    }
    // When an actor blocks the direct approach to an occupied building tile, the forward
    // search stops at the first hull vertex within the movement child's work range.
    if (!pointTarget && coversGoal(targetBounds) && !covered && !openGoal && !clear(start,goal)) {
        auto route=localExteriorSearch(start,goal,moverRadius,bounds,polygons,{},&target,&start,goalExits,window);
        // When 4a9880 cannot widen the window, the mover retains the closest visited node.
        if (!route.empty()) return {std::move(route),false,window && window->clipped};
        if (window && window->clipped) return {};
    }
    if (goalExits.empty()) {
        // The goal can be in free space inside a hull with no navigable entry.
        if (blockedWaypoint || independentPoint || (openGoal && !pointTarget && range>0.f && coversGoal(targetBounds))) {
            auto route=localExteriorSearch(start,goal,moverRadius,bounds,polygons,{},&target,&start,{},window);
            if (!route.empty()) {
                const bool partial=!target.reached(route.back(),moverRadius);
                return {std::move(route),false,partial};
            }
        }
        return {};
    }
    if (openGoal || buriedApproach) {
        // A hull vertex can reach an open point or the requested object before the stored entry point.
        const bool substituteObstacle=buriedApproach && pointTarget && exteriorTarget.bounds!=target.bounds;
        const auto *reachableTarget=(openGoal && (pointTarget || coversGoal(targetBounds))) || substituteObstacle
            ? &exteriorTarget : nullptr;
        // A blocked regional waypoint still belongs to the tracked object's movement child.
        const bool blockedObjectWaypoint=buriedApproach && !pointTarget;
        // A wider retry discards the narrow route. On the final pass 4abbef
        // keeps the nearest visited node if the next vertex is outside the window.
        const bool retainPartial=independentPoint || (blockedObjectWaypoint && window && window->finalPass);
        auto route=localExteriorSearch(start,goal,moverRadius,bounds,polygons,{},blockedObjectWaypoint ? &target : reachableTarget,
                                       retainPartial ? &start : nullptr,goalExits,
                                       blockedObjectWaypoint || independentPoint ? window : nullptr,goalInsideObject,&goalExit,
                                       returningToStump && openGoal && goalInsideObject && !coversGoal(targetBounds));
        if (window && window->clipped) {
            if (retainPartial && !route.empty()) return {std::move(route),false,true};
            return {};
        }
        if (goalExit==LocalGoalExit::ReturnedToStart) return {{},false,false,true};
        // 4ab7f3 also tests the direct segment from the last exterior vertex.
        if (reachableTarget && route.size()>2 && route.back()==goal &&
            clear(route[route.size()-3],goal))
            route.erase(route.end()-2);
        // A partial entry must advance toward the requested waypoint.
        const bool partialExit=partialExteriorRoute();
        if (partialExit || (buriedApproach && !route.empty() && route.back()!=goal &&
                            !target.reached(route.back(),moverRadius))) {
            const auto distanceToGoal=[&](LocalPathPoint p) {
                const float dx=p[0]-goal[0],dy=p[1]-goal[1];
                return dx*dx+dy*dy;
            };
            if (route.empty() || distanceToGoal(route.back())>=distanceToGoal(start)) return {{},true};
        }
        // A regional waypoint outside its tracked object may be inside the
        // obstacle's clearance margin. A route ending short reports status 2.
        const bool partial=partialExit ||
            (independentPoint && !route.empty() && route.back()!=goal) ||
            (!pointTarget && !coversGoal(targetBounds) && !route.empty() &&
             route.back()!=goal && !target.reached(route.back(),moverRadius));
        return {std::move(route),false,partial};
    }
    auto reverse=localExteriorSearch(goal,start,moverRadius,bounds,polygons,goalExits);
    if (reverse.empty() || reverse.back()!=start) return {};
    reverse.pop_back();
    std::reverse(reverse.begin(),reverse.end());
    reverse.push_back(goal);
    return {std::move(reverse),false};
}
} // namespace swgb
