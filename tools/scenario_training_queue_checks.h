// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
static void scenarioTrainingQueueChecks(swgb::Assets &assets) {
    swgb::Scenario scenario;
    scenario.map.width=scenario.map.height=40;
    scenario.map.tiles.resize(1600);
    scenario.playerSlotCount=2;
    scenario.civilizations.fill(1);
    for (auto &p:scenario.players) {p.civilization=1;p.populationLimit=1;}
    scenario.players[0].active=scenario.players[0].human=scenario.players[1].active=true;
    for (int i=0;i<3;++i) {
        swgb::ScenarioUnit center;
        center.spawnId=10+i;center.unitId=109;center.player=i==2?2:1;
        center.state=2;center.x=8+10*i;center.y=14;
        scenario.units.push_back(center);
    }
    scenario.nextUnitId=50;
    for (int player:{0,1,2,-1,3}) {
        swgb::ScenarioCondition pressure;
        pressure.type=23;pressure.fields.assign(16,-1);pressure.fields[5]=player;
        swgb::ScenarioTrigger trigger;
        trigger.enabled=true;trigger.conditions={pressure};
        scenario.triggers.push_back(trigger);
    }
    auto later=scenario.triggers[1];
    swgb::ScenarioCondition timer;
    timer.type=10;timer.fields.assign(16,-1);timer.fields[7]=5;
    later.conditions.push_back(timer);scenario.triggers.push_back(later);
    swgb::Game game(assets);std::string error;
    check(game.initScenario(scenario,&error),error.c_str());
    game.setClassicHud(true);
    game.setResourceForTesting(1,0,500);
    auto recruit=[&](uint32_t id) {
        check(game.selectObjectForTesting(id),"Select a Command Center to recruit a worker");
        const int slot=assets.dat().civs[1].units[83].buttonId-1;
        swgb::InputState click;
        click.screenW=800;click.screenH=600;
        click.pointerX=click.boxStartX=26+41*(slot%4);
        click.pointerY=click.boxStartY=453+41*(slot/4);
        click.pointerPressed=click.pointerHeld=true;game.update(0,click);
        click.pointerPressed=click.pointerHeld=false;click.selectPressed=true;game.update(0,click);
    };
    int warnings=0;
    game.setInterfaceSoundPlayer([&](int id){if(id==50354)++warnings;});
    recruit(10);recruit(11);
    check(warnings==1 && game.statusMessageForTesting()==assets.localizedString(3076),
          "The hard cap has its own warning and the original housing sound");
    check(game.resource(1,0)==400 && game.resource(1,80)==2 && game.resource(1,81)==1,
          "Two paid HUD orders compete for one reserved slot");
    const float blocked=game.productionRemainingForTesting(11);
    game.update(1.05f,{});
    check(game.triggerFired(0) && game.triggerFired(1) && game.triggerFired(2) &&
          !game.triggerEnabled(3) && !game.triggerEnabled(4) &&
          game.productionRemainingForTesting(11)==blocked,
          "The local blocked head holds its full time and signals every valid trigger player");
    check(game.cancelProductionForTesting(10) && game.resource(1,81)==0 &&
          game.resource(1,0)==450,"Canceling an active worker releases its reservation and payment");
    game.update(.075f,{});
    check(game.resource(1,81)==1 && game.productionRemainingForTesting(11)<blocked,
          "The waiting Command Center starts once a reserved slot is freed");

    check(game.spawnObjectForTesting(1,83,1,25,24),"Fill the last slot after training starts");
    for (int tick=0;tick<450 && game.resource(1,80)>0;++tick) game.update(.075f,{});
    check(game.resource(1,11)==2 && game.resource(1,80)==0 && game.resource(1,81)==0 && !game.triggerFired(5),
          "The already admitted worker finishes above the cap");

    scenario.players[0].populationLimit=25;
    check(game.initScenario(scenario,&error),error.c_str());
    game.setClassicHud(true);game.setResourceForTesting(1,0,500);warnings=0;
    const int housing=int(game.populationCapacityForTesting(1));
    check(housing>0 && housing<25,"Two Command Centers provide less housing than the hard cap");
    for (int i=0;i<housing;++i)
        check(game.spawnObjectForTesting(1,83,1,7+i,26),"Fill the Command Centers' housing");
    recruit(10);
    check(game.statusMessageForTesting()==assets.localizedString(3075),"Housing uses its own warning");
    recruit(11);
    check(warnings==1 && game.cancelProductionForTesting(10),"Two blocked centers warn once");
    game.update(1.05f,{});
    check(game.triggerFired(1) && game.cancelProductionForTesting(11),
          "The local trigger stays true until the last blocked order clears");
    for (int tick=0;tick<6;++tick) game.update(1.05f,{});
    check(!game.triggerFired(5) && game.resource(1,0)==500,
          "Canceling the last blocked unit clears the warning and restores the payment");

    scenario.players[0].populationLimit=0;
    check(game.initScenario(scenario,&error),error.c_str());
    game.setLocalPlayerForTesting(2);
    check(game.queueUnitForTesting(10,83),"Queue a worker at a remote human center");
    game.update(1.05f,{});game.update(1.05f,{});
    check(!game.triggerFired(1) && game.productionQueueSizeForTesting(10)==1,
          "A remote human's blocked queue leaves the local resource panel clear");
    game.setLocalPlayerForTesting(1);game.update(1.05f,{});
    check(game.triggerFired(1),"Changing the viewed player restores that player's queue warning");

    scenario.players[1].populationLimit=0;
    check(game.initScenario(scenario,&error),error.c_str());
    game.setLocalPlayerForTesting(2);game.setClassicHud(true);
    game.setResourceForTesting(2,0,500);
    check(game.setBuildingFrozenForTesting(12,true),"Hold the computer producer before its first visit");
    recruit(12);recruit(12);
    check(game.resource(2,0)==400 && game.resource(2,80)==2,"The computer center received two paid orders");
    check(game.setBuildingFrozenForTesting(12,false),"Release the computer producer");
    game.update(.075f,{});
    check(game.productionQueueSizeForTesting(12)==0 && game.resource(2,0)==500 &&
          game.resource(2,80)==0 && game.resource(2,81)==0,
          "The blocked computer producer refunds every waiting worker");

    // Tutorial 6 uses a wildcard research restriction for an allied owner.
    // Creating its Troop Center must respect the restriction. The military
    // objective still counts matching troops acquired through other means.
    swgb::Scenario allied;
    allied.map.width=allied.map.height=40;
    allied.map.tiles.resize(1600);
    allied.playerSlotCount=3;
    allied.civilizations.fill(6);
    for(int i=0;i<3;++i) {
        auto &owner=allied.players[i];
        owner.civilization=6;
        owner.active=owner.human=true;
        owner.populationLimit=45;
    }
    allied.players[2].startingAge=2;
    swgb::ScenarioTrigger create;
    create.enabled=true;
    swgb::ScenarioEffect center;
    center.type=11; center.fields.assign(23,-1);
    center.fields[6]=87; center.fields[7]=3;
    center.fields[14]=center.fields[15]=12;
    create.effects={center};
    swgb::ScenarioCondition troops;
    troops.type=3; troops.fields.assign(16,-1);
    troops.fields[0]=4; troops.fields[5]=3; troops.fields[14]=4;
    swgb::ScenarioTrigger ready;
    ready.enabled=true; ready.conditions={troops};
    allied.triggers={create,ready}; allied.triggerOrder={0,1};
    allied.nextUnitId=1;
    for(bool restricted:{true,false}) {
        if(restricted) allied.players[2].disabledTechnologies={-1};
        else allied.players[2].disabledTechnologies.clear();
        check(game.initScenario(allied,&error),error.c_str());
        game.update(1.05f,{});
        check(game.objectCountForTesting(3,87)==1 &&
              game.technologyResearched(3,31) == !restricted &&
              game.unitAvailableForTesting(3,286) == !restricted,
              "Scripted Troop Center grants training only when its owner can research it");
        for(int i=0;i<3;++i)game.spawnObjectForTesting(6,462,3,20+i,20);
        game.spawnObjectForTesting(6,462,1,34,32);
        game.spawnObjectForTesting(6,83,3,20,22);
        game.update(1.05f,{});
        check(!game.triggerFired(1),"Other owners and civilians cannot complete the allied force");
        game.spawnObjectForTesting(6,424,3,23,20);
        game.update(1.05f,{});
        check(game.triggerFired(1),"A fourth allied military unit releases the objective");
    }
}
