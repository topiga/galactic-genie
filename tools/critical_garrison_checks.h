// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

static void criticalGarrisonChecks(swgb::Assets &assets) {
    swgb::Scenario scene;
    scene.map.width=scene.map.height=40;
    scene.map.tiles.resize(40*40);
    scene.playerSlotCount=1;
    scene.nextUnitId=1;
    scene.players[0].active=scene.players[0].human=true;
    scene.civilizations[0]=scene.players[0].civilization=1;
    const auto init=[&](swgb::Game &game) {
        std::string error;
        check(game.initScenario(scene,&error),error.c_str());
        game.setKeyboardMouseControls(true);
        game.setClassicHud(true);
        return game.spawnObjectForTesting(1,109,1,20,20);
    };
    for (bool lethal : {false,true}) for (bool blocked : {false,true}) {
        swgb::Game game(assets);
        const auto center=init(game);
        const auto tree=game.spawnObjectForTesting(0,349,0,9,20);
        const auto worker=game.spawnObjectForTesting(1,83,1,15,20);
        const auto other=game.spawnObjectForTesting(1,83,1,24,20);
        game.update(0,{});
        check(game.issueGatherForTesting(worker,tree) && game.selectObjectForTesting(center),"Recall a worker with a tree assignment");
        const auto bell=[&] {
            swgb::InputState click;
            click.pointerX=click.boxStartX=108*1.2f;click.pointerY=click.boxStartY=340+146*1.2f;
            click.pointerPressed=click.pointerHeld=true;game.update(0,click);
            click.pointerPressed=click.pointerHeld=false;click.selectPressed=true;game.update(0,click);
        };
        bell();
        for (int i=0;i<600 && game.garrisonedCount(center)<2;++i) game.update(.05f,{});
        check(game.garrisonedCount(center)==2,"Both workers shelter before the attack");
        const auto hp=game.objectHitPoints(center);
        const float critical=hp/5.f;
        check(game.damageObjectForTesting(center,hp-critical-1.f),"Damage shelter just above one fifth of its health");
        game.update(.1f,{});
        check(game.garrisonedCount(center)==2,"A shelter above the emergency threshold keeps its occupants");
        if (blocked) check(game.moveObjectForTesting(center,-20,-20),"Make every native ejection slot unavailable");
        check(game.damageObjectForTesting(center,lethal ? critical+2.f : 1.f),"Attack the occupied shelter");
        if (!lethal) check(game.garrisonedCount(center)==2,"The building evacuates on its owner update");
        for (int i=0;i<20 && game.garrisonedCount(center)>0;++i) game.update(.05f,{});
        check(game.garrisonedCount(center)==0 && game.objectActive(center)!=lethal,"A critical or destroyed shelter empties completely");
        check(game.objectActive(worker)!=blocked && game.objectActive(other)!=blocked,"The workers survive a usable exit and die when all exits fail");
        if (!blocked && !lethal) {
            check(!game.aiGatherTargetForTesting(worker),"The emergency exit does not immediately dispatch work");
            bell();
            check(game.aiGatherTargetForTesting(worker)==tree,"Ending the alarm restores the evacuated worker's original tree");
            const auto late=game.spawnObjectForTesting(1,83,1,14,20);
            const auto start=game.objectPosition(late);
            int refused=0;
            game.setInterfaceSoundPlayer([&](int sound) { if (sound==50303) ++refused; });
            check(game.garrisonForTesting(late,center),"An incoming worker can start toward a damaged building");
            for (int i=0;i<600 && game.objectTaskReferencesForTesting(center);++i)game.update(.05f,{});
            check(game.objectPosition(late)!=start && game.garrisonContainerForTesting(late)<0 &&
                  game.objectTaskReferencesForTesting(center)==0 && refused==1,"The critically damaged building refuses boarding at arrival");
        }
    }

    swgb::Game game(assets);
    const auto center=init(game);
    const int capacity=assets.dat().civs[1].units[109].garrisonCapacity;
    for (int i=0;i<capacity-1;++i) {
        const auto unit=game.spawnObjectForTesting(1,83,1,23,23);
        check(game.garrisonForTesting(unit,center),"Fill all but the last Command Center slot");
    }
    for (int i=0;i<2400 && int(game.garrisonedCount(center))<capacity-1;++i) game.update(.05f,{});
    check(int(game.garrisonedCount(center))==capacity-1,"One physical slot remains");
    const auto distant=game.spawnObjectForTesting(1,83,1,6,20);
    const auto near=game.spawnObjectForTesting(1,83,1,23,20);
    check(game.garrisonForTesting(distant,center) && game.garrisonForTesting(near,center),"Two independent workers can approach the last slot");
    for (int i=0;i<360 && game.garrisonContainerForTesting(near)<0;++i) game.update(.05f,{});
    game.update(.1f,{});
    check(game.garrisonContainerForTesting(near)==int32_t(center) && game.garrisonContainerForTesting(distant)<0 &&
          game.objectTaskReferencesForTesting(center)==0,"First arrival boards and the other worker cancels its approach");
    const auto stopped=game.objectPosition(distant);
    for (int i=0;i<40;++i) game.update(.05f,{});
    check(game.objectPosition(distant)==stopped,"The rejected worker stops short of the full Command Center");
    std::puts("PASS: emergency building evacuation, alarm job recovery and competing shelter arrivals");
}
