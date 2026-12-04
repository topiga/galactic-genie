// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

static void aiResourceKnowledgeGameplayChecks(swgb::Assets &assets) {
    swgb::Scenario scenario;scenario.map.width=scenario.map.height=64;scenario.map.tiles.resize(64*64);
    scenario.nextUnitId=1;scenario.playerSlotCount=2;scenario.civilizations.fill(1);
    for(int i=0;i<2;++i) {
        scenario.players[i].active=true;scenario.players[i].human=i==0;scenario.players[i].civilization=1;
        scenario.players[i].diplomacy.fill(3);scenario.players[i].diplomacy[size_t(i+1)]=0;
    }
    auto unitForClass=[&](int cls) {
        for(const auto &unit:assets.dat().civs[0].units)
            if(unit.cls==cls && unit.id>=0 && unit.standingGraphic[0]>=0)return int(unit.id);
        return -1;
    };
    const int berry=unitForClass(27),ore=unitForClass(30),nova=unitForClass(29),animal=unitForClass(1);
    check(berry>=0 && ore>=0 && nova>=0 && animal>=0,"Original resource classes exist in loaded Clone Campaigns data");
    swgb::Game game(assets);std::string error;
    auto reset=[&] {check(game.initScenario(scenario,&error),error.c_str());};
    auto load=[&](const std::string &source) {
        check(game.loadAiSourceForTesting(2,"resource-found-runtime",source,{},&error),error.c_str());
    };
    auto advance=[&](int ticks) {for(int n=0;n<ticks;++n)game.update(.1f,{});};
    reset();
    const auto observer=game.spawnObjectForTesting(1,83,2,20,20);
    check(observer && game.spawnObjectForTesting(0,berry,0,21,20) &&
          game.spawnObjectForTesting(0,ore,0,20,21) && game.spawnObjectForTesting(0,nova,0,19,20),
          "Visible neutral berry and mineral fixtures");
    load("(defrule (resource-found food) (resource-found metal) (resource-found nova) => (set-goal 930 1))"
         "(defrule (game-time >= 2) (resource-found food) (resource-found metal) (resource-found nova) => (set-goal 931 1))");
    advance(10);
    check(game.aiGoalForTesting(2,930)==1,"Production visible index admits berries and both minerals to PER facts");
    check(game.moveObjectForTesting(observer,3,3),"Remove resource sight source");
    advance(30);
    check(game.aiGoalForTesting(2,931)==1,"Production resource-found stays true after losing sight");

    reset();
    check(game.spawnObjectForTesting(1,83,2,20,20) && game.spawnObjectForTesting(0,animal,0,21,20) &&
          game.spawnObjectForTesting(0,ore,0,20,21),
          "Visible animal food fixture");
    load("(defconst FOOD 2) (defconst goal-alias FOOD) (defconst resource-alias food)"
         "(defrule (resource-found metal) (resource-found goal-alias) (not (resource-found resource-alias))"
         " => (set-goal 940 FOOD))"
         "(defrule (resource-found food) => (set-goal 932 1))"
         "(defrule (not (resource-found food)) => (set-goal 933 1))");
    advance(10);
    check(game.aiGoalForTesting(2,932)==0 && game.aiGoalForTesting(2,933)==1 && game.aiGoalForTesting(2,940)==2,
          "Visible food animal is not the original berries-found fact");

    reset();
    check(game.spawnObjectForTesting(1,83,2,4,4) && game.spawnObjectForTesting(0,berry,0,50,50) &&
          game.spawnObjectForTesting(0,ore,0,51,50) && game.spawnObjectForTesting(0,nova,0,49,50),
          "Unseen resource fixtures");
    load("(defrule (resource-found food) => (set-goal 934 1))"
         "(defrule (resource-found metal) => (set-goal 935 1))"
         "(defrule (resource-found nova) => (set-goal 936 1))"
         "(defrule (true) => (set-goal 937 1))");
    advance(10);
    check(game.aiGoalForTesting(2,937)==1 && game.aiGoalForTesting(2,934)==0 &&
          game.aiGoalForTesting(2,935)==0 && game.aiGoalForTesting(2,936)==0,
          "Running PER cannot discover hidden unknown resources");

    reset();
    check(game.spawnObjectForTesting(1,109,2,10,20) && game.spawnObjectForTesting(0,ore,0,50,20),
          "Distant mineral and original command center threshold fixtures");
    const auto distantObserver=game.spawnObjectForTesting(1,83,2,49,20);check(distantObserver!=0,"Observe distant mineral");
    load("(defrule (game-time < 2) (not (resource-found metal)) => (set-goal 938 1))"
         "(defrule (game-time >= 2) => (set-strategic-number sn-camp-max-distance 60) (disable-self))"
         "(defrule (game-time >= 2) (resource-found metal) => (set-goal 939 1))");
    advance(10);
    check(game.aiGoalForTesting(2,938)==1 && game.aiGoalForTesting(2,939)==0,
          "Observed mineral beyond default25 edge-distance remains unfound");
    check(game.moveObjectForTesting(distantObserver,3,3),"Hide registered distant mineral before SN change");
    advance(30);
    check(game.aiGoalForTesting(2,939)==1,
          "PER SN86 change reevaluates remembered mineral without requiring current sight");
    reset();
    load("");
    game.setInitiallyExploredForTesting(false);
    const auto scout=game.spawnObjectForTesting(1,550,2,14.5f,25.5f);
    const auto inside=game.spawnObjectForTesting(0,nova,0,11.5f,36.5f);
    const auto outside=game.spawnObjectForTesting(0,nova,0,11.5f,37.5f);
    check(scout && inside && outside && game.issueExploreForTesting(scout,13,32,true),
          "Send the scout toward the corner beside two nova deposits");
    for (int tick=0;tick<38;++tick) game.update(.075f,{});
    game.updateAiGatherersForTesting(2);
    const auto &slots=game.economyForTesting(2).resourceSlots;
    check(game.objectPosition(scout)==std::array<float,2>{13.f,32.f} &&
          !game.targetVisibleForTesting(2,inside) && slots.count(inside) && !slots.count(outside),
          "Only the deposit revealed by the scout's intermediate step enters the economy");
    reset();
    load("");
    game.setInitiallyExploredForTesting(false);
    const auto movingScout=game.spawnObjectForTesting(1,550,2,29.2f,16.3f);
    const auto farAnimal=game.spawnObjectForTesting(0,833,0,22.5f,17.5f);
    const auto nearAnimal=game.spawnObjectForTesting(0,833,0,23.5f,16.5f);
    game.updateAiGatherersForTesting(2);
    check(movingScout && farAnimal && nearAnimal && game.issuePointMoveForTesting(movingScout,20.5f,16.8f),
          "Send the scout past two unseen herd animals in reverse spawn order");
    game.update(.075f,{}); // The scout plans before its first visibility crossing.
    for (int tick=0;tick<=12;++tick) {
        game.update(.075f,{});
        const auto &known=game.economyForTesting(2).resourceSlots;
        if (tick==6) check(known.count(nearAnimal) && !known.count(farAnimal),
                           "The first newly visible animal enters the registry on this crossing");
        if (tick==12) check(known.count(nearAnimal) && known.count(farAnimal) &&
                           known.at(nearAnimal).second<known.at(farAnimal).second,
                           "A later first sight appends to the food list after the earlier crossing");
    }
    reset();
    load("");
    game.setInitiallyExploredForTesting(false);
    const auto place=[&](int owner,int master,float x,float y) {
        return game.spawnObjectForTesting(owner?1:0,master,owner,y,64.f-x);
    };
    const auto western=place(0,833,11.5f,28.5f),near=place(0,833,14.5f,30.5f);
    const auto southern=place(0,833,14.5f,29.5f),far=place(0,833,13.5f,26.5f);
    check(place(2,293,17.5f,30.5f) && place(2,109,24,32),"Place a worker beside two visible herd animals");
    game.update(.15f,{});
    const auto &herd=game.economyForTesting(2).resources[0].records;
    check(herd.size()==2 && herd[0].id==int32_t(southern) && herd[1].id==int32_t(near),
          "Visible neutral animals enter the food list in first-sight order");
    game.update(.15f,{});
    check(herd.size()==4 && herd[2].id==int32_t(western) && herd[3].id==int32_t(far) &&
          game.objectPlayer(western)==2 && game.objectPlayer(far)==2,
          "The same capture update appends the two newly owned animals in recursive transfer order");
    auto sightScenario=scenario;
    swgb::ScenarioUnit spotter;
    spotter.player=2;spotter.unitId=293;spotter.spawnId=1;spotter.state=2;spotter.x=20.5f;spotter.y=20.5f;
    sightScenario.units={spotter};sightScenario.nextUnitId=2;
    check(game.initScenario(sightScenario,&error),error.c_str());
    load("");
    const auto depot=place(2,109,24.f,20.f);
    const auto food=place(0,berry,17.5f,20.5f);
    check(depot && food,"Place a visible food source near the observer and depot");
    game.update(.15f,{});
    const auto &economy=game.economyForTesting(2);
    const auto slot=economy.resourceSlots.at(food);
    const auto initial=economy.resources[slot.first].records[slot.second];
    check(game.moveObjectForTesting(food,20.5f,64.f-19.5f),"Keep the moved food source continuously visible");
    advance(55);
    const auto reported=economy.resources[slot.first].records[slot.second];
    check(reported.depotDistance<initial.depotDistance && reported.x==initial.x && reported.y==initial.y &&
          economy.resourceSlots.at(food)==slot,"Repeated actor sight updates the depot distance in the original slot");
    std::puts("PASS: production resource-found discovery, animal exclusion, unknown fog, persistence and SN reevaluation");
}
