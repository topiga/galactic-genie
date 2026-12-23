// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
static void blockedHeadingChecks(swgb::Assets &assets) {
    // At a bend an idle trooper pushes the mover sideways toward a prefab.
    // The replacement route has the same next waypoint as the blocked route.
    swgb::Scenario scene;
    scene.map.width=scene.map.height=144;
    scene.map.tiles.resize(144*144);
    scene.nextUnitId=1;
    scene.playerSlotCount=1;
    scene.civilizations.fill(1);
    scene.players[0].active=scene.players[0].human=true;
    scene.players[0].civilization=1;
    const auto run=[&](float peerX,bool boarding) {
        swgb::Game game(assets);
        std::string error;
        check(game.initScenario(scene,&error),error.c_str());
        const auto ship=boarding ? game.spawnObjectForTesting(1,838,1,24.5f,130.5f) : 0;
        const auto worker=game.spawnObjectForTesting(1,83,1,22.7471f,113.7355f);
        const auto prefab=game.spawnObjectForTesting(1,70,1,23,115);
        const auto bush=game.spawnObjectForTesting(0,59,0,25.5f,113.5f);
        const auto peer=game.spawnObjectForTesting(1,282,1,peerX,113.5f);
        check(worker && prefab && bush && peer,"Place a narrow exit beside an idle trooper");
        game.update(0,{});
        if (boarding) {
            check(ship && game.garrisonForTesting(worker,ship),"Order the worker to board across the bend");
            // Let the passenger start its approach before restoring the obstructed leg.
            for (int i=0;i<4;++i) game.update(.075f,{});
        } else {
            check(game.issuePointMoveForTesting(worker,24.5f,128.5f),"Start a point order past the bend");
        }
        check(game.restoreMovementRouteForTesting(worker,24.5f,128.5f,{{24.5f,113.5f},{24.5f,128.5f}}),
              "Install the route through the occupied corner");
        for (int i=0;i<(boarding ? 450 : 320);++i) game.update(.075f,{});
        if (boarding) {
            check(game.garrisonContainerForTesting(worker)==int(ship),
                  "A passenger sheds the blocked sidestep and boards the transport");
        } else {
            const auto end=game.objectPosition(worker);
            check(std::hypot(end[0]-24.5f,end[1]-128.5f)<.25f,
                  "A point replan leaves the blocked sidestep behind and reaches the destination");
        }
    };
    for (float peerX : {24.492f,24.508f}) run(peerX,false);
    for (int y=0;y<144;++y) for (int x=0;x<=15;++x)
        scene.map.tiles[y*144+x].terrain=x<15 ? 1 : 2;
    for (float peerX : {24.492f,24.508f}) run(peerX,true);
}

static void movementProgressGameplayChecks(swgb::Assets &assets) {
    blockedHeadingChecks(assets);
    swgb::Scenario scenario;scenario.map.width=scenario.map.height=64;
    scenario.map.tiles.resize(64*64);scenario.nextUnitId=1;
    scenario.playerSlotCount=1;scenario.civilizations.fill(1);
    scenario.players[0].active=true;scenario.players[0].human=true;scenario.players[0].civilization=1;
    swgb::Game game(assets);std::string error;
    check(game.initScenario(scenario,&error),error.c_str());
    {
        const auto mech=game.spawnObjectForTesting(1,489,1,16,16);
        check(mech && game.issuePointMoveForTesting(mech,31,16),"Order the mech into a temporary crowd");
        std::array<uint32_t,12> crowd{};
        for (size_t i=0;i<crowd.size();++i) {
            const float angle=6.2831853f*i/crowd.size();
            crowd[i]=game.spawnObjectForTesting(0,83,0,16+std::cos(angle),16+std::sin(angle));
            check(crowd[i]!=0,"Create stationary blockers");
        }
        // Four failed path retries belong to the first destination. The next
        // order must survive another two seconds of congestion before release.
        for (int i=0;i<130;++i) game.update(.075f,{});
        check(game.issuePointMoveForTesting(mech,34,16),"Redirect blocked mech");
        for (int i=0;i<35;++i) game.update(.075f,{});
        for (size_t i=0;i<crowd.size();++i)
            check(game.moveObjectForTesting(crowd[i],3.f+i,3.f),"Clear the crowd");
        for (int i=0;i<400;++i) game.update(.075f,{});
        const auto end=game.objectPosition(mech);
        check(std::hypot(end[0]-34,end[1]-16)<.5f,"A new destination has its own path retry budget");
    }
    check(game.initScenario(scenario,&error),error.c_str());
    const auto worker=game.spawnObjectForTesting(1,83,1,20,20);
    const auto first=game.spawnObjectForTesting(0,102,0,40,20);
    const auto second=game.spawnObjectForTesting(0,102,0,30,32);
    check(worker && first && second,"Worker route-progress fixtures");
    game.update(0,{});
    check(game.issueGatherForTesting(worker,first),"Start a work approach without formation-order setup");
    // Gather orders attach their work approach during the owner update, not
    // while accepting the command. Zero-time passes isolate route setup from motion.
    for(int i=0;i<4 && game.movementProgressForTesting(worker)[0]==0;++i)game.update(0,{});
    const auto initial=game.movementProgressForTesting(worker);
    check(initial[0]>15 && initial[1]==0,"New work route initializes a nonzero distance baseline and clears stale stall time");
    const auto start=game.objectPosition(worker);
    game.updatePaused(2,{});
    check(game.objectPosition(worker)==start && game.movementProgressForTesting(worker)==initial,
          "Pause leaves movement progress clocks unchanged");
    for(int i=0;i<100;++i)game.update(.05f,{});
    const auto walking=game.movementProgressForTesting(worker);
    check(game.objectPosition(worker)!=start && walking[0]<initial[0]-1 && walking[1]<.25f,
          "A worker making real progress does not accumulate false stall time");
    check(game.issueGatherForTesting(worker,second),"Retarget the worker to a different resource");
    for(int i=0;i<4 && game.movementProgressForTesting(worker)[0]==walking[0];++i)game.update(0,{});
    const auto retargeted=game.movementProgressForTesting(worker);
    check(retargeted[0]>5 && retargeted[1]==0,"A replacement work route establishes its own progress baseline");
    for(int i=0;i<40;++i)game.update(.05f,{});
    const auto resumed=game.movementProgressForTesting(worker);
    check(resumed[0]<retargeted[0] && resumed[1]<.25f,"Retargeted work continues tracking actual progress");

    const auto scout = game.spawnObjectForTesting(1, 550, 1, 12, 12);
    check(scout && game.issuePointMoveForTesting(scout, 20, 12), "Start mounted scout walking");
    game.update(.075f,{});
    game.setAmbientRandomForTesting(29225);
    uint32_t expected = 29225;
    swgb::genieRandomDraw(expected);
    swgb::genieRandomDraw(expected);
    check(game.stopUnitForTesting(scout) && game.legacyRandomForTesting() == expected,
          "Stopping a walking scout initializes both standing sprite phases");
    check(game.stopUnitForTesting(scout) && game.legacyRandomForTesting() == expected,
          "Stopping the idle scout preserves the standing sprite");
}
