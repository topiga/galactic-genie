// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <limits>
#include <optional>
#include <vector>

namespace swgb {

// 4aa650 tries the two sides of a lone obstacle in this order. The local
// solver reads the blocker's rounded bounds and works in original map axes.
inline std::optional<std::array<std::array<float,2>,2>> localObstacleBypasses(
    std::array<float,2> start,std::array<float,2> goal,std::array<float,2> center,
    float blockerRadius,float moverRadius) {
    const double dx=double(goal[0])-start[0],dy=double(goal[1])-start[1];
    const double length=std::hypot(dx,dy);
    if (length==0) return std::nullopt;
    const float left=center[0]-blockerRadius,right=center[0]+blockerRadius;
    const float bottom=center[1]-blockerRadius,top=center[1]+blockerRadius;
    const float cx=float((double(right)+left)*.5),cy=float((double(top)+bottom)*.5);
    const float distance=float(((double(right)-left)*.5+moverRadius)*std::sqrt(2.f));
    const double inverse=1./length;
    const float nx=float(float(inverse)*float(dy)),ny=float(-dx*inverse);
    return std::array<std::array<float,2>,2>{{
        {float(cx+double(nx)*distance),float(cy+double(ny)*distance)},
        {float(cx-double(nx)*distance),float(cy-double(ny)*distance)}
    }};
}

// The short solver's map query (4aac60, 4b2385) inflates a mobile
// blocker's stored bounds by half the mover radius.
inline bool localRectSegmentClear(const std::array<float, 2> &from, const std::array<float, 2> &to,
                                  const std::array<float, 4> &bounds, float margin, bool tangencyClear=true) {
    double entry = 0, exit = 1;
    for (int axis = 0; axis < 2; ++axis) {
        const float low = bounds[axis] - margin;
        const float high = bounds[axis + 2] + margin;
        const double delta = double(to[axis]) - from[axis];
        if (delta == 0) {
            if (from[axis] < low || from[axis] > high ||
                (tangencyClear && (from[axis] == low || from[axis] == high))) return true;
        } else {
            const double t1 = (double(low) - from[axis]) / delta;
            const double t2 = (double(high) - from[axis]) / delta;
            entry = std::max(entry, std::min(t1, t2));
            exit = std::min(exit, std::max(t1, t2));
        }
    }
    return entry > exit || (tangencyClear && entry == exit);
}

// The movement sweep (4b2b30) includes contact with an edge. It expands the
// already stored footprint in the original axes before testing the movement segment.
inline std::array<float,4> originalSweepBounds(float x,float y,
        const std::array<float,2> &peerHalf,const std::array<float,2> &moverHalf) {
    return {x-peerHalf[1]-moverHalf[1],y-peerHalf[0]-moverHalf[0],
            x+peerHalf[1]+moverHalf[1],y+peerHalf[0]+moverHalf[0]};
}

inline std::array<float,4> originalSweepBounds(const std::array<float,2> &peer,
        const std::array<float,2> &peerHalf,const std::array<float,2> &moverHalf,float mapSize) {
    return originalSweepBounds(mapSize-peer[1],peer[0],peerHalf,moverHalf);
}

inline std::optional<std::array<float,2>> originalSweepCorner(const std::array<float,2> &waypoint,
        const std::array<float,4> &bounds, float mapSize) {
    for (int x : {0,2})
        for (int y : {1,3})
            if (waypoint[0]==bounds[y] && waypoint[1]==mapSize-bounds[x])
                return std::array<float,2>{bounds[x],bounds[y]};
    return std::nullopt;
}

inline bool registeredMobileSweepClear(const std::array<float,2> &from, const std::array<float,2> &to,
        const std::array<float,2> &peer, const std::array<float,2> &peerHalf,
        const std::array<float,2> &moverHalf, float mapSize) {
    const auto original=originalSweepBounds(peer,peerHalf,moverHalf,mapSize);
    const std::array<float,4> bounds{original[1],mapSize-original[2],original[3],mapSize-original[0]};
    return localRectSegmentClear(from,to,bounds,0.f,false);
}

inline bool localMobileSegmentClear(const std::array<float, 2> &from, const std::array<float, 2> &to,
                                    const std::array<float, 2> &center, float blockerRadius, float moverRadius) {
    return localRectSegmentClear(from, to, {center[0]-blockerRadius, center[1]-blockerRadius,
                                            center[0]+blockerRadius, center[1]+blockerRadius}, moverRadius*.5f);
}

// 4aa650 accepts the first side whose two legs clear the expanded rectangle.
inline std::optional<std::array<float, 2>> localClearMobileBypass(
        const std::array<float, 2> &start, const std::array<float, 2> &goal,
        const std::array<float, 2> &center, float blockerRadius,float moverRadius) {
    if (!(blockerRadius > 0 && moverRadius > 0) ||
        localMobileSegmentClear(start,goal,center,blockerRadius,moverRadius)) return std::nullopt;
    const auto sides = localObstacleBypasses(start, goal, center, blockerRadius, moverRadius);
    if (sides)
        for (const auto &point : *sides)
            if (localMobileSegmentClear(start, point, center, blockerRadius, moverRadius) &&
                localMobileSegmentClear(point, goal, center, blockerRadius, moverRadius)) return point;
    return std::nullopt;
}

// The fast solver handles a single hit only, and checks both new legs against every footprint.
inline std::optional<std::array<float,2>> localSingleObstacleBypass(std::array<float,2> start,
        std::array<float,2> goal,float radius,const std::vector<std::array<float,4>> &bounds,
        bool tangencyClear=true) {
    const std::array<float,4> *hit=nullptr;
    for (const auto &box:bounds) {
        if (localRectSegmentClear(start,goal,box,radius*.5f,tangencyClear)) continue;
        if (hit) return std::nullopt;
        hit=&box;
    }
    if (!hit) return std::nullopt;
    const auto &b=*hit;
    const auto sides=localObstacleBypasses(start,goal,{(b[0]+b[2])*.5f,(b[1]+b[3])*.5f},
                                          (b[2]-b[0])*.5f,radius);
    if (sides) {
        for (auto side:*sides) {
            if (std::all_of(bounds.begin(),bounds.end(),[&](const auto &box) {
                return localRectSegmentClear(start,side,box,radius*.5f,tangencyClear) &&
                       localRectSegmentClear(side,goal,box,radius*.5f,tangencyClear);
            })) return side;
        }
    }
    return std::nullopt;
}

// The original 4a7010 initializer repeats one of the sixteen directions.
inline constexpr auto localBlockedGoalDirections = [] {
    constexpr float a = 0.707106769f, b = 0.382683426f, c = 0.923879504f;
    return std::array<std::array<float, 2>, 16>{{
        {0,1},{1,0},{0,-1},{-1,0}, {a,a},{a,-a},{-a,-a},{-a,a},
        {b,c},{c,b},{c,-b},{c,-b}, {-b,-c},{-c,-b},{-c,b},{-b,c}
    }};
}();

// Short local search for a point on the raw corner of an isolated rectangle.
// 4abe40 builds the reverse route from a blocked goal. A ring sample projects
// onto one expanded face, then follows that face to the corner. 4ac650 removes
// the projection if the sample can reach the corner directly. World obstacles
// along the resulting route are checked by the caller.
inline std::optional<std::array<std::array<float, 2>, 2>> localBlockedGoalCorner(
        const std::array<float, 2> &start, const std::array<float, 2> &goal,
        const std::array<float, 4> &bounds, float radius) {
    if (!(radius > 0)) return std::nullopt;
    std::array<float, 2> corner, outward;
    for (int axis = 0; axis < 2; ++axis) {
        if (!(bounds[axis] < bounds[axis + 2])) return std::nullopt;
        if (goal[axis] == bounds[axis]) outward[axis] = -1;
        else if (goal[axis] == bounds[axis + 2]) outward[axis] = 1;
        else return std::nullopt;
        corner[axis] = goal[axis] + outward[axis] * radius;
        if ((start[axis] - corner[axis]) * outward[axis] <= 0) return std::nullopt;
    }

    float best = std::numeric_limits<float>::infinity();
    float bestProjection = best;
    float bestRingCost = 0;
    std::array<float, 2> terminal{};
    for (const auto &direction : localBlockedGoalDirections) {
        // The search stores each position and each cumulative node cost as a float.
        const std::array<float, 2> sample{
            float(goal[0] + double(direction[0]) * 2 * radius),
            float(goal[1] + double(direction[1]) * 2 * radius)
        };
        const bool outsideX = (sample[0] - corner[0]) * outward[0] > 0;
        const bool outsideY = (sample[1] - corner[1]) * outward[1] > 0;
        if (outsideX == outsideY) continue;
        const int normal = outsideX ? 0 : 1, along = 1 - normal;
        const float farFace = outward[along] < 0 ? bounds[along+2]+radius : bounds[along]-radius;
        if ((sample[along] - farFace) * outward[along] < 0) continue;
        const float ringCost = float(std::hypot(double(sample[0])-goal[0], double(sample[1])-goal[1]));
        const float projectionCost = float(ringCost + std::abs(double(sample[normal])-corner[normal]));
        const float total = float(projectionCost + std::abs(double(sample[along])-corner[along]));
        // The queue inserts before equal-cost entries. For equal projections
        // that reverses the ring pop order, restoring table order on a full tie.
        if (total < best || (total == best && (projectionCost < bestProjection ||
            (projectionCost == bestProjection && ringCost > bestRingCost)))) {
            best = total;
            bestProjection = projectionCost;
            bestRingCost = ringCost;
            terminal = sample;
        }
    }
    if (!std::isfinite(best)) return std::nullopt;
    return std::array<std::array<float, 2>, 2>{corner, terminal};
}

// Reject a bypass if either leg crosses the inscribed disc of the expanded
// blocker. Terrain and endpoint occupancy are checked by the movement caller.
inline bool crossesRoundObstacle(std::array<float,2> start,std::array<float,2> goal,
                                 std::array<float,2> center,float radius) {
    const double dx=double(goal[0])-start[0],dy=double(goal[1])-start[1];
    const double x=double(center[0])-start[0],y=double(center[1])-start[1];
    const double lengthSquared=dx*dx+dy*dy;
    const double t=lengthSquared?std::clamp((x*dx+y*dy)/lengthSquared,0.,1.):0.;
    return std::hypot(x-t*dx,y-t*dy)<radius;
}

// First local waypoint after contact with one round mobile obstacle. The
// original short-range solver expands the obstacle's bounds by the mover's
// radius. A diagonal approach through one face can follow its leading corner.
inline std::optional<std::array<float, 2>> localObstacleCorner(
        const std::array<float, 2> &start, const std::array<float, 2> &goal,
        const std::array<float, 2> &center, float combinedRadius) {
    if (!(combinedRadius > 0)) return std::nullopt;
    const std::array<float, 2> low{center[0] - combinedRadius, center[1] - combinedRadius};
    const std::array<float, 2> high{center[0] + combinedRadius, center[1] + combinedRadius};
    // A coarse endpoint enclosed by the blocker produced an empty path.
    if (goal[0] > low[0] && goal[0] < high[0] &&
        goal[1] > low[1] && goal[1] < high[1]) return std::nullopt;

    for (int axis = 0; axis < 2; ++axis) {
        const int along = 1 - axis;
        if (start[along] <= low[along] || start[along] >= high[along]) continue;
        const bool fromLow = start[axis] <= low[axis] && goal[axis] > low[axis];
        const bool fromHigh = start[axis] >= high[axis] && goal[axis] < high[axis];
        if (!fromLow && !fromHigh) continue;

        const float face = fromLow ? low[axis] : high[axis];
        const float tangent = goal[along] - start[along];
        const float t = (face - start[axis]) / (goal[axis] - start[axis]);
        const float crossing = start[along] + t * tangent;
        if (tangent == 0 || crossing <= low[along] || crossing >= high[along]) continue;

        std::array<float, 2> corner;
        corner[axis] = face;
        corner[along] = tangent < 0 ? low[along] : high[along];
        return corner;
    }
    return std::nullopt;
}

} // namespace swgb
