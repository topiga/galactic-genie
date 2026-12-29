// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
static void tacticalAttackGameplayChecks(swgb::Assets &assets) {
    swgb::Scenario scenario;scenario.map.width=scenario.map.height=64;scenario.map.tiles.resize(64*64);
    scenario.nextUnitId=1;scenario.playerSlotCount=2;scenario.civilizations.fill(1);
    for(int i=0;i<2;++i){scenario.players[i].active=true;scenario.players[i].human=i==0;scenario.players[i].civilization=1;}
    swgb::Game game(assets);std::string error;uint32_t actor=0,target=0;
    const auto reset=[&] {
        check(game.initScenario(scenario,&error),error.c_str());
        game.setDiplomacyForTesting(1,2,3);game.setDiplomacyForTesting(2,1,3);
        actor=game.spawnObjectForTesting(1,329,1,20,20);
        target=game.spawnObjectForTesting(1,83,2,23,20);
        check(actor && target,"Tactical attack fixture");
        game.setAttackModeForTesting(actor,3);game.setAttackModeForTesting(target,3);
    };
    reset();check(game.queueAttackForTesting(actor,target),"Stage tactical attack");
    game.updatePaused(1,{});
    check(game.stagedTacticalCountForTesting()==1 && !game.attackTargetForTesting(actor),"Pause retains unexecuted attack staging");
    game.update(0,{});
    check(!game.stagedTacticalCountForTesting() && !game.attackTargetForTesting(actor),"Owner flush does not apply attack");
    game.update(0,{});
    check(game.attackTargetForTesting(actor)==target,"Local drain activates the captured attack target");
    reset();check(game.issuePointMoveForTesting(actor,28,20),"Old movement before rejected forced attack");
    check(game.queueAttackForTesting(actor,target),"Queue attack before target destruction");game.update(0,{});
    check(game.damageObjectForTesting(target,100000),"Destroy queued attack target");game.update(0,{});
    check(!game.attackTargetForTesting(actor) && game.pointMovementStatusForTesting(actor)==-1,
          "Forced attack clears old task even when its target disappears before activation");
    reset();check(game.queueAttackForTesting(actor,target),"Queue attack before actor ownership changes");game.update(0,{});
    check(game.transferObjectForTesting(actor,2),"Transfer queued attacking actor");game.update(0,{});
    check(!game.attackTargetForTesting(actor),"Tactical attack revalidates actor ownership");
    reset();check(game.queueAttackForTesting(actor,target),"Queue attack before session replacement");
    check(game.initScenario(scenario,&error) && !game.stagedTacticalCountForTesting(),"Session reset discards queued attacks");
    std::puts("PASS: tactical attack staging, pause, delayed activation, missing targets, ownership and reset");
}

static void explorationGameplayChecks(swgb::Assets &assets) {
    using Tiles = std::vector<std::array<int,2>>;
    check(swgb::openPointRoute(128,32,13,37,3)==Tiles{{32,8},{37,3}},
          "Seed 2 scout keeps the original tile turn");
    check(swgb::openPointRoute(32,8,13,13,4)==Tiles{{12,9},{12,5},{13,4}} &&
          swgb::openPointRoute(32,18,3,13,13)==Tiles{{13,8},{13,13}} &&
          swgb::openPointRoute(32,13,13,23,8)==Tiles{{18,8},{23,8}},
          "Original point-search ties and first discovery across directions");
    check(swgb::openPointRoute(32,8,13,20,13)==Tiles{{20,13}} &&
          swgb::openPointRoute(32,8,13,32,13).empty(),
          "Straight tile route and map bounds");
    for (int xSign : {-1,1}) for (int ySign : {-1,1}) {
        const int sx=xSign<0?5:4, sy=ySign>0?5:15;
        const int tx=sx+xSign,ty=sy+10*ySign;
        const auto corner=swgb::buildCoarsePathGrid(32,[&](int x,int y) { return x!=sx || y!=ty; });
        check(swgb::tilePointRoute(corner,sx,sy,tx,ty)==Tiles{{sx,ty-2*ySign},{tx,ty-ySign},{tx,ty}},
              "A blocked cardinal neighbour moves the original diagonal turn one tile earlier");
    }
    const auto obstacle=swgb::buildCoarsePathGrid(32,[](int x,int y) {
        return x<6 || x>8 || y<6 || y>9;
    });
    check(swgb::tilePointRoute(obstacle,3,8,11,8)==Tiles{{5,10},{9,10},{11,8}} &&
          swgb::tilePointRoute(obstacle,3,8,11,8,1).empty(),
          "The tile search follows the original obstructed detour within its expansion budget");
    const auto closedLane=swgb::buildCoarsePathGrid(16,[](int x,int y){return y==6 && x>=3 && x<=8;});
    check(swgb::tilePointRoute(closedLane,3,6,3,6,{},20001,true)==Tiles{{3,6}} &&
          swgb::tilePointRoute(closedLane,3,6,3,6).empty(),
          "A partial tile search reports the current tile when it already satisfies the goal");
    const auto adjacentBlocked=[](int x,int y){return x==4 && y==6;};
    check(swgb::tilePointRoute(closedLane,3,6,4,6,adjacentBlocked,20001,true)==Tiles{{3,6}} &&
          swgb::tilePointRoute(closedLane,3,6,10,6,{},20001,true)==Tiles{{8,6}} &&
          swgb::tilePointRoute(closedLane,3,6,10,6).empty(),
          "Partial tile searches retain the closest popped tile, including the current tile at a blocked turn");
    const auto cache = swgb::buildCoarsePathGrid(32, [](int x,int y) {
        return (x*31 + y*27 + x*y*7 + x*x) % 29 >= 7;
    });
    // 497ba0 regenerated this complete original cache with the same tile mask.
    const std::array<uint32_t,4> cacheHashes{0x6e8250d3,0xa5eecdd4,0x6b843905,0x52698ec5};
    for (int level = 0; level < 4; ++level) {
        uint32_t hash = 2166136261u;
        for (const auto &cell : cache.levels[level]) {
            hash = (hash ^ cell.edges) * 16777619u;
            hash = (hash ^ cell.flags) * 16777619u;
        }
        check(hash == cacheHashes[level], "Original coarse connectivity and subdivision flags");
    }
    const auto depotGrid=swgb::buildCoarsePathGrid(32,[](int x,int y) {
        return !(x>=12 && x<16 && y>=8 && y<12) && !(x>=1 && x<5 && y>=25 && y<29);
    });
    check(swgb::coarseTargetRoute(depotGrid,27,25,14,10,2.35f)==Tiles{{25,23},{23,20},{19,15},{16,10}} &&
          swgb::coarseTargetRoute(depotGrid,1,10,14,10,2.35f)==Tiles{{8,10},{14,12}},
          "Coarse livestock routes cross the original block edges and approach the depot from either side");
    const auto island=swgb::buildCoarsePathGrid(32,[](int x,int y) {
        return x<8 || x>=24 || y<8 || y>=24 || (x>=15 && x<18 && y>=15 && y<18);
    });
    check(swgb::coarseTargetRoute(island,4,16,16,16,0).empty() &&
          swgb::coarseTargetRoute(island,4,16,16,16,0,true)==Tiles{{7,16}} &&
          swgb::coarseTargetRoute(island,27,27,15,15,0,true)==Tiles{{23,26},{15,25},{7,24},{7,23},{7,15},{7,15}},
          "Unreachable goals retain the first closest popped block only for partial searches");
    const auto wall=swgb::buildCoarsePathGrid(32,[](int x,int y) {
        return x!=17 && !(x==4 && (y==19 || y==20));
    });
    check(swgb::coarseTargetRoute(wall,5,10,26,18,0,true)==Tiles{{8,12},{16,15},{16,16},{16,17}},
          "Weighted turns preserve the original tie between approach blocks beside a wall");
    const auto blocked=swgb::buildCoarsePathGrid(32,[](int x,int y) {
        return !(x>=12 && x<20 && y>=8 && y<16);
    });
    check(swgb::coarseTargetRoute(blocked,1,1,13,9,.35f)==Tiles{{8,6},{11,8},{11,9}},
          "An enclosed destination uses the original goal block when no adjacent tile is in range");
    check(swgb::tileTargetRoute(120,27,97,16,82,14,82,2,2)==Tiles{{16,86},{16,84},{15,83}},
          "Original 2031 route reaches the first occupied Command Center tile");
    check(swgb::tileTargetRoute(32,25,3,16,10,14,10,2,2)==Tiles{{18,10},{16,10}} &&
          swgb::tileTargetRoute(32,14,25,14,12,14,10,2,2)==Tiles{{14,12}},
          "Original object searches can terminate on the coarse tile before reaching the footprint");
    // A tree borders the west approach. A diagonal may enter the receiver only if both flanks are clear.
    const auto passable=[](int x,int y) {
        const bool depot=x>=12 && x<16 && y>=8 && y<12;
        return !depot && !(x==14 && y==6);
    };
    check(swgb::tileTargetRoute(32,1,6,14,7,14,10,2,2,passable,[](int,int){return true;})==
              Tiles{{12,6},{13,7},{13,8}},
          "A herd turns along the Command Center face before stepping inside its footprint");
    for (bool peer : {false,true}) {
        const auto herdRoute=swgb::tileTargetRoute(32,23,1,17,13,15,13,2,2,[&](int x,int y) {
            const bool depot=x>=13 && x<17 && y>=11 && y<15;
            return !depot && !(x==17 && y==6) && !(x==15 && y==9) && !(peer && x==23 && y==0);
        });
        check(herdRoute==(peer ? Tiles{{23,7},{17,13}} : Tiles{{18,6},{18,12},{17,13}}),
              "A livestock return route changes its first turn when a peer occupies the neighboring tile");
    }
    swgb::Scenario scenario;scenario.map.width=scenario.map.height=64;scenario.map.tiles.resize(64*64);
    scenario.nextUnitId=1;scenario.playerSlotCount=2;scenario.civilizations.fill(1);
    for(int i=0;i<2;++i){scenario.players[i].active=true;scenario.players[i].human=i==0;scenario.players[i].civilization=1;}
    swgb::Game game(assets);std::string error;check(game.initScenario(scenario,&error),error.c_str());
    game.setDiplomacyForTesting(1,2,3);game.setDiplomacyForTesting(2,1,3);
    {
        swgb::Game passing(assets);
        check(passing.initScenario(scenario,&error),error.c_str());
        const auto scout=passing.spawnObjectForTesting(1,550,1,34,35);
        const auto bantha=passing.spawnObjectForTesting(1,833,1,33.08f,34.5f);
        check(passing.issuePointMoveForTesting(bantha,16.5f,34.5f),"Start the Bantha along its lane");
        passing.update(.075f,{}); // Plan the route before the Bantha takes its first step.
        passing.update(.075f,{});
        check(passing.issueExploreForTesting(scout,24,35),"Send the scout past the moving Bantha");
        for (int tick=0;tick<3;++tick) passing.update(.075f,{});
        const auto held=passing.objectPosition(bantha);
        for (int tick=0;tick<6;++tick) passing.update(.075f,{});
        const auto position=passing.objectPosition(scout);
        check(passing.objectPosition(bantha)==held && std::abs(position[0]-32.548f)<.0001f && position[1]==35,
              "The scout continues straight while the yielding Bantha clears its local path");
    }
    {
        swgb::Game crossing(assets);
        check(crossing.initScenario(scenario,&error),error.c_str());
        const auto scout=crossing.spawnObjectForTesting(1,550,1,22.635f,49.005f);
        const auto bantha=crossing.spawnObjectForTesting(1,833,1,21.824f,49.959f);
        check(crossing.issueExploreForTesting(scout,17,50) &&
              crossing.issuePointMoveForTesting(bantha,24.5f,45.5f),"Start two crossing movement actions");
        for (int step=0;step<6;++step) crossing.update(.075f,{});
        const auto waiting=crossing.objectPosition(bantha);
        const auto passing=crossing.objectPosition(scout);
        for (int step=0;step<6;++step) crossing.update(.075f,{});
        check(crossing.objectPosition(bantha)==waiting && crossing.objectPosition(scout)[0]<passing[0],
              "A crossing scout advances while the Bantha yields for six updates");
        crossing.update(.075f,{});
        check(crossing.objectPosition(bantha)[0]>waiting[0],"The Bantha resumes after the half-second yield");
    }
    {
        swgb::Game crossing(assets);
        check(crossing.initScenario(scenario,&error),error.c_str());
        const auto scout=crossing.spawnObjectForTesting(1,550,1,22.635f,49.005f);
        const auto wildlife=crossing.spawnObjectForTesting(0,1249,0,21.824f,49.959f);
        check(crossing.issueExploreForTesting(scout,17,50) &&
              crossing.issuePointMoveForTesting(wildlife,24.5f,45.5f),"Start scout and Gaia crossing");
        for (int step=0;step<3;++step) crossing.update(.075f,{});
        const auto atContact=crossing.objectPosition(wildlife);
        crossing.update(.075f,{});
        const auto held=crossing.objectPosition(wildlife);
        check(held!=atContact,"An earlier owner integrates its admitted step before yielding");
        for (int step=0;step<6;++step) {
            crossing.update(.075f,{});
            check(crossing.objectPosition(wildlife)==held,"Gaia holds its position through the scout's crossing");
        }
        crossing.update(.075f,{});
        check(crossing.objectPosition(wildlife)!=held,"Gaia resumes on its own turn after the wait");
    }
    {
        auto field=scenario;
        field.map.width=field.map.height=120;
        field.map.tiles.assign(120*120,{});
        swgb::Game crossing(assets);
        check(crossing.initScenario(field,&error) && crossing.loadAiSourceForTesting(2,"crossing","",{},&error),
              "Start a scout and a captured herd on flat terrain");
        const auto spawn=[&](int owner,int master,float x,float y) {
            return crossing.spawnObjectForTesting(owner?1:0,master,owner,y,120-x);
        };
        spawn(2,109,47,13);
        const auto scout=spawn(2,550,51.25f,2.65f);
        const auto first=spawn(0,833,55.5f,1.5f), second=spawn(0,833,55.5f,.5f);
        spawn(0,833,52.5f,1.5f); spawn(0,833,52.5f,.5f);
        spawn(0,350,49.5f,6.5f); spawn(0,350,47.5f,9.5f); spawn(2,70,48,4);
        std::array<float,2> held{};
        for (int frame=0;frame<=54;++frame) {
            if (frame==6) check(crossing.issueExploreForTesting(scout,3,63,true),"Send scout across herd");
            crossing.update(.075f,{});
            const auto animal=crossing.objectPosition(first), peer=crossing.objectPosition(second);
            if (frame==33) {
                bool newTurn=false;
                for (const auto &m:crossing.movingObjects()) if (m.spawnId==first)
                    newTurn=m.waypointX==2.5f && 120-m.waypointY==54.5f;
                check(newTurn && 120-animal[1]==55.5f,"Predicting the scout collision installs the next tile leg");
            }
            if (frame==46) held=peer;
            if (frame==47) { check(peer!=held,"Already-updated peer integrates its pending step"); held=peer; }
            if (frame>=48 && frame<=53) check(peer==held,"Peer stays still through the resume prediction");
            if (frame==54) check(peer!=held,"Both herd members continue after the timed yield");
        }
    }
    {
        swgb::Game herd(assets);
        check(herd.initScenario(scenario,&error) && herd.loadAiSourceForTesting(2,"crossing","",{},&error),
              "Start a two-animal return past a single tree");
        herd.spawnObjectForTesting(0,833,0,23.5f,16.5f);
        const auto follower=herd.spawnObjectForTesting(0,833,0,22.5f,17.5f);
        herd.spawnObjectForTesting(1,109,2,13,17);
        herd.spawnObjectForTesting(0,350,0,19.5f,17.5f);
        herd.spawnObjectForTesting(1,550,2,24.5f,17.5f);
        std::array<float,2> held{};
        for (int tick=0;tick<=135;++tick) {
            herd.update(.075f,{});
            const auto pose=herd.objectPosition(follower);
            if (tick==128) held=pose;
            if (tick>128 && tick<=134) check(pose==held,"The yielding herd member holds through prediction");
            if (tick==134) {
                bool bypass=false;
                for (const auto &m:herd.movingObjects()) if (m.spawnId==follower)
                    bypass=std::abs(m.waypointX-16.2361f)<.002f && std::abs(m.waypointY-17.3594f)<.002f;
                check(bypass,"Expiry predicts the single moving peer's tangent before integration");
            }
            if (tick==135) check(pose!=held,"The follower moves along its new tangent on the next turn");
        }
    }
    for (bool openEarly : {true,false}) {
        swgb::Game herd(assets);
        check(herd.initScenario(scenario,&error) && herd.loadAiSourceForTesting(2,"depot","",{},&error),
              "Start a herd with one member obstructing its depot approach");
        const auto peer=herd.spawnObjectForTesting(0,833,0,23.5f,16.2f);
        const auto animal=herd.spawnObjectForTesting(0,833,0,22.5f,17.5f);
        herd.spawnObjectForTesting(1,109,2,13,17);
        herd.spawnObjectForTesting(0,350,0,19.5f,17.5f);
        herd.spawnObjectForTesting(1,550,2,24.5f,17.5f);
        std::array<float,2> held{};
        for (int tick=0;tick<=(openEarly ? 181 : 239);++tick) {
            herd.update(.075f,{});
            const auto pose=herd.objectPosition(animal);
            if (tick==172) {
                held=pose;
                check(std::hypot(pose[0]-16.146715f,pose[1]-16.767879f)<.001f,
                      "The partial depot approach reaches its last clear hull exit");
            }
            if (tick>172 && tick<=179) check(pose==held,"Partial route retries preserve the animal's position");
            if (openEarly && tick==178) check(herd.issuePointMoveForTesting(peer,2,2),"Move the obstructing animal away");
            if (!openEarly && tick>=172 && tick<=208)
                check(pose==held && herd.objectGraphicForTesting(animal)==(tick==208 ? 1 : 5),
                      "Ten unsuccessful searches leave the herd stationary until the child restores standing");
            if (!openEarly && tick==239)
                check(std::hypot(pose[0]-15.31153f,pose[1]-17.16464f)<.001f && herd.objectGraphicForTesting(animal)==1,
                      "The parent requests a fresh depot route past the stationary peer");
            if (openEarly && tick==181) check(pose!=held,"The original movement child resumes when space opens");
        }
    }
    {
        swgb::Game crossing(assets);
        check(crossing.initScenario(scenario,&error),error.c_str());
        const auto scout=crossing.spawnObjectForTesting(1,550,1,24.5f,33.5f);
        crossing.spawnObjectForTesting(0,833,0,24.5f,36.5f);
        crossing.spawnObjectForTesting(0,833,0,23.75f,38.49f);
        crossing.update(.075f,{});
        check(crossing.issueExploreForTesting(scout,24,38,true),"Start a scout leg past two Banthas");
        crossing.update(.075f,{});
        crossing.update(.075f,{});
        const auto pos=crossing.objectPosition(scout);
        check(std::hypot(pos[0]-24.547735f,pos[1]-33.675110f)<.0001f,
              "A Bantha beside the destination leaves the scout free to turn around the one on its path");
    }
    for (bool stopPeer : {false,true}) {
        swgb::Game field(assets);
        check(field.initScenario(scenario,&error),error.c_str());
        field.spawnObjectForTesting(1,109,1,10,50);
        const auto scout=field.spawnObjectForTesting(1,550,1,20.5f,39.5f);
        const auto peer=field.spawnObjectForTesting(1,833,1,16.94f,42.9f);
        check(field.issuePointMoveForTesting(peer,2,63),"Start a crossing before the scout plans its route");
        for (int tick=0;tick<5;++tick) field.update(.075f,{});
        if (stopPeer) {
            check(field.stopUnitForTesting(peer),"Stop the crossing unit at the same position");
            field.update(.075f,{});
        }
        check(field.issueExploreForTesting(scout,10.5f,47.5f,true),"Explore past the crossing unit");
        field.update(.075f,{});
        bool firstLeg=false;
        for (const auto &m:field.movingObjects()) if (m.spawnId==scout)
            firstLeg=m.waypointX==18.5f && m.waypointY==(stopPeer ? 40.5f : 39.5f);
        check(firstLeg,"The coarse shortcut retains stationary obstructions and ignores moving ones");
    }
    {
        swgb::Game crossing(assets);
        check(crossing.initScenario(scenario,&error),error.c_str());
        const auto scout=crossing.spawnObjectForTesting(1,550,1,20,40);
        const auto peer=crossing.spawnObjectForTesting(1,833,1,19.7f,40.05f);
        check(crossing.issuePointMoveForTesting(peer,17,37),"Start the crossing animal");
        crossing.update(.075f,{});
        check(crossing.issueExploreForTesting(scout,25,35,true),
              "Start an exploration step inside a crossing unit's expanded footprint");
        crossing.update(.075f,{});
        crossing.update(.075f,{});
        const auto p=crossing.objectPosition(scout);
        bool hasExit=false;
        for (const auto &m:crossing.movingObjects()) if (m.spawnId==scout)
            hasExit=m.waypointX==p[0] && m.waypointY==p[1]-.5f;
        check(hasExit,"The scout takes the half-tile exit from the overlapping peer");
    }
    for (bool stopPeer : {false,true}) {
        swgb::Game crossing(assets);
        check(crossing.initScenario(scenario,&error),error.c_str());
        const auto scout=crossing.spawnObjectForTesting(1,550,1,24.2f,stopPeer ? 32.55f : 32.25f);
        const auto bantha=crossing.spawnObjectForTesting(1,833,1,24.5f,34.5f);
        check(crossing.issueExploreForTesting(scout,24,34,true) &&
              crossing.issuePointMoveForTesting(bantha,20,30),"Start crossing paths over the exploration goal");
        const int contactTick=stopPeer ? 7 : 8;
        for(int tick=0;tick<contactTick;++tick) crossing.update(.075f,{});
        const auto contact=crossing.objectPosition(scout);
        if (stopPeer) check(crossing.stopUnitForTesting(bantha),"Stop the peer covering the final waypoint");
        for (int tick=0;tick<8;++tick) {
            crossing.update(.075f,{});
            check(crossing.objectPosition(scout)==contact && crossing.explorationChildStatusForTesting(scout)==0,
                  "A blocked final waypoint keeps the exploration child active through two local searches");
        }
        for (int tick=0;tick<45 && crossing.explorationChildStatusForTesting(scout)==0;++tick)
            crossing.update(.075f,{});
        if (stopPeer)
            check(crossing.explorationChildStatusForTesting(scout)==2 && crossing.objectPosition(scout)==contact,
                  "A peer that stays on the destination exhausts the local search budget");
        else
            check(crossing.explorationChildStatusForTesting(scout)==1 &&
                  crossing.objectPosition(scout)==std::array<float,2>{24.f,34.f},
                  "The retried child reaches the exact destination when the blocking peer resumes movement");
    }
    {
        swgb::Game crossing(assets);
        check(crossing.initScenario(scenario,&error),error.c_str());
        const auto scout=crossing.spawnObjectForTesting(1,550,1,22.12f,33.73f);
        const auto bantha=crossing.spawnObjectForTesting(1,833,1,24.3f,33.5f);
        check(crossing.issueExploreForTesting(scout,24,34,true) &&
              crossing.issuePointMoveForTesting(bantha,24,39),"Walk a Bantha across the scout's final step");
        for (int tick=0;tick<19;++tick) crossing.update(.075f,{});
        check(crossing.objectPosition(scout)==std::array<float,2>{24.f,34.f} &&
              crossing.explorationChildStatusForTesting(scout)==1,
              "Lookahead keeps the moving peer omitted until the retried leg completes");
        crossing.update(.075f,{});
        check(crossing.explorationStateForTesting(scout)==3,"The scout requests its next destination");
    }
    {
        swgb::Game field(assets);
        check(field.initScenario(scenario,&error),error.c_str());
        field.setInitiallyExploredForTesting(false);
        const auto scout=field.spawnObjectForTesting(1,550,1,23.24285f,17.26188f);
        field.spawnObjectForTesting(1,833,1,22.8168f,16.5f);
        check(field.tileVisibilityForTesting(21,12)==0 && field.issueExploreForTesting(scout,23,17,true),
              "Start outside sight of the tile beyond the stationary herd");
        for (int tick=0;tick<3;++tick) field.update(.075f,{});
        check(field.objectPosition(scout)==std::array<float,2>{23,17} && field.tileVisibilityForTesting(21,12)==1,
              "The waypoint correction retains sight gained during the admitted scout step");
    }
    {
        swgb::Game field(assets);
        check(field.initScenario(scenario,&error),error.c_str());
        // Original-space positions around the Command Center, translated onto the test map.
        const auto place=[&](int unit,float x,float y){return field.spawnObjectForTesting(1,unit,1,y-64,64-x);};
        place(109,14,82);
        place(833,16.34487f,82.46896f);
        place(833,16.350506f,83.47213f);
        place(833,16.351507f,84.351517f);
        const auto scout=place(550,8.5f,86.5f);
        check(field.issueExploreForTesting(scout,16,46,true),"Explore past a herd covering a regional waypoint");
        for (int tick=0;tick<=48;++tick) {
            field.update(.075f,{});
            const auto p=field.objectPosition(scout);
            const auto at=[&](float x,float y){return std::hypot(64-p[1]-x,64+p[0]-y)<.0001f;};
            if (tick==41) check(at(15.751507f,84.951515f),"Scout enters the path along the herd footprint");
            if (tick==44) check(at(16.308659f,84.961937f),"Scout reaches the off-center ring waypoint on the original update");
            if (tick==48) check(at(16.951507f,84.951515f),"The next regional leg follows the other corner of the herd");
        }
    }
    {
        swgb::Game leg(assets);
        check(leg.initScenario(scenario,&error),error.c_str());
        const auto rider=leg.spawnObjectForTesting(1,550,1,33.5f,16.5f);
        const auto animal=leg.spawnObjectForTesting(1,833,1,23.5f,16.5f);
        check(animal && leg.issueExploreForTesting(rider,23.f,17.f,true),"Start scout past occupied waypoint");
        for (int tick=0;tick<25;++tick) leg.update(.075f,{});
        check(leg.moveObjectForTesting(animal,13.5f,22.5f),"Vacate the waypoint after the scout starts its leg");
        bool touched=false, arrived=false;
        for (int tick=0;tick<65 && !arrived;++tick) {
            leg.update(.075f,{});
            const auto pos=leg.objectPosition(rider);
            touched|=std::hypot(pos[0]-24.1f,pos[1]-16.5f)<.001f;
            arrived=pos==std::array<float,2>{23.f,17.f};
        }
        check(touched && arrived,"Scout retains its planned footprint contact and continues to the exact goal");
    }
    {
        swgb::Game leg(assets);
        check(leg.initScenario(scenario,&error),error.c_str());
        const auto rider=leg.spawnObjectForTesting(1,550,1,33.5f,16.5f);
        const auto herd=leg.spawnObjectForTesting(1,833,1,23.5f,16.5f);
        leg.spawnObjectForTesting(1,833,1,22.5f,17.5f);
        leg.spawnObjectForTesting(0,1364,1,28.752781f,16.741718f);
        leg.spawnObjectForTesting(0,1364,1,31.033728f,15.235435f);
        check(leg.issueExploreForTesting(rider,23.f,17.f,true),"Start scout between wildlife and its occupied waypoint");
        bool turned=false,clipped=false,sampled=false,onRay=true;
        for (int tick=0;tick<75 && !clipped;++tick) {
            leg.update(.075f,{});
            if (tick==30) check(leg.moveObjectForTesting(herd,14.5f,23.5f),"Vacate the planned partial contact");
            const auto p=leg.objectPosition(rider);
            turned |= std::hypot(p[0]-29.302780f,p[1]-16.191719f)<.015f;
            if (turned && p[0]>28.4f && p[0]<28.95f) {
                sampled=true;
                const float along=(p[0]-29.302780f)/(24.1f-29.302780f);
                const float expected=16.191719f+along*(16.460667f-16.191719f);
                onRay &= std::abs(p[1]-expected)<.001f;
            }
            clipped |= std::hypot(p[0]-24.1f,p[1]-16.460667f)<.015f;
        }
        check(sampled && onRay,"Scout follows its planned tangent past the stationary animal");
        check(turned && clipped,"Scout rounds the nearer animal and reaches the original partial contact");
    }
    for (bool mirrored : {false,true}) {
        swgb::Game leg(assets);
        check(leg.initScenario(scenario,&error),error.c_str());
        const float side=mirrored ? -1.f : 1.f;
        const auto rider=leg.spawnObjectForTesting(1,550,1,16.5f,16.5f);
        leg.spawnObjectForTesting(0,1364,1,16.5f-side*.361214f,17.861240f);
        check(leg.issueExploreForTesting(rider,16.5f,20.5f,true),"Send scout past a stationary animal");
        bool bypass=false,arrived=false;
        for (int tick=0;tick<45 && !arrived;++tick) {
            leg.update(.075f,{});
            const auto p=leg.objectPosition(rider);
            bypass |= std::hypot(p[0]-(16.5f+side*.416603f),p[1]-17.861240f)<.001f;
            arrived=p==std::array<float,2>{16.5f,20.5f};
        }
        check(bypass && arrived,"Scout takes the original local waypoint around a mid-leg animal");
    }
    for (bool animal : {false,true}) {
        swgb::Game bend(assets);
        check(bend.initScenario(scenario,&error),error.c_str());
        // A stationary animal beside the trees changes the hull of the short leg.
        const auto place=[&](int owner,int master,float x,float y) {
            return bend.spawnObjectForTesting(owner,master,owner,y,64.f-x);
        };
        place(0,217,11.5f,11.5f);
        place(0,217,12.5f,11.5f);
        place(0,217,12.5f,12.5f);
        if (animal) place(0,1365,13.5f,13.5f);
        const auto scout=place(1,550,13.5f,14.5f);
        check(bend.issueExploreForTesting(scout,11.f,54.f,true),"Explore around a stand of trees");
        bool first=false,second=false;
        for (int tick=0;tick<40 && bend.explorationChildStatusForTesting(scout)==0;++tick) {
            bend.update(.075f,{});
            const auto p=bend.physicalPositionForTesting(scout);
            first|=p==std::array<float,2>{11.75f,13.25f};
            second|=p==std::array<float,2>{10.75f,12.25f};
        }
        check(first!=animal && second && bend.physicalPositionForTesting(scout)==std::array<float,2>{10.f,11.f},
              "A nearby animal changes the first turn and preserves the second");
    }
    {
        swgb::Game field(assets);
        check(field.initScenario(scenario,&error),error.c_str());
        const auto spawn=[&](int owner,int master,float x,float y) {
            return field.spawnObjectForTesting(owner?1:0,master,owner,y,64.f-x);
        };
        for (auto position : {std::array<float,2>{23.5f,26.5f},{23.5f,27.5f},
                              {22.5f,27.5f},{23.5f,28.5f},{22.5f,28.5f}})
            check(spawn(0,102,position[0],position[1]),"Place the ore group");
        const auto rider=spawn(1,550,17.5f,23.5f);
        check(field.issueExploreForTesting(rider,28.f,42.f,true),"Send scout to the occupied ore tile");
        bool bypass=false,corner=false,partial=false;
        for (int tick=0;tick<75;++tick) {
            field.update(.075f,{});
            const auto p=field.objectPosition(rider);
            const auto at=[&](float x,float y){return std::hypot(64.f-p[1]-x,p[0]-y)<.001f;};
            bypass|=at(21.671763f,29.16259f);
            corner|=at(21.75f,29.25f);
            partial|=at(21.646446f,28.353554f);
        }
        check(bypass && corner && partial,"Scout clears the ore face and approaches the blocked point along its hull");
    }
    for (bool vacated : {false,true}) {
        swgb::Game field(assets);
        check(field.initScenario(scenario,&error),error.c_str());
        field.spawnObjectForTesting(1,109,1,24,32);
        const auto scout=field.spawnObjectForTesting(1,550,1,4,50);
        const auto worker=field.spawnObjectForTesting(1,83,1,40.5f,19.5f);
        check(field.issueExploreForTesting(scout,54,16,true),"Send scout past the Command Center");
        bool detoured=false,clearTurn=false,arrived=false;
        for (int tick=0;tick<450 && !arrived;++tick) {
            if (vacated && tick==2)
                check(field.moveObjectForTesting(worker,4,5),"Clear the worker from the scout's later tile search");
            field.update(.075f,{});
            const auto pose=field.objectPosition(scout);
            detoured|=pose==std::array<float,2>{40.5f,20.5f};
            clearTurn|=pose==std::array<float,2>{45.5f,15.5f};
            arrived=pose==std::array<float,2>{54.5f,15.5f};
        }
        check(arrived && clearTurn==vacated && detoured!=vacated,
              "The scout chooses the next tile route using the occupants present on entering the region");
    }
    {
        swgb::Game field(assets);
        check(field.initScenario(scenario,&error),error.c_str());
        const auto scout=field.spawnObjectForTesting(1,550,2,4.5f,59.5f);
        const auto animal=field.spawnObjectForTesting(0,833,0,22.5f,41.5f);
        check(!field.explorePathAvailableForTesting(scout,22,22) &&
              field.moveObjectForTesting(animal,25.5f,41.5f) &&
              field.explorePathAvailableForTesting(scout,22,22),
              "A distant scout destination becomes reachable when its occupant leaves the tile");
    }
    {
        swgb::Game field(assets);
        check(field.initScenario(scenario,&error),error.c_str());
        // Original Arid seed 2 translated by 64 rows. A worker occupies the target tile’s center.
        const auto scout=field.spawnObjectForTesting(1,550,2,16.5f,58.5f);
        field.spawnObjectForTesting(1,293,2,12.5f,53.5f);
        field.spawnObjectForTesting(0,350,0,12.5f,55.5f);
        check(field.explorePathAvailableForTesting(scout,10,12),
              "A scout can reach an unoccupied corner of the worker’s tile around a tree");
    }
    {
        swgb::Game field(assets);
        check(field.initScenario(scenario,&error),error.c_str());
        // A forest edge surrounds the starting point and the short goal in one hull.
        constexpr int widths[]={1,1,2,5,3,3,4,4};
        for (int row=0;row<8;++row)
            for (int col=0;col<widths[row];++col)
                field.spawnObjectForTesting(0,350,0,18.5f+row,5.5f-col);
        const auto scout=field.spawnObjectForTesting(1,550,1,19,4);
        check(field.issueExploreForTesting(scout,23,2,true),"Start scout beside the forest edge");
        for (int tick=0;tick<=28;++tick) {
            field.update(.075f,{});
            if (tick==20 || tick==28) {
                const float y=tick==20 ? 20.75f : 22.25f;
                check(field.objectPosition(scout)==std::array<float,2>{y,.75f},
                      "A short exploration order follows both turns on the outside of the forest");
            }
        }
    }
    {
        swgb::Game field(assets);
        check(field.initScenario(scenario,&error),error.c_str());
        // Two cliff faces and a forest share a hull around the scout's starting tile.
        constexpr std::string_view rows[]{".......#","....####",".....###","....####",
                                          "C..#####","...#####",".#######","C.###..."};
        for (int y=0;y<8;++y) for (int x=0;x<8;++x) {
            if (rows[y][x]!='.') field.spawnObjectForTesting(0,rows[y][x]=='C' ? 265 : 217,0,
                                                           23.5f+y,43.5f-x);
        }
        const auto scout=field.spawnObjectForTesting(1,550,1,27,42);
        check(field.issueExploreForTesting(scout,23,38,true),"Explore around a cliff at a forest edge");
        bool exited=false;
        for (int tick=0;tick<30;++tick) {
            field.update(.075f,{});
            const auto pose=field.objectPosition(scout);
            if (std::hypot(pose[0]-25.749f,pose[1]-42.25f)<.0001f) exited=true;
        }
        check(exited,"The scout leaves the shared hull before reaching its next regional waypoint");
    }
    {
        swgb::Game field(assets);
        check(field.initScenario(scenario,&error),error.c_str());
        // A diagonal gap leaves the scout outside the grove's obstacle hull.
        const auto scout=field.spawnObjectForTesting(1,550,2,9,50);
        for(int y:{1,4})field.spawnObjectForTesting(0,264,0,y+.5f,48.5f);
        for(int y=6;y<19;++y)for(int x=17;x<29;++x)
            field.spawnObjectForTesting(0,350,0,y+.5f,63.5f-x);
        check(!field.explorePathAvailableForTesting(scout,18,5),
              "A clipped detour around the grove cannot reach the scout destination");
        // Extending the near edge puts both points in the same hull. The local
        // search can now reach sight range without walking around the grove.
        for(int y=9;y<=11;++y)for(int x=15;x<=16;++x)
            field.spawnObjectForTesting(0,350,0,y+.5f,63.5f-x);
        field.spawnObjectForTesting(0,350,0,11.5f,49.5f);
        check(field.explorePathAvailableForTesting(scout,18,5),
              "A scout can reach sight range through the gap inside a shared hull");
    }
    {
        swgb::Game field(assets);
        check(field.initScenario(scenario,&error),error.c_str());
        // A cliff continues beyond the local search window. The tile fallback
        // runs out of expansions on the near side, two tiles from the goal.
        const auto scout=field.spawnObjectForTesting(1,550,2,21,41);
        const auto cliff=[&](int id,float x,float y) {
            check(field.spawnObjectForTesting(0,id,0,y,64-x),"Place a cliff section");
        };
        cliff(268,17,23.5f);
        cliff(267,18,20.5f);
        cliff(268,20,20.5f);
        cliff(265,20.5f,17.5f);
        cliff(265,20.5f,14.5f);
        check(!field.explorePathAvailableForTesting(scout,19,18),
              "A partial tile route near a scout destination does not complete the search");
    }
    {
        swgb::Game field(assets);
        check(field.initScenario(scenario,&error),error.c_str());
        // The apparent route around the grove would cross the map edge.
        const auto scout=field.spawnObjectForTesting(1,550,2,8,63);
        const auto row=[&](int y,int first,int last) {
            for(int x=first;x<=last;++x)field.spawnObjectForTesting(0,350,0,y+.5f,63.5f-x);
        };
        for(int y=6;y<=8;++y)row(y,2,3);
        row(9,2,2);
        row(10,1,2);
        row(11,0,10);
        row(12,3,10);
        row(13,1,10);
        row(14,0,10);
        for(int y=15;y<=18;++y)row(y,2,10);
        check(!field.explorePathAvailableForTesting(scout,1,16),
              "A scout cannot go outside the map to get within sight of a point");
    }
    {
        swgb::Scenario divided=scenario;
        for(int x=0;x<64;++x)divided.map.tiles[14*64+x].terrain=1;
        swgb::Game field(assets);
        check(field.initScenario(divided,&error),error.c_str());
        const auto scout=field.spawnObjectForTesting(1,550,2,9,54);
        check(!field.explorePathAvailableForTesting(scout,10,15),
              "Seeing across an impassable strip does not give a scout a route to the far bank");
    }
    // A long detour around water is reachable, but exhausts the computer scout's search.
    swgb::Scenario barrier=scenario;
    for (int x=0;x<35;++x) barrier.map.tiles[14*64+x].terrain=1;
    swgb::Game detour(assets);
    check(detour.initScenario(barrier,&error),error.c_str());
    const auto scout=detour.spawnObjectForTesting(1,550,2,4,63);
    check(scout && detour.pathReachesForTesting(scout,20,63) &&
          !detour.explorePathAvailableForTesting(scout,1,20) &&
          detour.explorePathAvailableForTesting(scout,6,8),
          "Computer exploration rejects an over-budget detour and accepts a nearby clear point");
    {
        swgb::Game field(assets);
        check(field.initScenario(scenario,&error),error.c_str());
        // The final tile center and the exact point lie on different sides of a Nova Crystal deposit.
        constexpr std::string_view rows[]{"..NN....","..NN....","..NN....","..N.....",".TT.....","TTTTTT..","...TTT.T"};
        for (int y=0;y<7;++y) for (int x=0;x<8;++x) {
            const char asset=rows[y][x];
            if (asset!='.') field.spawnObjectForTesting(0,asset=='T'?217:66,0,22.5f+y,63.5f-x);
        }
        const auto scout=field.spawnObjectForTesting(1,550,1,28.5f,57.5f);
        check(field.issueExploreForTesting(scout,24.f,63.f,true),"Send scout around the Nova Crystal deposit");
        bool atCorner=false,onRay=false,arrived=false;
        for (int tick=0;tick<100 && !arrived;++tick) {
            field.update(.075f,{});
            const auto p=field.objectPosition(scout);
            if (atCorner) onRay=std::hypot(p[0]-21.922188f,p[1]-62.307395f)<.0001f;
            atCorner=p==std::array<float,2>{21.75f,62.25f};
            arrived=p==std::array<float,2>{24.f,63.f};
        }
        check(onRay && arrived,"Scout follows the final local ray to the exact point beyond the Nova Crystal deposit");
        check(field.issueExploreForTesting(scout,22.5f,55.5f,true),"Explore back around the deposit");
        bool entered=false,followedFace=false;
        arrived=false;
        for (int tick=0;tick<100 && !arrived;++tick) {
            field.update(.075f,{});
            const auto p=field.objectPosition(scout);
            if (p==std::array<float,2>{21.75f,62.25f}) entered=true;
            if (entered && p==std::array<float,2>{21.75f,59.75f}) followedFace=true;
            arrived=p==std::array<float,2>{22.5f,55.5f};
        }
        check(followedFace && arrived,"The returning scout follows both exterior corners of the Nova Crystal deposit");
    }
    {
        swgb::Game aroundPrefab(assets);
        check(aroundPrefab.initScenario(scenario,&error),error.c_str());
        const auto prefab=aroundPrefab.spawnObjectForTesting(1,70,1,4,48);
        const auto rider=aroundPrefab.spawnObjectForTesting(1,550,1,3.5f,58.5f);
        check(prefab && rider && aroundPrefab.issueExploreForTesting(rider,3.f,39.f,true),
              "Explore past a two-tile prefab");
        const std::array<std::array<float,2>,4> route{{{13.5f,3.5f},{14.5f,2.5f},{16.5f,2.5f},{25.f,3.f}}};
        size_t next=0;
        for (int i=0;i<140 && next<route.size();++i) {
            aroundPrefab.update(.075f,{});
            const auto pos=aroundPrefab.objectPosition(rider);
            if (std::hypot(64-pos[1]-route[next][0],pos[0]-route[next][1])<.01f) ++next;
        }
        check(next==route.size(),"The scout follows the tile turns to its retained coarse waypoint");
    }
    {
        swgb::Game forest(assets);
        check(forest.initScenario(scenario,&error),error.c_str());
        constexpr std::string_view grove[]{"...########..",".############","#############",".############",
            "############.",".##.########.","..###########","......#####..",".......####..","......####...",
            "........#....","........#...."};
        for (size_t y=0;y<std::size(grove);++y) for (size_t x=0;x<grove[y].size();++x)
            if (grove[y][x]=='#') forest.spawnObjectForTesting(0,217,0,.5f+y,64.f-(9.5f+x));
        const auto scout=forest.spawnObjectForTesting(1,550,1,14,49);
        check(forest.issueExploreForTesting(scout,4,49,true),"Scout approaches an enclosed forest destination");
        for (int tick=0;tick<22;++tick) forest.update(.075f,{});
        check(forest.objectPosition(scout)==std::array<float,2>{10.25f,49.25f},
              "The size-limited search keeps the reachable forest corner");
        for (int tick=22;tick<45;++tick) forest.update(.075f,{});
        check(forest.objectPosition(scout)==std::array<float,2>{7.5f,49.5f},
              "The scout waits at the repeated region tile after the partial approach");
    }
    {
        swgb::Game forest(assets);
        check(forest.initScenario(scenario,&error),error.c_str());
        constexpr std::string_view grove[]{".............##.","...........####.",".......########.",
            "...############.",".#############..","##############..",".#############..","..#############.",
            "...###########..","...#####..#.....","..######........","..######........","..#...#........."};
        for (size_t y=0;y<std::size(grove);++y) for (size_t x=0;x<grove[y].size();++x)
            if (grove[y][x]=='#') forest.spawnObjectForTesting(0,217,0,11.5f+y,64.f-(15.5f+x));
        const auto scout=forest.spawnObjectForTesting(1,550,1,13.75f,42.25f);
        check(forest.issueExploreForTesting(scout,16,38,true),"Explore toward a blocked forest tile");
        for (int tick=0;tick<7;++tick) forest.update(.075f,{});
        const auto bend=forest.objectPosition(scout);
        check(std::abs(bend[0]-12.75f)<.001f && std::abs(bend[1]-42.25f)<.001f,
              "The clipped order follows the original forest exit before the next region turn");
        for (int tick=7;tick<30;++tick) forest.update(.075f,{});
        check(forest.objectPosition(scout)==std::array<float,2>{12.75f,38.25f},
              "The local partial approach reaches the corner");
        forest.update(.075f,{});
        const auto next=forest.objectPosition(scout);
        check(next[0]<12.75f && next[1]>38.25f,
              "The scout starts the newly reachable region leg on the following update");
        for (int tick=31;tick<133;++tick) forest.update(.075f,{});
        check(forest.explorationChildStatusForTesting(scout)==0,
              "A successful region change preserves the final quarter-second retry");
        forest.update(.075f,{});
        check(forest.explorationChildStatusForTesting(scout)==2,
              "The child fails when its last retry expires");
    }
    {
        swgb::Game forest(assets);
        check(forest.initScenario(scenario,&error),error.c_str());
        // Original forest fragment translated by multiples of the eight-tile path blocks.
        constexpr std::string_view rows[]{"...######",".########","#########","#########",
                                          "####..###",".########","...#....#"};
        for (int y=0;y<7;++y) for (int x=0;x<9;++x) {
            if (rows[y][x]=='#') forest.spawnObjectForTesting(0,217,0,23.5f+y,46.5f-x);
        }
        const auto rider=forest.spawnObjectForTesting(1,550,1,14.f,46.f);
        check(rider && forest.issueExploreForTesting(rider,34.f,46.f,true),
              "Explore past a stand of adjacent trees");
        const std::array<std::array<float,2>,7> route{{{18.5f,22.5f},{17.5f,23.5f},{17.5f,24.5f},
            {16.75f,24.749f},{16.75f,28.25f},{18.5f,32.5f},{18.f,34.f}}};
        size_t next=0;
        for (int step=0;step<160 && next<route.size();++step) {
            forest.update(.075f,{});
            const auto pos=forest.objectPosition(rider);
            if (std::hypot(64-pos[1]-route[next][0],pos[0]-route[next][1])<.0011f) ++next;
        }
        check(next==route.size(),"An obstructed short leg keeps both forest corners and the remaining coarse turns");
    }
    {
        auto crossing=scenario;
        crossing.map.width=crossing.map.height=32;
        crossing.map.tiles.assign(32*32,{});
        crossing.units.clear();
        crossing.nextUnitId=1;
        swgb::Game field(assets);
        check(field.initScenario(crossing,&error),error.c_str());
        const auto scout=field.spawnObjectForTesting(1,550,1,16.f,26.f);
        const auto worker=field.spawnObjectForTesting(1,83,1,15.6f,11.6f);
        check(field.issueExploreForTesting(scout,16.f,12.f,true),"Send the scout toward the crossing");
        for (int step=0;step<63;++step) field.update(.075f,{});
        check(field.issuePointMoveForTesting(worker,22.f,11.6f),"Move the worker across the scout's final step");
        for (int step=63;step<=77;++step) field.update(.075f,{});
        const auto waiting=field.objectPosition(scout);
        check(waiting!=std::array<float,2>{16.f,12.f} && std::hypot(waiting[0]-16.f,waiting[1]-12.f)<.2f,
              "The scout reaches the edge of the occupied destination");
        for (int step=0;step<3;++step) {
            field.update(.075f,{});
            check(field.objectPosition(scout)==waiting,"The scout waits for the crossing worker");
        }
        for (int step=0;step<15;++step) field.update(.075f,{});
        check(field.objectPosition(scout)==std::array<float,2>{16.f,12.f},
              "The scout completes its last step once the goal clears");
    }
    {
        swgb::Game boundary(assets);
        check(boundary.initScenario(scenario,&error),error.c_str());
        // Seed 2 forest translated by whole coarse blocks. The requested tile
        // is reachable on the grid, but its exact corner lies inside two trees.
        constexpr std::string_view rows[]{".#######","..######","..######","########",
                                          ".#######","..######","..######","..######",".......#"};
        for (int y=0;y<9;++y) for (int x=0;x<8;++x)
            if (rows[y][x]=='#') boundary.spawnObjectForTesting(0,217,0,14.5f+y,49.5f-x);
        const auto scout=boundary.spawnObjectForTesting(1,550,1,17,51);
        check(boundary.issueExploreForTesting(scout,22,46,true),"Scout starts a coarse route to a blocked forest corner");
        const std::array<std::array<float,2>,4> route{{{13.5f,20.5f},{15.9116516f,22.3825226f},
                                                       {16.5f,22.5f},{17.25f,22.25f}}};
        size_t next=0;
        for(int tick=0;tick<90 && next<route.size();++tick) {
            boundary.update(.075f,{});
            const auto pos=boundary.objectPosition(scout);
            if(std::hypot(64-pos[1]-route[next][0],pos[0]-route[next][1])<.0001f) ++next;
        }
        check(next==route.size(),"The scout follows both coarse legs and stops at the original partial forest waypoint");
    }
    {
        swgb::Game bend(assets);
        check(bend.initScenario(scenario,&error),error.c_str());
        bend.spawnObjectForTesting(0,217,0,8.5f,51.5f);
        bend.spawnObjectForTesting(0,102,0,6.5f,49.5f);
        const auto rider=bend.spawnObjectForTesting(1,550,1,10.5f,51.5f);
        check(bend.issueExploreForTesting(rider,7,50,true),"Explore past a tree toward an obstructed point");
        bool passedApproach=false, passedBypass=false;
        for(int i=0;i<26;++i) {
            bend.update(.075f,{});
            const auto pos=bend.objectPosition(rider);
            passedApproach |= std::hypot(64-pos[1]-13.25f,pos[0]-9.255f)<.025f;
            passedBypass |= std::hypot(64-pos[1]-13.50623f,pos[0]-8.83541f)<.01f;
        }
        check(passedApproach && passedBypass,"The scout follows the directional tree bypass on its local leg");
    }
    {
        swgb::Game obstructed(assets);
        check(obstructed.initScenario(scenario,&error),error.c_str());
        const auto scout=obstructed.spawnObjectForTesting(1,550,1,17.5f,50.5f);
        check(obstructed.spawnObjectForTesting(0,102,0,16.5f,49.5f) &&
              obstructed.issueExploreForTesting(scout,17.f,50.f), "Scout explores a point on a tree corner");
        for (int i=0;i<100 && obstructed.explorationChildStatusForTesting(scout)==0;++i)
            obstructed.update(.075f,{});
        const auto end=obstructed.objectPosition(scout);
        const auto &unit=assets.dat().civs[1].units[550];
        check(obstructed.explorationChildStatusForTesting(scout)==1 &&
              std::abs(std::hypot(end[0]-17.f,end[1]-50.f)-.5f)<.0001f &&
              obstructed.objectGraphicForTesting(scout)==unit.walkingGraphic,
              "The completed scout child stays on its reachable half-tile ring with walking art");
        obstructed.update(.075f,{});
        check(obstructed.objectPosition(scout)==end && obstructed.explorationStateForTesting(scout)==3 &&
              obstructed.objectGraphicForTesting(scout)==unit.standingGraphic[0],
              "The exploration parent switches the stationary scout to its standing graphic on the next update");
    }
    {
        swgb::Game forestEdge(assets);
        auto raised=scenario;
        for (auto &tile:raised.map.tiles) tile.elevation=6;
        check(forestEdge.initScenario(raised,&error),error.c_str());
        // This stand has the same footprint as the five trees around P2's blocked point.
        for (auto tile:std::array<std::array<int,2>,5>{{{33,26},{33,27},{32,27},{33,28},{32,28}}})
            forestEdge.spawnObjectForTesting(0,102,0,tile[1]+.5f,63.5f-tile[0]);
        const auto scout=forestEdge.spawnObjectForTesting(1,550,1,23.5f,36.5f);
        check(forestEdge.issueExploreForTesting(scout,28.f,32.f),"Scout accepts a blocked forest-edge point");
        bool sawCoarseEnd=false, sawCorner=false;
        for (int tick=0;tick<120 && forestEdge.explorationChildStatusForTesting(scout)==0;++tick) {
            forestEdge.update(.075f,{});
            const auto position=forestEdge.objectPosition(scout);
            sawCoarseEnd |= position==std::array<float,2>{29.5f,31.5f};
            sawCorner |= sawCoarseEnd && position==std::array<float,2>{29.25f,32.25f};
        }
        const auto end=forestEdge.objectPosition(scout);
        check(sawCorner && forestEdge.explorationChildStatusForTesting(scout)==1 &&
              std::abs(end[0]-28.353554f)<.00001f && std::abs(end[1]-32.353554f)<.00001f,
              "The scout rounds the trees after the coarse endpoint and reaches the free ring sample");
    }
    {
        swgb::Game woods(assets);
        check(woods.initScenario(scenario,&error),error.c_str());
        for (int x=12;x<20;++x) for (int y=8;y<16;++y)
            woods.spawnObjectForTesting(0,102,0,y+.5f,64.f-x-.5f);
        const auto scout=woods.spawnObjectForTesting(1,550,1,1.f,63.f);
        check(woods.issueExploreForTesting(scout,9.f,51.f),"Scout accepts an order into a forest");
        const std::array<float,2> terminal{9.5f,52.5f};
        for (int i=0;i<250 && woods.objectPosition(scout)!=terminal;++i) woods.update(.075f,{});
        check(woods.objectPosition(scout)==terminal && woods.explorationChildStatusForTesting(scout)==0,
              "The clipped child retains its requested goal at the last reachable tile");
        for (int i=0;i<35;++i) {
            woods.update(.075f,{});
            check(woods.objectPosition(scout)==terminal && woods.explorationChildStatusForTesting(scout)==0,
                  "A blocked final leg waits through nine path-search intervals");
        }
        woods.update(.075f,{});
        check(woods.explorationChildStatusForTesting(scout)==2,
              "The movement child reports failure when its search budget expires");
        woods.issueExploreForTesting(scout,9.f,51.f,true);
        woods.update(.075f,{});
        check(woods.stopUnitForTesting(scout),"Stop the waiting scout");
        for (int i=0;i<40;++i) woods.update(.075f,{});
        check(woods.explorationChildStatusForTesting(scout)==-1 && woods.objectPosition(scout)==terminal,
              "A canceled retry cannot revive the movement order");
        woods.issueExploreForTesting(scout,9.f,51.f,true);
        woods.issueExploreForTesting(scout,6.f,55.f,true);
        for (int i=0;i<100 && woods.explorationChildStatusForTesting(scout)==0;++i) woods.update(.075f,{});
        check(woods.explorationChildStatusForTesting(scout)==1 &&
              woods.objectPosition(scout)==std::array<float,2>{6.f,55.f},
              "Replacing a blocked order clears the child retry timer");
    }
    {
        swgb::Game crossing(assets);
        check(crossing.initScenario(scenario,&error),error.c_str());
        for (int x=12;x<20;++x) for (int y=8;y<16;++y) crossing.setTerrainForTesting(y,63-x,1);
        const auto scout=crossing.spawnObjectForTesting(1,550,1,1.f,63.f);
        check(crossing.issueExploreForTesting(scout,9.f,51.f),"Scout crosses toward a blocked shore");
        for (int i=0;i<250 && crossing.objectPosition(scout)!=std::array<float,2>{9.5f,52.5f};++i)
            crossing.update(.075f,{});
        check(crossing.objectPosition(scout)==std::array<float,2>{9.5f,52.5f} &&
              crossing.explorationChildStatusForTesting(scout)==0,"Scout waits on shore");
        for (int x=12;x<20;++x) for (int y=8;y<16;++y) crossing.setTerrainForTesting(y,63-x,0);
        for (int i=0;i<100 && crossing.explorationChildStatusForTesting(scout)==0;++i) crossing.update(.075f,{});
        check(crossing.explorationChildStatusForTesting(scout)==1 &&
              crossing.objectPosition(scout)==std::array<float,2>{9.f,51.f},
              "A retry resumes the same movement child when its original destination becomes accessible");
    }
    for (float clearance : {0.f,.01f}) {
        swgb::Game cliffs(assets);
        check(cliffs.initScenario(scenario,&error),error.c_str());
        cliffs.spawnObjectForTesting(0,272,0,26.f+clearance,42.f);
        cliffs.spawnObjectForTesting(0,265,0,28.5f,41.5f);
        cliffs.spawnObjectForTesting(0,217,0,26.5f,37.5f);
        const auto scout=cliffs.spawnObjectForTesting(1,550,1,26.5f,38.5f);
        check(cliffs.issueExploreForTesting(scout,23.f,43.f,true),"Scout accepts a route past a cliff corner");
        std::array<uint32_t,6> riders{};
        for (size_t i=0;i<riders.size();++i)
            riders[i]=cliffs.spawnObjectForTesting(1,550,1,10,float(4+3*i));
        bool visitedTurn=false;
        for (int step=0;step<90 && cliffs.explorationChildStatusForTesting(scout)==0;++step) {
            if (step==23 && clearance==0.f)
                for (size_t i=0;i<riders.size();++i)
                    check(cliffs.issueExploreForTesting(riders[i],14,float(4+3*i),true),"Queue six more scout paths");
            cliffs.update(.075f,{});
            if (step==24 && clearance==0.f)
                check(cliffs.objectPosition(riders[4])[0]>10.f && cliffs.objectPosition(riders.back())[0]==10.f,
                      "The regional turn shares the owner's six path searches with five other scouts");
            if (step==25 && clearance==0.f)
                check(cliffs.objectPosition(riders.back())[0]>10.f,"The deferred scout moves one update later");
            if (cliffs.objectPosition(scout)==std::array<float,2>{23.5f,41.5f}) visitedTurn=true;
        }
        check(visitedTurn==(clearance==0.f) && cliffs.objectPosition(scout)==std::array<float,2>{23.f,43.f},
              "A tangent cliff keeps the coarse waypoint, while a clear shortcut reaches the same destination");
    }
    {
        swgb::Game forest(assets);
        check(forest.initScenario(scenario,&error),error.c_str());
        // Retained local waypoint on the opposite side of the merged forest polygon.
        constexpr std::string_view rows[]{"########..","########..","########..","#######...",
                                          "#####.....","#######...","######....","######....",
                                          "###..#....","....hhh...","..........","....h...h.",
                                          "....hh..h."};
        for (int y=0;y<13;++y) for (int x=0;x<10;++x) {
            const char cell=rows[y][x];
            if (cell!='.') forest.spawnObjectForTesting(0,cell=='#' ? 217 : 1365,0,28.5f+y,35.5f-x);
        }
        const auto scout=forest.spawnObjectForTesting(1,550,1,32.25f,30.75f);
        check(forest.issueExploreForTesting(scout,36.5f,32.5f,true),"Scout accepts waypoint across a forest pocket");
        const std::array<std::array<float,2>,4> turns{{{32.5f,28.5f},{38.5f,28.5f},{38.5f,32.5f},{36.5f,32.5f}}};
        size_t next=0;
        for (int tick=0;tick<150 && next<turns.size();++tick) {
            forest.update(.075f,{});
            if (forest.objectPosition(scout)==turns[next]) ++next;
        }
        check(next==turns.size(),"An exhausted local search takes the original tile route around occupied herd tiles");
    }
    {
        swgb::Game forest(assets);
        check(forest.initScenario(scenario,&error),error.c_str());
        constexpr std::string_view trees[]{"###...","##....","###...","###...","#####.","...###","....#."};
        for (size_t y=0;y<std::size(trees);++y) for (size_t x=0;x<trees[y].size();++x)
            if (trees[y][x]=='#') forest.spawnObjectForTesting(0,217,0,7.5f+y,55.5f-x);
        const auto scout=forest.spawnObjectForTesting(1,550,1,13.f,54.f);
        check(forest.issueExploreForTesting(scout,9.f,51.f,true),"Scout accepts a short order across the forest hull");
        forest.update(.075f,{});
        forest.update(.075f,{});
        const auto first=forest.objectPosition(scout);
        check(std::hypot(first[0]-13.12834f,first[1]-53.87166f)<.00001f,
              "A capped forest search starts toward the first tile waypoint");
        for (int tick=0;tick<80 && forest.explorationChildStatusForTesting(scout)==0;++tick)
            forest.update(.075f,{});
        check(forest.explorationChildStatusForTesting(scout)==1 &&
              forest.objectPosition(scout)==std::array<float,2>{9.5f,50.5f},
              "The capped search completes exploration at the tile center");
    }
    {
        auto clearing=scenario;
        clearing.map.width=clearing.map.height=120;
        clearing.map.tiles.resize(120*120);
        for (bool touches:{true,false}) {
            swgb::Game field(assets);
            check(field.initScenario(clearing,&error),error.c_str());
            const float predatorX=touches ? 71.5f : 71.51f;
            field.spawnObjectForTesting(0,1251,0,54.5f,120.f-predatorX);
            const auto scout=field.spawnObjectForTesting(1,550,1,57.f,52.f);
            check(field.issueExploreForTesting(scout,53.f,48.f,true),"Scout accepts the waypoint beside a predator");
            field.update(.075f,{});
            field.update(.075f,{});
            const auto point=field.physicalPositionForTesting(scout);
            const auto expected=touches ? std::array<float,2>{68.1556396f,56.9066200f}
                                        : std::array<float,2>{68.1283417f,56.8716583f};
            check(std::hypot(point[0]-expected[0],point[1]-expected[1])<.00002f,
                  touches ? "Contact at a predator's corner retains the regional turn"
                          : "A clear sweep bypasses the regional turn");
        }
    }
    {
        swgb::Game forest(assets);
        check(forest.initScenario(scenario,&error),error.c_str());
        forest.spawnObjectForTesting(0,217,0,36.5f,33.5f);
        forest.spawnObjectForTesting(0,217,0,36.5f,34.5f);
        const auto scout=forest.spawnObjectForTesting(1,550,1,36.5f,32.5f);
        check(forest.issueExploreForTesting(scout,38.5f,36.5f,true),"Scout accepts a route past adjacent trees");
        bool tookBypass=false;
        for (int tick=0;tick<80 && forest.explorationChildStatusForTesting(scout)==0;++tick) {
            forest.update(.075f,{});
            const auto point=forest.objectPosition(scout);
            tookBypass |= std::abs(point[0]-37.448683f)<.00001f && std::abs(point[1]-33.025658f)<.00001f;
        }
        check(tookBypass && forest.objectPosition(scout)==std::array<float,2>{38.5f,36.5f},
              "The short local bypass clears the second tree using half the scout radius");
    }
    {
        swgb::Game border(assets);
        swgb::Scenario map;
        map.nextUnitId=1;
        map.playerSlotCount=2;
        map.civilizations.fill(1);
        map.map.width=map.map.height=40;
        map.map.tiles.assign(40*40,{});
        check(border.initScenario(map,&error),error.c_str());
        const auto scout=border.spawnObjectForTesting(1,550,1,7.5f,6.5f);
        for (int y=8;y<15;++y) border.spawnObjectForTesting(0,217,0,3.5f,y+.5f);
        border.spawnObjectForTesting(0,217,0,7.5f,7.5f);
        check(border.issueExploreForTesting(scout,0.f,31.f,true),"Scout follows a regional order to the map boundary");
        for (int tick=0;tick<6;++tick) border.update(.075f,{});
        const auto position=border.objectPosition(scout);
        check(std::hypot(position[0]-6.77837f,position[1]-6.89985f)<.0001f,
              "The first regional leg curves around the tree while the boundary destination remains pending");
        for (int tick=6;tick<240;++tick) border.update(.075f,{});
        check(border.objectPosition(scout)==std::array<float,2>{.5f,30.5f},
              "The final regional leg reaches the last passable tile center beside the boundary");
    }
    for (bool transposed : {false,true}) {
        swgb::Game edge(assets);
        check(edge.initScenario(scenario,&error),error.c_str());
        const auto position=[&](float x,float y) {
            return transposed ? std::array<float,2>{x,64.f-y} : std::array<float,2>{y,64.f-x};
        };
        const auto tree=position(15.5f,15.5f),start=position(16.5f,15.5f),goal=position(14.5f,11.5f);
        edge.spawnObjectForTesting(0,217,0,tree[0],tree[1]);
        const auto scout=edge.spawnObjectForTesting(1,550,1,start[0],start[1]);
        check(edge.issueExploreForTesting(scout,goal[0],goal[1],true),"Scout approaches an outside tree corner");
        for (int tick=0;tick<80 && edge.explorationChildStatusForTesting(scout)==0;++tick) {
            edge.update(.075f,{});
            const auto p=edge.objectPosition(scout);
            const float cross=(p[0]-start[0])*(goal[1]-start[1])-(p[1]-start[1])*(goal[0]-start[0]);
            check(std::abs(cross)<.001f,"The direct local leg clears the tree at the original half radius");
        }
        check(edge.objectPosition(scout)==goal,"The scout reaches the goal without an extra corner waypoint");
    }
    {
        swgb::Game forest(assets);
        check(forest.initScenario(scenario,&error),error.c_str());
        // The narrow edge of this grove lies outside the first search window.
        constexpr std::string_view grove[]{"......#..","......#..","......##.",".......#.","........#",
            "....#####","#########","#########","#########","#########","#########","#########",
            "#####..#.","#########","#########","#########"};
        for (size_t y=0;y<std::size(grove);++y) for (size_t x=0;x<grove[y].size();++x)
            if (grove[y][x]=='#') forest.spawnObjectForTesting(0,217,0,16.5f+y,64.f-(18.5f+x));
        const auto scout=forest.spawnObjectForTesting(1,550,1,20.5f,41.5f);
        check(forest.issueExploreForTesting(scout,24,42,true),"Start exploration into the grove");
        bool corner=false,arrived=false;
        for (int tick=0;tick<150 && !arrived && forest.explorationChildStatusForTesting(scout)==0;++tick) {
            forest.update(.075f,{});
            const auto p=forest.objectPosition(scout);
            corner|=p==std::array<float,2>{20.75f,42.25f};
            arrived=corner && p==std::array<float,2>{21.75f,42.25f};
        }
        check(arrived,"The expanded search follows both forest corners before waiting");
    }
    for (bool transpose : {false,true}) {
        swgb::Game forest(assets);
        check(forest.initScenario(scenario,&error),error.c_str());
        const auto position=[transpose](float x,float y) {
            return transpose ? std::array<float,2>{x,64.f-y} : std::array<float,2>{y,64.f-x};
        };
        for (int row=0;row<3;++row) for (int col=0;col<4;++col) {
            const auto tree=position(25.5f+col,26.5f+row);
            forest.spawnObjectForTesting(0,350,0,tree[0],tree[1]);
        }
        const auto start=position(33.5f,33.5f),goal=position(28,28),corner=position(29.25f,29.25f);
        const auto scout=forest.spawnObjectForTesting(1,550,1,start[0],start[1]);
        check(forest.issueExploreForTesting(scout,goal[0],goal[1],true),"Explore a blocked diagonal goal");
        bool arrived=false;
        for (int tick=0;tick<69;++tick) {
            forest.update(.075f,{});
            const auto p=forest.objectPosition(scout);
            check(std::abs(p[0]+p[1]-64.f)<.001f,"The scout approaches the exposed forest corner directly");
            if (arrived) check(p==corner,"A blocked retry keeps the scout at the contact point");
            arrived|=p==corner;
        }
        check(arrived && forest.explorationChildStatusForTesting(scout)==0,
              "The scout holds the corner through the last retry");
        forest.update(.075f,{});
        check(forest.explorationChildStatusForTesting(scout)==2 && forest.objectGraphicForTesting(scout)==6503,
              "The blocked child fails on schedule while retaining the walk graphic");
        forest.update(.075f,{});
        check(forest.objectGraphicForTesting(scout)==6500,
              "The parent restores the standing animation on the following update");
    }
    struct ForestApproach { bool transposed,fromCoarseStart; uint8_t elevation; };
    for (auto [transposed,fromCoarseStart,elevation] :
         {ForestApproach{false,false,0},{true,false,0},{false,true,0},{false,true,6}}) {
        swgb::Game forest(assets);
        auto plateau=scenario;
        for (auto &tile:plateau.map.tiles) tile.elevation=elevation;
        check(forest.initScenario(plateau,&error),error.c_str());
        // The clipped final search from the Windows run and its transposed x86 control.
        constexpr std::string_view rows[]{"######..","######..","######..","######..",
                                          "######..","#####...","###.....","#####..."};
        const auto position=[transpose=transposed](float x,float y) {
            return transpose ? std::array<float,2>{x,64.f-y} : std::array<float,2>{y,64.f-x};
        };
        for (int row=0;row<8;++row) for (int col=0;col<8;++col) {
            if (rows[row][col]!='#') continue;
            const auto tree=position(30.5f+col,26.5f+row);
            forest.spawnObjectForTesting(0,217,0,tree[0],tree[1]);
        }
        const auto coarseEnd=position(35.5f,31.5f),goal=position(32,28);
        const auto start=fromCoarseStart ? position(37,23) : coarseEnd;
        const auto scout=forest.spawnObjectForTesting(1,550,1,start[0],start[1]);
        check(forest.issueExploreForTesting(scout,goal[0],goal[1],true),"Scout accepts a goal inside a forest");
        const auto corner=position(35.25f,32.25f),terminal=position(33.25f,32.25f);
        bool crossedCorner=false,reachedEnd=false,atOuterExit=false,atInnerExit=false;
        bool atEndpoint=false;
        int stationaryUpdates=0;
        for (int tick=0;tick<150 && forest.explorationChildStatusForTesting(scout)==0;++tick) {
            forest.update(.075f,{});
            const auto p=forest.objectPosition(scout);
            if (atEndpoint && p==coarseEnd) ++stationaryUpdates;
            atEndpoint=p==coarseEnd;
            atOuterExit |= p==position(36.25f,30.25f);
            atInnerExit |= atOuterExit && p==position(36.25f,31.25f);
            crossedCorner |= p==corner;
            if (reachedEnd) {
                check(p==terminal,"A short failed retry keeps the closest local point");
                if (fromCoarseStart) check(forest.objectGraphicForTesting(scout)==6503,
                    "The scout retains its walking graphic while a blocked route retries");
            }
            reachedEnd |= crossedCorner && p==terminal;
        }
        if (fromCoarseStart) check(atInnerExit,"The scout joins both original forest entry waypoints");
        if (fromCoarseStart && elevation) check(stationaryUpdates==0,
            "The raised repeated waypoint transfers to the next local route during arrival");
        if (fromCoarseStart && !elevation) {
            check(stationaryUpdates==36,"The flat repeated waypoint starts its first retry in the arrival update");
            check(!crossedCorner && forest.objectPosition(scout)==coarseEnd,
                  "A repeated zero-height coarse endpoint holds the scout on flat ground");
        } else {
            check(reachedEnd,"The local search follows the forest corner after the coarse controller releases it");
        }
        check(forest.explorationChildStatusForTesting(scout)==2,"The blocked forest order exhausts its retry budget");
        if (fromCoarseStart) {
            check(forest.objectGraphicForTesting(scout)==6503,"The failed child preserves the walking graphic through its last turn");
            forest.update(.075f,{});
            check(forest.objectGraphicForTesting(scout)==6500,"The parent restores standing when it consumes the failed child");
        }
    }
    {
        swgb::Game stand(assets);
        check(stand.initScenario(scenario,&error),error.c_str());
        // A protruding tree hides the corner of the requested tree behind it.
        const std::array<std::string_view,9> rows{
            ".....##","...####","...####","..#####",".######","..#####","..#####","...####","#######"};
        for (int y=0;y<9;++y) for (int x=0;x<7;++x)
            if (rows[y][x]=='#') stand.spawnObjectForTesting(0,350,0,30.5f+y,37.5f-x);
        const auto scout=stand.spawnObjectForTesting(1,550,1,27.5f,37.5f);
        check(stand.issueExploreForTesting(scout,35,35,true),"Explore behind a protruding tree");
        for (int i=0;i<60 && stand.explorationChildStatusForTesting(scout)==0;++i)
            stand.update(.075f,{});
        check(stand.objectPosition(scout)==std::array<float,2>{35.25f,36.25f} &&
              stand.explorationChildStatusForTesting(scout)==1,"The scout stops where it touches the requested tree");
    }
    for (bool transpose : {false,true}) {
        swgb::Game grove(assets);
        check(grove.initScenario(scenario,&error),error.c_str());
        const auto position=[transpose](float x,float y) {
            return transpose ? std::array<float,2>{x,64.f-y} : std::array<float,2>{y,64.f-x};
        };
        // A recess in the treeline contains the final coarse waypoint.
        for (int row=0; row<3; ++row) for (int col=0; col<5; ++col) {
            if (row==2 && col>0 && col<4) continue;
            const auto tree=position(26.5f+col,27.5f+row);
            grove.spawnObjectForTesting(0,350,0,tree[0],tree[1]);
        }
        const auto start=position(28.5f,29.5f),goal=position(28,28);
        const auto scout=grove.spawnObjectForTesting(1,550,1,start[0],start[1]);
        check(grove.issueExploreForTesting(scout,goal[0],goal[1],true),"Explore a recessed treeline");
        for (int tick=0;tick<8 && grove.explorationChildStatusForTesting(scout)==0;++tick)
            grove.update(.075f,{});
        check(grove.objectPosition(scout)==position(28.25f,29.25f),"The scout reaches the interior contact");
        check(grove.explorationChildStatusForTesting(scout)==1,"The scout finishes at the interior contact without retrying");
    }
    for (bool transposed : {false,true}) {
        swgb::Game pocket(assets);
        check(pocket.initScenario(scenario,&error),error.c_str());
        // A joined treeline leaves the scout one cardinal step from the requested tree.
        const std::array<std::string_view,5> rows{".###..",".#.#..","#...#.",".#...#","..###."};
        const auto position=[&](float x,float y) {
            return transposed ? std::array<float,2>{x,64.f-y} : std::array<float,2>{y,64.f-x};
        };
        for (size_t y=0;y<rows.size();++y) for (size_t x=0;x<rows[y].size();++x) {
            if (rows[y][x]!='#') continue;
            const auto tree=position(17.5f+x,15.5f+y);
            pocket.spawnObjectForTesting(0,217,0,tree[0],tree[1]);
        }
        const auto from=position(17.5f,16.5f),goal=position(19.f,17.f);
        const auto scout=pocket.spawnObjectForTesting(1,550,1,from[0],from[1]);
        check(pocket.issueExploreForTesting(scout,goal[0],goal[1],true),"Scout accepts order inside joined treeline");
        for (int tick=0;tick<8 && pocket.explorationChildStatusForTesting(scout)==0;++tick)
            pocket.update(.075f,{});
        check(pocket.objectPosition(scout)==position(17.75f,16.5f) &&
              pocket.explorationChildStatusForTesting(scout)==1,
              "The scout finishes on the first cardinal boundary touching the requested tree");
    }
    {
        swgb::Game forest(assets);
        swgb::Scenario clearing;
        const int size=40;
        clearing.map.width=clearing.map.height=size;
        clearing.map.tiles.resize(size*size);
        clearing.nextUnitId=1;
        clearing.playerSlotCount=2;
        clearing.civilizations.fill(1);
        check(forest.initScenario(clearing,&error),error.c_str());
        // A treeline against the map edge forces the scout to walk away from its destination.
        for (int x=37;x<=38;++x) for (int y=9;y<=22;++y)
            forest.spawnObjectForTesting(0,217,0,y+.5f,size-x-.5f);
        for (int y=22;y<=24;++y) forest.spawnObjectForTesting(0,217,0,y+.5f,.5f);
        const auto scout=forest.spawnObjectForTesting(1,550,1,20.4f,.6f);
        check(forest.issueExploreForTesting(scout,35,4,true),"Scout explores past a forest at the map edge");
        for (int tick=0;tick<67;++tick) forest.update(.075f,{});
        const auto corner=forest.objectPosition(scout);
        forest.update(.075f,{});
        const auto first=forest.objectPosition(scout);
        forest.update(.075f,{});
        const auto second=forest.objectPosition(scout);
        check(std::hypot(size-corner[1]-39.5f,corner[0]-9.5f)<.0001f &&
              std::hypot(second[0]-2.f*first[0]+corner[0],second[1]-2.f*first[1]+corner[1])<.00001f,
              "The scout keeps its admitted heading while rounding the far end of the forest");
    }
    for (bool gap : {false,true}) {
        swgb::Game cliffs(assets);
        check(cliffs.initScenario(scenario,&error),error.c_str());
        cliffs.setInitiallyExploredForTesting(false);
        cliffs.spawnObjectForTesting(0,266,0,15.5f,54.5f);
        if (!gap) cliffs.spawnObjectForTesting(0,272,0,16.f,52.f);
        cliffs.spawnObjectForTesting(0,265,0,18.5f,51.5f);
        cliffs.spawnObjectForTesting(0,265,0,21.5f,51.5f);
        const auto scout=cliffs.spawnObjectForTesting(1,550,1,18.f,53.f);
        check(cliffs.issueExploreForTesting(scout,16.f,49.f,true),"Scout accepts a short order across cliffs");
        for (int i=0;i<150 && cliffs.explorationChildStatusForTesting(scout)==0;++i)
            cliffs.update(.075f,{});
        const std::array<float,2> end=gap ? std::array<float,2>{16.f,49.f} : std::array<float,2>{16.5f,48.5f};
        check(cliffs.objectPosition(scout)==end && cliffs.explorationChildStatusForTesting(scout)==1,
              "A gap admits the local point, while a blocked search uses the tile centre");
        if (!gap)
            check(cliffs.tileVisibilityForTesting(13,52)==0,"The tile detour keeps the far side of the cliffs unexplored");
    }
    const auto worker=game.spawnObjectForTesting(1,83,1,27.f,40.5f);
    check(game.issueExploreForTesting(worker,27.f,40.5f),"Accept already-arrived exploration child");
    check(game.explorationStateForTesting(worker)==11&&game.explorationChildStatusForTesting(worker)==1&&
          game.pointMovementStatusForTesting(worker)==-1,"Exploration parent owns a separate completed child, not an ordinary point head");
    game.updatePaused(1,{});
    check(game.explorationStateForTesting(worker)==11&&game.explorationChildStatusForTesting(worker)==1,
          "Pause does not dispatch the exploration child outcome");
    game.update(.05f,{});
    check(game.explorationStateForTesting(worker)==3&&game.explorationChildStatusForTesting(worker)==-1,
          "Child completion requests another destination without retiring its parent");
    check(game.issueExploreForTesting(worker,30.f,40.5f)&&
          game.explorationDestinationForTesting(worker)==std::array<float,2>{27.f,40.5f}&&
          game.explorationStateForTesting(worker)==3,"Nonforced object-level retarget preserves the existing parent unchanged");
    // A 75 ms worker step is 0.06 tiles. Residuals on either side of the
    // midpoint exercise the two outcomes of the original 4a63f0 comparison.
    check(game.moveObjectForTesting(worker,27.04f,40.5f),"Set worker on the near-crossing approach");
    const int edge = 23 - int(assets.dat().civs[1].units[83].lineOfSight);
    check(!game.observedForTesting(1,edge,40),"Far side of the waypoint starts unknown");
    check(game.issueExploreForTesting(worker,24.f,40.5f,true)&&game.explorationChildStatusForTesting(worker)==0,
          "Forced exploration retarget creates a new movement child");
    const auto start = game.objectPosition(worker);
    game.update(.075f,{});
    check(game.objectPosition(worker)==start,"Preparing an exploration waypoint keeps the actor in place");
    for(int i=0;i<400 && game.explorationChildStatusForTesting(worker)==0;++i) {
        game.update(.075f,{});
    }
    check(game.objectPosition(worker)[0]==24.f && game.observedForTesting(1,edge,40) &&
          !game.worldSoundVisibleForTesting(edge+.5f,40.5f),"Waypoint correction retains sight from the crossing");
    check(game.explorationChildStatusForTesting(worker)==1&&game.explorationStateForTesting(worker)==11,
          "Real arrival completes only the exploration child");
    game.update(.05f,{});
    check(game.explorationStateForTesting(worker)==3&&game.explorationChildStatusForTesting(worker)==-1,
          "Arrived exploration parent survives its next update");
    const auto direct=game.spawnObjectForTesting(1,83,1,27.015f,15.5f);
    check(game.issueExploreForTesting(direct,24.f,15.5f,true),"Set worker on the direct-correction approach");
    for(int i=0;i<400 && game.explorationChildStatusForTesting(direct)==0;++i) {
        game.update(.075f,{});
        check(game.objectPosition(direct)[0]>=24.f,"A crossing that increases error corrects at the waypoint");
    }
    check(game.objectPosition(direct)[0]==24.f && game.explorationChildStatusForTesting(direct)==1 &&
          !game.observedForTesting(1,edge,15),"Direct correction preserves the unknown tile beyond sight");
    check(game.issueExploreForTesting(worker,-1,-1,true)&&game.explorationStateForTesting(worker)==11 &&
          game.explorationDestinationForTesting(worker)[0]>=0 && game.explorationDestinationForTesting(worker)[1]>=0,
          "Unknown exploration destination runs the recovered local picker and starts a concrete movement child");
    check(game.issueExploreForTesting(worker,35,40.5f,true),"Resume exploration with a known destination");
    game.stopUnitForTesting(worker);
    check(game.explorationStateForTesting(worker)==-1&&game.explorationChildStatusForTesting(worker)==-1,
          "Stop cancels exploration parent and child");
    check(game.issueExploreForTesting(worker,35,40.5f,true)&&game.issuePointMoveForTesting(worker,33,40.5f),
          "Replace exploration with ordinary movement");
    check(game.explorationStateForTesting(worker)==-1&&game.pointMovementStatusForTesting(worker)==0,
          "Ordinary movement replaces both exploration slots");
    check(!game.issueExploreForTesting(worker,35,40.5f),"Nonforced exploration cannot replace an unrelated active movement");
    game.stopUnitForTesting(worker);
    const auto enemy=game.spawnObjectForTesting(1,83,2,32,40.5f);
    check(game.issueExploreForTesting(worker,35,40.5f,true)&&game.issueAttackForTesting(worker,enemy),
          "Accepted attack replaces exploration");
    check(game.explorationStateForTesting(worker)==-1&&game.explorationChildStatusForTesting(worker)==-1,
          "Attack cancels exploration parent and child");
    game.stopUnitForTesting(worker);
    check(game.moveObjectForTesting(worker,13,32) && game.issueExploreForTesting(worker,3,27,true),
          "Issue the recorded long scout order in native map axes");
    bool visitedTurn=false;
    for (int i=0; i<600 && game.explorationChildStatusForTesting(worker)==0; ++i) {
        game.update(.075f,{});
        const auto position=game.objectPosition(worker);
        if(std::hypot(position[0]-8.5f,position[1]-31.5f)<.10f) visitedTurn=true;
    }
    check(visitedTurn && game.objectPosition(worker)==std::array<float,2>{3.5f,26.5f} &&
          game.explorationChildStatusForTesting(worker)==1,
          "Explorer traverses the recorded turn and completes at the goal tile centre");
    check(game.moveObjectForTesting(worker,13,32) &&
          game.spawnObjectForTesting(1,70,1,8.5f,31.5f) &&
          game.issueExploreForTesting(worker,3,27,true),
          "A prefab occupies the tile turn while the direct segment stays clear");
    for (int i=0; i<600 && game.explorationChildStatusForTesting(worker)==0; ++i)
        game.update(.075f,{});
    check(game.explorationChildStatusForTesting(worker)==1 &&
          game.objectPosition(worker)==std::array<float,2>{3.f,27.f},
          "Explorer rejects the obstructed tile route and finishes the clear point move");
    check(game.initScenario(scenario,&error),error.c_str());
    {
        const auto scout=game.spawnObjectForTesting(1,550,1,29,59);
        check(!game.queueExploreForTesting(scout,64,29) && !game.queueExploreForTesting(scout,29,65),
              "Exploration rejects destinations beyond the map");
        check(game.queueExploreForTesting(scout,29,64),"Stage an order on original tile (0,29)");
        for(int i=0;i<4;++i)game.update(.075f,{});
        check(game.explorationDestinationForTesting(scout)==std::array<float,2>{29,64} &&
              game.objectPosition(scout)[1]>59,"Apply the border order and start moving toward it");
    }
    const auto explorer = game.spawnObjectForTesting(1,550,1,23,20);
    const auto crossing = game.spawnObjectForTesting(1,83,1,22.05f,23);
    check(game.issueExploreForTesting(explorer,23,34) && game.issuePointMoveForTesting(crossing,34,23),
          "Set up crossing exploration and worker waypoints");
    for (int i = 0; i < 14; ++i) game.update(.075f,{});
    const auto beforeYield = game.objectPosition(crossing);
    game.update(.075f,{});
    const auto held = game.objectPosition(crossing);
    check(held[0] > beforeYield[0],"Yield preserves the step already in motion");
    for (int i = 0; i < 6; ++i) {
        game.update(.075f,{});
        check(game.objectPosition(crossing)==held,"Crossing walker holds its waypoint during the delay");
    }
    game.update(.075f,{});
    check(game.objectPosition(crossing)!=held,"Walker resumes after its half-second delay");

    // An all-water map has no reachable land tile; a building alone permits an approach path.
    for(auto &tile:scenario.map.tiles)tile.terrain=1;
    check(game.initScenario(scenario,&error),error.c_str());
    const auto stranded=game.spawnObjectForTesting(1,83,1,27.f,40.5f);
    check(game.issueExploreForTesting(stranded,45,45,true),"Accept exploration with no reachable land destination");
    check(game.explorationChildStatusForTesting(stranded)==2&&game.explorationStateForTesting(stranded)==11,
          "Native path failure remains attached until the owner controller update");
    game.update(.05f,{});
    check(game.explorationChildStatusForTesting(stranded)==-1&&game.explorationStateForTesting(stranded)==3,
          "Failed movement returns the exploration parent to its destination-request state");
    check(game.issueExploreForTesting(stranded,-1,-1,true)&&game.explorationChildStatusForTesting(stranded)==-1&&
          game.explorationStateForTesting(stranded)==3,
          "Native planner can explicitly replace a retained failed child with a destination request");

    // The clipped route on this map leads back to the same blocked corner.
    check(game.initAridSkirmish(1,&error),error.c_str());
    const auto trapped=game.spawnObjectForTesting(1,550,1,14,1);
    check(trapped && game.issueExploreForTesting(trapped,9,16,true) &&
          game.explorationChildStatusForTesting(trapped)==0,"Start a clipped exploration route");
    for(int tick=0;tick<1100 && game.explorationChildStatusForTesting(trapped)==0;++tick)
        game.update(.075f,{});
    check(game.explorationChildStatusForTesting(trapped)==2,
          "Repeated static obstructions eventually fail the exploration leg");
    game.update(.075f,{});
    check(game.explorationStateForTesting(trapped)==3,
          "The scout requests a new destination after exhausting static replans");

    check(game.initSkirmish(0x5A17,&error),error.c_str());
    {
        game.update(.05f,{});
        const auto &opening=game.militaryGroupsForTesting(2);
        const auto explorer=std::find_if(opening.begin(),opening.end(),[](const auto &g){return g.type==101;});
        check(explorer!=opening.end() && explorer->members.size()==1,"The short-match AI has one explorer");
        const auto scout=uint32_t(explorer->members.front());
        const auto home=game.objectPosition(game.commandCenterId(2));
        for (int i=0;i<5;++i) game.spawnObjectForTesting(3,282,2,home[0]+i*.5f,home[1]+6);
        check(game.formAiMilitaryGroupsForTesting(2),"Admit an attack group before the explorer is lost");
        game.update(.05f,{});
        game.update(.05f,{});
        check(game.damageObjectForTesting(scout,1000000),"Remove the short-match explorer");
        const auto vacant=[&] {
            const auto &groups=game.militaryGroupsForTesting(2);
            return std::any_of(groups.begin(),groups.end(),[](const auto &g){return g.type==101 && g.members.empty();});
        };
        for (int tick=0;tick<200 && !vacant();++tick) game.update(.05f,{});
        check(vacant(),"Slow recruits cannot fill the original explorer slot");
        const auto enemy=game.commandCenterId(1);
        const auto enemyHome=game.objectPosition(enemy);
        const auto reserve=game.spawnObjectForTesting(3,282,2,enemyHome[0]+3,enemyHome[1]+2);
        game.updateSkirmishArmyForTesting(2);
        game.update(0,{});game.update(0,{});
        const auto target=game.attackTargetForTesting(reserve);
        check(target && game.objectPlayer(target)==1 && game.targetVisibleForTesting(2,target) && vacant(),
              "An unassigned recruit can attack in sight while the fallback AI is missing its explorer");
        check(game.initSkirmish(0x5A17,&error),error.c_str());
    }
    const int troop=game.objectUnitId(11);const auto home=game.objectPosition(game.commandCenterId(2));
    std::vector<uint32_t> wave;
    for(int i=0;i<6;++i)wave.push_back(game.spawnObjectForTesting(1,troop,2,home[0]+i*.3f,home[1]+6));
    game.updateSkirmishArmyForTesting(2);
    check(!game.militaryGroupsForTesting(2).empty() && game.stagedTacticalCountForTesting()==0,
          "Native wave first enters military readiness instead of immediately scattering scouts");
    for(auto id:wave)check(game.explorationStateForTesting(id)==-1,"Admission does not apply exploration immediately");
    game.updatePaused(.1f,{});
    check(game.militaryGroupsForTesting(2)[0].state==1,"Pause retains military readiness");
    for(int i=0;i<400 && game.militaryGroupsForTesting(2)[0].state!=18;++i)game.update(.05f,{});
    check(game.militaryGroupsForTesting(2)[0].state==18,
          "Unopposed military wave completes gathering and enters original idle-timeout search");
    check(game.stagedTacticalCountForTesting()==0,
          "Original group search emits one local targetless packet instead of tactical exploration orders");
    const auto attackMembers=game.militaryGroupsForTesting(2)[0].members;
    for(auto id:attackMembers)check(game.explorationStateForTesting(uint32_t(id))==-1,
                          "Attack-group search does not install independent exploration parents");
    game.update(.05f,{});
    bool groupMoving=false;for(auto id:attackMembers)groupMoving|=game.pointMovementStatusForTesting(uint32_t(id))>=0;
    check(groupMoving,"Original search packet reaches group movement through delayed local command drain");
    const auto converted=game.spawnObjectForTesting(1,troop,2,home[0]+3,home[1]+8);
    check(game.queueExploreForTesting(converted,home[0]+10,home[1]+10),"Stage exploration before ownership changes");
    game.update(.05f,{});
    check(game.transferObjectForTesting(converted,1),"Transfer queued actor before local application");
    game.update(.05f,{});
    check(game.explorationStateForTesting(converted)==-1,"Queued tactical order revalidates owner at apply time");
    const auto dead=game.spawnObjectForTesting(1,troop,2,home[0]+3,home[1]+8);
    check(game.queueExploreForTesting(dead,home[0]+10,home[1]+10),"Stage an order before actor destruction");
    game.damageObjectForTesting(dead,100000);
    game.update(.05f,{});game.update(.05f,{});
    check(game.explorationStateForTesting(dead)==-1,"Dead actor does not acquire a queued exploration action");
    check(game.queueExploreForTesting(wave[0],home[0]+10,home[1]+10),"Stage an order before session replacement");
    check(game.initScenario(scenario,&error)&&game.stagedTacticalCountForTesting()==0,
          "Scenario replacement clears tactical staging together with local commands");
    tacticalAttackGameplayChecks(assets);
    std::puts("PASS: exploration parent/child gameplay, retarget, cancellation, native failure boundary and scouting integration");
}
