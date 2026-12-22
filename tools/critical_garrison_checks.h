// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "worker_alarm_order_checks.h"

static void workerBellGatherRecallChecks(swgb::Assets &assets) {
    using namespace swgb;
    for (int civ=1;civ<=8;++civ) for (const auto &master:assets.dat().civs[civ].units) {
        if (!master.exists || master.cls!=58 || !master.taskSwapGroup) continue;
        for (const bool removed : {false,true}) {
            Scenario scene;
            scene.map.width=scene.map.height=40;
            scene.map.tiles.resize(40*40);
            scene.playerSlotCount=1;
            scene.nextUnitId=1;
            scene.players[0].active=scene.players[0].human=true;
            scene.players[0].civilization=scene.civilizations[0]=civ;
            if (removed) {
                ScenarioCondition raised;
                raised.type=8;
                raised.fields.assign(6,-1);
                raised.fields[0]=1;
                raised.fields[1]=3;
                raised.fields[5]=1;
                ScenarioEffect remove;
                remove.type=15;
                remove.fields.assign(5,-1);
                remove.fields[4]=1;
                remove.selectedUnitIds={3};
                ScenarioTrigger trigger;
                trigger.enabled=true;
                trigger.conditions={raised};
                trigger.effects={remove};
                scene.triggers={trigger};
            }
            Game game(assets);
            std::string error;
            check(game.initScenario(scene,&error),error.c_str());
            const auto center=game.spawnObjectForTesting(civ,109,1,25,20);
            const auto worker=game.spawnObjectForTesting(civ,master.id,1,18,20);
            const auto tree=game.spawnObjectForTesting(0,349,0,15,20);
            check(center==1 && worker==2 && tree==3,"Register the shelter, stock worker and gathering site");
            game.setResourceForTesting(1,3,0);
            game.setClassicHud(true);
            game.setKeyboardMouseControls(true);
            game.update(0,{});
            InputState order;
            order.commandPressed=true;
            check(game.selectObjectForTesting(worker) && game.lookAtObject(tree) &&
                  game.objectScreenPosition(tree,960,544,order.pointerX,order.pointerY),
                  "Locate the pre-alarm resource");
            game.update(0,order);
            const int carbonJob=master.taskSwapGroup==1 ? 123 : 218;
            check(game.aiGatherTargetForTesting(worker)==tree && game.activeJobForTesting(worker)==carbonJob,
                  "The contextual order selects this worker group's own carbon specialist");
            const auto site=game.objectPosition(tree);
            game.setResourceForTesting(1,1,20.f);
            if (removed && (master.id==156 || master.id==222)) {
                for (int i=0;i<440 && game.objectCarriedAmount(worker)<.6f;++i) game.update(.075f,{});
                check(game.objectCarriedAmount(worker)>=.6f,"Gather a real load before ringing the alarm");
            } else {
                check(game.setWorkerCargoForTesting(worker,1,removed ? 3.8f : 0.f),
                      "Set the stock worker's pre-raid carbon load");
            }
            const float cargo=game.objectCarriedAmount(worker);
            const auto ring=[&] {
                check(game.selectObjectForTesting(center),"Select the Command Center for its town bell");
                InputState click;
                click.pointerX=click.boxStartX=108*1.2f;
                click.pointerY=click.boxStartY=340+146*1.2f;
                click.pointerPressed=click.pointerHeld=true;game.update(0,click);
                click.pointerPressed=click.pointerHeld=false;click.selectPressed=true;game.update(0,click);
            };
            ring();
            for (int i=0;i<320 && game.garrisonContainerForTesting(worker)<0;++i) game.update(.075f,{});
            check(game.garrisonContainerForTesting(worker)==int32_t(center) && game.objectCarriedAmount(worker)==0.f &&
                  game.resource(1,1)==20.f+std::round(cargo),
                  "Board at the real bell order and credit the rounded load once");
            if (removed) {
                game.setResourceForTesting(1,3,1.f);
                for (int i=0;i<80 && game.objectActive(tree);++i) game.update(.075f,{});
                check(!game.objectActive(tree) && game.garrisonContainerForTesting(worker)==int32_t(center),
                      "Remove the saved resource with a scenario effect while the worker is still sheltered");
            }
            ring();
            check(game.garrisonContainerForTesting(worker)<0 && game.aiGatherTargetForTesting(worker)==(removed ? 0 : tree),
                  "Release the bell and restore the live gathering target or its remembered point");
            if (removed) {
                const auto atSite=[&] {
                    const auto actual=game.objectPosition(worker);
                    return std::hypot(actual[0]-site[0],actual[1]-site[1])<.2f;
                };
                for (int i=0;i<440 && !atSite();++i) game.update(.075f,{});
                check(atSite(),"The worker returns to the removed tree's position after the raid");
            } else {
                for (int i=0;i<440 && game.objectCarriedAmount(worker)<=0.f;++i) game.update(.075f,{});
                check(game.objectCarriedAmount(worker)>0.f,"The worker resumes harvesting a surviving tree");
            }
        }
    }
    std::puts("PASS: original worker roles bank shelter cargo and recall surviving or removed gathering sites");
}

static void criticalGarrisonChecks(swgb::Assets &assets) {
    workerBellGatherRecallChecks(assets);
    workerAlarmOrderChecks(assets);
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
    const auto ring=[](swgb::Game &game,uint32_t center) {
        check(game.selectObjectForTesting(center),"Select the Command Center for the town bell");
        swgb::InputState click;
        click.pointerX=click.boxStartX=108*1.2f;click.pointerY=click.boxStartY=340+146*1.2f;
        click.pointerPressed=click.pointerHeld=true;game.update(0,click);
        click.pointerPressed=click.pointerHeld=false;click.selectPressed=true;game.update(0,click);
    };
    {
        auto setup=scene;
        swgb::ScenarioUnit base;
        base.spawnId=10; base.unitId=109; base.player=1; base.state=2;
        base.x=base.y=20; setup.units.push_back(base);
        for (uint32_t id : {11u,12u,13u}) {
            auto worker=base;worker.spawnId=id;worker.unitId=83;worker.garrisonedInId=10;
            setup.units.push_back(worker);
        }
        setup.nextUnitId=20;
        swgb::Game match(assets);std::string setupError;
        check(match.initScenario(setup,&setupError),setupError.c_str());
        match.lookAtObject(10);
        check(match.ejectGarrisonedUnitForTesting(10,11),"Release one passenger before the emergency");
        bool sawFirst=false;
        match.setUnitSoundPlayer([&](int sound,int) {
            if (sound==assets.dat().ungarrisonSound && match.garrisonedCount(10)==1)
                sawFirst=match.garrisonContainerForTesting(12)<0 && match.garrisonContainerForTesting(13)==10;
        });
        check(match.damageObjectForTesting(10,.8f*match.objectMaxHitPoints(10)),"Bring a Command Center with two remaining workers to its evacuation threshold");
        for (int i=0;i<5 && match.garrisonedCount(10);++i) match.update(.1f,{});
        check(sawFirst && match.garrisonedCount(10)==0,"After a slot swap the tail worker leaves first during evacuation");
    }
    // A projectile belonging to a later player can hit after this building has already updated.
    for (int defender : {1,2}) {
        auto duel=scene;
        duel.playerSlotCount=2;
        duel.players[1]=duel.players[0];
        duel.civilizations[1]=1;
        swgb::Game game(assets);
        std::string error;
        check(game.initScenario(duel,&error),error.c_str());
        const int attacker=3-defender;
        game.setDiplomacyForTesting(attacker,defender,3);
        game.setDiplomacyForTesting(defender,attacker,3);
        const auto shelter=game.spawnObjectForTesting(1,70,defender,20,20);
        const auto soldier=game.spawnObjectForTesting(1,448,attacker,19,17);
        game.update(.05f,{});
        check(game.damageObjectForTesting(shelter,game.objectHitPoints(shelter)-1.f) &&
              game.issueAttackForTesting(soldier,shelter),"Order a foot soldier to finish a damaged prefab");
        for (int i=0;i<1200 && game.objectHitPoints(shelter)>0.f;++i) game.update(.05f,{});
        check(game.objectHitPoints(shelter)==0.f && game.projectilesLaunchedForTesting()>0,"An ordinary shot deals the lethal damage");
        check(game.objectActive(shelter)==(attacker>defender),"The prefab retires on its own turn after the shot");
        if (attacker>defender) {
            check(game.selectObjectForTesting(shelter) && game.issueAttackForTesting(soldier,shelter),
                  "A soldier can still target the standing zero-HP prefab");
            game.update(.05f,{});
        }
        check(!game.objectActive(shelter) && !game.issueAttackForTesting(soldier,shelter),"The dying prefab leaves combat targeting");
    }

    {
        swgb::Game game(assets);
        const auto center=init(game);
        const auto worker=game.spawnObjectForTesting(1,83,1,16,20);
        game.update(0,{});
        check(game.garrisonForTesting(worker,center),"Send a worker into the Command Center");
        for (int i=0;i<600 && !game.garrisonedCount(center);++i) game.update(.05f,{});
        check(game.garrisonedCount(center)==1 && game.selectObjectForTesting(center),"Select the occupied Command Center");
        check(game.moveObjectForTesting(center,-20,-20),"Block every exit before using the garrison controls");
        const auto click=[&](float x,float y) {
            swgb::InputState input;
            input.pointerX=input.boxStartX=x*1.2f;
            input.pointerY=input.boxStartY=340+y*1.2f;
            input.pointerTap=true;
            game.update(0,input);
            game.update(.075f,{});
        };
        for (bool portrait : {false,true}) {
            if (portrait) {
                for (int i=0;i<45;++i) game.update(.075f,{});
                check(game.statusMessageForTesting().empty(),"The previous ejection warning expires before the portrait click");
                click(295,62);
            } else click(26,146);
            check(game.garrisonedCount(center)==1 && game.garrisonContainerForTesting(worker)==int32_t(center),
                  "The blocked passenger stays aboard");
            check(!game.statusMessageForTesting().empty() && game.statusMessageForTesting()==assets.localizedString(3090),
                  "Both the eject command and passenger portrait report the localized exit failure");
        }
        check(game.moveObjectForTesting(center,20,20),"Reopen the Command Center exits");
        click(26,146);
        check(game.garrisonedCount(center)==0 && game.garrisonContainerForTesting(worker)<0,
              "Retrying the eject command releases the worker");
    }

    enum class Exit { Open, Walled, Unavailable };
    for (bool lethal : {false,true}) for (auto exit : {Exit::Open,Exit::Walled,Exit::Unavailable}) {
        swgb::Game game(assets);
        const auto center=init(game);
        const auto tree=game.spawnObjectForTesting(0,349,0,9,20);
        const auto worker=game.spawnObjectForTesting(1,83,1,15,20);
        const auto other=game.spawnObjectForTesting(1,83,1,24,20);
        game.update(0,{});
        check(game.issueGatherForTesting(worker,tree) && game.selectObjectForTesting(center),"Recall a worker with a tree assignment");
        ring(game,center);
        for (int i=0;i<600 && game.garrisonedCount(center)<2;++i) game.update(.05f,{});
        check(game.garrisonedCount(center)==2,"Both workers shelter before the attack");
        const auto hp=game.objectHitPoints(center);
        const float critical=hp/5.f;
        check(game.damageObjectForTesting(center,hp-critical-1.f),"Damage shelter just above one fifth of its health");
        game.update(.1f,{});
        check(game.garrisonedCount(center)==2,"A shelter above the emergency threshold keeps its occupants");
        if (exit==Exit::Unavailable) check(game.moveObjectForTesting(center,-20,-20),"Make every native ejection slot unavailable");
        if (exit==Exit::Walled) {
            for (float x=15.5f;x<25;++x) for (float y=15.5f;y<25;++y)
                if (std::max(std::abs(x-20),std::abs(y-20))>=2.5f)
                    game.spawnObjectForTesting(1,117,1,x,y);
        }
        check(game.damageObjectForTesting(center,lethal ? critical+2.f : 1.f),"Attack the occupied shelter");
        check(game.objectActive(center) && game.garrisonedCount(center)==2,"Lethal and critical hits leave the shelter occupied until its owner update");
        for (int i=0;i<20 && game.garrisonedCount(center)>0;++i) game.update(.05f,{});
        check(game.garrisonedCount(center)==0 && game.objectActive(center)!=lethal,"A critical or destroyed shelter empties completely");
        const bool survives=exit!=Exit::Unavailable;
        check(game.objectActive(worker)==survives && game.objectActive(other)==survives,"The workers survive a usable exit and die when all exits fail");
        if (exit==Exit::Walled) {
            const std::array<float,2> innerSlot{21.5f,21.5f};
            check(game.objectPosition(worker)==innerSlot || game.objectPosition(other)==innerSlot,
                  "A wall ring forces the first evacuee onto the original inner tile");
        }
        if (exit==Exit::Open && !lethal) {
            check(!game.aiGatherTargetForTesting(worker),"The emergency exit does not immediately dispatch work");
            ring(game,center);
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

    for (int prototype : {109,82,79,236}) for (bool critical : {false,true}) {
        swgb::Game game(assets);
        const auto center=init(game);
        const auto shelter=prototype==109 ? center : game.spawnObjectForTesting(1,prototype,1,29,25);
        const auto worker=game.spawnObjectForTesting(1,83,1,23,20);
        if (critical) {
            const float hp=game.objectHitPoints(shelter);
            check(game.damageObjectForTesting(shelter,hp-hp/5),"Damage the destination before a loaded worker arrives");
        }
        game.setResourceForTesting(1,1,20.f);
        const float load=critical ? .5f : 3.8f;
        check(game.setWorkerCargoForTesting(worker,1,load),"Give the incoming worker a fractional carbon load");
        if (prototype==236) {
            check(!game.garrisonForTesting(worker,shelter) && game.objectCarriedAmount(worker)==load && game.resource(1,1)==20.f,
                  "The anti-air turret has no garrison slots and takes no cargo");
            continue;
        }
        check(game.garrisonForTesting(worker,shelter),"Send a worker carrying carbon to shelter");
        for (int i=0;i<800 && game.objectTaskReferencesForTesting(shelter);++i)game.update(.05f,{});
        check((game.garrisonContainerForTesting(worker)==int32_t(shelter))!=critical,"Only a healthy shelter admits the worker");
        if (prototype==109) {
            check(game.resource(1,1)==20.f+std::round(load) && game.objectCarriedAmount(worker)==0.f,"The Command Center credits the rounded load even on a refused boarding");
        } else {
            check(game.resource(1,1)==20.f && game.objectCarriedAmount(worker)==load,"Fortresses and towers leave the worker's cargo on board");
        }
    }

    enum class Rally { None, Self, Ground, Missing, Tree, Shelter };
    for (bool emergency : {false,true}) for (auto rally : {
             Rally::None,Rally::Self,Rally::Ground,Rally::Missing,Rally::Tree,Rally::Shelter}) {
        swgb::Game game(assets);
        const auto center=init(game);
        const auto worker=game.spawnObjectForTesting(1,83,1,16,20);
        const auto tree=game.spawnObjectForTesting(0,349,0,26,23);
        const auto shelter=game.spawnObjectForTesting(1,109,1,31,26);
        check(game.garrisonForTesting(worker,center),"Send a worker into the first shelter");
        for (int i=0;i<600 && !game.garrisonedCount(center);++i) game.update(.05f,{});
        check(game.garrisonedCount(center)==1,"Worker boards before the rally point is set");
        if (rally!=Rally::None) {
            uint32_t target=0;
            if (rally==Rally::Self) target=center;
            if (rally==Rally::Missing) target=99999;
            if (rally==Rally::Tree) target=tree;
            if (rally==Rally::Shelter) target=shelter;
            check(game.setGatherPointForTesting(center,28,20,target),"Assign the shelter's exit rally");
        }
        if (emergency) {
            check(game.damageObjectForTesting(center,game.objectHitPoints(center)),"Deal lethal damage to the occupied shelter");
            game.update(.05f,{});
        } else {
            check(game.ejectGarrisonedUnitForTesting(center,worker),"Eject the selected passenger");
        }
        check(game.objectActive(worker) && game.garrisonContainerForTesting(worker)<0,"The evacuated worker reaches the map");
        const auto exit=game.objectPosition(worker);
        if (rally==Rally::Tree) {
            check(game.aiGatherTargetForTesting(worker)==tree,"An ejected worker takes the rally tree assignment");
        } else if (rally==Rally::Shelter) {
            for (int i=0;i<600 && !game.garrisonedCount(shelter);++i) game.update(.05f,{});
            check(game.garrisonContainerForTesting(worker)==int32_t(shelter),"An ejected worker enters the second shelter");
        } else {
            for (int i=0;i<400;++i) game.update(.05f,{});
            const auto position=game.objectPosition(worker);
            if (rally==Rally::Ground || rally==Rally::Missing)
                check(std::hypot(position[0]-28.f,position[1]-20.f)<1.f,"The worker walks to the stored rally coordinates");
            else
                check(position==exit,"With no external rally the worker stays by the exit");
        }
    }

    for (bool alarm : {false,true}) {
        swgb::Game game(assets);
        const auto center=init(game);
        const int capacity=assets.dat().civs[1].units[109].garrisonCapacity;
        for (int i=0;i<capacity-1;++i) {
            const auto unit=game.spawnObjectForTesting(1,83,1,23,23);
            check(game.garrisonForTesting(unit,center),"Fill all but the last Command Center slot");
        }
        for (int i=0;i<2400 && int(game.garrisonedCount(center))<capacity-1;++i) game.update(.05f,{});
        check(int(game.garrisonedCount(center))==capacity-1,"One physical slot remains");
        const auto distant=game.spawnObjectForTesting(1,alarm ? 448 : 83,1,6,20);
        // Keep the near worker outside its one-tile boarding range while the alarm dispatches.
        const auto near=game.spawnObjectForTesting(1,83,1,23.5f,20);
        check(game.garrisonForTesting(distant,center),"A distant unit starts toward the final vacancy");
        if (alarm) {
            const auto farWorker=game.spawnObjectForTesting(1,83,1,30,20);
            const auto tree=game.spawnObjectForTesting(0,349,0,31,20);
            check(game.issueGatherForTesting(near,tree) && game.issueGatherForTesting(farWorker,tree),"Give the nearby and distant workers separate orders");
            ring(game,center);
            check(game.objectTaskReferencesForTesting(center)==2 && !game.aiGatherTargetForTesting(near) &&
                  game.aiGatherTargetForTesting(farWorker)==tree,"The alarm assigns its one physical vacancy to the nearest worker despite the incoming trooper");
        } else {
            check(game.garrisonForTesting(near,center),"A second direct order can approach the same vacancy");
        }
        for (int i=0;i<360 && game.garrisonContainerForTesting(near)<0;++i) game.update(.05f,{});
        game.update(.1f,{});
        check(game.garrisonContainerForTesting(near)==int32_t(center) && game.garrisonContainerForTesting(distant)<0 &&
              game.objectTaskReferencesForTesting(center)==0,"First arrival boards and the distant unit cancels its approach");
        const auto stopped=game.objectPosition(distant);
        for (int i=0;i<40;++i) game.update(.05f,{});
        check(game.objectPosition(distant)==stopped,"The rejected unit stops short of the full Command Center");
    }
    std::puts("PASS: emergency building evacuation, alarm job recovery and competing shelter arrivals");
}
