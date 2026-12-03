// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

static void workerMeleeOrderChecks(swgb::Assets &assets) {
    using namespace swgb;
    enum class Job { Idle, StationaryMove, Moving, Gathering, OrderedAttack };
    constexpr float step=.025f;
    constexpr std::array<float,2> goal{18,30};
    for (bool human : {true,false}) for (const int profile : {1251,359}) {
        int idleHit=0;
        for (const auto job : {Job::Idle,Job::StationaryMove,Job::Moving,Job::Gathering,Job::OrderedAttack}) {
            Scenario scene;
            scene.map.width=scene.map.height=40;
            scene.map.tiles.resize(1600);
            scene.nextUnitId=1;
            scene.playerSlotCount=2;
            for (int i=0;i<2;++i) {
                auto &slot=scene.players[i];
                slot.active=true;
                slot.human=!i || human;
                scene.civilizations[i]=slot.civilization=1;
                slot.diplomacy.fill(3);
                slot.diplomacy[i+1]=0;
            }
            Game game(assets);
            std::string err;
            check(game.initScenario(scene,&err),err.c_str());
            const auto worker=game.spawnObjectForTesting(1,83,2,18,18);
            const auto bystander=game.spawnObjectForTesting(1,83,2,18,20);
            const auto otherTree=game.spawnObjectForTesting(0,349,0,18,21.5f);
            check(game.issueGatherForTesting(bystander,otherTree),"Give the nearby worker a normal gather order");
            const auto tree=job==Job::Gathering ? game.spawnObjectForTesting(0,349,0,18.8f,16.9f) : 0;
            if (tree) check(game.issueGatherForTesting(worker,tree),"Order the victim to gather carbon");
            for (int tick=0;tick<200 && (!game.objectCarriedAmount(bystander) ||
                (tree && !game.objectCarriedAmount(worker)));++tick) game.update(step,{});
            check(game.objectCarriedAmount(bystander)>0 && (!tree || game.objectCarriedAmount(worker)>0),
                  "The workers assigned to trees are already gathering");
            const auto origin=game.objectPosition(worker);
            const int owner=profile==1251 ? 0 : 1;
            const auto attacker=game.spawnObjectForTesting(owner ? 1 : 0,profile,owner,origin[0]-.6f,origin[1]);
            const auto otherEnemy=job==Job::OrderedAttack ? game.spawnObjectForTesting(1,359,1,20.8f,18.3f) : 0;
            game.setAttackModeForTesting(attacker,3);
            if (otherEnemy) game.setAttackModeForTesting(otherEnemy,3);
            game.seedLegacyRandomForTesting(1);
            check(game.issueAttackForTesting(attacker,worker),"Order the predator or melee soldier to strike");
            const float hp=game.objectHitPoints(worker);
            int steps=0;
            bool issued=false;
            for (;steps<150 && game.objectHitPoints(worker)==hp;++steps) {
                if (steps==idleHit-1 && (job==Job::StationaryMove || otherEnemy)) {
                    check(game.attackShotPendingForTesting(attacker),"The attacker has a pending melee strike");
                    issued=otherEnemy ? game.issueAttackForTesting(worker,otherEnemy) :
                                        game.issuePointMoveForTesting(worker,goal[0],goal[1]);
                } else if (steps==idleHit-5 && job==Job::Moving) {
                    check(game.attackShotPendingForTesting(attacker),"The attacker has started its melee swing");
                    issued=game.issuePointMoveForTesting(worker,goal[0],goal[1]);
                }
                game.update(step,{});
            }
            check(game.objectHitPoints(worker)<hp,"The worker takes actual melee damage");
            if (job==Job::Idle) idleHit=steps;
            else if (!tree) check(issued && steps==idleHit,"The worker receives its order before the same strike");
            check(game.stopUnitForTesting(attacker),"Hold the attacker after the first melee hit");
            for (int tick=0;tick<8;++tick) game.update(step,{});
            const bool reacts=human && job!=Job::Moving && !otherEnemy;
            const auto attack=game.attackTargetForTesting(worker);
            if (otherEnemy) {
                check(attack==otherEnemy,"The worker retains its explicit attack on a different target");
            } else if (reacts && !owner) {
                check(attack==attacker,"The human worker counters the ordinary predator when idle, working or stationary");
                const float foeHp=game.objectHitPoints(attacker);
                for (int tick=0;tick<160 && game.objectHitPoints(attacker)==foeHp;++tick) game.update(step,{});
                check(game.objectHitPoints(attacker)<foeHp,"The worker's ordinary melee counterattack lands");
            } else if (reacts) {
                check(!attack && game.pointMovementStatusForTesting(worker)>=0 &&
                      game.pointMovementDestinationForTesting(worker)[0]>origin[0]+1.f,
                      "The stationary human worker flees from the melee soldier");
            } else if (job==Job::StationaryMove || job==Job::Moving) {
                check(!attack && game.pointMovementDestinationForTesting(worker)==goal,
                      "The moving or computer worker keeps its direct Move against melee damage");
            } else if (tree) {
                check(!attack && game.objectGatheringTarget(worker,tree),"The computer forester keeps its existing job");
            }
            check(!game.attackTargetForTesting(bystander) && game.objectGatheringTarget(bystander,otherTree),
                  "The nearby unhit worker keeps gathering during the melee encounter");
            if (reacts && job==Job::StationaryMove) {
                for (int tick=0;tick<2200 && game.pointMovementDestinationForTesting(worker)!=goal;++tick) game.update(step,{});
                check(game.pointMovementStatusForTesting(worker)==0 && game.pointMovementDestinationForTesting(worker)==goal,
                      "The worker resumes the saved player Move after its counterattack or escape");
            }
            if (reacts && tree) {
                for (int tick=0;tick<2200 && !game.objectGatheringTarget(worker,tree);++tick) game.update(step,{});
                check(game.objectGatheringTarget(worker,tree),"The surviving worker resumes the same tree after the encounter");
            }
        }
    }
    std::puts("PASS: workers struck in melee keep moving or react according to the active order and ownership");
}
