// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
[[gnu::noinline]] static void aiBuildPositionsGameplayChecks(swgb::Assets &assets) {
    swgb::Scenario scenario;scenario.map.width=scenario.map.height=64;scenario.map.tiles.resize(4096);
    scenario.nextUnitId=4;scenario.playerSlotCount=2;scenario.civilizations.fill(1);
    for(int i=0;i<2;++i) {scenario.players[i].active=scenario.players[i].human=true;
        scenario.players[i].civilization=1;scenario.players[i].diplomacy.fill(3);scenario.players[i].diplomacy[size_t(i+1)]=0;}
    for(const auto spec:std::array<std::array<int,4>,3>{{{1,109,32,32},{2,83,36,32},{3,307,36,34}}}) {
        swgb::ScenarioUnit u;u.spawnId=spec[0];u.unitId=uint16_t(spec[1]);u.x=spec[2];u.y=spec[3];u.player=2;u.state=2;scenario.units.push_back(u);
    }
    swgb::Game game(assets);std::string error;
    // The builder already stands on the unworked farm when the order arrives.
    for (float side:{-1.f,1.f}) {
        check(game.initScenario(scenario,&error),error.c_str());
        const float x=17.5f+side*1.4f;
        const auto builder=game.spawnObjectForTesting(1,83,1,x,40.5f);
        const auto site=game.spawnFoundationForTesting(1,50,1,17.5f,40.5f,{builder});
        check(site && game.objectBuildingTarget(builder,site),"Assign a builder already inside the farm");
        for (int tick=0;tick<3;++tick) game.update(.075f,{});
        const auto p=game.objectPosition(builder);
        check(std::abs(p[0]-x)<.001f && std::abs(p[1]-40.5f)<.001f,
              "Builder already in range starts work without stepping toward the center");
        check(game.objectHitPoints(site)>1,"Adjacent builder begins construction after the order visit");
    }
    {
        swgb::Game field(assets);
        check(field.initScenario(scenario,&error),error.c_str());
        field.spawnObjectForTesting(1,109,1,25,45);
        const auto builder=field.spawnObjectForTesting(1,83,1,27.4f,45.94f);
        const auto site=field.spawnFoundationForTesting(1,68,1,15,47,{builder});
        check(site && field.objectBuildingTarget(builder,site),"Build a food depot beyond the command center");
        bool corner=false,waypoint=false;
        for (int tick=0;tick<100;++tick) {
            field.update(.075f,{});
            const auto p=field.objectPosition(builder);
            corner |= std::hypot(p[0]-27.2f,p[1]-47.2f)<.001f;
            waypoint |= std::hypot(p[0]-23.5f,p[1]-47.5f)<.001f;
        }
        check(corner && waypoint,"The builder rounds the command center before reaching its regional waypoint");
    }
    // Approach the opposite face from either side of the Command Center.
    for (float side:{-1.f,1.f}) {
        check(game.initScenario(scenario,&error),error.c_str());
        game.spawnObjectForTesting(1,109,1,17,44);
        const auto builder=game.spawnObjectForTesting(1,83,1,17+side*1.25f,46.75f);
        const auto site=game.spawnFoundationForTesting(1,50,1,17-side*.5f,40.5f,{builder});
        check(site && game.objectBuildingTarget(builder,site),"Assign a foundation across the Command Center");
        for (int tick=0;tick<45;++tick) game.update(.075f,{});
        const auto p=game.objectPosition(builder);
        check(std::abs(p[0]-(17+side*2.2f))<.001f && p[1]<46.f && p[1]>42.f,
              "Builder follows the Command Center edge with worker clearance between turns");
        for (int tick=0;tick<150 && game.objectHitPoints(site)<=1;++tick) game.update(.075f,{});
        check(game.objectHitPoints(site)>1,"Builder reaches the foundation after both turns");
    }
    {
        check(game.initScenario(scenario,&error),error.c_str());
        game.spawnObjectForTesting(1,109,1,17,44);
        const auto farmer=game.spawnObjectForTesting(1,83,1,17,41);
        const auto builder=game.spawnObjectForTesting(1,83,1,22.7f,43.6f);
        const auto field=game.spawnObjectForTesting(1,50,1,16.5f,40.5f);
        game.setObjectResourceForTesting(field,300);
        check(game.issueGatherForTesting(farmer,field),"Assign the field beside the Command Center");
        // Start the crossing as the farmer changes work points beside the depot.
        for(int tick=0;tick<257;++tick)game.update(.075f,{});
        const auto site=game.spawnFoundationForTesting(1,50,1,13.5f,42.5f,{builder});
        for(int tick=0;tick<300 && game.objectHitPoints(site)<=1;++tick)game.update(.075f,{});
        check(game.objectHitPoints(site)>1 && game.aiGatherTargetForTesting(farmer)==field,
              "Builder passes a repeatedly yielding farmer without interrupting field work");
    }
    const auto count=[&](int player) {const auto &slots=game.aiBuildPositionsForTesting(player).slots();
        return std::count_if(slots.begin(),slots.end(),[](const auto &p){return p.prototype!=-1;});};
    const auto status=[&](int player,int prototype,float x,float y) {
        for(const auto &p:game.aiBuildPositionsForTesting(player).slots())
            if(p.prototype==prototype && p.x==uint8_t(int(64-y)) && p.y==uint8_t(int(x)))return int(p.status);
        return -1;
    };
    const auto reset=[&] {
        check(game.initScenario(scenario,&error),error.c_str());game.setLocalPlayerForTesting(2);
        check(game.loadAiSourceForTesting(2,"placement-registry","",{},&error),error.c_str());
        for(int type=0;type<4;++type)game.setResourceForTesting(2,type,1000);
    };
    {
        reset();
        const auto wildlife=game.spawnObjectForTesting(0,1249,0,15.05562f,17.29081f);
        const auto animal=game.spawnObjectForTesting(0,1249,1,20.f,20.f);
        game.update(.075f,{});
        check(wildlife && animal && game.placementValidForTesting(1,562,16,16),
              "Living Gaia wildlife can vacate the footprint of a proposed depot");
        check(game.moveObjectForTesting(animal,17.41f,17.41f) && !game.placementValidForTesting(1,562,16,16),
              "An enemy unit overlapping both axes blocks the corner of a Carbon Processing Center");
        check(game.moveObjectForTesting(animal,17.5f,16.f) && game.placementValidForTesting(1,562,16,16),
              "An exact face contact leaves the depot site available");
        check(game.moveObjectForTesting(animal,17.499f,16.f) && !game.placementValidForTesting(1,562,16,16),
              "An enemy unit just inside the face obstructs the depot");
    }
    {
        reset();
        const auto scout=game.spawnObjectForTesting(1,550,2,12,16);
        const auto builder=game.spawnObjectForTesting(1,83,2,22,18);
        const auto site=game.spawnFoundationForTesting(1,70,2,16,16,{builder});
        check(site && !game.placementValidForTesting(1,70,16,16),
              "An untouched prefab reserves the building site");
        const auto canCross=[&] {
            return game.segmentClearForTesting(scout,12,16,20,16) &&
                   game.positionPassableForTesting(scout,16,16);
        };
        for (int step=0;step<220 && game.objectHitPoints(site)==1.f;++step) {
            check(canCross(),"Scouts can cross the prefab until the builder's first work");
            game.update(.075f,{});
        }
        check(game.objectHitPoints(site)>1.f && !game.segmentClearForTesting(scout,12,16,20,16) &&
              !game.positionPassableForTesting(scout,16,16),
              "The first construction work registers the prefab footprint for movement");
    }
    {
        auto field=scenario;
        field.units.clear();
        check(game.initScenario(field,&error),error.c_str());
        const auto builder=game.spawnObjectForTesting(1,83,2,7.5f,14.5f);
        check(builder && game.spawnObjectForTesting(0,350,0,6.5f,14.5f) &&
              game.spawnFoundationForTesting(1,70,2,4,16,{builder}),"Place a tree on the prefab approach");
        bool reachedCorner=false;
        for (int step=0;step<60;++step) {
            game.update(.075f,{});
            const auto pos=game.objectPosition(builder);
            reachedCorner |= std::hypot(pos[0]-7.2f,pos[1]-15.2f)<.00001f;
        }
        check(reachedCorner,"The builder reaches the expanded tree corner before turning toward its prefab");
    }
    reset();const auto home=game.objectPosition(1);
    check(count(2)==1 && status(2,109,home[0],home[1])==1,
          "Scenario admission registers the owned building class, not worker or troop classes");
    const auto foundation=game.spawnFoundationForTesting(1,70,2,42,42,{2});
    check(foundation && status(2,70,42,42)==1,"Foundation factory registers status1 before completion");
    check(game.completeFoundationForTesting(foundation),"Finish foundation work");
    game.update(0,{});
    const auto remainingFoundations=game.underConstructionObjectIds();
    check(std::find(remainingFoundations.begin(),remainingFoundations.end(),foundation)==remainingFoundations.end() &&
          game.objectActive(foundation) && status(2,70,42,42)==1,
          "Actual completion callback retains the original planned-position record");
    // The existing prefab is at original (22,42). All four integer sites touch its edge;
    // the master's half-tile probe overlaps it only from the negative side of each axis.
    for(const auto &delta:std::array<std::array<int,2>,4>{{{-2,0},{0,-2},{2,0},{0,2}}}) {
        swgb::AiBuildSearch site;
        site.grid.emplace(64,10);
        site.stage=swgb::AiBuildSearch::Stage::Complete;
        site.originX=22+delta[0];site.originY=42+delta[1];
        float x=-1,y=-1;
        const int result=game.chooseAiPrefabPositionForTesting(2,assets.dat().civs[1].units[70],x,y,&error,&site,1000);
        if(delta[0]<0 || delta[1]<0)
            check(result==0 && x==-1 && y==-1,"Half-tile master probe rejects the adjacent prefab overlap");
        else
            check(result==1 && x==42+delta[1] && y==42-delta[0],"Clear half-tile probe returns the snapped build order");
    }
    check(game.damageObjectForTesting(foundation,100000) && status(2,70,42,42)==1,
          "Ordinary death does not delete planned-position history");
    check(game.transferObjectForTesting(1,1) && status(1,109,home[0],home[1])==1 && status(2,109,home[0],home[1])==1,
          "New ownership admits a position while old-owner history persists");
    game.setAiBuildPositionForTesting(2,109,int(64-home[1]),int(home[0]),2);
    const auto before=count(2);
    check(game.loadAiSourceForTesting(2,"placement-registry-reload","",{},&error),error.c_str());
    check(count(2)==before && status(2,109,home[0],home[1])==2,
          "PER reload preserves status and order without live-object re-registration");
    reset();check(count(2)==1 && status(2,70,42,42)==-1,"Fresh world clears obsolete planned positions");
    const auto &prefab=assets.dat().civs[1].units[70];
    check(game.admitAiBuildForTesting(2,prefab),"Admit a real request for feedback checks");
    game.failAiBuildRequestForTesting(2,0,1,52,52);
    check(status(2,70,52,52)==-1,"Execution feedback never inserts a missing position");
    game.setAiBuildPositionForTesting(2,70,12,52,1);
    game.failAiBuildRequestForTesting(2,0,6,52,52);
    check(status(2,70,52,52)==2,"Cancellation feedback updates an existing key to status2");
    game.failAiBuildRequestForTesting(2,0,-1,52,52);
    check(status(2,70,52,52)==0,"Original minus-one feedback restores a preset status0");
    float x=-1,y=-1;game.seedLegacyRandomForTesting(12345);
    check(game.chooseAiPrefabPositionForTesting(2,prefab,x,y,&error)==1 && x==52 && y==52 &&
          game.legacyRandomForTesting()==12345 && status(2,70,52,52)==1,
          "First status0 preset is consumed before fresh-search RNG and uses normal final-center snapping");
    reset();check(game.admitAiBuildForTesting(2,prefab),"Admit unreachable construction request");
    game.setAiBuildPositionForTesting(2,70,12,52,0);
    // Enclose the selected worker without occupying the requested foundation.
    const auto trapped=game.objectPosition(2);
    for(int dy=-2;dy<=2;++dy)for(int dx=-2;dx<=2;++dx)
        if(std::abs(dx)==2 || std::abs(dy)==2)
            check(game.setTerrainForTesting(int(trapped[0])+dx,int(trapped[1])+dy,1),"Enclose builder with impassable water");
    game.updateAiBuildRequestsForTesting(2);
    check(status(2,70,52,52)==2 && game.underConstructionObjectIds().empty(),
          "Selected builder failure inserts tactical rejection without dispatching a partial route");
    reset();check(game.admitAiBuildForTesting(2,prefab),"Admit normal construction for cancellation lifecycle");
    game.updateAiBuildRequestsForTesting(2);game.update(0,{});
    uint32_t built=0;for(auto id:game.underConstructionObjectIds())if(game.objectUnitId(id)==70)built=id;
    check(built!=0,"World command admits a registered foundation");const auto at=game.objectPosition(built);
    check(status(2,70,at[0],at[1])==1 && game.selectObjectForTesting(built) && game.destroyLastSelectedForTesting(),
          "Cancel the actual queued foundation through the ordinary UI command");
    check(status(2,70,at[0],at[1])==2,"Actual cancellation updates the registered position and retains history");
    check(game.initAridSkirmish(1,&error),error.c_str());
    for(int player:{1,2}) {const auto p=game.objectPosition(game.commandCenterId(player));
        bool found=false;for(const auto &record:game.aiBuildPositionsForTesting(player).slots())
            if(record.prototype==109 && record.x==uint8_t(int(120-p[1])) && record.y==uint8_t(int(p[0])) && record.status==1)found=true;
        check(found,"RMS startup, AI installation and playable activation preserve owned admissions");}
    // The only buildable island is within the AI search radius, outside P2's sight.
    scenario.units.clear();
    scenario.map.tiles.assign(64*64,{1,0});
    for(int oy=30;oy<35;++oy) for(int ox=44;ox<49;++ox)
        scenario.map.tiles[size_t(oy)*64+ox].terrain=0;
    reset();
    game.setInitiallyExploredForTesting(false);
    check(game.spawnObjectForTesting(1,83,2,32,32)!=0,"Place P2's worker at the search origin");
    check(game.spawnObjectForTesting(1,550,1,32,18)!=0,"Opponent sees the buildable island");
    game.updatePaused(0,{});
    check(game.chooseAiPrefabPositionForTesting(2,prefab,x,y,&error)==0,
          "The opponent's sight cannot admit an unexplored prefab site");
    const auto scout=game.spawnObjectForTesting(1,550,2,32,18);
    game.updatePaused(0,{});
    check(scout && game.moveObjectForTesting(scout,4,4),"Scout the island and leave it");
    game.updatePaused(0,{});
    check(game.chooseAiPrefabPositionForTesting(2,prefab,x,y,&error)==1 && y<=21 && y>=15,
          "A previously explored island stays eligible after the scout leaves");
    std::puts("PASS: planned-position admission, completion, death, ownership, feedback, presets and session lifetime");
}

[[gnu::noinline]] static void aiResourceGridGameplayChecks(swgb::Assets &assets) {
    swgb::Scenario scenario;scenario.map.width=scenario.map.height=64;scenario.map.tiles.resize(4096);
    scenario.nextUnitId=1;scenario.playerSlotCount=2;scenario.civilizations.fill(1);
    for(int i=0;i<2;++i) {scenario.players[i].active=scenario.players[i].human=true;scenario.players[i].civilization=1;
        scenario.players[i].diplomacy.fill(3);scenario.players[i].diplomacy[size_t(i+1)]=0;}
    swgb::Game game(assets);std::string error;
    {
        check(game.initScenario(scenario,&error),error.c_str());
        const auto worker=game.spawnObjectForTesting(1,83,2,8.5f,8.5f);
        const auto prefab=game.spawnFoundationForTesting(1,70,2,10,8.5f,{worker});
        check(worker && prefab,"Place the one-builder prefab");
        for (int step=0; step<30; ++step) game.update(.075f,{});
        const int workingGraphic=game.objectGraphicForTesting(worker);
        check(game.objectHitPoints(prefab)>1 && game.setConstructionProgressForTesting(prefab,.999f),
              "The worker has begun crediting construction");
        game.seedLegacyRandomForTesting(12459);
        game.update(.075f,{});
        check(game.underConstructionObjectCount()==0 && game.objectInitialFrameForTesting(prefab)==0 &&
              game.objectGraphicForTesting(worker)==workingGraphic && game.objectTaskReferencesForTesting(prefab)==1 &&
              game.legacyRandomForTesting()==550832317,
              "Completion preserves the building variant and consumes the sprite and terrain draws on the builder turn");
        game.seedLegacyRandomForTesting(12459);
        game.update(.075f,{});
        check(game.objectGraphicForTesting(worker)!=workingGraphic && game.objectTaskReferencesForTesting(prefab)==0 &&
              game.legacyRandomForTesting()==710914041,
              "The next builder update releases the prefab and installs the standing sprite once");
    }
    enum class Site { None, Prefab, EmptyFarm, StaffedFarm };
    for (Site site : {Site::None,Site::Prefab,Site::EmptyFarm,Site::StaffedFarm}) {
        auto computer=scenario;
        computer.players[1].human=false;
        check(game.initScenario(computer,&error),error.c_str());
        check(game.loadAiSourceForTesting(2,"builder-retirement","",{},&error),error.c_str());
        const auto worker=game.spawnObjectForTesting(1,83,2,8.5f,8.5f);
        const auto prefab=game.spawnFoundationForTesting(1,70,2,10,8.5f,{worker});
        for (int step=0; step<40 && (game.objectHitPoints(prefab)<=1 || game.selectedActorOwnerForTesting()!=2); ++step)
            game.update(.075f,{});
        check(game.objectHitPoints(prefab)>1 && game.selectedActorOwnerForTesting()==2 &&
              game.setConstructionProgressForTesting(prefab,.999f),"Align a computer builder with its owner turn");
        const bool hasNextSite=site!=Site::None;
        const bool staffed=site==Site::StaffedFarm;
        const auto farmer=staffed ? game.spawnObjectForTesting(1,83,2,5.5f,11.5f) : 0;
        uint32_t next=0;
        if (site==Site::Prefab) next=game.spawnFoundationForTesting(1,70,2,7,10,{});
        else if (hasNextSite) {
            std::vector<uint32_t> builders;
            if (staffed) builders.push_back(farmer);
            next=game.spawnFoundationForTesting(1,50,2,7.5f,11.5f,builders);
        }
        const auto enemy = game.spawnFoundationForTesting(1,70,1,7,7,{});
        check(enemy && (!hasNextSite || next),"Place nearby foundations for the completed-build search");
        const int workingGraphic=game.objectGraphicForTesting(worker);
        game.update(.075f,{});
        game.update(.075f,{});
        check(game.objectGraphicForTesting(worker)!=workingGraphic && game.objectTaskReferencesForTesting(prefab)==1,
              "The standing computer builder still owns its completed construction task");
        game.update(.075f,{});
        check(game.selectedActorOwnerForTesting()==2 && game.objectTaskReferencesForTesting(prefab)==1,
              "The construction target survives intervening owner turns");
        game.update(.075f,{});
        check(game.objectTaskReferencesForTesting(prefab)==0,"The computer retires construction on its own actor turn");
        check(game.objectTaskReferencesForTesting(enemy)==0 && (!hasNextSite || game.constructionBuilderId(next)==(staffed ? farmer : worker)),
              "A computer builder can continue at a nearby owned foundation");
        if (hasNextSite)
            check(game.objectTaskReferencesForTesting(next)==1,"A staffed field keeps its sole builder");
    }
    for (bool stopFirst : {false,true}) {
        check(game.initScenario(scenario,&error),error.c_str());
        const auto first=game.spawnObjectForTesting(1,83,2,35.5f,32.5f);
        const auto second=game.spawnObjectForTesting(1,83,2,36.5f,33.5f);
        const auto field=game.spawnFoundationForTesting(1,50,2,32.5f,32.5f,{first,second});
        check(first && second && field && game.constructionBuilderId(field)==first &&
              game.objectBuildingTarget(second,field),"Both assigned builders are approaching the field");
        const auto remaining=stopFirst ? second : first;
        check(game.stopUnitForTesting(stopFirst ? first : second) &&
              game.objectBuildingTarget(remaining,field) && game.constructionBuilderId(field)==remaining,
              "The field still reports its remaining builder when either worker leaves");
        check(game.stopUnitForTesting(remaining) && !game.constructionBuilderId(field),
              "The field has no builder after both workers leave");
    }
    for (bool human : {false,true}) {
        auto setup=scenario;
        setup.players[1].human=human;
        check(game.initScenario(setup,&error),error.c_str());
        if (!human) check(game.loadAiSourceForTesting(2,"farm-completion","",{},&error),error.c_str());
        const auto first=game.spawnObjectForTesting(1,83,2,35.5f,32.5f);
        const auto second=game.spawnObjectForTesting(1,83,2,36.5f,33.5f);
        const auto field=game.spawnFoundationForTesting(1,50,2,32.5f,32.5f,{first,second});
        check(first && second && field && game.objectTaskReferencesForTesting(field)==2 &&
              game.completeFoundationForTesting(field),"Finish a field while both builders are approaching");
        for (int tick=0;tick<126;++tick) {
            game.update(.075f,{});
            const int claims=int(game.aiGatherTargetForTesting(first)==field)+int(game.aiGatherTargetForTesting(second)==field);
            check(claims<=1,"Only one builder can inherit the harvest order");
        }
        check(game.objectCarriedAmount(first)+game.objectCarriedAmount(second)>0,
              "One builder starts harvesting after the field is complete");
    }
    for(bool upgraded:{false,true})for(const auto pair:std::array<std::array<int,2>,4>{{{68,59},{562,348},{323,66},{584,102}}}) {
        check(game.initScenario(scenario,&error),error.c_str());game.setLocalPlayerForTesting(2);
        check(game.spawnObjectForTesting(1,109,2,32,32) && game.spawnObjectForTesting(1,83,2,35,32),"Original grid home and builder");
        const auto observer=game.spawnObjectForTesting(1,83,2,42,32);
        const auto known=game.spawnObjectForTesting(0,pair[1],0,44.5f,32.5f);
        const auto unknown=game.spawnObjectForTesting(0,pair[1],0,15.5f,10.5f);
        check(observer && known && unknown,"Grid resource knowledge fixture");
        if(upgraded)check(game.researchTechnologyForTesting(2,1),"Real age-up keeps original depot category");
        for(int type=0;type<4;++type)game.setResourceForTesting(2,type,1000);
        const auto source="(defrule (true) => (set-strategic-number 117 100) (disable-self))\n"
            "(defrule (game-time > 1) (can-build "+std::to_string(pair[0])+") => (build "+std::to_string(pair[0])+") (disable-self))";
        check(game.loadAiSourceForTesting(2,"original-resource-grid",source,{},&error),error.c_str());
        game.update(0,{});game.updateAiGatherersForTesting(2);
        check(game.economyForTesting(2).resourceSlots.count(known) && !game.economyForTesting(2).resourceSlots.count(unknown),
              "Original resource grid only receives admitted known IDs");
        check(game.moveObjectForTesting(observer,4,4),"Hide stationary known resource");game.updatePaused(0,{});
        float x=-1,y=-1;const auto *unit=game.unitPrototypeForTesting(2,pair[0]);
        check(game.chooseAiPrefabPositionForTesting(2,*unit,x,y,&error)==1,error.c_str());
        check(std::hypot(x-44.5f,y-32.5f)<8,"Original scoring attracts the depot to a hidden but previously observed compatible resource");
        uint32_t foundation=0;
        for(int tick=0;tick<100 && !foundation;++tick) {game.update(.05f,{});
            for(auto id:game.underConstructionObjectIds())if(game.objectUnitId(id)==pair[0])foundation=id;}
        check(foundation!=0,"Normal PER construction uses the original supported category grid");
        const auto placed=game.objectPosition(foundation);
        check(std::hypot(placed[0]-44.5f,placed[1]-32.5f)<8 && !game.economyForTesting(2).resourceSlots.count(unknown),
              "Actual foundation follows original known-resource scoring without discovering hidden decoy");
    }
    check(game.initScenario(scenario,&error),error.c_str());game.setLocalPlayerForTesting(2);
    check(game.spawnObjectForTesting(1,109,2,16,16) && game.spawnObjectForTesting(1,83,2,19,16) &&
          game.spawnObjectForTesting(1,83,2,44,44),"Food completion gate has actual owner and observers");
    const auto animal=game.spawnObjectForTesting(0,48,0,46,44);
    const auto &animalMaster=assets.dat().civs[0].units[48];
    check(animal && (animalMaster.cls==4 || animalMaster.cls==5 || animalMaster.cls==60),
          "Actual animal prototype exercises completed-food-depot resource halo");
    check(game.loadAiSourceForTesting(2,"food-depot-completion","(defrule (true) => (set-strategic-number 117 100) (disable-self))",{},&error),error.c_str());
    game.update(0,{});game.updateAiGatherersForTesting(2);
    check(game.economyForTesting(2).resourceSlots.count(animal),"Animal is admitted through actual visibility knowledge");
    const auto firstDepot=game.spawnFoundationForTesting(1,68,2,8,50,{});
    check(firstDepot && game.aiObjectCountForTesting(2,"68",false)==0,
          "A real unfinished food depot does not enable animal attraction");
    float beforeX=-1,beforeY=-1,afterX=-1,afterY=-1;
    const auto *food=game.unitPrototypeForTesting(2,68);
    game.seedLegacyRandomForTesting(12345);
    check(game.chooseAiPrefabPositionForTesting(2,*food,beforeX,beforeY,&error)==1,error.c_str());
    check(game.completeFoundationForTesting(firstDepot),"Complete the real first food depot");game.update(0,{});
    check(game.aiObjectCountForTesting(2,"68",false)==1,"Actual completion updates original prototype68 current count");
    game.seedLegacyRandomForTesting(12345);
    check(game.chooseAiPrefabPositionForTesting(2,*food,afterX,afterY,&error)==1,error.c_str());
    // Original attraction expands a rectangle, not a Euclidean circle.
    const auto inAnimalHalo=[](float x,float y) {return std::abs(x-46.f)<=5 && std::abs(y-44.f)<=5;};
    check(inAnimalHalo(afterX,afterY) && !inAnimalHalo(beforeX,beforeY),
          "Real food-depot completion activates original animal attraction in production placement");
    {
        auto terrain=scenario;terrain.units.clear();
        check(game.initScenario(terrain,&error),error.c_str());
        const auto first=game.spawnObjectForTesting(1,83,1,28.5f,30.5f);
        const auto second=game.spawnObjectForTesting(1,83,2,32.5f,30.5f);
        check(game.pathReachesForTesting(first,30.5f,30.5f) &&
              game.pathReachesForTesting(second,30.5f,30.5f) && game.pathGridCountForTesting()==1,
              "Two owners share their worker footprint grid on open ground");
        const auto gate=game.spawnObjectForTesting(1,64,1,30.5f,30.5f);
        game.setDiplomacyForTesting(1,2,3);
        check(gate && game.pathReachesForTesting(first,30.5f,30.5f) &&
              !game.pathReachesForTesting(second,30.5f,30.5f),
              "A newly placed gate splits cached access by owner");
        game.setDiplomacyForTesting(1,2,0);
        check(game.pathReachesForTesting(second,30.5f,30.5f),"Allied gate access follows the owner's stance");
        check(game.setGateLockedForTesting(gate,true) && !game.pathReachesForTesting(first,30.5f,30.5f),
              "Locking a gate invalidates its owner's path grid");
        game.setDiplomacyForTesting(2,1,3);
        check(game.setGateLockedForTesting(gate,false) && game.pathReachesForTesting(first,30.5f,30.5f) &&
              game.transferObjectForTesting(gate,2) && !game.pathReachesForTesting(first,30.5f,30.5f) &&
              game.pathReachesForTesting(second,30.5f,30.5f),"A transferred gate admits its new owner");
        check(game.damageObjectForTesting(gate,100000) && game.pathReachesForTesting(second,30.5f,30.5f),
              "Removing the gate restores access");
    }
    {
        auto commands=scenario;commands.units.clear();
        check(game.initScenario(commands,&error),error.c_str());
        const auto first=game.spawnObjectForTesting(1,83,1,12,12);
        const auto second=game.spawnObjectForTesting(1,83,1,9,12);
        const auto farm=game.spawnObjectForTesting(1,50,1,16,12);
        game.setObjectResourceForTesting(farm,300);
        check(game.queueAiGatherForTesting(first,farm) && !game.queueAiGatherForTesting(second,farm),
              "A pending AI assignment reserves its farm without a live task");
        game.updatePaused(.075f,{});
        check(!game.objectTaskReferencesForTesting(farm) && !game.queueAiGatherForTesting(second,farm),
              "Pause retains a pending farm claim without starting work");
        check(game.transferObjectForTesting(first,2),"Invalidate the first queued assignment");
        game.update(.075f,{});
        check(game.queueAiGatherForTesting(second,farm),"Rejected dispatch releases the farm");
        game.update(.075f,{});
        check(game.aiGatherTargetForTesting(second)==farm,"The replacement worker receives the assignment");
    }
    for (bool transfer : {false,true}) {
        auto commands=scenario;
        commands.units.clear();
        commands.players[0].human=commands.players[1].human=true;
        check(game.initScenario(commands,&error),error.c_str());
        const auto queued=game.spawnObjectForTesting(1,83,1,12,12);
        const auto manual=game.spawnObjectForTesting(1,83,1,9,12);
        const auto farm=game.spawnObjectForTesting(1,50,1,16,12);
        game.setObjectResourceForTesting(farm,300);
        check(game.queueAiGatherForTesting(queued,farm),"Reserve an unclaimed field");
        if (transfer)
            check(game.transferObjectForTesting(farm,2),"Transfer the farm before dispatch");
        else
            check(game.issueGatherForTesting(manual,farm),"A direct order can claim a pending field");
        game.update(.075f,{});
        check(!game.aiGatherTargetForTesting(queued),"A stale automatic order must not take the field");
        if (transfer) {
            check(game.objectPlayer(farm)==2 && game.transferObjectForTesting(farm,1),
                  "The stale order leaves the new owner in control");
        } else {
            check(game.aiGatherTargetForTesting(manual)==farm && !game.queueAiGatherForTesting(queued,farm),
                  "A live gather order excludes a second automatic assignment");
            check(game.stopUnitForTesting(manual),"Release the manual field assignment");
        }
        check(game.queueAiGatherForTesting(queued,farm),"A rejected order leaves no stale reservation");
    }
    {
        auto commands=scenario;commands.units.clear();
        commands.players[0].human=commands.players[1].human=true;
        check(game.initScenario(commands,&error),error.c_str());
        const auto first=game.spawnObjectForTesting(1,83,1,16,16);
        const auto second=game.spawnObjectForTesting(1,83,1,13,16);
        const auto depleted=game.spawnObjectForTesting(1,50,1,16,16);
        const auto occupied=game.spawnObjectForTesting(1,50,1,13,16);
        const auto spare=game.spawnObjectForTesting(1,50,1,21,16);
        for(auto farm:{depleted,occupied,spare}) game.setObjectResourceForTesting(farm,50);
        check(game.issueGatherForTesting(first,depleted) && game.issueGatherForTesting(second,occupied),
              "Assign two neighboring fields");
        for(int i=0;i<120;++i) game.update(1.f/30,{});
        game.setFoodReserveForTesting(depleted,0);
        game.setObjectResourceForTesting(depleted,0);
        for(int i=0;i<120;++i) {
            game.update(1.f/30,{});
            check(game.aiGatherTargetForTesting(first)!=occupied,"Farm exhaustion must not displace another farmer");
        }
        check(game.aiGatherTargetForTesting(first)==spare && game.aiGatherTargetForTesting(second)==occupied,
              "An exhausted farm redirects its worker to a nearby free field");
    }
    {
        auto commands=scenario;commands.units.clear();
        commands.players[0].human=commands.players[1].human=true;
        check(game.initScenario(commands,&error),error.c_str());
        const auto first=game.spawnObjectForTesting(1,83,1,12,12);
        const auto second=game.spawnObjectForTesting(1,83,1,9,12);
        const auto tree=game.spawnObjectForTesting(0,349,0,15,12);
        const auto foreign=game.spawnObjectForTesting(1,833,2,30,30);
        check(!game.queueAiGatherForTesting(first,foreign) && game.queueAiGatherForTesting(first,tree) &&
              game.queueAiGatherForTesting(second,tree),"Gather admission checks ownership before recording orders");
        check(game.transferObjectForTesting(second,2),"Change the second worker's owner before command execution");
        game.updatePaused(.075f,{});
        check(!game.aiGatherTargetForTesting(first) && !game.aiGatherTargetForTesting(second),
              "Recorded gather orders wait through pause for the next world update");
        game.update(.075f,{});
        check(game.aiGatherTargetForTesting(first)==tree && !game.aiGatherTargetForTesting(second),
              "World command drain assigns the tree only to the still-owned worker");
    }
    {
        swgb::Scenario forest;
        forest.map.width=forest.map.height=120;
        forest.map.tiles.resize(120*120);
        forest.nextUnitId=1;
        forest.playerSlotCount=2;
        forest.civilizations.fill(1);
        check(game.initScenario(forest,&error),error.c_str());
        check(game.loadAiSourceForTesting(2,"herd-turn","",{},&error),error.c_str());
        game.spawnObjectForTesting(1,109,2,82,106);
        for (int tree=0;tree<5;++tree)
            game.spawnObjectForTesting(0,350,0,96.5f,92.5f-tree);
        const auto herd=game.spawnObjectForTesting(0,594,0,103.5f,82.5f);
        game.spawnObjectForTesting(1,550,2,104.5f,81.f);
        for (int tick=0;tick<158;++tick) game.update(.075f,{});
        const auto position=game.objectPosition(herd);
        check(std::abs(position[0]-98.46181488f)<.000003f &&
              std::abs((120.f-position[1])-31.34719849f)<.000003f,
              "A herded animal keeps its incoming heading on a previously predicted corner correction");
    }
    {
        swgb::Scenario clearing;
        clearing.map.width=clearing.map.height=32;
        clearing.map.tiles.resize(32*32);
        clearing.nextUnitId=1;
        clearing.playerSlotCount=2;
        clearing.civilizations.fill(1);
        for (int i=0;i<2;++i) {
            clearing.players[i].active=true;
            clearing.players[i].civilization=1;
            clearing.players[i].diplomacy.fill(3);
            clearing.players[i].diplomacy[i+1]=0;
        }
        clearing.players[0].human=true;
        check(game.initScenario(clearing,&error),error.c_str());
        check(game.loadAiSourceForTesting(2,"depot-contact","",{},&error),error.c_str());
        game.spawnObjectForTesting(1,109,2,14,11);
        const auto scout=game.spawnObjectForTesting(1,550,2,5.5f,11.5f);
        game.spawnObjectForTesting(0,350,0,8.5f,14.5f);
        game.spawnObjectForTesting(0,350,0,10.5f,11.5f);
        std::array<uint32_t,12> herd;
        for (size_t i=0;i<herd.size();++i)
            herd[i]=game.spawnObjectForTesting(0,833,0,2.5f+float(i/4),17.5f-float(i%4));
        game.issueExploreForTesting(scout,4,21,true);
        for (int tick=0;tick<187;++tick) game.update(.075f,{});
        const auto arrival=game.objectPosition(herd[7]);
        check(game.objectGraphicForTesting(herd[7])==5,
              "A herded animal keeps its walking graphic while a peer blocks its depot arrival");
        for (int tick=0;tick<5;++tick) game.update(.075f,{});
        check(game.objectGraphicForTesting(herd[7])==1 && game.objectPosition(herd[7])==arrival,
              "The animal confirms its depot arrival on the next clear path check");
    }
    // In the original Arid opening the scout claims one Bantha directly.
    // The other is inside that animal's sight but outside the scout's capture square.
    {
        check(game.initAridSkirmish(13047,&error,false,75,true,1,1,6351),error.c_str());
        int direct=-1,neighbor=-1;
        for (const auto id : game.activeObjectIdsForTesting()) {
            if (game.objectUnitId(id)!=833) continue;
            const auto position=game.physicalPositionForTesting(id);
            if (position==std::array<float,2>{77.5f,99.5f}) direct=game.objectPlayer(id);
            if (position==std::array<float,2>{76.5f,97.5f}) neighbor=game.objectPlayer(id);
        }
        check(direct==2,"The scout directly captures nearby livestock during map setup");
        check(neighbor==0,"Livestock cannot chain captures before player sight masks are active");
    }
    // Original 565410 permits square-corner captures and retains an occupied herd.
    {
        auto captureScenario=scenario;
        captureScenario.units.clear();
        captureScenario.players[0].human=captureScenario.players[1].human=true;
        check(game.initScenario(captureScenario,&error),error.c_str());
        const auto defended=game.spawnObjectForTesting(1,833,2,12.5f,12.5f);
        const auto inCorner=game.spawnObjectForTesting(0,833,0,32.5f,32.5f);
        const auto nearCenter=game.spawnObjectForTesting(1,833,2,48.5f,48.5f);
        check(game.spawnObjectForTesting(1,83,2,15.5f,15.5f) &&
              game.spawnObjectForTesting(1,550,1,12.5f,13.5f) &&
              game.spawnObjectForTesting(1,550,1,35.5f,35.5f) &&
              game.spawnObjectForTesting(1,109,2,49,48) &&
              game.spawnObjectForTesting(1,550,1,51.5f,51.5f),"Place three independent capture contests");
        game.update(.1f,{});
        check(game.objectPlayer(inCorner)==0 && game.objectPlayer(nearCenter)==2,
              "Newly spawned livestock install the herd action before checking nearby units");
        game.update(.1f,{});
        check(game.objectPlayer(defended)==2,"A farther eligible defender prevents capture");
        check(game.objectPlayer(inCorner)==1,"A scout on the diagonal edge captures Gaia livestock");
        check(game.objectPlayer(nearCenter)==1,"The Command Center alone cannot guard an owned herd");

        check(game.initScenario(captureScenario,&error),error.c_str());
        const auto neutral=game.spawnObjectForTesting(0,833,0,16.5f,16.5f);
        const auto owned=game.spawnObjectForTesting(1,833,2,48.5f,48.5f);
        game.update(.075f,{}); // Install both herd actions.
        game.update(.125f,{}); // Both animals search the empty area.
        check(game.spawnObjectForTesting(1,550,1,18.5f,16.5f) &&
              game.spawnObjectForTesting(1,550,1,50.5f,48.5f),"Scouts enter between two herd checks");
        for (float dt : {.125f,.25f,.125f}) game.update(dt,{});
        check(game.objectPlayer(neutral)==0 && game.objectPlayer(owned)==2,
              "Expiring the Gaia wait does not poll until the next action update");
        game.update(.125f,{});
        check(game.objectPlayer(neutral)==1,"A neutral animal searches again after its half-second wait");
        for (int step=0;step<3;++step) game.update(.125f,{});
        check(game.objectPlayer(owned)==2,"Owned livestock waits a full second before its next search");
        game.update(.125f,{});
        check(game.objectPlayer(owned)==1,"An unattended owned animal transfers on its next search");
    }
    scenario.players[1].human=false;
    swgb::ScenarioUnit bantha{};
    bantha.spawnId = 1;
    bantha.unitId = 833;
    bantha.state = 2;
    bantha.player = 0;
    bantha.x = 32;
    bantha.y = 30;
    scenario.units = {bantha};
    scenario.nextUnitId = 2;
    check(game.initScenario(scenario,&error),error.c_str());
    for(int player : {1,2}) {
        const float y=16.f*player;
        check(game.loadAiSourceForTesting(player,"capture-herd","",{},&error),error.c_str());
        check(game.spawnObjectForTesting(1,109,player,44,y) &&
              game.spawnObjectForTesting(1,68,player,20,y) &&
              game.spawnObjectForTesting(1,550,player,31,y),"Set up captured herd and two food sites");
    }
    const auto humanAnimal=game.spawnObjectForTesting(0,833,0,30,16);
    const auto computerAnimal = bantha.spawnId;
    const auto middle = game.spawnObjectForTesting(0, 833, 0, 27, 16);
    const auto far = game.spawnObjectForTesting(0, 833, 0, 24, 16);
    const auto isolated = game.spawnObjectForTesting(0, 833, 0, 20, 16);
    game.update(.1f, {});
    game.update(.1f, {});
    check(middle && far && isolated && game.objectPlayer(middle) == 1 &&
          game.objectPlayer(far) == 1 && game.objectPlayer(isolated) == 0,
          "Each captured animal extends sight and can capture another within three tiles");
    check(game.objectPosition(computerAnimal)[0] == 30.f,
          "Ownership transfer installs the herd action before the first displacement");
    const auto captureTimer = game.idleRandomFieldsForTesting(computerAnimal);
    for (int i = 1; i < 30; ++i) game.update(.1f, {});
    const float approachX = game.objectPosition(computerAnimal)[0];
    check(approachX < 30.f && approachX > 24.f &&
          game.idleRandomFieldsForTesting(computerAnimal)[0] > captureTimer[0],
          "Captured livestock refresh the actor timer while still walking home");
    for (int i = 30; i < 200; ++i) game.update(.1f, {});
    check(game.objectPlayer(humanAnimal)==1 && game.objectPosition(humanAnimal)[0]==30.f,
          "A human keeps control of newly captured livestock");
    check(game.objectPlayer(computerAnimal)==2 && game.objectPosition(computerAnimal)[0]<24.f,
          "A computer brings captured livestock within reach of its nearer food depot");
    scenario.units.clear();
    check(game.initScenario(scenario, &error), error.c_str());
    check(game.loadAiSourceForTesting(2, "remote-herd", "", {}, &error), error.c_str());
    check(game.spawnObjectForTesting(1,109,2,8,32) && game.spawnObjectForTesting(1,550,2,53,32),
          "Place a scout more than thirty tiles from its Command Center");
    const auto remoteAnimal = game.spawnObjectForTesting(0,833,0,52,32);
    for (int i = 0; i < 900; ++i) game.update(.1f, {});
    const auto nearHome = game.objectPosition(remoteAnimal);
    check(remoteAnimal && game.objectPlayer(remoteAnimal) == 2 &&
          std::hypot(nearHome[0] - 8.f, nearHome[1] - 32.f) < 5.f,
          "A computer brings distant captured livestock all the way back to its Command Center");
    {
        auto cluster=scenario;
        cluster.map.width=cluster.map.height=32;
        cluster.map.tiles.assign(32*32,{});
        cluster.units.clear();
        cluster.nextUnitId=1;
        check(game.initScenario(cluster,&error),error.c_str());
        check(game.loadAiSourceForTesting(2,"clustered-herd","",{},&error),error.c_str());
        game.spawnObjectForTesting(1,109,2,14,11);
        const auto scout=game.spawnObjectForTesting(1,550,2,5.5f,11.5f);
        game.spawnObjectForTesting(0,350,0,8.5f,14.5f);
        const std::array<std::array<float,2>,8> starts{{
            {12.5f,2.5f},{12.5f,4.5f},{11.5f,2.5f},{13.5f,2.5f},
            {14.5f,2.5f},{11.5f,3.5f},{12.5f,3.5f},{13.5f,3.5f}}};
        std::array<uint32_t,8> herd{};
        for (size_t i=0;i<herd.size();++i)
            herd[i]=game.spawnObjectForTesting(0,833,0,starts[i][1],32.f-starts[i][0]);
        check(game.issueExploreForTesting(scout,4,21,true),"Send the scout through the herd toward its regional goal");
        bool tookCorner=false,tookTangent=false,scoutArrived=false;
        bool atPartial=false,continuedFromPartial=false;
        for (int step=0;step<185;++step) {
            game.update(.075f,{});
            const auto lead=game.objectPosition(herd.front());
            // The first animal meets a blocked region waypoint at (16.5,6.5).
            // Its reachable point is (15.8,6.5); the next region leads diagonally home.
            if (atPartial) continuedFromPartial|=lead[0]>6.51f && 32.f-lead[1]>15.81f;
            atPartial=std::abs(lead[0]-6.5f)<.00001f && std::abs(32.f-lead[1]-15.8f)<.00001f;
            const auto scoutPosition=game.objectPosition(scout);
            scoutArrived|=scoutPosition==std::array<float,2>{4.f,21.f};
            for (const auto &animal:game.movingObjects()) {
                if (animal.spawnId==herd[2])
                    tookCorner|=std::hypot(32.f-animal.waypointY-10.8f,animal.waypointX-2.799f)<.001f;
                if (animal.spawnId==herd[6])
                    tookTangent|=std::hypot(32.f-animal.waypointY-13.92408f,animal.waypointX-4.71390f)<.002f;
            }
        }
        check(scoutArrived,"The scout reaches its original destination after rerouting through the moving herd");
        check(tookCorner,"A captured Bantha leaves the cluster around the nearest hull before a later blocked crossing");
        check(tookTangent,"A herd animal leaving a moving peer's footprint replans its intermediate waypoint");
        check(continuedFromPartial,"A herd member continues toward the next region after reaching a partial waypoint");
    }
    {
        auto flat=scenario;
        flat.map.width=flat.map.height=120;
        flat.map.tiles.assign(120*120,{});
        flat.units.clear();
        check(game.initScenario(flat,&error),error.c_str());
        check(game.loadAiSourceForTesting(2,"depot-heading","",{},&error),error.c_str());
        game.spawnObjectForTesting(1,109,2,80,14);
        game.spawnObjectForTesting(1,550,2,90.5f,12.5f);
        const auto animal=game.spawnObjectForTesting(0,833,0,87.5f,12.5f);
        auto position=game.objectPosition(animal);
        int steps=0;
        for (int tick=0;tick<200 && steps<60;++tick) {
            game.update(.075f,{});
            const auto next=game.objectPosition(animal);
            if (next!=position) ++steps;
            position=next;
        }
        check(steps==60 && std::abs((120.f-position[1])-106.882019f)<.00001f &&
              std::abs(position[0]-84.411011f)<.00001f,
              "A direct depot approach preserves the original heading and physical position across sixty steps");
    }
    {
        swgb::Scenario flat;
        flat.map.width=flat.map.height=120;
        flat.map.tiles.resize(120*120);
        flat.playerSlotCount=2;
        flat.civilizations.fill(1);
        flat.players[0].active=flat.players[0].human=true;
        flat.players[1].active=true;
        flat.players[0].civilization=flat.players[1].civilization=1;
        swgb::ScenarioUnit animal{};
        animal.unitId=833;
        animal.spawnId=1;
        animal.state=2;
        animal.x=107.5f;
        animal.y=88.9f;
        flat.units={animal};
        flat.nextUnitId=2;
        swgb::Game herd(assets);
        check(herd.initScenario(flat,&error),error.c_str());
        check(herd.loadAiSourceForTesting(2,"depot-clock","",{},&error),error.c_str());
        herd.spawnObjectForTesting(1,109,2,80,14);
        herd.spawnObjectForTesting(1,550,2,90.5f,12.5f);
        for (int tick=0;tick<131;++tick) herd.update(.075f,{});
        // Isolate the shared CRT input for the visit that runs both callbacks.
        herd.seedLegacyRandomForTesting(1);
        herd.update(.075f,{});
        const auto clock=herd.idleRandomFieldsForTesting(animal.spawnId);
        check(clock[0]==9900 && clock[1]==755,
              "The return-home child draws its standing animation before the coincident ActorAI timer");
    }
    // Original flat 32x32 searches to a Command Center at (14,10), in original axes.
    {
        auto routes=scenario;
        routes.map.width=routes.map.height=32;
        routes.map.tiles.assign(32*32,{});
        routes.units.clear();
        routes.nextUnitId=1;
        check(game.initScenario(routes,&error),error.c_str());
        check(game.loadAiSourceForTesting(2,"clear-herd-return","",{},&error),error.c_str());
        const auto shortHerd=game.spawnObjectForTesting(0,833,0,23.5f,16.5f);
        check(shortHerd && game.spawnObjectForTesting(1,109,2,16,14) &&
              game.spawnObjectForTesting(1,550,2,25.5f,17.5f),"Capture livestock across a clear diagonal");
        const auto origin=game.objectPosition(shortHerd);
        for (int tick=0;tick<30 && game.objectPosition(shortHerd)==origin;++tick) game.update(.075f,{});
        const auto firstStep=game.objectPosition(shortHerd);
        check(std::abs(firstStep[0]-23.450195f)<.00002f && std::abs(firstStep[1]-16.483398f)<.00002f,
              "A clear short herd return heads for the depot center on its first step");
        check(game.initScenario(routes,&error),error.c_str());
        check(game.loadAiSourceForTesting(2,"crossing-herds","",{},&error),error.c_str());
        game.spawnObjectForTesting(1,109,2,12,14);
        game.spawnObjectForTesting(0,833,0,19.5f,15.5f);
        const auto follower=game.spawnObjectForTesting(0,833,0,19.5f,16.5f);
        game.spawnObjectForTesting(1,550,2,22.5f,16.5f);
        bool tookTangent=false;
        for (int step=0;step<80 && !tookTangent;++step) {
            game.update(.075f,{});
            for (const auto &animal:game.movingObjects()) if (animal.spawnId==follower)
                tookTangent=std::hypot(32.f-animal.waypointY-16.02417f,animal.waypointX-16.87029f)<.002f;
        }
        check(tookTangent,"A returning Bantha takes the single-obstacle tangent around a moving herdmate");
        check(game.initScenario(routes,&error),error.c_str());
        check(game.loadAiSourceForTesting(2,"herd-budget","",{},&error),error.c_str());
        game.spawnObjectForTesting(1,109,2,12,14);
        const std::array<std::array<float,2>,7> pen{{
            {19.5f,19.5f},{16.5f,19.5f},{18.5f,20.5f},{15.5f,19.5f},
            {17.5f,19.5f},{18.5f,19.5f},{20.5f,19.5f}}};
        std::array<uint32_t,7> animals{};
        for (size_t i=0;i<pen.size();++i)
            animals[i]=game.spawnObjectForTesting(0,833,0,pen[i][1],32-pen[i][0]);
        game.spawnObjectForTesting(1,550,2,18.5f,15.5f);
        int departed=0;
        for (int step=0;step<30 && !departed;++step) {
            game.update(.075f,{});
            for (size_t i=0;i<animals.size();++i) {
                const auto p=game.objectPosition(animals[i]);
                departed+=std::hypot(32-p[1]-pen[i][0],p[0]-pen[i][1])>.001f;
            }
        }
        check(departed==5,"Five livestock start moving before the owner's path budget defers the others");
        for (const auto start:std::array<std::array<float,2>,2>{{{27.5f,25.5f},{21.5f,17.5f}}}) {
            check(game.initScenario(routes,&error),error.c_str());
            check(game.loadAiSourceForTesting(2,"herd-legs","",{},&error),error.c_str());
            const auto animal=game.spawnObjectForTesting(1,833,0,start[1],32-start[0]);
            check(game.spawnObjectForTesting(1,109,2,10,18) && animal &&
                  game.spawnObjectForTesting(1,550,2,start[1]+2,32-start[0]),"Place captured herd approach");
            std::vector<std::array<float,2>> waypoints;
            for (int step=0;step<450;++step) {
                game.update(.075f,{});
                for (const auto &moving:game.movingObjects()) if (moving.spawnId==animal) {
                    const std::array<float,2> next{32-moving.waypointY,moving.waypointX};
                    if (waypoints.empty() || next!=waypoints.back()) waypoints.push_back(next);
                }
            }
            const bool longLeg=start[0]>25;
            check(!waypoints.empty() && waypoints.front()==std::array<float,2>{16.5f,longLeg?14.5f:10.5f},
                  "Long tile search and straight short child retain original first waypoints");
            if (longLeg) check(waypoints.size()>=2 && waypoints[1]==std::array<float,2>{16.5f,12.5f},
                               "Long approach turns at the original second waypoint");
            else {
                const auto rest=game.objectPosition(animal);
                check(std::abs(32-rest[1]-16.39704f)<.00002f && std::abs(rest[0]-10.47941f)<.00002f,
                      "The short return stops on the last clear step before the Command Center");
                check(game.spawnObjectForTesting(1,83,2,10.06f,32.f-16.53f),
                      "Place a worker alongside the next depot prediction");
                bool walking=false;
                for (int step=0;step<40 && !walking;++step) {
                    game.update(.075f,{});
                    walking=game.objectGraphicForTesting(animal)==5;
                }
                check(walking && game.objectPosition(animal)==rest,
                      "Contact with both the worker and depot admits the pending step");
                game.update(.076f,{});
                const auto inside=game.objectPosition(animal);
                check(std::abs(32.f-inside[1]-16.344875f)<.00003f &&
                      std::abs(inside[0]-10.468974f)<.00003f && game.objectGraphicForTesting(animal)==1,
                      "The next update integrates its own 76 ms of movement and restores standing");
            }
        }
        {
            check(game.initScenario(routes,&error),error.c_str());
            check(game.loadAiSourceForTesting(2,"herd-depot-tangent","",{},&error),error.c_str());
            check(game.spawnObjectForTesting(1,109,2,14,23),"Place a Command Center for the herd return");
            const auto neighbor=game.spawnObjectForTesting(0,833,0,20,22);
            const auto returning=game.spawnObjectForTesting(0,833,0,21,21);
            check(neighbor && returning && game.spawnObjectForTesting(1,550,2,22,22),"Capture both livestock");
            for (int tick=0;tick<200;++tick) game.update(.075f,{});
            check(game.objectPlayer(neighbor)==2 && game.objectPlayer(returning)==2,"Both livestock belong to the depot owner");
            game.moveObjectForTesting(neighbor,16.396353f,32.f-9.479263f);
            game.moveObjectForTesting(returning,16.397419f,32.f-10.205399f);
            const auto start=game.objectPosition(returning);
            for (int tick=0;tick<35 && game.objectPosition(returning)==start;++tick) game.update(.075f,{});
            auto after=game.objectPosition(returning);
            check(std::hypot(32.f-after[1]-10.181816f,after[0]-16.350513f)<.00003f &&
                  game.objectGraphicForTesting(returning)==5,"The herd child skips the blocked tangent and walks toward the depot");
            game.update(.075f,{});
            after=game.objectPosition(returning);
            check(std::hypot(32.f-after[1]-10.158218f,after[0]-16.303617f)<.00004f &&
                  game.objectGraphicForTesting(returning)==1,"The shared contact admits the second displacement before standing");
        }
        auto treeRoute=routes;
        treeRoute.map.width=treeRoute.map.height=120;
        treeRoute.map.tiles.assign(120*120,{});
        {
            check(game.initScenario(treeRoute,&error),error.c_str());
            check(game.loadAiSourceForTesting(2,"herd-footprint-retry","",{},&error),error.c_str());
            check(game.spawnObjectForTesting(1,109,2,82,106),"Place the depot for a returning herd");
            const auto animal=game.spawnObjectForTesting(0,833,0,92.5f,95.5f);
            check(animal && game.spawnObjectForTesting(1,550,2,92.5f,97.5f),"Capture the returning animal");
            for (int tick=0;tick<400;++tick) game.update(.075f,{});
            check(game.objectPlayer(animal)==2 && game.moveObjectForTesting(animal,83.5f,120.f-16.395000458f),
                  "Start a short retry from beside the depot");
            for (int tick=0;tick<30;++tick) game.update(.075f,{});
            check(game.physicalPositionForTesting(animal)==std::array<float,2>{16.350509644f,83.472129822f},
                  "The last herd step faces the depot center even when the path ends on its footprint");
        }
        check(game.initScenario(treeRoute,&error),error.c_str());
        check(game.loadAiSourceForTesting(2,"herd-tree","",{},&error),error.c_str());
        const auto animal=game.spawnObjectForTesting(0,833,0,80.5f,115.5f);
        check(animal && game.spawnObjectForTesting(1,109,2,82,106) &&
              game.spawnObjectForTesting(0,350,0,82.5f,109.5f) &&
              game.spawnObjectForTesting(1,550,2,78.5f,115.5f),"Place captured livestock beside a tree");
        bool reachedCoarseTile=false,reachedTreeBend=false;
        for (unsigned step=0;step<250;++step) {
            game.update(.075f,{});
            const auto pos=game.objectPosition(animal);
            reachedCoarseTile |= pos[0]==81.5f && pos[1]==111.5f;
            reachedTreeBend |= std::hypot(120-pos[1]-11.037587f,pos[0]-81.4248276f)<.00002f;
        }
        const auto rest=game.objectPosition(animal);
        check(reachedCoarseTile && reachedTreeBend,"Herd movement visits the coarse tile and the tree bypass");
        check(game.objectGraphicForTesting(animal)==1 && rest==std::array<float,2>{81.94780731201172f,120.f-11.626398086547852f},
              "The original tree tangent and unclipped regional goal reproduce the last clear depot step");
        std::vector<unsigned> restarts;
        float previous=game.objectAnimationForTesting(animal)[0];
        for (unsigned step=0;step<60;++step) {
            game.update(.075f,{});
            const float current=game.objectAnimationForTesting(animal)[0];
            if (std::abs(current-previous-.075f)>.0001f) restarts.push_back(step);
            previous=current;
        }
        check(restarts.size()>=2 && (restarts.back()-restarts.front())%15==0 &&
              game.objectPosition(animal)==rest && game.objectGraphicForTesting(animal)==1,
              "The herd retries the depot on its parent timer and restarts standing without displacement");
        for (unsigned step=0;step<120;++step) game.update(.02f,{});
        const auto closer=game.objectPosition(animal);
        check(closer[1]<rest[1] && std::hypot(closer[0]-rest[0],closer[1]-rest[1])<.04f,
              "A shorter movement step advances a herd that cannot yet reach the depot on its first prediction");

        auto interrupted=treeRoute;
        interrupted.playerSlotCount=3;
        interrupted.players[2]=interrupted.players[1];
        interrupted.players[2].diplomacy.fill(3);
        interrupted.players[2].diplomacy[3]=0;
        check(game.initScenario(interrupted,&error),error.c_str());
        check(game.loadAiSourceForTesting(3,"interrupted-herd","",{},&error),error.c_str());
        const auto stopped=game.spawnObjectForTesting(0,833,0,80.5f,115.5f);
        const auto scoutOnPath=game.spawnObjectForTesting(1,550,3,80.5f,114.5f);
        check(stopped && scoutOnPath && game.spawnObjectForTesting(1,109,3,82,106) &&
              game.spawnObjectForTesting(0,350,0,82.5f,109.5f),"Place a scout on the first herd route");
        for (int ms:{150,150,76,75}) game.update(ms*.001f,{});
        check(game.objectPosition(stopped)==std::array<float,2>{80.5f,115.5f} &&
              game.objectGraphicForTesting(stopped)==1 && std::abs(game.objectFacing(stopped)+.7674734f)<1e-6f,
              "The owner's cancelled movement child retains its turn around the scout before taking a step");
        check(game.moveObjectForTesting(scoutOnPath,77.5f,115.f),"Clear the scout from the replacement route");
        for (int ms:{75,75,76}) game.update(ms*.001f,{});
        check(game.objectPosition(stopped)==std::array<float,2>{80.5f,115.5f} &&
              game.objectGraphicForTesting(stopped)==5 && std::abs(game.objectFacing(stopped)-std::atan2(-4.f,1.f))<1e-6f,
              "The replacement child faces the clear regional waypoint before displacement");
        game.update(.075f,{});
        check(game.objectPosition(stopped)==std::array<float,2>{80.51273345947266f,120.f-4.55093240737915f},
              "The next owner update integrates the predicted herd heading");

        check(game.initScenario(interrupted,&error),error.c_str());
        check(game.loadAiSourceForTesting(3,"worker-bend","",{},&error),error.c_str());
        const auto detouring=game.spawnObjectForTesting(0,833,0,79.5f,115.5f);
        check(detouring && game.spawnObjectForTesting(1,109,3,82,106) &&
              game.spawnObjectForTesting(1,83,3,80.5f,111.5f) &&
              game.spawnObjectForTesting(1,550,3,78.f,115.5f),"Place a stationary worker across the home route");
        for (int ms:{150,150,76,75,75,75,76}) game.update(ms*.001f,{});
        // Recorded movement intervals up to 3680 ms, omitting the stationary interval.
        for (int step=1;step<=34;++step) game.update((step==8 || step==13) ? .076f : .075f,{});
        check(game.objectPosition(detouring)==std::array<float,2>{79.60514831542969f,120.f-6.283293724060059f},
              "Rounding the visible worker bend does not turn the livestock off its original route");

        check(game.initScenario(interrupted,&error),error.c_str());
        check(game.loadAiSourceForTesting(3,"foundation-approach","",{},&error),error.c_str());
        const auto builder=game.spawnObjectForTesting(1,83,3,76.5f,104.5f);
        game.update(.150f,{}); game.update(.150f,{});
        const auto firstPrefab=game.spawnFoundationForTesting(1,70,3,73.f,105.f,{builder});
        check(builder && firstPrefab,
              "Assign the original direct prefab approach to a worker");
        game.update(.076f,{});
        for (int step=1;step<=37;++step) {
            const bool longStep=step==4 || step==12 || step==18 || step==23;
            game.update(longStep ? .076f : .075f,{});
        }
        check(game.objectPosition(builder)==std::array<float,2>{74.2992172241211f,120.f-15.185606956481934f},
              "The builder stops at the original position before starting work on the prefab");

        check(game.completeFoundationForTesting(firstPrefab) && game.spawnObjectForTesting(1,109,3,82,106) &&
              game.spawnObjectForTesting(0,350,0,78.5f,105.5f),"Place the depot and tree beside the distant carcass");
        const auto food=game.spawnObjectForTesting(1,833,3,81.000526428f,120.f-11.647450447f);
        check(food && game.damageObjectForTesting(food,100),"Slaughter the herd animal before assigning its collector");
        game.update(.075f,{});
        check(game.issueGatherForTesting(builder,food),"Assign the builder to gather from the distant carcass");
        game.update(.075f,{});
        for (int step=0;step<19;++step) game.update(.075f,{});
        check(game.objectPosition(builder)==std::array<float,2>{75.27913665771484f,120.f-14.603145599365234f},
              "The gatherer steers toward the coarse waypoint while the footprint clips its published route");

        check(game.initScenario(routes,&error),error.c_str());
        check(game.loadAiSourceForTesting(2,"herd-crossing","",{},&error),error.c_str());
        const auto returning=game.spawnObjectForTesting(0,833,0,22.5f,17.5f);
        check(returning && game.spawnObjectForTesting(1,109,2,13,17) &&
              game.spawnObjectForTesting(0,350,0,19.5f,17.5f) && game.spawnObjectForTesting(1,550,2,24.5f,17.5f),
              "Place the captured herd with a tree in front of its terminal crossing");
        bool passedTree=false,reachedCrossing=false;
        for (unsigned step=0;step<220;++step) {
            game.update(.075f,{});
            const auto pos=game.objectPosition(returning);
            passedTree |= std::hypot(32.f-pos[1]-13.31f,pos[0]-19.33f)<.00003f;
            reachedCrossing |= passedTree && std::hypot(32.f-pos[1]-15.5f,pos[0]-15.5f)<.00003f;
        }
        check(reachedCrossing,"Captured herd clears the tree before reaching the retained terminal crossing");
    }
    // Each long approach needs a region search after its initial path request.
    scenario.units.clear();
    for (int i = 0; i < 4; ++i) {
        bantha.spawnId = i + 1;
        bantha.x = 32 + i;
        scenario.units.push_back(bantha);
    }
    scenario.nextUnitId = 5;
    check(game.initScenario(scenario, &error), error.c_str());
    check(game.loadAiSourceForTesting(2, "four-herd-paths", "", {}, &error), error.c_str());
    check(game.spawnObjectForTesting(1, 109, 2, 13, 32) &&
          game.spawnObjectForTesting(1, 550, 2, 31, 32), "Place the distant home and captor");
    std::array<unsigned,4> firstMove{};
    for (unsigned step = 1; step <= 20; ++step) {
        game.update(.075f, {});
        for (unsigned i = 0; i < firstMove.size(); ++i) {
            const auto pos = game.objectPosition(i + 1);
            if (!firstMove[i] && (pos[0] != 30.f || pos[1] != 32.f - i))
                firstMove[i] = step;
        }
    }
    std::sort(firstMove.begin(), firstMove.end());
    check(firstMove[0] > 1 && firstMove[0] == firstMove[2] && firstMove[3] == firstMove[0] + 1,
          "Three long herd paths start together and the fourth resumes on the next owner update");
    const auto movingAnimal=1u;
    const auto lastStep=game.objectPosition(movingAnimal);
    check(game.damageObjectForTesting(movingAnimal,100),"Slaughter an animal while its herd is walking home");
    game.update(.075f,{});
    const auto restingPosition=game.objectPosition(movingAnimal);
    check(std::abs(std::hypot(restingPosition[0]-lastStep[0],restingPosition[1]-lastStep[1])-.0525f)<.0001f,
          "The dying herd animal finishes its admitted step on Gaia's next update");
    game.update(.075f,{});
    check(game.objectPosition(movingAnimal)==restingPosition,"The herd carcass stays at the end of the last step");
    scenario.units.clear();
    check(game.initScenario(scenario, &error), error.c_str());
    check(game.loadAiSourceForTesting(2,"herd-bend","",{},&error),error.c_str());
    check(game.spawnObjectForTesting(1,109,2,35,28) &&
          game.spawnObjectForTesting(1,83,2,33.5f,33.5f) &&
          game.spawnObjectForTesting(1,83,2,31,39),"Place a stationary worker across the route home");
    const auto bending = game.spawnObjectForTesting(0,833,0,32.5f,37.5f);
    const auto origin = game.objectPosition(bending);
    for (int i = 0; i < 20 && game.objectPosition(bending)==origin; ++i) game.update(.075f,{});
    const auto first = game.objectPosition(bending);
    // Original first displacement, rotated into native axes.
    check(game.objectPlayer(bending)==2 && std::abs(first[0]-origin[0]-.00309f)<.00002f &&
          std::abs(first[1]-origin[1]+.05241f)<.00002f,
          "Captured livestock takes the original perpendicular bend around a stationary worker");
    // Observe arrival before an AI worker can slaughter the herd for food.
    for (int i=0;i<240 && game.objectGraphicForTesting(bending)!=1;++i) game.update(.075f,{});
    const auto herdRest=game.objectPosition(bending);
    check(game.objectGraphicForTesting(bending)==1 &&
          std::hypot(herdRest[0]-34.0007f,herdRest[1]-30.35255f)<.055f,
          "After the worker bend the final step reaches the Command Center footprint");
    std::puts("PASS: original four resource-depot grids in normal gameplay, upgrades and hidden stationary resources");
}
