// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

namespace swgb {
// The desktop slider has 100 positions. The top is the shortest delay.
// Use the reference profile's delay as the existing native camera rate.
struct CameraScroll {
    static constexpr int fastest=10, slowest=109, normal=84;
    static constexpr bool valid(int delay) { return delay>=fastest && delay<=slowest; }
};
}
