// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <algorithm>
#include <array>
#include <cmath>

namespace swgb {
// 55d8d0 compares the attack angle with one or two inclusive arcs for each
// cliff sprite face. The original table uses decimal radians.
inline bool facingDownCliff(int face,float angle) {
    constexpr std::array<int,25> profile{0,1,1,2,3,3,4,5,5,6,7,7,4,6,0,2,3,3,1,1,7,7,5,5,2};
    constexpr float arcs[][4]={{3.14f,4.71f,-1,-1},{1.58f,4.70f,-1,-1},{1.57f,3.14f,-1,-1},
        {.01f,3.13f,-1,-1},{0,1.57f,-1,-1},{4.72f,6.28f,0,1.56f},{4.71f,6.28f,-1,-1},
        {3.15f,6.27f,-1,-1}};
    if (face<0 || face>=int(profile.size())) return false;
    const auto &arc=arcs[profile[size_t(face)]];
    return (angle>=arc[0] && angle<=arc[1]) || (angle>=arc[2] && angle<=arc[3]);
}

// 55da10 / 55bbc0, original world axes. At each newly entered tile only the
// first cliff on the centerline or either perpendicular neighbor contributes.
template<typename CliffAt>
float combatHeightMultiplier(const std::array<float,2> &from,float sourceZ,
                            const std::array<float,2> &to,float targetZ,bool hasCliffs,CliffAt cliffAt) {
    if (sourceZ>targetZ) return 1.25f;
    const float grade=sourceZ<targetZ?.75f:1.f;
    if (!hasCliffs) return grade;
    const double dx=double(to[0])-from[0],dy=double(to[1])-from[1];
    const int steps=2*int(std::max(std::abs(dx),std::abs(dy)));
    if (!steps) return grade;
    const float stepX=float(dx/steps),stepY=float(dy/steps);
    const int sideX=std::abs(stepX)<=std::abs(stepY),sideY=1-sideX;
    float x=from[0],y=from[1],angle=-1;
    int previousX=-999,previousY=-999,score=0;
    for (int step=0;step<steps;++step) {
        x+=stepX;y+=stepY;
        const int col=int(x),row=int(y);
        if (col==previousX && row==previousY) continue;
        previousX=col;previousY=row;
        int face=cliffAt(col,row);
        if (face<0) face=cliffAt(col-sideX,row-sideY);
        if (face<0) face=cliffAt(col+sideX,row+sideY);
        if (face<0) continue;
        if (angle<0) {
            double radians=std::atan2(dy,dx);
            if (radians<0) radians+=6.283185307179586;
            angle=float(radians);
        }
        score+=facingDownCliff(face,angle)?1:-1;
    }
    return score>0?1.25f:grade;
}
}
