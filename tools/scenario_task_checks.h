// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

static void scenarioTaskChecks(swgb::Assets &assets) {
    constexpr int troops[]{448,452,460,454,315,462,1556,1560};
    struct Site { int id, owner, roleA, roleB; };
    constexpr Site sites[]{
        {50,2,259,214},{45,2,118,212},{69,0,56,57},{349,0,123,218},{199,2,156,222},
        {59,0,120,354},{66,0,579,581},{102,0,124,220},{48,0,122,216},{594,2,592,590},
        {83,1,-1,-1},{109,1,-1,-1}
    };
    for (int civ=1;civ<=8;++civ) for (const Site &site:sites) {
        swgb::Scenario scene;scene.map.width=scene.map.height=40;scene.map.tiles.resize(1600);
        scene.playerSlotCount=2;scene.nextUnitId=100;
        for (auto &p:scene.players) {p.civilization=civ;p.human=true;}
        scene.players[0].active=scene.players[1].active=true;
        scene.players[0].diplomacy[2]=scene.players[1].diplomacy[1]=3;
        scene.civilizations.fill(civ);
        const bool military=site.roleA<0;
        swgb::ScenarioUnit actor;actor.player=2;actor.state=2;actor.x=18.5f;actor.y=20.5f;
        actor.unitId=military?troops[civ-1]:83;actor.spawnId=1;scene.units.push_back(actor);
        actor.unitId=military?troops[civ-1]:293;actor.spawnId=2;actor.y=19.5f;scene.units.push_back(actor);
        swgb::ScenarioEffect order;order.type=12;order.fields.assign(23,-1);order.fields[4]=2;
        order.fields[5]=100;order.selectedUnitIds={1,2};
        swgb::ScenarioTrigger trigger;trigger.enabled=true;trigger.effects={order};
        scene.triggers={trigger};
        swgb::Game game(assets);std::string error;check(game.initScenario(scene,&error),error.c_str());
        auto target=site.id==45 ? game.spawnFoundationForTesting(civ,45,2,22,22,{}) :
            game.spawnObjectForTesting(site.owner?civ:0,site.id,site.owner,22,22);
        check(target==100,"The scenario order names the spawned target");
        if(site.id==199) check(game.damageObjectForTesting(target,20),"Damage the authored repair target");
        if(site.id==50) game.setObjectResourceForTesting(target,30);
        game.update(.075f,{});
        if(military) {
            check(game.attackTargetForTesting(1)==target && game.attackTargetForTesting(2)==target,
                  "Both campaign troopers attack the named hostile object");
        } else {
            check(game.activeJobForTesting(1)==site.roleA && game.activeJobForTesting(2)==site.roleB,
                  "Both campaign workers take the original role for the named object");
            if(site.id==199)check(game.repairTargetForTesting(1)==target,"Campaign repair keeps the damaged unit as its target");
            if(site.id!=199 && site.id!=45)check(game.aiGatherTargetForTesting(1)==target,"Campaign gather keeps the resource as its target");
        }
    }
    for (int civ=1;civ<=8;++civ) for (int stance:{0,1,3}) {
        swgb::Scenario scene;scene.map.width=scene.map.height=40;scene.map.tiles.resize(1600);
        scene.playerSlotCount=2;scene.nextUnitId=10;scene.civilizations.fill(civ);
        for (auto &p:scene.players) {p.civilization=civ;p.human=true;}
        scene.players[0].active=scene.players[1].active=true;
        scene.players[0].diplomacy[2]=scene.players[1].diplomacy[1]=stance;
        swgb::ScenarioUnit actor;actor.player=1;actor.state=2;actor.unitId=troops[civ-1];
        actor.spawnId=1;actor.x=18;actor.y=20;scene.units.push_back(actor);
        actor.spawnId=2;actor.unitId=83;actor.player=2;actor.x=20;scene.units.push_back(actor);
        swgb::ScenarioEffect order;order.type=12;order.fields.assign(23,-1);order.fields[4]=1;
        order.fields[5]=2;order.selectedUnitIds={1};
        swgb::ScenarioTrigger trigger;trigger.enabled=true;trigger.effects={order};
        swgb::ScenarioCondition timer;timer.type=10;timer.fields.assign(8,-1);timer.fields[7]=2;
        trigger.conditions={timer};scene.triggers={trigger};
        swgb::Game game(assets);std::string error;check(game.initScenario(scene,&error),error.c_str());
        const float initial=game.objectHitPoints(2);const auto start=game.objectPosition(1);
        for(int tick=0;tick<18;++tick)game.update(.075f,{});
        if(stance==1)check(!game.attackTargetForTesting(1) && game.objectHitPoints(2)==initial,
                           "A neutral worker in sight survives before the authored order");
        for(int tick=0;tick<70;++tick)game.update(.075f,{});
        if(stance==0)check(game.objectHitPoints(2)==initial && game.objectPosition(1)!=start,
                           "The trooper approaches a friendly worker without hurting it");
        else check(game.objectHitPoints(2)<initial,"An explicit task can damage the neutral or enemy worker");
    }
    std::puts("PASS: campaign Task Object dispatches ten worker roles and attacks workers and buildings across eight civilizations");
}
