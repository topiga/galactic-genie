// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
static void garrisonProjectileImpactChecks(swgb::Assets &assets) {
    enum class Position { exposed, sheltered, released };
    struct Shot {
        float workerX, workerY;
        bool hitsSheltered, hitsReleased;
    };
    // The second shot lands within the sheltered worker's collision radius.
    // The last shot passes through the tile where the worker emerges.
    const Shot shots[]={{17.5f,18,false,false},{17.79f,18,true,false},{22.5f,20.5f,false,true}};
    for (const Shot &shot : shots) for (auto position : {Position::exposed,Position::sheltered,Position::released}) {
        swgb::Scenario scene;
        scene.map.width=scene.map.height=40;
        scene.map.tiles.resize(1600);
        scene.playerSlotCount=2;
        scene.nextUnitId=1;
        for (int p=0; p<2; ++p) {
            auto &slot=scene.players[p];
            slot.active=slot.human=true;
            scene.civilizations[p]=slot.civilization=1;
            slot.diplomacy.fill(3);
            slot.diplomacy[p+1]=0;
        }
        swgb::Game game(assets);
        std::string err;
        check(game.initScenario(scene,&err),err.c_str());
        const auto center=game.spawnObjectForTesting(1,109,2,20,18);
        const auto trooper=game.spawnObjectForTesting(1,448,1,shot.workerX-3,shot.workerY);
        const auto worker=game.spawnObjectForTesting(1,83,2,shot.workerX,shot.workerY);
        game.setAttackModeForTesting(trooper,3);
        game.update(.025f,{});
        game.seedLegacyRandomForTesting(1);
        check(game.issueAttackForTesting(trooper,worker),"Order the Imperial Trooper to attack the worker");
        for (int i=0; i<80 && !game.projectilesLaunchedForTesting(); ++i) game.update(.025f,{});
        check(game.projectileCountForTesting()==1 && game.firstProjectileUnitForTesting()==363,
              "The stock Imperial bolt is in flight before the worker gets its order");
        const float workerHp=game.objectHitPoints(worker), centerHp=game.objectHitPoints(center);
        int flightUpdates=1; // The owner advanced the bolt on its launch turn.
        if (position!=Position::exposed) {
            check(game.garrisonForTesting(worker,center),"Order the targeted worker into the Command Center");
            game.update(.025f,{});
            ++flightUpdates;
            check(game.garrisonContainerForTesting(worker)==int(center),"The worker boarded during the bolt's flight");
            if (position==Position::released)
                check(game.ejectGarrisonedUnitForTesting(center,worker),"Release the worker before impact");
        }
        // A healed worker can recover HP on the following one-second garrison tick.
        while (flightUpdates<30 && game.firstProjectileUnitForTesting()==363) {
            game.update(.025f,{});
            ++flightUpdates;
        }
        const bool swept=position==Position::exposed || (position==Position::released && shot.hitsReleased);
        check(flightUpdates==(swept ? 11 : 22),"The bolt ends at the original swept or ground impact update");
        const bool hit=swept || (position==Position::sheltered && shot.hitsSheltered);
        check(game.objectHitPoints(worker)==workerHp-(hit ? 8.f : 0.f),
              "The trooper's bolt hits the worker only on its flight path or within its ground contact");
        check(game.objectHitPoints(center)==centerHp,"The Command Center does not inherit the worker's bolt");
    }
    std::puts("PASS: Imperial Trooper bolts across worker boarding, ground impact and ejection");
}

static void occupiedAttackTargetChecks(swgb::Assets &assets) {
    garrisonProjectileImpactChecks(assets);
    enum Release { immediate, later, stay, emergeInSight, stayInFog, allied };
    for (int prototype : {448,83}) for (bool human : {false,true})
        for (int attacker : {1,2}) for (Release release : {immediate,later,stay,emergeInSight,stayInFog,allied}) {
        const bool fogged=release==emergeInSight || release==stayInFog;
        if ((fogged || release==allied) && (!human || attacker!=1)) continue;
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
        if (fogged) {
            game.spawnObjectForTesting(1,83,attacker,16,18);
        } else {
            // Keep the entrance and exit visible across both owner turns.
            game.spawnObjectForTesting(1,83,attacker,22,14);
            game.spawnObjectForTesting(1,83,attacker,27,18);
        }
        if (!human) game.setAttackModeForTesting(shooter,3);
        game.update(.05f,{});
        check(game.targetVisibleForTesting(attacker,victim),"The worker starts in sight");
        check(game.issueAttackForTesting(shooter,victim) && game.garrisonForTesting(victim,center),
              "Issue the attack and order its target into the Command Center");
        game.update(.05f,{});
        check(game.garrisonContainerForTesting(victim)==int(center),
              "The defending worker boarded on its own turn");
        if (fogged) {
            check(!game.targetVisibleForTesting(attacker,victim) && game.objectTaskReferencesForTesting(victim)==2,
                  "The object approach tracks a worker that has just boarded beyond the sight boundary");
        }
        if (release==allied) game.setDiplomacyForTesting(attacker,defender,0);
        if (release==immediate) check(game.ejectGarrisonedUnitForTesting(center,victim),"Release the worker on this update");
        game.update(.05f,{});
        if (release==allied) {
            check(!game.attackTargetForTesting(shooter) && game.pointMovementStatusForTesting(shooter)<0,
                  "A newly allied worker ends the attack before the occupied position starts a search");
            continue;
        }
        if (fogged) {
            check(game.attackTargetForTesting(shooter)==victim && game.objectTaskReferencesForTesting(victim)==1 &&
                  game.pointMovementDestinationForTesting(shooter)==std::array<float,2>{22,18},
                  "The first covered approach switches to a coordinate child and keeps the primary target");
            if (release==emergeInSight) {
                game.spawnObjectForTesting(1,83,attacker,25,19);
                check(game.ejectGarrisonedUnitForTesting(center,victim),"Release the worker into fresh sight");
            }
            game.update(.05f,{});
            if (release==emergeInSight) {
                check(game.attackTargetForTesting(shooter)==victim && game.objectTaskReferencesForTesting(victim)==2 &&
                      game.pointMovementStatusForTesting(shooter)<0,
                      "The exposed worker restores the tracked object approach on the next owner update");
            } else {
                check(!game.attackTargetForTesting(shooter) && !game.objectTaskReferencesForTesting(victim),
                      "A second update inside the covered Center releases the primary");
            }
            continue;
        }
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
