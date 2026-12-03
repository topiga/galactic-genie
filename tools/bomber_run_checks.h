// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

static void bomberRunChecks(swgb::Assets &assets) {
    // Original 75 ms updates, counting the first release as update 1.
    struct Flight { int master,pursuit,secondBomb,thirdBomb; };
    constexpr Flight flights[][8]{
        {{762,2,108,215}, {764,14,108,215}, {769,2,108,215}, {766,2,108,215},
         {127,2,108,215}, {771,2,108,215}, {1523,107,107,214}, {1524,2,108,215}},
        {{783,2,102,203}, {785,14,102,203}, {789,2,102,203}, {787,2,102,203},
         {160,2,102,203}, {791,2,102,203}, {1527,2,102,203}, {1528,2,102,203}},
        {{733,2,95,189}, {735,14,95,189}, {748,2,95,189}, {745,2,95,189},
         {108,2,95,189}, {750,2,95,189}, {1517,94,94,188}, {1518,2,95,189}},
    };
    enum class Encounter { Escape, Shelter, Stationary };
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
    for (const auto &tier:flights) for (int civ=1;civ<=8;++civ)
    for (auto encounter:{Encounter::Escape,Encounter::Shelter,Encounter::Stationary}) {
        const auto &flight=tier[civ-1];
        const bool shelter=encounter==Encounter::Shelter;
        scene.players[0].civilization=scene.civilizations[0]=civ;
        check(game.initScenario(scene,&err),err.c_str());
        const auto bomber=game.spawnObjectForTesting(civ,flight.master,1,16,18);
        const auto target=game.spawnObjectForTesting(1,encounter==Encounter::Stationary?115:83,2,21.5f,18);
        const auto observer=game.spawnObjectForTesting(civ,83,1,29,18);
        for (auto id:{bomber,target,observer}) game.setAttackModeForTesting(id,3);
        const auto center=shelter ? game.spawnObjectForTesting(1,109,2,30,18) : 0;
        game.update(.075f,{});
        check(game.issueAttackForTesting(bomber,target),"Order the bomber to intercept the ground target");
        for (int tick=0;tick<100 && !game.attackShotPendingForTesting(bomber);++tick) game.update(.075f,{});
        check(game.attackShotPendingForTesting(bomber),"The bomber finishes its approach and begins its firing action");
        game.update(.075f,{});
        check(game.projectilesLaunchedForTesting()==1,"The first bombing update releases its payload");
        if (encounter==Encounter::Stationary) {
            for (int tick=2;tick<=flight.thirdBomb;++tick) {
                game.update(.075f,{});
                const size_t count=tick<flight.secondBomb ? 1 : tick<flight.thirdBomb ? 2 : 3;
                check(game.projectilesLaunchedForTesting()==count,
                      "Hovering over a stationary Jedi Master releases each bomb on its original update");
            }
            continue;
        }
        const auto releasePosition=game.objectPosition(bomber);
        const float releaseHeading=game.objectFacing(bomber);
        game.moveObjectForTesting(target,28,shelter?18:21);
        if (shelter) {
            check(game.garrisonForTesting(target,center),"The fleeing worker can enter its Command Center");
            for (int tick=0;tick<8 && game.garrisonContainerForTesting(target)<0;++tick) game.update(.075f,{});
            check(game.garrisonContainerForTesting(target)==int(center),"The worker boards after the bomb release");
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
                  game.attackTargetForTesting(bomber)==target,
                  "The bomber holds its release position and keeps the exposed worker targeted");
        }
        check(pursuit==flight.pursuit,
              "The bomber resumes pursuit on the original update for its attack graphic and reload");
        game.moveObjectForTesting(target,releasePosition[0]+.9f,releasePosition[1]+.5f);
        const auto &master=assets.dat().civs[civ].units[flight.master];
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
    std::puts("PASS: original bomber pursuit, repeated releases and shelter timing for all 24 stock variants");
}
