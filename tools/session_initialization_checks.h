// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

static void sessionInitializationChecks(swgb::Assets &assets) {
    swgb::Game game(assets);std::string error;
    swgb::Scenario scenario;
    scenario.map.width=scenario.map.height=32;
    scenario.map.tiles.resize(32*32);
    scenario.civilizations.fill(1);
    scenario.players[0].active=scenario.players[0].human=true;
    scenario.players[0].civilization=1;
    scenario.players[0].populationLimit=200;
    swgb::ScenarioTrigger timer;
    timer.enabled=true;
    swgb::ScenarioCondition elapsed;
    elapsed.type=10;elapsed.fields.assign(8,-1);elapsed.fields[7]=5;
    timer.conditions.push_back(elapsed);
    scenario.triggers.push_back(timer);
    check(game.initScenario(scenario,&error),error.c_str());
    game.update(3,{});
    check(!game.triggerFired(0),"First scenario timer is partially elapsed");
    check(game.initScenario(scenario,&error),error.c_str());
    game.update(2,{});
    check(!game.triggerFired(0),"Same-sized scenario reload discards previous elapsed trigger time");
    game.update(3,{});
    check(game.triggerFired(0),"Reloaded trigger fires after its own complete interval");
    check(game.initScenario(scenario,&error),error.c_str());
    check(!game.triggerFired(0) && game.triggerEnabled(0),
          "Same-sized scenario reload discards the previous fired flag");

    const auto named=[&](const char *name) {
        for(const auto &unit:assets.dat().civs[1].units)
            if(unit.exists && unit.name2==name)return int(unit.id);
        return -1;
    };
    const int shield=named("BLDG-SHLDGEN"),power=named("BLDG-POWERCORE");
    check(shield>=0 && power>=0,"Original shield generator and power core fixture assets");
    // The scenario manager runs after world visits, only when its float clock exceeds one.
    swgb::ScenarioTrigger delayed=timer;
    delayed.conditions.front().fields[7]=4;
    delayed.initialElapsed=-1; // Serialized value used by campaign timers.
    scenario.triggers={delayed};
    check(game.initScenario(scenario,&error),error.c_str());
    for (int step=0;step<20;++step) game.update(.25f,{});
    game.update(0.f,{});
    check(!game.triggerFired(0),"At exactly five seconds the fourth timer visit is still the latest");
    game.update(.25f,{});
    check(game.triggerFired(0),"A timer four starting at minus one fires on the fifth visit");

    auto setEnabled=[](int id,bool on) {
        swgb::ScenarioEffect effect;
        effect.type=on ? 8 : 9;
        effect.fields.resize(14,-1); effect.fields[13]=id;
        return effect;
    };
    swgb::ScenarioTrigger blank,activator;
    activator.enabled=true;
    activator.effects={setEnabled(0,true),setEnabled(2,false),setEnabled(2,true),setEnabled(1,true)};
    activator.effectOrder={3,2,1,0};
    scenario.triggers={blank,activator,blank};
    scenario.triggerOrder={2,1,0};
    check(game.initScenario(scenario,&error),error.c_str());
    game.update(1.f,{});
    check(!game.triggerFired(1),"Exactly one second does not visit the trigger manager");
    game.update(.25f,{});
    check(!game.triggerFired(0) && !game.triggerEnabled(1) && game.triggerFired(2),
          "Stored effect and trigger order allow forward activation in the same visit");
    game.update(.25f,{});
    game.update(.5f,{});
    check(!game.triggerFired(0),"A backward activation waits through an exact one-second remainder");
    game.update(.25f,{});
    check(game.triggerFired(0),"A backward activation runs on the following manager visit");

    delayed.initialElapsed=0;
    swgb::ScenarioTrigger pause,unpause;
    pause.enabled=true; pause.effects={setEnabled(0,false)};
    unpause=delayed; unpause.conditions.front().fields[7]=4;
    unpause.effects={setEnabled(0,true)};
    scenario.triggers={delayed,pause,unpause};
    scenario.triggerOrder.clear();
    check(game.initScenario(scenario,&error),error.c_str());
    game.update(3.25f,{});
    check(!game.triggerFired(0) && !game.triggerEnabled(0),"A long world visit credits three seconds");
    game.update(1.f,{});
    check(game.triggerEnabled(0) && !game.triggerFired(0),"Reactivation of an earlier record waits");
    game.update(1.f,{});
    check(game.triggerFired(0),"Disabled timers preserve elapsed seconds across reactivation");

    swgb::ScenarioTrigger looping;
    looping.enabled=looping.looping=true;
    swgb::ScenarioEffect tribute;
    tribute.type=5; tribute.fields.resize(9,-1);
    tribute.fields[1]=1; tribute.fields[2]=0; tribute.fields[7]=0; tribute.fields[8]=1;
    looping.effects={tribute};
    scenario.triggers={looping};
    check(game.initScenario(scenario,&error),error.c_str());
    const float initialFood=game.resource(1,0);
    game.update(3.25f,{});
    check(game.resource(1,0)==initialFood+1 && game.triggerEnabled(0),
          "A three-second world step visits a looping trigger once");
    scenario.triggers[0].effects.push_back(setEnabled(0,false));
    check(game.initScenario(scenario,&error),error.c_str());
    game.update(1.25f,{});
    check(!game.triggerEnabled(0),"A looping trigger can deactivate itself during its effects");

    scenario.triggers.clear();
    const auto place=[&](int unit,uint32_t id,float x,float y) {
        swgb::ScenarioUnit object;
        object.unitId=uint16_t(unit);object.spawnId=id;object.player=1;object.state=2;
        object.x=x;object.y=y;scenario.units.push_back(object);
    };
    // The trigger tests its centered tile and the west tile before placing to the north.
    place(59,1,14,16);scenario.units.back().player=0;
    place(59,2,15,16);scenario.units.back().player=0;
    scenario.nextUnitId=3;
    swgb::ScenarioTrigger create;
    create.enabled=true;
    const auto effect=[](int type,int unit,int x,int y) {
        swgb::ScenarioEffect spawn;
        spawn.type=type;
        spawn.fields.assign(16,-1);
        spawn.fields[6]=unit;
        spawn.fields[7]=1;
        spawn.fields[14]=x;
        spawn.fields[15]=y;
        return spawn;
    };
    create.effects={effect(11,307,14,15),effect(11,64,23,23),effect(25,70,14,16)};
    scenario.triggers={create};
    check(game.initScenario(scenario,&error),error.c_str());
    game.update(1.01f,{});
    check(game.physicalPositionForTesting(3)==std::array<float,2>{14.5f,14.5f},
          "Create Object tries nearby free positions in trigger order");
    check(game.physicalPositionForTesting(4)==std::array<float,2>{23.f,23.5f},
          "Create Object centers each building axis with its own collision extent");
    check(game.objectUnitId(5)<0,"Place Foundation skips a blocked tile without searching nearby");
    scenario.triggers.clear();
    scenario.units.clear();
    place(shield,1,15,15);place(power,2,18,15);place(293,3,15,18);
    scenario.nextUnitId=4;
    check(game.initScenario(scenario,&error),error.c_str());
    check(game.objectShielded(3),"The powered generator covers a worker on scenario load");
    std::swap(scenario.units[0],scenario.units[2]);
    check(game.initScenario(scenario,&error),error.c_str());
    swgb::Game fresh(assets);
    check(fresh.initScenario(scenario,&error),error.c_str());
    check(fresh.objectShielded(3) && game.objectShielded(3),
          "Equal-sized scenario reload rebuilds shield coverage after object order changes");
    const auto worker=game.spawnObjectForTesting(1,83,1,16.f,17.f);
    game.update(.75f,{});
    check(game.objectShieldPoints(worker)==0.f,"Covered workers accumulate a partial recharge period");
    game.update(.25f,{});
    check(game.objectShieldPoints(worker)==2.f,"Shield charging includes the exact one-second boundary");
    const auto hp=game.objectHitPoints(worker);
    game.damageObjectForTesting(worker,1.f);
    check(game.objectHitPoints(worker)==hp-1.f && game.objectShieldPoints(worker)==1.f,
          "The mobile minimum loses one HP while its shield absorbs the whole hit");
    game.moveObjectForTesting(worker,2.f,2.f);
    game.update(1.f,{});
    check(game.objectShieldPoints(worker)==1.f,"Shield drain waits past the exact one-second boundary");
    game.update(.075f,{});
    check(game.objectShieldPoints(worker)==0.f,"The next owner update drains a full shield step");
    game.damageObjectForTesting(worker,game.objectHitPoints(worker)-1.25f);
    game.moveObjectForTesting(worker,16.f,17.f);
    game.update(1.f,{});
    game.damageObjectForTesting(worker,1.f);
    check(game.objectHitPoints(worker)==.25f,"A shielded mobile retains fractional HP on the hit update");
    game.update(.075f,{});
    check(game.objectHitPoints(worker)<=0.f,"The next owner update retires the mobile below one HP");
    std::puts("PASS: scenario trigger elapsed/fired state and same-size shield-field session resets");
}
