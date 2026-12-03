// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

static void explosiveDroidChecks(swgb::Assets &assets) {
    swgb::Scenario scene;
    scene.map.width=scene.map.height=40;
    scene.map.tiles.resize(1600);
    scene.nextUnitId=1;
    scene.playerSlotCount=2;
    for (int i=0;i<2;++i)
        scene.players[i].active=scene.players[i].human=true;
    enum Trigger { LethalHit, Attack, Delete };
    for (int civ=1;civ<=8;++civ) for (const auto trigger:{LethalHit,Attack,Delete}) {
        scene.players[0].civilization=scene.civilizations[0]=civ;
        scene.players[1].civilization=scene.civilizations[1]=1;
        swgb::Game game(assets);std::string error;
        check(game.initScenario(scene,&error),error.c_str());
        game.setDiplomacyForTesting(1,2,3);
        game.setDiplomacyForTesting(2,1,3);
        const auto droid=game.spawnObjectForTesting(civ,1239,1,16.5f,18.5f);
        const auto target=game.spawnObjectForTesting(1,70,2,17.625f,18.5f);
        const auto bystander=game.spawnObjectForTesting(1,70,2,15.25f,18.5f);
        const auto own=game.spawnObjectForTesting(civ,70,1,16.5f,19.75f);
        const auto distant=game.spawnObjectForTesting(1,70,2,20.5f,18.5f);
        const auto hp=game.objectHitPoints(target),friendlyHp=game.objectHitPoints(own);
        if (trigger==Attack) {
            check(game.issueAttackForTesting(droid,target),"Order the Explosive Droid to attack the prefab");
            for (int i=0;i<240 && game.objectHitPoints(droid)>=1;++i) game.update(.075f,{});
        } else if (trigger==Delete) {
            check(game.selectObjectForTesting(droid) && game.destroyLastSelectedForTesting(),
                  "Delete the selected Explosive Droid");
        } else {
            check(game.damageObjectForTesting(droid,1000),"Deal a lethal hit to the Explosive Droid");
        }
        check(game.objectHitPoints(droid)<1 && game.objectActive(droid),"The dying droid waits for its owner update");
        check(game.objectCountForTesting(1,112)==(trigger==Attack ? 1u : 0u) && game.objectCountForTesting(2,112)==0,
              "Only a droid that attacks creates a sight marker for its own side");
        check(game.objectHitPoints(target)==hp && game.objectHitPoints(bystander)==hp,"The droid has no direct attack hit before detonation");
        for (int i=0;i<10 && game.objectActive(droid);++i) game.update(.075f,{});
        check(!game.objectActive(droid) && game.objectHitPoints(target)<hp && game.objectHitPoints(bystander)<hp,
              "The droid detonates once at its own position after an attack or a lethal hit");
        check(game.objectHitPoints(own)==friendlyHp && game.objectHitPoints(distant)==hp,"The blast spares friendly and out-of-range objects");
        const auto after=game.objectHitPoints(target);
        for (int i=0;i<8;++i) game.update(.075f,{});
        check(game.objectHitPoints(target)==after,"The dead droid cannot deal a second hit");
    }
    std::puts("PASS: Explosive Droid attack and death blasts across eight civilizations");
}
