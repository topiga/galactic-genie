// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <optional>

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
