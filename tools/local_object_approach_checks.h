// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "../src/engine/local_object_approach.h"

static void localObjectApproachChecks() {
    using namespace swgb;
    const auto actor = [](float x, float y, float radius) -> LocalPathRect {
        return {x-radius, y-radius, x+radius, y+radius};
    };
    const auto verify = [](LocalPathPoint start, LocalPathPoint goal, LocalPathRect building,
                           float radius, float range, LocalPathRect tiles,
                           const std::vector<LocalPathRect> &actors,
                           const std::vector<LocalPathPoint> &expected) {
        const auto actual = localObjectApproachPath(start, goal, {0,0,120,120}, radius,
                                                    actors, building, range, {tiles});
        check(!actual.exhausted && actual.path.size() == expected.size() &&
              std::equal(actual.path.begin(), actual.path.end(), expected.begin(),
                  [](LocalPathPoint a, LocalPathPoint b) {
                      return std::hypot(a[0]-b[0], a[1]-b[1]) < .00002f;
                  }), "Object approach follows the original waypoints to a reachable face");
    };
    // Herd approaches the occupied Command Center from a clear origin.
    verify({49.9049225f, 12.7701588f}, {49.5000000f, 13.5000000f}, {45,11,49,15},
           .35f, 0.f, {47,11,49,15}, {
               actor(48.9229546f, 10.6148119f, 0.35f),
               actor(48.8533249f, 10.0394230f, 0.20f),
               actor(49.3970413f, 13.4794083f, 0.35f),
           }, {{48.6970406f, 12.7794085f}});
    // A neighbor now covers the origin, forcing a diagonal escape.
    verify({49.7474289f, 12.7713661f}, {49.5000000f, 13.5000000f}, {45,11,49,15},
           .35f, 0.f, {47,11,49,15}, {
               actor(48.9229546f, 10.6148119f, 0.35f),
               actor(48.8533249f, 10.0394230f, 0.20f),
               actor(49.3455620f, 13.4691124f, 0.35f),
           }, {{49.1007118f, 12.5034876f}});
    // The next step uses an axial escape with the same building and waypoint.
    verify({49.6989250f, 12.7512751f}, {49.5000000f, 13.5000000f}, {45,11,49,15},
           .35f, 0.f, {47,11,49,15}, {
               actor(48.9229546f, 10.6148119f, 0.35f),
               actor(48.8533249f, 10.0394230f, 0.20f),
               actor(49.7360001f, 12.0580034f, 0.35f),
               actor(49.3455620f, 13.4691124f, 0.35f),
           }, {{48.9989243f, 12.7512751f}});
    // A worker approaches a different Command Center with a positive delivery range.
    verify({11.0480709f, 80.8853455f}, {14.0000000f, 82.0000000f}, {12,80,16,84},
           .2f, .1f, {12,80,16,84}, {
               actor(14.5000000f, 78.5000000f, 0.50f),
               actor(13.5000000f, 79.6056976f, 0.35f),
               actor(14.4792709f, 79.6036530f, 0.35f),
               actor(11.5641947f, 80.3919601f, 0.20f),
               actor(11.6274328f, 81.9487534f, 0.35f),
               actor(11.6474504f, 81.0005264f, 0.35f),
               actor(10.5000000f, 82.5000000f, 0.50f),
               actor(10.8560181f, 83.2120361f, 0.20f),
           }, {{11.1641951f, 79.9919586f}, {11.9641943f, 79.9919586f}});
    const auto blocked = localObjectApproachPath({5,5}, {6,6}, {0,0,10,10}, .2f,
                                                  {{4,4,7,7}}, {5.9f,5.9f,6.1f,6.1f});
    check(blocked.exhausted && blocked.path.empty(), "A fully covered escape ring exhausts the search");
    const auto outside = localObjectApproachPath({2,2}, {6,6}, {0,0,10,10}, .2f,
                                                  {{4,4,7,7}}, {5.9f,5.9f,6.1f,6.1f});
    check(!outside.exhausted && outside.path.empty(), "An exterior origin falls through to the other planners");
}
