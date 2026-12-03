// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
static void fishingGameplayChecks(swgb::Assets &assets) {
    swgb::Scenario scene;
    scene.map.width=scene.map.height=40;
    scene.map.tiles.resize(1600);
    for(auto &tile:scene.map.tiles) tile.terrain=22;
    scene.nextUnitId=1;
    scene.playerSlotCount=2;
    for(int p=0;p<2;++p) scene.players[p].active=scene.players[p].human=true;
    const auto click=[](swgb::Game &game,uint32_t actor,uint32_t target) {
        check(game.selectObjectForTesting(actor) && game.lookAtObject(target),"Frame the selected fisher and target");
        swgb::InputState input;
        input.commandPressed=true;
        check(game.objectScreenPosition(target,960,544,input.pointerX,input.pointerY),"Locate the fishing target");
        game.update(.075f,input);
    };
    for(int civ=1;civ<=8;++civ) {
        scene.players[0].civilization=scene.civilizations[0]=civ;
        scene.players[1].civilization=scene.civilizations[1]=1;
        swgb::Game game(assets);std::string error;
        check(game.initScenario(scene,&error),error.c_str());
        game.setKeyboardMouseControls(true);
        const auto yard=game.spawnObjectForTesting(civ,45,1,13.5f,18.5f);
        const auto center=game.spawnObjectForTesting(civ,109,1,23.5f,23.5f);
        const auto ship=game.spawnObjectForTesting(civ,13,1,21.5f,18.5f);
        const auto fish=game.spawnObjectForTesting(0,civ%2?450:69,0,24.5f,18.5f);
        const auto enemyYard=game.spawnObjectForTesting(1,45,2,26.5f,22.5f);
        const auto tree=game.spawnObjectForTesting(0,349,0,35.5f,35.5f);
        check(yard && center && ship && fish && enemyYard && tree,"Create the fishing trip");
        check(game.objectResourceAmount(fish)==(civ%2?350.f:200.f),"Fish retain their original food supply");
        check(!game.issueGatherForTesting(ship,tree),"A trawler cannot harvest trees");
        click(game,ship,fish);
        check(game.aiGatherTargetForTesting(ship)==fish,"Right-click starts fishing");
        const float initial=game.resource(1,0);
        for(int i=0;i<200 && game.objectCarriedAmount(ship)==0;++i) game.update(.075f,{});
        const float first=game.objectCarriedAmount(ship);
        check(first == (civ%2 ? .056437503546476364f : .03225000202655792f),
              "The first 75 ms transfer matches the original trawler rate for this fish");
        check(game.objectGraphicForTesting(ship)==10316+civ,"Fishing uses the civilization's original trawler sprite");
        check(!game.issueDropOffForTesting(ship,center) && !game.issueDropOffForTesting(ship,enemyYard),
              "Trawlers only unload at their owner's Shipyard");
        for(int i=0;i<1800 && game.resource(1,0)<initial+29.99f;++i) game.update(.075f,{});
        check(std::abs(game.resource(1,0)-initial-30.f)<.01f,"Two fishing trips deliver thirty food to the owner");
    }
    for(int x=0;x<22;++x)
        for(int y=0;y<40;++y) scene.map.tiles[x*40+39-y].terrain=0;
    for(int civ=1;civ<=8;++civ) {
        scene.players[0].civilization=scene.civilizations[0]=civ;
        swgb::Game game(assets);std::string error;
        check(game.initScenario(scene,&error),error.c_str());
        game.setKeyboardMouseControls(true);
        const auto yard=game.spawnObjectForTesting(civ,45,1,25.5f,24.5f);
        const auto worker=game.spawnObjectForTesting(civ,civ%2?83:293,1,19.5f,18.5f);
        const auto shore=game.spawnObjectForTesting(0,69,0,22.25f,18.5f);
        const auto factory=game.spawnObjectForTesting(civ,68,1,15.5f,16.5f);
        const auto boat=game.spawnObjectForTesting(civ,13,1,29.5f,24.5f);
        const auto trap=game.spawnObjectForTesting(civ,199,1,30.5f,24.5f);
        check(yard && worker && shore && factory && boat && trap,"Create a shore fisher and a working Fish Trap");
        game.update(.075f,{});
        check(game.terrainAtForTesting(30,24)==22 && game.objectResourceAmount(trap)==15 && !game.issueGatherForTesting(worker,trap),
              "The Fish Trap retains its own food stock and only accepts a trawler");
        const auto initial=game.resource(1,0);
        click(game,worker,shore);
        check(game.aiGatherTargetForTesting(worker)==shore,"A worker takes the shore-fishing job on right-click");
        for(int i=0;i<1200 && game.resource(1,0)==initial;++i) game.update(.075f,{});
        check(game.resource(1,0)>initial && game.objectResourceAmount(shore)<200,
              "A shore fisher walks to water's edge and delivers food on land");
        check(game.stopUnitForTesting(worker),"Stop the shore fisher");
        const auto afterShore=game.resource(1,0);
        click(game,boat,trap);
        check(game.aiGatherTargetForTesting(boat)==trap,"Right-click an owned stocked Fish Trap");
        for(int i=0;i<2500 && game.resource(1,0)==afterShore;++i) game.update(.075f,{});
        check(std::abs(game.resource(1,0)-afterShore-15)<.01f,"A trawler delivers the Fish Trap's stock");
        for(int i=0;i<3500 && game.resource(1,0)<afterShore+44.99f;++i) game.update(.075f,{});
        check(game.resource(1,0)>=afterShore+44.99f && game.objectActive(trap),
              "The same trawler keeps working the harvester after its initial food has been collected");
    }
    std::puts("PASS: trawlers and shore fishers gather from fish and traps and deliver food across eight civilizations");
}
