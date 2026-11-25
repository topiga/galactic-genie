// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <array>
#include <optional>

namespace swgb {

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
