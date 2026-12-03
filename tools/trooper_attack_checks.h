// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

static constexpr int rangedFootTroopers[]{448,452,460,454,315,462,1556,1560};
static constexpr int rangedMountedScouts[]{550,552,556,554,258,558,927,932};

static void trooperWindupChecks(swgb::Assets &assets) {
    using namespace swgb;
    constexpr int padawans[]{180,183,232,204,52,239,647,652};
    constexpr int mountedMelee[]{359,361,376,370,289,378,1043,1047};
    constexpr float x=17.f,y=18.f,dt=.01f;
    for (int civ=1;civ<=8;++civ) for (const auto *family : {rangedFootTroopers,rangedMountedScouts,padawans,mountedMelee}) for (bool human : {false,true}) {
        const int unit=family[civ-1];
        const auto &master=assets.dat().civs[civ].units[unit];
        const bool melee=master.projectileUnitId<0;
        Scenario scene;
        scene.map.width=scene.map.height=40;
        scene.map.tiles.resize(1600);
        scene.nextUnitId=1;
        scene.playerSlotCount=2;
        for (int i=0;i<2;++i) {
            auto &slot=scene.players[i];
            slot.active=true;
            slot.human=i || human;
            scene.civilizations[i]=slot.civilization=i ? 1 : civ;
            slot.diplomacy.fill(3);
            slot.diplomacy[i+1]=0;
        }
        Game game(assets);
        std::string err;
        check(game.initScenario(scene,&err),err.c_str());
        game.seedLegacyRandomForTesting(1);
        const float reach=(melee ? .5f : master.maxRange)+master.collisionSize[0]+assets.dat().civs[1].units[83].collisionSize[0];
        const auto shooter=game.spawnObjectForTesting(civ,unit,1,x,y);
        const auto worker=game.spawnObjectForTesting(1,83,2,x+reach-.025f,y);
        game.setAttackModeForTesting(shooter,melee ? (human ? 3 : 1) : 0);
        game.setAttackModeForTesting(worker,3);
        check(game.issueAttackForTesting(shooter,worker),"Order the unit to attack the worker");
        for (int tick=0;tick<200 && !game.attackShotPendingForTesting(shooter);++tick) game.update(dt,{});
        check(game.attackShotPendingForTesting(shooter),"The attack has entered weapon windup");
        check(game.issuePointMoveForTesting(worker,30,y),"Order the targeted worker to run away");
        const float workerHp=game.objectHitPoints(worker);
        const auto released=[&] {
            return melee ? game.objectHitPoints(worker)<workerHp : game.projectilesLaunchedForTesting()==1;
        };
        for (int tick=0;tick<120 && !released();++tick) game.update(dt,{});
        check(game.targetVisibleForTesting(1,worker) && game.objectPosition(worker)[0]-x>reach,
              "The fleeing worker is still visible outside weapon range");
        check(released() && game.objectPosition(shooter)==std::array<float,2>{x,y},
              melee ? "The melee fighter completes its swing before pursuing the worker" :
                      "The ranged trooper fires its committed shot before pursuing the worker");
    }
    std::puts("PASS: stock ranged and melee fighters complete their committed attacks at fleeing workers");
}

static void trooperShelterChecks(swgb::Assets &assets) {
    using namespace swgb;
    constexpr float dt=.025f;
    for (int civ=1;civ<=8;++civ) for (const auto *family : {rangedFootTroopers,rangedMountedScouts}) {
        Scenario scene;
        scene.map.width=scene.map.height=40;
        scene.map.tiles.resize(1600);
        scene.nextUnitId=1;
        scene.playerSlotCount=3;
        for (int i=0;i<3;++i) {
            auto &slot=scene.players[i];
            slot.active=true;
            slot.human=i!=0;
            scene.civilizations[i]=slot.civilization=i ? 1 : civ;
            slot.diplomacy.fill(0);
        }
        scene.players[0].diplomacy[2]=scene.players[1].diplomacy[1]=3;
        Game game(assets);
        std::string err;
        check(game.initScenario(scene,&err),err.c_str());
        game.seedLegacyRandomForTesting(1);
        const auto shooter=game.spawnObjectForTesting(civ,family[civ-1],1,16,18);
        const auto center=game.spawnObjectForTesting(1,109,3,21,18);
        const auto worker=game.spawnObjectForTesting(1,83,2,18.3f,18);
        game.setAttackModeForTesting(shooter,0);
        game.setAttackModeForTesting(worker,3);
        check(game.issueAttackForTesting(shooter,worker),"Order the computer trooper to attack the worker");
        for (int tick=0;tick<200 && !game.attackShotPendingForTesting(shooter);++tick) game.update(dt,{});
        check(game.attackShotPendingForTesting(shooter),"The computer trooper is engaging the target");
        const auto next=game.spawnObjectForTesting(1,83,2,18.15f,17);
        game.setAttackModeForTesting(next,3);
        const auto board=[&](uint32_t passenger) {
            check(game.garrisonForTesting(passenger,center),"Order the targeted worker into the allied Command Center");
            for (int tick=0;tick<180 && game.garrisonContainerForTesting(passenger)<0;++tick) game.update(dt,{});
            check(game.garrisonContainerForTesting(passenger)==int(center),"The targeted worker boards the allied shelter");
            if (game.attackTargetForTesting(shooter)==passenger) game.update(dt,{});
            check(!game.objectTaskReferencesForTesting(passenger),"The computer releases its attack reference to the sheltered worker");
        };
        board(worker);
        check(game.attackTargetForTesting(shooter)==next,
              "The computer trooper immediately selects the other exposed worker");
        const auto retryPoint=game.objectPosition(next);
        board(next);
        check(!game.attackTargetForTesting(shooter) && game.pointMovementStatusForTesting(shooter)<0 &&
              game.moveAnchorForTesting(shooter)==retryPoint,
              "The replacement preserves the computer's attack order and retries its ordered point when the next worker boards");
    }
    std::puts("PASS: computer foot and mounted ranged troopers retarget as workers take shelter");
}
