// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
static void occupiedAttackTargetChecks(swgb::Assets &assets) {
    // Keep the entrance and exit visible when the worker leaves between owner turns.
    enum Release { immediate, later, stay };
    for (int prototype : {448,83}) for (bool human : {false,true})
        for (int attacker : {1,2}) for (Release release : {immediate,later,stay}) {
        swgb::Scenario scene;
        scene.map.width=scene.map.height=40;
        scene.map.tiles.resize(1600);
        scene.playerSlotCount=2;
        scene.nextUnitId=1;
        const int defender=3-attacker;
        for (int p=0; p<2; ++p) {
            auto &slot=scene.players[p];
            slot.active=true;
            slot.human=p+1==defender || human;
            scene.civilizations[p]=slot.civilization=1;
            slot.diplomacy.fill(3);
            slot.diplomacy[p+1]=0;
        }
        swgb::Game game(assets);
        std::string err;
        check(game.initScenario(scene,&err),err.c_str());
        const auto center=game.spawnObjectForTesting(1,109,defender,22,18);
        const auto victim=game.spawnObjectForTesting(1,83,defender,19.5f,18);
        const bool inRange=human && prototype==448 && attacker==1 && release==stay;
        const auto shooter=game.spawnObjectForTesting(1,prototype,attacker,inRange ? 19.f : 12.f,18);
        const auto other=game.spawnObjectForTesting(1,83,defender,17,17);
        game.spawnObjectForTesting(1,83,attacker,22,14);
        game.spawnObjectForTesting(1,83,attacker,27,18);
        if (!human) game.setAttackModeForTesting(shooter,3);
        game.update(.05f,{});
        check(game.issueAttackForTesting(shooter,victim) && game.garrisonForTesting(victim,center),
              "Issue the attack and order its target into the Command Center");
        game.update(.05f,{});
        check(game.garrisonContainerForTesting(victim)==int(center),
              "The defending worker boarded on its own turn");
        if (release==immediate) check(game.ejectGarrisonedUnitForTesting(center,victim),"Release the worker on this update");
        game.update(.05f,{});
        if (attacker==1 && release==immediate) {
            check(game.attackTargetForTesting(shooter)==victim && game.objectTaskReferencesForTesting(victim)>0,
                  "An attacker that never observed containment retains the exposed worker");
            continue;
        }
        check(!game.attackTargetForTesting(shooter) && !game.objectTaskReferencesForTesting(victim),
              "An observed boarding releases the attack and its object approach");
        if (release==later) check(game.ejectGarrisonedUnitForTesting(center,victim),"Release the worker one update later");
        const auto pos=game.objectPosition(shooter);
        if (human) {
            check(game.pointMovementDestinationForTesting(shooter)==std::array<float,2>{22,18},
                  "The human attack follows the occupied position using a targetless movement child");
            if (inRange) {
                check(game.pointMovementStatusForTesting(shooter)==1 && game.objectPosition(shooter)[0]==19.f,
                      "An already-in-range attacker completes the coordinate child in place");
            } else {
                for (int i=0;i<30;++i) game.update(.05f,{});
                check(game.objectPosition(shooter)[0]>pos[0]+.5f && !game.attackTargetForTesting(shooter) &&
                      !game.objectTaskReferencesForTesting(victim),
                      "The attacker advances toward the Center without following the former target");
            }
        } else {
            check(game.pointMovementStatusForTesting(shooter)<0,
                  "The computer attack ends without the human positional search");
        }
        check(game.objectHitPoints(other)==game.objectMaxHitPoints(other),"The attack does not transfer to a second worker");
        if (human && prototype==448 && attacker==2) {
            for (int i=0;i<500 && !game.attackTargetForTesting(shooter);++i) game.update(.05f,{});
            check(game.attackTargetForTesting(shooter)==other,
                  "A fresh trooper scan selects the nearer exposed worker when the positional search ends");
        }
    }
    std::puts("PASS: human and computer attack orders across boarding, ejection and owner ordering");
}
