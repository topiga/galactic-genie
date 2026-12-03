// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

static void selectTransportUnload(swgb::Game &game,uint32_t carrier,uint32_t seed=1,uint32_t destination=0,bool centerOnDestination=false) {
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
    if (centerOnDestination) check(game.lookAtObject(destination),"Look at the requested landing site");
    check(game.objectScreenPosition(destination ? destination : carrier,960,544,click.pointerX,click.pointerY),"Locate the current transport berth");
    click.selectPressed=true;
    game.seedLegacyRandomForTesting(seed);
    game.update(0,click);
}

static void navalBoardingChecks(swgb::Assets &assets) {
    constexpr int size=32;
    constexpr int ships[]={838,839,841,840,191,842,1513,1515};
    const auto actor=[](int id,int master,float x,float y,int container=-1) {
        swgb::ScenarioUnit unit;
        unit.spawnId=id; unit.unitId=master; unit.state=2; unit.player=1;
        unit.x=x; unit.y=y; unit.garrisonedInId=container;
        return unit;
    };
    swgb::Game game(assets);
    const auto board=[&](int passenger=2) {
        game.setClassicHud(true);
        game.setKeyboardMouseControls(true);
        check(game.selectObjectForTesting(passenger) && game.lookAtObject(1),"Select the passenger and locate its transport");
        swgb::InputState click;
        check(game.objectScreenPosition(1,960,544,click.pointerX,click.pointerY),"Locate the ship for a normal boarding order");
        click.commandPressed=true;
        game.update(0,click);
    };
    for (int civ=1;civ<=8;++civ) {
        swgb::Scenario scene;
        scene.map.width=scene.map.height=size;
        scene.map.tiles.resize(size*size);
        scene.playerSlotCount=1;
        scene.players[0].active=scene.players[0].human=true;
        scene.civilizations[0]=scene.players[0].civilization=civ;
        scene.nextUnitId=40;
        std::string err;
        for (int fixture=0;fixture<8;++fixture) {
            for (int y=0;y<size;++y) for (int x=0;x<size;++x)
                scene.map.tiles[y*size+x].terrain=x<16 ? 22 : 0;
            scene.units={actor(1,ships[civ-1],10.5f,8.5f),actor(2,83,22.5f,8.5f)};
            if (fixture!=2) {
                for (int y=0;y<size;++y) scene.map.tiles[y*size+16].terrain=fixture==1 ? 37 : 2;
            }
            if (fixture==3 || fixture==5) {
                scene.map.tiles[8*size+17].terrain=2;
                scene.units.push_back(actor(3,83,fixture==3 ? 17.5f : 17.f,8));
            }
            if (fixture>=6) scene.units.push_back(actor(3,83,21.5f,12.5f));
            if (fixture==4 || fixture==7) {
                const int capacity=assets.dat().civs[civ].units[ships[civ-1]].garrisonCapacity;
                for (int i=0;i<capacity-(fixture==7);++i) scene.units.push_back(actor(i+4,83,10.5f,8.5f,1));
            }
            check(game.initScenario(scene,&err),err.c_str());
            const auto start=game.objectPosition(1);
            board();
            if (fixture==2 || fixture==4) {
                for (int i=0;i<100;++i) game.update(.075f,{});
                check(game.objectPosition(1)==start && game.garrisonContainerForTesting(2)<0,
                      "Without a boarding beach or a free seat the ship remains in place");
                continue;
            }
            const auto destination=game.pointMovementDestinationForTesting(1);
            check(destination==std::array<float,2>{8.5f,size-(fixture==5 ? 17.5f : 16.5f)},
                  "The ordinary boarding order sends the ship to the original unoccupied shore tile");
            if (fixture==3 || fixture==5) continue;
            if (fixture>=6) {
                board(3);
                check(game.pointMovementDestinationForTesting(1)==destination,
                      "A second passenger uses the ship's existing movement destination");
                for (int i=0;i<600;++i) game.update(.075f,{});
                const int boarded=(game.garrisonContainerForTesting(2)==1)+(game.garrisonContainerForTesting(3)==1);
                check(boarded==(fixture==6 ? 2 : 1),"Only the passengers who reach an available seat can board");
                continue;
            }
            for (int i=0;i<600 && game.garrisonContainerForTesting(2)<0;++i) game.update(.075f,{});
            check(game.garrisonContainerForTesting(2)==1 && game.objectPosition(1)!=start,
                  "The passenger and transport actually reach each other and board on the coast");
        }
        for (int y=0;y<size;++y) for (int x=0;x<size;++x)
            scene.map.tiles[y*size+x].terrain=(x==8 || x==18) ? 2 : x>8 && x<18 ? 22 : 0;
        scene.units={actor(1,ships[civ-1],12.5f,8.5f),actor(2,83,22.5f,8.5f),actor(3,83,6.5f,10.5f)};
        check(game.initScenario(scene,&err),err.c_str());
        board();
        for (int i=0;i<600 && game.garrisonContainerForTesting(2)<0;++i) game.update(.075f,{});
        check(game.garrisonContainerForTesting(2)==1,"The worker boards on the east coast");
        selectTransportUnload(game,1,1,3,true);
        for (int i=0;i<600 && game.unloadActiveForTesting(1);++i) game.update(.075f,{});
        check(game.garrisonContainerForTesting(2)<0 && size-game.objectPosition(2)[1]<9,
              "A ship carrying the worker across the channel unloads on the opposite beach");
        // At this separation the gap between rectangular footprints is 0.95 tiles.
        scene.units={actor(1,ships[civ-1],16,8),actor(2,83,17.65f,8)};
        check(game.initScenario(scene,&err),err.c_str());
        board();
        check(game.garrisonContainerForTesting(2)==1,"The one-tile stock boarding range admits the worker immediately");
    }
    std::puts("PASS: original ship boarding rendezvous, occupied beaches, capacity and contact distances");
}
