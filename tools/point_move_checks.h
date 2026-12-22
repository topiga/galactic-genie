// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

static void obstructedPointMoveChecks(swgb::Assets &assets) {
    // Measured positions in original map coordinates, one visit every 75 ms.
    auto follow=[&](int civ,int unit,const std::vector<std::array<int,2>> &water,
                    int visits,float expectedX,float expectedY) {
        swgb::Scenario scene;
        scene.map.width=scene.map.height=120;
        scene.map.tiles.resize(120*120);
        for (auto &tile:scene.map.tiles) tile.terrain=5;
        for (const auto &tile:water) scene.map.tiles[tile[1]*120+tile[0]].terrain=1;
        scene.nextUnitId=100;
        scene.playerSlotCount=1;
        scene.players[0].active=scene.players[0].human=true;
        scene.players[0].civilization=civ;
        swgb::Game game(assets);std::string error;
        check(game.initScenario(scene,&error),error.c_str());
        const auto actor=game.spawnObjectForTesting(civ,unit,1,99.5f,34.5f);
        game.setAttackModeForTesting(actor,3);
        check(game.issuePointMoveForTesting(actor,99.f,30.f),"Issue independent point order across terrain");
        for (int i=0;i<visits;++i) game.update(.075f,{});
        const auto point=game.objectPosition(actor);
        check(std::hypot(120.f-point[1]-expectedX,point[0]-expectedY)<.0001f,
              "Independent mover follows the original terrain waypoint on the same visit");
        return game.objectFacing(actor);
    };
    follow(2,502,{{88,99}},119,89.3967056f,98.6700897f);
    follow(2,502,{{88,95},{88,96},{88,97},{88,99},{88,100},{88,101}},150,87.6874924f,102.5f);
    follow(1,448,{{90,99}},150,89.6304474f,98.8469238f);
    const float facing=follow(1,542,{{90,99}},150,89.8086548f,98.5380630f);
    check(std::abs(facing-4.712389f)<.00001f,
          "Podracer holds its heading when the next waypoint is within one movement step");
}

// A diagonal shoreline can have no cardinal exit. The centre-to-centre
// sweep is clear, but the same step from the edge of the tile hits water.
static void shorelinePointMoveChecks(swgb::Assets &assets) {
    auto follow = [&](bool reverse, bool gap) {
        swgb::Scenario scene;
        scene.map.width = scene.map.height = 32;
        scene.map.tiles.resize(32 * 32);
        for (auto &tile : scene.map.tiles) tile.terrain = 1;
        auto coord = [&](float v) { return reverse ? 32.f - v : v; };
        auto tileAt = [&](float x, float y) -> auto & {
            return scene.map.tiles.at(int(x) * 32 + 31 - int(y));
        };
        tileAt(coord(10.5f), coord(10.5f)).terrain = 4;
        for (int i = gap ? 12 : 11; i < 25; ++i)
            tileAt(coord(i + 0.5f), coord(11.5f)).terrain = 4;
        scene.nextUnitId = 1;
        scene.playerSlotCount = 1;
        scene.players[0].active = scene.players[0].human = true;
        scene.players[0].civilization = 1;
        swgb::Game game(assets);
        std::string error;
        check(game.initScenario(scene, &error), error.c_str());
        const auto actor = game.spawnObjectForTesting(1, 83, 1, coord(10.677f), coord(10.2754f));
        check(game.issuePointMoveForTesting(actor, coord(22.5f), coord(11.5f)), "Order a shoreline crossing");
        for (int i = 0; i < 320; ++i) {
            game.update(.075f, {});
            const auto pos = game.objectPosition(actor);
            check(tileAt(pos[0], pos[1]).terrain == 4, "Shoreline movement stays on land");
        }
        const auto end = game.objectPosition(actor);
        if (gap)
            check(int(coord(end[0])) == 10 && int(coord(end[1])) == 10, "A water gap stays closed");
        else
            check(std::hypot(coord(end[0]) - 22.5f, coord(end[1]) - 11.5f) < .01f,
                  "An off-centre mover leaves a diagonal shore via its own tile centre");
    };
    follow(false, false);
    follow(true, false);
    follow(false, true);
}

static void pointMoveChecks(swgb::Assets &assets) {
    obstructedPointMoveChecks(assets);
    shorelinePointMoveChecks(assets);
    for (int type : {401,574}) {
        swgb::Scenario divided;
        divided.map.width=divided.map.height=40;
        divided.map.tiles.resize(40*40);
        for (auto &tile:divided.map.tiles) tile.terrain=5;
        // A continuous strip of water separates the formation from its slots.
        for (int i=0;i<40;++i) divided.map.tiles[16*40+i].terrain=1;
        divided.nextUnitId=1;
        divided.playerSlotCount=1;
        divided.players[0].active=divided.players[0].human=true;
        divided.players[0].civilization=1;
        swgb::Game group(assets);
        std::string error;
        check(group.initScenario(divided,&error),error.c_str());
        const auto first=group.spawnObjectForTesting(1,type,1,7.5f,14.5f);
        const auto second=group.spawnObjectForTesting(1,type,1,7.5f,15.5f);
        group.groupMoveForTesting({first,second},24.5f,16.5f);
        check(group.marchGroupForTesting(first) &&
              group.marchGroupForTesting(first)==group.marchGroupForTesting(second),
              "Troops start together on the reachable part of a crossing");
        for (int tick=0;tick<800;++tick) group.update(.075f,{});
        for (auto id:{first,second}) {
            const float x=group.objectPosition(id)[0];
            check(x>14 && x<16 && !group.marchGroupForTesting(id),
                  "The formation stops on the near bank");
        }
        check(group.movingObjects().empty(),"Unreachable final slots leave no active movement orders");
        group.groupMoveForTesting({first,second},5.5f,16.5f);
        for (int tick=0;tick<500;++tick) group.update(.075f,{});
        check(group.objectPosition(first)[0]<7 && group.objectPosition(second)[0]<7 &&
              group.movingObjects().empty(),"Both troops can march back from the bank and stop");
    }
    swgb::Scenario scenario;
    scenario.map.width=scenario.map.height=32;
    scenario.map.tiles.resize(32*32);
    scenario.nextUnitId=1;
    scenario.playerSlotCount=1;
    scenario.players[0].active=true;
    scenario.players[0].human=true;
    scenario.players[0].civilization=1;
    auto &workerType=const_cast<swgb::dat::DatFile &>(assets.dat()).civs[1].units[83];
    struct Restore {
        swgb::dat::Unit &unit;float x,y;
        ~Restore(){unit.collisionSize[0]=x;unit.collisionSize[1]=y;}
    } restore{workerType,workerType.collisionSize[0],workerType.collisionSize[1]};
    workerType.collisionSize[0]=.5f;workerType.collisionSize[1]=.25f;
    // Startup snapshots effective prototypes; author the fixture before it runs.
    swgb::Game game(assets);std::string error;
    check(game.initScenario(scenario,&error),error.c_str());
    const auto worker=game.spawnObjectForTesting(1,83,1,10,10);
    check(worker!=0,"Independent point-move fixture");
    auto moving=[&](uint32_t id) {
        const auto list=game.movingObjects();
        return std::any_of(list.begin(),list.end(),[&](const swgb::MovingObjectInfo &o){return o.spawnId==id;});
    };
    game.groupMoveForTesting({worker},15,10);
    const bool previousPath=moving(worker);
    game.groupMoveForTesting({worker},10.5f,10.25f);
    const bool cornerComplete=!moving(worker);
    for(int i=0;i<10;++i) game.update(1.f/30,{});
    const bool stayed=game.objectPosition(worker)==std::array<float,2>{10,10};
    game.groupMoveForTesting({worker},10.5001f,10.25f);
    const bool outsideMoves=moving(worker);
    game.groupMoveForTesting({worker},10.5f,10.2501f);
    const bool shortAxisMoves=moving(worker);
    check(previousPath && cornerComplete && stayed,
          "Original point action completes at rectangular footprint corner and cancels old path");
    check(outsideMoves && shortAxisMoves,"Point just beyond either footprint axis still requests movement");
    const auto a=game.spawnObjectForTesting(1,307,1,20,20);
    const auto b=game.spawnObjectForTesting(1,307,1,22,20);
    check(a && b,"Formation point-move fixtures");
    game.groupMoveForTesting({a,b},25,20);
    check(moving(a) && moving(b),"Formation destinations retain their separate movement path");
    {
        swgb::Game squads(assets);check(squads.initScenario(scenario,&error),error.c_str());
        std::vector<uint32_t> ids;
        for (auto position:std::array<std::array<float,2>,6>{{{3,3},{21,3},{4,3},{22,3},{13,26},{14,26}}})
            ids.push_back(squads.spawnObjectForTesting(1,307,1,position[0],position[1]));
        squads.groupMoveForTesting(ids,13,28);
        const auto west=squads.marchGroupForTesting(ids[0]),east=squads.marchGroupForTesting(ids[1]);
        check(west && east && west!=east && west==squads.marchGroupForTesting(ids[2]) &&
              east==squads.marchGroupForTesting(ids[3]),"One ground order keeps the two distant squads in separate formations");
        check(!squads.marchGroupForTesting(ids[4]) && !squads.marchGroupForTesting(ids[5]),
              "Troops already within ten tiles of the destination move individually");
        squads.groupMoveForTesting({ids[0], ids[2]}, 3, 10);
        check(squads.marchGroupForTesting(ids[0]) &&
              squads.marchGroupForTesting(ids[0]) == squads.marchGroupForTesting(ids[2]),
              "A second nearby order keeps the selected members of an existing march together");
        squads.groupMoveForTesting({ids[0]}, 13, 28);
        check(!squads.marchGroupForTesting(ids[0]),
              "An individually reordered unit leaves its previous march");
    }
    {
        swgb::Game split(assets);
        check(split.initScenario(scenario,&error),error.c_str());
        const auto first=split.spawnObjectForTesting(1,307,1,6,12);
        const auto second=split.spawnObjectForTesting(1,307,1,6,13);
        const auto scout=split.spawnObjectForTesting(1,307,1,6,14);
        split.groupMoveForTesting({first,second,scout},26,13);
        for(int tick=0;tick<45;++tick) split.update(.075f,{});
        const auto original=split.marchGroupForTesting(first);
        check(original && split.marchGroupForTesting(second)==original &&
              split.marchGroupForTesting(scout)==original,"All three troops are marching before the split");
        split.groupMoveForTesting({scout},6,26);
        for(int tick=0;tick<650;++tick) split.update(.075f,{});
        check(split.objectPosition(first)[0]>24 && split.objectPosition(second)[0]>24 &&
              split.objectPosition(scout)[1]>24 && !split.marchGroupForTesting(first) &&
              !split.marchGroupForTesting(second),"Redirecting one troop lets the remaining formation finish its march");
    }
    {
        swgb::Game march(assets);
        check(march.initScenario(scenario,&error),error.c_str());
        const auto trooper=march.spawnObjectForTesting(1,307,1,7,12);
        const auto hero=march.spawnObjectForTesting(1,658,1,7,14);
        march.groupMoveForTesting({hero,trooper},25,13);
        const auto front=march.moveAnchorForTesting(trooper),rear=march.moveAnchorForTesting(hero);
        check(march.marchGroupForTesting(hero) && march.marchGroupForTesting(hero)==march.marchGroupForTesting(trooper) &&
              front[0]>rear[0] && std::abs(front[1]-rear[1])<.01f,
              "Original hero mode puts Bib Fortuna behind regular ranged troops on a line march");
    }
    {
        swgb::Game line(assets);
        check(line.initScenario(scenario,&error),error.c_str());
        const auto left=line.spawnObjectForTesting(1,307,1,7,12);
        const auto right=line.spawnObjectForTesting(1,307,1,7,14);
        line.groupMoveForTesting({left,right},25,13);
        const auto a=line.moveAnchorForTesting(left),b=line.moveAnchorForTesting(right);
        const float diameter=2.f*assets.dat().civs[1].units[307].collisionSize[0];
        check(std::abs(a[0]-25)<.001f && std::abs(b[0]-25)<.001f &&
              std::abs(std::abs(a[1]-b[1])-diameter)<.001f,
              "Line formation keeps the original touching troop slots");
        for(int tick=0;tick<650;++tick) line.update(.075f,{});
        const auto settledLeft=line.objectPosition(left),settledRight=line.objectPosition(right);
        check(std::hypot(settledLeft[0]-a[0],settledLeft[1]-a[1])<.1f &&
              std::hypot(settledRight[0]-b[0],settledRight[1]-b[1])<.1f,
              "Both formation members can reach adjacent slots without spreading apart");
    }
    std::puts("PASS: independent initial point-action footprint completion, cancellation and formation isolation");
}
