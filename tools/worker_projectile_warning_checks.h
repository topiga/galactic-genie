// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

static void workerProjectileWarningChecks(swgb::Assets &assets) {
    using namespace swgb;
    enum class Defense { Human, ComputerWarned, ComputerSuppressed };
    for (const auto defense : {Defense::ComputerWarned,Defense::ComputerSuppressed,Defense::Human}) {
        Scenario scene;
        scene.map.width=scene.map.height=40;
        scene.map.tiles.resize(1600);
        scene.nextUnitId=1;
        scene.playerSlotCount=2;
        for (int i=0;i<2;++i) {
            auto &slot=scene.players[i];
            slot.active=true;
            slot.human=i==0 || defense==Defense::Human;
            scene.civilizations[i]=slot.civilization=1;
            slot.diplomacy.fill(3);
            slot.diplomacy[i+1]=0;
        }
        Game game(assets);
        std::string err;
        check(game.initScenario(scene,&err),err.c_str());
        if (defense!=Defense::Human) {
            const char *profile=defense==Defense::ComputerWarned ?
                "(defrule (true) => (set-difficulty-parameter ability-to-dodge-missiles 0) (disable-self))" :
                "(defrule (true) => (set-difficulty-parameter 0 255) (disable-self))";
            check(game.loadAiSourceForTesting(2,"raid-warning",profile,{},&err),err.c_str());
        }
        const auto center=game.spawnObjectForTesting(1,109,2,20,20);
        const auto worker=game.spawnObjectForTesting(1,83,2,22.7f,20);
        const auto bystander=game.spawnObjectForTesting(1,83,2,17.4f,20);
        const auto eastTree=game.spawnObjectForTesting(0,349,0,23,21);
        const auto westTree=game.spawnObjectForTesting(0,349,0,17,21);
        check(game.issueGatherForTesting(worker,eastTree) && game.issueGatherForTesting(bystander,westTree),
              "Start both workers on ordinary gathering orders");
        for (int i=0;i<200 && (!game.objectCarriedAmount(worker) || !game.objectCarriedAmount(bystander));++i) game.update(.025f,{});
        check(game.objectCarriedAmount(worker)>0 && game.objectCarriedAmount(bystander)>0,
              "Both workers are already gathering before the raid");
        const auto pose=game.objectPosition(worker);
        const auto soldier=game.spawnObjectForTesting(1,448,1,pose[0]+3.1f,pose[1]);
        game.setAttackModeForTesting(soldier,3);
        game.seedLegacyRandomForTesting(1);
        check(game.issueAttackForTesting(soldier,worker),"Order the soldier to shoot at the working villager");
        const float initialHp=game.objectHitPoints(worker);
        for (int tick=0;tick<150 && !game.projectilesLaunchedForTesting();++tick) game.update(.01f,{});
        check(game.projectileCountForTesting()==1,"The raider fired one live aimed missile");
        for (int tick=0;tick<12;++tick) game.update(.01f,{});
        check(game.projectileCountForTesting() && game.objectHitPoints(worker)==initialHp,
              "Observe both villagers while the first missile is still in flight");
        const bool warned=defense==Defense::ComputerWarned;
        check(game.objectGatheringTarget(worker,eastTree)==!warned &&
              game.objectGatheringTarget(bystander,westTree)==!warned,
              "An admitted warning sends both computer villagers to shelter before the targeted worker takes damage");
        if (warned) {
            check(game.objectTaskReferencesForTesting(center)>0 || game.garrisonedCount(center)>0,
                  "The two workers are ordered to their Command Center");
            check(!game.alarmActiveForTesting(center),"The computer response does not use the human town bell");
            check(game.stopUnitForTesting(soldier),"The soldier holds after its first missile");
            for (int tick=0;tick<220 && game.garrisonedCount(center)<2;++tick) game.update(.025f,{});
            check(game.garrisonContainerForTesting(worker)==int(center) && game.garrisonContainerForTesting(bystander)==int(center),
                  "The warned villager and its nearby colleague both board");
            check(game.issuePointMoveForTesting(soldier,35,pose[1]),"Order the attacker away from the shelter");
            for (int tick=0;tick<600 && game.garrisonedCount(center);++tick) game.update(.025f,{});
            check(game.garrisonContainerForTesting(worker)<0 && game.garrisonContainerForTesting(bystander)<0,
                  "The computer releases both workers after the raider leaves");
        } else if (defense==Defense::Human) {
            for (int tick=0;tick<120 && game.objectHitPoints(worker)==initialHp;++tick) game.update(.01f,{});
            check(game.objectHitPoints(worker)<initialHp,"The soldier's ordinary missile hits the human worker");
            for (int tick=0;tick<30 && game.objectGatheringTarget(worker,eastTree);++tick) game.update(.01f,{});
            check(!game.objectGatheringTarget(worker,eastTree) && game.objectGatheringTarget(bystander,westTree) &&
                  !game.garrisonedCount(center),
                  "The human worker reacts to the actual hit while the unhit colleague keeps gathering");
        }
    }
    std::puts("PASS: computer worker warnings shelter the target and nearby gatherer before projectile impact");
}
