// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

static void siegeProjectileChecks(swgb::Assets &assets) {
    using namespace swgb;
    for (const int mech : {249,277}) {
        for (const float centerDistance : {3.45f,3.8f,8.4f}) {
            Scenario scene;
            scene.map.width=scene.map.height=40;
            scene.map.tiles.resize(1600);
            scene.nextUnitId=1;
            scene.playerSlotCount=2;
            for (int i=0;i<2;++i) {
                auto &player=scene.players[i];
                player.active=true;
                player.human=i==1 || mech==249;
                scene.civilizations[i]=player.civilization=3;
                player.diplomacy.fill(3);
                player.diplomacy[i+1]=0;
            }
            Game game(assets);
            std::string err;
            check(game.initScenario(scene,&err),err.c_str());
            game.seedLegacyRandomForTesting(1);
            constexpr float x=14.f,y=18.f;
            const auto shooter=game.spawnObjectForTesting(3,mech,1,x,y);
            const auto target=game.spawnObjectForTesting(3,460,2,x+centerDistance,y);
            const auto neighbour=game.spawnObjectForTesting(3,460,2,x+centerDistance,y+.5f);
            for (const auto actor : {shooter,target,neighbour}) game.setAttackModeForTesting(actor,3);
            if (centerDistance<3.7f) {
                // The original inside-minimum branch cancels in Stand Ground and Passive.
                for (int stance : {2,3}) {
                    game.setAttackModeForTesting(shooter,stance);
                    check(game.issueAttackForTesting(shooter,target),"Order a stationary-stance Assault Mech to attack");
                    for (int tick=0;tick<3;++tick) game.update(.025f,{});
                    check(!game.attackTargetForTesting(shooter) && !game.projectilesLaunchedForTesting() &&
                          game.objectPosition(shooter)[0]==x,
                          "The stationary-stance Assault Mech cancels when its target is below minimum range");
                }
                game.setAttackModeForTesting(shooter,mech==249 ? 3 : 1);
            }
            const bool ordered = centerDistance<3.7f && mech==249
                ? game.issueGroupAttackForTesting({shooter},target)
                : game.issueAttackForTesting(shooter,target);
            check(ordered,"Order the Assault Mech to attack");
            if (centerDistance<3.7f) {
                for (int tick=0;tick<40;++tick) game.update(.025f,{});
                check(game.attackTargetForTesting(shooter)==target && !game.projectilesLaunchedForTesting() &&
                      game.objectPosition(shooter)[0]==x && game.objectPosition(shooter)[1]==y,
                      "The Assault Mech holds its order and position below minimum range");
                check(game.issuePointMoveForTesting(target,x+4.1f,y) &&
                      game.moveObjectForTesting(neighbour,x+4.1f,y+.5f),
                      "Move the live target out of minimum range");
            }
            for (int tick=0;tick<250 && !game.projectilesLaunchedForTesting();++tick) game.update(.025f,{});
            check(game.projectilesLaunchedForTesting()==1 && game.projectileCountForTesting()==1,
                  "The Assault Mech's low muzzle launches a live bolt");
            const auto shotPosition=game.objectPosition(shooter);
            check(shotPosition[0]==x && shotPosition[1]==y,
                  "The Assault Mech fires from its position when the trooper's footprint is in range");
            const float hp=game.objectHitPoints(target),splashHp=game.objectHitPoints(neighbour);
            check(game.stopUnitForTesting(shooter),"Stop the Assault Mech after the first shot");
            game.setAttackModeForTesting(shooter,3);
            // Isolate the splash footprint from the per-victim accuracy roll.
            auto &weapon=*const_cast<dat::Unit *>(game.unitPrototypeForTesting(1,mech));
            const auto accuracy=weapon.accuracyPercent;
            weapon.accuracyPercent=100;
            for (int tick=0;tick<120 && game.projectileCountForTesting();++tick) game.update(.025f,{});
            weapon.accuracyPercent=accuracy;
            check(!game.projectileCountForTesting() && game.objectHitPoints(target)<hp &&
                  game.objectHitPoints(neighbour)<splashHp,
                  "The Assault Mech bolt damages its target and the adjacent trooper");
        }
    }
    for (const int elevation : {0, 7}) {
        for (const bool board : {false, true}) {
            Scenario scene;
            scene.map.width=scene.map.height=40;
            scene.map.tiles.resize(1600);
            for (auto &tile:scene.map.tiles) tile.elevation=elevation;
            scene.nextUnitId=6;
            scene.playerSlotCount=2;
            for (int i=0;i<2;++i) {
                auto &player=scene.players[i];
                player.active=player.human=true;
                scene.civilizations[i]=player.civilization=8;
                player.diplomacy[i?1:2]=3;
            }
            const auto place=[&](uint32_t id,int master,int owner,float x,float y) {
                ScenarioUnit unit;
                unit.spawnId=id; unit.unitId=master; unit.player=owner; unit.state=2;
                unit.rotation=4.712389f; unit.x=x; unit.y=y;
                scene.units.push_back(unit);
            };
            place(1,1482,2,15.5f,19.5f);
            place(2,83,1,19.5f,19.5f);
            place(3,109,1,21.6f,19.5f);
            place(4,83,1,19.5f,20.05f);
            place(5,83,1,19.65f,19.1f);
            Game game(assets);
            std::string err;
            check(game.initScenario(scene,&err),err.c_str());
            for (uint32_t id=1;id<=5;++id) game.setAttackModeForTesting(id,3);
            check(game.garrisonForTesting(5,3) && game.issueAttackForTesting(1,2),
                  "The Confederacy Grenadier targets a worker beside an occupied Command Center");
            const int impact=board?19:17;
            for (int tick=1;tick<=impact;++tick) {
                if (tick==8) game.setAmbientRandomForTesting(1);
                if (tick==9 && board) check(game.garrisonForTesting(2,3),"The targeted worker boards after release");
                game.update(.075f,{});
                check(game.projectilesLaunchedForTesting()==size_t(tick>=8),
                      "The Grenadier releases its single shot on visit eight");
                const bool hit=tick==impact;
                check(game.objectHitPoints(2)==55.f-float(hit && !board) &&
                      game.objectHitPoints(4)==55.f-float(hit) && game.objectHitPoints(5)==55.f &&
                      game.objectHitPoints(3)==2500.f-3.f*float(hit),
                      "The original grenade hits the exposed neighbor and shelter while occupants stay protected");
            }
        }
    }
    std::puts("PASS: assault mech minimum and maximum footprint ranges and low-muzzle splash");
}

static void siegeWindupChecks(swgb::Assets &assets) {
    using namespace swgb;
    constexpr float x=17.f,y=18.f,dt=.025f;
    for (bool human : {false,true}) for (bool targetDies : {false,true}) {
        Scenario scene;
        scene.map.width=scene.map.height=40;
        scene.map.tiles.resize(1600);
        scene.nextUnitId=1;
        scene.playerSlotCount=2;
        for (int i=0;i<2;++i) {
            auto &slot=scene.players[i];
            slot.active=true;
            slot.human=i || human;
            scene.civilizations[i]=slot.civilization=1;
            slot.diplomacy.fill(3);
            slot.diplomacy[i+1]=0;
        }
        Game game(assets);
        std::string err;
        check(game.initScenario(scene,&err),err.c_str());
        const auto mech=game.spawnObjectForTesting(1,485,1,x,y);
        const auto target=game.spawnObjectForTesting(1,469,2,x+2.6f,y);
        game.setAttackModeForTesting(target,3);
        check(game.issueAttackForTesting(mech,target),"Order the Assault Mech to attack a target beyond minimum range");
        for (int tick=0;tick<120 && !game.attackShotPendingForTesting(mech);++tick) game.update(dt,{});
        check(game.attackShotPendingForTesting(mech) && !game.projectilesLaunchedForTesting(),
              "The Assault Mech has started a firing cycle with an unreleased shot");
        if (targetDies) {
            check(game.damageObjectForTesting(target,1000),"Kill the target during the Assault Mech's windup");
            for (int tick=0;tick<60;++tick) game.update(dt,{});
            check(!game.objectActive(target) && !game.attackTargetForTesting(mech) &&
                  !game.attackShotPendingForTesting(mech) && !game.projectilesLaunchedForTesting(),
                  "Losing the target cancels the unreleased shot");
            continue;
        }
        check(game.issuePointMoveForTesting(target,x+1.f,y),
              "The live target moves toward the Assault Mech during windup");
        constexpr float minimumCenter=2.f+.25f+.25f;
        for (int tick=0;tick<40 && game.objectPosition(target)[0]-x>=minimumCenter;++tick) game.update(dt,{});
        check(game.objectPosition(target)[0]-x<minimumCenter && !game.projectilesLaunchedForTesting(),
              "The target enters minimum range before the pending release");
        for (int tick=0;tick<80 && !game.projectilesLaunchedForTesting();++tick) game.update(dt,{});
        check(game.projectilesLaunchedForTesting()==1 && game.objectPosition(mech)==std::array<float,2>{x,y},
              "The Assault Mech releases its committed shot in place after the target enters minimum range");
        for (int tick=0;tick<210;++tick) game.update(dt,{});
        check(game.objectActive(target) && game.attackTargetForTesting(mech)==target &&
              game.projectilesLaunchedForTesting()==1 && game.objectPosition(mech)==std::array<float,2>{x,y},
              "No new firing cycle starts while the surviving target remains below minimum range");
    }
    std::puts("PASS: Assault Mech committed shot within minimum range and cancellation on target death");
}
