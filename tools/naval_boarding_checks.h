// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

static void selectTransportUnload(swgb::Game &game,uint32_t carrier,uint32_t seed=1,uint32_t destination=0,bool centerOnDestination=false) {
    game.setClassicHud(true);
    game.setKeyboardMouseControls(true);
    check(game.lookAtObject(carrier) && game.selectObjectForTesting(carrier) &&
          game.classicHudIconForTesting(13)==17,"Select a loaded stock carrier with the Unload button");
    swgb::InputState click;
    check(game.collectHudShortcut(swgb::Game::HudShortcut::Unload,click) &&
          swgb::ClassicHudLayout(960,544).slot(click.pointerX,click.pointerY)==13,
          "A loaded carrier exposes the Unload shortcut");
    click={};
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
    // Unload takes a ground destination. Project the aircraft's berth under its sprite.
    click.pointerY+=game.objectHeightForTesting(destination ? destination : carrier)*swgb::Game::kTileHalfH*game.zoom();
    click.selectPressed=true;
    game.seedLegacyRandomForTesting(seed);
    game.update(0,click);
}

static void coastalPointRetryChecks(swgb::Game &game,swgb::Scenario shore) {
    shore.civilizations[0]=shore.players[0].civilization=1;
    for (int y=106;y<=108;++y) shore.map.tiles[y*120+96].terrain=0;
    swgb::ScenarioUnit shellfish;
    shellfish.spawnId=1; shellfish.unitId=285; shellfish.state=2;
    shellfish.x=97.5f; shellfish.y=105.5f;
    shore.units={shellfish};
    for (const bool replace:{false,true}) {
        std::string err;
        check(game.initScenario(shore,&err),err.c_str());
        const auto ship=game.spawnObjectForTesting(1,13,1,107.5f,26.5f);
        check(game.issuePointMoveForTesting(ship,107,22),"Issue the boat a point order along the obstructed coast");
        const auto near=[&](float x,float y) {
            const auto p=game.objectPosition(ship);
            return std::abs((120.f-p[1])-x)<.0001f && std::abs(p[0]-y)<.0001f;
        };
        for (int visit=1;visit<=102;++visit) {
            if (replace && visit==60)
                check(game.issuePointMoveForTesting(ship,107,26),"Replace the waiting boat's point order");
            game.update(.075f,{});
            if (visit==22) check(near(95.5f,107.2777786f),"The boat clips its first leg against the shore");
            if (visit==58 || (!replace && visit<=94 && visit>58)) {
                check(near(96.699997f,105.5f),"The boat holds the nearest point after searching the connected hull");
                check(game.objectGraphicForTesting(ship)==(visit==94 ? 4854 : 4885),
                      "The boat keeps its walking sprite until the tenth failed local search");
            }
            if (!replace && visit==95)
                check(game.pointMovementStatusForTesting(ship)<0,"The boat removes the exhausted order on the next visit");
        }
        if (replace) check(near(94,107),"A new order takes the waiting boat to the requested point");
    }
}

static void failedPickupAfterYieldChecks(swgb::Game &game) {
    // A gun on the beach blocks the transport, then walks past its hull.
    // Boarding during or after the sidestep must not chase the failed order.
    swgb::Scenario scene;
    scene.map.width=scene.map.height=32;
    scene.map.tiles.resize(32*32);
    scene.playerSlotCount=1;
    scene.players[0].active=scene.players[0].human=true;
    scene.civilizations[0]=scene.players[0].civilization=2;
    scene.nextUnitId=40;
    for (int y=0;y<32;++y) for (int x=0;x<32;++x)
        scene.map.tiles[y*32+x].terrain=x<16 ? 1 : x==16 ? 2 : 6;
    for (int visits:{45,130}) {
        std::string err;
        check(game.initScenario(scene,&err),err.c_str());
        const auto ship=game.spawnObjectForTesting(2,839,1,8.5f,15.5f);
        const auto gun=game.spawnObjectForTesting(2,693,1,9.19f,15.5f);
        const auto worker=game.spawnObjectForTesting(2,83,1,6.5f,11.5f);
        game.update(0,{});
        check(ship && gun && worker && game.issueAttackGroundForTesting(gun,9.5f,9.5f) &&
              game.issuePointMoveForTesting(ship,18.5f,15.5f),"Block a transport at the beach");
        for (int i=0;i<165;++i) game.update(.075f,{});
        const int failed=int(swgb::GenieMovementStatus::Failed);
        check(game.pointMovementStatusForTesting(ship)==failed,"The blocked ship exhausts its point order");
        const auto before=game.objectPosition(ship);
        check(game.issuePointMoveForTesting(gun,5.5f,15.5f),"Move the gun past the transport");
        for (int i=0;i<visits;++i) game.update(.075f,{});
        check(game.objectPosition(ship)!=before && game.pointMovementStatusForTesting(ship)==failed,
              "Giving the gun room does not reactivate the failed destination");
        check(game.garrisonForTesting(worker,ship),"Request a pickup at the current beach");
        for (int i=0;i<330 && game.garrisonContainerForTesting(worker)<0;++i) game.update(.075f,{});
        check(game.garrisonContainerForTesting(worker)==int(ship) && game.objectPosition(ship)[0]<10.f,
              "The worker boards near the ship instead of walking to the old destination");
    }
}

static void boardingQueueChecks(swgb::Game &game) {
    // Two riders must pass a medic in a bend between trees to reach the same ship.
    swgb::Scenario scene;
    scene.map.width=scene.map.height=32;
    scene.map.tiles.resize(32*32);
    scene.playerSlotCount=1;
    scene.players[0].active=scene.players[0].human=true;
    scene.civilizations[0]=scene.players[0].civilization=6;
    scene.nextUnitId=40;
    for (int y=0;y<32;++y) for (int x=0;x<32;++x)
        scene.map.tiles[y*32+x].terrain=y<9 ? 1 : y==9 ? 2 : 6;
    const auto tree=[&](float x,float y) {
        swgb::ScenarioUnit t;
        t.spawnId=uint32_t(scene.units.size()+1);
        t.unitId=413; t.state=2; t.player=0;
        t.x=32.f-y; t.y=x;
        scene.units.push_back(t);
    };
    tree(15.5f,16.5f); tree(16.5f,18.5f); tree(14.5f,17.5f);
    for (int pass=0;pass<3;++pass) {
        const bool narrow=pass==2;
        // With the wider bend the second rider queues behind the first.
        // At the narrow bend the medic keeps yielding into the rider's path.
        if (narrow) {
            tree(17.5f,17.5f);
            tree(15.5f,15.5f);
        }
        std::string err;
        check(game.initScenario(scene,&err),err.c_str());
        const auto ship=game.spawnObjectForTesting(6,842,1,7.5f,17.5f);
        const auto first=game.spawnObjectForTesting(6,378,1,18.75f,17.25f);
        const auto second=game.spawnObjectForTesting(6,378,1,18.75f,17.85f);
        const auto medic=game.spawnObjectForTesting(6,947,1,narrow ? 16.75f : 16.25f,17.5f);
        game.update(0,{});
        check(ship && first && second && medic && game.garrisonForTesting(first,ship) &&
              game.garrisonForTesting(second,ship),"Order two riders to the same pickup");
        if (pass==1)
            check(game.issuePointMoveForTesting(medic,21.5f,17.5f),
                  "Send the medic across the riders' route to the ship");
        const auto aboard=[&](uint32_t id){return game.garrisonContainerForTesting(id)==int(ship);};
        for (int tick=0;tick<400 && (!aboard(first) || !aboard(second));++tick) game.update(.075f,{});
        check(aboard(first) && aboard(second) && game.objectActive(medic) && !aboard(medic),
              "Both passengers board and the medic stays ashore");
    }
}

static void shipyardPlacementChecks(swgb::Assets &assets) {
    swgb::Game game(assets);
    swgb::Scenario scene;
    scene.map.width=scene.map.height=32;
    scene.map.tiles.resize(32*32);
    for(auto &tile:scene.map.tiles) tile.terrain=1;
    scene.playerSlotCount=1;
    scene.players[0].active=scene.players[0].human=true;
    std::string err;
    for(int civ=1;civ<=8;++civ) {
        scene.civilizations[0]=scene.players[0].civilization=civ;
        check(game.initScenario(scene,&err),err.c_str());
        const auto place=[&] { return game.placementValidForTesting(civ,45,16.5f,16.5f); };
        const auto set=[&](int x,int y,int terrain) {
            check(game.setTerrainForTesting(x,y,terrain),"Set shipyard test terrain");
        };
        set(18,16,2);
        check(!place(),"Shore beyond the shipyard footprint cannot anchor it");
        set(18,16,1);
        set(15,15,2);
        check(!place(),"Diagonal shore alone does not count");
        for(int bank:{2,35,37}) {
            set(16,15,bank);
            check(place(),"Shipyard accepts a beach next to its water centre");
        }
        set(16,16,2);
        check(!place(),"Shipyard centre must be on placement terrain");
        set(16,16,1);
        set(17,17,0);
        check(!place(),"Even the far corner must pass the shipyard terrain restriction");
    }
    std::puts("PASS: shipyard centre, shoreline and footprint across eight civilizations");
}

static void boardingUnderFireChecks(swgb::Game &game) {
    swgb::Scenario scene;
    scene.map.width=scene.map.height=32;
    scene.map.tiles.resize(32*32);
    for (int y=0;y<32;++y) for (int x=0;x<32;++x)
        scene.map.tiles[y*32+x].terrain=y<9 ? 1 : y==9 ? 2 : 6;
    scene.playerSlotCount=2;
    scene.nextUnitId=40;
    for (int p=0;p<2;++p) {
        auto &player=scene.players[p];
        player.active=player.human=true;
        scene.civilizations[p]=player.civilization=p ? 4 : 6;
        player.diplomacy.fill(3);
        player.diplomacy[p+1]=0;
    }
    std::string err;
    check(game.initScenario(scene,&err),err.c_str());
    const auto ship=game.spawnObjectForTesting(6,842,1,7.5f,17.5f);
    const auto passenger=game.spawnObjectForTesting(6,1082,1,18.75f,17.25f);
    const auto shooter=game.spawnObjectForTesting(4,303,2,21.75f,17.25f);
    game.update(0,{});
    const float hp=game.objectHitPoints(passenger);
    check(game.garrisonForTesting(passenger,ship) && game.issueAttackForTesting(shooter,passenger),
          "Order a melee passenger to board while a trooper shoots from behind");
    // The passenger may regenerate to full health before reaching the ship.
    bool hit=false,retaliated=false;
    for (int tick=0;tick<540 && game.garrisonContainerForTesting(passenger)<0;++tick) {
        game.update(.075f,{});
        hit |= game.objectHitPoints(passenger)<hp;
        retaliated |= game.attackTargetForTesting(passenger)==shooter;
    }
    check(hit && !retaliated &&
          game.garrisonContainerForTesting(passenger)==int(ship),
          "A hit cannot start a second pursuit during a human boarding order");
}

static void navalBoardingChecks(swgb::Assets &assets) {
    shipyardPlacementChecks(assets);
    constexpr int size=32;
    constexpr int ships[]={838,839,841,840,191,842,1513,1515};
    const auto actor=[](int id,int master,float x,float y,int container=-1) {
        swgb::ScenarioUnit unit;
        unit.spawnId=id; unit.unitId=master; unit.state=2; unit.player=1;
        unit.x=x; unit.y=y; unit.garrisonedInId=container;
        return unit;
    };
    swgb::Game game(assets);
    boardingUnderFireChecks(game);
    const auto board=[&](int passenger=2,float dt=0.f) {
        game.setClassicHud(true);
        game.setKeyboardMouseControls(true);
        check(game.selectObjectForTesting(passenger) && game.lookAtObject(1),"Select the passenger and locate its transport");
        swgb::InputState click;
        check(game.objectScreenPosition(1,960,544,click.pointerX,click.pointerY),"Locate the ship for a normal boarding order");
        click.commandPressed=true;
        game.update(dt,click);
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
        // A straight beach isolates the two point actions issued by the Garrison command.
        for (int y=0;y<size;++y) for (int x=0;x<size;++x)
            scene.map.tiles[y*size+x].terrain=x<16 ? 1 : x==16 ? 2 : 6;
        scene.units={actor(1,ships[civ-1],11.5f,8.5f),actor(2,83,18.5f,8.5f)};
        check(game.initScenario(scene,&err),err.c_str());
        const auto shipStart=game.objectPosition(1),workerStart=game.objectPosition(2);
        check(game.garrisonForTesting(2,1),"Order the naval transport to collect the worker");
        game.update(.075f,{});
        check(game.objectPosition(1)==shipStart && game.objectPosition(2)==workerStart,
              "Both point actions prepare on the first owner visit to an idle pickup");
        game.update(.075f,{});
        check(game.objectPosition(1)!=shipStart && game.objectPosition(2)!=workerStart,
              "The ship and the passenger start their approach on the second visit");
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
            scene.map.tiles[y*size+x].terrain=x==16 ? 2 : x<16 ? 22 : 0;
        scene.units={actor(1,ships[civ-1],10.5f,8.5f),actor(2,83,22.5f,8.5f)};
        check(game.initScenario(scene,&err),err.c_str());
        const std::array<float,2> orderedBerth{14.5f,size-16.5f};
        check(game.issuePointMoveForTesting(1,orderedBerth[0],orderedBerth[1]),"Order the ship to sail to a different berth");
        const auto passengerStart=game.objectPosition(2);
        board(2,.075f);
        check(game.pointMovementDestinationForTesting(1)==orderedBerth,
              "Boarding before the ship's first movement update keeps its ordered berth");
        check(game.objectPosition(2)==passengerStart,"The berth's Move child prepares before the passenger steps");
        for (int tick=1;tick<12;++tick) game.update(.075f,{});
        check(game.objectPosition(2)[0]>8.6f,
              "The passenger heads toward the planned berth while the ship is still across the water");
        bool continuedPastFirstContact=false;
        for (int tick=0;tick<300 && game.garrisonContainerForTesting(2)<0;++tick) {
            const auto ship=game.objectPosition(1),passenger=game.objectPosition(2);
            const float dx=std::max(0.f,std::abs(ship[0]-passenger[0])-.7f);
            const float dy=std::max(0.f,std::abs(ship[1]-passenger[1])-.7f);
            const float gap=std::hypot(dx,dy);
            if (gap<.85f && gap>.35f) continuedPastFirstContact=true;
            game.update(.075f,{});
        }
        check(continuedPastFirstContact,"The passenger completes its berth approach after entering boarding range");
        check(game.garrisonContainerForTesting(2)==1,"The passenger boards at the berth already ordered for the ship");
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
        for (int y=0;y<size;++y) for (int x=0;x<size;++x)
            scene.map.tiles[y*size+x].terrain=x==16 ? 2 : x<16 || (x>=18 && x<=21) ? 22 : 0;
        scene.units={actor(1,ships[civ-1],10.5f,8.5f),actor(2,83,22.5f,8.5f),actor(3,83,23.5f,9.5f)};
        check(game.initScenario(scene,&err),err.c_str());
        board();
        board(3);
        check(game.pointMovementDestinationForTesting(1)==std::array<float,2>{8.5f,size-16.5f},
              "Even if the passenger cannot reach the beach, the original action still sends the ship");
        for (int i=0;i<3;++i) game.update(.075f,{});
        const auto before=game.objectPosition(2);
        const auto passage=[&](int terrain) {
            for (int x=18;x<=21;++x) for (int y=7;y<=9;++y)
                game.setTerrainForTesting(y,size-1-x,terrain);
        };
        passage(0);
        for (int i=0;i<4;++i) game.update(.075f,{});
        check(game.objectPosition(2)==before,"The original one-second retry wait outlasts a briefly clear passage");
        passage(22);
        for (int i=0;i<600;++i) game.update(.075f,{});
        check(game.garrisonContainerForTesting(2)<0 && size-game.objectPosition(2)[1]>=22 &&
              size-game.objectPosition(1)[1]>15,"The ship reaches the isolated beach while the worker remains ashore");
        check(game.stopUnitForTesting(3),"Cancel the second passenger's boarding order");
        const auto stopped=game.objectPosition(3);
        passage(0);
        for (int i=0;i<600 && game.garrisonContainerForTesting(2)<0;++i) game.update(.075f,{});
        check(game.garrisonContainerForTesting(2)==1,
              "A waiting passenger retries boarding when the obstructed route opens");
        check(game.garrisonContainerForTesting(3)<0 && game.objectPosition(3)==stopped,
              "A stopped worker stays ashore after the same route opens");
        for (int y=0;y<size;++y) scene.map.tiles[y*size+17].terrain=2;
        scene.units={actor(1,ships[civ-1],10.5f,8.5f),actor(2,83,22.5f,8.5f),actor(3,83,17.5f,8.f)};
        check(game.initScenario(scene,&err),err.c_str());
        board();
        for (int i=0;i<600;++i) game.update(.075f,{});
        check(size-game.objectPosition(1)[1]<17,"The occupied beach initially sends the ship to the other site");
        check(game.damageObjectForTesting(3,1000),"Remove the worker occupying the near beach");
        for (int i=0;i<200;++i) game.update(.075f,{});
        check(size-game.objectPosition(1)[1]>16.9f && game.garrisonContainerForTesting(2)<0,
              "Rechecking the beach brings the waiting ship to the newly clear landing site");
        constexpr int otherTransports[][3]={{1036,500,603},{1040,502,622},{1046,514,626},{1042,508,624},
                                             {1038,249,277},{1044,517,629},{1521,919,989},{1522,923,991}};
        // A transport half a tile southeast of a tree projects onto the same
        // point. Republic 6 also reaches this overlap on a hillside.
        for (auto &tile:scene.map.tiles) tile.terrain=0;
        scene.units.clear();
        for (bool treeFirst:{true,false}) {
            check(game.initScenario(scene,&err),err.c_str());
            const auto plant=[&]{return game.spawnObjectForTesting(0,351,0,14.5f,14.5f);};
            auto tree=treeFirst ? plant() : 0u;
            const auto air=game.spawnObjectForTesting(civ,otherTransports[civ-1][0],1,15,15);
            if (!treeFirst) tree=plant();
            game.setKeyboardMouseControls(true);
            swgb::InputState click;
            float tx,ty;
            check(tree && air && game.lookAtObject(air) &&
                  game.objectScreenPosition(tree,960,544,tx,ty) &&
                  game.objectScreenPosition(air,960,544,click.pointerX,click.pointerY) &&
                  tx==click.pointerX && ty==click.pointerY,"Project an air transport directly over a tree");
            // Midpoint of the hit centres for three- and four-high outlines.
            click.pointerY-=21;
            click.selectPressed=true;
            game.update(0,click);
            check(game.selectedObjectIds()==std::vector<uint32_t>{air},
                  "The transport remains selectable over a tree in either spawn order");
            check(game.issuePointMoveForTesting(air,18,15),"Move the transport off the tree");
            for (int tick=0;tick<100;++tick) game.update(.075f,{});
            game.update(0,click);
            check(game.selectedObjectIds()==std::vector<uint32_t>{tree},
                  "The uncovered tree remains inspectable");
        }
        for (const int carrier:otherTransports[civ-1]) {
            for (auto &tile:scene.map.tiles) tile.terrain=0;
            scene.units={actor(1,carrier,10.5f,8.5f),actor(2,83,16.75f,9.25f),actor(3,83,15.25f,12.25f)};
            check(game.initScenario(scene,&err),err.c_str());
            board();
            const std::array<float,2> goal{9.5f,size-16.5f};
            check(game.pointMovementDestinationForTesting(1)==goal,
                  "An idle air transport or assault mech goes to the center of the passenger's tile");
            board(3);
            check(game.pointMovementDestinationForTesting(1)==goal,"A later passenger leaves the existing pickup order in place");
            for (int i=0;i<600 && (game.garrisonContainerForTesting(2)<0 || game.garrisonContainerForTesting(3)<0);++i)
                game.update(.075f,{});
            check(game.garrisonContainerForTesting(2)==1 && game.garrisonContainerForTesting(3)==1,
                  "Both workers board the arriving air transport or assault mech");
            const int capacity=assets.dat().civs[civ].units[carrier].garrisonCapacity;
            for (int i=0;i<capacity;++i) scene.units.push_back(actor(i+4,83,10.5f,8.5f,1));
            check(game.initScenario(scene,&err),err.c_str());
            const auto start=game.objectPosition(1);
            board();
            for (int i=0;i<100;++i) game.update(.075f,{});
            check(game.objectPosition(1)==start && game.garrisonContainerForTesting(2)<0 && game.garrisonedCount(1)==capacity,
                  "A full air transport or assault mech keeps its passengers and ignores the pickup");
        }
        // At this separation the gap between rectangular footprints is 0.95 tiles.
        scene.units={actor(1,ships[civ-1],16,8),actor(2,83,17.65f,8)};
        check(game.initScenario(scene,&err),err.c_str());
        check(game.garrisonForTesting(2,1) && game.garrisonContainerForTesting(2)==1,
              "A naval passenger in range boards during the order before either owner visit");
    }
    // The queued coastal pickup crosses two water corners before reaching the ship.
    swgb::Scenario shore;
    shore.map.width=shore.map.height=120;
    shore.map.tiles.resize(120*120);
    for (auto &tile:shore.map.tiles) tile.terrain=6;
    constexpr const char *rows[]={".+++~~++.TTT",".+~~~~~++TTT","++~~~~~~+.TT","~~~~~~~++TTT",
        "~~~~~~++..TT","~~~~~~+.TTTT","~~~~+++...TT","~~~~+.....TT","+++++....TTT",".........TTT","...........T"};
    for (int y=0;y<11;++y) for (int x=0;x<12;++x) {
        const char cell=rows[y][x];
        shore.map.tiles[(104+y)*120+90+x].terrain=cell=='~' ? 1 : cell=='+' ? 2 : cell=='T' ? 21 : 6;
    }
    shore.nextUnitId=100;
    shore.playerSlotCount=shore.enabledPlayerCount=1;
    shore.players[0].active=shore.players[0].human=true;
    for (int civ=1;civ<=8;++civ) {
        shore.players[0].civilization=shore.civilizations[0]=civ;
        std::string err;
        check(game.initScenario(shore,&err),err.c_str());
        const auto ship=game.spawnObjectForTesting(civ,ships[civ-1],1,107.5f,26.5f);
        const auto worker=game.spawnObjectForTesting(civ,83,1,114.5f,26.5f);
        check(game.issuePointMoveForTesting(ship,107,22) && game.garrisonForTesting(worker,ship),
              "Queue boarding before the transport begins moving");
        const auto near=[&](uint32_t id,float x,float y) {
            const auto p=game.objectPosition(id);
            return std::abs((120.f-p[1])-x)<.0001f && std::abs(p[0]-y)<.0001f;
        };
        for (int visit=1;visit<=143;++visit) {
            game.update(.075f,{});
            if (visit==84) check(near(worker,96.5f,110.5f),"Keep the regional turn that clears the first water tile");
            if (visit==109) check(near(worker,97.21716f,109.18284f),"Approach the ship along the exposed shore face");
            if (visit==132) check(near(worker,97.21716f,107.78284f),"Refine the final region against the stationary ship");
            if (visit==142) check(near(worker,97.3f,107.2f) && near(ship,98,107) && game.garrisonContainerForTesting(worker)<0,
                "The berth child finishes against the hull while the ship holds position");
        }
        check(game.garrisonContainerForTesting(worker)==int(ship) && near(ship,98,107),
              "The parent boards the worker on the following visit");
    }
    coastalPointRetryChecks(game,shore);
    failedPickupAfterYieldChecks(game);
    boardingQueueChecks(game);
    std::puts("PASS: original naval, air and mech boarding, occupied beaches, capacity and coastal boat retries");
}
