// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

static void workerFirstHitStanceChecks(swgb::Assets &assets) {
    using namespace swgb;
    constexpr int troopers[]{448,452,460,454,315,462,1556,1560};
    for (int civilization=1;civilization<=8;++civilization)
        for (const bool gathering : {false,true})
            for (int stance=0;stance<4;++stance) {
                Scenario field;
                field.map.width=field.map.height=40;
                field.map.tiles.resize(1600);
                field.nextUnitId=100;
                field.playerSlotCount=field.enabledPlayerCount=2;
                for (int player=0;player<2;++player) {
                    auto &owner=field.players[player];
                    owner.active=owner.human=true;
                    field.civilizations[player]=owner.civilization=civilization;
                    owner.diplomacy.fill(3);
                    owner.diplomacy[player+1]=0;
                }
                Game game(assets);
                std::string error;
                check(game.initScenario(field,&error),error.c_str());
                const auto worker=game.spawnObjectForTesting(civilization,gathering ? 156 : 83,1,20,20);
                const auto trooper=game.spawnObjectForTesting(civilization,troopers[civilization-1],2,18,20);
                const auto tree=gathering ? game.spawnObjectForTesting(0,349,0,20.5f,20) : 0;
                game.setAttackModeForTesting(worker,stance);
                game.setAttackModeForTesting(trooper,3);
                if (gathering)
                    check(game.issueGatherForTesting(worker,tree),"The worker begins an ordinary tree order");
                const float health=game.objectHitPoints(worker);
                const auto advance=[&] {game.update(.025f,{});};
                check(game.issueAttackForTesting(trooper,worker),"A stock trooper attacks the worker");
                for (int tick=0;tick<120 && game.objectHitPoints(worker)==health;++tick) advance();
                check(game.objectHitPoints(worker)<health && game.projectilesLaunchedForTesting()==1,
                      "The worker takes damage from one projectile");
                const auto position=game.objectPosition(worker);
                for (int tick=0;tick<8;++tick) advance();
                check(game.projectilesLaunchedForTesting()==1,"The reaction completes before any second shot");
                if (stance<2) {
                    check(game.pointMovementStatusForTesting(worker)>=0 &&
                          game.pointMovementDestinationForTesting(worker)[0]>position[0]+1.f,
                          "Aggressive and Defensive workers flee from their first hit");
                } else {
                    check(game.pointMovementStatusForTesting(worker)<0 && game.objectPosition(worker)==position,
                          "Stand Ground and Passive workers hold position after a first hit");
                    if (gathering)
                        check(game.objectGatheringTarget(worker,tree),"A stationary worker keeps the same gathering site");
                }
            }
}

static void workerCounterAndMoveOnHitChecks(swgb::Assets &assets) {
    using namespace swgb;
    const auto initialize=[](Game &game,int civ) {
        Scenario scene;
        scene.map.width=scene.map.height=40;
        scene.map.tiles.resize(1600);
        scene.nextUnitId=100;
        scene.playerSlotCount=scene.enabledPlayerCount=2;
        for (int i=0;i<2;++i) {
            auto &owner=scene.players[i];
            owner.active=owner.human=true;
            scene.civilizations[i]=owner.civilization=civ;
            owner.diplomacy[i?1:2]=3;
        }
        std::string error;
        check(game.initScenario(scene,&error),error.c_str());
    };
    constexpr int mounted[]{550,552,556,554,258,558,927,932};
    for (int civ=1;civ<=8;++civ) for (int stance=0;stance<4;++stance) {
        Game game(assets);
        initialize(game,civ);
        const auto worker=game.spawnObjectForTesting(civ,83,1,20,17);
        const auto scout=game.spawnObjectForTesting(civ,mounted[civ-1],2,20,20);
        game.setAttackModeForTesting(scout,3);
        game.setAttackModeForTesting(worker,stance);
        const auto start=game.objectPosition(worker);
        const auto hp=game.objectHitPoints(worker);
        check(game.issueAttackForTesting(scout,worker),"Order the mounted scout to fire at the worker");
        int visit=0;
        auto step=[&] { game.update(.075f,{}); ++visit; };
        while (visit<24 && game.objectHitPoints(worker)==hp) step();
        check(game.objectHitPoints(worker)<hp && game.projectilesLaunchedForTesting()==1,
              "An ordinary mounted projectile hits the worker once");
        const float afterHit=game.objectHitPoints(worker);
        // Gaia, worker owner, shooter owner. The first hit queues a message for the next worker poll.
        do {
            check(game.objectHitPoints(worker)==afterHit && !game.attackTargetForTesting(worker),
                  "The counter waits for the worker owner's visit");
            step();
        } while (visit%3!=2);
        // 55053d writes the restored combat master on the next owner visit,
        // even for a passive worker that will immediately drop its target.
        const float restored=float((double(afterHit)/hp+1.e-7f)*hp);
        check(game.objectHitPoints(worker)==restored && restored>afterHit,
              "A stationary worker restores its health ratio once on the counter order");
        step();
        check(game.objectPosition(worker)==start,"The counter plans its first leg before moving");
        step();
        check((game.objectPosition(worker)[1]>start[1])==(stance<2),
              "Only mobile counters step on the visit after planning");
        if (stance<2) {
            // Original 75 ms owner rotation, measured from the shooter's initial order.
            constexpr int release[]{35,44,38,38,38,38,38,38};
            const int retreat=civ==2 ? 36 : 30;
            while (visit<release[civ-1]) {
                check(game.attackTargetForTesting(worker)==scout,"The worker tracks the shooter until event 508");
                check((game.attackTargetForTesting(scout)==worker)==(visit<retreat),
                      "The mounted shooter rechecks minimum range on displacement during reload");
                step();
            }
            const auto stop=game.objectPosition(worker);
            step();
            check(!game.attackTargetForTesting(worker) && game.objectPosition(worker)==stop,
                  "The worker stops after the last scheduled step of the counter");
        } else {
            for (int i=0;i<7;++i) step();
            check(!game.attackTargetForTesting(worker) && game.objectPosition(worker)==start,
                  "A Stand Ground or Passive counter retires outside melee reach");
        }
        check(game.objectHitPoints(worker)==restored,"Pursuit does not reapply the health transfer");
    }
    for (int civ=1;civ<=8;++civ) for (int tech:{63,64}) for (int stance=0;stance<4;++stance) {
        Game game(assets);
        initialize(game,civ);
        check(game.researchTechnologyForTesting(2,tech),"Apply the scout attack or armour upgrade");
        const auto worker=game.spawnObjectForTesting(civ,83,1,20,17);
        const auto scout=game.spawnObjectForTesting(civ,mounted[civ-1],2,20,20);
        game.setAttackModeForTesting(scout,3);
        game.setAttackModeForTesting(worker,stance);
        const auto start=game.objectPosition(worker);
        const auto hp=game.objectHitPoints(worker);
        check(game.issueAttackForTesting(scout,worker),"Order the upgraded scout to fire");
        for (int i=0;i<24 && game.objectHitPoints(worker)==hp;++i) game.update(.075f,{});
        check(game.objectHitPoints(worker)<hp,"The upgraded scout lands a hit");
        for (int i=0;i<3 && game.selectedActorOwnerForTesting()!=1;++i) {
            game.update(.075f,{});
            check(game.tacticalMovementStateForTesting(worker)<0,"No escape order before the worker poll");
        }
        game.update(.075f,{});
        check(!game.attackTargetForTesting(worker) &&
              (game.tacticalMovementStateForTesting(worker)>=0)==(stance<2),
              "Only mobile workers escape an upgraded scout on their owner visit");
        const auto goal=game.pointMovementDestinationForTesting(worker);
        game.update(.075f,{});
        check(game.objectPosition(worker)==start,"Escape planning precedes the first step");
        for (int i=0;i<28;++i) game.update(.075f,{});
        const auto end=game.objectPosition(worker);
        check(stance<2 ? goal[1]<start[1] && std::abs(end[1]-goal[1])<.001f : end==start,
              "A fleeing worker takes the last fractional step to the escape point");
    }
    for (int stance=0;stance<4;++stance) {
        Game game(assets);
        initialize(game,4);
        const auto worker=game.spawnObjectForTesting(4,83,1,20,17);
        const auto trooper=game.spawnObjectForTesting(4,454,2,20,20);
        game.setAttackModeForTesting(trooper,3);
        game.setAttackModeForTesting(worker,stance);
        const auto hp=game.objectHitPoints(worker);
        check(game.issueAttackForTesting(trooper,worker),"Order the Naboo trooper to fire");
        for (int visit=1;visit<=4;++visit) game.update(.075f,{});
        check(game.objectHitPoints(worker)==hp && game.projectilesLaunchedForTesting()==1,
              "The bolt is airborne before the worker receives its move order");
        check(game.issuePointMoveForTesting(worker,21.5f,17.5f),"Give the worker a point move on the contact visit");
        const auto start=game.objectPosition(worker);
        game.update(.075f,{});
        check(game.objectHitPoints(worker)<hp && game.objectPosition(worker)==start,
              "The route is installed as the incoming shot lands");
        game.update(.075f,{});
        const auto firstStep=game.objectPosition(worker);
        check(firstStep[0]>start[0] && firstStep[1]>start[1],
              "An incoming hit preserves the route and the worker's first scheduled step");
        check(game.pointMovementDestinationForTesting(worker)==std::array<float,2>{21.5f,17.5f},
              "The worker retains the selected point destination");
    }
    std::puts("PASS: worker counterattack stance and point movement on projectile contact");
}

static void workerRaidFlightChecks(swgb::Assets &assets) {
    workerFirstHitStanceChecks(assets);
    workerCounterAndMoveOnHitChecks(assets);
    using namespace swgb;
    constexpr int troops[]{448,452,460,454,315,462,1556,1560};
    for (int civ=1;civ<=8;++civ) for (int role : {156,222}) for (bool release : {false,true}) {
        Scenario scene;
        scene.map.width=scene.map.height=40;
        scene.map.tiles.resize(1600);
        scene.playerSlotCount=2;
        scene.nextUnitId=100;
        for (int p=0;p<2;++p) {
            auto &owner=scene.players[p];
            owner.active=owner.human=true;
            owner.civilization=scene.civilizations[p]=civ;
            owner.diplomacy.fill(3);
            owner.diplomacy[p+1]=0;
        }
        Game game(assets);
        std::string error;
        check(game.initScenario(scene,&error),error.c_str());
        const auto worker=game.spawnObjectForTesting(civ,role,1,20,20);
        const auto neighbor=game.spawnObjectForTesting(civ,83,1,20,22);
        const auto site=game.spawnObjectForTesting(0,69,0,20,18.9f);
        const auto otherSite=game.spawnObjectForTesting(0,69,0,20,22.9f);
        const auto center=game.spawnObjectForTesting(civ,109,1,26,25);
        const auto first=game.spawnObjectForTesting(civ,troops[civ-1],2,17.1f,20);
        const auto second=game.spawnObjectForTesting(civ,troops[civ-1],2,20,17);
        check(worker && neighbor && site && otherSite && center && first && second,
              "Create two stock workers, a shelter, and two enemy troopers");
        for (auto object : {first,second,center}) game.setAttackModeForTesting(object,3);
        check(game.issueGatherForTesting(worker,site) && game.issueGatherForTesting(neighbor,otherSite),
              "Give both workers ordinary gathering orders");
        for (int i=0;i<180 && (game.objectCarriedAmount(worker)<.08f || game.objectCarriedAmount(neighbor)<.08f);++i)
            game.update(.025f,{});
        check(game.objectCarriedAmount(worker)>=.08f && game.objectCarriedAmount(neighbor)>=.08f,
              "Both workers collect resources before the raid");
        const auto start=game.objectPosition(worker);
        const float initialHP=game.objectHitPoints(worker);
        const auto waitForFlight=[&] {
            for (int i=0;i<160 && game.pointMovementStatusForTesting(worker)<0;++i) game.update(.025f,{});
            check(game.pointMovementStatusForTesting(worker)>=0 && !game.attackTargetForTesting(worker) &&
                  !game.objectGatheringTarget(worker,site) && game.objectGatheringTarget(neighbor,otherSite) &&
                  !game.garrisonedCount(center),"Only the struck worker abandons the gathering order and flees");
        };
        check(game.issueAttackForTesting(first,worker),"Order the first enemy trooper to fire");
        waitForFlight();
        check(game.objectHitPoints(worker)<initialHP && game.projectilesLaunchedForTesting()==1 &&
              game.pointMovementDestinationForTesting(worker)[0]>start[0]+1.f,
              "A stock projectile wounds the worker and sends it away from the shooter");
        check(game.moveObjectForTesting(first,10.5f,20),"Pull the first trooper back without changing its target");
        if (release)
            check(game.issuePointMoveForTesting(first,8,20),"Release the worker as the first trooper's attack target");
        for (int i=0;i<230 && !game.objectGatheringTarget(worker,site);++i) game.update(.025f,{});
        check(game.objectGatheringTarget(worker,site) && game.objectPosition(worker)[0]>start[0]+1.f &&
              game.projectilesLaunchedForTesting()==1 &&
              game.attackTargetForTesting(first)==(release ? 0 : worker),
              "The fleeing worker returns to the same job before the second trooper fires");
        const auto before=game.objectPosition(worker);
        check(game.moveObjectForTesting(second,before[0],before[1]-2.f) &&
              game.issueAttackForTesting(second,worker),
              "The other trooper fires from a different bearing");
        const float firstHP=game.objectHitPoints(worker);
        waitForFlight();
        check(game.objectHitPoints(worker)<firstHP && game.projectilesLaunchedForTesting()==2,
              "The second stock projectile wounds the worker");
        const auto position=game.objectPosition(worker);
        const auto latest=game.objectPosition(second);
        float dx=position[0]-latest[0],dy=position[1]-latest[1];
        if (!release) {
            const auto prior=game.objectPosition(first);
            dx+=position[0]-prior[0];
            dy+=position[1]-prior[1];
        }
        const float factor=1.6f/std::hypot(dx,dy);
        const auto goal=game.pointMovementDestinationForTesting(worker);
        check(std::hypot(goal[0]-position[0]-factor*dx,goal[1]-position[1]-factor*dy)<.08f,
              "The worker flees away from all remembered shooters unless an order released the earlier one");
        check(game.issuePointMoveForTesting(first,7,24) && game.issuePointMoveForTesting(second,14,9),
              "End the raid by moving both troopers away");
        const float remaining=game.objectResourceAmount(site);
        for (int i=0;i<350 && game.objectResourceAmount(site)==remaining;++i) game.update(.025f,{});
        check(game.objectGatheringTarget(worker,site) && game.objectResourceAmount(site)<remaining &&
              game.objectGatheringTarget(neighbor,otherSite) && !game.garrisonedCount(center),
              "The worker resumes extraction at its original site and its neighbor continues working");
    }
    std::puts("PASS: human worker flight uses retained stock soldier attackers across all civilizations");
}
