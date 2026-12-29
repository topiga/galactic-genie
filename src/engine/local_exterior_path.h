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

inline std::vector<Polygon> buildHulls(const std::vector<Rect> &raw, float radius) {
    std::vector<Rect> boxes;
    for (const auto &box : raw)
        if (box[0] < box[2] && box[1] < box[3])
            boxes.push_back({box[0]-radius, box[1]-radius, box[2]+radius, box[3]+radius});
    std::vector<Polygon> result;
    for (const auto &group:localObstacleComponents(boxes)) {
        std::vector<Rect> component;
        for (size_t j:group) component.push_back(boxes[j]);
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
                lo=std::max(lo,hit);
                // Interior exits split collinear hull edges. Walk the edge containing the crossing.
                const double x=from[0]+hit*(double(to[0])-from[0]);
                const double y=from[1]+hit*(double(to[1])-from[1]);
                if ((x-a[0])*(x-b[0])+(y-a[1])*(y-b[1])<=1.e-7) entering=int(j);
            } else if (end <= 0) hi = std::min(hi, start / (start-end));
        }
        if (hi > lo && lo < nearest.entry) nearest = {int(i), entering, lo};
    }
    return nearest;
}

inline bool clearSegment(const Point &a, const Point &b, const std::vector<Rect> &rects, float pad,
                         bool tangencyClear=true) {
    return std::all_of(rects.begin(), rects.end(), [&](const Rect &r) {
        return localRectSegmentClear(a, b, r, pad, tangencyClear);
    });
}
} // namespace swgb::local_exterior

namespace swgb {

struct LocalSearchWindow {
    LocalPathRect bounds;
    int mapSize;
    bool clipped=false;
    bool finalPass=false;
};

enum class LocalGoalExit { Complete, ReachedRange, Trimmed, ReturnedToStart };

inline std::vector<LocalPathPoint> localExteriorSearch(LocalPathPoint start, LocalPathPoint goal,
        float moverRadius, const std::vector<LocalPathRect> &bounds,
        const std::vector<local_exterior::Polygon> &polygons,
        const std::vector<std::vector<LocalPathPoint>> &exits={}, const LocalRangeTarget *target=nullptr,
        const LocalPathPoint *bestPartial=nullptr, const std::vector<std::vector<LocalPathPoint>> &goalExits={},
        LocalSearchWindow *window=nullptr, bool validateGoalExit=false, LocalGoalExit *goalExit=nullptr,
        bool originalQueueRounding=false) {
    using namespace local_exterior;
    struct Node { Point pos; int polygon, vertex, parent; float walked; };
    struct Candidate {
        float estimate;
        int node;
        bool roundedDown;
        Candidate(float walked,float remaining,int index,bool originalRounding)
            : estimate(walked+remaining),node(index),roundedDown(originalRounding && double(walked)+remaining>estimate) {}
        bool operator<(const Candidate &b) const {
            if (estimate!=b.estimate) return estimate>b.estimate;
            // 4aa575 compares the queued node's extended sum against the new
            // node's float key. A later tie passes a key that rounded down.
            if (roundedDown!=b.roundedDown) return roundedDown;
            return roundedDown ? node<b.node : node>b.node;
        }
    };
    const auto distance = [](Point a, Point b) { return std::hypot(a[0]-b[0], a[1]-b[1]); };
    std::vector<Node> nodes{{start,-1,-1,-1,0}};
    std::priority_queue<Candidate> queue;
    if (exits.empty()) queue.emplace(0.f,distance(start,goal),0,originalQueueRounding);
    for (const auto &route:exits) {
        int parent=0;
        for (size_t i=1;i<route.size();++i) {
            const float cost=nodes[parent].walked+distance(nodes[parent].pos,route[i]);
            nodes.push_back({route[i],-1,-1,parent,cost});
            parent=int(nodes.size()-1);
        }
        queue.emplace(nodes[parent].walked,distance(nodes[parent].pos,goal),parent,originalQueueRounding);
    }
    std::vector<std::vector<float>> best;
    for (const auto &p : polygons) best.emplace_back(p.size(), std::numeric_limits<float>::infinity());
    const auto vertex = [&](int polygon, int index, int parent) {
        const Point &p = polygons[polygon][index];
        const float walked = nodes[parent].walked + distance(nodes[parent].pos, p);
        if (walked >= best[polygon][index]) return -1;
        best[polygon][index] = walked;
        nodes.push_back({p,polygon,index,parent,walked});
        queue.emplace(walked,distance(p,goal),int(nodes.size()-1),originalQueueRounding);
        return int(nodes.size()-1);
    };
    const auto makePath = [&](int index,bool appendGoal) {
        std::vector<Point> reverse;
        if (appendGoal) reverse.push_back(goal);
        for (int i = index; i >= 0; i = nodes[i].parent) reverse.push_back(nodes[i].pos);
        // 4ac650 edits the parent chain in place, beginning at the goal.
        for (size_t i = 0; i+2 < reverse.size();) {
            // A shortcut touching an inflated corner must keep the intermediate node.
            if (clearSegment(reverse[i], reverse[i+2], bounds, moverRadius*.5f, false))
                reverse.erase(reverse.begin()+i+1);
            else ++i;
        }
        return std::vector<Point>(reverse.rbegin()+1,reverse.rend());
    };
    float closestDistance=bestPartial ? distance(*bestPartial,goal) : 0.f;
    int closest=0;
    const auto considerPartial=[&](int index) {
        if (!bestPartial) return;
        const float remaining=distance(nodes[index].pos,goal);
        if (remaining<closestDistance) {
            closestDistance=remaining;
            closest=index;
        }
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
        if (window) {
            const auto [x,y]=current.pos;
            if (x<moverRadius || y<moverRadius || x>window->mapSize-moverRadius || y>window->mapSize-moverRadius) continue;
            const auto &b=window->bounds;
            if (x<b[0] || y<b[1] || x>b[2] || y>b[3]) {
                window->clipped=true;
                return closest ? makePath(closest,false) : std::vector<Point>{};
            }
        }
        considerPartial(index);
        const Contact hit = firstContact(current.pos, goal, polygons);
        const bool reached=target && target->reached(current.pos,moverRadius);
        // A vertex on the destination hull can connect directly to an object
        // inside it when the registered objects leave that final segment clear (4ab7f3).
        const bool canEnterGoal = target && current.vertex >= 0 && current.polygon == hit.polygon &&
            localHullContains(polygons[current.polygon],goal) &&
            clearSegment(current.pos,goal,bounds,moverRadius*.5f);
        if (reached || hit.polygon < 0 || canEnterGoal) {
            if (reached && goalExit) *goalExit=LocalGoalExit::ReachedRange;
            return makePath(index,!reached);
        }
        // 4abc84 appends the stored interior route after smoothing the exterior route.
        if (current.vertex>=0) {
            for (const auto &exit:goalExits) {
                if (exit.back()!=current.pos) continue;
                auto path=makePath(index,false);
                path.insert(path.end(),exit.rbegin()+1,exit.rend());
                // 4abd88 checks the appended leg when the exit search started inside an object.
                if (validateGoalExit && path.size()>1 && path.back()==goal &&
                    !clearSegment(path[path.size()-2],goal,bounds,moverRadius*.5f)) {
                    path.pop_back();
                    if (goalExit) *goalExit=LocalGoalExit::Trimmed;
                    // 4abd4a rejects a clipped exit whose endpoint is the mover's original position.
                    const auto end=path.back();
                    if (std::abs(end[0]-start[0])<1e-7f && std::abs(end[1]-start[1])<1e-7f) {
                        if (goalExit) *goalExit=LocalGoalExit::ReturnedToStart;
                        return {};
                    }
                }
                return path;
            }
        }
        if (hit.edge >= 0 && hit.polygon != current.polygon) {
            const Point impact{
                float(current.pos[0] + hit.entry*(double(goal[0])-current.pos[0])),
                float(current.pos[1] + hit.entry*(double(goal[1])-current.pos[1]))};
            const int contact = int(nodes.size());
            nodes.push_back({impact,hit.polygon,-1,index,current.walked+distance(current.pos,impact)});
            considerPartial(contact);
            // On the first contact with a polygon, 4ab938/4ab96c enqueue
            // half its perimeter in each direction. A vertex cannot extend
            // its own walk past the opposite side on a later update.
            const int count=int(polygons[hit.polygon].size());
            int left=contact,right=contact,lv=hit.edge,rv=(hit.edge+1)%count;
            for(int step=0;step<count/2;++step) {
                if(left>=0) left=vertex(hit.polygon,lv,left);
                if(right>=0) right=vertex(hit.polygon,rv,right);
                lv=(lv+count-1)%count;
                rv=(rv+1)%count;
            }
            if(count%2 && (left>=0 || right>=0)) {
                const int parent=left<0 || (right>=0 && nodes[right].walked<=nodes[left].walked) ? right : left;
                vertex(hit.polygon,lv,parent);
            }
        }
    }
    return closest ? makePath(closest,false) : std::vector<Point>{};
}
// 4aaa20 searches obstacle boundaries from outside. Both endpoints must be
// outside the expanded polygons; blocked-goal and partial paths use other branches.
inline std::vector<LocalPathPoint> localExteriorPath(LocalPathPoint start, LocalPathPoint goal,
        float moverRadius, const std::vector<LocalPathRect> &bounds) {
    using namespace local_exterior;
    if (start==goal || moverRadius<=0) return {};
    const auto polygons=buildHulls(bounds,moverRadius);
    if (firstContact(start,start,polygons).polygon>=0 || firstContact(goal,goal,polygons).polygon>=0) return {};
    return localExteriorSearch(start,goal,moverRadius,bounds,polygons);
}
} // namespace swgb
