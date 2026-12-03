// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

static void workerCombatRoleChecks(swgb::Assets &assets) {
    constexpr int groups[][11]={{56,83,118,120,122,123,124,156,259,579,592},
                                 {57,212,214,216,218,220,222,293,354,581,590}};
    constexpr int scouts[]{550,552,556,554,258,558,927,932};
    for (int civ=1;civ<=8;++civ) for (const auto &group:groups) for (int worker:group) {
        const int expected=&group==&groups[0] ? 83 : 293;
        for (bool campaign:{false,true}) for (int opponent:{83,109,scouts[civ-1]}) {
            const bool counter=opponent==scouts[civ-1];
            if (campaign && counter) continue;
            swgb::Scenario scene;
            scene.map.width=scene.map.height=40;
            scene.map.tiles.resize(1600);
            scene.playerSlotCount=2;
            scene.nextUnitId=100;
            scene.civilizations.fill(civ);
            for (auto &p:scene.players) {
                p.civilization=civ;
                p.active=p.human=true;
            }
            scene.players[0].diplomacy[2]=scene.players[1].diplomacy[1]=3;
            swgb::ScenarioUnit actor;
            actor.player=1;actor.state=2;actor.spawnId=1;actor.unitId=worker;actor.x=20;actor.y=20;
            scene.units={actor};
            if (campaign) {
                swgb::ScenarioEffect order;
                order.type=12;order.fields.assign(23,-1);order.fields[4]=1;order.fields[5]=100;
                order.selectedUnitIds={1};
                swgb::ScenarioTrigger trigger;
                trigger.enabled=true;trigger.effects={order};
                scene.triggers={trigger};
            }
            swgb::Game game(assets);
            std::string error;
            check(game.initScenario(scene,&error),error.c_str());
            const auto target=game.spawnObjectForTesting(civ,opponent,2,counter ? 20.7f : 23.f,20.f);
            game.setAttackModeForTesting(target,3);
            const auto &combat=assets.dat().civs[civ].units[expected];
            if (counter) {
                check(game.issueAttackForTesting(target,1),"The enemy scout attacks the worker");
                for (int tick=0;tick<150 && !game.attackTargetForTesting(1);++tick) game.update(.075f,{});
                check(game.stopUnitForTesting(target),"Stop the scout after its first hit");
            } else if (campaign) {
                game.update(1.01f,{});
            } else {
                game.setClassicHud(true);game.setKeyboardMouseControls(true);
                check(game.selectObjectForTesting(1) && game.lookAtObject(target),"Select the imported worker and locate its opponent");
                swgb::InputState click;
                check(game.objectScreenPosition(target,960,544,click.pointerX,click.pointerY),"Locate the ordinary attack target");
                click.commandPressed=true;
                int voice=-1;
                game.setUnitSoundPlayer([&](int sound,int) { voice=sound; });
                game.update(.075f,click);
                game.setUnitSoundPlayer({});
                check(voice==combat.attackSound,"The combat role supplies the attack acknowledgement");
            }
            check(game.attackTargetForTesting(1)==target && game.activeJobForTesting(1)==expected,
                  "The worker takes its own task group's original combat role and holds the enemy reference");
            const float hp=game.objectHitPoints(target);
            bool usedCombatGraphic=false;
            for (int tick=0;tick<160 && game.objectHitPoints(target)==hp;++tick) {
                game.update(.075f,{});
                usedCombatGraphic|=game.objectGraphicForTesting(1)==combat.attackGraphic;
            }
            check(usedCombatGraphic && game.objectHitPoints(target)<hp,
                  "The worker uses the combat role's attack graphic and lands a normal hit");
        }
    }
    std::puts("PASS: stock civilian combat roles for ordinary and campaign attacks and scout counters across eight civilizations");
}

static void unarmedAttackOrderChecks(swgb::Assets &assets) {
    for (int civ=1;civ<=8;++civ) for (int unit:{548,1581,1368}) {
        if (unit==1368 && civ!=5) continue;
        swgb::Scenario scene;scene.map.width=scene.map.height=40;scene.map.tiles.resize(1600);
        scene.playerSlotCount=2;scene.nextUnitId=100;scene.civilizations.fill(civ);
        for (auto &p:scene.players) {p.civilization=civ;p.human=true;}
        scene.players[0].active=scene.players[1].active=true;
        scene.players[0].diplomacy[2]=scene.players[1].diplomacy[1]=3;
        swgb::ScenarioEffect order;order.type=12;order.fields.assign(23,-1);order.fields[4]=1;
        order.fields[5]=101;order.selectedUnitIds={100};
        swgb::ScenarioTrigger trigger;trigger.enabled=true;trigger.effects={order};scene.triggers={trigger};
        swgb::Game game(assets);std::string error;check(game.initScenario(scene,&error),error.c_str());
        const auto actor=game.spawnObjectForTesting(civ,unit,1,18,20);
        const auto target=game.spawnObjectForTesting(civ,83,2,18.2f,20);
        check(actor==100 && target==101,"Spawn the two actors addressed by the scenario");
        const auto health=game.objectHitPoints(target);
        for (int tick=0;tick<240;++tick) game.update(.075f,{});
        check(game.attackTargetForTesting(actor)==target && game.objectHitPoints(target)==health,
              "An unarmed attacker holds its visible target at contact without dealing damage");
        const auto start=game.objectPosition(actor);
        check(game.moveObjectForTesting(target,21,20),"Move the worker beyond contact");
        for (int tick=0;tick<110;++tick) game.update(.075f,{});
        check(game.objectPosition(actor)[0]>start[0]+1 && game.attackTargetForTesting(actor)==target &&
              game.objectHitPoints(target)==health,"An unarmed attacker pursues the departing worker without striking it");
        check(game.stopUnitForTesting(actor) && !game.attackTargetForTesting(actor),"Stop releases the unarmed attack");
        game.setClassicHud(true);game.setKeyboardMouseControls(true);
        check(game.moveObjectForTesting(target,24,20) && game.selectObjectForTesting(actor) && game.lookAtObject(target),
              "Select the unarmed actor and locate its opponent");
        swgb::InputState click;
        check(game.objectScreenPosition(target,960,544,click.pointerX,click.pointerY),"Locate the hostile worker");
        click.commandPressed=true;
        game.update(.075f,click);
        check(game.attackTargetForTesting(actor)==target,"Right-clicking the worker also installs an unarmed attack");
    }
}
static void scenarioTaskChecks(swgb::Assets &assets) {
    workerCombatRoleChecks(assets);
    unarmedAttackOrderChecks(assets);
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
        game.update(1.01f,{});
        game.update(.075f,{}); // The next owner visit starts the assigned work.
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
