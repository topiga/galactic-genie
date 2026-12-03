// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

static void trooperWindupChecks(swgb::Assets &assets) {
    using namespace swgb;
    constexpr int infantry[]{448,452,460,454,315,462,1556,1560};
    constexpr int scouts[]{550,552,556,554,258,558,927,932};
    constexpr float x=17.f,y=18.f,dt=.01f;
    for (int civ=1;civ<=8;++civ) for (const auto *family : {infantry,scouts}) for (bool human : {false,true}) {
        const int unit=family[civ-1];
        const auto &master=assets.dat().civs[civ].units[unit];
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
        const float reach=master.maxRange+master.collisionSize[0]+assets.dat().civs[1].units[83].collisionSize[0];
        const auto shooter=game.spawnObjectForTesting(civ,unit,1,x,y);
        const auto worker=game.spawnObjectForTesting(1,83,2,x+reach-.025f,y);
        game.setAttackModeForTesting(shooter,0);
        game.setAttackModeForTesting(worker,3);
        check(game.issueAttackForTesting(shooter,worker),"Order the ranged trooper to attack the worker");
        for (int tick=0;tick<200 && !game.attackShotPendingForTesting(shooter);++tick) game.update(dt,{});
        check(game.attackShotPendingForTesting(shooter),"The ranged attack has entered weapon windup");
        check(game.issuePointMoveForTesting(worker,30,y),"Order the targeted worker to run away");
        for (int tick=0;tick<120 && !game.projectilesLaunchedForTesting();++tick) game.update(dt,{});
        check(game.targetVisibleForTesting(1,worker) && game.objectPosition(worker)[0]-x>reach,
              "The fleeing worker is still visible outside weapon range");
        check(game.projectilesLaunchedForTesting()==1 && game.objectPosition(shooter)==std::array<float,2>{x,y},
              "The ranged trooper fires its committed shot in place before following the worker");
    }
    std::puts("PASS: all stock foot and mounted ranged troopers finish their shot at fleeing workers");
}
