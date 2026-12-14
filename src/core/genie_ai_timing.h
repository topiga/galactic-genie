// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "genie_random.h"
#include <array>
#include <cstdint>
#include <optional>

namespace swgb {
// 5cdcf0 saves a draw around optional AI creation, reseeds, then draws owner+1d98.
inline void geniePlayerConstructorRandom(uint32_t &state) {
    state=genieRandomDraw(state);
    genieRandomDraw(state);
}
struct GenieTroopIdleClock {
    uint32_t elapsed = 0, threshold = 0;
    uint32_t initialOffset = 0, secondaryThreshold = 0;
    uint32_t sightElapsed = 1000, sightInterval = 1000;
    uint32_t initializeBase(uint32_t &randomState) {
        elapsed = 0;
        initialOffset = genieRandomDraw(randomState) % 500;
        const uint32_t baseThreshold = 2250 + genieRandomDraw(randomState) % 1500; // 418540
        secondaryThreshold = 750 + genieRandomDraw(randomState) % 500;
        return baseThreshold;
    }
    void initialize(uint32_t &randomState) {
        initializeBase(randomState);
        threshold = 1125 + genieRandomDraw(randomState) % 750;
    }
    void initializeCommandCenter(uint32_t &randomState) {
        initializeBase(randomState);
        threshold = 750 + genieRandomDraw(randomState) % 500; // 5b79e0 sets a 1000 ms base.
    }
    void renewPredatorThreshold(uint32_t &randomState) {
        threshold = 4500 + genieRandomDraw(randomState) % 3000; // 5b2a24 sets base 6000.
    }
    void shortenPredatorThreshold(uint32_t &randomState) {
        threshold = 750 + genieRandomDraw(randomState) % 500; // 5b29d8 sets base 1000.
    }
    void initializeHolocron(uint32_t &randomState) {
        initializeBase(randomState);
        threshold = 3750 + genieRandomDraw(randomState) % 2500; // 5b7646 replaces the base interval with 5000 ms.
    }
    bool updateSecondary(uint32_t worldMilliseconds, uint32_t &randomState) {
        if (!secondaryThreshold || worldMilliseconds - initialOffset < secondaryThreshold) return false;
        initialOffset = worldMilliseconds;
        secondaryThreshold = 750 + genieRandomDraw(randomState) % 500;
        return true;
    }
    bool updateSight(uint32_t ownerMilliseconds, uint32_t &randomState) {
        sightElapsed += ownerMilliseconds;
        if (sightElapsed <= sightInterval) return false;
        // 41e4b0 restores a saved draw after the spatial lookup and another after the sight notifications.
        randomState = genieRandomDraw(randomState);
        randomState = genieRandomDraw(randomState);
        sightElapsed = 0;
        sightInterval = 4000 + genieRandomDraw(randomState) % 1000;
        return true;
    }
    bool advance(uint32_t ownerMilliseconds, bool idle) {
        elapsed += ownerMilliseconds;
        if (!idle || elapsed <= threshold) return false;
        elapsed = 0;
        return true;
    }
};

// Class 60 idle callback (5b2510). Scenario X maps to decreasing native Y.
inline std::optional<std::array<float,2>> genieWildlifeDestination(
    float x, float y, float homeX, float homeY, uint32_t &rng) {
    if (genieRandomDraw(rng) % 7 != 0) return std::nullopt;
    const float dx = x - homeX, dy = y - homeY;
    if (dx*dx + dy*dy > 4.f) return std::array<float,2>{homeX,homeY};
    const int originalX = int(genieRandomDraw(rng) % 6) - 3;
    const int originalY = int(genieRandomDraw(rng) % 6) - 3;
    return std::array<float,2>{x + originalY, y - originalX};
}

// World61f759 accumulates before callbacks;61f982 clears the selected slot at the tail.
struct GenieOwnerSchedule {
    uint32_t selected = 0;
    std::array<uint32_t,17> elapsed{};
    void beginOwner(uint32_t owner,uint32_t stepMilliseconds) { elapsed[owner] += stepMilliseconds; }
    uint32_t delta(uint32_t owner) const { return owner == selected ? elapsed[owner] : 0; }
    void finish(uint32_t slotsIncludingGaia) {
        elapsed[selected] = 0;
        if (++selected >= slotsIncludingGaia) selected = 0;
    }
};
}
