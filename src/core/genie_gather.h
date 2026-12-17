// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include "genie_random.h"
#include <limits>
#include <optional>

namespace swgb {

enum class GenieGatherAction { Regular, Hunt, LandFarm };

struct GenieFieldWork {
    std::array<uint8_t,2> previous{};
    int changes = 0;
    bool started = false;
    bool pathPending = false;
    std::optional<std::array<int,2>> initialPosition;
    float elapsed = 0.f, interval = -1.f;

    // 404490 stores the previous tile as bytes even on maps larger than 256.
    std::array<int,2> choosePosition(uint32_t &random, std::array<float,2> center,
                                     const float (&halfSize)[3]) {
        std::array<int,2> tile{};
        for (int attempt=0; attempt<10; ++attempt) {
            for (int axis=0; axis<2; ++axis) {
                const int width=std::max(1,int(2.f*halfSize[axis]));
                tile[axis]=int(center[axis]-halfSize[axis])+int(genieRandomDraw(random))%width;
            }
            if (tile[0]!=previous[0] || tile[1]!=previous[1]) break;
        }
        previous={uint8_t(tile[0]),uint8_t(tile[1])};
        return tile;
    }

    bool timeToMove(float dt) {
        if (changes>=3) return false;
        const double next=double(elapsed)+dt;
        elapsed=float(next);
        if (next<interval) return false;
        ++changes;
        return true;
    }
};

struct GenieGatherResult {
    float remaining;
    float carried;
    float credited;
};

// Original regular gathering arithmetic 405591..4056b1, including 5519b0 stores.
// Inputs are stored floats; resolve the effective owner prototype/task beforehand.
// Double intermediates match 93 original PC64 controls, not every possible x87
// extended-precision input. Do not replace them with float intermediates.
inline GenieGatherResult genieGather(float dt, float workRate, float taskFactor,
                                    float multiplier, float remaining,
                                    float carried, float capacity,
                                    GenieGatherAction action = GenieGatherAction::Regular) {
    // Outside the finite normal-data domain, preserve state without a transfer.
    if (!std::isfinite(dt) || !std::isfinite(workRate) ||
        !std::isfinite(taskFactor) || !std::isfinite(multiplier) ||
        !std::isfinite(remaining) || !std::isfinite(carried) ||
        !std::isfinite(capacity) || dt < 0.f || workRate < 0.f ||
        taskFactor < 0.f || remaining < 0.f || carried < 0.f ||
        capacity < carried)
        return {remaining, carried, 0.f};

    const bool hunting = action == GenieGatherAction::Hunt;
    double removed = std::min(double(remaining), double(dt) * workRate * taskFactor);
    const double factor = multiplier > 0.f ? double(multiplier) : 1.0;
    const double product = removed * factor;
    if (product > double(std::numeric_limits<float>::max()))
        return {remaining, carried, 0.f};
    float credited = float(product);
    const double total = (hunting ? double(credited) : product) + double(carried);
    if (total > double(capacity)) {
        const double excess = total - double(capacity);
        credited = float(double(credited) - excess);
        removed -= excess / factor;
    }

    remaining = float(double(remaining) + double(float(-removed)));
    if ((hunting || remaining > 0.f) && remaining < 0.1f) {
        credited = float(double(credited) + double(remaining) + double(0.01f));
        remaining = 0.f;
    }
    // The original does not clamp again after flushing the tiny remainder.
    carried = float(double(carried) + double(credited));
    // Hunt (56b803..56b86b) and land farms fill small shortfalls from
    // available stock. Each object stores the two transfers separately.
    const float shortage = capacity - carried;
    if ((hunting || action==GenieGatherAction::LandFarm) &&
        shortage > 0.f && shortage < 0.1f && remaining >= shortage) {
        remaining -= shortage;
        carried += shortage;
        credited += shortage;
    }
    return {remaining, carried, credited};
}

} // namespace swgb
