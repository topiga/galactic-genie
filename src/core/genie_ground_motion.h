// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <vector>

namespace swgb {

struct GenieSteeringWaypoint {
    std::array<float,2> waypoint;
    std::array<float,2> originalDestination;
    bool clipped = false;

    static GenieSteeringWaypoint clip(const std::vector<GenieSteeringWaypoint> &route,
                                      std::array<float,2> end,std::array<float,2> requested,float mapSize) {
        const auto previous=std::find_if(route.rbegin(),route.rend(),[&](const auto &point){
            return point.waypoint==requested;
        });
        const auto destination=previous==route.rend() ? std::array<float,2>{mapSize-requested[1],requested[0]} :
                                                        previous->originalDestination;
        return {end,destination,true};
    }

    bool endsOnFootprint(const std::array<float,2> &lastWaypoint, float mapSize) const {
        return clipped && waypoint==lastWaypoint &&
            waypoint==std::array<float,2>{originalDestination[1],mapSize-originalDestination[0]};
    }
};

// Physical heading and position in the original map axes. A rotated float
// position loses precision if it is projected into native space and back.
struct GenieGroundMotion {
    using Point = std::array<float,2>;
    Point position{}, heading{1.f,0.f}, destination{};

    static Point normalized(float x, float y) {
        const double length=std::hypot(double(x),double(y));
        return length ? Point{float(x/length),float(y/length)} : Point{};
    }

    // 4a63f0 compares the integrated point and the subsequent prediction with the same waypoint.
    static bool passesWaypoint(const Point &waypoint,const Point &integrated,const Point &prediction) {
        return std::hypot(waypoint[0]-prediction[0],waypoint[1]-prediction[1]) >
               std::hypot(waypoint[0]-integrated[0],waypoint[1]-integrated[1]);
    }

    Point predictTowardDestination(float step) const {
        const auto direction=normalized(destination[0]-position[0],destination[1]-position[1]);
        return {position[0]+direction[0]*step,position[1]+direction[1]*step};
    }

    // 4a6350 turns the previous heading by acos of a rounded dot product;
    // 4a3c40 rounds the rotation matrix and normalizes the rotated heading.
    bool turnTowardDestination(float maxTurn) {
        const auto wanted=normalized(destination[0]-position[0],destination[1]-position[1]);
        if (wanted==Point{}) return false;
        const float dot=float(double(heading[0])*wanted[0]+double(heading[1])*wanted[1]);
        const float required=float(std::acos(std::clamp(double(dot),-1.,1.)));
        float angle=std::min(maxTurn,required);
        // The original positive rotation around the up axis is clockwise in map coordinates.
        if (double(heading[0])*wanted[1] <= double(heading[1])*wanted[0]) angle=-angle;
        const float c=float(std::cos(double(angle))), s=float(std::sin(double(angle)));
        heading=normalized(float(double(heading[0])*c-double(heading[1])*s),
                           float(double(heading[0])*s+double(heading[1])*c));
        return required>maxTurn;
    }

    // 552c60 measures from the diagonal; 4a3d4f maps the wrapped facet back to zero.
    float spriteAngle(int graphicAngles) const {
        constexpr float diagonal=.70710677f, tau=6.283185482f;
        const int facets=std::max(8,graphicAngles);
        const auto h=normalized(heading[0],heading[1]);
        const float cosine=float(double(h[0])*diagonal+double(h[1])*diagonal);
        const float width=tau/facets;
        const float angle=float(std::acos(std::clamp(double(cosine),-1.,1.)));
        int facet=int(std::floor(angle/width+.5f));
        if (h[1]<h[0]) facet=facets-facet;
        return facet<facets ? (facet+1)*width : 0.f;
    }

    void moveForward(float step) {
        for (size_t i=0;i<2;++i)
            position[i]=float(double(position[i])+float(double(heading[i])*step));
    }

    void integrate(float step) {
        const double distance=std::hypot(double(destination[0]-position[0]),double(destination[1]-position[1]));
        if (distance==0 || step<=0) return;
        if (step>=distance) {
            position=destination;
        } else {
            moveForward(step);
        }
    }

    void advance(float step,float maxTurn) {
        if (step<=0.f) return;
        turnTowardDestination(maxTurn);
        integrate(step);
    }
};

} // namespace swgb
