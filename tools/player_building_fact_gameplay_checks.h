// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
[[gnu::noinline]] static void playerBuildingFactGameplayChecks(swgb::Assets &assets) {
    swgb::Scenario scenario;scenario.map.width=scenario.map.height=64;
    scenario.map.tiles.resize(64*64);scenario.nextUnitId=1;scenario.playerSlotCount=3;
    scenario.civilizations.fill(1);
    for(int i=0;i<3;++i) {
        scenario.players[i].active=true;scenario.players[i].human=i!=1;
        scenario.players[i].civilization=1;scenario.players[i].diplomacy.fill(3);
        scenario.players[i].diplomacy[size_t(i+1)]=0;
    }
    {
        auto objective=scenario;
        objective.players[1].diplomacy[1]=0;
        objective.players[0].diplomacy[2]=0;
        objective.players[1].diplomacy[3]=0; // one-way alliance
        swgb::ScenarioUnit relic;relic.unitId=285;relic.state=2;relic.x=20;relic.y=20;relic.spawnId=5;
        const std::string rules=
            "(defrule (hold-holocrons) => (set-goal 1 1))"
            "(defrule (hold-koh-ruin) => (set-goal 2 1))"
            "(defrule (nor (hold-holocrons) (hold-koh-ruin)) => (set-goal 3 1))";
        swgb::Game match(assets);std::string reason;
        const auto run=[&](int expectedHolocrons,int expectedRuin,int unprotected) {
            check(match.loadAiSourceForTesting(2,"victory-objectives",rules,{},&reason),reason.c_str());
            match.update(0,{});
            check(match.aiGoalForTesting(2,1)==expectedHolocrons &&
                  match.aiGoalForTesting(2,2)==expectedRuin && match.aiGoalForTesting(2,3)==unprotected,
                  "Surrender facts use the original team's objective counters and initial holocron total");
        };
        check(match.initScenario(objective,&reason),reason.c_str());
        run(-1,-1,1);
        objective.units.push_back(relic);relic.spawnId++;relic.x+=2;objective.units.push_back(relic);
        objective.nextUnitId=7;
        check(match.initScenario(objective,&reason),reason.c_str());
        match.setResourceForTesting(1,7,.9f);match.setResourceForTesting(2,7,1.9f);
        match.setResourceForTesting(3,7,1);match.setResourceForTesting(3,14,1);
        run(-1,-1,1);
        match.setResourceForTesting(1,7,1);match.setResourceForTesting(1,14,.5f);
        run(1,1,-1);
        match.setResourceForTesting(2,7,2);match.setResourceForTesting(1,14,0);
        run(-1,-1,1);
    }
    swgb::Game game(assets);std::string error;
    check(game.initScenario(scenario,&error),error.c_str());
    const auto observer=game.spawnObjectForTesting(1,83,2,4,4);
    const auto enemy=game.spawnObjectForTesting(1,70,3,50,50);
    const auto neutral=game.spawnObjectForTesting(1,70,0,55,55);
    check(observer && enemy && neutral,"Known building fact actors exist");
    const std::string source=
        "(defrule (game-time < 2) (players-building-type-count 3 70 == 0)"
        " (cc-players-building-type-count 3 70 == 1) => (set-goal 970 1))"
        "(defrule (game-time >= 2) (players-building-type-count any-enemy 70 == 1)"
        " => (set-goal 971 1))"
        "(defrule (game-time >= 4) (players-building-type-count 3 70 == 1)"
        " (cc-players-building-type-count 3 70 == 0) => (set-goal 972 1))"
        "(defrule (players-building-type-count 3 999 == -1) => (set-goal 973 1))"
        "(defrule (players-building-type-count 0 70 == -1)"
        " (cc-players-building-type-count 0 70 == 1) => (set-goal 974 1))"
        "(defrule (not (cc-players-building-type-count 3 -1 == 0)) => (set-goal 975 1))";
    check(game.loadAiSourceForTesting(2,"known-building-runtime",source,{},&error),error.c_str());
    const auto advance=[&](int ticks){for(int i=0;i<ticks;++i)game.update(.1f,{});};
    advance(10);
    check(game.aiGoalForTesting(2,970)==1 && game.aiGoalForTesting(2,973)==1,
          "Ordinary hostile count excludes unknown buildings; CC fact reads live and unknown category is -1");
    check(game.aiGoalForTesting(2,974)==1 && game.aiGoalForTesting(2,975)==0,
          "Gaia direct counts follow original cache/live split; unsafe negative prototype remains unknown under NOT");
    check(game.moveObjectForTesting(observer,49,50),"Reveal enemy building");
    advance(30); // P2 evaluates at 1.8 and 3.8 seconds; the rule opens at two.
    check(game.aiGoalForTesting(2,971)==1,
          "Production sight admission enables remembered building fact without a military group");
    check(game.moveObjectForTesting(observer,4,4),"Hide previously observed building");
    advance(2);
    check(game.damageObjectForTesting(enemy,100000),"Destroy the hidden known building");
    // Script replacement must preserve knowledge and its original refresh epoch.
    check(game.loadAiSourceForTesting(2,"known-building-runtime",source,{},&error),error.c_str());
    advance(20);
    check(game.aiGoalForTesting(2,972)==1,
          "Hidden destruction updates CC live count but remembered count survives until periodic refresh, including reload");
    std::puts("PASS: production ordinary/CC building facts, fog admission, selector and retained knowledge");
}
