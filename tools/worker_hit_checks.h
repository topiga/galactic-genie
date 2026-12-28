// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "critical_garrison_checks.h"
#include "occupied_attack_target_checks.h"
#include "worker_gaia_hit_checks.h"
#include "worker_melee_order_checks.h"

static void huntedAnimalWeaponChecks(swgb::Assets &assets) {
    for (int prototype : {822,1249,1364,1365}) {
        swgb::Scenario scene;
        scene.map.width=scene.map.height=40;
        scene.map.tiles.resize(1600);
        scene.playerSlotCount=1;
        scene.nextUnitId=1;
        scene.players[0].active=scene.players[0].human=true;
        scene.civilizations[0]=scene.players[0].civilization=1;
        swgb::Game game(assets);
        std::string err;
        check(game.initScenario(scene,&err),err.c_str());
        const auto hunter=game.spawnObjectForTesting(1,83,1,16,15);
        const auto prey=game.spawnObjectForTesting(0,prototype,0,22.2f,15);
        const float initialHp=game.objectHitPoints(prey);
        game.update(.025f,{});
        check(game.issueGatherForTesting(hunter,prey),"Order the worker to hunt live game");
        for (int i=0; i<300 && !game.projectilesLaunchedForTesting(); ++i) game.update(.025f,{});
        check(game.firstProjectileUnitForTesting()==363 && game.objectHitPoints(prey)==initialHp,
              "The hunter approaches and releases its stock bolt before the prey takes damage");
        const auto from=game.objectPosition(hunter), to=game.objectPosition(prey);
        check(std::hypot(to[0]-from[0],to[1]-from[1])>2.f && from[0]>16.f,
              "Both small and big game admit the ranged attack after an approach");
        for (int i=0; i<40 && game.objectHitPoints(prey)==initialHp; ++i) game.update(.025f,{});
        check(game.objectHitPoints(prey)<initialHp,"The bolt reaches the hunted animal");
    }
    std::puts("PASS: ranged hunter approach and blaster impact for small game and all stock big-game prototypes");
}

static void visitWorkerHitOwner(swgb::Game &game,uint32_t worker) {
    for (int visit=0;visit<3;++visit) {
        const bool selected=game.selectedActorOwnerForTesting()==1;
        game.update(.075f,{});
        if (selected) return;
        check(!game.attackTargetForTesting(worker),"The worker waits for its turn to counterattack");
    }
    check(false,"The two-player rotation visits the worker owner");
}

static void workerScoutRaidChecks(swgb::Assets &assets) {
    enum Job { idle, approachingTree, constructing, repairing, sheltering };
    for (Job job : {idle, approachingTree, constructing, repairing, sheltering}) for (int tech : {-1,63,64}) {
        swgb::Scenario scene;
        scene.map.width=scene.map.height=40;
        scene.map.tiles.resize(40*40);
        scene.playerSlotCount=2;
        scene.nextUnitId=1;
        for (size_t p=0; p<2; ++p) {
            scene.players[p].active=scene.players[p].human=true;
            scene.civilizations[p]=scene.players[p].civilization=1;
            scene.players[p].diplomacy.fill(3);
            scene.players[p].diplomacy[p+1]=0;
        }
        swgb::Game game(assets);std::string error;
        check(game.initScenario(scene,&error),error.c_str());
        if (tech>=0) check(game.researchTechnologyForTesting(2,tech),"Apply stock scout attack or armour upgrade");
        const auto worker=game.spawnObjectForTesting(1,83,1,16,16);
        const auto scout=game.spawnObjectForTesting(1,550,2,14,16);
        const auto tree=game.spawnObjectForTesting(0,349,0,24,16);
        game.setAttackModeForTesting(scout,3);
        game.update(0,{});
        if (job==sheltering) {
            const auto center=game.spawnObjectForTesting(1,109,1,20,20);
            check(game.garrisonForTesting(worker,center),"Dispatch the worker to shelter");
            for (int i=0;i<200 && game.garrisonContainerForTesting(worker)<0;++i) game.update(.1f,{});
            check(game.garrisonContainerForTesting(worker)==int32_t(center) && !game.issueAttackForTesting(scout,worker),
                  "A scout cannot acquire a sheltered worker");
            continue;
        }
        if (job==approachingTree) {
            const auto at=game.objectPosition(worker);
            check(game.issueGatherForTesting(worker,tree),"Send worker to the distant tree");
            for (int i=0;i<120 && game.objectPosition(worker)==at;++i) game.update(.05f,{});
            check(game.objectPosition(worker)!=at && game.aiGatherTargetForTesting(worker)==tree,"Worker is moving on its gather order");
        }
        uint32_t site=0;
        if (job==constructing) {
            site=game.spawnFoundationForTesting(1,70,1,19,16,{worker});
            check(site && game.constructionBuilderId(site)==worker,"Start building the prefab");
            const auto initialHp=game.objectHitPoints(site);
            for (int i=0;i<320 && game.objectHitPoints(site)==initialHp;++i) game.update(.05f,{});
            check(game.objectHitPoints(site)>initialHp,"Builder reaches the prefab and contributes work");
        } else if (job==repairing) {
            site=game.spawnObjectForTesting(1,70,1,19,16);
            check(game.damageObjectForTesting(site,100) && game.issueRepairForTesting(worker,site),"Start repair on a damaged prefab");
        }
        check(game.damageObjectForTesting(worker,1,scout),"Hit worker during opening scout raid");
        if (job==idle || (tech<0 && job!=repairing)) visitWorkerHitOwner(game,worker);
        else game.update(0,{});
        if (job==repairing) {
            check(game.repairTargetForTesting(worker)==site && !game.attackTargetForTesting(worker) &&
                  game.pointMovementStatusForTesting(worker)<0,"A worker keeps its repair order when hit by the scout");
            continue;
        }
        if (job==constructing)
            check(game.constructionBuilderId(site)==0,"The builder leaves the prefab when hit");
        if (tech>=0) {
            const auto goal=game.pointMovementDestinationForTesting(worker);
            check(!game.attackTargetForTesting(worker) && game.pointMovementStatusForTesting(worker)>=0 && goal[0]>16,
                  "An enemy scout with attack or melee armour above stock makes the worker flee");
        } else {
            check(game.attackTargetForTesting(worker)==scout,"Worker counterattacks an unupgraded enemy scout");
            const float hp=game.objectHitPoints(scout);
            for (int i=0; i<360 && game.objectHitPoints(scout)==hp; ++i) game.update(.05f,{});
            check(game.objectHitPoints(scout)<hp,"Worker lands a normal hit on the scout");
            check(game.damageObjectForTesting(scout,10000),"End the scout raid");
        }
        if (job==approachingTree) {
            for (int i=0;i<360 && game.aiGatherTargetForTesting(worker)!=tree;++i) game.update(.05f,{});
            check(game.aiGatherTargetForTesting(worker)==tree,"Worker resumes the interrupted gather order after the scout encounter");
        } else if (job==constructing) {
            for (int i=0;i<360 && game.constructionBuilderId(site)!=worker;++i) game.update(.05f,{});
            check(game.constructionBuilderId(site)==worker,"Builder returns to the same unfinished prefab");
            const auto interruptedHp=game.objectHitPoints(site);
            for (int i=0;i<320 && game.objectHitPoints(site)==interruptedHp;++i) game.update(.05f,{});
            check(game.objectHitPoints(site)>interruptedHp,"Builder contributes construction work again");
        }
    }
    std::puts("PASS: scout raids on idle, gathering, building, repairing and sheltered workers before and after combat upgrades");
}

static void workerShelterApproachChecks(swgb::Assets &assets) {
    for (bool moving : {false,true}) for (bool upgraded : {false,true}) {
        swgb::Scenario scene;
        scene.map.width=scene.map.height=40;
        scene.map.tiles.resize(40*40);
        scene.playerSlotCount=2;
        scene.nextUnitId=1;
        for (size_t p=0; p<2; ++p) {
            scene.players[p].active=scene.players[p].human=true;
            scene.civilizations[p]=scene.players[p].civilization=1;
            scene.players[p].diplomacy.fill(3);
            scene.players[p].diplomacy[p+1]=0;
        }
        swgb::Game game(assets);std::string error;
        check(game.initScenario(scene,&error),error.c_str());
        if (upgraded) check(game.researchTechnologyForTesting(2,63),"Apply enemy scout attack upgrade");
        const auto center=game.spawnObjectForTesting(1,109,1,25,20);
        const auto worker=game.spawnObjectForTesting(1,83,1,15,20);
        const auto scout=game.spawnObjectForTesting(1,550,2,13,20);
        const auto tree=game.spawnObjectForTesting(0,349,0,12,23);
        game.setAttackModeForTesting(scout,3);
        game.setClassicHud(true);
        game.setKeyboardMouseControls(true);
        game.update(0,{});
        check(game.issueGatherForTesting(worker,tree),"Assign a tree before ringing the town bell");
        check(game.selectObjectForTesting(center),"Select the Command Center");
        auto bell=[&] {
            swgb::InputState click;
            click.pointerX=click.boxStartX=108*1.2f;click.pointerY=click.boxStartY=340+146*1.2f;
            click.pointerPressed=click.pointerHeld=true;game.update(0,click);
            click.pointerPressed=click.pointerHeld=false;click.selectPressed=true;game.update(0,click);
        };
        bell();
        check(game.alarmActiveForTesting(center) && !game.aiGatherTargetForTesting(worker),"The bell replaces tree work with a shelter order");
        const auto start=game.objectPosition(worker);
        if (moving) {
            for (int i=0;i<120 && game.objectPosition(worker)==start;++i) game.update(.05f,{});
            check(game.objectPosition(worker)!=start && game.garrisonContainerForTesting(worker)<0,"The recalled worker has started walking");
        }
        check(game.damageObjectForTesting(worker,1,scout),"Scout attacks the worker on the way to shelter");
        if (!moving && !upgraded) visitWorkerHitOwner(game,worker);
        else game.update(0,{});
        check((game.attackTargetForTesting(worker)==scout)==(!moving && !upgraded),"Only the stationary worker counterattacks the base scout");
        check((game.pointMovementStatusForTesting(worker)>=0)==(!moving && upgraded),"Only the stationary worker flees from an upgraded scout");
        if (!moving && !upgraded) check(game.damageObjectForTesting(scout,10000),"End the worker's counterattack");
        for (int i=0;i<600 && game.garrisonContainerForTesting(worker)<0;++i) game.update(.05f,{});
        check(game.garrisonContainerForTesting(worker)==int32_t(center),"The recalled worker boards its original shelter");
        bell();
        check(game.garrisonContainerForTesting(worker)<0 && game.aiGatherTargetForTesting(worker)==tree,
              "Releasing the alarm restores the tree assignment even after an interrupted shelter order");
    }
    std::puts("PASS: under-fire town bell recall before and after the worker starts moving");
}

static void troopWorkerHitOrderChecks(swgb::Assets &assets) {
    enum Order { idle, march, completed };
    for (int troop : {448,329}) for (bool human : {true,false}) for (Order order : {idle,march,completed}) {
        swgb::Scenario scene;
        scene.map.width=scene.map.height=40;
        scene.map.tiles.resize(40*40);
        scene.playerSlotCount=2;
        scene.nextUnitId=1;
        for (size_t p=0; p<2; ++p) {
            scene.players[p].active=true;
            scene.players[p].human=p==1 || human;
            scene.civilizations[p]=scene.players[p].civilization=1;
            scene.players[p].diplomacy.fill(3);
            scene.players[p].diplomacy[p+1]=0;
        }
        swgb::Game game(assets);std::string error;
        check(game.initScenario(scene,&error),error.c_str());
        const auto soldier=game.spawnObjectForTesting(1,troop,1,16,16);
        const auto worker=game.spawnObjectForTesting(1,83,2,15,16);
        game.setAttackModeForTesting(soldier,3);
        game.update(0,{});
        if (order!=idle) {
            if (human && order==march) {
                game.setKeyboardMouseControls(true);
                check(game.selectObjectForTesting(soldier),"Select the trooper for a normal move click");
                game.lookAt(28,16);
                swgb::InputState click;
                click.screenW=960;click.screenH=544;click.pointerX=480;click.pointerY=250;click.commandPressed=true;
                game.update(.05f,click);
                check(game.pointMovementStatusForTesting(soldier)>=0,"The right-click entered an ordinary movement order");
            } else {
                check(game.issuePointMoveForTesting(soldier,order==completed?17:28,16),"Give the trooper an independent point order");
            }
            if (order==completed) {
                for (int i=0;i<240 && game.pointMovementStatusForTesting(soldier)>=0;++i) game.update(.05f,{});
                check(game.pointMovementStatusForTesting(soldier)<0,"Independent move retired before the control hit");
                const auto at=game.objectPosition(soldier);
                game.moveObjectForTesting(worker,at[0]-1.f,at[1]);
            }
        }
        check(game.issueAttackForTesting(worker,soldier),"Worker directs an attack against the trooper");
        game.setAttackModeForTesting(soldier,0);
        const auto goal=game.pointMovementDestinationForTesting(soldier);
        check(game.damageObjectForTesting(soldier,1,worker),"Resolve the worker's hit against the trooper");
        game.update(.075f,{});
        const bool retaliates=!human || order!=march;
        check((game.attackTargetForTesting(soldier)==worker)==retaliates,"Idle troops answer the worker while a human's active point order takes precedence");
        if (!retaliates) {
            check(game.pointMovementStatusForTesting(soldier)>=0 && game.pointMovementDestinationForTesting(soldier)==goal,
                  "A worker hit preserves the trooper's original movement destination");
        }
    }
    std::puts("PASS: human and computer foot and elite mounted trooper orders when attacked by a worker");
}

[[gnu::noinline]] static void workerHitChecks(swgb::Assets &assets) {
    criticalGarrisonChecks(assets);
    huntedAnimalWeaponChecks(assets);
    occupiedAttackTargetChecks(assets);
    workerGaiaHitChecks(assets);
    workerMeleeOrderChecks(assets);
    workerScoutRaidChecks(assets);
    workerShelterApproachChecks(assets);
    troopWorkerHitOrderChecks(assets);
    enum Case { idle, gathering, explicitAttack, superseded, workerAttacker, trooperRaid, mountedRaid };
    for (bool human : {false,true}) for (Case order : {idle,gathering,explicitAttack,superseded,workerAttacker,trooperRaid,mountedRaid}) {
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
        // Stock Imperial foot trooper (448), elite mounted trooper (329), or worker.
        const int unit=order==workerAttacker ? 83 : order==mountedRaid ? 329 : 448;
        const bool combatRaid=order==trooperRaid || order==mountedRaid;
        const auto attacker=game->spawnObjectForTesting(1,unit,2,22,20);
        const auto other=game->spawnObjectForTesting(1,448,2,25,17);
        const auto tree=game->spawnObjectForTesting(0,349,0,25,25);
        check(worker && attacker && other && tree,"Create trooper raid fixture");
        game->setAttackModeForTesting(attacker,3);
        game->setAttackModeForTesting(other,3);
        game->update(0,{});
        if (order==gathering) check(game->issueGatherForTesting(worker,tree),"Order worker to gather");
        if (order==explicitAttack) check(game->issueAttackForTesting(worker,other),"Order worker to attack a different trooper");
        const auto retaliations=game->combatStats().retaliationOrders;
        if (combatRaid) {
            const float hp=game->objectHitPoints(worker);
            check(game->issueAttackForTesting(attacker,worker),"Trooper targets the worker in combat");
            for (int i=0;i<600 && game->objectHitPoints(worker)==hp;++i) game->update(1.f/30,{});
            check(game->objectHitPoints(worker)<hp,"Trooper deals damage through normal combat");
            check(game->stopUnitForTesting(attacker),"Stop additional shots");
        } else {
            check(game->damageObjectForTesting(worker,1,attacker),"Trooper hits worker");
        }
        if (order==superseded) check(game->issuePointMoveForTesting(worker,30,30),"New move replaces pending hit response");
        if (human && order!=explicitAttack && order!=superseded && order!=gathering) visitWorkerHitOwner(*game,worker);
        else game->update(0,{});
        check(game->combatStats().retaliationOrders==retaliations,"Worker does not issue generic retaliation");
        check(game->attackTargetForTesting(worker)==(order==explicitAttack ? other : 0),"Explicit worker attack survives the hit");
        if (order==superseded) {
            check(game->pointMovementDestinationForTesting(worker)==std::array<float,2>{30,30},
                  "New move survives the pending worker response");
        } else if (human && order!=explicitAttack) {
            const auto goal=game->pointMovementDestinationForTesting(worker);
            check(game->pointMovementStatusForTesting(worker)>=0 && goal[0]>25 &&
                  (combatRaid || goal[1]==20),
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
