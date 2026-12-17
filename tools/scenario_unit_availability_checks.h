// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
static void scenarioUnitAvailabilityChecks(swgb::Assets &assets) {
    swgb::Scenario scene;
    scene.version="1.21";
    scene.map.width=scene.map.height=40;scene.map.tiles.resize(1600);
    scene.playerSlotCount=2;scene.civilizations.fill(1);
    for (int p=1;p<=2;++p) {
        auto &owner=scene.players[p-1];
        owner.active=true;owner.human=p==1;owner.civilization=1;owner.populationLimit=25;
        owner.disabledTechnologies={-1};
        for (int id:{70,83}) owner.disabledUnits.push_back(id);
        swgb::ScenarioUnit center;
        center.spawnId=p*10;center.unitId=109;center.player=p;center.state=2;
        center.x=10*p;center.y=16;scene.units.push_back(center);
        auto worker=center;worker.spawnId++;worker.unitId=83;worker.y+=5;scene.units.push_back(worker);
    }
    scene.nextUnitId=30;
    auto effect=[](int type,int master,int decoy) {
        swgb::ScenarioEffect e;e.type=type;e.fields.assign(23,-1);
        e.fields[6]=master;e.fields[7]=1;e.fields[9]=decoy;
        return e;
    };
    auto stage=[&](int seconds,std::vector<swgb::ScenarioEffect> effects) {
        swgb::ScenarioCondition timer;timer.type=10;timer.fields.assign(16,-1);timer.fields[7]=seconds;
        swgb::ScenarioTrigger trigger;trigger.enabled=true;trigger.conditions={timer};trigger.effects=effects;
        scene.triggers.push_back(trigger);
    };
    stage(1,{effect(34,70,83)});
    stage(3,{effect(35,70,83),effect(34,83,70)});
    stage(5,{effect(34,70,-1)});
    swgb::Game game(assets);std::string error;
    check(game.initScenario(scene,&error),error.c_str());
    auto offered=[&](int player,int unit) {
        const auto menu=unit!=83 ? game.buildingOptionIds(player*10+1) : game.productionOptionIds(player*10);
        return std::find(menu.begin(),menu.end(),unit)!=menu.end();
    };
    {
        auto rebuild=scene;
        rebuild.triggers.clear();
        rebuild.units.erase(rebuild.units.begin());
        check(game.initScenario(rebuild,&error),error.c_str());
        check(offered(1,621) && !offered(2,621),
              "A worker can replace a missing Command Center before Tech Level 3");
        auto foundation=scene.units.front();
        foundation.unitId=621;
        foundation.state=0;
        rebuild.units.push_back(foundation);
        check(game.initScenario(rebuild,&error),error.c_str());
        check(!offered(1,621),"An existing Command Center foundation consumes the replacement slot");
        rebuild.units.pop_back();
        rebuild.players[0].disabledUnits.push_back(621);
        check(game.initScenario(rebuild,&error),error.c_str());
        check(!offered(1,621),"An authored construction ban still prevents replacement");
        check(game.initScenario(scene,&error),error.c_str());
    }
    auto visit=[&](int index){
        for(int tick=0;tick<5 && !game.triggerFired(index);++tick)game.update(1.05f,{});
        check(game.triggerFired(index),"Run the authored availability effect");
    };
    check(!game.technologyResearched(1,0) && !offered(1,70) && !offered(1,83),
          "Both units start locked without the ordinary Tech Level 1 enable");
    visit(0);
    check(offered(1,70) && !offered(1,83) && !offered(2,70),
          "Enable Unit opens the named player's shelter button from field 6");
    visit(1);
    check(!offered(1,70) && offered(1,83) && !offered(2,83),
          "Disable Unit relocks the shelter while the worker's training button opens");
    check(game.researchTechnology(1,0) && !offered(1,70) && offered(1,83),
          "An ordinary technology enable cannot bypass the authored lock");
    visit(2);
    check(offered(1,70),"Another Enable Unit clears the shelter lock");

    auto &data=const_cast<swgb::dat::DatFile &>(assets.dat());
    auto &commands=data.effects[size_t(data.techs[1].effectId)].commands;
    struct Restore {decltype(commands) field;std::vector<swgb::dat::EffectCommand> old;
        ~Restore(){field=std::move(old);} } restore{commands,commands};
    swgb::dat::EffectCommand disable;disable.type=2;disable.a=70;disable.b=0;
    commands={disable};
    check(game.researchTechnology(1,1) && !offered(1,70) && offered(1,83),
          "A later technology can disable a previously unlocked master");
}
