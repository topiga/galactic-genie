// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "local_exterior_path.h"
#include "local_obstacle_pocket.h"

namespace swgb {
// 4abe40 searches a connected obstacle hull containing both the mover and its
// requested waypoint. An object-targeted movement child can finish at any node
// within reach of its target; the waypoint itself may be occupied.
inline LocalPocketSearch localObjectApproachPath(LocalPathPoint start, LocalPathPoint goal,
        const LocalPathRect &limits, float moverRadius, const std::vector<LocalPathRect> &bounds,
        const LocalPathRect &targetBounds, float range = 0.f,
        const std::vector<LocalPathRect> &blockedTiles = {}) {
    std::vector<LocalPathRect> expanded;
    expanded.reserve(bounds.size() + blockedTiles.size());
    for (const auto &b : bounds)
        expanded.push_back({b[0]-moverRadius,b[1]-moverRadius,b[2]+moverRadius,b[3]+moverRadius});
    // The map contributes row strips to the merged hull. Only registered
    // objects contribute interior faces and participate in smoothing.
    for (const auto &b : blockedTiles)
        expanded.push_back({b[0]-moverRadius,b[1]-moverRadius,b[2]+moverRadius,b[3]+moverRadius});
    LocalPocketSearch approachGoal;
    for (const auto &group:localObstacleComponents(expanded)) {
        std::vector<LocalPathRect> rects;
        std::vector<LocalPathRect> hullBounds;
        for (size_t j : group) {
            hullBounds.push_back(expanded[j]);
            if (j < bounds.size()) rects.push_back(expanded[j]);
        }
        const auto hull = localObstacleHull(hullBounds);
        const bool startInside=localHullContains(hull,start);
        const bool goalInside=localHullContains(hull,goal);
        if (!startInside && !goalInside) continue;
        const auto clear = [&](LocalPathPoint a, LocalPathPoint b) {
            return std::all_of(bounds.begin(), bounds.end(), [&](const LocalPathRect &r) {
                return localRectSegmentClear(a,b,r,moverRadius*.5f);
            });
        };
        const LocalRangeTarget target{targetBounds,range};
        if (startInside && goalInside)
            return searchLocalPocket(start,goal,limits,moverRadius,rects,hull,true,false,clear,nullptr,&target);
        std::vector<std::vector<LocalPathPoint>> exits;
        searchLocalPocket(startInside?start:goal,startInside?goal:start,limits,moverRadius,rects,hull,true,false,
                          clear,nullptr,nullptr,&exits,startInside);
        if (exits.empty()) {
            if (startInside) return {};
            continue;
        }
        auto raw=bounds;
        raw.insert(raw.end(),blockedTiles.begin(),blockedTiles.end());
        const auto polygons=local_exterior::buildHulls(raw,moverRadius);
        if (startInside)
            return {localExteriorSearch(start,goal,moverRadius,bounds,polygons,exits,&target),false};
        // The destination is in a pocket. Follow its interior escape edges
        // in reverse, retaining the exact entry corner at the hull boundary.
        auto reverse=localExteriorSearch(goal,start,moverRadius,bounds,polygons,exits);
        if (reverse.empty() || reverse.back()!=start) continue;
        reverse.pop_back();
        std::reverse(reverse.begin(),reverse.end());
        reverse.push_back(goal);
        approachGoal.path=std::move(reverse);
    }
    return approachGoal;
}
} // namespace swgb
