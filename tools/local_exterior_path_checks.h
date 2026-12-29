// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "../src/engine/local_exterior_path.h"
#include "../src/core/genie_ground_motion.h"

static void localExteriorPathChecks() {
    {
        const std::vector<swgb::LocalPathRect> trees{{11,11,12,12},{12,12,13,13},{12,11,13,12}};
        for (const float y:{10.999f,11.f,11.001f}) {
            const auto path=swgb::localExteriorPath({13.5f,14.5f},{10.f,y},.25f,trees);
            std::vector<swgb::LocalPathPoint> expected{{11.75f,13.25f}};
            if (y<=11.f) expected.push_back({10.75f,12.25f});
            expected.push_back({10.f,y});
            check(path==expected,"Smoothing retains the corner when a shortcut just touches a tree");
        }
    }
    {
        const swgb::GenieGroundMotion::Point entry{12.3350544f,120.f-66.6500015f};
        const swgb::GenieSteeringWaypoint localEnd{entry,{66.6500015f,12.3350544f},true};
        const swgb::GenieSteeringWaypoint longerLeg{entry,{67.5f,11.5f},true};
        const swgb::GenieSteeringWaypoint projectedTurn{entry,{66.6500015f,12.3350544f},false};
        check(localEnd.endsOnFootprint(entry,120.f) && !longerLeg.endsOnFootprint(entry,120.f) &&
              !projectedTurn.endsOnFootprint(entry,120.f) && !localEnd.endsOnFootprint({11.5f,52.5f},120.f),
              "A clipped herd route recognizes its own final local destination at the depot face");
        const swgb::GenieGroundMotion::Point corner{15.610119820f,81.1354599f};
        const swgb::GenieGroundMotion::Point projected{corner[1],120.f-corner[0]};
        const auto clipped=swgb::GenieSteeringWaypoint::clip({{projected,corner}},entry,projected,120.f);
        check(120.f-projected[1]!=corner[0] && clipped.originalDestination==corner && clipped.waypoint==entry,
              "Clipping a local corner keeps its original steering coordinates");
    }
    {
        // The next predicted step decides whether a yielding worker has already reached its turn.
        check(swgb::GenieGroundMotion::passesWaypoint({45.8205948f,16.1360817f},
                  {45.8310585f,16.1358852f},{45.7710686f,16.1370125f}),
              "A cutter just short of its corner corrects to the waypoint when its wait expires");
        check(!swgb::GenieGroundMotion::passesWaypoint({10.932999f,79.896118f},
                  {10.969948f,79.911415f},{10.914515f,79.888451f}),
              "The carrier retains the incoming leg when its following prediction is still nearer");
        swgb::GenieGroundMotion worker;
        worker.destination={-1.f,0.f};
        worker.turnTowardDestination(6.29f);
        check(worker.heading==swgb::GenieGroundMotion::Point{-1.f,8.742277657347586e-8f},
              "An exact half-turn uses the original clockwise rotation");
        worker.position={9.23839282989502f,76.5f};
        worker.destination={14.f,82.f};
        worker.advance(.8f*.075f,6.29f);
        check(worker.position==swgb::GenieGroundMotion::Point{9.277665138244629f,76.54536437988281f},
              "The return to the depot turns from the cutter's tree-facing heading");
    }
    {
        swgb::GenieGroundMotion animal;
        animal.position={11.627432823181152f,81.9487533569336f};
        animal.heading=swgb::GenieGroundMotion::normalized(14.f-animal.position[0],82.f-animal.position[1]);
        animal.moveForward(.7f*.075f);
        check(animal.position==swgb::GenieGroundMotion::Point{11.679920196533203f,81.94989013671875f},
              "An admitted depot step preserves the original livestock position through the strike");
        swgb::GenieGroundMotion worker;
        worker.position={11.5f,84.5f};
        worker.destination=animal.position;
        for (int tick=0;tick<19;++tick) worker.advance(.8f*(tick==18?.076f:.075f),6.29f);
        check(worker.position==swgb::GenieGroundMotion::Point{11.580290794372559f,83.36200714111328f},
              "The gatherer approaches the precise carcass with the retained heading on a 76 ms step");
    }
    {
        const auto point=[](float x,float y){return std::array<float,2>{y,120.f-x};};
        const auto nearWorker=point(11.758646f,80.39189f),nearHerd=point(13.510732f,79.65708f);
        check(swgb::registeredMobileSweepClear(point(11.720247f,79.99189f),point(11.840247f,79.99189f),
                  nearWorker,{.2f,.2f},{.2f,.2f},120.f),
              "The return step stays outside the worker's registered north face");
        check(!swgb::registeredMobileSweepClear(point(12.9607315f,79.76706f),point(12.9607315f,79.82706f),
                  nearHerd,{.35f,.35f},{.2f,.2f},120.f),
              "The return step along a herd member's registered west face remains a contact");
    }
    {
        const auto face=swgb::originalSweepBounds(17.2588825f,81.2784882f,{.2f,.2f},{.2f,.2f});
        check(face[2]==17.6588840f && face[3]==81.6784821f,
              "The gatherer's sweep expands the registered worker bounds before projecting them onto the map");
        check(!swgb::localRectSegmentClear({face[2],81.70f},{face[2],81.66f},face,0.f,false) &&
              swgb::localRectSegmentClear({std::nextafter(face[2],18.f),81.70f},
                                          {std::nextafter(face[2],18.f),81.66f},face,0.f,false),
              "A movement prediction touches the stored face while the next representable lane stays clear");
    }
    {
        const auto bounds=swgb::originalSweepBounds({78.5f,105.5f},{.5f,.5f},{.2f,.2f},120.f);
        const auto corner=swgb::originalSweepCorner({77.8f,120.f-13.8f},bounds,120.f);
        check(corner && *corner==swgb::GenieGroundMotion::Point{13.8f,77.8f},
              "Corner steering recovers the original coordinate from the projected waypoint");
        // Two stock workers traverse the same leg with different simulation intervals.
        for (bool grazing : {false,true}) {
            swgb::GenieGroundMotion motion;
            motion.position={11.5f,79.5f};
            motion.destination=*corner;
            motion.heading=swgb::GenieGroundMotion::normalized(13.8f-11.5f,77.8f-79.5f);
            for (int tick=1;tick<=47;++tick) {
                int ms=75;
                if (grazing && (tick==26 || tick==27 || tick==34 || tick==36 || tick==43 || tick==45)) ms=76;
                if (!grazing && tick==3) ms=76;
                if (!grazing && tick==28) ms=78;
                motion.advance(.8f*(ms*.001f),6.29f);
            }
            const auto end=motion.predictTowardDestination(.8f*(75*.001f));
            const bool clear=swgb::localRectSegmentClear(motion.position,end,bounds,0.f,false);
            check(clear!=grazing,"Sub-tile rounding preserves the two distinct original corner contacts");
        }
    }
    using swgb::LocalPathPoint;
    using swgb::LocalPathRect;
    // The original x86 solver was run on each layout in all three orientations.
    const std::array<std::vector<LocalPathPoint>, 4> expected{{
        {{13.8f,8.8f}, {10.65f,13.65f}, {10.5f,16.5f}},
        {{13.8f,8.8f}, {12.35f,13.65f}, {12.35f,15.35f}, {10.5f,16.5f}},
        {{13.8f,8.8f}, {11.7214289f,13.65f}, {10.65f,13.65f}, {10.5f,16.5f}},
        {{13.8f,8.8f}, {12.35f,15.35f}, {10.5f,16.5f}}
    }};
    for (int mirror : {-1, 0, 1}) {
        const auto orient = [mirror](LocalPathPoint p) {
            if (mirror >= 0) p[mirror] = 32.f-p[mirror];
            return p;
        };
        for (int layout = 0; layout < 4; ++layout) {
            std::vector<LocalPathRect> bounds;
            const auto add = [&](LocalPathPoint p, float radius) {
                p = orient(p);
                bounds.push_back({p[0]-radius,p[1]-radius,p[0]+radius,p[1]+radius});
            };
            add({14.5f,9.5f},.35f);
            add({11.5f,14.5f},.5f);
            if (layout == 1 || layout == 3) add({10.31937f,13.27757f},.2f);
            if (layout >= 2) add({10.f,12.f},1.f);
            if (layout == 3) {
                add({9.5f,17.5f},.5f);
                add({17.5f,9.5f},.35f);
                add({17.5f,8.5f},.35f);
            }
            const auto path = swgb::localExteriorPath(orient({14.5f,8.5f}),orient({10.5f,16.5f}),.35f,bounds);
            const auto &wanted = expected[layout];
            const bool matches = path.size() == wanted.size() &&
                std::equal(path.begin(), path.end(), wanted.begin(), [&](const auto &actual, const auto &raw) {
                    const auto point = orient(raw);
                    return std::abs(actual[0]-point[0]) < .000003f && std::abs(actual[1]-point[1]) < .000003f;
                });
            check(matches, "Exterior local path matches the original ordered waypoints after smoothing");
        }
    }
    const std::vector<LocalPathRect> box{{4,4,6,6}};
    check(swgb::localExteriorPath({2,2},{5,5},.35f,box).empty() &&
          swgb::localExteriorPath({5,5},{8,8},.35f,box).empty(),
          "Endpoints inside an expanded hull require a different local search");
}
