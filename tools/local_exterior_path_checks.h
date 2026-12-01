// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "../src/engine/local_exterior_path.h"

static void localExteriorPathChecks() {
    using swgb::LocalPathPoint;
    using swgb::LocalPathRect;
    // The original x86 solver was run on each layout in all three orientations.
    const std::array<std::vector<LocalPathPoint>, 4> expected{{
        {{13.8f,8.8f}, {10.65f,13.65f}, {10.5f,16.5f}},
        {{13.8f,8.8f}, {12.35f,13.65f}, {12.35f,15.35f}, {10.5f,16.5f}},
        {{13.8f,8.8f}, {11.7214289f,13.65f}, {10.65f,13.65f}, {10.5f,16.5f}},
        {{13.8f,8.8f}, {12.35f,15.35f}, {10.5f,16.5f}}
    }};
    for (int mirror : {-1, 0, 1}) {
        const auto orient = [mirror](LocalPathPoint p) {
            if (mirror >= 0) p[mirror] = 32.f-p[mirror];
            return p;
        };
        for (int layout = 0; layout < 4; ++layout) {
            std::vector<LocalPathRect> bounds;
            const auto add = [&](LocalPathPoint p, float radius) {
                p = orient(p);
                bounds.push_back({p[0]-radius,p[1]-radius,p[0]+radius,p[1]+radius});
            };
            add({14.5f,9.5f},.35f);
            add({11.5f,14.5f},.5f);
            if (layout == 1 || layout == 3) add({10.31937f,13.27757f},.2f);
            if (layout >= 2) add({10.f,12.f},1.f);
            if (layout == 3) {
                add({9.5f,17.5f},.5f);
                add({17.5f,9.5f},.35f);
                add({17.5f,8.5f},.35f);
            }
            const auto path = swgb::localExteriorPath(orient({14.5f,8.5f}),orient({10.5f,16.5f}),.35f,bounds);
            const auto &wanted = expected[layout];
            const bool matches = path.size() == wanted.size() &&
                std::equal(path.begin(), path.end(), wanted.begin(), [&](const auto &actual, const auto &raw) {
                    const auto point = orient(raw);
                    return std::abs(actual[0]-point[0]) < .000003f && std::abs(actual[1]-point[1]) < .000003f;
                });
            check(matches, "Exterior local path matches the original ordered waypoints after smoothing");
        }
    }
    const std::vector<LocalPathRect> box{{4,4,6,6}};
    check(swgb::localExteriorPath({2,2},{5,5},.35f,box).empty() &&
          swgb::localExteriorPath({5,5},{8,8},.35f,box).empty(),
          "Endpoints inside an expanded hull require a different local search");
}
