// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

static void bomberRunChecks(swgb::Assets &assets) {
    constexpr int bombers[][8]{
        {762,764,769,766,127,771,1523,1524},
        {783,785,789,787,160,791,1527,1528},
        {733,735,748,745,108,750,1517,1518}
    };
    constexpr int pursuitUpdate[][8]{
        {2,14,2,2,2,2,107,2},
        {2,14,2,2,2,2,2,2},
        {2,14,2,2,2,2,94,2}
    };
    swgb::Scenario scene;
    scene.map.width=scene.map.height=48;
    scene.map.tiles.resize(48*48);
    scene.nextUnitId=1;
    scene.playerSlotCount=2;
    for (int i=0;i<2;++i) {
        auto &player=scene.players[i];
        player.active=player.human=true;
        player.diplomacy.fill(3);
        player.diplomacy[i+1]=0;
    }
    scene.players[1].civilization=scene.civilizations[1]=1;
    swgb::Game game(assets);
    std::string err;
    for (int tier=0;tier<3;++tier) for (int civ=1;civ<=8;++civ) for (bool shelter:{false,true}) {
        scene.players[0].civilization=scene.civilizations[0]=civ;
        check(game.initScenario(scene,&err),err.c_str());
        const auto bomber=game.spawnObjectForTesting(civ,bombers[tier][civ-1],1,16,18);
        const auto worker=game.spawnObjectForTesting(1,83,2,21.5f,18);
        const auto observer=game.spawnObjectForTesting(civ,83,1,29,18);
        for (auto id:{bomber,worker,observer}) game.setAttackModeForTesting(id,3);
        const auto center=shelter ? game.spawnObjectForTesting(1,109,2,30,18) : 0;
        game.update(.075f,{});
        check(game.issueAttackForTesting(bomber,worker),"Order the bomber to intercept the worker");
        for (int tick=0;tick<100 && !game.attackShotPendingForTesting(bomber);++tick) game.update(.075f,{});
        check(game.attackShotPendingForTesting(bomber),"The bomber finishes its approach and begins its firing action");
        game.update(.075f,{});
        check(game.projectilesLaunchedForTesting()==1,"The first bombing update releases its payload");
        const auto releasePosition=game.objectPosition(bomber);
        const float releaseHeading=game.objectFacing(bomber);
        game.moveObjectForTesting(worker,28,shelter?18:21);
        if (shelter) {
            check(game.garrisonForTesting(worker,center),"The fleeing worker can enter its Command Center");
            for (int tick=0;tick<8 && game.garrisonContainerForTesting(worker)<0;++tick) game.update(.075f,{});
            check(game.garrisonContainerForTesting(worker)==int(center),"The worker boards after the bomb release");
            game.update(.075f,{});
            check(!game.attackTargetForTesting(bomber) &&
                  game.pointMovementDestinationForTesting(bomber)==std::array<float,2>{30,18},
                  "The bomber releases a sheltered worker before waiting on its attack animation");
            continue;
        }
        int pursuit=0;
        for (int tick=2;tick<=115;++tick) {
            game.update(.075f,{});
            const auto orders=game.movingObjects();
            const auto leg=std::find_if(orders.begin(),orders.end(),[&](const auto &o){return o.spawnId==bomber;});
            if (leg!=orders.end()) {
                check(leg->targetX==28.f && leg->targetY==21.f,
                      "The next approach turns toward the fleeing worker");
                pursuit=tick;break;
            }
            check(game.objectPosition(bomber)==releasePosition && game.objectFacing(bomber)==releaseHeading &&
                  game.attackTargetForTesting(bomber)==worker,
                  "The bomber holds its release position and keeps the exposed worker targeted");
        }
        check(pursuit==pursuitUpdate[tier][civ-1],
              "The bomber resumes pursuit on the original update for its attack graphic and reload");
        game.moveObjectForTesting(worker,releasePosition[0]+.9f,releasePosition[1]+.5f);
        const auto &master=assets.dat().civs[civ].units[bombers[tier][civ-1]];
        const int reloadTicks=int(std::ceil(master.reloadTime/.075f));
        const int remaining=pursuit>=reloadTicks ? reloadTicks : reloadTicks-pursuit;
        int ticksToSecond=0;
        while (game.projectilesLaunchedForTesting()==1 && ticksToSecond<reloadTicks+8) {
            game.update(.075f,{});
            ++ticksToSecond;
        }
        check(game.projectilesLaunchedForTesting()==2 && ticksToSecond>=remaining,
              "The next bomb waits for the reload carried into the renewed pursuit");
    }
    std::puts("PASS: original bomber follow-through, pursuit and shelter timing for all 24 stock variants");
}
