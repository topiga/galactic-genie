// SPDX-License-Identifier: GPL-3.0-or-later
#include "pathfinding.h"

#include <algorithm>
#include <cmath>
#include <limits>
#include <queue>
#include <optional>
#include <set>

namespace swgb {

namespace {
// 0x4bd6a0 and 0x4be980. Equal-score heap ordering affects the sight along a route.
std::vector<std::array<int, 2>> tileRoute(int size, int sx, int sy, int tx, int ty, TileBounds goal,
                                         const std::function<bool(int,int)> &passable = {},
                                         const std::function<bool(int,int)> &canEnterGoal = {},
                                         int maxExpansions = std::numeric_limits<int>::max(),
                                         bool retainClosest = false) {
    const auto inside = [size](int x, int y) { return x >= 0 && x < size && y >= 0 && y < size; };
    if (size > 255 || !inside(sx, sy) || !inside(tx, ty)) return {};
    if (goal.contains(sx,sy)) {
        if (retainClosest) return {{sx,sy}};
        return {};
    }
    constexpr int dx[] = {-1,0,1,1,1,0,-1,-1}, dy[] = {-1,-1,-1,0,1,1,1,0};
    constexpr unsigned backwardDirections[] = {0x38,0x70,0xe0,0xc1,0x83,0x07,0x0e,0x1c,0};
    const auto distance = [&](int x, int y) {
        int a = std::abs(tx-x), b = std::abs(ty-y);
        return 16 * std::abs(a-b) + int(0.5 + 16.0 * 1.4142 * std::min(a,b));
    };
    struct Node {int x, y, score;};
    // One-based heap. The original promotes new entries on a tie and picks the left child on a tie.
    std::vector<Node> heap{{0,0,0}, {sx,sy,distance(sx,sy)}};
    std::vector<int> scores(size*size, std::numeric_limits<int>::max());
    std::vector<uint8_t> direction(size*size, 8);
    scores[sy*size+sx] = distance(sx,sy);
    const auto reconstruct = [&](int traceX, int traceY) {
        std::vector<std::array<int,2>> points;
        int previous = 8;
        while (traceX != sx || traceY != sy) {
            const int d = direction[traceY * size + traceX];
            if (d == 8) return std::vector<std::array<int,2>>{};
            if (d != previous) points.push_back({traceX, traceY});
            traceX -= dx[d];
            traceY -= dy[d];
            previous = d;
        }
        std::reverse(points.begin(), points.end());
        return points;
    };
    int closestX=sx, closestY=sy, closestDistance=distance(sx,sy);
    int expansions = 0;
    while (heap.size() > 1 && expansions < maxExpansions) {
        ++expansions;
        const Node current = heap[1];
        int x = current.x, y = current.y;
        const Node last = heap.back();
        heap.pop_back();
        if (heap.size() > 1) {
            int hole = 1;
            const int count = int(heap.size())-1;
            // Keep the original strict half-count bound during removal.
            while (hole < count/2) {
                int child = hole*2;
                if (child < count && heap[child+1].score < heap[child].score) ++child;
                if (last.score < heap[child].score) break;
                heap[hole] = heap[child];
                hole = child;
            }
            heap[hole] = last;
        }
        const int from = y * size + x;
        const int prev = direction[from];
        const int remaining=distance(x,y);
        const int travelled = scores[from] - remaining;
        // 4bdc78 retires an intermediate coarse tile when it leaves the heap.
        if (x == tx && y == ty) return reconstruct(x,y);
        if (retainClosest && remaining<closestDistance) {
            closestX=x;
            closestY=y;
            closestDistance=remaining;
        }
        for (int d=0; d<8; ++d) {
            const int nx = x + dx[d], ny = y + dy[d];
            if ((backwardDirections[prev] & (1u<<d)) || !inside(nx,ny) || (nx==sx && ny==sy)) continue;
            // 4be100 permits entering the goal, but 4be251 still checks both diagonal flanks.
            if (passable && !passable(nx,ny) &&
                !(canEnterGoal && goal.contains(nx,ny) && canEnterGoal(nx,ny))) continue;
            if (passable && dx[d] && dy[d] && (!passable(x,ny) || !passable(nx,y)))
                continue;
            const int cost = travelled + distance(nx,ny) +
                       (dx[d] && dy[d] ? 23 : 16) + (prev != d);
            const int to = ny * size + nx;
            if (cost >= scores[to]) continue;
            scores[to] = cost;
            direction[to] = uint8_t(d);
            // The original reconstructs as soon as a neighbour reaches the goal.
            if (goal.contains(nx,ny)) return reconstruct(nx,ny);
            int hole = int(heap.size());
            heap.push_back({nx,ny,cost});
            while (hole > 1 && cost <= heap[hole/2].score) {
                heap[hole] = heap[hole/2];
                hole /= 2;
            }
            heap[hole] = {nx,ny,cost};
        }

    }
    if (retainClosest) {
        if (closestX==sx && closestY==sy) return {{sx,sy}};
        return reconstruct(closestX,closestY);
    }
    return {};
}

} // namespace

std::vector<std::array<int, 2>> openPointRoute(int size, int sx, int sy, int tx, int ty,
                                               const std::function<bool(int,int)> &passable) {
    return tileRoute(size, sx, sy, tx, ty, {tx,ty,tx,ty}, passable);
}

std::vector<std::array<int, 2>> tilePointRoute(const CoarsePathGrid &grid, int sx, int sy,
                                               int tx, int ty, int maxExpansions) {
    return tilePointRoute(grid, sx, sy, tx, ty, {}, maxExpansions);
}

std::vector<std::array<int, 2>> tilePointRoute(const CoarsePathGrid &grid, int sx, int sy, int tx, int ty,
                                               const std::function<bool(int,int)> &occupied, int maxExpansions, bool retainClosest) {
    return tileRoute(grid.size, sx, sy, tx, ty, {tx,ty,tx,ty},
                     [&](int x,int y) { return grid.at(x,y,0).edges && (!occupied || !occupied(x,y)); }, {}, maxExpansions, retainClosest);
}

std::vector<std::array<int, 2>> tileTargetRoute(int size, int sx, int sy, int tx, int ty,
                                                float x, float y, float halfX, float halfY,
                                               const std::function<bool(int,int)> &passable,
                                                const std::function<bool(int,int)> &canEnterGoal, int maxExpansions) {
    // 4bd781 and 4be100 accept the center tile or the occupied footprint.
    const int right = std::max(int(x), int(double(x) + halfX - .01f));
    const int bottom = std::max(int(y), int(double(y) + halfY - .01f));
    return tileRoute(size, sx, sy, tx, ty,
                     {int(double(x) - halfX), int(double(y) - halfY), right, bottom}, passable, canEnterGoal, maxExpansions);
}

CoarsePathGrid buildCoarsePathGrid(int size, const std::function<bool(int,int)> &passable) {
    if (size <= 0) return {};
    CoarsePathGrid grid;
    grid.size = size;
    auto &leaves = grid.levels[0];
    leaves.resize(size_t(size) * size);
    std::vector<uint8_t> open(leaves.size());
    for (int x = 0; x < size; ++x)
        for (int y = 0; y < size; ++y)
            open[size_t(x) * size + y] = passable(x,y);
    for (int x = 0; x < size; ++x) {
        for (int y = 0; y < size; ++y) {
            const size_t i = size_t(x) * size + y;
            if (!open[i]) continue;
            leaves[i].edges = ((y > 0 && open[i-1]) ? 1 : 0) |
                              ((x > 0 && open[i-size]) ? 2 : 0) |
                              ((x+1 < size && open[i+size]) ? 4 : 0) |
                              ((y+1 < size && open[i+1]) ? 8 : 0);
        }
    }
    int childSide = size;
    for (int level = 1; level <= 3; ++level) {
        const int side = (childSide + 1) / 2;
        auto &parents = grid.levels[level];
        parents.resize(size_t(side) * side);
        for (int x = 0; x < side; ++x) {
            for (int y = 0; y < side; ++y) {
                auto &parent = parents[size_t(x) * side + y];
                std::array<CoarsePathCell*,4> children{};
                std::array<uint8_t,4> edges{};
                int active = 0;
                bool subdivided = false;
                for (int i = 0; i < 4; ++i) {
                    const int cx = 2*x + (i & 1), cy = 2*y + (i >> 1);
                    if (cx >= childSide || cy >= childSide) {
                        parent.flags |= uint8_t(1u << i);
                        continue;
                    }
                    auto &child = grid.levels[level-1][size_t(cx) * childSide + cy];
                    children[i] = &child;
                    edges[i] = child.edges;
                    active += child.edges != 0;
                    subdivided |= (child.flags & 0x40) != 0;
                }
                parent.edges = ((edges[0] | edges[1]) & 1) | ((edges[0] | edges[2]) & 2) |
                               ((edges[1] | edges[3]) & 4) | ((edges[2] | edges[3]) & 8);
                const int internal = ((edges[0] & 4) != 0) + ((edges[1] & 8) != 0) +
                                     ((edges[3] & 2) != 0) + ((edges[2] & 1) != 0);
                // The four children form a square. With fewer than active-1 links
                // they are disconnected. 497c70 also splits a three-sided detour.
                if (subdivided || internal == 3 || internal < active-1) {
                    parent.flags |= 0x40;
                    for (auto *child : children)
                        if (child && !(child->flags & 0x40)) child->flags |= 0x20;
                } else if (level == 3) {
                    parent.flags |= 0x20;
                }
            }
        }
        childSide = side;
    }
    return grid;
}

// Block coordinates and direction bits use the original map axes.
std::vector<std::array<int, 2>> coarseTargetRoute(const CoarsePathGrid &grid, int sx, int sy, float targetX,
                                                  float targetY, float radius, bool allowPartial) {
    constexpr unsigned representative = 0x20, subdivided = 0x40;
    using Block = std::array<int, 3>;
    const auto inside = [&](int x, int y) { return x >= 0 && y >= 0 && x < grid.size && y < grid.size; };
    if (!(std::isfinite(radius) && radius >= 0 && targetX >= 0 && targetY >= 0 && targetX < grid.size &&
          targetY < grid.size))
        return {};
    if (!inside(sx, sy)) return {};
    const auto at = [&](Block block) { return grid.at(block[0], block[1], block[2]); };
    const auto blockAt = [&](int x, int y) {
        Block block{};
        for (int k = 3; k >= 0; --k) {
            block = {x >> k, y >> k, k};
            if (k == 0 || (at(block).flags & representative)) break;
        }
        return block;
    };
    const auto bound = [&](double tile) { return int(std::clamp(tile, 0.0, double(grid.size - 1))); };
    const int gx = int(targetX), gy = int(targetY);
    std::set<Block> goals;
    // The original tests the boundary blocks as a whole, including tiles outside the box.
    const int left = bound(double(targetX) - radius), right = bound(double(targetX) + radius);
    const int top = bound(double(targetY) - radius), bottom = bound(double(targetY) + radius);
    for (int x = left & ~7; x <= std::min(grid.size - 1, right | 7); ++x) {
        for (int y = top & ~7; y <= std::min(grid.size - 1, bottom | 7); ++y) {
            if (!(grid.at(x, y, 0).edges & 15)) continue;
            const float dx = std::max(0.f, std::abs(x + .5f - targetX) - radius);
            const float dy = std::max(0.f, std::abs(y + .5f - targetY) - radius);
            if (dx * dx + dy * dy > .25f) continue;
            const Block b = blockAt(x, y);
            const int level = b[2];
            if (b[0] >= (left >> level) && b[0] <= (right >> level) && b[1] >= (top >> level) &&
                b[1] <= (bottom >> level))
                goals.insert(b);
        }
    }
    if (goals.empty()) goals.insert(blockAt(gx, gy));
    // Descend the admitted block. The original scores positive offsets on each axis.
    const auto terminal = [&](Block block, bool reached) -> std::array<int, 2> {
        if (reached && (grid.at(gx, gy, 0).edges & 15)) return {gx, gy};
        while (block[2] > 0) {
            const int k = block[2] - 1, x = block[0] * 2, y = block[1] * 2;
            int best = std::numeric_limits<int>::max();
            block = {x, y, k};
            for (int i = x; i <= x + 1; ++i)
                for (int j = y; j <= y + 1; ++j) {
                    if (!inside(i << k, j << k)) continue;
                    const auto c = grid.at(i, j, k);
                    if (!(c.edges & 15) || (c.flags & 15) == 15) continue;
                    const int dist = std::max(0, (gx >> k) - i) + std::max(0, (gy >> k) - j);
                    if (dist < best) {
                        best = dist;
                        block = {i, j, k};
                    }
                }
        }
        return {block[0], block[1]};
    };
    const Block start = blockAt(sx, sy);
    if (!(at(start).edges & 15)) return {};
    if (goals.count(start)) return {terminal(start, true)};
    struct Node {
        Block block;
        int px, py, parent, entry;
        bool turned;
        float cost;
    };
    std::vector<Node> nodes{{start, sx, sy, -1, 0, false, 0}};

    // Each transition crosses a shared block side. Aim from the last emitted tile
    // toward the crossing two parents ahead (499240 and 499590).
    const auto crossing = [&](int i, std::array<int, 2> from, std::array<int, 2> toward, bool midpoint) {
        const auto &node = nodes[i];
        const Block small =
            node.block[2] <= nodes[node.parent].block[2] ? node.block : nodes[node.parent].block;
        const int d = node.entry, axis = (d == 1 || d == 8) ? 1 : 0, other = 1 - axis;
        const int width = 1 << node.block[2], span = 1 << small[2];
        const int edge =
            std::min(grid.size - 1, node.block[axis] * width + ((d == 4 || d == 8) ? width - 1 : 0));
        const int low = small[other] * span, high = std::min(grid.size - 1, low + span - 1);
        int aim = from[other];
        const int along = toward[axis] - from[axis];
        if (midpoint) {
            aim = std::min(high, low + span / 2);
            std::array<int, 2> point = axis ? std::array<int, 2>{aim, edge} : std::array<int, 2>{edge, aim};
            if (span == 1) return point;
            int choice = aim, limit = high - low + 1;
            for (int t = aim; t <= high; ++t) {
                point[other] = t;
                if (grid.at(point[0], point[1], 0).edges & d) {
                    choice = t;
                    limit = t - aim;
                    break;
                }
            }
            for (int t = aim; t >= low && aim - t < limit; --t) {
                // The reverse Y scan at 49977f indexes the column by the midpoint Y.
                const int testX = axis ? t : aim, testY = axis ? edge : t;
                if (grid.at(testX, testY, 0).edges & d) {
                    choice = t;
                    break;
                }
            }
            point[other] = choice;
            return point;
        } else if (along && ((d == 1 || d == 2) ? edge <= from[axis] : edge >= from[axis]))
            aim += (edge - from[axis]) * (toward[other] - from[other]) / along;
        int bestDistance = std::numeric_limits<int>::max();
        std::array<int, 2> chosen{-1, -1};
        for (int t = high; t >= low; --t) {
            const std::array<int, 2> p = axis ? std::array<int, 2>{t, edge} : std::array<int, 2>{edge, t};
            const int distance = std::abs(t - aim);
            if ((grid.at(p[0], p[1], 0).edges & d) && distance < bestDistance) {
                chosen = p;
                bestDistance = distance;
            }
        }
        return chosen;
    };
    const auto reconstruct = [&](int index, bool reached) {
        std::vector<std::array<int, 2>> route{terminal(nodes[index].block, reached)};
        std::array<int, 2> anchor{gx, gy};
        while (nodes[index].parent >= 0) {
            const int parent = nodes[index].parent;
            const int grandparent = nodes[parent].parent;
            std::array<int, 2> toward{sx, sy};
            if (grandparent >= 0 && nodes[grandparent].parent >= 0)
                toward = crossing(grandparent, {}, {}, true);
            anchor = crossing(index, anchor, toward, false);
            if (anchor[0] < 0 || anchor[1] < 0) return std::vector<std::array<int, 2>>{};
            route.push_back(anchor);
            index = parent;
        }
        std::reverse(route.begin(), route.end());
        return route;
    };
    // Equal scores are inserted before older nodes.
    std::priority_queue<std::pair<float, int>> open;
    open.push({-std::hypot(float(gx - sx), float(gy - sy)), 0});
    float closestDistance = std::numeric_limits<float>::infinity();
    int closest = -1;
    std::set<Block> closed;
    while (!open.empty()) {
        const int index = open.top().second;
        const float total = -open.top().first;
        open.pop();
        const Node current = nodes[index];
        if (!closed.insert(current.block).second) continue;
        // 498820 retains the first popped node with the smallest stored total minus travelled cost.
        const float distance = total - current.cost;
        if (allowPartial && distance < closestDistance) {
            closestDistance = distance;
            closest = index;
        }
        const auto [x, y, k] = current.block;
        const auto admit = [&](auto &&self, Block block, int direction) -> std::optional<int> {
            if (block[2] < 0 || block[2] > 3 ||
                !inside(block[0] * (1 << block[2]), block[1] * (1 << block[2])))
                return {};
            const auto cell = at(block);
            if (!(cell.edges & direction)) return {};
            if (!(cell.flags & representative)) {
                if (!(cell.flags & subdivided))
                    return self(self, {block[0] / 2, block[1] / 2, block[2] + 1}, direction);
                constexpr int faces[] = {3, 5, 10, 12};
                for (int child = 0; child < 4; ++child)
                    if (faces[child] & direction) {
                        auto found =
                            self(self, {2 * block[0] + child % 2, 2 * block[1] + child / 2, block[2] - 1},
                                 direction);
                        if (found) return found;
                    }
                return {};
            }
            if (closed.count(block)) return {};

            // On alternate orthogonal turns the original prices the diagonal from the parent.
            const bool turn =
                current.parent >= 0 && !current.turned && bool(current.entry & 6) != bool(direction & 6);
            const Node &from = turn ? nodes[current.parent] : current;
            const int width = 1 << block[2], px = block[0] * width + width / 2,
                      py = block[1] * width + width / 2;
            // 498ace loads the turn multiplier from a four-byte constant before adding the step.
            const double baseCost = turn ? double(1.1f) * from.cost : from.cost;
            const float cost = baseCost + std::hypot(double(px - from.px), double(py - from.py));
            const float remaining = std::hypot(double(gx - px), double(gy - py));
            nodes.push_back({block, px, py, index, direction, turn, cost});
            if (goals.count(block)) return int(nodes.size() - 1);
            open.push({-(cost + remaining), int(nodes.size() - 1)});
            return {};
        };
        // Offset, exit edge and opposite entry edge in original expansion order.
        constexpr int steps[][4] = {{-1, 0, 2, 4}, {1, 0, 4, 2}, {0, -1, 1, 8}, {0, 1, 8, 1}};
        for (const auto &s : steps)
            if (at(current.block).edges & s[2]) {
                if (auto result = admit(admit, {x + s[0], y + s[1], k}, s[3])) return reconstruct(*result, true);
            }
    }
    return closest >= 0 ? reconstruct(closest, false) : std::vector<std::array<int, 2>>{};
}

void TilePathfinder::build(int size, const std::function<bool(int, int)> &passable,
                           const std::function<bool(int, int, int)> &edgeClear) {
    size_ = std::max(0, size);
    passable_.assign((size_t)size_ * size_, 0);
    edges_.assign((size_t)size_ * size_, 0);
    for (int y = 0; y < size_; y++)
        for (int x = 0; x < size_; x++)
            passable_[(size_t)y * size_ + x] = passable(x, y) ? 1 : 0;
    for (int y = 0; y < size_; y++)
        for (int x = 0; x < size_; x++) {
            if (!passable_[(size_t)y * size_ + x]) continue;
            uint8_t bits = 0;
            if (this->passable(x + 1, y) && (!edgeClear || edgeClear(x, y, 0)))
                bits |= 1;
            if (this->passable(x, y + 1) && (!edgeClear || edgeClear(x, y, 1)))
                bits |= 2;
            edges_[(size_t)y * size_ + x] = bits;
        }
}

// Cardinal step (dx, dy) out of tile (x, y).
bool TilePathfinder::edge(int x, int y, int dx, int dy) const {
    if (dx == 1) return passable(x, y) && (edges_[(size_t)y * size_ + x] & 1);
    if (dx == -1) return passable(x - 1, y) && (edges_[(size_t)y * size_ + x - 1] & 1);
    if (dy == 1) return passable(x, y) && (edges_[(size_t)y * size_ + x] & 2);
    if (dy == -1) return passable(x, y - 1) && (edges_[(size_t)(y - 1) * size_ + x] & 2);
    return false;
}

static float footprintDistance(float cx, float cy, const PathGoal &goal) {
    const float dx = std::max(0.0f, std::abs(cx - goal.x) - goal.halfX);
    const float dy = std::max(0.0f, std::abs(cy - goal.y) - goal.halfY);
    return std::sqrt(dx * dx + dy * dy);
}

PathResult TilePathfinder::find(float sx, float sy, const PathGoal &goal,
                                std::vector<std::array<float, 2>> &out,
                                int maxExpansions,
                                const std::function<bool(int, int)> &startClear, const TileBounds *bounds) {
    out.clear();
    if (size_ <= 0) return PathResult::Failed;
    const size_t count = (size_t)size_ * size_;
    if (cost_.size() != count) {
        cost_.assign(count, 0.0f);
        parent_.assign(count, -1);
        stamp_.assign(count, 0);
        closed_.assign(count, 0);
        generation_ = 0;
    }
    if (++generation_ == 0) {
        std::fill(stamp_.begin(), stamp_.end(), 0);
        generation_ = 1;
    }
    auto clampTile = [this](float v) {
        return std::max(0, std::min(size_ - 1, (int)std::floor(v)));
    };
    const int startX = clampTile(sx), startY = clampTile(sy);
    const int goalTileX = clampTile(goal.x), goalTileY = clampTile(goal.y);
    const int start = startY * size_ + startX;
    // Tiles whose centre is within range + half a tile of the footprint are
    // goal tiles (the original adds 0.5 to the range for the same reason).
    const float goalReach = goal.range + 0.5f;
    auto isGoal = [&](int x, int y) {
        return footprintDistance(x + 0.5f, y + 0.5f, goal) <= goalReach;
    };
    auto heuristic = [&](int x, int y) {
        const float dx = (float)(goalTileX - x), dy = (float)(goalTileY - y);
        return std::sqrt(dx * dx + dy * dy);
    };
    struct Open {
        float f;
        int index;
        bool operator<(const Open &o) const { return f > o.f; }
    };
    std::priority_queue<Open> open;
    auto visit = [&](int index, float g, int parent) {
        stamp_[(size_t)index] = generation_;
        cost_[(size_t)index] = g;
        parent_[(size_t)index] = parent;
        closed_[(size_t)index] = 0;
    };
    const bool startCentreClear =
        startClear && passable(startX, startY) && startClear(startX, startY);
    visit(start, 0.0f, -1);
    open.push({heuristic(startX, startY), start});
    int best = start;
    float bestH = heuristic(startX, startY);
    int found = -1;
    int expansions = 0;
    static const int dirs[8][2] = {{1, 0}, {-1, 0}, {0, 1}, {0, -1},
                                   {1, 1}, {-1, 1}, {1, -1}, {-1, -1}};
    while (!open.empty() && expansions < maxExpansions) {
        const Open current = open.top();
        open.pop();
        const int index = current.index;
        if (stamp_[(size_t)index] != generation_ || closed_[(size_t)index]) continue;
        closed_[(size_t)index] = 1;
        expansions++;
        const int cx = index % size_, cy = index / size_;
        const float h = heuristic(cx, cy);
        if (h < bestH) {
            bestH = h;
            best = index;
        }
        if ((index == start || passable(cx, cy)) && isGoal(cx, cy)) {
            found = index;
            break;
        }
        const float g = cost_[(size_t)index];
        for (const auto &d : dirs) {
            const int nx = cx + d[0], ny = cy + d[1];
            if (bounds && !bounds->contains(nx,ny)) continue;
            if (!passable(nx, ny)) continue;
            const bool diagonal = d[0] != 0 && d[1] != 0;
            if (index == start && startClear) {
                // The unit is somewhere inside its tile: test the real step,
                // or a step via its own tile centre (the caller inserts that
                // centre as a waypoint when the direct step is blocked).
                const bool viaCentre =
                    startCentreClear &&
                    (diagonal ? (passable(cx + d[0], cy) && passable(cx, cy + d[1]) &&
                                 edge(cx, cy, d[0], 0) && edge(cx + d[0], cy, 0, d[1]) &&
                                 edge(cx, cy, 0, d[1]) && edge(cx, cy + d[1], d[0], 0))
                              : edge(cx, cy, d[0], d[1]));
                if (!viaCentre && !startClear(nx, ny)) continue;
            } else if (!diagonal) {
                if (!edge(cx, cy, d[0], d[1])) continue;
            } else if (!passable(cx + d[0], cy) || !passable(cx, cy + d[1]) ||
                       !edge(cx, cy, d[0], 0) || !edge(cx + d[0], cy, 0, d[1]) ||
                       !edge(cx, cy, 0, d[1]) || !edge(cx, cy + d[1], d[0], 0)) {
                continue; // no corner cutting
            }
            const int next = ny * size_ + nx;
            const float ng = g + (diagonal ? 1.41421356f : 1.0f);
            if (stamp_[(size_t)next] == generation_ &&
                (closed_[(size_t)next] || ng >= cost_[(size_t)next]))
                continue;
            visit(next, ng, index);
            open.push({ng + heuristic(nx, ny), next});
        }
    }
    const int end = found >= 0 ? found : best;
    if (end == start) return found >= 0 ? PathResult::Complete : PathResult::Failed;
    std::vector<int> reverse;
    for (int node = end; node != start && node >= 0; node = parent_[(size_t)node])
        reverse.push_back(node);
    for (auto it = reverse.rbegin(); it != reverse.rend(); ++it)
        out.push_back({(*it % size_) + 0.5f, (*it / size_) + 0.5f});
    return found >= 0 ? PathResult::Complete : PathResult::Partial;
}

} // namespace swgb
