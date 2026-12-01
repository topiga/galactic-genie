// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "local_exterior_path.h"
#include "local_obstacle_pocket.h"
#include <optional>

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
    const auto groups=localObstacleComponents(expanded);
    std::vector<local_exterior::Polygon> polygons;
    std::optional<size_t> origin, destination;
    for (const auto &group:groups) {
        std::vector<LocalPathRect> boxes;
        for (size_t j:group) boxes.push_back(expanded[j]);
        auto hull=localObstacleHull(boxes);
        if (!origin && localHullContains(hull,start)) origin=polygons.size();
        if (!destination && localHullContains(hull,goal)) destination=polygons.size();
        polygons.push_back(std::move(hull));
    }
    if (!origin && !destination) return {};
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
    if (origin && origin==destination)
        return searchLocalPocket(start,goal,limits,moverRadius,objectFaces(*origin),polygons[*origin],
                                 true,false,clear,nullptr,&target);

    const auto escapes=[&](size_t group,LocalPathPoint from,LocalPathPoint to,bool nudge) {
        std::vector<std::vector<LocalPathPoint>> routes;
        searchLocalPocket(from,to,limits,moverRadius,objectFaces(group),polygons[group],
                          true,false,clear,nullptr,nullptr,&routes,nudge);
        return routes;
    };
    if (origin) {
        auto exits=escapes(*origin,start,goal,true);
        if (exits.empty()) return {};
        if (destination) {
            // 4ab330 searches out from the destination and registers its exits
            // as additional vertices on the hull for the exterior path search.
            auto &hull=polygons[*destination];
            for (const auto &route:escapes(*destination,goal,start,false)) {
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
        return {localExteriorSearch(start,goal,moverRadius,bounds,polygons,exits,&target),false};
    }

    auto exits=escapes(*destination,goal,start,false);
    if (exits.empty()) return {};
    auto reverse=localExteriorSearch(goal,start,moverRadius,bounds,polygons,exits);
    if (reverse.empty() || reverse.back()!=start) return {};
    reverse.pop_back();
    std::reverse(reverse.begin(),reverse.end());
    reverse.push_back(goal);
    return {std::move(reverse),false};
}
} // namespace swgb
