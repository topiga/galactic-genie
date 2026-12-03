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
            for (int tick=0;tick<120 && game.projectileCountForTesting();++tick) game.update(.025f,{});
            check(!game.projectileCountForTesting() && game.objectHitPoints(target)<hp &&
                  game.objectHitPoints(neighbour)<splashHp,
                  "The Assault Mech bolt damages its target and the adjacent trooper");
        }
    }
    std::puts("PASS: assault mech minimum and maximum footprint ranges and low-muzzle splash");
}
