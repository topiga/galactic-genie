// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
static void economyGameplayChecks(swgb::Assets &assets) {
    swgb::Scenario scenario;scenario.map.width=scenario.map.height=64;scenario.map.tiles.resize(64*64);
    scenario.nextUnitId=1;scenario.playerSlotCount=2;scenario.civilizations.fill(1);
    for(int i=0;i<2;++i) {
        scenario.players[i].active=true;scenario.players[i].human=i==0;scenario.players[i].civilization=1;
        scenario.players[i].diplomacy.fill(3);scenario.players[i].diplomacy[size_t(i+1)]=0;
    }
    int berry=-1;for(const auto &u:assets.dat().civs[0].units)
        if(u.cls==27 && u.id>=0 && u.standingGraphic[0]>=0) {berry=u.id;break;}
    check(berry>=0,"Economic fixture has original forage asset");
    swgb::Game game(assets);std::string error;
    auto initialize=[&](bool explorers) {
        check(game.initScenario(scenario,&error),error.c_str());
        check(game.loadAiSourceForTesting(2,"original-economy-runtime",
            std::string("(defrule (true) => (set-strategic-number sn-food-gatherer-percentage 100) ")+
            "(set-strategic-number sn-carbon-gatherer-percentage 0) (set-strategic-number sn-metal-gatherer-percentage 0) "
            "(set-strategic-number sn-nova-gatherer-percentage 0) (set-strategic-number sn-percent-civilian-explorers "+
            (explorers?"34":"0")+") (set-strategic-number sn-cap-civilian-explorers "+(explorers?"1":"0")+
            ") (disable-self)) "
            "(defrule (sheep-and-forage-too-far) => (set-goal 90 1)) "
            "(defrule (not (sheep-and-forage-too-far)) => (set-goal 90 0)) "
            "(defrule (idle-farm-count == 0) => (set-goal 91 0)) "
            "(defrule (idle-farm-count == 1) => (set-goal 91 1)) "
            "(defrule (idle-farm-count < 0) => (set-goal 91 -1))",{},&error),error.c_str());
    };
    auto advance=[&](int ticks) {for(int n=0;n<ticks;++n)game.update(.1f,{});};
    {
        swgb::Scenario clearing;
        clearing.map.width=clearing.map.height=40;
        clearing.map.tiles.resize(40*40);
        clearing.nextUnitId=1;
        clearing.playerSlotCount=2;
        clearing.civilizations.fill(1);
        for(int i=0;i<2;++i) {
            clearing.players[i].active=true;
            clearing.players[i].human=i==0;
            clearing.players[i].civilization=1;
        }
        clearing.players[1].aiType=0;
        clearing.players[1].aiName="idle";
        clearing.players[1].aiSource="(defrule (true) => (disable-self))";
        swgb::Game field(assets);
        check(field.initScenario(clearing,&error),error.c_str());
        field.spawnObjectForTesting(1,109,2,13,23);
        const auto herd=field.spawnObjectForTesting(0,833,0,23.5f,22.5f);
        field.spawnObjectForTesting(1,329,2,25.5f,22.5f);
        for(int tick=0;tick<230;++tick)field.update(.075f,{});
        const auto settled=field.objectPosition(herd);
        check(field.objectPlayer(herd)==2 && std::abs(settled[0]-15.39704f)<.01f &&
              std::abs(settled[1]-22.52059f)<.01f,"Captured Bantha reaches its depot");
        const auto runner=field.spawnObjectForTesting(1,83,2,settled[0],settled[1]+2.5f);
        check(field.issuePointMoveForTesting(runner,settled[0],settled[1]-2.5f),
              "Order a worker across the settled Bantha");
        for(int tick=0;tick<100;++tick)field.update(.075f,{});
        check(field.objectPosition(herd)==settled && field.objectPosition(runner)[1]<settled[1]-1.f,
              "The worker passes without displacing livestock from its depot");
    }
    {
        auto forageScenario=scenario;
        const auto place=[&](int owner,int master,float x,float y) {
            swgb::ScenarioUnit object;
            object.player=uint8_t(owner);object.unitId=uint16_t(master);object.state=2;
            object.x=x;object.y=y;object.spawnId=forageScenario.nextUnitId++;
            forageScenario.units.push_back(object);
            return object.spawnId;
        };
        place(1,109,47,13);
        const auto worker=place(1,83,49.25f,13.6f);
        const auto regional=place(1,293,51,14.2f);
        place(0,349,50,13.3f);
        const auto forage=place(0,59,45,16);
        place(0,59,44,16);
        place(0,59,46,16);
        check(game.initScenario(forageScenario,&error),error.c_str());
        check(game.issueGatherForTesting(worker,forage),"Order the worker to gather forage past the Command Center");
        check(game.issueGatherForTesting(regional,forage),"Order the farther worker to gather from the same berry bush");
        advance(135);
        const auto position=game.objectPosition(worker);
        check(game.aiGatherTargetForTesting(worker)==forage && game.workerCargoForTesting(worker)>0 &&
              std::abs(position[0]-15.25821f)<.03f && std::abs(position[1]-(64.f-44.81455f))<.03f,
              "Forage uses the local route around the center when no coarse route reaches the berries");
        const auto farther=game.objectPosition(regional);
        check(game.aiGatherTargetForTesting(regional)==forage && game.workerCargoForTesting(regional)>0 &&
              std::abs(farther[0]-15.3f)<.03f && std::abs(farther[1]-(64.f-45.74f))<.09f,
              "An obstructed regional forage route reaches the near side of the bush");
    }
    initialize(false);
    {
        const auto place=[&](int owner,int master,float x,float y) {
            return game.spawnObjectForTesting(owner?1:0,master,owner,y,64.f-x);
        };
        place(1,109,47,13);
        const auto depleted=place(0,350,43.5f,13.5f), busy=place(0,350,47.5f,9.5f);
        const auto next=place(0,350,46.5f,19.5f);
        place(0,350,49.5f,6.5f);
        const auto first=place(1,83,47,9),second=place(1,83,48,9),worker=place(1,83,43.5f,14.4f);
        game.setObjectResourceForTesting(depleted,.125f);
        check(game.issueGatherForTesting(first,busy) && game.issueGatherForTesting(second,busy) &&
              game.issueGatherForTesting(worker,depleted),"Assign the busy tree and the last partial load");
        const float initial=game.resource(1,1);
        int arrivingGraphic=-1;
        for (int tick=0;tick<600 && game.resource(1,1)==initial;++tick) {
            arrivingGraphic=game.objectGraphicForTesting(worker);
            game.update(.075f,{});
        }
        check(arrivingGraphic>=0 && game.objectGraphicForTesting(worker)==arrivingGraphic,
              "Replacing the depleted source retains the delivery graphic on the deposit update");
        check(game.resource(1,1)>initial && game.resource(1,1)-initial<1 &&
              game.aiGatherTargetForTesting(worker)==next,
              "The depositing worker immediately chooses the next available tree around the depot");
    }
    initialize(false);
    const int capacity = assets.dat().civs[1].units[319].garrisonCapacity;
    const std::string nurseryRules =
        "(defrule (nursery-headroom == 0) => (set-goal 92 1)) "
        "(defrule (nursery-headroom == " + std::to_string(capacity) + ") => (set-goal 92 2)) "
        "(defrule (nursery-headroom == " + std::to_string(capacity-1) + ") => (set-goal 92 3))";
    check(game.loadAiSourceForTesting(2,"nursery-capacity",nurseryRules,{},&error),error.c_str());
    check(game.spawnObjectForTesting(1,319,1,40,40) &&
          game.spawnFoundationForTesting(1,319,2,30,30,{}),"Spawn foreign nursery and owned foundation");
    advance(65);
    check(game.aiGoalForTesting(2,92)==1,"Only completed owned nurseries contribute headroom");
    const auto nursery=game.spawnObjectForTesting(1,319,2,12,12);
    advance(65);
    check(game.aiGoalForTesting(2,92)==2,"Empty nursery contributes its DAT capacity");
    const auto livestock=game.spawnObjectForTesting(1,833,2,15,12);
    check(game.garrisonForTesting(livestock,nursery),"Send livestock to nursery");
    advance(150);
    check(game.garrisonedCount(nursery)==1 && game.aiGoalForTesting(2,92)==3,
          "Occupied nursery subtracts the garrisoned animal");
    initialize(false);
    check(game.spawnObjectForTesting(1,109,2,12,12)!=0,"Bantha has a nearby food depot");
    const auto bantha=game.spawnObjectForTesting(1,833,2,16,12);
    check(bantha && game.damageObjectForTesting(bantha,100),"Slaughter an owned Bantha");
    advance(65);
    const auto &foodRecords=game.economyForTesting(2).resources[0].records;
    check(std::any_of(foodRecords.begin(),foodRecords.end(),[&](const auto &record) {
        return record.id==int32_t(bantha) && game.objectUnitId(record.id)==833 && game.objectPlayer(record.id)==0 &&
               game.objectResourceAmount(record.id)>0;
    }) && game.aiGoalForTesting(2,90)==0,
          "A slaughtered Bantha remains nearby neutral food for the original farming rule");
    initialize(false);
    std::vector<int32_t> workers;
    for(int n=0;n<3;++n)workers.push_back(int32_t(game.spawnObjectForTesting(1,83,2,20.f+n,20.f)));
    check(game.economyForTesting(2).civilianIds==workers,
          "The AI can assign a newly created civilian before its next knowledge refresh");
    const auto food=game.spawnObjectForTesting(0,berry,0,22,22);
    const auto unseen=game.spawnObjectForTesting(0,berry,0,55,55);
    check(food && unseen && std::all_of(workers.begin(),workers.end(),[](int id){return id>0;}),"Economic production fixtures spawn");
    // Exact simulation steps put the boundary at 5000 ms and the next knowledge refresh at 6125 ms.
    for(int n=0;n<40;++n)game.update(.125f,{});
    const auto &economy=game.economyForTesting(2);
    check(economy.gathererQuota==3 && game.aiGathererCountForTesting(2,0)==0,
          "Tactical phase 2 sets the quota while phase 3 waits through 5000 ms");
    for(int n=0;n<8;++n)game.update(.125f,{});
    check(economy.civilianIds==workers,"Production economy retains civilian admission order");
    check(economy.gathererQuota==3 && economy.explorerQuota==0 && economy.desired[0]==3,
          "Production PER reaches original quota and rounded allocation");
    check(economy.resourceSlots.count(food)==1 && economy.resourceSlots.count(unseen)==0,
          "Production resource admission uses actual sight, not unknown world objects");
    check(game.aiGathererCountForTesting(2,0)>0,"Tactical phase 3 assigns workers before the next knowledge refresh");
    uint32_t loadedWorker=0;
    for(int tick=0;tick<300 && !loadedWorker;++tick) {
        advance(1);
        for(int32_t id:workers)if(game.objectCarriedAmount(uint32_t(id))>0) {loadedWorker=uint32_t(id);break;}
    }
    check(loadedWorker!=0,"Economic worker gathers a real fractional cargo");
    const float cargo=game.objectCarriedAmount(loadedWorker);
    // Other active gather actions also retain movement-child references. Free the
    // deposit before testing retry; original class27 admission rejects more than3 references.
    for(int32_t id:workers)check(game.stopUnitForTesting(uint32_t(id)),"Interrupt the economic gathering group");
    game.updateAiGatherersForTesting(2);
    check(game.aiGatherTargetForTesting(loadedWorker)==0 && game.objectCarriedAmount(loadedWorker)==cargo,
          "Queued gather retry leaves the worker and its fractional cargo intact");
    game.update(0,{}); // Admit the queued order without advancing work.
    check(game.aiGatherTargetForTesting(loadedWorker)==food && game.objectCarriedAmount(loadedWorker)==cargo,
          "Original gather controller resumes the registered resource without discarding cargo");
    const auto metricSlot=game.economyForTesting(2).resourceSlots.at(food);
    const auto depotMetric=[&] {return game.economyForTesting(2).resources[size_t(metricSlot.first)].records[metricSlot.second].depotId;};
    const auto evaluateFoodFact=[&] {for(int tick=0;tick<25;++tick)game.update(0,{});return game.aiGoalForTesting(2,90);};
    const auto center=game.spawnObjectForTesting(1,109,2,10,10);
    check(center!=0,"Economic command center fixture spawns");
    game.updateAiGatherersForTesting(2);
    check(depotMetric()==int32_t(center),"Command center admission refreshes already known resource metrics");
    check(evaluateFoodFact()==1,"Original food fact reports only a distant remembered forage depot");
    const auto processor=game.spawnObjectForTesting(1,68,2,25,25);
    check(processor!=0,"Economic food processing center fixture spawns");
    game.updateAiGatherersForTesting(2);
    check(depotMetric()==int32_t(processor),"Closer processing center refreshes retained food metric");
    check(evaluateFoodFact()==0,"Original food fact recognizes a close cached forage depot");
    check(game.damageObjectForTesting(processor,100000),"Remove the cached processing center");
    game.update(0,{});
    game.updateAiGatherersForTesting(2);
    check(depotMetric()==int32_t(center),"Depot removal recomputes the retained resource metric");
    check(evaluateFoodFact()==1,"Original food fact reflects the removed processing center without reloading AI");
    for(size_t i=0;i<workers.size();++i) {
        check(game.stopUnitForTesting(uint32_t(workers[i])) && game.moveObjectForTesting(uint32_t(workers[i]),3.f+float(i),3.f),
              "Remove resource sight and stop old assignments");
    }
    check(!game.targetVisibleForTesting(2,food),"Known forage is now hidden");
    const auto newcomer=game.spawnObjectForTesting(1,83,2,3,5);
    check(newcomer!=0,"Fresh idle worker can use the inherited resource registry");
    game.updateAiGatherersForTesting(2);
    game.update(0,{});
    check(game.aiGatherTargetForTesting(newcomer)==food,
          "Remembered forage remains eligible after sight loss");
    check(game.economyForTesting(2).resourceSlots.count(unseen)==0,"Unobserved forage is still excluded");
    const auto resourceSlot=game.economyForTesting(2).resourceSlots.at(food);
    const auto beforeSelections=game.economyForTesting(2).resources[size_t(resourceSlot.first)].records[resourceSlot.second].selections;
    game.updateAiGatherersForTesting(2);
    check(game.economyForTesting(2).resources[size_t(resourceSlot.first)].records[resourceSlot.second].selections==beforeSelections,
          "Satisfied active gathering is not reassigned each economy tick");
    for(int n=0;n<20;++n)game.updatePaused(.1f,{});
    check(game.economyForTesting(2).resources[size_t(resourceSlot.first)].records[resourceSlot.second].selections==beforeSelections,
          "Pause does not run economic allocation or resource selection");
    check(game.damageObjectForTesting(uint32_t(workers.back()),100000),"Remove a registered worker");
    game.updateAiGatherersForTesting(2);
    check(std::none_of(game.economyForTesting(2).economicWorkers.begin(),game.economyForTesting(2).economicWorkers.end(),
        [&](const auto &record){return record.id==workers.back();}),"Dead worker is removed before subsequent economic assignment");

    initialize(true);
    workers.clear();for(int n=0;n<3;++n)workers.push_back(int32_t(game.spawnObjectForTesting(1,83,2,20.f+n,20.f)));
    check(game.spawnObjectForTesting(0,berry,0,22,22)!=0,"Mixed economic exploration forage fixture");
    advance(65);
    const auto &mixed=game.economyForTesting(2);
    check(mixed.explorerQuota==1 && mixed.gathererQuota==2 && mixed.civilianExplorers.size()==1,
          "Original quota shares civilians between exploration and gathering");
    const int32_t explorer=mixed.civilianExplorers.front();
    check(explorer==workers.front() && game.explorationStateForTesting(uint32_t(explorer))>=0,
          "First admitted idle civilian receives a real exploration action");
    check(std::none_of(mixed.economicWorkers.begin(),mixed.economicWorkers.end(),
        [&](const auto &record){return record.id==explorer;}),"Exploration and gathering registries do not own the same worker");
    check(game.aiGathererCountForTesting(2,0)>0,"Civilian exploration coexists with actual food gathering");
    initialize(false);
    check(game.spawnObjectForTesting(1,109,2,16,16)!=0,"Delivery fixture command center");
    for(int n=0;n<3;++n)check(game.spawnObjectForTesting(1,83,2,20.f+n,20.f)!=0,"Delivery fixture workers");
    check(game.spawnObjectForTesting(0,berry,0,22,22)!=0,"Delivery fixture forage");
    const float foodBeforeDelivery=game.resource(2,0);
    bool delivered=false;
    for(int n=0;n<1200 && !delivered;++n) {
        game.update(.1f,{});
        int credited=0;for(const auto &record:game.economyForTesting(2).economicWorkers)
            credited+=std::max(0,record.completed);
        delivered=game.resource(2,0)>foodBeforeDelivery;
        check(delivered?credited>0:credited==0,"AI batch credit follows actual delivery, not gathering progress");
    }
    check(delivered,"Native workers finish a real gather-and-deposit cycle");
    initialize(false);
    const auto farm=game.spawnObjectForTesting(1,50,2,20,20);
    const auto farmerA=game.spawnObjectForTesting(1,83,2,18,20);
    const auto farmerB=game.spawnObjectForTesting(1,83,2,22,20);
    check(farm && farmerA && farmerB,"Idle farm counter fixture spawns");
    game.setObjectResourceForTesting(farm,300);
    const auto evaluateFarms=[&] {for(int n=0;n<25;++n)game.update(0,{});return game.aiGoalForTesting(2,91);};
    check(evaluateFarms()==1,"Completed farm contributes to original current counter");
    check(game.issueGatherForTesting(farmerA,farm),"First worker adopts the farmer prototype role");
    check(evaluateFarms()==0,"Farmer role subtracts from idle farm count");
    check(game.issueGatherForTesting(farmerB,farm),"Second worker shares the farm");
    check(evaluateFarms()==-1,"Original idle farm count subtracts both farmers without clamping or deduplicating farms");
    check(game.stopUnitForTesting(farmerA) && game.stopUnitForTesting(farmerB),"Stop both farmer tasks");
    check(evaluateFarms()==-1,"Idle farmer roles remain counted after their tasks stop");
    std::puts("PASS: production original economic quotas, resource memory, pause and civilian exploration");
}
