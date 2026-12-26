// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

static void trawlerWorkChecks(swgb::Assets &assets) {
    swgb::Scenario scene;
    scene.map.width=scene.map.height=40;
    scene.map.tiles.resize(1600);
    for (auto &tile:scene.map.tiles) tile.terrain=1;
    scene.playerSlotCount=2;
    scene.nextUnitId=1;
    for (int i=0;i<2;++i) {
        scene.players[i].active=scene.players[i].human=true;
        scene.players[i].diplomacy.fill(0);
        scene.civilizations[i]=scene.players[i].civilization=1;
    }
    const auto &trap=assets.dat().civs[1].units[199];
    for (int civ=1;civ<=8;++civ) {
        scene.civilizations[0]=scene.players[0].civilization=civ;
        swgb::Game game(assets);
        std::string err;
        check(game.initScenario(scene,&err),err.c_str());
        game.setClassicHud(true);
        game.setKeyboardMouseControls(true);
        game.setResourceForTesting(1,1,1000);
        const auto boat=game.spawnObjectForTesting(civ,13,1,17,20.5f);
        const auto worker=game.spawnObjectForTesting(civ,83,1,30,30);
        const auto landMenu=game.buildingOptionIds(worker);
        check(std::find(landMenu.begin(),landMenu.end(),199)==landMenu.end(),"Land workers have no Seafood Harvester button");
        check(game.researchTechnologyForTesting(1,27),"Initialize stock Tech Level 1");
        const auto navalMenu=game.buildingOptionIds(boat);
        check(std::find(navalMenu.begin(),navalMenu.end(),1576)!=navalMenu.end() &&
              (std::find(navalMenu.begin(),navalMenu.end(),1001)!=navalMenu.end())==(civ==2),
              "Trawlers offer the Sensor Buoy and the Gungan underwater dwelling");
        check(game.selectObjectForTesting(boat) &&
              game.classicHudIconForTesting(0)==trap.iconId && game.classicHudIconForTesting(7)==28,
              "The original Trawler shows the Seafood Harvester and Repair in slots 0 and 7");
        auto click=[&](float x,float y) {
            swgb::InputState in;
            in.pointerX=in.boxStartX=x;
            in.pointerY=in.boxStartY=y;
            in.pointerPressed=in.pointerHeld=true;
            game.update(0,in);
            in.pointerPressed=in.pointerHeld=false;
            in.selectPressed=true;
            game.update(0,in);
        };
        click(24,364);
        game.lookAt(20.5f,20.5f);
        swgb::InputState place;
        place.pointerX=480; place.pointerY=170; place.cursorVisible=true;
        game.update(0,place);
        place.selectPressed=true;
        game.update(0,place);
        const auto foundations=game.underConstructionObjectIds();
        check(foundations.size()==1 && game.constructionBuilderId(foundations.front())==boat &&
              game.objectUnitId(foundations.front())==199 && game.resource(1,1)==1000-trap.costs[0].amount,
              "The Trawler's building button places and pays for one water foundation");
        const auto built=foundations.front();
        float hp=1;
        int ticks=0;
        while (hp==1 && ticks++<400) {
            game.update(.075f,{});
            hp=game.objectHitPoints(built);
        }
        check(std::abs(hp-(1+.075f*.43f*3.57f))<.001f && game.objectGraphicForTesting(boat)==10316+civ,
              "Construction uses the Trawler task rate and civilization-specific working sprite");
        click(1.2f*146,364);
        check(!game.objectBuildingTarget(boat,built),"The Stop button cancels naval construction");
        for (int i=0;i<5;++i) game.update(.075f,{});
        check(game.objectHitPoints(built)==hp && game.lookAtObject(built),"A stopped Trawler earns no more progress");
        swgb::InputState resume;
        check(game.objectScreenPosition(built,960,544,resume.pointerX,resume.pointerY),"Locate the unfinished naval building");
        resume.commandPressed=true;
        game.update(.075f,resume);
        check(game.objectBuildingTarget(boat,built),"Right-clicking the foundation resumes construction");
        while (!game.underConstructionObjectIds().empty() && ticks++<1100) game.update(.075f,{});
        check(game.underConstructionObjectIds().empty() && game.objectHitPoints(built)==50 &&
              game.objectUnitId(boat)==13,"The Trawler completes its Seafood Harvester");
        for (int i=0;i<5 && !game.objectGatheringTarget(boat,built);++i) game.update(.075f,{});
        check(game.objectGatheringTarget(boat,built),"A human Trawler automatically fishes its completed Seafood Harvester");
        check(game.damageObjectForTesting(built,12) && game.lookAtObject(built),"Damage and center the stocked trap");
        swgb::InputState order;
        check(game.objectScreenPosition(built,960,544,order.pointerX,order.pointerY),"Locate the stocked trap");
        order.commandPressed=true;
        game.update(.075f,order);
        check(game.repairTargetForTesting(boat)==built,"A normal Trawler click repairs a damaged stocked trap");
        check(game.statusMessageForTesting()==assets.localizedString(4127)+" - "+game.objectDisplayNameForTesting(built),
              "A damaged trap reports repair instead of gathering");
        for (int i=0;i<20 && game.objectHitPoints(built)==38;++i) game.update(.075f,{});
        check(std::abs(game.objectHitPoints(built)-(38+.075f*.43f*80))<.001f &&
              game.objectGraphicForTesting(boat)==10316+civ,"Trawler repair uses the original building rate and sprite");
        const auto ship=game.spawnObjectForTesting(1,13,2,16,20.5f);
        check(game.damageObjectForTesting(ship,15) && game.lookAtObject(ship),"Center the damaged allied ship");
        click(1.2f*146,340+1.2f*62);
        swgb::InputState repair;
        check(game.objectScreenPosition(ship,960,544,repair.pointerX,repair.pointerY),"Locate the repair recipient");
        repair.selectPressed=true;
        game.update(.075f,repair);
        check(game.repairTargetForTesting(boat)==ship,"The Repair HUD command accepts a damaged allied ship");
        for (int i=0;i<200 && game.objectHitPoints(ship)==45;++i) game.update(.075f,{});
        check(std::abs(game.objectHitPoints(ship)-(45+.075f*.43f*80*.25f))<.001f,
              "Mobile targets receive a quarter repair pulse");
    }
    // The target selector admits own foundations first. Action 101 then drops unsupported sites.
    swgb::Game game(assets);
    std::string err;
    check(game.initScenario(scene,&err),err.c_str());
    const auto boat=game.spawnObjectForTesting(8,13,1,17.4f,20);
    const auto port=game.spawnFoundationForTesting(8,45,1,20,20,{boat});
    check(game.objectBuildingTarget(boat,port),"The Trawler initially accepts its own Shipyard foundation");
    for (int i=0;i<160 && game.objectBuildingTarget(boat,port);++i) game.update(.075f,{});
    check(!game.objectBuildingTarget(boat,port) && game.objectHitPoints(port)==1,
          "The Trawler releases a Shipyard foundation on arrival without building");
    for (int id:{1001,1576}) {
        swgb::Game construction(assets);
        scene.civilizations[0]=scene.players[0].civilization=2;
        check(construction.initScenario(scene,&err),err.c_str());
        const auto trawler=construction.spawnObjectForTesting(2,13,1,17,20);
        const auto site=construction.spawnFoundationForTesting(2,id,1,20,20,{trawler});
        for (int i=0;i<600 && !construction.underConstructionObjectIds().empty();++i)
            construction.update(.075f,{});
        check(construction.underConstructionObjectIds().empty() && construction.objectHitPoints(site)>1,
              "The other two stock Trawler foundations can also finish");
    }
    const auto trooper=game.spawnObjectForTesting(2,448,1,22,22);
    check(game.damageObjectForTesting(trooper,5) && !game.issueRepairForTesting(boat,trooper),
          "A wounded biological trooper is ineligible for Trawler repair");
    std::puts("PASS: original Trawler construction, repair, HUD and working graphics");
}
