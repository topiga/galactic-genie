// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "../src/engine/local_simulation_clock.h"

static void localSimulationChecks(swgb::Assets &assets) {
    swgb::LocalSimulationClock clock;
    auto step=clock.advance(1000);
    check(step.admitted && step.deltaMilliseconds==0,"Original first host call admits zero simulation time");
    check(!clock.advance(1033).admitted,"Sub-50ms host frame is not a simulation call");
    step=clock.advance(1066);
    check(step.admitted && step.deltaMilliseconds==66,"Skipped host frames accumulate from last accepted timestamp");
    step=clock.advance(5000);
    check(step.admitted && step.deltaMilliseconds==100,"Long local frame is capped at100ms");
    clock.suspend();
    check(!clock.advance(5033).admitted,"Suspended clock still waits for an eligible timestamp");
    check(!clock.advance(5066).admitted,"First eligible resumed call rebases without simulation");
    step=clock.advance(5116);
    check(step.admitted && step.deltaMilliseconds==50,"Resumed local clock advances from its new baseline");

    swgb::Scenario scenario;
    scenario.map.width=scenario.map.height=32;scenario.map.tiles.resize(32*32);
    scenario.civilizations.fill(1);
    for(int player=0;player<2;++player) {
        auto &p=scenario.players[size_t(player)];p.active=true;p.human=player==0;
        p.civilization=1;p.populationLimit=200;p.resources[0]=500;
        p.diplomacy[1]=player==0?0:3;p.diplomacy[2]=player==1?0:3;
    }
    swgb::ScenarioUnit center;center.unitId=109;center.spawnId=1;center.player=1;center.state=2;center.x=10;center.y=10;
    swgb::ScenarioUnit worker=center;worker.unitId=293;worker.spawnId=2;worker.x=14;
    scenario.units={center,worker};scenario.nextUnitId=3;
    swgb::Game game(assets);std::string error;
    const std::string script=
        "(defrule (goal 980 2) => (set-goal 980 3))\n"
        "(defrule (goal 980 1) => (set-goal 980 2))\n"
        "(defrule (goal 980 0) => (set-goal 980 1))\n";
    const auto initialize=[&] {
        check(game.initScenario(scenario,&error),error.c_str());
        check(game.loadAiSourceForTesting(2,"local-admission",script,{},&error),error.c_str());
    };
    for (bool diagonal : {false,true}) {
        initialize();
        // The first slot is clear of the peer's circular movement margin in both cases.
        // Only the diagonal case overlaps the worker's rectangular footprint.
        const auto peer=game.spawnObjectForTesting(1,83,1,12.14f,diagonal ? 24.77f : 24.92f);
        check(peer && game.queueUnitForTesting(1,83),"Queue a worker beside an occupied exit");
        game.update(.2f,{});
        const auto exit=game.physicalPositionForTesting(4);
        check(exit==(diagonal ? std::array<float,2>{8.f,12.5f} : std::array<float,2>{7.5f,12.5f}),
              "A newborn worker skips a diagonally occupied slot and keeps a clear one");
    }
    for (int owner : {1,2}) {
        initialize();
        game.seedLegacyRandomForTesting(17);
        const auto farm=game.spawnFoundationForTesting(1,50,owner,20.5f,20.5f,{});
        uint32_t expected=17;
        const auto offset=swgb::genieRandomDraw(expected)%500;
        swgb::genieRandomDraw(expected); // Base action threshold.
        const auto secondary=750+swgb::genieRandomDraw(expected)%500;
        check(farm && game.idleRandomFieldsForTesting(farm)==std::array<uint32_t,3>{offset,secondary,0} &&
              game.legacyRandomForTesting()==expected,
              "Farm foundations initialize the base action timers for human and AI players");
    }
    {
        initialize();
        const auto farm=game.spawnObjectForTesting(1,50,1,20.5f,20.5f);
        uint32_t accepted=0;
        game.setAiGatherObserverForTesting([&](const char *event,uint32_t worker,uint32_t target) {
            if (worker==2 && target==farm && std::string(event)=="accepted")
                accepted=game.legacyRandomForTesting();
        });
        game.seedLegacyRandomForTesting(29424);
        check(farm && game.queueAiGatherForTesting(2,farm),"Reserve a completed farm");
        game.update(.075f,{});
        game.setAiGatherObserverForTesting({});
        uint32_t expected=29424;
        for (int i=0;i<4;++i) swgb::genieRandomDraw(expected);
        check(accepted==expected,"Farm dispatch initializes the standing graphic and selects the first work tile");
        // The last full step ends closer to the tile than the following prediction.
        for (int tick=0;tick<195;++tick) game.update(.075f,{});
        check(game.physicalPositionForTesting(2)==std::array<float,2>{10.f,21.f},
              "Correct the last farm step when the next prediction would move farther away");
        for (int tick=0;tick<6;++tick) game.update(.075f,{});
        check(game.physicalPositionForTesting(2)==std::array<float,2>{10.f,21.f} &&
              game.objectCarriedAmount(2)>0.f,"The farmer works at the tile chosen after the role change");
    }
    bool trainedA=false,trainedB=false;
    for(uint32_t seed=1;seed<=32 && !(trainedA && trainedB);++seed) {
        initialize();
        check(game.queueUnitForTesting(1,83),"Queue standard Command Center worker");
        game.seedLegacyRandomForTesting(seed);
        game.update(.2f,{});
        const int trained=game.objectUnitId(3);
        check(trained==83 || trained==293,"Worker exit creates a valid civilization worker");
        const auto clock=game.idleRandomFieldsForTesting(3);
        check(clock[0]<500 && clock[1]>=750 && clock[1]<1250 && clock[2]==0,
              "Both trained worker variants initialize their base actor timers");
        trainedA|=trained==83;
        trainedB|=trained==293;
    }
    check(trainedA && trainedB,"Standard worker orders produce both original worker variants");
    for (const bool human : {true,false}) {
        swgb::Scenario troopTraining=scenario;
        troopTraining.players[0].human=human;
        troopTraining.players[1].active=false;
        auto barracks=center;
        barracks.unitId=87;
        barracks.spawnId=2;
        barracks.x=16.5f;
        barracks.y=18.5f;
        troopTraining.units={center,barracks};
        check(game.initScenario(troopTraining,&error),error.c_str());
        check(game.queueUnitForTesting(2,307),"Queue a basic Trooper in the Barracks");
        game.seedLegacyRandomForTesting(3296);
        game.update(.6f,{});
        check(game.objectUnitId(3)==307 && game.objectGraphicForTesting(3)==6951,
              "The completed Barracks order creates the Trooper with its original standing graphic");
        check(game.idleRandomFieldsForTesting(3)==std::array<uint32_t,3>{276,870,1654} &&
              game.worldCheckpointForTesting()==20757u && game.legacyRandomForTesting()==3507849938u,
              "The standing sprite initializes before the trained Trooper's actor timers");
        check(std::abs(game.objectAnimationForTesting(3)[0]-1.8f)<.00001f &&
              std::abs(game.objectFacing(3)+2.819842f)<.0001f,
              "The trained Trooper retains its sampled frame and facing during its first owner visit");
    }
    {
        swgb::Scenario twoCenters=scenario;
        auto second=center;
        second.spawnId=2;
        second.x=23;
        twoCenters.units={center,second};
        check(game.initScenario(twoCenters,&error),error.c_str());
        // Waking the first center appends it after the second in the owner's live list.
        check(game.setBuildingFrozenForTesting(1,true),"Freeze first producer");
        game.update(.1f,{});
        check(game.setBuildingFrozenForTesting(1,false),"Wake first producer");
        check(game.queueUnitForTesting(1,83) && game.queueUnitForTesting(2,83),"Queue simultaneous workers");
        game.update(.2f,{});
        const auto nearProducer=[&](uint32_t workerId,uint32_t buildingId) {
            const auto worker=game.objectPosition(workerId), building=game.objectPosition(buildingId);
            return std::hypot(worker[0]-building[0],worker[1]-building[1]) < 5.f;
        };
        check(game.objectActive(3) && game.objectActive(4) && nearProducer(3,2) && nearProducer(4,1),
              "Workers are born in producer update order after sleep and wake");
    }
    initialize();
    check(game.queueUnitForTesting(1,83),"Queue actual worker production for local scheduling check");
    game.lookAtObject(2);
    game.updateLocal(1000,.016f,{});
    const auto position=game.objectPosition(2);
    const float remaining=game.productionRemainingForTesting(1);
    const auto camera=game.cameraForTesting();
    const uint32_t randomBeforeRejectedFrame=game.legacyRandomForTesting();
    swgb::InputState input;input.scrollX=1;
    game.updateLocal(1033,.033f,input);
    check(game.legacyRandomForTesting()==randomBeforeRejectedFrame,
          "Non-admitted camera frame neither reseeds nor advances simulation RNG");
    check(game.cameraForTesting()!=camera && game.objectPosition(2)==position &&
          game.productionRemainingForTesting(1)==remaining && game.aiGoalForTesting(2,980)==1,
          "Camera updates between admitted ticks without movement, production or AI advancement");
    input={};input.selectPressed=true;input.cursorVisible=true;
    check(game.objectScreenPosition(2,input.screenW,input.screenH,input.pointerX,input.pointerY),"Worker selection screen coordinate");
    game.updateLocal(1034,.001f,input);
    check(game.objectSelected(2),"Selection click is handled on a non-admitted host frame");
    input={};input.commandPressed=true;input.cursorVisible=true;
    const auto currentCamera=game.cameraForTesting();
    const float goalX=position[0]+4,goalY=position[1];
    input.pointerX=(goalX-goalY)*swgb::Game::kTileHalfW-currentCamera[0]+input.screenW*.5f;
    input.pointerY=(goalX+goalY)*swgb::Game::kTileHalfH-currentCamera[1]+input.screenH*.5f;
    game.updateLocal(1035,.001f,input);
    check(game.objectPosition(2)==position && game.productionRemainingForTesting(1)==remaining &&
          game.aiGoalForTesting(2,980)==1,"Order input does not run a world step between eligible timestamps");
    const auto moving=game.movingObjects();
    check(std::none_of(moving.begin(),moving.end(),[](const swgb::MovingObjectInfo &o){return o.spawnId==2;}),
          "Between-tick right click waits for admitted command dispatch");
    check(game.selectObjectForTesting(1),"Change selection while the worker command is pending");
    game.lookAtObject(1);
    game.updateLocal(1066,.031f,{});
    check(game.objectPosition(2)==position && game.pointMovementStatusForTesting(2)==0 &&
          game.productionRemainingForTesting(1)<remaining,
          "Next admitted tick plans the worker route and advances production");
    const auto destination=game.moveAnchorForTesting(2);
    check(std::abs(destination[0]-goalX)<.01f && std::abs(destination[1]-goalY)<.01f,
          "Queued destination is captured in world coordinates before camera changes");
    swgb::Game reference(assets);
    check(reference.initScenario(scenario,&error),error.c_str());
    check(reference.queueUnitForTesting(1,83),"Queue reference worker for original normal-speed scaling");
    reference.update(0,{});reference.update(.099f,{});
    check(std::abs(game.productionRemainingForTesting(1)-reference.productionRemainingForTesting(1))<.00001f,
          "Normal local speed converts the accepted66 host milliseconds into99 simulation milliseconds");
    const auto pausedPosition=game.objectPosition(2);
    const float pausedRemaining=game.productionRemainingForTesting(1);
    game.updatePaused(10,{});
    game.updateLocal(9000,.016f,{});
    check(game.objectPosition(2)==pausedPosition && game.productionRemainingForTesting(1)==pausedRemaining &&
          game.aiGoalForTesting(2,980)==1,"Pause and first accepted resume rebase without catch-up or AI evaluation");
    game.updateLocal(9050,.05f,{});
    check(game.objectPosition(2)!=pausedPosition && game.productionRemainingForTesting(1)<pausedRemaining,
          "The worker advances on its second admitted visit as production resumes");

    initialize();
    game.lookAtObject(2);
    game.updateLocal(1000,0,{});
    check(game.selectObjectForTesting(2),"Select worker before pending-command pause");
    input={};input.commandPressed=true;input.cursorVisible=true;
    auto point=game.objectPosition(2);
    const auto view=game.cameraForTesting();
    input.pointerX=(point[0]+4-point[1])*swgb::Game::kTileHalfW-view[0]+input.screenW*.5f;
    input.pointerY=(point[0]+4+point[1])*swgb::Game::kTileHalfH-view[1]+input.screenH*.5f;
    game.updateLocal(1001,0,input);
    game.updatePaused(1,{});
    game.updateLocal(2000,0,{});
    check(game.objectPosition(2)==point,"Queued command survives pause without executing during resume rebase");
    game.updateLocal(2050,0,{});
    check(game.objectPosition(2)==point && game.pointMovementStatusForTesting(2)==0,
          "Retained command installs a route on the first admitted resumed step");
    game.updateLocal(2100,0,{});
    check(game.objectPosition(2)!=point,"The worker starts moving on the second admitted resumed step");
    initialize();
    game.updateLocal(1000,0,{});
    game.selectObjectForTesting(2);game.lookAtObject(2);
    game.updateLocal(1001,0,input);
    initialize();
    point=game.objectPosition(2);
    game.updateLocal(1000,0,{});game.updateLocal(1050,0,{});
    check(game.objectPosition(2)==point,"New session discards pending commands from the old world");

    initialize();
    game.updateLocal(1000,0,{});
    game.lookAtObject(2);game.selectObjectForTesting(2);
    game.updateLocal(1001,0,input);
    check(game.destroyLastSelectedForTesting(),"Delete captured actor before command dispatch");
    game.updateLocal(1050,0,{});
    const auto afterDeletion=game.movingObjects();
    check(std::none_of(afterDeletion.begin(),afterDeletion.end(),[](const swgb::MovingObjectInfo &o){return o.spawnId==2;}),
          "Deleted captured actor is not revived or replaced during dispatch");
    initialize();
    game.updateLocal(1000,0,{});
    game.lookAtObject(2);game.selectObjectForTesting(1);
    game.updateLocal(1001,0,input);
    check(!game.gatherPointActiveForTesting(1),"Building rally click waits for command dispatch");
    game.selectObjectForTesting(2);
    game.updateLocal(1050,0,{});
    check(game.gatherPointActiveForTesting(1),"Rally dispatch keeps captured building after selection changes");

    initialize();
    for(uint32_t call=1;call<=40;++call) {
        const uint32_t timestamp=1000+(call-1)*50;
        game.updateLocal(timestamp,.05f,{});
        const int expected=call<18?1:call<38?2:3;
        check(game.aiGoalForTesting(2,980)==expected,"P2 evaluates on the first admitted call and at its staggered periodic cadence");
        game.updateLocal(timestamp+1,.001f,{});
        check(game.aiGoalForTesting(2,980)==expected,"Skipped host frames do not increment the AI call cadence");
    }
    initialize();
    game.updateLocal(1000,.016f,{});
    check(game.aiGoalForTesting(2,980)==1,"New session resets local host baseline and first AI evaluation");
    swgb::Scenario empty;
    empty.map.width=empty.map.height=8;empty.map.tiles.resize(64);
    empty.playerSlotCount=1;empty.players[0].active=empty.players[0].human=true;
    empty.players[0].civilization=1;
    check(game.initScenario(empty,&error),error.c_str());
    game.updateLocal(1000,0,{});
    for(uint32_t i=1;i<1000;++i)game.updateLocal(1000+i*66,0,{});
    check(game.loadAiSourceForTesting(1,"integer-world-time",
          "(defrule (game-time == 99) => (set-goal 981 1))",{},&error),error.c_str());
    game.updateLocal(67000,0,{});
    check(game.aiGoalForTesting(1,981)==1,
          "One thousand99ms simulation steps reach original game-time99 without float accumulation drift");
    check(game.initScenario(empty,&error),error.c_str());
    game.update(4294967.f,{}); // 296ms before the original uint32 world clock wraps.
    game.updateLocal(1000,0,{});
    game.updateLocal(1100,0,{});
    check(game.loadAiSourceForTesting(1,"world-time-wrap",
          "(defrule (game-time == 0) => (set-goal 982 1))",{},&error),error.c_str());
    game.updateLocal(1200,0,{});
    check(game.aiGoalForTesting(1,982)==1,"Original uint32 world milliseconds wrap after two150ms admitted steps");
    std::puts("PASS: local host admission, between-tick input/camera, pause rebase and admitted-call AI cadence");
}
