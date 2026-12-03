// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

static void transportExitChecks(swgb::Assets &assets) {
    constexpr int mapSize=64;
    const int mechs[]={500,502,514,508,249,517,919,923};
    const int heavyMechs[]={603,622,626,624,277,629,989,991};
    const int ships[]={838,839,841,840,191,842,1513,1515};
    const int airTransports[]={1036,1040,1046,1042,1038,1044,1521,1522};
    const auto actor=[](int id,int prototype,float x,float y,int container=-1) {
        swgb::ScenarioUnit unit;
        unit.spawnId=id;unit.unitId=prototype;unit.state=2;unit.player=1;
        unit.x=x;unit.y=y;unit.garrisonedInId=container;
        return unit;
    };
    const auto selectUnload=[](swgb::Game &game,uint32_t carrier,uint32_t seed=1) {
        game.setClassicHud(true);
        game.setKeyboardMouseControls(true);
        check(game.lookAtObject(carrier) && game.selectObjectForTesting(carrier) &&
              game.classicHudIconForTesting(13)==17,"Select a loaded stock carrier with the Unload button");
        swgb::InputState click;
        click.pointerX=click.boxStartX=68*1.2f;
        click.pointerY=click.boxStartY=340+146*1.2f;
        click.pointerPressed=click.pointerHeld=true;
        game.update(0,click);
        click.pointerPressed=click.pointerHeld=false;
        click.selectPressed=true;
        game.update(0,click);
        click={};
        check(game.objectScreenPosition(carrier,960,544,click.pointerX,click.pointerY),"Locate the current transport berth");
        click.selectPressed=true;
        game.seedLegacyRandomForTesting(seed);
        game.update(0,click);
    };
    const auto assertExit=[](swgb::Game &game,int id,float originalX,float originalY) {
        const auto xy=game.objectPosition(id);
        if (std::abs(xy[0]-originalY)>0.00001f || std::abs(xy[1]-(mapSize-originalX))>0.00001f)
            std::fprintf(stderr,"Stock unit %d landed at native %.8f %.8f, expected %.8f %.8f\n",
                         game.objectUnitId(id),xy[0],xy[1],originalY,mapSize-originalX);
        check(game.objectActive(id) && game.garrisonContainerForTesting(id)<0 &&
              std::abs(xy[0]-originalY)<=0.00001f && std::abs(xy[1]-(mapSize-originalX))<=0.00001f,
              "Released passenger occupies the original transport exit coordinate");
    };
    swgb::Game game(assets);
    std::string error;
    for (int civ=0;civ<8;++civ) for (int mech:{mechs[civ],heavyMechs[civ]}) {
        swgb::Scenario scenario;
        scenario.map.width=scenario.map.height=mapSize;
        scenario.map.tiles.resize(mapSize*mapSize);
        scenario.civilizations.fill(civ+1);
        scenario.players[0].active=scenario.players[0].human=true;
        scenario.players[0].civilization=civ+1;
        scenario.playerSlotCount=1;
        scenario.nextUnitId=40;

        const auto mechActor=actor(2,mech,13,17,1);
        const auto crew=actor(3,83,13,17,2);
        const auto direct=actor(4,83,13,17,1);
        for (const int carrier:{ships[civ],airTransports[civ]}) {
            scenario.units={actor(1,carrier,13,17),direct,mechActor,crew};
            check(game.initScenario(scenario,&error),error.c_str());
            if (carrier==ships[civ])
                check(game.setTerrainForTesting(17,51,22),"Set the stock ship's shoreline berth");
            selectUnload(game,1);
            assertExit(game,2,14.01f,17.06358528f);
            assertExit(game,4,14.72f,17.37232590f);
            check(game.garrisonContainerForTesting(3)==2,"Nested crew remains in the mech at the matching shore position");

            check(game.initScenario(scenario,&error),error.c_str());
            check(game.setTerrainForTesting(17,49,22),"Block the first sampled exit on the shore");
            if (carrier==ships[civ]) game.setTerrainForTesting(17,51,22);
            selectUnload(game,1,12345);
            assertExit(game,2,13.17522240f,15.98999977f);
            assertExit(game,4,13.88522243f,16.20428467f);
            check(game.garrisonContainerForTesting(3)==2,"Retry placement leaves the mech crew aboard");

            scenario.units={crew,mechActor,actor(1,carrier,13,17)};
            check(game.initScenario(scenario,&error),error.c_str());
            check(game.damageObjectForTesting(1,game.objectHitPoints(1)+1) &&
                  game.objectActive(1) && game.objectActive(2) && game.objectActive(3),
                  "Lethal impact waits for the carrier's actor turn");
            game.update(0,{});
            check(!game.objectActive(1) && game.objectActive(2) && game.objectActive(3),
                  "Earlier passenger turns do not see a death that occurs later in the traversal");
            game.update(0,{});
            check(!game.objectActive(1) && !game.objectActive(2) && game.objectActive(3),
                  "The mech observes the dead carrier on its own turn");
            game.update(0,{});
            check(!game.objectActive(3) && game.garrisonContainerForTesting(3)<0,
                  "Its crew observes the dead mech on the next crew turn without exiting");
        }

        scenario.units={actor(1,airTransports[civ],13.995f,17),
                        actor(2,mech,13.995f,17,1),actor(3,83,13.995f,17,2)};
        check(game.initScenario(scenario,&error),error.c_str());
        for (int x=0;x<mapSize;++x) game.setTerrainForTesting(x,49,22);
        selectUnload(game,1);
        assertExit(game,2,13.97487259f,18.01000023f);
        check(game.garrisonContainerForTesting(3)==2,"Unload rejects a nearby shore in a disconnected terrain zone");

        scenario.units={actor(2,mech,12,16)};
        for (int seat=0;seat<10;++seat) scenario.units.push_back(actor(10+seat,83,12,16,2));
        check(game.initScenario(scenario,&error),error.c_str());
        check(game.damageObjectForTesting(2,game.objectHitPoints(2)+1) && game.garrisonedCount(2)==10,
              "The intact crew awaits its dying mech's turn");
        game.update(0,{});
        const float original[10][2]={{12,15},{12,17},{11,16},{13,16},{11,15},{13,15},{13,17},{11,17},{10.5f,16},{13.5f,16}};
        for (int slot=0;slot<10;++slot)
            assertExit(game,slot==0?10:20-slot,original[slot][0],original[slot][1]);

        scenario.units={actor(2,mech,.25f,16),actor(10,83,.25f,16,2),
                        actor(11,83,.25f,16,2),actor(12,83,.25f,16,2)};
        check(game.initScenario(scenario,&error),error.c_str());
        check(game.damageObjectForTesting(2,game.objectHitPoints(2)+1),"Destroy the mech against the map edge");
        game.update(0,{});
        assertExit(game,10,.25f,15);
        assertExit(game,12,.25f,17);
        assertExit(game,11,0,16);
    }
    std::puts("PASS: stock transport unload coordinates, bailout pattern and nested carrier death turns across eight civilizations");
}
