// SPDX-License-Identifier: GPL-3.0-or-later
// Tile pathfinder modelled on the original Genie long-range pathfinder
// (battlegrounds_x1.exe 0x4982f0 / 0x498820 / 0x4989f0 / 0x499010):
//
//  * A* over map tiles. Step costs are the Euclidean distance between tile
//    centres and the heuristic is the Euclidean distance to the target tile.
//  * The goal is a *region*: every passable tile whose centre lies within
//    `range` of the target footprint (a rectangle of half-size halfX/halfY).
//    This is what lets units attack, gather or build from wherever they can
//    get close enough, instead of fighting for one exact point.
//  * If no goal tile is reachable the search returns the path to the explored
//    tile that got closest to the target (the original keeps that node in
//    its "best" slot and reports a partial path).
//
// The original searches a 4-level quadtree of 1/2/4/8-tile blocks and emits
// waypoints where the straight line to the next block crosses a block edge.
// Native also retains a flat region search for obstructed paths. The local point planner
// below retains changes of direction on open ground.
#pragma once

#include <array>
#include <cstdint>
#include <functional>
#include <vector>

namespace swgb {

struct TileBounds {
    int left, top, right, bottom;
    bool contains(int x, int y) const {
        return x >= left && x <= right && y >= top && y <= bottom;
    }
};

// Original map axes. Returns centres at changes of direction, start excluded.
std::vector<std::array<int, 2>> openPointRoute(int size, int sx, int sy, int tx, int ty,
                                               const std::function<bool(int,int)> &passable = {});

// Zero-range search for an object. tx,ty are the coarse destination tile.
std::vector<std::array<int, 2>> tileTargetRoute(int size, int sx, int sy, int tx, int ty,
                                                float x, float y, float halfX, float halfY,
                                                const std::function<bool(int,int)> &passable = {},
                                                const std::function<bool(int,int)> &canEnterGoal = {},
                                                int maxExpansions = 0x7fffffff);

struct CoarsePathCell {
    uint8_t edges = 0, flags = 0;
};

struct CoarsePathGrid {
    int size = 0;
    std::array<std::vector<CoarsePathCell>,4> levels;
    const CoarsePathCell &at(int x, int y, int level) const {
        const int side = (size + (1 << level) - 1) >> level;
        return levels[level][size_t(x) * side + y];
    }
};

// Original map axes. A passable tile has suitable terrain and no static obstruction.
CoarsePathGrid buildCoarsePathGrid(int size, const std::function<bool(int,int)> &passable);

// Static-obstruction tile search. A partial search returns the closest visited
// tile if the target is unreachable, including the start when no tile improved on it.
std::vector<std::array<int,2>> tilePointRoute(const CoarsePathGrid &grid, int sx, int sy,
                                            int tx, int ty, int maxExpansions=20001);
std::vector<std::array<int,2>> tilePointRoute(const CoarsePathGrid &grid, int sx, int sy, int tx, int ty,
                                              const std::function<bool(int,int)> &occupied, int maxExpansions=20001,
                                              bool retainClosest=false);

// Ordered tile centres excluding the start. A partial route ends in the closest reachable block.
std::vector<std::array<int,2>> coarseTargetRoute(const CoarsePathGrid &grid, int sx, int sy,
                                                  float targetX, float targetY, float radius, bool allowPartial = false);

struct PathGoal {
    float x = 0, y = 0;         // target centre (world tiles)
    float halfX = 0, halfY = 0; // target footprint half size (0 for a point)
    float range = 0;            // accepted distance from the footprint
};

enum class PathResult : uint8_t { Failed, Complete, Partial };

class TilePathfinder {
public:
    // passable(x, y) for 0 <= x,y < size. edgeClear(x, y, dir) says whether
    // a unit can travel between the centres of (x, y) and its east (dir 0)
    // or south (dir 1) neighbour; this is the original's per-cell
    // edge-passable bits, which catch footprints that are not tile aligned.
    void build(int size, const std::function<bool(int, int)> &passable,
               const std::function<bool(int, int, int)> &edgeClear = {});
    int size() const { return size_; }
    bool passable(int x, int y) const {
        return x >= 0 && y >= 0 && x < size_ && y < size_ &&
               passable_[(size_t)y * size_ + x] != 0;
    }

    // Finds a tile route from (sx, sy) to the goal region. Waypoints are tile
    // centres, start excluded. maxExpansions bounds the work per search.
    // startClear(x, y) validates the first step from the unit's actual
    // position (which is rarely a tile centre) to a neighbouring tile.
    PathResult find(float sx, float sy, const PathGoal &goal,
                    std::vector<std::array<float, 2>> &out,
                    int maxExpansions = 20000,
                    const std::function<bool(int, int)> &startClear = {}, const TileBounds *bounds = nullptr);

private:
    int size_ = 0;
    std::vector<uint8_t> passable_;
    std::vector<uint8_t> edges_; // bit0: east clear, bit1: south clear
    bool edge(int x, int y, int dx, int dy) const;
    // Search scratch, reused between searches.
    std::vector<float> cost_;
    std::vector<int32_t> parent_;
    std::vector<uint32_t> stamp_;
    std::vector<uint8_t> closed_;
    uint32_t generation_ = 0;
};

} // namespace swgb
