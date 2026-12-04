// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
static void workerAlarmOrderChecks(swgb::Assets &assets){
 for (bool lastSlot : {false,true}) for (int civ=1;civ<=8;++civ)
     for (bool removed : {false,true}) for (int nearer : {-1,0,1}){
    swgb::Scenario scene;scene.map.width=scene.map.height=120;scene.map.tiles.resize(120*120);
    scene.nextUnitId=100;scene.enabledPlayerCount=scene.playerSlotCount=1;
    scene.civilizations[0]=scene.players[0].civilization=civ;
    scene.players[0].active=scene.players[0].human=true;
    const auto put=[&](int id,int master,float x,float y) {
        swgb::ScenarioUnit unit;unit.spawnId=id;unit.unitId=master;unit.player=1;unit.state=2;
        unit.x=x;unit.y=y;scene.units.push_back(unit);
    };
    put(1,109,42.5f,83.5f);
    put(2,448,40.5f,85.5f);
    if (lastSlot) {
        const int capacity=assets.dat().civs[civ].units[109].garrisonCapacity;
        for (int i=1;i<capacity;++i) {
            put(10+i,448,42.5f,83.5f);
            scene.units.back().garrisonedInId=1;
        }
        put(3,83,38.5f+(nearer==-1),83.5f);put(4,83,46.5f-(nearer==1),83.5f);
    } else {
        put(3,83,42.5f,93.5f);
        put(4,109,38.5f+(nearer==-1),93.5f);put(5,109,46.5f-(nearer==1),93.5f);
    }
    if (removed) {
        // Retirement moves the tail worker or Command Center into the soldier’s slot.
        swgb::ScenarioTrigger trigger;trigger.enabled=true;
        swgb::ScenarioEffect effect;effect.type=15;effect.fields.assign(23,-1);effect.fields[4]=1;
        effect.selectedUnitIds={2};trigger.effects.push_back(effect);scene.triggers.push_back(trigger);scene.triggerOrder={0};
    }
    swgb::Game game(assets);
    std::string error;
    check(game.initScenario(scene,&error),"Initialize the town bell comparison");
    for(int t=0;t<20;++t)game.update(.075f,{});
    check(game.objectRegisteredForTesting(2)!=removed,"The soldier has the expected owner-list membership");
    game.setKeyboardMouseControls(true);game.setClassicHud(true);
    check(game.selectObjectForTesting(1),"Select the Command Center to sound the alarm");
    swgb::InputState click;
    click.pointerX=click.boxStartX=108*1.2f;click.pointerY=click.boxStartY=340+146*1.2f;
    click.pointerPressed=click.pointerHeld=true;game.update(0,click);
    click.pointerPressed=click.pointerHeld=false;click.selectPressed=true;game.update(0,click);
    for(int t=0;t<200 && game.garrisonContainerForTesting(3)<0 &&
        (!lastSlot || game.garrisonContainerForTesting(4)<0);++t) game.update(.075f,{});
    const bool chooseRight=nearer==1 || (!nearer && removed);
    const int chosen=lastSlot ? (game.garrisonContainerForTesting(3)==1 ? 3 :
        game.garrisonContainerForTesting(4)==1 ? 4 : -1) : game.garrisonContainerForTesting(3);
    const int expected=lastSlot ? (chooseRight ? 4 : 3) : (chooseRight ? 5 : 4);
    check(chosen==expected,"A worker boards the nearest shelter, breaking a distance tie in owner-list order");

 }
    std::puts("PASS: Command Center alarm assigns the nearest worker and shelter in current owner-list order");
}
