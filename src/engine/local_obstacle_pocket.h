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
inline std::vector<LocalPathPoint> localCornerHull(std::vector<LocalPathPoint> corners) {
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

inline std::vector<LocalPathPoint> localObstacleHull(const std::vector<LocalPathRect> &rects) {
    std::vector<LocalPathPoint> corners;
    corners.reserve(4 * rects.size());
    for (const auto &r : rects)
        for (int x : {0, 2})
            for (int y : {1, 3}) corners.push_back({r[x], r[y]});
    return localCornerHull(std::move(corners));
}

struct LocalPocketSearch {
    std::vector<LocalPathPoint> path;
    bool exhausted = false;
    bool partial = false;
    bool noCloserNode = false;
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

// 4a9e40 merges against the current polygon. Connecting two rectangles can
// cover a third obstruction even when its rectangle touches neither of them.
inline std::vector<std::vector<size_t>> localObstacleComponents(const std::vector<LocalPathRect> &obstacles) {
    struct Group {
        std::vector<size_t> indices;
        std::vector<LocalPathPoint> hull;
        LocalPathRect extent;
    };
    const auto separated=[](const auto &a,const auto &b) {
        for(size_t i=0;i<a.size();++i) {
            const auto &p=a[i], &q=a[(i+1)%a.size()];
            if(std::all_of(b.begin(),b.end(),[&](LocalPathPoint r) {
                return double(q[0]-p[0])*(r[1]-p[1])>double(q[1]-p[1])*(r[0]-p[0]);
            })) return true;
        }
        return false;
    };
    std::vector<Group> groups;
    for(size_t i=0;i<obstacles.size();++i) {
        const auto &r=obstacles[i];
        Group merged{{i},localObstacleHull({r}),r};
        for(size_t j=0;j<groups.size();) {
            auto &g=groups[j];
            const auto &a=g.extent, &b=merged.extent;
            if(a[2]<b[0] || b[2]<a[0] || a[3]<b[1] || b[3]<a[1] ||
               separated(g.hull,merged.hull) || separated(merged.hull,g.hull)) {++j;continue;}
            // The hull of a union depends only on the two outlines. Dense forests
            // otherwise sort every interior tree corner again at each merge.
            if (merged.indices.size()<g.indices.size()) merged.indices.swap(g.indices);
            merged.indices.insert(merged.indices.end(),g.indices.begin(),g.indices.end());
            if (merged.hull.empty() || g.hull.empty()) {
                // A point or line may not have a polygon yet.
                std::vector<LocalPathRect> boxes;
                for (auto index:merged.indices) boxes.push_back(obstacles[index]);
                merged.hull=localObstacleHull(boxes);
            } else {
                merged.hull.insert(merged.hull.end(),g.hull.begin(),g.hull.end());
                merged.hull=localCornerHull(std::move(merged.hull));
            }
            merged.extent={std::min(a[0],b[0]),std::min(a[1],b[1]),std::max(a[2],b[2]),std::max(a[3],b[3])};
            groups.erase(groups.begin()+j);
            j=0;
        }
        groups.push_back(std::move(merged));
    }
    std::vector<std::vector<size_t>> result;
    for(auto &g:groups) {
        std::sort(g.indices.begin(),g.indices.end());
        result.push_back(std::move(g.indices));
    }
    std::sort(result.begin(),result.end(),[](const auto &a,const auto &b){return a.front()<b.front();});
    return result;
}

inline std::vector<size_t> localObstacleComponent(const std::vector<LocalPathRect> &obstacles,size_t root) {
    for(auto &group:localObstacleComponents(obstacles))
        if(std::binary_search(group.begin(),group.end(),root)) return std::move(group);
    return {};
}

inline bool localRectContains(const LocalPathRect &r, LocalPathPoint p) {
    return p[0] > r[0] && p[0] < r[2] && p[1] > r[1] && p[1] < r[3];
}

inline bool localHullContainsByRay(const std::vector<LocalPathPoint> &hull, const LocalPathPoint &p) {
    // 4a7bc0 counts crossings to the right, with a half-open vertical interval at each vertex.
    bool inside=false;
    for (size_t i=0; i<hull.size(); ++i) {
        const auto &a=hull[i], &b=hull[i==0 ? hull.size()-1 : i-1];
        if ((a[1]>p[1])==(b[1]>p[1])) continue;
        const double hit=double(a[0])+(double(b[0])-a[0])*(double(p[1])-a[1])/(double(b[1])-a[1]);
        if (p[0]<hit) inside=!inside;
    }
    return inside;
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

    bool reached(LocalPathPoint point,float radius) const {
        const float dx=std::max({0.f,bounds[0]-point[0],point[0]-bounds[2]});
        const float dy=std::max({0.f,bounds[1]-point[1],point[1]-bounds[3]});
        return std::hypot(dx,dy)<=radius+range+.0001f;
    }
};

template <class SegmentClear>
LocalPocketSearch searchLocalPocket(LocalPathPoint start, LocalPathPoint goal, const LocalPathRect &limits,
                                     float radius, const std::vector<LocalPathRect> &rects,
                                     const std::vector<LocalPathPoint> &hull, bool buried, bool reverse,
                                     SegmentClear clear, const LocalPathRect *goalObject,
                                     const LocalRangeTarget *target,
                                     std::vector<std::vector<LocalPathPoint>> *originExits = nullptr,bool nudgeExit=true) {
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
    const bool obstructedStart = (target || originExits) && std::any_of(rects.begin(), rects.end(),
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
            const float remaining = reverse || originExits ? 0 : distance(sample, goal);
            const auto position = std::find_if(open.begin(), open.end(), [&](int n) { return length + remaining <= nodes[n].cost + nodes[n].remaining; });
            open.insert(position, int(nodes.size()));
            nodes.push_back({sample, length, remaining, 0, -1, -1, -1});
        }
    }
    // 4abfef returns status 3 if an occupied origin has no free starting sample.
    if (target && open.empty()) return {{},true};
    std::array<float,4> exitCosts{};
    bool reached = false;
    int best = 0;
    // 4abe40 counts popped nodes. Seeding the origin and recording an exit do not use a visit.
    for (int visit=0; visit<64 && !open.empty() && exits.size()<4 &&
                    (!originExits || originExits->size()<4); ++visit) {
        int index = open.front();
        open.erase(open.begin());
        closed.push_back(index);
        auto node = nodes[index];
        auto p = node.point;
        // 4ac0e5 tests the radius-adjusted window inclusively on all four sides.
        if (p[0] < limits[0] || p[1] < limits[1] || p[0] > limits[2] || p[1] > limits[3]) {
            if (!buried) return {};
            break;
        }
        if (target) {
            if (target->reached(p,radius)) {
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
        if (!originExits && !target && !buried && (node.remaining * node.remaining <= radius * radius + .0001f || clear(p, goal)))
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
            float hullIntercept=0.f;
            if (obstacle < 0) {
                // A ray escaping the rectangles leaves an exterior path to investigate.
                if (!buried && !target && !originExits) return {};
                for (size_t i = 0; i < hull.size(); ++i) {
                    const auto &a = hull[i], &b = hull[(i + hull.size() - 1) % hull.size()];
                    if (p[other] < std::min(a[other], b[other]) || p[other] > std::max(a[other], b[other]))
                        continue;
                    // 4a81f0–4a8670 compare the intercept to the ray origin before storing its float coordinate.
                    double end;
                    if (std::abs(a[other]-b[other])<1e-7f) {
                        if (std::max(sign * a[axis], sign * b[axis]) < origin) continue;
                        end = std::max(origin, std::min(sign * a[axis], sign * b[axis]));
                    } else
                        end = sign *
                              (a[axis] + (double(b[axis])-a[axis]) * ((double(p[other])-a[other])/(b[other]-a[other])));
                    if (end < origin || end - origin >= length) continue;
                    length = end - origin;
                    hullIntercept=float(end);
                    side = int(i);
                }
            }
            if (!std::isfinite(length)) continue;
            LocalPathPoint next = p;
            next[axis] = sign * (obstacle<0 ? hullIntercept : origin+length);
            const float cost = node.cost + distance(p,next), remaining = reverse || originExits ? 0 : distance(next, goal);
            if (originExits && obstacle<0) {
                // Step just outside the intersected hull face (4ac408).
                if (nudgeExit) next[axis]+=sign*.001f;
                if (originExits->size()>=4) continue;
                auto existing=std::find_if(originExits->begin(),originExits->end(),[&](const auto &path){
                    return std::abs(path.back()[0]-next[0])<.01f && std::abs(path.back()[1]-next[1])<.01f;
                });
                const size_t slot=size_t(existing-originExits->begin());
                const float exitCost=node.cost+distance(p,next);
                if (existing==originExits->end() || exitCost<=exitCosts[slot]) {
                    std::vector<LocalPathPoint> path{next};
                    for (int n=index; n>=0; n=nodes[n].parent) path.push_back(nodes[n].point);
                    for (size_t j=0; j+2<path.size();) {
                        if (clear(path[j],path[j+2])) path.erase(path.begin()+j+1);
                        else ++j;
                    }
                    std::reverse(path.begin(),path.end());
                    if (existing==originExits->end()) originExits->push_back(std::move(path));
                    else *existing=std::move(path);
                    exitCosts[slot]=exitCost;
                }
                // 4ac455 retains this exit as the origin of the remaining rays
                // in the same visit, extending the parent chain.
                node={next,node.cost+distance(p,next),0,index,-1,-1,-1};
                index=int(nodes.size());
                nodes.push_back(node);
                // 4aa130 puts the exit on the closed list before exploring the other directions.
                closed.push_back(index);
                p=next;
                continue;
            }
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
            // 4aa130 stores the candidate score as a float, but compares it
            // against the unrounded sum of each queued node's two floats.
            const auto estimate=[&](int n) { return double(nodes[n].cost)+nodes[n].remaining; };
            const float total=cost+remaining;
            auto position=std::find_if(open.begin(),open.end(),[&](int n){return total<estimate(n);});
            if (position==open.end()) {
                // The second scan restarts at the head and stops on equality.
                position=std::find_if(open.begin(),open.end(),[&](int n){return total<=estimate(n);});
            }
            open.insert(position, int(nodes.size()));
            nodes.push_back({next, cost, remaining, index, obstacle, side, dir});
        }
    }
    if (originExits) return {};
    if (reverse) return localGoalFaceContact(start, goal, *goalObject, radius, hull, exits, clear);
    // 4abe40 retains the closest visited point when the requested region
    // waypoint lies behind a blocked face. Status 2 allows the caller to try the hull exits.
    if (target && !reached && best==0) return {{},false,false,true};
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
    return {std::move(route), false, target && !reached};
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
