// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

static void targetCommandQueueChecks(swgb::Assets &assets) {
    swgb::Game game(assets);std::string error;
    const auto reset=[&] {
        check(game.initSkirmish(0x5A17,&error),error.c_str());
        game.setClassicHud(true);game.setKeyboardMouseControls(true);
        enableAdvancedCommands(game);
        game.updateLocal(1000,0,{});
    };
    const auto hudClick=[&](float x,float y) {
        swgb::InputState input;input.screenW=960;input.screenH=544;
        input.pointerX=input.boxStartX=x*1.2f;input.pointerY=input.boxStartY=340+y*1.2f;
        input.pointerPressed=input.pointerHeld=true;
        game.updateLocal(1010,.001f,input);
        input.pointerPressed=input.pointerHeld=false;input.selectPressed=true;
        game.updateLocal(1011,.001f,input);
    };
    const auto targetClick=[&](uint32_t target, bool right=false) {
        check(game.lookAtObject(target),"Center camera on command target");
        swgb::InputState input;input.screenW=960;input.screenH=544;
        check(game.objectScreenPosition(target,960,544,input.pointerX,input.pointerY),"Resolve actual command target screen position");
        input.pointerY-=12;input.selectPressed=!right;input.commandPressed=right;input.cursorVisible=true;
        game.updateLocal(1020,.009f,input);
    };
    const auto changeViewAndSelection=[&](uint32_t other) {
        check(game.selectObjectForTesting(other),"Change selection after emitting target command");
        game.lookAt(45,45);
    };

    {
        swgb::Scenario scene;
        scene.map.width=scene.map.height=64;
        scene.map.tiles.resize(64*64);
        scene.nextUnitId=1;
        scene.playerSlotCount=2;
        for (int p=0;p<2;++p) {
            scene.players[p].active=scene.players[p].human=true;
            scene.players[p].civilization=1;
            scene.players[p].diplomacy[2-p]=3;
        }
        check(game.initScenario(scene,&error),error.c_str());
        game.setClassicHud(true);game.setKeyboardMouseControls(true);
        enableAdvancedCommands(game);
        game.updateLocal(1000,0,{});
        std::vector<uint32_t> squad;
        for (float x:{10.f,30.f,11.f,31.f,48.f})
            squad.push_back(game.spawnObjectForTesting(1,307,1,x,10.f));
        const auto goal=game.spawnObjectForTesting(1,307,1,30.f,46.f);
        check(game.selectObjectsForTesting(squad),"Select two patrol formations and a lone unit");
        hudClick(26,23);
        targetClick(goal);
        changeViewAndSelection(goal);
        game.updateLocal(1050,.03f,{});
        for (auto id:squad) check(game.patrolActiveForTesting(id),"Each selected troop receives Patrol");
        const auto a=game.marchGroupForTesting(squad[0]),b=game.marchGroupForTesting(squad[1]);
        check(a && b && a!=b && a==game.marchGroupForTesting(squad[2]) &&
              b==game.marchGroupForTesting(squad[3]) && !game.marchGroupForTesting(squad[4]),
              "Patrol keeps distant squads separate and the lone unit independent");
        check(game.moveAnchorForTesting(squad[0])!=game.moveAnchorForTesting(squad[2]),
              "Patrol assigns separate arrival slots within a formation");
        const auto foe=game.spawnObjectForTesting(1,307,2,12.f,13.f);
        game.setAttackModeForTesting(foe,3);
        for (uint32_t t=1100;t<=3250;t+=50) game.updateLocal(t,.05f,{});
        check(game.attackTargetForTesting(squad[0])==foe,
              "Marching patrols can acquire an enemy on the first scan");
    }

    reset();
    check(game.selectObjectForTesting(11),"Select patrol actor");
    check(game.classicHudIconForTesting(0)==6,"Patrol uses original top-left command slot");
    hudClick(26,23);
    const auto patrolDestination=game.objectPosition(14);
    targetClick(14);
    check(!game.patrolActiveForTesting(11),"Patrol endpoint click remains pending between ticks");
    changeViewAndSelection(13);
    game.updateLocal(1050,.03f,{});
    check(game.patrolActiveForTesting(11) && !game.patrolActiveForTesting(13),
          "Admitted patrol belongs to captured actor after selection and camera changes");
    const auto patrolAnchor=game.moveAnchorForTesting(11);
    const float patrolDx=patrolAnchor[0]-patrolDestination[0],patrolDy=patrolAnchor[1]-patrolDestination[1];
    check(patrolDx*patrolDx+patrolDy*patrolDy<16.f,
          "Patrol retains the world endpoint captured before camera movement");

    reset();
    check(game.selectObjectForTesting(11),"Select guard actor");
    check(game.classicHudIconForTesting(1)==7,"Guard uses original second command slot");
    hudClick(67,23);targetClick(12);
    check(game.guardTargetForTesting(11)==0,"Guard target click remains pending between ticks");
    changeViewAndSelection(13);
    game.updateLocal(1050,.03f,{});
    check(game.guardTargetForTesting(11)==12 && game.guardTargetForTesting(13)==0,
          "Guard dispatch retains clicked actor and target IDs instead of repicking at the new camera");

    reset();
    check(game.selectObjectForTesting(11),"Select stale guard actor");
    hudClick(67,23);targetClick(12);
    check(game.guardTargetForTesting(11)==0,"Stale-target control starts with pending guard only");
    check(game.damageObjectForTesting(12,100000) && !game.objectActive(12),"Kill captured target before dispatch");
    changeViewAndSelection(13);
    game.updateLocal(1050,.03f,{});
    check(game.guardTargetForTesting(11)==0 && game.guardTargetForTesting(13)==0,
          "Dead captured guard target is rejected without retargeting or affecting the new selection");

    reset();
    check(game.damageObjectForTesting(4,100),"Damage actual repair target");
    check(game.selectObjectForTesting(6),"Select repair worker");
    check(game.classicHudIconForTesting(7)==28,"Repair uses original worker slot7");
    hudClick(149,64);targetClick(4);
    check(game.repairTargetForTesting(6)==0,"Repair target click does not assign work between ticks");
    changeViewAndSelection(7);
    game.updateLocal(1050,.03f,{});
    check(game.repairTargetForTesting(6)==4 && game.repairTargetForTesting(7)==0,
          "Repair dispatch retains the clicked building and worker through camera and selection changes");
    const auto repairLabel=assets.localizedString(4127);
    check(!repairLabel.empty() && game.statusMessageForTesting()==repairLabel+" - "+game.objectDisplayNameForTesting(4),
          "The queued repair message names the original target in the installed language");

    reset();
    check(game.damageObjectForTesting(4,100) && game.selectObjectForTesting(6),"Prepare a contextual repair");
    targetClick(4,true);
    game.updateLocal(1050,.03f,{});
    check(game.repairTargetForTesting(6)==4 &&
          game.statusMessageForTesting()==repairLabel+" - "+game.objectDisplayNameForTesting(4),
          "Right-click repair uses the same localized feedback as the HUD");
    std::puts("PASS: deferred patrol, guard and repair targets, captured actors/camera independence and stale target rejection");
}

static void patrolWaypointChecks(swgb::Assets &assets) {
    constexpr int mapSize=64, width=960, height=544;
    const int infantry[]={307,238,282,280,309,286,1548,1552};
    const int scouts[]={550,552,556,554,258,558,927,932};
    const int strikeMechs[]={485,489,495,493,246,497,911,915};
    struct Point { float dx,dy; bool admitted; };
    const Point waypoints[]={{.8f,.8f,false},{.99f,0,false},{0,-.99f,false},
                             {1,0,true},{-1,0,true},{0,1,true},{5,0,true}};
    for (int civ=1;civ<=8;++civ) for (int unit:{infantry[civ-1],scouts[civ-1],strikeMechs[civ-1]}) {
        swgb::Scenario scenario;
        scenario.map.width=scenario.map.height=mapSize;
        scenario.map.tiles.resize(mapSize*mapSize);
        scenario.civilizations.fill(civ);
        scenario.players[0].active=scenario.players[0].human=true;
        scenario.players[0].civilization=civ;
        scenario.playerSlotCount=1;
        scenario.nextUnitId=40;

        swgb::Game game(assets);
        std::string error;
        for (const Point &point:waypoints) {
            check(game.initScenario(scenario,&error),error.c_str());
            const auto actor=game.spawnObjectForTesting(civ,unit,1,20.5f,20.5f);
            check(actor!=0,"Spawn a stock patrol unit");
            game.setClassicHud(true);
            enableAdvancedCommands(game);
            game.setKeyboardMouseControls(true);
            game.setZoom(1);
            game.lookAt(20.5f,20.5f);
            check(game.selectObjectForTesting(actor),"Select the stock unit");
            if (game.classicHudIconForTesting(0)!=6)
                std::fprintf(stderr,"Patrol civ %d unit %d has slot0 icon %d\n",
                             civ,unit,game.classicHudIconForTesting(0));
            check(game.classicHudIconForTesting(0)==6,"Stock unit has its Patrol button");

            swgb::InputState click;
            click.pointerX=click.boxStartX=26*1.2f;
            click.pointerY=click.boxStartY=340+23*1.2f;
            click.pointerPressed=click.pointerHeld=true;
            game.update(0,click);
            click.pointerPressed=click.pointerHeld=false;
            click.selectPressed=true;
            game.update(0,click);

            check(game.objectScreenPosition(actor,width,height,click.pointerX,click.pointerY),
                  "Locate the stock patrol unit in the viewport");
            click.pointerX+=(point.dx-point.dy)*swgb::Game::kTileHalfW;
            click.pointerY+=(point.dx+point.dy)*swgb::Game::kTileHalfH;
            game.update(0,click);
            if (game.patrolActiveForTesting(actor)!=point.admitted)
                std::fprintf(stderr,"Patrol civ %d unit %d endpoint delta %.2f %.2f expected admission %d\n",
                             civ,unit,point.dx,point.dy,point.admitted);
            check(game.patrolActiveForTesting(actor)==point.admitted,
                  "Patrol admits a waypoint exactly one tile away on either axis");
            if (!point.admitted)
                check(game.statusMessageForTesting()!="CANNOT PATROL THERE",
                      "A too-close patrol click is ignored silently");
        }
    }
    std::puts("PASS: original solo Patrol waypoint admission across stock infantry, mounted scouts and Strike Mechs");
}
