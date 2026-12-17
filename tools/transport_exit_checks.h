// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "naval_boarding_checks.h"

static void transportExitChecks(swgb::Assets &assets) {
    navalBoardingChecks(assets);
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
            selectTransportUnload(game,1);
            assertExit(game,2,14.01f,17.06358528f);
            assertExit(game,4,14.72f,17.37232590f);
            check(game.garrisonContainerForTesting(3)==2,"Nested crew remains in the mech at the matching shore position");

            check(game.initScenario(scenario,&error),error.c_str());
            check(game.setTerrainForTesting(17,49,22),"Block the first sampled exit on the shore");
            if (carrier==ships[civ]) game.setTerrainForTesting(17,51,22);
            selectTransportUnload(game,1,12345);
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
        selectTransportUnload(game,1);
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

        if (mech==277) {
            // Fixed bailout offsets can put infantry over water at the bank.
            scenario.units={actor(2,mech,13.82f,17.42f),actor(3,303,13.82f,17.42f,2)};
            check(game.initScenario(scenario,&error),error.c_str());
            for (int y=0;y<mapSize;++y)
                for (int x=15;x<=16;++x) game.setTerrainForTesting(x,y,22);
            check(game.damageObjectForTesting(2,game.objectHitPoints(2)+1),"Destroy the loaded shoreline mech");
            game.update(0,{});
            assertExit(game,3,13.82f,16.42f);
            const auto start=game.objectPosition(3);
            check(!game.segmentClearForTesting(3,start[0],start[1],14.5f,start[1]),
                  "Bailout cannot cross a second impassable tile");
            check(game.issuePatrolForTesting(3,23.5f,start[1]),"Leave the bailout tile toward the adjacent bank");
            bool reached=false;
            for (int tick=0;tick<450;++tick) {
                game.update(.075f,{});
                const float x=game.objectPosition(3)[0];
                if (x>22.f) reached=true;
                if (reached) check(x>=17.f,"Patrol cannot re-enter water after reaching land");
            }
            check(reached,"The released trooper walks onto land");
        }

        scenario.units={actor(2,mech,.25f,16),actor(10,83,.25f,16,2),
                        actor(11,83,.25f,16,2),actor(12,83,.25f,16,2)};
        check(game.initScenario(scenario,&error),error.c_str());
        check(game.damageObjectForTesting(2,game.objectHitPoints(2)+1),"Destroy the mech against the map edge");
        game.update(0,{});
        assertExit(game,10,.25f,15);
        assertExit(game,12,.25f,17);
        assertExit(game,11,0,16);
    }
    for (int civ=0;civ<8;++civ) {
        swgb::Scenario scenario;
        scenario.map.width=scenario.map.height=mapSize;
        scenario.map.tiles.resize(mapSize*mapSize);
        for (auto &tile:scenario.map.tiles) tile.terrain=22;
        scenario.map.tiles[17*mapSize+13].terrain=0;
        scenario.civilizations.fill(civ+1);
        scenario.players[0].active=scenario.players[0].human=true;
        scenario.players[0].civilization=civ+1;
        scenario.playerSlotCount=1;
        scenario.nextUnitId=40;
        scenario.units={actor(1,airTransports[civ],13.5f,17.5f),actor(2,83,13.5f,17.5f,1)};
        check(game.initScenario(scenario,&error),error.c_str());
        int cannotDo=0;
        game.setInterfaceSoundPlayer([&](int sound) { cannotDo+=sound==50303; });
        selectTransportUnload(game,1);
        check(game.garrisonContainerForTesting(2)==1 && !game.unloadActiveForTesting(1) && cannotDo==1,
              "Blocked original unload ends and sounds once with the passenger aboard");
        const auto failure=assets.localizedString(3007);
        check(game.statusMessageForTesting()==(failure.empty() ? "Too far away to unload." : failure),
              "A fully blocked unload displays the original local failure message");
        for (int y=46;y<55;++y) for (int x=13;x<22;++x) game.setTerrainForTesting(x,y,0);
        for (int tick=0;tick<20;++tick) game.update(.075f,{});
        check(game.garrisonContainerForTesting(2)==1 && cannotDo==1,
              "Opening the landing area does not restart the failed unload");
        selectTransportUnload(game,1);
        check(game.garrisonContainerForTesting(2)<0 && cannotDo==1,
              "A fresh unload click releases the passenger after the landing area opens");
        for (int carrier:{ships[civ],airTransports[civ]}) for (bool imported:{false,true}) {
            for (auto &tile:scenario.map.tiles) tile.terrain=0;
            if (carrier==ships[civ]) scenario.map.tiles[17*mapSize+13].terrain=22;
            scenario.units={actor(1,carrier,13.5f,17.5f),
                            actor(2,mechs[civ],13.5f,imported ? 17.5f : 16.3f,imported ? 1 : -1),
                            actor(4,mechs[civ],13.5f,imported ? 17.5f : 18.7f,imported ? 1 : -1)};
            check(game.initScenario(scenario,&error),error.c_str());
            for (const int passenger:{2,4}) {
                if (!imported) {
                    check(game.garrisonForTesting(passenger,1),"Assault Mech accepts an order to board the transport");
                    for (int tick=0;tick<120 && game.garrisonContainerForTesting(passenger)<0;++tick) game.update(.075f,{});
                }
                check(game.garrisonContainerForTesting(passenger)==1,"Assault Mech starts the unload aboard the transport");
            }
            for (int y=0;y<mapSize;++y) for (int x=0;x<mapSize;++x)
                game.setTerrainForTesting(x,y,x==17 && y==49 ? 0 : 22);
            const int warnings=cannotDo;
            selectTransportUnload(game,1);
            assertExit(game,4,14.51000023f,17.56358528f);
            check(game.garrisonContainerForTesting(2)==1 && !game.unloadActiveForTesting(1) && cannotDo==warnings+1,
                  imported ? "An imported passenger fills the only exit as soon as it lands" :
                             "A boarded passenger fills the only exit as soon as it lands");
            const auto partial=assets.localizedString(3008);
            check(game.statusMessageForTesting()==(partial.empty() ? "There is not enough room to unload all the units." : partial),
                  "A partially blocked unload displays the original local space message");
        }
        game.setInterfaceSoundPlayer({});
        for (auto &tile:scenario.map.tiles) tile.terrain=0;
        scenario.units={actor(1,airTransports[civ],13.5f,17.5f),actor(2,83,13.5f,17.5f,1),
                        actor(3,83,13.5f,18.16f)};
        check(game.initScenario(scenario,&error),error.c_str());
        const auto berth=game.objectPosition(1);
        selectTransportUnload(game,1,1,3);
        check(game.garrisonContainerForTesting(2)<0 && game.objectPosition(1)==berth,
              "Original Unload uses the footprint plus 0.3 clearance at an adjacent land click");

        // 4981f0 resolves (18,12) on this coast to original tile center (15.5,7.5)
        // for the ship, and preserves the land click for the air transport.
        for (int y=0;y<mapSize;++y) for (int x=0;x<mapSize;++x)
            scenario.map.tiles[y*mapSize+x].terrain=x<16 ? 22 : 0;
        for (const int carrier:{ships[civ],airTransports[civ]}) {
            scenario.units={actor(1,carrier,8.5f,8.5f),actor(2,83,8.5f,8.5f,1),actor(3,83,18,12)};
            check(game.initScenario(scenario,&error),error.c_str());
            selectTransportUnload(game,1,1,3);
            check(game.unloadActiveForTesting(1) && game.garrisonContainerForTesting(2)==1,
                  "A distant unload sends the loaded carrier toward its berth");
            for (int tick=0;tick<300 && game.unloadActiveForTesting(1);++tick) game.update(.075f,{});
            const auto arrival=game.objectPosition(1);
            const bool sea=carrier==ships[civ];
            check(!game.unloadActiveForTesting(1) &&
                  std::hypot(arrival[0]-(sea ? 7.5f : 12.f),arrival[1]-(sea ? 48.5f : 46.f))<.8f,
                  "Original terrain resolver chooses the movement berth for each carrier");
        }

        for (int y=0;y<mapSize;++y) for (int x=0;x<mapSize;++x)
            scenario.map.tiles[y*mapSize+x].terrain=x<12 || x>=20 ? 22 : 0;
        scenario.units={actor(1,ships[civ],8.5f,8.5f),actor(2,83,8.5f,8.5f,1),actor(3,83,23.5f,12)};
        check(game.initScenario(scenario,&error),error.c_str());
        selectTransportUnload(game,1,1,3);
        for (int tick=0;tick<300 && game.unloadActiveForTesting(1);++tick) game.update(.075f,{});
        const auto nearCoast=game.objectPosition(1);
        check(!game.unloadActiveForTesting(1) && game.garrisonContainerForTesting(2)<0 &&
              std::hypot(nearCoast[0]-7.5f,nearCoast[1]-52.5f)<.8f,
              "Clicking the far basin unloads the ship on the original reachable shore");
    }
    std::puts("PASS: stock transport unload coordinates, bailout pattern and nested carrier death turns across eight civilizations");
}
