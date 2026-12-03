// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
static void workerGaiaHitChecks(swgb::Assets &assets) {
    enum Job { idle, carbon, repair, hunt };
    struct Raid { int unit, owner; Job job; bool combat; };
    const Raid raids[]={
        {1251,0,idle,true},{1251,2,idle,true},{1465,0,idle,true},{696,0,idle,false},
        {1251,0,carbon,true},{1251,0,repair,true},{1251,0,hunt,false},
        {1465,0,hunt,false},{1251,2,hunt,false}
    };
    for (const Raid &raid : raids) for (bool human : {false,true}) {
        swgb::Scenario scene;
        scene.map.width=scene.map.height=40;
        scene.map.tiles.resize(1600);
        scene.playerSlotCount=2;
        scene.nextUnitId=1;
        for (int p=0; p<2; ++p) {
            auto &slot=scene.players[p];
            slot.active=true;
            slot.human=p || human;
            scene.civilizations[p]=slot.civilization=1;
            slot.diplomacy.fill(3);
            slot.diplomacy[p+1]=0;
        }
        swgb::Game game(assets);
        std::string err;
        check(game.initScenario(scene,&err),err.c_str());
        const auto worker=game.spawnObjectForTesting(1,83,1,18,18);
        const auto attacker=game.spawnObjectForTesting(0,raid.unit,raid.owner,17.4f,18);
        game.setAttackModeForTesting(attacker,3);
        game.update(.025f,{});
        uint32_t work=0;
        if (raid.job==carbon || raid.job==hunt) {
            work=game.spawnObjectForTesting(0,raid.job==hunt ? 1249 : 349,0,20,18);
            check(game.issueGatherForTesting(worker,work),"Assign the worker its resource before the raid");
            if (raid.job==hunt) {
                for (int i=0; i<100 && !game.attackShotPendingForTesting(worker); ++i) game.update(.025f,{});
                check(game.attackShotPendingForTesting(worker),"The hunter is firing at live class 60 prey");
            }
        } else if (raid.job==repair) {
            work=game.spawnObjectForTesting(1,109,1,24,18);
            check(game.damageObjectForTesting(work,80) && game.issueRepairForTesting(worker,work),
                  "Send the worker to repair a damaged Command Center");
        }
        const float initialHp=game.objectHitPoints(worker);
        if (raid.combat) {
            check(game.issueAttackForTesting(attacker,worker),"The predator attacks the worker in normal combat");
            for (int i=0; i<160 && game.objectHitPoints(worker)==initialHp; ++i) game.update(.025f,{});
        } else check(game.damageObjectForTesting(worker,1,attacker),"Deliver the animal or lava hit during this job");
        check(game.objectHitPoints(worker)<initialHp,"The worker received damage");
        game.update(.025f,{});
        const bool interrupt=human && raid.job!=repair && (raid.job!=hunt || raid.owner!=0);
        const bool counter=interrupt && raid.unit==1251 && raid.owner==0;
        check((game.attackTargetForTesting(worker)==attacker)==counter,
              "The human worker counters an ordinary Gaia predator on an interruptible job");
        check((game.pointMovementStatusForTesting(worker)>=0)==(interrupt && !counter),
              "A Sarlacc, lava or player-owned predator drives the interrupted human worker away");
        if (raid.job==repair)
            check(game.repairTargetForTesting(worker)==work,"A predator hit leaves the repair order active");
        if (raid.job!=hunt && raid.job!=carbon) continue;
        check((game.aiGatherTargetForTesting(worker)==work)==!interrupt,
              "The worker keeps its existing harvest or hunt unless the hit interrupts that job");
        if (raid.job==carbon && counter) {
            check(game.damageObjectForTesting(attacker,100000),"End the predator attack");
            for (int i=0; i<250 && game.aiGatherTargetForTesting(worker)!=work; ++i) game.update(.025f,{});
            check(game.aiGatherTargetForTesting(worker)==work,"The surviving forester resumes the same tree");
        }
    }
    std::puts("PASS: human and computer worker reactions to predators, Sarlaccs and lava during work and hunts");
}
