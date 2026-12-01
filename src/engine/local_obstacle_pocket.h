// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "local_obstacle_path.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <limits>
#include <utility>
#include <vector>

namespace swgb {

using LocalPathPoint = std::array<float, 2>;
using LocalPathRect = std::array<float, 4>;

// Each merged group stores its convex hull clockwise, beginning with the
// rightmost point of the upper edge. Hull rays retain that edge index.
inline std::vector<LocalPathPoint> localObstacleHull(const std::vector<LocalPathRect> &rects) {
    std::vector<LocalPathPoint> corners;
    for (const auto &r : rects)
        for (int x : {0, 2})
            for (int y : {1, 3}) corners.push_back({r[x], r[y]});
    std::sort(corners.begin(), corners.end());
    corners.erase(std::unique(corners.begin(), corners.end()), corners.end());
    if (corners.size() < 3) return {};
    std::vector<LocalPathPoint> hull;
    const auto append = [&](const LocalPathPoint &point, size_t first) {
        while (hull.size() >= first + 2) {
            const auto &a = hull[hull.size() - 2], &b = hull.back();
            if ((b[0] - a[0]) * (point[1] - b[1]) > (b[1] - a[1]) * (point[0] - b[0])) break;
            hull.pop_back();
        }
        hull.push_back(point);
    };
    for (const auto &p : corners) append(p, 0);
    const size_t split = hull.size() - 1;
    for (auto it = corners.rbegin() + 1; it != corners.rend(); ++it) append(*it, split);
    hull.pop_back();
    std::reverse(hull.begin(), hull.end());
    const auto first = std::max_element(hull.begin(), hull.end(), [](auto a, auto b) {
        return a[1] < b[1] || (a[1] == b[1] && a[0] < b[0]);
    });
    std::rotate(hull.begin(), first, hull.end());
    return hull;
}

struct LocalPocketSearch {
    std::vector<LocalPathPoint> path;
    bool exhausted = false;
};

struct LocalHullExit {
    LocalPathPoint point;
    int edge;
};

template <class SegmentClear>
LocalPocketSearch localGoalFaceContact(LocalPathPoint start, LocalPathPoint goal, const LocalPathRect &goalObject,
                                       float radius, const std::vector<LocalPathPoint> &hull,
                                       const std::vector<LocalHullExit> &exits, SegmentClear clear) {
    const auto distance = [](LocalPathPoint a, LocalPathPoint b) {
        return std::hypot(a[0] - b[0], a[1] - b[1]);
    };
    if (exits.empty()) return {};
    // 4ab8b8 splits the entry face at the direct ray, then enqueues the
    // face vertices in both directions. Handle the direct approach when
    // all the exits lie on this face; other faces require a polygon walk.
    const int edge = exits.front().edge;
    if (std::any_of(exits.begin(), exits.end(), [&](const LocalHullExit &exit) { return exit.edge != edge; })) return {};
    const auto &a = hull[edge], &b = hull[(edge + hull.size() - 1) % hull.size()];
    const auto side = [&](LocalPathPoint point) {
        return (b[0] - a[0]) * (point[1] - a[1]) - (b[1] - a[1]) * (point[0] - a[0]);
    };
    const float origin = side(start), destination = side(goal);
    if (origin > 0 || destination <= 0) return {};
    const float t = origin / (origin - destination);
    const LocalPathPoint contact{start[0] + t * (goal[0] - start[0]), start[1] + t * (goal[1] - start[1])};
    if (distance(contact, a) + distance(contact, b) > distance(a, b) + .0001f) return {};
    float lowest = std::numeric_limits<float>::max();
    const LocalHullExit *chosen = nullptr;
    for (const auto &exit : exits) {
        const float cost = distance(contact, exit.point) + distance(exit.point, goal);
        if (cost < lowest) {
            lowest = cost;
            chosen = &exit;
        } else if (cost == lowest) {
            chosen = nullptr;
        }
    }
    if (!chosen || !clear(start, chosen->point)) return {};
    // 551c60 measures from the candidate to the raw bounds of the first
    // object registered at the destination. Contact finishes this leg.
    const auto &end = chosen->point;
    const float dx = std::max({0.f, goalObject[0] - end[0], end[0] - goalObject[2]});
    const float dy = std::max({0.f, goalObject[1] - end[1], end[1] - goalObject[3]});
    if (std::hypot(dx, dy) > radius + .0001f) return {};
    return {{end}, false};
}

inline std::vector<size_t> localObstacleComponent(const std::vector<LocalPathRect> &obstacles, size_t root) {
    std::vector<size_t> component{root};
    std::vector<bool> included(obstacles.size());
    included[component.front()] = true;
    for (size_t j = 0; j < component.size(); ++j) {
        const auto &r = obstacles[component[j]];
        for (size_t i = 0; i < obstacles.size(); ++i) {
            const auto &q = obstacles[i];
            if (included[i] || q[0] > r[2] || q[2] < r[0] || q[1] > r[3] || q[3] < r[1]) continue;
            included[i] = true;
            component.push_back(i);
        }
    }
    std::sort(component.begin(), component.end());
    return component;
}

inline bool localRectContains(const LocalPathRect &r, LocalPathPoint p) {
    return p[0] > r[0] && p[0] < r[2] && p[1] > r[1] && p[1] < r[3];
}

inline bool localHullContains(const std::vector<LocalPathPoint> &hull, const LocalPathPoint &p) {
    for (size_t i = 0; i < hull.size(); ++i) {
        const auto &a = hull[i], &b = hull[(i + 1) % hull.size()];
        if ((b[0] - a[0]) * (p[1] - a[1]) >= (b[1] - a[1]) * (p[0] - a[0])) return false;
    }
    return !hull.empty();
}

struct LocalRangeTarget {
    LocalPathRect bounds;
    float range;
};

template <class SegmentClear>
LocalPocketSearch searchLocalPocket(LocalPathPoint start, LocalPathPoint goal, const LocalPathRect &limits,
                                     float radius, const std::vector<LocalPathRect> &rects,
                                     const std::vector<LocalPathPoint> &hull, bool buried, bool reverse,
                                     SegmentClear clear, const LocalPathRect *goalObject,
                                     const LocalRangeTarget *target) {
    const auto distance = [](LocalPathPoint a, LocalPathPoint b) {
        return std::hypot(a[0] - b[0], a[1] - b[1]);
    };
    struct Node {
        LocalPathPoint point;
        float cost, remaining;
        int parent, rect, side, direction;
    };
    std::vector<Node> nodes{{start, 0, distance(start, goal), -1, -1, -1, -1}};
    std::vector<int> open{0}, closed;
    // 4abe40 seeds a ring around an occupied origin. In reverse it seeds the
    // goal instead and orders those samples by travel cost alone.
    std::vector<LocalHullExit> exits;
    const bool obstructedStart = target && std::any_of(rects.begin(), rects.end(),
        [&](const auto &box) { return localRectContains(box, start); });
    if (reverse || obstructedStart) {
        open.clear();
        closed.push_back(0);
        const LocalPathPoint origin = reverse ? goal : start;
        nodes[0].point = origin;
        for (auto v : localBlockedGoalDirections) {
            LocalPathPoint sample{float(origin[0] + double(v[0]) * 2 * radius),
                                  float(origin[1] + double(v[1]) * 2 * radius)};
            if (std::any_of(rects.begin(), rects.end(), [&](const auto &r) { return localRectContains(r, sample); })) continue;
            const float length = distance(origin, sample);
            const float remaining = reverse ? 0 : distance(sample, goal);
            const auto position = std::find_if(open.begin(), open.end(), [&](int n) { return length + remaining <= nodes[n].cost + nodes[n].remaining; });
            open.insert(position, int(nodes.size()));
            nodes.push_back({sample, length, remaining, 0, -1, -1, -1});
        }
    }
    bool reached = false;
    int best = 0;
    while (!open.empty() && closed.size() < 64 && exits.size() < 4) {
        const int index = open.front();
        open.erase(open.begin());
        closed.push_back(index);
        const auto node = nodes[index];
        const auto p = node.point;
        if (p[0] <= limits[0] || p[1] <= limits[1] || p[0] >= limits[2] || p[1] >= limits[3]) {
            if (!buried) return {};
            break;
        }
        if (target) {
            const auto &r = target->bounds;
            const float dx = std::max({0.f, r[0]-p[0], p[0]-r[2]});
            const float dy = std::max({0.f, r[1]-p[1], p[1]-r[3]});
            if (std::hypot(dx, dy) <= radius + target->range + .0001f) {
                reached = true;
                best = index;
                break;
            }
            if (clear(p, goal)) {
                best = int(nodes.size());
                nodes.push_back({goal, node.cost + distance(p,goal), 0, index, -1, -1, -1});
                reached = true;
                break;
            }
        }
        if (!target && !buried && (node.remaining * node.remaining <= radius * radius + .0001f || clear(p, goal)))
            return {};
        if (node.remaining < nodes[best].remaining) best = index;
        for (int dir = 0; dir < 4; ++dir) {
            constexpr int blockedDirection[]{0, 2, 1, 3};
            if (node.direction >= 0 && node.direction / 2 == dir / 2) continue;
            if (node.side >= 0 && node.side < 4 && blockedDirection[node.side] == dir) continue;
            const int axis = 1 - dir / 2, other = 1 - axis, sign = dir % 2 ? 1 : -1;
            const float origin = sign * p[axis];
            float length = std::numeric_limits<float>::infinity();
            int obstacle = -1, side = -1;
            for (size_t i = 0; i < rects.size(); ++i) {
                const auto &r = rects[i];
                if (p[other] < r[other] || p[other] > r[other + 2]) continue;
                const float near = sign * r[axis + (sign < 0 ? 2 : 0)],
                            far = sign * r[axis + (sign > 0 ? 2 : 0)];
                const bool atNear = origin < near || (origin == near && int(i) != node.rect);
                if (!atNear && origin >= far) continue;
                const float travel = (atNear ? near : far) - origin;
                if (travel >= length) continue;
                constexpr int nearSides[]{0, 2, 1, 3}, farSides[]{2, 0, 3, 1};
                length = travel;
                side = atNear ? nearSides[dir] : farSides[dir];
                obstacle = int(i);
            }
            if (obstacle < 0) {
                // A ray escaping the rectangles leaves an exterior path to investigate.
                if (!buried && !target) return {};
                for (size_t i = 0; i < hull.size(); ++i) {
                    const auto &a = hull[i], &b = hull[(i + hull.size() - 1) % hull.size()];
                    if (p[other] < std::min(a[other], b[other]) || p[other] > std::max(a[other], b[other]))
                        continue;
                    float end;
                    if (a[other] == b[other]) {
                        if (std::max(sign * a[axis], sign * b[axis]) < origin) continue;
                        end = std::max(origin, std::min(sign * a[axis], sign * b[axis]));
                    } else
                        end = sign *
                              (a[axis] + (b[axis] - a[axis]) * (p[other] - a[other]) / (b[other] - a[other]));
                    if (end < origin || end - origin >= length) continue;
                    length = end - origin;
                    side = int(i);
                }
            }
            if (!std::isfinite(length)) continue;
            LocalPathPoint next = p;
            next[axis] = sign * (origin + length);
            const float cost = node.cost + length, remaining = reverse ? 0 : distance(next, goal);
            if (reverse && obstacle < 0) {
                if (exits.size() < 4 && std::none_of(exits.begin(), exits.end(), [&](const auto &exit) { return exit.point == next; }))
                    exits.push_back({next, side});
                continue;
            }
            const auto samePoint = [&](int n) {
                const auto &q = nodes[n].point;
                return std::abs(q[0] - next[0]) < 1e-7f && std::abs(q[1] - next[1]) < 1e-7f;
            };
            // 4aa130 skips the latest closed node in its duplicate scan.
            if (std::any_of(closed.begin(), closed.end() - 1,
                            [&](int n) { return samePoint(n) && nodes[n].cost <= cost; }))
                continue;
            const auto previous = std::find_if(open.begin(), open.end(), samePoint);
            if (previous != open.end()) {
                if (nodes[*previous].cost <= cost) continue;
                open.erase(previous);
            }
            const auto position = std::find_if(open.begin(), open.end(), [&](int n) {
                return cost + remaining < nodes[n].cost + nodes[n].remaining;
            });
            open.insert(position, int(nodes.size()));
            nodes.push_back({next, cost, remaining, index, obstacle, side, dir});
        }
    }
    if (reverse) return localGoalFaceContact(start, goal, *goalObject, radius, hull, exits, clear);
    // When every ray hits a face and the open list empties, 4aaa20 returns
    // status 3. An open tile in a different gap still needs the tile solver.
    if (target && !reached) return {{}, open.empty()};
    if (!buried && !target) return {{}, open.empty()};
    std::vector<LocalPathPoint> route;
    for (int n = best; n > 0;) {
        route.push_back(nodes[n].point);
        int parent = nodes[n].parent;
        while (parent > 0 && clear(nodes[n].point, nodes[nodes[parent].parent].point))
            parent = nodes[parent].parent;
        if (!target && !clear(nodes[n].point, nodes[parent].point)) return {};
        n = parent;
    }
    std::reverse(route.begin(), route.end());
    return {std::move(route), false};
}
// 4abe40 retains the visited point nearest the requested goal. Rays may
// land on a rectangle face or on the hull. 4ac650 then removes clear bends
// beginning at the terminal end of the parent chain.
template <class SegmentClear>
LocalPocketSearch localObstaclePocketSearch(LocalPathPoint start, LocalPathPoint goal,
                                            const LocalPathRect &limits, float radius,
                                            const std::vector<LocalPathRect> &obstacles, SegmentClear clear,
                                            const LocalPathRect *goalObject = nullptr) {
    // Restrict rays to the connected footprints surrounding the requested point.
    auto root =
        std::find_if(obstacles.begin(), obstacles.end(), [&](const auto &r) { return localRectContains(r, goal); });
    const bool buried = root != obstacles.end();
    if (!buried) {
        // An open coarse waypoint may be in another gap of this same polygon.
        // Start on a footprint face to identify the relevant group.
        root = std::find_if(obstacles.begin(), obstacles.end(), [&](const auto &r) {
            return start[0] >= r[0] && start[0] <= r[2] && start[1] >= r[1] && start[1] <= r[3];
        });
        if (root == obstacles.end()) return {};
    }
    const auto component = localObstacleComponent(obstacles, size_t(root - obstacles.begin()));
    if (component.size() < 2) return {};
    std::vector<LocalPathRect> rects;
    for (auto i : component) {
        if (localRectContains(obstacles[i], start)) return {};
        rects.push_back(obstacles[i]);
    }
    const auto hull = localObstacleHull(rects);
    const bool reverse = goalObject && buried && !localHullContains(hull, start);
    if (!localHullContains(hull, goal) || (!reverse && !localHullContains(hull, start)) || (goalObject && !reverse)) return {};
    return searchLocalPocket(start,goal,limits,radius,rects,hull,buried,reverse,clear,goalObject,nullptr);
}
} // namespace swgb
