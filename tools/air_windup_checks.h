// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "bomber_run_checks.h"
static void airWindupChecks(swgb::Assets &assets) {
    constexpr int bombers[]{762,764,769,766,127,771,1523,1524};
    constexpr int fighters[]{773,775,779,777,158,781,1525,1526};
    for (const auto *family : {&bombers,&fighters}) {
        for (int civ=1;civ<=int(std::size(*family));++civ) {
            for (const bool leaveRange : {true,false}) {
                swgb::Scenario scene;
                scene.map.width=scene.map.height=48;
                scene.map.tiles.resize(48*48);
                scene.nextUnitId=1;
                scene.playerSlotCount=2;
                scene.civilizations.fill(1);
                for (int i=0;i<2;++i) {
                    auto &p=scene.players[i];
                    p.active=true;
                    p.human=true;
                    p.civilization=1;
                    p.diplomacy.fill(3);
                    p.diplomacy[i+1]=0;
                }
                scene.civilizations[0]=scene.players[0].civilization=civ;
                swgb::Game game(assets);
                std::string err;
                check(game.initScenario(scene,&err),err.c_str());
                const auto attacker=game.spawnObjectForTesting(civ,(*family)[civ-1],1,16,18);
                const auto target=game.spawnObjectForTesting(1,family==&fighters ? 775 : 83,2,25.5,18);
                game.setAttackModeForTesting(attacker,3);
                game.setAttackModeForTesting(target,3);
                game.spawnObjectForTesting(civ,83,1,29,18);
                game.spawnObjectForTesting(civ,83,1,39,18);
                game.update(.05f,{});
                check(game.issueAttackForTesting(attacker,target),"Issue Attack against the visible victim");
                for (int tick=0;tick<120 && !game.attackShotPendingForTesting(attacker);++tick) game.update(.05f,{});
                check(game.attackShotPendingForTesting(attacker) && !game.projectilesLaunchedForTesting(),
                      "The aircraft is in its first weapon windup");
                const auto start=game.objectPosition(attacker);
                if (leaveRange)
                    check(game.moveObjectForTesting(target,39,18),"Move the exposed victim past firing range");
                for (int tick=0;tick<120 && !game.projectilesLaunchedForTesting();++tick) {
                    game.update(.05f,{});
                    check(game.targetVisibleForTesting(1,target),"The victim stays in sight");
                    check(game.objectPosition(attacker)==start,"Release the pending shot before pursuing");
                }
                check(game.projectilesLaunchedForTesting()==1,"The current attack animation releases its first weapon");
                if (leaveRange) {
                    const float reload=assets.dat().civs[civ].units[(*family)[civ-1]].reloadTime;
                    const int pursuitTicks=int(std::ceil(reload/.05f))+3;
                    for (int tick=0;tick<pursuitTicks && game.objectPosition(attacker)==start;++tick) game.update(.05f,{});
                    check(game.objectPosition(attacker)[0]>start[0] && game.attackTargetForTesting(attacker)==target,
                          "The aircraft then renews its pursuit of the same visible target");
                }
            }
        }
    }
    std::puts("PASS: aircraft release the current shot before renewing their pursuit");
    bomberRunChecks(assets);
}
