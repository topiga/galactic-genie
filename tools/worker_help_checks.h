// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
[[gnu::noinline]] static void workerHelpChecks(swgb::Assets &assets) {
    enum Case { nearby, distant, friendly, oneWayAlliance, moving, passive, defensive, standGround, justInside, justBeyond, anotherWorker, computer, priorAttack };
    for (Case test : {nearby,distant,friendly,oneWayAlliance,moving,passive,defensive,standGround,justInside,justBeyond,anotherWorker,computer,priorAttack}) {
        swgb::Scenario scenario;
        scenario.map.width=scenario.map.height=64;
        scenario.map.tiles.resize(64*64);
        scenario.playerSlotCount=3;
        scenario.nextUnitId=1;
        scenario.civilizations.fill(1);
        for (int p=0;p<3;++p) {
            auto &player=scenario.players[p];
            player.active=true;
            player.human=p || test!=computer;
            player.civilization=1;
            player.diplomacy.fill(3);
            player.diplomacy[size_t(p+1)]=0;
        }
        scenario.players[0].diplomacy[2]=0;
        if (test!=oneWayAlliance) scenario.players[1].diplomacy[1]=0;
        auto game=std::make_unique<swgb::Game>(assets);
        std::string error;
        check(game->initScenario(scenario,&error),error.c_str());
        const auto worker=game->spawnObjectForTesting(1,83,1,20,20);
        const auto attacker=game->spawnObjectForTesting(1,329,3,test==standGround ? 22.5f : 20.f,test==standGround ? 20.f : 22.f);
        const int guardOwner=test==friendly || test==oneWayAlliance ? 2 : 1;
        float guardX=test==distant ? 25.f : 22.f;
        if (test==justInside || test==justBeyond) {
            const auto &units=assets.dat().civs.at(1).units;
            const double boundary=23.+units.at(83).collisionSize[1]+units.at(329).collisionSize[1];
            guardX=float(boundary);
            if (guardX>boundary) guardX=std::nextafter(guardX,0.f);
            if (test==justBeyond) guardX=std::nextafter(guardX,64.f);
        }
        const auto guard=game->spawnObjectForTesting(1,test==anotherWorker ? 83 : 329,guardOwner,guardX,20);
        check(worker && guard && attacker,"Create worker, witness and enemy trooper");
        game->setAttackModeForTesting(guard,3);
        game->setAttackModeForTesting(attacker,3);
        game->update(0,{});
        if (test!=passive) game->setAttackModeForTesting(guard,test==standGround ? 2 : test==defensive ? 1 : 0);
        if (test==moving) check(game->issuePointMoveForTesting(guard,35,20),"Issue explicit witness move");
        if (test==priorAttack) check(game->issueAttackForTesting(worker,attacker),"Worker already targets the attacker");
        check(game->issueAttackForTesting(attacker,worker),"Enemy acquires worker");
        check(game->damageObjectForTesting(worker,1,attacker),"First hit on worker");
        game->update(0,{});
        const bool assists=test==nearby || test==friendly || test==defensive || test==standGround || test==justInside;
        check((game->attackTargetForTesting(guard)==attacker)==assists,
              "Idle nearby troops answer first human worker hit within their alliance");
        if (test==nearby) {
            check(game->stopUnitForTesting(guard),"Stop assisting trooper");
            check(game->damageObjectForTesting(worker,1,attacker),"Same attacker hits worker again");
            game->update(0,{});
            check(!game->attackTargetForTesting(guard),"Repeated hit does not recall trooper");
            check(game->stopUnitForTesting(attacker),"Attacker releases worker reference");
            check(game->issueAttackForTesting(attacker,worker),"Attacker reacquires worker");
            check(game->damageObjectForTesting(worker,1,attacker),"New raid on worker");
            game->update(0,{});
            check(game->attackTargetForTesting(guard)==attacker,"New raid calls ready trooper again");
        }
    }
    std::puts("PASS: worker calls for nearby idle troops and allies");
}
