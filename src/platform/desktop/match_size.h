// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <array>

namespace desktop {
// Keep the existing desktop mode first. The remaining sizes use the
// resolution strings from the original Options dialog.
struct MatchSize { int width, height, label; };
inline constexpr std::array<MatchSize,4> matchSizes{{
    {960,544,0}, {800,600,9448}, {1024,768,9449}, {1280,1024,9454}
}};
inline constexpr bool supportedMatchSize(int width,int height) {
    for(const auto &mode:matchSizes)
        if(mode.width==width && mode.height==height) return true;
    return false;
}
}
