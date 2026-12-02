// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "../src/core/genie_random.h"

static void explorationReissueGameplayChecks(swgb::Assets &assets) {
    swgb::Scenario scenario;scenario.map.width=scenario.map.height=64;scenario.map.tiles.resize(64*64);
    scenario.nextUnitId=1;scenario.playerSlotCount=2;scenario.civilizations.fill(1);
    for(int i=0;i<2;++i){scenario.players[i].active=true;scenario.players[i].human=i==0;scenario.players[i].civilization=1;}
    swgb::Game game(assets);std::string error;
    check(game.initScenario(scenario,&error),error.c_str());
    for (bool touching : {false,true}) {
        swgb::Game field(assets);
        check(field.initScenario(scenario,&error),error.c_str());
        const auto rider=field.spawnObjectForTesting(1,550,2,33.5f,16.5f);
        field.spawnObjectForTesting(0,1365,0,touching?37.5f:38.5f,20.5f);
        (void)field.observedForTesting(2,33,16);
        field.setAmbientRandomForTesting(177);
        check(field.reissueExploreForTesting(rider),"Search near a Gaia animal");
        for (int tick=0;tick<3;++tick) field.update(0,{});
        check(field.explorationDestinationForTesting(rider)==std::array<float,2>{37.f,touching?19.f:20.f},
              "The exploration spiral skips a destination touching the corner of a registered animal");
    }
    const auto home=game.spawnObjectForTesting(1,109,2,30,30);
    const auto scout=game.spawnObjectForTesting(1,550,2,31,31);
    check(home && scout,"Exploration notification fixtures");
    check(game.loadAiSourceForTesting(2,"explore-reissue",R"(
(defrule (true) => (set-strategic-number sn-minimum-explore-group-size 1)
 (set-strategic-number sn-number-explore-groups 1) (disable-self))
)",{},&error),error.c_str());
    for(int i=0;i<8 && game.explorationStateForTesting(scout)!=11;++i) {
        game.update(0,{});
    }
    check(game.explorationStateForTesting(scout)==11,"Initial concrete exploration child starts");
    const auto first=game.explorationDestinationForTesting(scout);
    bool requested=false;
    for(int i=0;i<2400;++i) {
        game.update(.05f,{});
        if(game.explorationStateForTesting(scout)==3){requested=true;break;}
    }
    check(requested,"Reaching a waypoint requests another destination through the retained exploration parent");
    const auto position=game.objectPosition(scout);
    game.updatePaused(1,{});
    check(game.objectPosition(scout)==position && game.explorationStateForTesting(scout)==3 &&
          game.explorationDestinationForTesting(scout)==first,"Pause holds the queued exploration reissue");
    // The finished action waits for the scout's owner turn, then the queued command drains.
    for (int tick = 0; tick < 4 && game.explorationStateForTesting(scout) == 3; ++tick)
        game.update(0,{});
    const auto second=game.explorationDestinationForTesting(scout);
    check(game.explorationStateForTesting(scout)==11 && second!=first,
          "Notification spiral and ring retry dispatch a new concrete705 child");
    bool third=false;
    for(int i=0;i<2400;++i) {
        game.update(.05f,{});
        if(game.explorationStateForTesting(scout)==11 && game.explorationDestinationForTesting(scout)!=second){third=true;break;}
    }
    check(third,"An initial singleton scout continues beyond two waypoints");
    uint32_t seed=12345;const uint32_t expected=swgb::genieRandomDraw(seed);
    game.setAmbientRandomForTesting(12345);
    check(game.reissueExploreForTesting(scout),"Controlled live notification can enqueue a destination");
    check(game.legacyRandomForTesting()==expected,"Player514 callback restores the saved rand value after all nested search draws");
    check(game.initScenario(scenario,&error),error.c_str());
    const auto loneScout = game.spawnObjectForTesting(1,550,2,15,15);
    check(game.loadAiSourceForTesting(2,"scout-notification-order",
          "(defrule (true) => (set-strategic-number sn-number-explore-groups 0) (disable-self))",{},&error),
          error.c_str());
    check(game.issueExploreForTesting(loneScout,15,15,true),"A coincident destination finishes the movement child");
    game.setGameTimeForTesting(4); // The scout's initial secondary timer is already due.
    const auto before = game.idleRandomFieldsForTesting(loneScout);
    for (int turn = 0; turn < 2; ++turn) {
        game.update(0,{});
        check(game.explorationStateForTesting(loneScout) == 3 &&
              game.idleRandomFieldsForTesting(loneScout) == before,
              "The completed exploration child waits for its actor's owner turn");
    }
    uint32_t stream = 12345;
    game.seedLegacyRandomForTesting(stream);
    stream = swgb::genieRandomDraw(stream); // Human owner's AI wrapper.
    stream = swgb::genieRandomDraw(stream); // Owner event 514 restores its saved draw.
    const uint32_t interval = 750 + swgb::genieRandomDraw(stream) % 500;
    game.update(0,{});
    const auto after = game.idleRandomFieldsForTesting(loneScout);
    check(after[0] == 4000 && after[1] == interval,
          "Scout renews its secondary timer after forwarding the completed waypoint to its owner");
    std::puts("PASS: singleton exploration arrival, retained parent, pause, successive destinations and notification RNG");
}
