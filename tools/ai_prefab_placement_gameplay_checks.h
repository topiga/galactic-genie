// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "../src/core/genie_random.h"
#include "../src/engine/ai_prefab_grid.h"

static void aiPrefabPlacementGameplayChecks(swgb::Assets &assets) {
    swgb::Game game(assets);std::string error;
    const auto &prefab=assets.dat().civs[1].units[70];
    const auto &center=assets.dat().civs[1].units[109];
    auto reset=[&] {check(game.initSkirmish(0x5A17,&error,false,1,1),error.c_str());};
    auto outsideProtectedCenter=[&](float nx,float ny) {
        const auto cc=game.objectPosition(game.commandCenterId(1));
        const auto bounds=swgb::AiBuildPlacementGrid::buildingBounds(64.f-cc[1],cc[0],center.collisionSize[0]);
        const auto site=swgb::AiBuildPlacementGrid::buildingBounds(64.f-ny,nx,prefab.collisionSize[0]);
        return site.right<bounds.left-3 || site.left>bounds.right+3 ||
               site.bottom<bounds.top-3 || site.top>bounds.bottom+3;
    };
    reset();
    const auto worker=game.spawnObjectForTesting(1,83,1,10,12);
    uint32_t factoryState=15871;
    game.seedLegacyRandomForTesting(factoryState);
    const auto expectPrefab=[&](float x,const std::vector<uint32_t> &builders,int draws) {
        check(game.spawnFoundationForTesting(1,70,1,x,12,builders)!=0,"Prefab created");
        for(int i=0;i<draws;++i)swgb::genieRandomDraw(factoryState);
        check(game.legacyRandomForTesting()==factoryState,"Prefab factory and builder role preserve the original draw order");
    };
    expectPrefab(16,{},5);
    expectPrefab(20,{worker},7);
    expectPrefab(24,{worker},5);

    reset();float x=-99,y=-99;game.seedLegacyRandomForTesting(12345);
    check(game.chooseAiPrefabPositionForTesting(1,center,x,y,&error)==-1,
          "Non-prefab request is explicitly outside the bounded original provider");
    check(game.legacyRandomForTesting()==12345 && x==-99 && y==-99,
          "Unsupported request does not consume placement RNG or change output coordinates");
    check(game.chooseAiPrefabPositionForTesting(1,prefab,x,y,&error)==1,error.c_str());
    check(outsideProtectedCenter(x,y),"Original prefab footprint excludes the full Command Center access rectangle");
    check(game.placementValidForTesting(1,70,x,y),"Chosen prefab also passes native master-placement adapter");

    const auto endRng=game.legacyRandomForTesting();
    swgb::AiBuildSearch search;
    float resumedX=-99,resumedY=-99;
    game.seedLegacyRandomForTesting(12345);
    uint32_t initialDraw=12345;swgb::genieRandomDraw(initialDraw);
    check(game.chooseAiPrefabPositionForTesting(1,prefab,resumedX,resumedY,&error,&search,0)==0 &&
          search.grid && search.stage==swgb::AiBuildSearch::Stage::Resources &&
          game.legacyRandomForTesting()==initialDraw,"Grid preparation yields before scoring with its initial RNG draw preserved");
    int slices=0,result=0;
    bool sawTerrain=false,sawScan=false;
    while(!result && search.grid && ++slices<2048) {
        sawTerrain|=search.terrainColumn>=0;
        sawScan|=search.scan.nextX>=0;
        result=game.chooseAiPrefabPositionForTesting(1,prefab,resumedX,resumedY,&error,&search,0);
    }
    check(result==1 && sawTerrain && sawScan && !search.grid && resumedX==x && resumedY==y &&
          game.legacyRandomForTesting()==endRng,"Resuming resource records, terrain columns and scan columns preserves the site and tie stream");

    // Radius zero leaves only the forbidden Command Center anchor. A supported
    // failed exhaustive search still consumes the original SN168 initial draw.
    check(game.loadAiSourceForTesting(1,"prefab-empty-search",
          "(defrule (true) => (set-strategic-number 74 0) (disable-self))",{},&error),error.c_str());
    game.update(0,{});game.seedLegacyRandomForTesting(12345);
    uint32_t expected=12345;swgb::genieRandomDraw(expected);
    x=-99;y=-99;
    check(game.chooseAiPrefabPositionForTesting(1,prefab,x,y,&error)==0,
          "Supported search with only the forbidden anchor returns no location");
    check(game.legacyRandomForTesting()==expected && x==-99 && y==-99,
          "No-location search preserves output and consumes its initial draw exactly once");

    reset();
    for(int type=0;type<4;++type)game.setResourceForTesting(1,type,1000);
    check(game.loadAiSourceForTesting(1,"prefab-production-build",
          "(defrule (true) => (build 70) (disable-self))",{},&error),error.c_str());
    check(game.loadAiSourceForTesting(2,"prefab-passive-opponent",
          "(defrule (true) => (disable-self))",{},&error),error.c_str());
    game.update(0,{});
    game.update(0,{}); // Deferred world command drains after the PER admission.
    bool found=false;
    for(uint32_t id:game.underConstructionObjectIds())if(game.objectUnitId(id)==70) {
        const auto position=game.objectPosition(id);found=true;
        check(outsideProtectedCenter(position[0],position[1]),
              "Actual PER build dispatch retains original Command Center access clearance");
    }
    check(found,"Actual PER build creates a prefab foundation through the shared placement provider");
    reset();
    const auto processor=game.spawnFoundationForTesting(1,68,2,25,25,{});
    check(processor && game.completeFoundationForTesting(processor),"Finish AI Food Processing Center");
    game.update(.075f,{});
    check(game.unitAvailableForTesting(2,50),
          "Food Processing Center unlocks AI farm placement");
    const auto &farmMaster=assets.dat().civs[1].units[50];
    check(game.chooseAiPrefabPositionForTesting(2,farmMaster,x,y,&error)==1,error.c_str());
    // Both players use civilization 1. The local player determines which units
    // can vacate the footprint, independently of the prototype's civilization.
    game.setLocalPlayerForTesting(2);
    check(game.placementValidForTesting(1,50,x,y),"The AI can place its selected farm");
    game.setLocalPlayerForTesting(1);
    for(int type=0;type<4;++type)game.setResourceForTesting(2,type,1000);
    check(game.loadAiSourceForTesting(2,"farm-production-build",
          "(defrule (true) => (build BLDG-FARM) (disable-self))",{},&error),error.c_str());
    // Give the human worker a peaceful approach to the computer-built site.
    game.setDiplomacyForTesting(1,2,0);
    game.setDiplomacyForTesting(2,1,0);
    game.update(0,{});game.update(0,{});
    uint32_t farm=0;
    for(uint32_t id:game.underConstructionObjectIds())if(game.objectUnitId(id)==50 && game.objectPlayer(id)==2)farm=id;
    check(farm!=0,"Actual PER farm construction uses the shared original scoring provider");
    bool completed=false;
    for(int tick=0;tick<1800 && !completed;++tick) {
        game.update(.1f,{});
        const auto foundations=game.underConstructionObjectIds();
        completed=std::find(foundations.begin(),foundations.end(),farm)==foundations.end();
    }
    const auto remainingFood=[&] { return game.objectResourceAmount(farm)+game.foodReserveForTesting(farm); };
    check(completed && remainingFood()>0,"A builder reaches and completes the scored farm site");
    // Keep the site and its actual obstructions while the human controls the harvest.
    check(game.transferObjectForTesting(farm,1),"Assign the completed farm to the human player");
    const auto cc=game.objectPosition(game.commandCenterId(2));
    const auto farmer=game.spawnObjectForTesting(1,83,1,cc[0]+3,cc[1]);
    check(farmer && game.issueGatherForTesting(farmer,farm),"Worker receives gather task for the newly placed farm");
    const float remaining=remainingFood();
    for(int tick=0;tick<900 && game.workerCargoForTesting(farmer)<=0.f;++tick)game.update(.1f,{});
    check(game.aiGatherTargetForTesting(farmer)==farm && game.workerCargoForTesting(farmer)>0.f &&
          remainingFood()<remaining,"The ordered worker reaches and gathers from the completed original-scored farm");
    reset();
    check(game.spawnObjectForTesting(1,83,2,x,y)!=0,"Place a player-two worker on the selected site");
    game.update(.075f,{});
    check(!game.placementValidForTesting(1,50,x,y) && game.placementFailureForTesting()==72,
          "The opposing builder blocks human placement");
    game.setLocalPlayerForTesting(2);
    check(game.placementValidForTesting(1,50,x,y),"The same builder can vacate its owner's footprint");
    std::puts("PASS: original prefab/farm scoring, placement RNG, PER construction and farm gathering");
}
