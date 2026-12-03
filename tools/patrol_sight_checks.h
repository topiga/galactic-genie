// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

static void patrolSightChecks(swgb::Assets &assets) {
    constexpr int mapSize=64;
    const int infantry[]={307,238,282,280,309,286,1548,1552};
    const int scouts[]={550,552,556,554,258,558,927,932};
    const int strikeMechs[]={485,489,495,493,246,497,911,915};
    enum Trial { Move, Patrol, DelayedContact, PassivePatrol, LostContact, Replacement };
    for (int civ=1;civ<=8;++civ) for (int unit:{infantry[civ-1],scouts[civ-1],strikeMechs[civ-1]}) {
        for (const Trial trial:{Move,Patrol,DelayedContact,PassivePatrol,LostContact,Replacement}) {
            const bool patrol=trial!=Move;
            const bool engages=patrol && trial!=PassivePatrol;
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
            const bool startsOutOfSight=trial==DelayedContact || losesSight;
            const auto foe=game.spawnObjectForTesting(civ,infantry[civ-1],2,
                startsOutOfSight ? 58.f : 23.5f, startsOutOfSight ? 50.f : 21.5f);
            game.setAttackModeForTesting(actor,trial==DelayedContact ? 1 : trial==PassivePatrol ? 3 : 0);
            game.setAttackModeForTesting(foe,3);
            game.setClassicHud(true);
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
            if (losesSight) {
                const float position=game.objectPosition(actor)[0];
                check(game.moveObjectForTesting(foe,position-.9f,21.5f),
                      "Place the newly visible threat behind the walking troop");
            }
            for (int tick=0;tick<11;++tick) game.update(1.f/30,{});
            if (trial==DelayedContact) {
                check(!game.attackTargetForTesting(actor),"An empty Patrol scan leaves the route active");
                const float position=game.objectPosition(actor)[0];
                check(game.moveObjectForTesting(foe,position+3.f,21.5f),"Enemy enters sight after the first scan");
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
                    const auto replacement=game.spawnObjectForTesting(civ,infantry[civ-1],2,position[0]+2.f,21.5f);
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
    std::puts("PASS: original periodic moving Patrol sight scan, Move control, and route resumption across all civilizations");
}
