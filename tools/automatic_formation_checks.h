// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

// A straight march slot is clear of terrain but occupied by a stationary mech.
// The formation must let each member follow its local bypass between updates.
static void formationBypassChecks(swgb::Assets &assets) {
    for (int prototype:{307,500,277}) {
        swgb::Scenario scene;
        scene.map.width=scene.map.height=64;
        scene.map.tiles.resize(64*64);
        scene.civilizations.fill(1);
        scene.playerSlotCount=2;
        scene.nextUnitId=1;
        for(int p=0;p<2;++p) {
            scene.players[p].active=scene.players[p].human=true;
            scene.players[p].civilization=1;
        }
        swgb::Game game(assets);
        std::string error;
        check(game.initScenario(scene,&error),error.c_str());
        const std::vector<uint32_t> pair={game.spawnObjectForTesting(1,prototype,1,11,19.5f),
                                          game.spawnObjectForTesting(1,prototype,1,11,20.5f)};
        const auto blocker=game.spawnObjectForTesting(1,500,2,16,19.5f);
        game.setAttackModeForTesting(blocker,3);
        for(auto id:pair) game.setAttackModeForTesting(id,3);
        game.groupMoveForTesting(pair,50,20);
        const auto march=game.marchGroupForTesting(pair.front());
        check(march && game.marchGroupForTesting(pair.back())==march,"Pair begins in one formation");
        for (int tick=0;tick<300;++tick) game.update(.075f,{});
        check(game.objectPosition(blocker)[0]==16.f,"Blocker stays in the marching lane");
        for(auto id:pair)
            check(game.objectPosition(id)[0]>17.f,"Both formation members clear the stationary blocker");
    }
}

// Alternate the heavy rank in a mixed column. A pair that keeps yielding
// sideways at the entrance must not hold up the rest of the march.
static void formationQueueChecks(swgb::Assets &assets) {
    for (int width:{2,3}) for (int offset:{-1,-3}) for (int rank:{1,2}) {
        swgb::Scenario scene;
        scene.map.width=scene.map.height=64;
        scene.map.tiles.resize(64*64);
        scene.civilizations.fill(1);
        scene.playerSlotCount=1;
        scene.nextUnitId=1;
        scene.players[0].active=scene.players[0].human=true;
        scene.players[0].civilization=1;
        swgb::Game game(assets);
        std::string error;
        check(game.initScenario(scene,&error),error.c_str());
        for (int y=0;y<64;++y) if (y<19 || y>=19+width)
            for (int x=17;x<29;++x) game.setTerrainForTesting(x,y,22);
        std::vector<uint32_t> column;
        for (int i=0;i<8;++i) {
            const int unit=(i+rank)%3==0 ? 277 : 246;
            column.push_back(game.spawnObjectForTesting(1,unit,1,13.f+i%2,16.5f+offset+i));
        }
        game.groupMoveForTesting(column,45,20);
        for (int tick=0;tick<1600;++tick) game.update(.075f,{});
        for (auto id:column)
            check(game.objectPosition(id)[0]>=29.f,"Mixed column clears the narrow passage");
    }
}

static void automaticFormationChecks(swgb::Assets &assets) {
    formationBypassChecks(assets);
    formationQueueChecks(assets);
    constexpr int mapSize=64;
    const int infantry[]={307,238,282,280,309,286,1548,1552};
    const int scouts[]={550,552,556,554,258,558,927,932};
    const int assaultMechs[]={500,502,514,508,249,517,919,923};
    for (int civ=1;civ<=8;++civ) for (int unit:{infantry[civ-1],scouts[civ-1],assaultMechs[civ-1]}) {
        swgb::Scenario scenario;
        scenario.map.width=scenario.map.height=mapSize;
        scenario.map.tiles.resize(mapSize*mapSize);
        scenario.civilizations.fill(civ);
        scenario.players[0].active=scenario.players[0].human=true;
        scenario.players[0].civilization=civ;
        scenario.playerSlotCount=1;
        scenario.nextUnitId=1;

        swgb::Game game(assets);
        std::string error;
        check(game.initScenario(scenario,&error),error.c_str());
        // Leave a two-tile land gap through the water.
        for (int y=0;y<mapSize;++y) if (y<19 || y>=21)
            for (int x=30;x<=31;++x) game.setTerrainForTesting(x,y,22);
        std::vector<uint32_t> group;
        for (int i=0;i<6;++i)
            group.push_back(game.spawnObjectForTesting(civ,unit,1,11.f+i*.4f,17.5f+i));
        check(game.selectObjectsForTesting(group),"Select six stock military units");
        game.setKeyboardMouseControls(true);
        game.lookAt(50,20);
        swgb::InputState click;
        const auto start=game.objectPosition(group[0]);
        check(game.objectScreenPosition(group[0],click.screenW,click.screenH,click.pointerX,click.pointerY),
              "Project the ground move location in the viewport");
        const float dx=50-start[0],dy=20-start[1];
        click.pointerX+=(dx-dy)*swgb::Game::kTileHalfW*game.zoom();
        click.pointerY+=(dx+dy)*swgb::Game::kTileHalfH*game.zoom();
        click.commandPressed=true;
        game.update(0,click);
        const uint32_t march=game.marchGroupForTesting(group[0]);
        check(march!=0,"A distant ground order forms one group");

        const float diameter=2.f*assets.dat().civs[civ].units[unit].collisionSize[0];
        bool marchedInColumn=false,clearedGap=false,spreadIntoLine=false;
        for (int tick=0;tick<1500 && !spreadIntoLine;++tick) {
            game.update(.075f,{});
            float front=0,back=mapSize,left=mapSize,right=0;
            for (const uint32_t id:group) {
                const auto point=game.objectPosition(id);
                front=std::max(front,point[0]);back=std::min(back,point[0]);
                left=std::min(left,point[1]);right=std::max(right,point[1]);
                check(game.objectActive(id),"Stock formation member remains active");
            }
            if (front>30.5f && back<30 && right-left<.5f && front-back>4*diameter)
                marchedInColumn=true;
            if (back>32) clearedGap=true;
            if (front>43 && front<49 && right-left>3*diameter &&
                game.marchGroupForTesting(group[0])==march)
                spreadIntoLine=true;
        }
        if (!marchedInColumn || !clearedGap || !spreadIntoLine)
            std::fprintf(stderr,"Formation civ %d unit %d column=%d gap=%d line=%d\n",
                         civ,unit,marchedInColumn,clearedGap,spreadIntoLine);
        check(marchedInColumn && clearedGap && spreadIntoLine,
              "Ground movement keeps six stock units in column through the gap and opens into line on approach");
    }
    std::puts("PASS: original automatic column and line movement across all civilizations and three stock sizes");
}
