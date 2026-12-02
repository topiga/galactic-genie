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
    {
        swgb::Game duel(assets);std::string reason;
        check(duel.initScenario(scenario,&reason),reason.c_str());
        for(int i=0;i<2;++i) {
            check(duel.spawnObjectForTesting(1,83,2,20+i*4,20)!=0,"Create working competitors");
            check(duel.spawnObjectForTesting(1,109,2,20+i*8,30)!=0,"Create production centers");
        }
        check(duel.spawnObjectForTesting(1,83,3,44,44)!=0,"Create surviving third player");
        check(duel.loadAiSourceForTesting(2,"concede",R"(
            (defrule (game-time >= 2) => (delete-unit UNIT-WORKER) (delete-unit UNIT-WORKER)
                (delete-building BLDG-MAIN) (delete-building BLDG-MAIN) (resign) (disable-self))
            (defrule (game-time >= 4) => (delete-building BLDG-MAIN)))",{},&reason),reason.c_str());
        check(duel.loadAiSourceForTesting(3,"still-playing",R"(
            (defrule (player-in-game 2) => (set-goal 1 11))
            (defrule (not (player-in-game 2)) => (set-goal 1 12)))",{},&reason),reason.c_str());
        duel.update(0,{});
        check(duel.aiGoalForTesting(3,1)==11,"Opponent is in game before the surrender rule fires");
        for(int i=0;i<85;++i)duel.update(.1f,{});
        check(duel.aiObjectCountForTesting(2,"109",false)==1 && duel.aiObjectCountForTesting(2,"83",false)==1,
              "Deferred duplicate deletions choose the same original actor; resignation preserves remaining actors");
        check(duel.aiGoalForTesting(3,1)==12 && duel.matchResult()<0,
              "A surviving third player continues its AI after the other computer resigns");
        check(duel.initSkirmish(14,&reason,false,1,1,75,true),reason.c_str());
        check(duel.loadAiSourceForTesting(2,"concede-skirmish","(defrule (true) => (resign) (disable-self))",{},&reason),reason.c_str());
        duel.update(0,{});
        check(duel.matchResult()<0,"A PER surrender is queued");
        for(int i=0;i<3;++i)duel.update(.1f,{});
        check(duel.matchResult()==1 && duel.aiObjectCountForTesting(2,"109",false)==1,
              "A two-player skirmish accepts an explicit concession with the enemy center still standing");
    }
    {
        std::string population,rules,reason;
        check(assets.readAiSource("population.per",population,&reason) &&
              assets.readAiSource("resign.per",rules,&reason),reason.c_str());
        // The original Moderate/75 script uses two workers and fewer than three soldiers.
        swgb::Game battle(assets);
        auto test=scenario;
        test.players[1].populationLimit=75;
        const auto start=[&](int workers,int soldiers,int monument) {
            check(battle.initScenario(test,&reason),reason.c_str());
            for(int i=0;i<workers;++i)battle.spawnObjectForTesting(1,83,2,12+i*2,16);
            for(int i=0;i<soldiers;++i)battle.spawnObjectForTesting(1,180,2,12+i*2,26);
            if(monument)battle.spawnObjectForTesting(1,276,2,30,30);
            check(battle.loadAiSourceForTesting(2,"packaged-concession",population+"\n"+rules,
                                                {"POPULATION-CAP-75"},&reason),reason.c_str());
            for(int i=0;i<120;++i)battle.update(0,{}); // run ordinary roster admission before advancing the clock
        };
        const auto evaluate=[&](float dt) {
            battle.update(dt,{});
            for(int i=0;i<20;++i)battle.update(0,{});
        };
        start(2,0,0);evaluate(600);
        check(battle.aiGoalForTesting(2,1)!=19 && battle.aiGoalForTesting(2,1)!=9,
              "The packaged original AI cannot concede at exactly 600 seconds");
        evaluate(1);
        check(battle.aiGoalForTesting(2,1)==9,"The packaged original AI concedes below its soldier and worker thresholds");
        start(3,0,0);evaluate(601);
        check(battle.aiGoalForTesting(2,1)==-1,"A third remaining worker protects the Moderate player");
        start(2,3,0);evaluate(601);
        check(battle.aiGoalForTesting(2,1)==-1,"Three admitted soldiers keep the Moderate player in the game");
        start(2,0,1);evaluate(601);
        check(battle.aiGoalForTesting(2,1)==-1,"A surviving monument protects the Moderate player");
        start(2,0,0);battle.setResourceForTesting(2,14,1);evaluate(601);
        check(battle.aiGoalForTesting(2,1)==-1,"Holding the hill protects an otherwise eligible player");
    }
    {
        swgb::Game economy(assets);std::string reason;
        auto trade=scenario;trade.players[1].diplomacy[1]=0;
        check(economy.initScenario(trade,&reason),reason.c_str());
        for(int i=0;i<11;++i)economy.spawnObjectForTesting(1,83,1,6+i*2,36);
        const auto fund=[&] {
            for(int owner:{1,2})for(int type:{0,1,53,102,157,171,175})
                economy.setResourceForTesting(owner,type,0);
            economy.setResourceForTesting(2,0,100);economy.setResourceForTesting(2,1,300);
        };
        const std::string source=R"(
            (defrule (players-population any-ally > 10) =>
                (tribute-to-player this-any-ally food 10000) (disable-self))
            (defrule (true) => (tribute-to-player this-any-ally carbon 100) (disable-self)))";
        fund();check(economy.loadAiSourceForTesting(2,"no-spaceport",source,{},&reason),reason.c_str());
        economy.update(0,{});economy.update(0,{});
        check(economy.resource(2,0)==100 && economy.resource(1,0)==0,
              "Having an ally cannot waive the original Spaceport requirement for tribute");
        economy.spawnObjectForTesting(1,84,2,35,20);
        check(economy.loadAiSourceForTesting(2,"spaceport",source,{},&reason),reason.c_str());
        economy.update(0,{});
        check(economy.resource(2,0)==100,"A tribute packet retains its resource until command dispatch");
        economy.update(0,{});
        const float receipt=economy.resource(1,0);
        const float expected=100.f-100.f*assets.dat().civs[1].resources[46];
        check(std::fabs(receipt-expected)<.001f && economy.resource(2,0)==0 &&
              economy.resource(2,53)==receipt && economy.resource(2,175)==100 &&
              economy.resource(2,102)==receipt && economy.resource(1,171)==receipt &&
              economy.resource(1,157)==receipt,
              "Capped ally tribute debits the whole bank and records net and gross tribute statistics");
        check(economy.resource(2,1)==300 && economy.resource(1,1)==0,
              "A separate rule cannot reuse the previous rule's matched ally");
        check(economy.loadAiSourceForTesting(2,"localized-chat",
              "(defrule (true) => (chat-to-all-using-range 22322 1) (disable-self))",{},&reason),reason.c_str());
        economy.update(0,{});
        check(!assets.localizedString(22322).empty() && economy.currentInstruction()==assets.localizedString(22322) &&
              economy.currentInstructionPlayerForTesting()==2,"Original AI surrender taunt uses localized game text and speaker");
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
