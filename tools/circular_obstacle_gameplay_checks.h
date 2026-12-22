// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "../src/engine/local_obstacle_path.h"
// Native continuous-collision and original local-waypoint checks.
// Real siege-duel positions plus a mirrored copy. The orthogonal local-grid
// samples are blocked, but a diagonal between circular footprints is clear.
[[gnu::noinline]] static void circularObstacleDetourChecks(swgb::Assets &assets) {
    {
        using Point = std::array<float, 2>;
        const Point peer{20.5f,19.5f}, depart{21.5f,19.5f};
        const auto below = swgb::localClearMobileBypass(depart, {18.5f,17.5f}, peer, .5f, .5f);
        const auto above = swgb::localClearMobileBypass(depart, {18.5f,21.5f}, peer, .5f, .5f);
        check(below && *below == Point{21.284463882f,18.323303223f} &&
              above && *above == Point{21.284463882f,20.676696777f},
              "Mirrored wildlife contact selects the two original fast-path waypoints");
        check(!swgb::localClearMobileBypass(depart, {24,19}, peer, .5f, .5f) &&
              !swgb::localClearMobileBypass(depart, peer, peer, .5f, .5f),
              "An unobstructed route or a goal inside the blocker cannot use a certified bypass");
        const auto passing=swgb::localClearMobileBypass({22.846363f,2.873315f},{25,3},
                                                       {23.5f,2.4456997f},.35f,.25f);
        check(passing && std::abs((*passing)[0]-23.450172f)<.00001f &&
              std::abs((*passing)[1]-3.292762f)<.00001f,
              "A scout crosses the yielding herd's bounding box on a leg that clears its rectangle");
        const auto herdSide=swgb::localSingleObstacleBypass({55.5f,.5f},{50.5f,8.5f},.35f,
            {{55.15f,1.15f,55.85f,1.85f}});
        check(herdSide && std::abs((*herdSide)[0]-54.66053f)<.00001f &&
              std::abs((*herdSide)[1]-.975329f)<.00001f,
              "A herd's retained coarse waypoint takes the clear side of its neighbor");
        check(!swgb::localSingleObstacleBypass({52.5f,.5f},{48.5f,8.5f},.35f,
            {{52.15f,1.15f,52.85f,1.85f},{49.f,6.f,50.f,7.f}}),
            "An animal and tree together require the exterior obstacle search");
        const auto mineral = swgb::localBlockedGoalCorner({13.5f,67.5f}, {14,67}, {14,66,15,67}, .25f);
        check(mineral && (*mineral)[0] == Point{13.75f,67.25f} &&
              (*mineral)[1] == Point{13.808658600f,67.461936951f},
              "A blocked scout goal finishes at the original corner and ring point");
        const std::array<float, 4> building{12,8,16,12};
        const auto compare = [&](Point from, Point goal, float radius, Point corner, Point terminal) {
            const auto route = swgb::localBlockedGoalCorner(from, goal, building, radius);
            return route && (*route)[0] == corner && (*route)[1] == terminal;
        };
        check(compare({11.5f,12.5f}, {12,12}, .25f, {11.75f,12.25f}, {11.538060188f,12.191341400f}) &&
              compare({16.5f,12.5f}, {16,12}, .25f, {16.25f,12.25f}, {16.461938858f,12.191341400f}) &&
              compare({16.5f,7.5f}, {16,8}, .25f, {16.25f,7.75f}, {16.461938858f,7.808658123f}) &&
              compare({11.5f,7.5f}, {12,8}, .25f, {11.75f,7.75f}, {11.538060188f,7.808658123f}) &&
              compare({11.5f,7.5f}, {12,8}, .35f, {11.649999619f,7.650000095f}, {11.732121468f,7.353284359f}),
              "Reverse rectangle search matches original routes on all four corners and two mover sizes");
        const auto translated = swgb::localBlockedGoalCorner({16.5f,18.5f}, {17,18}, {17,14,21,18}, .25f);
        check(translated && (*translated)[1] == Point{16.538061142f,18.191341400f},
              "Equal-cost edge projections retain the original isolated-rectangle queue order");
        check(!swgb::localBlockedGoalCorner({11.25f,12.25f},{12,12},building,.25f) &&
              !swgb::localBlockedGoalCorner({14,13},{14,12},building,.25f),
              "Approaches along a face and destinations along an edge keep their existing route");
    }
    {
        // The same original 2085/2084 approach returned no local path to the
        // coarse tile, then a corner when the child requested the Command Center.
        const std::array<float, 2> blocker{16.3970394f, 82.4794083f};
        const std::array<float, 2> start{17.1467152f, 82.7678757f};
        const std::array<float, 2> commandCenter{14, 82};
        const auto corner = swgb::localObstacleCorner(start, commandCenter, blocker, 0.7f);
        check(corner && std::abs((*corner)[0]-17.09704f) < 1e-5f &&
              std::abs((*corner)[1]-81.77941f) < 1e-5f,
              "Bantha follows the near face to the original local waypoint");
        check(!swgb::localObstacleCorner(start, {16.5f, 82.5f}, blocker, 0.7f),
              "Bantha gets no corner route to an enclosed coarse endpoint");
        // This separate Windows contact supplies the observed start and upper
        // corner. The requested center is the route goal in this regression.
        const auto upper = swgb::localObstacleCorner({16.9610043f, 83.2683563f},
                                                     commandCenter, blocker, 0.7f);
        check(upper && std::abs((*upper)[0]-15.69704f) < 1e-5f &&
              std::abs((*upper)[1]-83.17941f) < 1e-5f,
              "Bantha skips the projected midpoint and takes the upper corner");
    }
    {
        swgb::Scenario scene;
        scene.map.width=scene.map.height=120;
        scene.map.tiles.resize(120*120);
        scene.nextUnitId=1;
        scene.playerSlotCount=2;
        scene.civilizations.fill(1);
        swgb::Game field(assets);
        std::string error;
        check(field.initScenario(scene,&error),error.c_str());
        const auto worker=field.spawnObjectForTesting(1,293,2,76.5f,15.5f);
        const auto prefab=field.spawnObjectForTesting(1,70,2,71.f,13.f);
        check(worker && prefab && field.segmentClearForTesting(worker,76.5f,15.5f,71.f,11.f,true) &&
              !field.segmentClearForTesting(worker,76.5f,15.5f,71.f,11.02f,true),
              "A builder may graze the prefab corner but cannot cut across its footprint");
    }
    // The usual 80% firing slot is across a channel. A short approach on
    // this bank brings both footprints into range without taking the bridge.
    for (bool mirror : {false,true}) {
        swgb::Scenario scene;
        scene.map.width=scene.map.height=72;
        scene.map.tiles.resize(72*72);
        scene.playerSlotCount=2;
        scene.nextUnitId=1;
        scene.civilizations.fill(1);
        for (int i=0;i<2;++i) {
            auto &p=scene.players[i];
            p.active=p.human=true;
            p.civilization=1;
            p.diplomacy.fill(3);
            p.diplomacy[i+1]=0;
        }
        for (int x=8;x<64;++x) for (int y=34;y<36;++y)
            scene.map.tiles[(mirror ? 71-y : y)*72+x].terrain=1;
        auto field=std::make_unique<swgb::Game>(assets);
        std::string err;
        check(field->initScenario(scene,&err),err.c_str());
        const auto axis=[&](float x){return mirror ? 72.f-x : x;};
        const auto gun=field->spawnObjectForTesting(1,693,1,axis(36.85f),35.5f);
        const auto tower=field->spawnObjectForTesting(1,234,2,axis(26.5f),35.5f);
        const auto observer=field->spawnObjectForTesting(1,83,1,axis(22.5f),35.5f);
        check(gun && tower && observer,"Place artillery and a visible tower across the channel");
        field->update(0,{});
        const float hp=field->objectHitPoints(tower);
        check(field->issueGroupAttackForTesting({gun},tower),"Order artillery to attack across the channel");
        for (int i=0;i<120;++i) field->update(.075f,{});
        const auto end=field->objectPosition(gun);
        check(axis(end[0])>=36.f && std::abs(end[1]-35.5f)<1.f && field->objectHitPoints(tower)<hp,
              "Ranged attackers fire from the near bank instead of detouring to a distant slot");

        // Four guns approach a tower across water. The leader is already
        // firing and occupies the direct range endpoint for both neighbors.
        for (auto &tile:scene.map.tiles) tile.terrain=0;
        for (int x=8;x<64;++x) for (int y=32;y<34;++y)
            scene.map.tiles[(mirror ? 71-y : y)*72+x].terrain=1;
        field=std::make_unique<swgb::Game>(assets);
        check(field->initScenario(scene,&err),err.c_str());
        std::vector<uint32_t> guns;
        for (const auto &point:std::array<std::array<float,2>,4>{{
                 {36.375f,33.9717f},{37.373f,34.4771f},{36.778f,33.0018f},{38.17f,35.0814f}}}) {
            const auto id=field->spawnObjectForTesting(1,693,1,axis(point[0]),point[1]);
            check(id!=0,"Place each gun on the crowded bank");
            guns.push_back(id);
            field->setAttackModeForTesting(id,2);
        }
        const auto goal=field->spawnObjectForTesting(1,234,2,axis(26.5f),35.5f);
        check(goal && field->spawnObjectForTesting(1,83,1,axis(22.5f),35.5f),"Spot the tower for the group");
        field->update(0,{});
        check(field->issueGroupAttackForTesting(guns,goal),"Order the battery across the channel");
        for (int i=0;i<200;++i) field->update(.075f,{});
        for (int i=0;i<3;++i) {
            const auto pos=field->objectPosition(guns[i]);
            check(field->attackTargetForTesting(guns[i])==goal && axis(pos[0])>=34.f &&
                  swgb::resourceEdgeDistance(pos[1]-35.5f,axis(pos[0])-26.5f,.5f,.5f,.5f,.5f)<=9.f,
                  "The front three guns keep their target and reach firing range on their own bank");
            for (int j=0;j<i;++j) {
                const auto peer=field->objectPosition(guns[j]);
                check(std::hypot(pos[0]-peer[0],pos[1]-peer[1])>=1.f,
                      "Adjacent firing positions leave room for both guns");
            }
        }
    }
    for (int direction : {1, -1}) for (int type : {307, 993, 713})
        for (bool convoy : {false, true}) {
        if (convoy && type != 713) continue;
        swgb::Scenario scenario;
        scenario.map.width = scenario.map.height = 96;
        scenario.map.tiles.resize(96 * 96);
        scenario.playerSlotCount = 2;
        scenario.nextUnitId = 1;
        scenario.civilizations.fill(1);
        for (int player = 0; player < 2; ++player) {
            auto &p = scenario.players[player];
            p.active = p.human = true;
            p.civilization = 1;
            p.diplomacy.fill(3);
            p.diplomacy[player + 1] = 0;
        }
        auto game = std::make_unique<swgb::Game>(assets);
        auto &g = *game;
        std::string error;
        check(g.initScenario(scenario, &error), error.c_str());
        const auto axis = [&](float value) { return direction > 0 ? value : 96 - value; };
        const auto a = g.spawnObjectForTesting(0, 1249, 0, axis(45.5f), axis(30.5f));
        const auto b = g.spawnObjectForTesting(0, 1249, 0, axis(46.5f), axis(29.5f));
        const auto c = g.spawnObjectForTesting(0, 1364, 0, axis(46.5f), axis(28.5f));
        check(a && b && c, "Restore actual Gaia animal blockers");
        const auto target = g.spawnObjectForTesting(1, 109, 2, axis(55), axis(60));
        const auto observer = g.spawnObjectForTesting(1, 83, 1, axis(55), axis(63));
        const auto front = convoy ? g.spawnObjectForTesting(1, 993, 1, axis(45.81f), axis(29.8f)) : 0;
        const auto source = g.spawnObjectForTesting(1, type, 1,
            axis(type == 713 ? 45.67f : 45.81f), axis(type == 713 ? 28.94f : 29.8f));
        check(target && observer && source && (!convoy || front), "Restore siege and its visible attack target");
        for (auto id : {a, b, c, target, observer, source, front})
            if (id) g.setAttackModeForTesting(id, 3);
        g.update(0, {});
        check(!g.segmentClearForTesting(source, axis(52), axis(57), axis(58), axis(63)),
              "A diagonal crossing a solid building remains forbidden");
        const std::vector<std::array<float, 2>> route = {
            {axis(45.5f), axis(44.5f)}, {axis(55), axis(57)}};
        if (front) {
            check(g.issueAttackForTesting(front, target) &&
                  g.restoreMovementRouteForTesting(front, axis(55), axis(60), route),
                  "Restore the front soldier's attack and retained route");
        }
        check(g.issueAttackForTesting(source, target) &&
              g.restoreMovementRouteForTesting(source, axis(55), axis(60), route),
              "Restore siege attack without changing ordinary pursuit retry timing");
        const auto initial = g.objectPosition(source);
        const auto &unit = assets.dat().civs[1].units[type];
        const float radius = std::max(.1f, std::max(unit.collisionSize[0], unit.collisionSize[1]));
        for (int frame = 0; frame < 2700; ++frame) {
            const auto before = g.objectPosition(source);
            g.update(1.f / 30, {});
            const auto after = g.objectPosition(source);
            check(g.segmentClearForTesting(source, before[0], before[1], after[0], after[1]),
                  "Every detour movement segment preserves static clearance");
            for (auto id : {a, b, c}) {
                const auto position = g.objectPosition(id);
                const auto &blocker = assets.dat().civs[0].units[g.objectUnitId(id)];
                const float separation = radius + .05f +
                    std::max(.1f, std::max(blocker.collisionSize[0], blocker.collisionSize[1]));
                const float vx = after[0] - before[0], vy = after[1] - before[1];
                const float ox = before[0] - position[0], oy = before[1] - position[1];
                const float dot = ox * vx + oy * vy, length = vx * vx + vy * vy;
                // Existing overlapping starts may separate monotonically, but
                // may not move deeper into the circular blocker.
                if (ox * ox + oy * oy < separation * separation && dot >= 0) continue;
                const float t = length > 0 ? std::max(0.f, std::min(1.f, -dot / length)) : 0;
                check(length < 1e-12f || (ox + t * vx) * (ox + t * vx) +
                      (oy + t * vy) * (oy + t * vy) >= separation * separation - 1e-5f,
                      "Every detour segment preserves continuous animal-footprint clearance");
            }
        }
        const auto position = g.objectPosition(source);
        check(std::hypot(position[0] - initial[0], position[1] - initial[1]) > 5,
              "Attack movement escapes the circular obstacle pinch within ninety seconds");
    }
}
