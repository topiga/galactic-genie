// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "local_obstacle_path.h"
#include "local_obstacle_pocket.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <queue>
#include <vector>

namespace swgb::local_exterior {
using Point = LocalPathPoint;
using Rect = LocalPathRect;
using Polygon = std::vector<Point>;

inline double cross(const Point &a, const Point &b, const Point &c) {
    return (double(b[0]) - a[0]) * (double(c[1]) - a[1]) -
           (double(b[1]) - a[1]) * (double(c[0]) - a[0]);
}

inline bool overlaps(const Rect &a, const Rect &b) {
    return a[0] <= b[2] && a[2] >= b[0] && a[1] <= b[3] && a[3] >= b[1];
}

inline std::vector<Polygon> buildHulls(const std::vector<Rect> &raw, float radius) {
    std::vector<Rect> boxes;
    for (const auto &box : raw)
        if (box[0] < box[2] && box[1] < box[3])
            boxes.push_back({box[0]-radius, box[1]-radius, box[2]+radius, box[3]+radius});
    std::vector<bool> used(boxes.size());
    std::vector<Polygon> result;
    for (size_t i = 0; i < boxes.size(); ++i) {
        if (used[i]) continue;
        used[i] = true;
        std::vector<size_t> group{i};
        std::vector<Rect> component;
        for (size_t k = 0; k < group.size(); ++k) {
            const Rect &b = boxes[group[k]];
            component.push_back(b);
            for (size_t j = i+1; j < boxes.size(); ++j) {
                if (!used[j] && overlaps(b, boxes[j])) {
                    used[j] = true;
                    group.push_back(j);
                }
            }
        }
        result.push_back(localObstacleHull(component));
    }
    return result;
}

struct Contact {
    int polygon = -1;
    int edge = -1;
    double entry = 1;
};

inline Contact firstContact(const Point &from, const Point &to, const std::vector<Polygon> &polygons) {
    Contact nearest;
    for (size_t i = 0; i < polygons.size(); ++i) {
        const auto &p = polygons[i];
        double lo = 0, hi = 1;
        int entering = -1;
        for (size_t j = 0; j < p.size(); ++j) {
            const Point &a = p[j], &b = p[(j+1)%p.size()];
            const double start = cross(b, a, from), end = cross(b, a, to);
            if (start <= 0 && end <= 0) { hi = 0; break; }
            if (start <= 0 && end > 0) {
                const double hit = start / (start-end);
                if (hit >= lo) { lo = hit; entering = int(j); }
            } else if (end <= 0) hi = std::min(hi, start / (start-end));
        }
        if (hi > lo && lo < nearest.entry) nearest = {int(i), entering, lo};
    }
    return nearest;
}

inline bool clearSegment(const Point &a, const Point &b, const std::vector<Rect> &rects, float pad) {
    return std::all_of(rects.begin(), rects.end(), [&](const Rect &r) {
        return localRectSegmentClear(a, b, r, pad);
    });
}
} // namespace swgb::local_exterior

namespace swgb {

// 4aaa20 searches obstacle boundaries from outside. Both endpoints must be
// outside the expanded polygons; blocked-goal and partial paths use other branches.
inline std::vector<LocalPathPoint> localExteriorPath(LocalPathPoint start, LocalPathPoint goal,
        float moverRadius, const std::vector<LocalPathRect> &bounds) {
    using namespace local_exterior;
    if (start == goal || moverRadius <= 0) return {};
    const auto polygons = buildHulls(bounds, moverRadius);
    if (firstContact(start, start, polygons).polygon >= 0 || firstContact(goal, goal, polygons).polygon >= 0) return {};
    struct Node { Point pos; int polygon, vertex, parent; float walked; };
    struct Candidate {
        float estimate;
        int node;
        bool operator<(const Candidate &b) const {
            return estimate != b.estimate ? estimate > b.estimate : node > b.node;
        }
    };
    const auto distance = [](Point a, Point b) { return std::hypot(a[0]-b[0], a[1]-b[1]); };
    std::vector<Node> nodes{{start,-1,-1,-1,0}};
    std::priority_queue<Candidate> queue;
    queue.push({distance(start,goal),0});
    std::vector<std::vector<float>> best;
    for (const auto &p : polygons) best.emplace_back(p.size(), std::numeric_limits<float>::infinity());
    const auto vertex = [&](int polygon, int index, int parent) {
        const Point &p = polygons[polygon][index];
        const float walked = nodes[parent].walked + distance(nodes[parent].pos, p);
        if (walked >= best[polygon][index]) return;
        best[polygon][index] = walked;
        nodes.push_back({p,polygon,index,parent,walked});
        queue.push({walked + distance(p,goal), int(nodes.size()-1)});
    };
    while (!queue.empty()) {
        const int index = queue.top().node;
        queue.pop();
        const Node current = nodes[index];
        if (current.vertex >= 0) {
            float &cost = best[current.polygon][current.vertex];
            if (current.walked > cost) continue;
            // A* has finalized this vertex. Subsequent contacts cannot improve its cost.
            cost = -1;
        }
        const Contact hit = firstContact(current.pos, goal, polygons);
        if (hit.polygon < 0) {
            std::vector<Point> reverse{goal};
            for (int i = index; i >= 0; i = nodes[i].parent) reverse.push_back(nodes[i].pos);
            // 4ac650 edits the parent chain in place, beginning at the goal.
            for (size_t i = 0; i+2 < reverse.size();) {
                if (clearSegment(reverse[i], reverse[i+2], bounds, moverRadius*.5f))
                    reverse.erase(reverse.begin()+i+1);
                else ++i;
            }
            return {reverse.rbegin()+1, reverse.rend()};
        }
        if (current.vertex >= 0) {
            const int count = int(polygons[current.polygon].size());
            vertex(current.polygon,(current.vertex+count-1)%count,index);
            vertex(current.polygon,(current.vertex+1)%count,index);
        }
        if (hit.edge >= 0 && hit.polygon != current.polygon) {
            const Point impact{
                float(current.pos[0] + hit.entry*(double(goal[0])-current.pos[0])),
                float(current.pos[1] + hit.entry*(double(goal[1])-current.pos[1]))};
            const int contact = int(nodes.size());
            nodes.push_back({impact,hit.polygon,-1,index,current.walked+distance(current.pos,impact)});
            vertex(hit.polygon,hit.edge,contact);
            vertex(hit.polygon,(hit.edge+1)%int(polygons[hit.polygon].size()),contact);
        }
    }
    return {};
}
} // namespace swgb
