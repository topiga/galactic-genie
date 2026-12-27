// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

static void idleSelectionChecks(swgb::Assets &assets) {
    swgb::Scenario scene;
    scene.map.width=scene.map.height=40;
    scene.map.tiles.resize(40*40);
    scene.playerSlotCount=2;
    scene.civilizations.fill(1);
    for (int i=0;i<2;++i) {
        auto &p=scene.players[i];
        p.active=p.human=true;
        p.civilization=1;
    }
    auto add=[&](int id,int prototype,int owner,int x,int y,int host=-1) {
        swgb::ScenarioUnit u;
        u.spawnId=id; u.unitId=prototype; u.player=owner; u.state=2;
        u.x=x+.5f; u.y=y+.5f; u.garrisonedInId=host;
        scene.units.push_back(u);
    };
    add(8,109,1,25,25);
    add(2,83,1,14,12);
    add(3,83,1,25,25,8);
    add(4,83,1,25,25,8);
    add(5,83,1,13,16);
    add(6,286,1,14,14);
    add(7,286,1,16,14);
    add(9,83,2,18,19);
    scene.nextUnitId=100;

    swgb::Game game(assets);
    game.setClassicHud(true);
    game.setKeyboardMouseControls(true);
    std::string error;
    check(game.initScenario(scene,&error),error.c_str());
    check(game.garrisonedCount(8)==2,"Idle cycle starts with two sheltered workers");
    swgb::InputState keys;
    keys.screenW=800; keys.screenH=600;
    keys.nextIdleWorker=true;
    const auto clock=game.matchTime();
    auto expect=[&](const swgb::InputState &in,int id) {
        game.updatePaused(.075f,in);
        check(game.selectedObjectIds()==std::vector<uint32_t>{uint32_t(id)},"Cycle selects the next owner slot or garrison host");
        const auto camera=game.cameraForTesting(),pos=game.objectPosition(id);
        game.lookAt(pos[0],pos[1]);
        check(game.cameraForTesting()==camera,"Idle selection centers on its selected subject");
    };
    game.clearSelectionForTesting();
    expect(keys,2);
    swgb::InputState hud=keys; hud.nextIdleWorker=false;
    hud.pointerX=471; hud.pointerY=567; hud.selectPressed=true;
    expect(hud,8);
    expect(keys,5); expect(keys,2); expect(keys,8); expect(keys,5);
    swgb::InputState center;
    center.screenW=800; center.screenH=600; center.centerSelection=true;
    game.lookAt(35,35);
    game.updatePaused(.075f,center);
    const auto centered=game.cameraForTesting();
    // Scenario unit 5 stands at original (13.5,16.5), native (16.5,26.5).
    game.lookAt(16,27);
    check(centered==game.cameraForTesting() && game.objectSelected(5),"Space centers on the primary actor's original integer tile");
    game.clearSelectionForTesting();
    game.lookAt(18,19);
    const auto empty=game.cameraForTesting();
    game.updatePaused(.075f,center);
    check(empty==game.cameraForTesting(),"Space with no selection keeps the current view");
    keys.nextIdleWorker=false; keys.nextIdleMilitary=true;
    expect(keys,6); expect(keys,7); expect(keys,6);
    check(game.matchTime()==clock,"Idle selection preserves a paused simulation");
    check(game.issuePointMoveForTesting(6,19,19) && game.issuePointMoveForTesting(7,22,18),"Both troops receive active move orders");
    std::vector<int> sounds;
    game.setInterfaceSoundPlayer([&](int id){sounds.push_back(id);});
    expect(keys,6);
    check(sounds==std::vector<int>{50303},"No idle military plays the original refusal and keeps selection");

    // A context command between clicks must interrupt a worker double-click.
    for(bool paused:{false,true}) {
        check(game.initScenario(scene,&error),error.c_str());
        game.setInterfaceSoundPlayer({});
        game.lookAtObject(2);
        swgb::InputState click;
        click.screenW=800;click.screenH=600;
        check(game.objectScreenPosition(2,800,600,click.pointerX,click.pointerY),"Locate worker");
        click.pointerY-=6;
        auto send=[&](bool command) {
            click.selectPressed=!command;click.commandPressed=command;
            if(paused)game.updatePaused(.05f,click);
            else game.update(.05f,click);
        };
        send(false);
        check(game.objectSelected(2) && game.selectedObjectCount()==1,"Single click selects one worker");
        send(true);send(false);
        check(game.objectSelected(2) && game.selectedObjectCount()==1,
              "Right click separates selection clicks even inside the double-click interval");
        send(false);
        check(game.objectSelected(2) && game.objectSelected(5),"Consecutive clicks still select matching workers");

        // A minimap click puts a different worker under the same screen position.
        const auto camera=game.cameraForTesting();
        click.pointerX=586.f-10.f*133/40;
        click.pointerY=430.f+98+3.f*67/40;
        send(false);
        check(game.cameraForTesting()!=camera && game.selectedObjectCount()==2,
              "Minimap navigation moves the camera and keeps the selected group");
        check(game.objectScreenPosition(5,800,600,click.pointerX,click.pointerY),"Locate second worker");
        click.pointerY-=6;
        send(false);
        check(game.objectSelected(5) && game.selectedObjectCount()==1,
              "Minimap navigation separates worker clicks even inside the double-click interval");
        send(false);
        check(game.objectSelected(2) && game.objectSelected(5),"Double-click still groups after navigation");
    }

    // A direct movement test bypasses the desktop selection filter. Use
    // the same drag and right-click path as a campaign player.
    for(int civ=1;civ<=8;++civ) {
        auto field=scene;
        field.players[0].civilization=field.civilizations[0]=civ;
        field.units.clear();
        check(game.initScenario(field,&error),error.c_str());
        const auto mobile=game.spawnObjectForTesting(civ,169,1,16.5f,16.5f);
        const auto center=game.spawnObjectForTesting(civ,109,1,13.f,13.f);
        game.lookAtObject(mobile);
        swgb::InputState box;
        box.screenW=800; box.screenH=600;
        box.boxStartX=100; box.boxStartY=20;
        box.boxEndX=700; box.boxEndY=410;
        box.boxSelectCommit=true;
        game.update(.075f,box);
        check(game.objectSelected(mobile) && !game.objectSelected(center),
              "Box selection includes mobile building records and skips fixed buildings");
        const auto escort=game.spawnObjectForTesting(civ,172,1,18.5f,16.5f);
        swgb::InputState shift;
        shift.screenW=800; shift.screenH=600;
        check(game.objectScreenPosition(escort,800,600,shift.pointerX,shift.pointerY),
              "Locate the escort beside the packed unit");
        shift.pointerY-=6;
        shift.selectPressed=shift.addToSelection=true;
        game.update(.075f,shift);
        check(game.objectSelected(mobile) && game.objectSelected(escort),
              "Shift-click keeps the packed unit beside its escort");
        swgb::InputState move;
        move.screenW=800; move.screenH=600;
        move.pointerX=625; move.pointerY=205;
        move.commandPressed=true;
        game.update(.075f,move);
        for(int tick=0;tick<90;++tick) game.update(.075f,{});
        const auto pos=game.objectPosition(mobile);
        check(std::hypot(pos[0]-16.5f,pos[1]-16.5f)>1.f,
              "Right-click moves the selected packed unit");
        const auto other=game.objectPosition(escort);
        check(std::hypot(other[0]-18.5f,other[1]-16.5f)>1.f,
              "The same right-click moves its escort");
    }

    // A deployed unit and a production building are both stationary.
    // The same ground click must reach different handlers.
    for(int prototype:{468,109}) {
        auto field=scene;
        field.units.clear();
        check(game.initScenario(field,&error),error.c_str());
        const auto id=game.spawnObjectForTesting(1,prototype,1,16.5f,16.5f);
        game.lookAtObject(id);
        swgb::InputState click;
        click.screenW=800; click.screenH=600;
        check(game.objectScreenPosition(id,800,600,click.pointerX,click.pointerY),
              "Locate stationary selection");
        click.pointerY-=6;
        click.selectPressed=true;
        game.update(.075f,click);
        check(game.objectSelected(id),"Direct click selects stationary object");
        click.selectPressed=false;
        click.commandPressed=true;
        if(prototype==468) {
            game.setDiplomacyForTesting(1,2,3);
            click.screenW=1600;
            const auto target=game.spawnObjectForTesting(2,109,2,24.5f,10.5f);
            check(game.objectScreenPosition(target,click.screenW,click.screenH,click.pointerX,click.pointerY),
                  "Locate visible object beside the ground destination");
            game.update(.075f,click);
            for(int tick=0;tick<170;++tick) game.update(.075f,{});
            check(game.attackTargetForTesting(id)==target && game.objectUnitId(id)==468,
                  "Right-click on a visible opponent must not be interpreted as a ground click");
        }
        click.pointerX=175; click.pointerY=205;
        game.update(.075f,click);
        if(prototype==109) {
            game.update(.075f,{});
            check(game.gatherPointActiveForTesting(id),"Ground click sets the Command Center rally point");
            check(assets.localizedString(4144).empty() || game.statusMessageForTesting()==assets.localizedString(4144),
                  "Ground click confirms the rally point with the installed command label");
        } else {
            for(int tick=0;tick<170;++tick) game.update(.075f,{});
            check(game.objectUnitId(id)==169,"Ground click packs a deployed unit for travel");
        }
    }

    // Empire 4 has wild predators with no food storage. They can be
    // inspected in sight, but never take movement orders from the player.
    {
        auto field=scene;
        field.units.clear();
        check(game.initScenario(field,&error),error.c_str());
        const auto troop=game.spawnObjectForTesting(1,448,1,16.5f,16.5f);
        const auto beast=game.spawnObjectForTesting(0,126,0,19.5f,16.5f);
        const auto unseen=game.spawnObjectForTesting(0,126,0,34.5f,34.5f);
        check(troop && beast && unseen,"Create the two wild predators and a nearby trooper");
        game.setAttackModeForTesting(troop,3);
        game.update(.075f,{});
        swgb::InputState click;
        click.screenW=800; click.screenH=600;
        const auto aim=[&](uint32_t id) {
            check(game.lookAtObject(id) &&
                  game.objectScreenPosition(id,800,600,click.pointerX,click.pointerY),
                  "Locate the predator");
            click.pointerY-=6;
        };
        check(!game.objectVisibleForTesting(unseen) && game.objectVisibleForTesting(beast),
              "Only the nearby predator is in sight");
        click.selectPressed=true;
        aim(unseen);
        game.update(.075f,click);
        check(!game.objectSelected(unseen),"Fog keeps the distant predator uninspectable");
        aim(beast);
        game.update(.075f,click);
        check(game.objectSelected(beast),"Inspect a visible predator with no food storage");
        click.selectPressed=false;
        click.commandPressed=true;
        click.pointerX=160;
        game.update(.075f,click);
        game.update(.075f,{});
        check(game.pointMovementStatusForTesting(beast)<0,"Inspection does not grant control");
        check(game.selectObjectForTesting(troop),"Select the trooper");
        aim(beast);
        game.update(.075f,click);
        game.update(.075f,{});
        check(game.attackTargetForTesting(troop)==beast,"Right click still targets the predator");
    }

    // Tutorial 7 starts workers directly on their farms. Selection and right-click
    // targeting must be able to resolve different objects at the same pixel.
    for(int civ=1;civ<=8;++civ) {
        swgb::Scenario field;
        field.map.width=field.map.height=40;
        field.map.tiles.resize(1600);
        field.playerSlotCount=1;
        field.players[0].active=field.players[0].human=true;
        field.players[0].civilization=field.civilizations[0]=civ;
        field.nextUnitId=3;
        for(int id:{1,2}) {
            swgb::ScenarioUnit object;
            object.spawnId=id;object.unitId=id==1?50:83;
            object.player=1;object.state=2;
            object.x=object.y=16.5f;
            field.units.push_back(object);
        }
        check(game.initScenario(field,&error),error.c_str());
        game.lookAtObject(2);
        swgb::InputState click;
        click.screenW=800;click.screenH=600;
        check(game.objectScreenPosition(2,800,600,click.pointerX,click.pointerY),"Locate worker over farm");
        click.pointerY-=6;
        click.selectPressed=true;
        game.update(.05f,click);
        check(game.objectSelected(2),"Left click selects the worker above the farm");
        click.selectPressed=false;click.commandPressed=true;
        game.update(.05f,click);
        game.update(.075f,{});
        check(game.aiGatherTargetForTesting(2)==1,"Right click works the farm beneath the worker");
        auto resourceLabel=assets.localizedString(9701);
        const auto marker=resourceLabel.find("%s");
        if (marker!=std::string::npos) {
            resourceLabel.replace(marker,2,game.objectDisplayNameForTesting(1));
            check(game.statusMessageForTesting()==resourceLabel,"Gather feedback identifies the farm in the installed language");
        }
        auto slot=[&](int index) {
            swgb::InputState input;
            input.screenW=800; input.screenH=600;
            input.pointerX=26+41*(index%4);
            input.pointerY=453+41*(index/4);
            input.selectPressed=true;
            game.update(.05f,input);
        };
        slot(3); // Stop
        game.update(.075f,{});
        check(game.aiGatherTargetForTesting(2)!=1,"Stop releases the selected worker's farm");
        check(!assets.localizedString(4105).empty() && game.statusMessageForTesting()==assets.localizedString(4105),
              "Stop feedback uses the installed command title");
        slot(0); // Economy
        slot(1); // Food Processing Center is available to every civilization
        check(!assets.localizedString(3095).empty() && game.statusMessageForTesting()==assets.localizedString(3095),
              "Building placement uses the local mouse prompt");
        game.update(.05f,click); // Right-click cancels placement
        slot(14);
        slot(2);
        slot(4);
        check(!assets.localizedString(3096).empty() && game.statusMessageForTesting()==assets.localizedString(3096),
              "Wall placement uses the local line prompt");
        game.setResourceForTesting(1,1,100);
        swgb::InputState drag;
        drag.screenW=800; drag.screenH=600;
        drag.boxStartX=400; drag.boxStartY=305;
        drag.pointerX=drag.boxEndX=555;
        drag.pointerY=drag.boxEndY=305;
        auto commitDrag=[&] {
            const auto before=game.underConstructionObjectIds();
            drag.boxSelectActive=true;
            drag.boxSelectCommit=false;
            game.update(.05f,drag);
            check(game.underConstructionObjectIds()==before,"Wall preview leaves the map untouched");
            drag.boxSelectActive=false;
            drag.boxSelectCommit=true;
            game.update(.05f,drag);
        };
        commitDrag();
        check(game.underConstructionObjectCount()>1 && game.objectSelected(2),
              "Wall drag builds a line without selecting a rectangle");
        const auto built=game.underConstructionObjectIds();
        const float carbon=game.resource(1,1);
        slot(2);
        slot(4);
        check(game.statusMessageForTesting()==assets.localizedString(3096),"Reopen wall placement");
        commitDrag();
        check(game.underConstructionObjectIds()==built && game.resource(1,1)==carbon,
              "Dragging over an existing wall does not charge for duplicate segments");
        check(!assets.localizedString(3094).empty() && game.statusMessageForTesting()==assets.localizedString(3094),
              "Fully blocked wall reports the localized construction cancellation");
        const float oneSegment=(100-carbon)/built.size();
        check(oneSegment>0,"The wall charged carbon");
        for (int count : {0,1}) {
            game.setResourceForTesting(1,1,100);
            slot(2);
            slot(4);
            game.setResourceForTesting(1,1,count*oneSegment);
            drag.boxStartY=drag.pointerY=drag.boxEndY=365;
            commitDrag();
            check(game.underConstructionObjectCount()==int(built.size())+count && game.resource(1,1)==0,
                  "Only affordable wall segments are placed");
            check(!assets.localizedString(3002).empty() && game.statusMessageForTesting()==assets.localizedString(3002),
                  "Empty and partial wall orders identify the missing resource");
        }
    }
}
