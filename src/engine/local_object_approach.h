// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "local_obstacle_path.h"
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
    std::vector<bool> visited(expanded.size());
    for (size_t i = 0; i < expanded.size(); ++i) {
        if (visited[i]) continue;
        std::vector<LocalPathRect> rects;
        std::vector<LocalPathRect> hullBounds;
        for (size_t j : localObstacleComponent(expanded, i)) {
            visited[j] = true;
            hullBounds.push_back(expanded[j]);
            if (j < bounds.size()) rects.push_back(expanded[j]);
        }
        const auto hull = localObstacleHull(hullBounds);
        if (!localHullContains(hull, start) || !localHullContains(hull, goal)) continue;
        const auto clear = [&](LocalPathPoint a, LocalPathPoint b) {
            return std::all_of(bounds.begin(), bounds.end(), [&](const LocalPathRect &r) {
                return localRectSegmentClear(a,b,r,moverRadius*.5f);
            });
        };
        const LocalRangeTarget target{targetBounds,range};
        return searchLocalPocket(start,goal,limits,moverRadius,rects,hull,true,false,clear,nullptr,&target);
    }
    return {};
}
} // namespace swgb
