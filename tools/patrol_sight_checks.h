// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

static void patrolSightChecks(swgb::Assets &assets) {
    constexpr int mapSize=64;
    const int infantry[]={307,238,282,280,309,286,1548,1552};
    const int scouts[]={550,552,556,554,258,558,927,932};
    const int strikeMechs[]={485,489,495,493,246,497,911,915};
    enum Trial { Move, Patrol, DelayedContact, PassivePatrol, LostContact, Replacement, BelowMinimum };
    for (int civ=1;civ<=8;++civ) for (int unit:{infantry[civ-1],scouts[civ-1],strikeMechs[civ-1]}) {
        for (const Trial trial:{Move,Patrol,DelayedContact,PassivePatrol,LostContact,Replacement,BelowMinimum}) {
            const bool patrol=trial!=Move;
            const bool engages=patrol && trial!=PassivePatrol && trial!=BelowMinimum;
            const bool losesSight=trial==LostContact || trial==Replacement;
            swgb::Scenario scenario;
            scenario.map.width=scenario.map.height=mapSize;
            scenario.map.tiles.resize(mapSize*mapSize);
            scenario.civilizations.fill(civ);
            scenario.playerSlotCount=2;
            scenario.nextUnitId=1;
            for (int p=0;p<2;++p) {
                scenario.players[p].active=scenario.players[p].human=true;
                scenario.players[p].civilization=civ;
                scenario.players[p].diplomacy[2-p]=3;
            }
            swgb::Game game(assets);
            std::string error;
            check(game.initScenario(scenario,&error),error.c_str());
            const auto actor=game.spawnObjectForTesting(civ,unit,1,20.5f,20.5f);
            const float minimum=game.minimumRangeForTesting(actor);
            if (trial==BelowMinimum && minimum<=0.f) continue;
            const bool startsOutOfSight=trial==DelayedContact || losesSight || trial==BelowMinimum;
            // This encounter isolates the sight scan and patrol resumption. Keep
            // the enemy's lane outside the actor's minimum firing distance.
            const float contactY=21.5f+minimum;
            const auto foe=game.spawnObjectForTesting(civ,infantry[civ-1],2,
                startsOutOfSight ? 58.f : 23.5f, startsOutOfSight ? 50.f : contactY);
            game.setAttackModeForTesting(actor,trial==DelayedContact ? 1 : trial==PassivePatrol ? 3 : 0);
            game.setAttackModeForTesting(foe,3);
            game.setClassicHud(true);
            enableAdvancedCommands(game);
            game.setKeyboardMouseControls(true);
            game.setZoom(1);
            game.lookAt(31.f,20.5f);
            check(actor && foe && game.selectObjectForTesting(actor),"Select a stock troop near a passive enemy");

            if (patrol) {
                check(game.classicHudIconForTesting(0)==6,"Use the stock Patrol button");
                swgb::InputState button;
                button.pointerX=button.boxStartX=26*1.2f;
                button.pointerY=button.boxStartY=340+23*1.2f;
                button.pointerPressed=button.pointerHeld=true;
                game.update(0,button);
                button.pointerPressed=button.pointerHeld=false;
                button.selectPressed=true;
                game.update(0,button);
            }
            swgb::InputState click;
            check(game.objectScreenPosition(actor,click.screenW,click.screenH,click.pointerX,click.pointerY),
                  "Locate the stock troop in the viewport");
            click.pointerX+=16.f*swgb::Game::kTileHalfW;
            click.pointerY+=16.f*swgb::Game::kTileHalfH;
            click.selectPressed=patrol;
            click.commandPressed=!patrol;
            game.update(0,click);
            for (int tick=0;tick<57;++tick) game.update(1.f/30,{});
            check(game.objectPosition(actor)[0]>20.5f && !game.attackTargetForTesting(actor),
                  "A moving troop has no target before the first two-second Patrol scan");
            if (trial==BelowMinimum) {
                const float position=game.objectPosition(actor)[0];
                check(game.moveObjectForTesting(foe,position+.9f,21.f),
                      "Place a visible target inside the patrolling troop's minimum range");
            }
            if (losesSight) {
                const float position=game.objectPosition(actor)[0];
                check(game.moveObjectForTesting(foe,position-.9f,contactY),
                      "Place the newly visible threat behind the walking troop");
            }
            for (int tick=0;tick<11;++tick) game.update(1.f/30,{});
            if (trial==DelayedContact) {
                check(!game.attackTargetForTesting(actor),"An empty Patrol scan leaves the route active");
                const float position=game.objectPosition(actor)[0];
                check(game.moveObjectForTesting(foe,position+3.f,contactY),"Enemy enters sight after the first scan");
                for (int tick=0;tick<46;++tick) game.update(1.f/30,{});
                check(!game.attackTargetForTesting(actor),"Entering sight waits for the next Patrol scan");
                for (int tick=0;tick<15;++tick) game.update(1.f/30,{});
            }
            if ((game.attackTargetForTesting(actor)==foe)!=engages)
                std::fprintf(stderr,"Patrol scan civ %d unit %d order %d target %u expected %u\n",
                             civ,unit,int(trial),game.attackTargetForTesting(actor),engages?foe:0);
            check((game.attackTargetForTesting(actor)==foe)==engages,
                  "Moving Patrol acquires a visible enemy when the troop is allowed to attack");
            if (engages) {
                if (losesSight)
                    check(game.moveObjectForTesting(foe,58,50),"Move the acquired threat out of sight");
                else
                    check(game.damageObjectForTesting(foe,10000),"Remove the acquired threat");
                if (trial==Replacement) {
                    const auto position=game.objectPosition(actor);
                    const auto replacement=game.spawnObjectForTesting(civ,infantry[civ-1],2,position[0]+2.f,contactY);
                    game.setAttackModeForTesting(replacement,3);
                    for (int tick=0;tick<12 && game.attackTargetForTesting(actor)!=replacement;++tick)
                        game.update(1.f/30,{});
                    check(game.attackTargetForTesting(actor)==replacement,
                          "Patrol takes another visible threat before returning to its route");
                    check(game.damageObjectForTesting(replacement,10000),"Remove the replacement threat");
                }
                const float interruptedAt=game.objectPosition(actor)[0];
                for (int tick=0;tick<1850 && game.objectPosition(actor)[0]<35.9f;++tick) {
                    game.update(1.f/30,{});
                    check(game.objectPosition(actor)[0]>=interruptedAt-.25f,
                          "Patrol resumes its interrupted leg without backtracking to its post");
                }
                check(game.patrolActiveForTesting(actor) && game.objectPosition(actor)[0]>=35.9f,
                      "Patrol resumes its destination after losing the threat");
            }
        }
    }
    // A blocked waypoint can leave the unit at the end of a partial path
    // with no further tile to walk to, outside the ordinary arrival radius.
    for (int prototype : {244, 277, 315}) {
        swgb::Scenario scene;
        scene.map.width=scene.map.height=32;
        scene.map.tiles.resize(32*32);
        scene.playerSlotCount=1;
        scene.civilizations.fill(1);
        scene.players[0].active=scene.players[0].human=true;
        scene.players[0].civilization=1;
        swgb::ScenarioUnit center;
        center.unitId=109; center.player=1; center.state=2;
        center.x=center.y=16;
        scene.units={center};
        scene.nextUnitId=1;
        swgb::Game game(assets);
        std::string error;
        check(game.initScenario(scene,&error),error.c_str());
        const auto actor=game.spawnObjectForTesting(1,prototype,1,5.5f,16.5f);
        check(actor && game.issuePatrolForTesting(actor,16.f,16.f),
              "Patrol toward an occupied Command Center tile");
        int legs=0;
        for (int tick=0;tick<1200 && legs<3;++tick) {
            game.update(.075f,{});
            const float x=game.objectPosition(actor)[0];
            if (legs==1 ? x<7.f : x>11.f) ++legs;
        }
        check(legs==3 && game.patrolActiveForTesting(actor),
              "Reverse at the reachable patrol endpoint and repeat");
    }
    std::puts("PASS: blocked patrol endpoints for two mech types and infantry");
    std::puts("PASS: original periodic moving Patrol sight scan, Move control, and route resumption across all civilizations");
}

static void scenarioPatrolChecks(swgb::Assets &assets) {
    constexpr int side=40;
    constexpr int troopers[]={448,452,460,454,315,462,1556,1560};
    for (int civ=0;civ<=8;++civ) {
        swgb::Scenario scene;scene.map.width=scene.map.height=side;scene.map.tiles.resize(side*side);
        scene.playerSlotCount=2;scene.nextUnitId=4;
        for (int slot=0;slot<2;++slot) {
            scene.players[slot].active=scene.players[slot].human=true;
            scene.players[slot].civilization=scene.civilizations[slot]=civ?civ:1;
        }
        swgb::ScenarioUnit actor;
        actor.unitId=civ?troopers[civ-1]:126;actor.player=civ?2:0;actor.state=2;
        actor.spawnId=1;actor.x=12.f;actor.y=12.f;scene.units.push_back(actor);
        actor.spawnId=2;actor.x=24.5f;actor.y=25.5f;scene.units.push_back(actor);
        actor.spawnId=3;actor.unitId=109;actor.player=1;actor.x=5.5f;actor.y=31.5f;scene.units.push_back(actor);
        swgb::ScenarioEffect order;
        order.type=19;order.fields.assign(23,-1);order.fields[4]=1;
        order.fields[14]=18;order.fields[15]=12;order.selectedUnitIds={1};
        swgb::ScenarioTrigger trigger;trigger.enabled=true;auto locationOnly=order;
        locationOnly.selectedUnitIds={2};locationOnly.fields[5]=3;
        locationOnly.fields[14]=locationOnly.fields[15]=-1;
        trigger.effects={order,locationOnly};
        scene.triggers={trigger};
        swgb::Game game(assets);std::string error;check(game.initScenario(scene,&error),error.c_str());
        for (int i=0;i<30 && !game.patrolActiveForTesting(1);++i) game.update(.075f,{});
        check(game.patrolActiveForTesting(1) && !game.patrolActiveForTesting(2),
              "The authored Patrol Object effect starts the named unit's patrol");
        int legs=0;
        for (int tick=0;tick<1500 && legs<3;++tick) {
            game.update(.075f,{});
            const float originalX=side-game.objectPosition(1)[1];
            if (legs%2==0 ? std::abs(originalX-18.f)<.06f : std::abs(originalX-12.f)<.06f) ++legs;
        }
        check(legs==3 && game.patrolActiveForTesting(1) && !game.patrolActiveForTesting(2),"The campaign unit reaches its endpoint, returns and patrols again");
    }
    std::puts("PASS: campaign Patrol Object moves the selected trooper or neutral animal out, back and out again");
}
