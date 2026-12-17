// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "../src/core/genie_movement_action.h"

static void runMovementActionChecks() {
    using swgb::GenieMovementStatus;
    swgb::GenieMovementAction head;
    // Original 409160/408220 -> 409800; retained movement-head-lifecycle v1.
    check(!head.present && !head.retire(), "Empty movement controller has no head to retire");
    head.begin(50.f, 60.f);
    check(head.present && head.status == GenieMovementStatus::Active &&
          head.destinationX == 50.f && head.destinationY == 60.f && !head.retire(),
          "Accepted point movement stays attached while active");
    head.complete();
    check(head.present && head.status == GenieMovementStatus::Completed &&
          head.destinationX == 50.f && head.destinationY == 60.f,
          "Already-completed movement retains its destination until controller retirement");
    head.begin(50.f, 60.f);
    check(head.present && head.status == GenieMovementStatus::Active && !head.retire(),
          "Same-destination command replaces the completed head with a fresh active head");
    head.fail();
    check(head.present && head.status == GenieMovementStatus::Failed && !head.retire(),
          "Failure does not implicitly destroy the movement head");
    head.begin(70.f, 80.f);
    check(head.status == GenieMovementStatus::Active &&
          head.destinationX == 70.f && head.destinationY == 80.f,
          "New accepted command replaces failed movement and its destination");
    head.complete();
    check(head.retire() && !head.present && head.destinationX == -1.f &&
          head.destinationY == -1.f && !head.retire(),
          "Controller retirement removes a completed head exactly once");
    head.begin(0.f, 0.f);
    check(head.present && head.destinationX == 0.f && head.destinationY == 0.f,
          "Map-edge destinations do not encode an empty movement controller");
    head.cancel();
    head.complete();
    head.fail();
    check(!head.present && !head.retire(),
          "Stop clears the head and later outcomes cannot resurrect it");
}

static void narrowPointMovementChecks(swgb::Assets &assets) {
    // Two walls three tiles apart and a 1.3-wide obstruction leave a
    // 0.85-wide passage on each side, offset from the tile centres.
    for (bool enclosed : {false,true}) for (int type : {231,174,315}) {
        swgb::Scenario scene;
        scene.map.width=scene.map.height=64;
        scene.map.tiles.resize(64*64);
        scene.nextUnitId=100;
        scene.playerSlotCount=2;
        scene.civilizations.fill(5);
        for (auto &p:scene.players) { p.civilization=5; p.human=true; }
        scene.players[0].active=scene.players[1].active=true;
        swgb::Game game(assets);
        std::string error;
        check(game.initScenario(scene,&error),error.c_str());
        const auto actor=game.spawnObjectForTesting(5,type,1,39.1269f,34.761f);
        check(actor && game.spawnObjectForTesting(5,1190,2,35.5f,34.5f),"Create a narrow passage");
        for (int x=31;x<43;++x)
            for (float y:{32.5f,36.5f})
                check(game.spawnObjectForTesting(5,117,2,x+.5f,y),"Place corridor walls");
        if (enclosed) {
            for (float x:{31.5f,42.5f})
                for (float y:{33.5f,34.5f,35.5f})
                    check(game.spawnObjectForTesting(5,117,2,x,y),"Close the outside detour");
        }
        game.setAttackModeForTesting(actor,3);
        check(game.issuePointMoveForTesting(actor,33,35),"Order an independent move past the obstruction");
        for (int tick=0;tick<200;++tick) {
            game.update(.075f,{});
            const auto p=game.objectPosition(actor);
            check(p[0]<40 && p[1]>33 && p[1]<36,"Stay inside the corridor instead of circling the walls");
        }
        const auto end=game.objectPosition(actor);
        check(game.pointMovementStatusForTesting(actor)<0,"Retire the narrow passage order");
        if (type==231)
            check(end[0]>35 && end[0]<37,"The full-width ram stops at the obstruction");
        else
            check(std::hypot(end[0]-33,end[1]-35)<.01f,"Smaller units pass the obstruction");
    }
}

static void narrowAttackMovementChecks(swgb::Assets &assets,int type,bool sealed) {
    swgb::Scenario scene;
    scene.map.width=scene.map.height=64;
    scene.map.tiles.resize(64*64);
    scene.nextUnitId=100;
    scene.playerSlotCount=2;
    scene.civilizations.fill(5);
    for (auto &p:scene.players) { p.civilization=5; p.human=true; }
    scene.players[0].active=scene.players[1].active=true;
    scene.players[0].diplomacy[2]=scene.players[1].diplomacy[1]=3;
    swgb::Game game(assets);
    std::string error;
    check(game.initScenario(scene,&error),error.c_str());
    const auto actor=game.spawnObjectForTesting(5,type,1,39.1269f,34.761f);
    for (float x:{30.5f,35.5f})
        check(game.spawnObjectForTesting(5,1190,2,x,34.5f),"Create two obstructions");
    for (int x=28;x<43;++x)
        for (float y:{32.5f,36.5f})
            check(game.spawnObjectForTesting(5,117,2,x+.5f,y),"Place attack corridor walls");
    for (float y:{33.5f,34.5f,35.5f})
        check(game.spawnObjectForTesting(5,117,2,42.5f,y),"Close the rear of the corridor");
    if (sealed) {
        for (float y:{33.5f,34.5f,35.5f})
            check(game.spawnObjectForTesting(5,117,2,37.5f,y),"Seal the approach");
    }
    const auto target=game.spawnObjectForTesting(5,109,2,26,37);
    game.spawnObjectForTesting(5,1177,1,27,36);
    game.setAttackModeForTesting(actor,3);
    const auto hp=game.objectHitPoints(target);
    check(game.issueAttackForTesting(actor,target),"Order an attack through the passage");
    for (int tick=0;tick<400;++tick) game.update(.075f,{});
    if (sealed)
        check(game.objectPosition(actor)[0]>37.5f && game.objectHitPoints(target)==hp,
              "A solid wall still blocks the building approach");
    else
        check(game.objectPosition(actor)[0]<35 && game.objectHitPoints(target)<hp,
              "The attacker passes the obstruction and damages the building");
}

static void movementActionGameplayChecks(swgb::Assets &assets) {
    for (int type:{231,174})
        for (bool sealed:{false,true}) narrowAttackMovementChecks(assets,type,sealed);
    narrowPointMovementChecks(assets);
    swgb::Scenario scenario;scenario.map.width=scenario.map.height=64;scenario.map.tiles.resize(64*64);
    scenario.nextUnitId=1;scenario.playerSlotCount=2;scenario.civilizations.fill(1);
    for(int i=0;i<2;++i){scenario.players[i].active=true;scenario.players[i].human=i==0;scenario.players[i].civilization=1;}
    swgb::Game game(assets);std::string error;check(game.initScenario(scenario,&error),error.c_str());
    const auto worker=game.spawnObjectForTesting(1,83,1,27.f,40.5f);
    check(game.issuePointMoveForTesting(worker,27.f,40.5f),"Accept already-arrived ordinary point move");
    check(game.pointMovementStatusForTesting(worker)==1 &&
          game.pointMovementDestinationForTesting(worker)==std::array<float,2>{27.f,40.5f},
          "Zero-distance command keeps a completed head and original destination");
    game.updatePaused(1,{});
    check(game.pointMovementStatusForTesting(worker)==1,"Pause does not retire completed movement");
    game.update(.05f,{});
    check(game.pointMovementStatusForTesting(worker)==-1,"Admitted owner update retires completed head");
    check(game.issuePointMoveForTesting(worker,30.f,40.5f),"Accept ordinary worker movement");
    check(game.pointMovementStatusForTesting(worker)==0,"Accepted movement installs active head");
    for(int i=0;i<400 && game.pointMovementStatusForTesting(worker)==0;++i)game.update(.05f,{});
    check(game.pointMovementStatusForTesting(worker)==1,"Arrival completes without immediately removing its head");
    const auto arrival=game.objectPosition(worker);
    game.update(.05f,{});
    check(game.pointMovementStatusForTesting(worker)==-1 && game.objectPosition(worker)==arrival,
          "Next owner update retires the arrived movement without moving again");
    check(game.issuePointMoveForTesting(worker,35.f,40.5f),"Replace retired movement");
    game.stopUnitForTesting(worker);
    check(game.pointMovementStatusForTesting(worker)==-1,"Stop cancels active head immediately");
    const auto aircraft=game.spawnObjectForTesting(1,32,1,31.5f,32.5f);
    const auto origin=game.objectPosition(aircraft);
    const auto move=[&] { return game.issuePointMoveForTesting(aircraft,31.f,28.f); };
    check(move() && game.objectGraphicForTesting(aircraft)==5638,"Independent aircraft retains its standing sprite at command time");
    game.updatePaused(1,{});
    for(int visit=1;visit<=19;++visit) {
        game.update(.075f,{});
        const auto pos=game.objectPosition(aircraft);
        if(visit==1) check(pos==origin && game.objectGraphicForTesting(aircraft)==5641,
                          "Aircraft turns on its first admitted owner visit");
        if(visit==2) check(std::abs(pos[0]-(origin[0]-.027328491f))<.00001f &&
                           std::abs(pos[1]-(origin[1]-.245986938f))<.00001f,
                           "Aircraft first displacement uses the installed physical heading");
        if(visit==18) check(game.pointMovementStatusForTesting(aircraft)==0 &&
                            std::abs(pos[1]-(origin[1]-4.181777954f))<.00002f,
                            "Single aircraft follows its direct route until the last correction");
    }
    check(game.objectPosition(aircraft)==std::array<float,2>{31.f,28.f} &&
          game.pointMovementStatusForTesting(aircraft)==1 && game.objectGraphicForTesting(aircraft)==5638,
          "Aircraft reaches its exact destination and switches back to standing on the original visit");
    check(game.issuePointMoveForTesting(aircraft,31.5f,28.5f) && game.pointMovementStatusForTesting(aircraft)==0,
          "Flight order inside the aircraft footprint is admitted before completion");
    game.update(.075f,{});
    check(game.pointMovementStatusForTesting(aircraft)==1 && game.objectPosition(aircraft)==std::array<float,2>{31.f,28.f},
          "Flight completes within the footprint on the first update");
    check(game.issuePointMoveForTesting(aircraft,36.f,28.f),"Accept replacement flight");
    game.update(.075f,{});
    game.stopUnitForTesting(aircraft);
    game.update(.075f,{});
    check(game.pointMovementStatusForTesting(aircraft)==-1 && game.objectPosition(aircraft)==std::array<float,2>{31.f,28.f},
          "Stop during a turn cancels the prepared flight");
    std::array<uint32_t,8> transports{};
    for(int i=0;i<8;++i) {
        const float x=8.f+4.f*i;
        transports[i]=game.spawnObjectForTesting(1,1036,1,x,12.f);
        check(game.issuePointMoveForTesting(transports[i],x,17.f),"Issue independent transport order");
    }
    game.update(.075f,{});
    game.update(.075f,{});
    for(int i=0;i<8;++i)
        check((game.objectPosition(transports[i])[1]>12.f)==(i<6),
              "The owner's first six independent flights translate while later requests wait");
    game.update(.075f,{});
    check(game.objectPosition(transports[6])[1]>12.f && game.objectPosition(transports[7])[1]>12.f,
          "Waiting transports use the next owner visit's path slots");
    const auto mech=game.spawnObjectForTesting(1,500,1,25.5f,24.5f);
    check(game.issuePointMoveForTesting(mech,29.f,28.f),"Order a heavy mech across its current heading");
    std::array<float,2> firstStep{};
    for(int visit=1;visit<=6;++visit) {
        game.update(.075f,{});
        const auto pos=game.objectPosition(mech);
        if(visit==2) {
            firstStep=pos;
            check(std::abs(pos[0]-25.522918701f)<.00001f && std::abs(pos[1]-24.465698242f)<.00001f,
                  "A turning mech first advances with its previous physical heading");
        }
        if(visit>=3 && visit<=5)
            check(pos==firstStep,"A heavy mech holds position until it finishes its turn");
        if(visit==6)
            check(pos[0]>firstStep[0] && pos[1]>firstStep[1],"The mech advances along the new heading");
    }
    const auto reversing=game.spawnObjectForTesting(1,500,1,42.5f,42.5f);
    check(game.issuePointMoveForTesting(reversing,42.f,38.f),"Send a mech down an open lane");
    for (int visit=1;visit<=7;++visit) game.update(.075f,{});
    const auto turnStart=game.objectPosition(reversing);
    check(turnStart[1]<42.5f && game.issuePointMoveForTesting(reversing,43.f,47.f),
          "Reverse an advancing mech on visit eight");
    for (int visit=8;visit<=13;++visit) {
        game.update(.075f,{});
        check(game.objectPosition(reversing)==turnStart,"The reversing mech turns for six visits in place");
    }
    game.update(.075f,{});
    const auto reversed=game.objectPosition(reversing);
    check(std::abs(reversed[0]-turnStart[0]-.004554749f)<.00001f &&
          std::abs(reversed[1]-turnStart[1]-.041000366f)<.00001f,
          "The mech first moves along its reversed heading on visit fourteen");
    std::puts("PASS: native point movement attachment, pause, completion, retirement and Stop");
}
