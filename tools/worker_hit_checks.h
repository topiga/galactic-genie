// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
[[gnu::noinline]] static void workerHitChecks(swgb::Assets &assets) {
    enum Case { idle, gathering, explicitAttack, superseded, workerAttacker, trooperRaid };
    for (bool human : {false,true}) for (Case order : {idle,gathering,explicitAttack,superseded,workerAttacker,trooperRaid}) {
        swgb::Scenario scenario;
        scenario.map.width=scenario.map.height=64;
        scenario.map.tiles.resize(64*64);
        scenario.playerSlotCount=2;
        scenario.nextUnitId=1;
        scenario.civilizations.fill(1);
        for (int p=0; p<2; ++p) {
            scenario.players[p].active=true;
            scenario.players[p].human=p==1 || human;
            scenario.players[p].civilization=1;
            scenario.players[p].diplomacy.fill(3);
            scenario.players[p].diplomacy[size_t(p+1)]=0;
        }
        auto game=std::make_unique<swgb::Game>(assets);
        std::string error;
        check(game->initScenario(scenario,&error),error.c_str());
        const auto worker=game->spawnObjectForTesting(1,83,1,25,20);
        // An enemy worker can also be the attacker.
        const auto attacker=game->spawnObjectForTesting(1,order==workerAttacker ? 83 : 329,2,22,20);
        const auto other=game->spawnObjectForTesting(1,329,2,25,17);
        const auto tree=game->spawnObjectForTesting(0,349,0,25,25);
        check(worker && attacker && other && tree,"Create trooper raid fixture");
        game->setAttackModeForTesting(attacker,3);
        game->setAttackModeForTesting(other,3);
        game->update(0,{});
        if (order==gathering) check(game->issueGatherForTesting(worker,tree),"Order worker to gather");
        if (order==explicitAttack) check(game->issueAttackForTesting(worker,other),"Order worker to attack a different trooper");
        const auto retaliations=game->combatStats().retaliationOrders;
        if (order==trooperRaid) {
            const float hp=game->objectHitPoints(worker);
            check(game->issueAttackForTesting(attacker,worker),"Trooper targets the worker in combat");
            for (int i=0;i<600 && game->objectHitPoints(worker)==hp;++i) game->update(1.f/30,{});
            check(game->objectHitPoints(worker)<hp,"Trooper deals damage through normal combat");
            check(game->stopUnitForTesting(attacker),"Stop additional shots");
        } else {
            check(game->damageObjectForTesting(worker,1,attacker),"Trooper hits worker");
        }
        if (order==superseded) check(game->issuePointMoveForTesting(worker,30,30),"New move replaces pending hit response");
        game->update(0,{});
        check(game->combatStats().retaliationOrders==retaliations,"Worker does not issue generic retaliation");
        check(game->attackTargetForTesting(worker)==(order==explicitAttack ? other : 0),"Explicit worker attack survives the hit");
        if (order==superseded) {
            check(game->pointMovementDestinationForTesting(worker)==std::array<float,2>{30,30},
                  "New move survives the pending worker response");
        } else if (human && order!=explicitAttack) {
            const auto goal=game->pointMovementDestinationForTesting(worker);
            check(game->pointMovementStatusForTesting(worker)>=0 && goal[0]>25 &&
                  (order==trooperRaid || goal[1]==20),
                  "Human worker escapes away from the attacking trooper");
            if (order==gathering) {
                check(!game->aiGatherTargetForTesting(worker),"Escape interrupts gathering");
                for (int i=0;i<600 && !game->aiGatherTargetForTesting(worker);++i)game->update(1.f/30,{});
                check(game->aiGatherTargetForTesting(worker)==tree,"Worker resumes saved tree order after escape");
            }
        } else {
            check(game->tacticalMovementStateForTesting(worker)<0,"No individual escape for computer or explicit attack");
            if (order==gathering)check(game->aiGatherTargetForTesting(worker)==tree,"Computer worker keeps tree assignment");
        }
    }
    std::puts("PASS: human and computer worker reactions to trooper hits");
}
