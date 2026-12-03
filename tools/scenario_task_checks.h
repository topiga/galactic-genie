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
            // The scout needs a tile of clearance between footprints to fire the provoking shot.
            const auto target=game.spawnObjectForTesting(civ,opponent,2,counter ? 22.f : 23.f,20.f);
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
static void lavaAttackChecks(swgb::Assets &assets) {
    for (int civ=1;civ<=8;++civ) for (int owner:{0,1}) {
        swgb::Scenario scene;scene.map.width=scene.map.height=40;scene.map.tiles.resize(1600);
        scene.playerSlotCount=2;scene.nextUnitId=100;scene.civilizations.fill(civ);
        for (auto &p:scene.players) {p.civilization=civ;p.human=true;}
        scene.players[0].active=scene.players[1].active=true;
        scene.players[0].diplomacy[2]=scene.players[1].diplomacy[1]=3;
        swgb::ScenarioEffect order;order.type=12;order.fields.assign(23,-1);
        order.fields[4]=1;order.fields[5]=102;order.selectedUnitIds={100};
        swgb::ScenarioTrigger trigger;trigger.enabled=true;trigger.effects={order};
        if (owner) scene.triggers={trigger};
        swgb::Game game(assets);std::string error;check(game.initScenario(scene,&error),error.c_str());
        const auto lava=game.spawnObjectForTesting(owner?civ:0,696,owner,20,20);
        const auto enemy=game.spawnObjectForTesting(civ,109,2,20.2f,20);
        game.setAttackModeForTesting(lava,3);
        if (owner) {
            const auto friendly=game.spawnObjectForTesting(civ,83,1,20.2f,20);
            const float hp=game.objectHitPoints(friendly);
            check(lava==100 && friendly==102 && game.issueGroupAttackForTesting({lava},enemy),
                  "Start the lava attack before the scenario redirects it");
            for (int t=0;t<27 && game.attackTargetForTesting(lava)!=friendly;++t) game.update(.075f,{});
            check(game.attackTargetForTesting(lava)==friendly,"An explicit friendly object replaces the lava's attack");
            game.update(.075f,{});
            check(!game.attackTargetForTesting(lava) && game.objectHitPoints(friendly)==hp,
                  "The next actor update releases the friendly target unharmed");
        } else {
            const float start=game.objectHitPoints(enemy);
            check(game.issueGroupAttackForTesting({lava},enemy),"Direct the Gaia hazard at the nearby Command Center");
            for (int tick=1;tick<=55;++tick) {
                game.update(.075f,{});
                check(game.objectHitPoints(enemy)==start-21*(1+(tick-1)/27),
                      "The hazard strikes on updates 1, 28 and 55 using the task's attack sprite");
                if (tick==1) check(game.objectGraphicForTesting(lava)==10233,"The hazard displays its authored attack sprite");
            }
        }
    }
}

static void wildlifeAttackCycleChecks(swgb::Assets &assets) {
    struct Trial { int unit, sprite, damage, hits[3]; };
    // First three contacts from the original owner updates at 75 ms.
    const Trial trials[]={
        {126,71,1,{7,29,58}},
        {812,85,1,{6,32,57}},
        {822,32,4,{8,33,58}},
        {998,66,1,{9,32,62}},
        {1033,13,1,{9,32,62}},
        {1129,52,1,{8,33,58}},
        {1197,37,1,{11,29,56}},
        {1249,18,4,{8,29,57}},
        {1250,42,1,{7,32,57}},
        {1251,90,1,{6,29,56}},
        {1252,95,1,{7,32,57}},
        {1364,76,8,{7,30,58}},
        {1459,71,1,{7,29,58}},
        {1461,71,1,{7,29,58}},
        {1463,71,1,{7,29,58}},
        {1465,71,1,{6,28,57}},
        {1467,71,1,{7,29,58}}
    };
    for (const auto &trial:trials) {
        swgb::Scenario scene;scene.map.width=scene.map.height=40;scene.map.tiles.resize(1600);
        scene.playerSlotCount=1;scene.nextUnitId=100;scene.players[0].active=scene.players[0].human=true;
        scene.players[0].civilization=1;scene.civilizations.fill(1);
        swgb::Game game(assets);std::string error;check(game.initScenario(scene,&error),error.c_str());
        const auto animal=game.spawnObjectForTesting(0,trial.unit,0,20,20);
        const auto center=game.spawnObjectForTesting(1,109,1,20.2f,20);
        float hp=game.objectHitPoints(center);
        check(game.issueGroupAttackForTesting({animal},center),"Direct the wild animal at the Command Center");
        for (int tick=1;tick<=trial.hits[2];++tick) {
            game.update(.075f,{});
            if (std::find(std::begin(trial.hits),std::end(trial.hits),tick)!=std::end(trial.hits)) {
                hp-=trial.damage;
                check(game.objectGraphicForTesting(animal)==trial.sprite,"The animal uses the original strike sprite");
            }
            check(game.objectHitPoints(center)==hp,"The animal strikes on the original updates across reloads");
        }
    }
    for (bool replace:{false,true}) {
        swgb::Scenario scene;scene.map.width=scene.map.height=40;scene.map.tiles.resize(1600);
        scene.playerSlotCount=1;scene.nextUnitId=100;scene.players[0].active=scene.players[0].human=true;
        scene.players[0].civilization=1;scene.civilizations.fill(1);
        swgb::Game game(assets);std::string error;check(game.initScenario(scene,&error),error.c_str());
        const auto animal=game.spawnObjectForTesting(0,1459,0,20,20);
        const auto center=game.spawnObjectForTesting(1,109,1,20.2f,20);
        const auto second=game.spawnObjectForTesting(1,109,1,20.25f,20);
        const float initial=game.objectHitPoints(center);
        check(game.issueGroupAttackForTesting({animal},center),"Start the Acklay's wind-up");
        for (int tick=1;tick<=30;++tick) {
            if (tick==4) {
                if (replace) check(game.issueGroupAttackForTesting({animal},second),"Replace the pending Acklay attack");
                else check(game.moveObjectForTesting(center,26.2f,20),"Move the original target away during wind-up");
            }
            game.update(.075f,{});
            check(game.objectHitPoints(center)==initial-(!replace && tick>=7) &&
                  game.objectHitPoints(second)==initial-(replace && tick>=29),
                  "A departing target takes the committed hit; a replacement waits for the next reloaded swing");
        }
    }
}

static void civilizationMeleeCycleChecks(swgb::Assets &assets) {
    struct Trial { int civ, unit, firstHit, secondHit, damage; float facing; };
    constexpr float south=4.712389f, diagonal=.7853982f;
    const Trial trials[]={
        {1,44,13,39,8,south}, {2,683,9,69,150,south}, {3,346,9,33,10,south},
        {4,900,5,21,5,diagonal}, {5,542,2,30,1,south}, {6,83,7,29,3,south},
        {7,680,7,29,3,south}, {8,1239,3,0,522,south}
    };
    for (const auto &trial:trials) {
        swgb::Scenario scene;scene.map.width=scene.map.height=40;scene.map.tiles.resize(1600);
        scene.playerSlotCount=2;scene.nextUnitId=100;scene.civilizations.fill(trial.civ);
        for (auto &p:scene.players) {p.civilization=trial.civ;p.human=true;}
        scene.players[0].active=scene.players[1].active=true;
        scene.players[0].diplomacy[2]=scene.players[1].diplomacy[1]=3;
        swgb::ScenarioUnit actor;actor.unitId=trial.unit;actor.player=1;actor.spawnId=1;
        actor.state=2;actor.x=20;actor.y=20;actor.rotation=trial.facing;scene.units={actor};
        swgb::Game game(assets);std::string error;check(game.initScenario(scene,&error),error.c_str());
        const auto center=game.spawnObjectForTesting(trial.civ,109,2,20,19.8f);
        const float initial=game.objectHitPoints(center);
        check(game.issueGroupAttackForTesting({1},center),"Direct the melee unit at the nearby Command Center");
        for (int tick=1;tick<=std::max(trial.firstHit,trial.secondHit)+2;++tick) {
            game.update(.075f,{});
            const int hits=(tick>=trial.firstHit)+(trial.secondHit && tick>=trial.secondHit);
            check(game.objectHitPoints(center)==initial-hits*trial.damage,
                  "Facing, wind-up and successive melee strikes match the original owner updates");
        }
    }
}

static void rangedEntryChecks(swgb::Assets &assets) {
    struct Trial {
        int unit; float facing; std::vector<int> shots;
        float dt=.075f; int civ=1; int walkingUpdates=0; uint32_t seed=0;
    };
    for (const Trial &trial : {
            Trial{32,4.712389f,{2,29}}, Trial{522,4.712389f,{2,56}}, Trial{888,0.f,{2,41}},
            Trial{883,4.712389f,{9,36}}, Trial{1317,4.712389f,{27,115},.04f},
            Trial{560,4.712389f,{6,20},.125f}, Trial{641,4.712389f,{2,96},.075f,7},
            Trial{546,4.712389f,{2,28,55,83,109}},
            Trial{546,4.712389f,{2,29,55,83,109},.075f,1,4,30000},
            Trial{546,4.712389f,{2,28,55,83,109},.075f,1,4,1}}) {
        swgb::Scenario scene;scene.map.width=scene.map.height=40;scene.map.tiles.resize(1600);
        scene.playerSlotCount=2;scene.nextUnitId=100;scene.civilizations.fill(trial.civ);
        for (auto &p:scene.players) {p.civilization=trial.civ;p.human=true;}
        scene.players[0].active=scene.players[1].active=true;
        scene.players[0].diplomacy[2]=scene.players[1].diplomacy[1]=3;
        swgb::ScenarioUnit unit;unit.unitId=trial.unit;unit.player=1;unit.spawnId=1;
        unit.state=2;unit.x=20;unit.y=20;unit.rotation=trial.facing;scene.units={unit};
        swgb::Game game(assets);std::string error;check(game.initScenario(scene,&error),error.c_str());
        const auto center=game.spawnObjectForTesting(trial.civ,109,2,20,16);
        if (trial.walkingUpdates) {
            game.setAttackModeForTesting(1,3);
            game.setAttackModeForTesting(center,3);
            check(game.issuePointMoveForTesting(1,20,15),"Start the flight before replacing its order");
            for (int step=0;step<trial.walkingUpdates;++step) game.update(trial.dt,{});
        }
        check(game.issueGroupAttackForTesting({1},center),"Direct the ranged unit at the Command Center");
        if (trial.walkingUpdates) game.seedLegacyRandomForTesting(trial.seed);
        size_t shots=0;
        for (int tick=1;tick<=trial.shots.back()+1;++tick) {
            game.update(trial.dt,{});
            if (shots<trial.shots.size() && tick==trial.shots[shots]) ++shots;
            check(game.projectilesLaunchedForTesting()==shots,"Release on each original firing update");
        }
    }
}

static void scenarioTaskChecks(swgb::Assets &assets) {
    workerCombatRoleChecks(assets);
    unarmedAttackOrderChecks(assets);
    lavaAttackChecks(assets);
    wildlifeAttackCycleChecks(assets);
    civilizationMeleeCycleChecks(assets);
    rangedEntryChecks(assets);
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
        if (stance==1) {
            game.setClassicHud(true);game.setKeyboardMouseControls(true);
            swgb::InputState click;
            check(game.selectObjectForTesting(1) && game.lookAtObject(2) &&
                  game.objectScreenPosition(2,960,544,click.pointerX,click.pointerY),"Locate the neutral worker");
            click.commandPressed=true;game.update(.075f,click);
            check(game.attackTargetForTesting(1)==2,"A player can explicitly attack a visible neutral worker");
        }
        for(int tick=0;tick<70;++tick)game.update(.075f,{});
        if(stance==0)check(game.objectHitPoints(2)==initial && game.objectPosition(1)!=start,
                           "The trooper approaches a friendly worker without hurting it");
        else check(game.objectHitPoints(2)<initial,"An explicit task can damage the neutral or enemy worker");
    }
    std::puts("PASS: campaign Task Object dispatches ten worker roles and attacks workers and buildings across eight civilizations");
}
