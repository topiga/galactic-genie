// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
[[gnu::noinline]] static void crowdYieldGameplayChecks(swgb::Assets &assets) {
    swgb::Scenario scenario;scenario.map.width=scenario.map.height=64;
    scenario.map.tiles.resize(64*64);scenario.nextUnitId=1;
    scenario.playerSlotCount=1;scenario.civilizations.fill(1);
    scenario.players[0].active=true;scenario.players[0].human=true;scenario.players[0].civilization=1;
    {
        std::string error;
        swgb::Game field(assets);
        check(field.initScenario(scenario,&error),error.c_str());
        const auto walker=field.spawnObjectForTesting(0,1249,0,20.f,20.f);
        check(field.queueTacticalMoveForTesting(walker,25.f,20.f,.5f),"Start Gaia's point movement");
        for (int tick=0;tick<6;++tick) field.update(.075f,{});
        const auto walking=field.objectPosition(walker);
        const auto blocker=field.spawnObjectForTesting(0,1365,0,walking[0]+.85f,walking[1]);
        const auto held=field.objectPosition(blocker);
        for (int tick=0;tick<20;++tick) {
            field.update(.075f,{});
            check(field.objectPosition(blocker)==held,"A wandering animal leaves an idle huntable animal in place");
        }
    }
    const auto &unit=assets.dat().civs[1].units[83];
    const float radius=std::max(.1f,std::max(unit.collisionSize[0],unit.collisionSize[1]));
    const float separation=2*radius+.05f,asideDistance=2*radius+.3f;
    {
        auto scene=scenario;
        scene.playerSlotCount=2;
        scene.players[1]=scene.players[0];
        scene.players[0].diplomacy[2]=scene.players[1].diplomacy[1]=3;
        swgb::Game game(assets);
        std::string error;
        check(game.initScenario(scene,&error),error.c_str());
        const auto &troop=assets.dat().civs[1].units[307];
        const float bx=20+radius+std::max(troop.collisionSize[0],troop.collisionSize[1])+.055f;
        const auto mover=game.spawnObjectForTesting(1,83,1,bx,20);
        const auto guard=game.spawnObjectForTesting(1,307,1,20,20);
        game.update(0,{});
        check(game.issuePointMoveForTesting(guard,19.9f,20),"Issue the trooper a short point order");
        check(game.issuePointMoveForTesting(mover,15,20),"Send the worker past a friendly trooper");
        game.update(.05f,{});
        check(game.pointMovementStatusForTesting(guard)==1,
              "Trooper completes its point order just before the worker arrives");
        game.update(.05f,{});
        check(game.movementProgressForTesting(guard)[0]>0 && game.pointMovementStatusForTesting(guard)==-1,
              "The sidestep leaves the completed order eligible for retirement");
        for (int i=0;i<60;++i) game.update(.075f,{});
        const auto post=game.objectPosition(guard);
        check(std::abs(post[1]-20)>.1f,"The trooper made room for the worker");
        const auto enemy=game.spawnObjectForTesting(1,83,2,post[0],post[1]+2.f);
        game.setAttackModeForTesting(enemy,3);
        for (int i=0;i<80 && !game.attackTargetForTesting(guard);++i) game.update(.075f,{});
        check(enemy && game.attackTargetForTesting(guard)==enemy,
              "After yielding, the trooper can acquire a nearby enemy without another order");
    }
    for(bool bothSidesBlocked:{true,false}) {
        swgb::Game game(assets);std::string error;
        check(game.initScenario(scenario,&error),error.c_str());
        const float bx=20+separation+.005f;
        const auto mover=game.spawnObjectForTesting(1,83,1,20,20);
        const auto blocker=game.spawnObjectForTesting(1,83,1,bx,20);
        check(mover && blocker,"Crowd yield mover and idle blocker fixture");
        const float preferredSide=((mover^blocker)&1u)?1.f:-1.f;
        check(game.spawnObjectForTesting(1,83,1,bx,20+preferredSide*asideDistance)!=0,
              "Preferred side-step destination occupied");
        if(bothSidesBlocked)check(game.spawnObjectForTesting(1,83,1,bx,20-preferredSide*asideDistance)!=0,
                                 "Alternative side-step destination occupied");
        game.update(0,{});
        check(game.issuePointMoveForTesting(mover,25,20),"Move through a packed friendly cluster");
        game.update(.05f,{});
        game.update(.05f,{}); // The mover's second visit attempts its first displacement.
        const auto blockerProgress=game.movementProgressForTesting(blocker);
        if(bothSidesBlocked)
            check(blockerProgress[0]>0,"An idle blocker searches beyond two occupied perpendicular destinations");
        else {
            check(blockerProgress[0]>0,"An idle blocker can still yield to the unoccupied alternative side");
            for(int i=0;i<10;++i)game.update(.05f,{});
            const auto position=game.objectPosition(blocker);
            check((position[1]-20)*preferredSide<0,"The alternative yield moves away from the occupied preferred side");
        }
        bool arrived=false;
        for(int i=0;i<600 && !arrived;++i) {
            game.update(.05f,{});
            const auto position=game.objectPosition(mover);
            arrived=std::hypot(position[0]-25,position[1]-20)<.5f;
        }
        check(arrived,"The mover bypasses the friendly cluster and reaches its destination");
    }
    {
        auto game=std::make_unique<swgb::Game>(assets);std::string error;
        check(game->initScenario(scenario,&error),error.c_str());
        const float bx=20+separation+.005f;
        const auto mover=game->spawnObjectForTesting(1,83,1,20,20);
        const auto blocker=game->spawnObjectForTesting(1,83,1,bx,20);
        // A fully occupied neighborhood, not merely the two legacy side points.
        // Keep both starting centers clear so this exercises mobile blocking.
        for(int iy=-7;iy<=7;++iy)for(int ix=-7;ix<=7;++ix){
            const float x=bx+ix*.5f,y=20+iy*.5f;
            if(std::hypot(x-bx,y-20)<separation ||
               std::hypot(x-20,y-20)<separation)continue;
            check(game->spawnObjectForTesting(1,83,1,x,y)!=0,
                  "Fill the idle blocker's surrounding destinations");
        }
        game->update(0,{});
        check(game->issuePointMoveForTesting(mover,25,20),"Request movement into the fully occupied neighborhood");
        const auto before=game->objectPosition(blocker);
        game->update(.05f,{});
        check(game->movementProgressForTesting(blocker)[0]==0 &&
              game->objectPosition(blocker)==before,
              "A fully enclosed idle blocker receives no invalid escape route");
    }
    {
        auto scene = scenario;
        scene.playerSlotCount = 2;
        scene.players[1] = scene.players[0];
        auto game = std::make_unique<swgb::Game>(assets);
        std::string error;
        check(game->initScenario(scene, &error), error.c_str());
        game->setDiplomacyForTesting(1, 2, 3);
        game->setDiplomacyForTesting(2, 1, 3);
        // Two tiles wide, with a left turn followed by a right turn.
        for (int x = 0; x < 64; ++x) {
            for (int y = 16; y < 32; ++y) {
                const bool open = (x >= 20 && x <= 21 && y <= 23) ||
                                  (x >= 10 && x <= 21 && y >= 22 && y <= 23) ||
                                  (x >= 10 && x <= 11 && y >= 22);
                if (!open) game->setTerrainForTesting(x, y, 22);
            }
        }
        const auto add = [&](int type, float x, float y) {
            return game->spawnObjectForTesting(1, type, 1, x, y);
        };
        const auto target = game->spawnObjectForTesting(1, 276, 2, 6.5f, 46.5f);
        game->setAttackModeForTesting(add(307, 9, 40.5f), 3);
        const auto column = {add(277, 21.4f, 15.2f), add(172, 20.5f, 14.65f),
                             add(277, 21.45f, 14.2f), add(277, 20.55f, 13.85f),
                             add(172, 21.5f, 13.1f), add(277, 20.2f, 12.25f)};
        game->visibleTargetsForTesting(1, 0);
        for (auto id : column)
            check(id && game->issueAttackForTesting(id, target), "Order attack through the bends");
        for (int step = 0; step < 1300; ++step) game->update(.075f, {});
        for (auto id : column)
            check(game->objectPosition(id)[1] >= 32, "Every attacker clears the two bends");
    }
}
