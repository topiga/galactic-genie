// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

static void airShelterGameplayChecks(swgb::Assets &assets) {
    constexpr int bombers[]{762,764,769,766,127,771,1523,1524};
    constexpr int fighters[]{773,775,779,777,158,781,1525,1526};
    enum class Order { Automatic, Human, Computer, ComputerRetry };
    for (const auto *family : {&bombers,&fighters}) {
        for (int civ=1;civ<=int(std::size(*family));++civ) {
            const int aircraft=(*family)[civ-1];
            for (auto order : {Order::Automatic,Order::Human,Order::Computer,Order::ComputerRetry}) {
                const bool automatic=order==Order::Automatic;
                const bool human=automatic || order==Order::Human;
                const bool retry=order==Order::ComputerRetry;
                swgb::Scenario scene;
                scene.map.width=scene.map.height=48;
                scene.map.tiles.resize(48*48);
                scene.nextUnitId=1;
                scene.playerSlotCount=3;
                scene.civilizations.fill(1);
                for (int i=0;i<3;++i) {
                    auto &p=scene.players[i];
                    p.active=true;
                    p.human=i!=0 || human;
                    p.civilization=1;
                    p.diplomacy.fill(0);
                }
                scene.civilizations[0]=scene.players[0].civilization=civ;
                scene.players[0].diplomacy[2]=scene.players[1].diplomacy[1]=3;
                swgb::Game game(assets);
                std::string err;
                check(game.initScenario(scene,&err),err.c_str());
                const auto shelter=game.spawnObjectForTesting(1,109,3,22,18);
                const float startX=retry ? 18.5f : 20.f;
                const auto worker=game.spawnObjectForTesting(1,83,2,startX,18);
                const auto attacker=game.spawnObjectForTesting(civ,aircraft,1,retry ? 14.f : 16.f,18);
                game.setAttackModeForTesting(attacker,0);
                for (int tick=0;tick<120 && !game.targetVisibleForTesting(1,worker);++tick) game.update(.05f,{});
                check(game.targetVisibleForTesting(1,worker),"Worker is visible to the attacker");
                if (!automatic) {
                    check(game.issueAttackForTesting(attacker,worker),"Issue the aircraft attack");
                } else {
                    for (int tick=0;tick<100 && !game.attackTargetForTesting(attacker);++tick) game.update(.05f,{});
                }
                check(game.attackTargetForTesting(attacker)==worker,"The aircraft attacks the exposed worker");
                uint32_t alternate=0;
                if (!retry || family==&bombers) {
                    alternate=game.spawnObjectForTesting(1,775,2,17,17);
                    game.setAttackModeForTesting(alternate,3);
                }
                uint32_t ground=0;
                if (order==Order::Computer && family==&bombers)
                    ground=game.spawnObjectForTesting(1,83,2,17,16.5f);
                for (int tick=0;tick<2;++tick) game.update(.05f,{});
                check((!alternate || game.targetVisibleForTesting(1,alternate)) &&
                      game.attackTargetForTesting(attacker)==worker,
                      "The worker attack holds while another enemy is already visible");
                check(game.garrisonForTesting(worker,shelter),"Order the worker into a Command Center");
                bool workerMoved=false;
                for (int tick=0;tick<120 && game.garrisonContainerForTesting(worker)<0;++tick) {
                    game.update(.05f,{});
                    if (game.garrisonContainerForTesting(worker)<0 && game.objectPosition(worker)[0]>startX)
                        workerMoved=true;
                }
                check(game.garrisonContainerForTesting(worker)==int(shelter),"The worker boards the allied shelter");
                for (int tick=0;tick<15 && game.attackTargetForTesting(attacker)==worker;++tick) game.update(.05f,{});
                check(game.attackTargetForTesting(attacker)!=worker && !game.objectTaskReferencesForTesting(worker),
                      "The observed boarding releases the worker");
                if (order==Order::Human) {
                    check(game.pointMovementDestinationForTesting(attacker)==std::array<float,2>{22,18},
                          "Manual human Attack approaches the shelter");
                    continue;
                }
                if (retry) {
                    check(workerMoved && !game.attackTargetForTesting(attacker) &&
                          game.moveAnchorForTesting(attacker)==std::array<float,2>{startX,18},
                          "Without an eligible replacement, computer Attack retries its original point");
                    continue;
                }
                check(game.pointMovementStatusForTesting(attacker)<0 &&
                      game.moveAnchorForTesting(attacker)!=std::array<float,2>{20,18},
                      "Automatic and computer aircraft cancel the pursuit of the sheltered worker");
                if (automatic)
                    check(!game.attackTargetForTesting(attacker),"The automatic attack clears before the next idle scan");
                if (family==&fighters) {
                    if (automatic) {
                        for (int tick=0;tick<140 && !game.attackTargetForTesting(attacker);++tick) game.update(.05f,{});
                    }
                    check(game.attackTargetForTesting(attacker)==alternate,
                          "The fighter selects an exposed airborne target");
                } else {
                    if (automatic) {
                        ground=game.spawnObjectForTesting(1,83,2,17,16.5f);
                        for (int tick=0;tick<140 && !game.attackTargetForTesting(attacker);++tick) game.update(.05f,{});
                    }
                    check(game.attackTargetForTesting(attacker)==ground,
                          "The bomber selects an exposed ground target");
                }
            }
        }
    }
    std::puts("PASS: aircraft target loss at shelters and reacquisition for all eight civilizations");
}
