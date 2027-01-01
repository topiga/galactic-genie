// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

static void herdHitChecks(swgb::Assets &assets) {
    using namespace swgb;
    for (const int owner : {0, 2}) for (const bool human : {false,true})
        for (const int preyMaster : {48,822,1249,1364}) {
            Scenario scene;
            scene.map.width=scene.map.height=40;
            scene.map.tiles.resize(1600);
            scene.nextUnitId=8;
            scene.playerSlotCount=2;
            for (int i=0;i<2;++i) {
                auto &slot=scene.players[i];
                slot.active=true;
                slot.human=i ? human : !human;
                scene.civilizations[i]=slot.civilization=1;
                slot.diplomacy.fill(3);
                slot.diplomacy[i+1]=0;
            }
            const auto place=[&](uint32_t id,int master,int player,float x,float y) {
                ScenarioUnit unit;
                unit.x=40-y;
                unit.y=x;
                unit.spawnId=id;
                unit.unitId=master;
                unit.player=player;
                unit.state=2;
                scene.units.push_back(unit);
            };
            const bool dangerous=preyMaster!=48;
            place(1,preyMaster,0,20,20);
            place(2,preyMaster,0,20,22);
            place(3,dangerous ? 48 : 1249,0,17.5f,22);
            place(4,833,2,21.5f,22.5f);
            place(5,550,1,18,20);
            place(6,83,2,22,22.5f);
            place(7,83,1,16.5f,22.5f);
            if (owner) {
                ScenarioEffect assign;
                assign.type=18;
                assign.fields.resize(9,-1);
                assign.fields[8]=owner;
                assign.selectedUnitIds={1,2,3};
                ScenarioTrigger trigger;
                trigger.enabled=true;
                trigger.effects.push_back(assign);
                trigger.effectOrder={0};
                scene.triggers.push_back(trigger);
                scene.triggerOrder={0};
            }
            Game game(assets);
            std::string error;
            check(game.initScenario(scene,&error),error.c_str());
            const float hp=game.objectHitPoints(1);
            const float sameHp=game.objectHitPoints(2), mixedHp=game.objectHitPoints(3), livestockHp=game.objectHitPoints(4);
            check(hp>0 && sameHp>0 && mixedHp>0 && livestockHp>0,"Load a stock herd in an authored scenario");
            game.setAttackModeForTesting(5,3);
            for (int step=0;step<41;++step) game.update(.025f,{});
            check(game.objectPlayer(1)==owner && game.objectPlayer(2)==owner &&
                  game.objectPlayer(3)==owner && game.objectPlayer(4)==2,
                  "Apply the scenario ownership for the game animals and livestock");
            const auto docileBefore=game.objectPosition(dangerous ? 3 : 2);
            const auto livestockBefore=game.objectPosition(4);
            check(!game.attackTargetForTesting(1) && !game.attackTargetForTesting(2) &&
                  !game.attackTargetForTesting(3),"Huntable animals leave the nearby scout and workers alone before a shot");
            check(game.issueAttackForTesting(5,1),"Order the scout to shoot one member of the herd");
            for (int step=0;step<100 && game.objectHitPoints(1)==hp;++step) game.update(.025f,{});
            check(game.objectHitPoints(1)>0 && game.objectHitPoints(1)<hp &&
                  game.projectilesLaunchedForTesting()>0,"A real projectile wounds the selected animal");
            for (int step=0;step<12;++step) game.update(.025f,{});
            check(dangerous ? game.attackTargetForTesting(1)==5 :
                  (!game.attackTargetForTesting(1) && (game.tacticalMovementStateForTesting(1)>=0)==!owner),
                  "The wounded animal selects its own retaliation or stance-appropriate escape");
            check(game.objectHitPoints(2)==sameHp && game.objectHitPoints(3)==mixedHp &&
                  game.objectHitPoints(4)==livestockHp &&
                  !game.attackTargetForTesting(2) && !game.attackTargetForTesting(3) &&
                  !game.attackTargetForTesting(4) &&
                  game.objectPosition(dangerous ? 3 : 2)==docileBefore &&
                  game.objectPosition(4)==livestockBefore,
                  "The first shot leaves untouched animals out of the fight");
        }
}

static void releasedHuntAttackerChecks(swgb::Assets &assets) {
    using namespace swgb;
    for (const int trooperOwner : {1,2}) for (const int workerMaster : {156,222})
        for (const int departingAttacker : {0,1,2}) {
            Scenario scene;
            scene.map.width=scene.map.height=40;
            scene.map.tiles.resize(1600);
            scene.nextUnitId=1;
            scene.playerSlotCount=2;
            for (int i=0;i<2;++i) {
                auto &slot=scene.players[i];
                slot.active=slot.human=true;
                scene.civilizations[i]=slot.civilization=1;
                slot.diplomacy.fill(3);
                slot.diplomacy[i+1]=0;
            }
            Game game(assets);
            std::string error;
            check(game.initScenario(scene,&error),error.c_str());
            const auto prey=game.spawnObjectForTesting(0,1249,0,20,20);
            const auto worker=game.spawnObjectForTesting(1,workerMaster,1,18.75f,20);
            const auto trooper=game.spawnObjectForTesting(1,448,trooperOwner,23.1f,20);
            const auto tree=game.spawnObjectForTesting(0,349,0,17.5f,18);
            check(prey && worker && trooper && tree,"Create a stock predator, worker and trooper");
            game.setAttackModeForTesting(trooper,3);
            game.setKeyboardMouseControls(true);
            game.update(.075f,{});
            check(game.selectObjectForTesting(worker),"Select the stock worker");
            const auto gather=[&](uint32_t target,int job) {
                InputState click;
                click.commandPressed=true;
                check(game.lookAtObject(target) &&
                      game.objectScreenPosition(target,960,544,click.pointerX,click.pointerY),
                      "Locate the resource for the worker order");
                game.update(.075f,click);
                check(game.activeJobForTesting(worker)==job,"The worker switches to the selected stock job");
            };
            gather(prey,workerMaster==156 ? 122 : 216);
            const auto waitForWound=[&](float damage, size_t launched) {
                const float hp=game.objectHitPoints(prey);
                for (int step=0;step<90 && game.objectHitPoints(prey)==hp;++step)
                    game.update(.025f,{});
                check(game.objectHitPoints(prey)==hp-damage && game.projectilesLaunchedForTesting()==launched,
                      "The ordered attacker wounds the predator with a stock projectile");
            };
            waitForWound(1,1);
            for (int step=0;step<12 && !game.attackTargetForTesting(prey);++step) game.update(.025f,{});
            check(game.attackTargetForTesting(prey)==worker,"The predator retaliates against the first hunter");
            check(game.issueAttackForTesting(trooper,prey),"Order the trooper to attack the same predator");
            waitForWound(8,2);
            for (int step=0;step<12;++step) game.update(.025f,{});
            check(game.attackTargetForTesting(prey)==worker,"The second hit leaves the ongoing retaliation in place");
            if (departingAttacker==1)
                gather(tree,workerMaster==156 ? 123 : 218);
            if (departingAttacker==2)
                check(game.issuePointMoveForTesting(trooper,25,20),"Order the trooper away from the hunt");
            check(game.attackTargetForTesting(prey)==worker,"Releasing an attacker preserves the current retaliation");
            const bool trooperCloser=departingAttacker==2;
            check(game.stopUnitForTesting(prey) && game.moveObjectForTesting(prey,20,20) &&
                  game.moveObjectForTesting(worker,trooperCloser ? 16.9f : 18.75f,20) &&
                  game.moveObjectForTesting(trooper,trooperCloser ? 21.25f : 23.1f,20),
                  "Reset the predator's retaliation with the departing attacker closer");
            check(game.damageObjectForTesting(prey,1,trooperCloser ? worker : trooper),
                  "The remaining attacker wounds the predator again");
            for (int step=0;step<12 && !game.attackTargetForTesting(prey);++step) game.update(.025f,{});
            check(game.attackTargetForTesting(prey)==(departingAttacker==1 ? trooper : worker),
                  "The predator drops the departing attacker from its next retaliation choice");
        }
}

static void releasedDocileHuntAttackerChecks(swgb::Assets &assets) {
    using namespace swgb;
    for (const int workerMaster : {156,222}) for (const int trooperOwner : {1,2})
        for (const bool leaveHunt : {false,true}) {
            Scenario scene;
            scene.map.width=scene.map.height=40;
            scene.map.tiles.resize(1600);
            scene.nextUnitId=1;
            scene.playerSlotCount=2;
            for (int i=0;i<2;++i) {
                auto &slot=scene.players[i];
                slot.active=slot.human=true;
                scene.civilizations[i]=slot.civilization=1;
                slot.diplomacy.fill(3);
                slot.diplomacy[i+1]=0;
            }
            Game game(assets);
            std::string error;
            check(game.initScenario(scene,&error),error.c_str());
            const auto animal=game.spawnObjectForTesting(0,48,0,20,20);
            const auto herd=game.spawnObjectForTesting(0,48,0,23.5f,18);
            const auto worker=game.spawnObjectForTesting(1,workerMaster,1,18.75f,20);
            const auto trooper=game.spawnObjectForTesting(1,448,trooperOwner,20,23);
            const auto tree=game.spawnObjectForTesting(0,349,0,18.5f,21.5f);
            check(animal && herd && worker && trooper && tree,"Create a stock passive hunt with two attackers");
            game.setAttackModeForTesting(trooper,3);
            game.setKeyboardMouseControls(true);
            game.update(.075f,{});
            check(game.selectObjectForTesting(worker),"Select the stock worker");
            const auto gather=[&](uint32_t target,int job) {
                InputState click;
                click.commandPressed=true;
                check(game.lookAtObject(target) &&
                      game.objectScreenPosition(target,960,544,click.pointerX,click.pointerY),
                      "Locate the resource for the worker order");
                game.update(.075f,click);
                check(game.activeJobForTesting(worker)==job,"The worker takes the requested job");
            };
            gather(animal,workerMaster==156 ? 122 : 216);
            const auto waitForEscape=[&](std::array<float,2> oldGoal, size_t launched) {
                const float hp=game.objectHitPoints(animal);
                for (int step=0;step<110 && game.pointMovementDestinationForTesting(animal)==oldGoal;++step)
                    game.update(.025f,{});
                const auto goal=game.pointMovementDestinationForTesting(animal);
                check(goal!=oldGoal && game.objectHitPoints(animal)<hp &&
                      game.projectilesLaunchedForTesting()==launched,"A stock projectile wounds the animal and changes its flee destination");
                return goal;
            };
            const auto firstGoal=waitForEscape(game.pointMovementDestinationForTesting(animal),1);
            if (leaveHunt) gather(tree,workerMaster==156 ? 123 : 218);
            check(game.issueAttackForTesting(trooper,animal),"The trooper orders a second ranged attack");
            const auto newGoal=waitForEscape(firstGoal,2);
            const auto origin=game.objectPosition(animal);
            const auto soldierPosition=game.objectPosition(trooper);
            const auto workerPosition=game.objectPosition(worker);
            float dx=origin[0]-soldierPosition[0];
            float dy=origin[1]-soldierPosition[1];
            if (!leaveHunt) {
                dx+=origin[0]-workerPosition[0];
                dy+=origin[1]-workerPosition[1];
            }
            const float length=std::hypot(dx,dy);
            check(std::hypot(newGoal[0]-origin[0]-1.6f*dx/length,
                             newGoal[1]-origin[1]-1.6f*dy/length)<.13f,
                  "The animal flees from the attackers still remembered after the worker's order");
            check(game.objectHitPoints(herd)==game.objectMaxHitPoints(herd) &&
                  !game.attackTargetForTesting(herd) && game.pointMovementStatusForTesting(herd)<0,
                  "The untouched herd member leaves both attackers alone");
        }
}

static void wildPreyScenarioAttackChecks(swgb::Assets &assets) {
    using namespace swgb;
    for (const int master : {822,1249,1364}) for (const bool explicitOrder : {false,true}) {
        Scenario scene;
        scene.map.width=scene.map.height=40;
        scene.map.tiles.resize(1600);
        scene.nextUnitId=1;
        scene.playerSlotCount=1;
        scene.players[0].active=scene.players[0].human=true;
        scene.players[0].civilization=scene.civilizations[0]=1;
        if (explicitOrder) {
            ScenarioEffect order;
            order.type=12;
            order.fields.assign(23,-1);
            order.fields[4]=1;
            order.fields[5]=2;
            order.selectedUnitIds={1};
            ScenarioTrigger trigger;
            trigger.enabled=true;
            trigger.effects={order};
            scene.triggers={trigger};
        }
        Game game(assets);
        std::string error;
        check(game.initScenario(scene,&error),error.c_str());
        const auto prey=game.spawnObjectForTesting(0,master,0,20,20);
        const auto commandCenter=game.spawnObjectForTesting(1,109,1,23,20);
        check(prey==1 && commandCenter==2,"Register the prey and the Command Center used in the scenario order");
        game.setAttackModeForTesting(commandCenter,3);
        const float initialHealth=game.objectHitPoints(commandCenter);
        for (int step=0;step<80;++step) game.update(.075f,{});
        check(game.attackTargetForTesting(prey)==(explicitOrder ? commandCenter : 0),
              "Unprovoked wild prey only acquires the Command Center through a scenario attack order");
        check(explicitOrder ? game.objectHitPoints(commandCenter)<initialHealth :
                              game.objectHitPoints(commandCenter)==initialHealth,
              "The explicit attack lands while an unordered animal leaves the building alone");
    }
}

static void neutralLivestockHitChecks(swgb::Assets &assets) {
    using namespace swgb;
    for (const int master : {594,833}) for (const int owner : {0,2}) for (const bool human : {false,true}) {
        Scenario scene;
        scene.map.width=scene.map.height=40;
        scene.map.tiles.resize(1600);
        scene.nextUnitId=5;
        scene.playerSlotCount=2;
        for (int i=0;i<2;++i) {
            auto &slot=scene.players[i];
            slot.active=true;
            slot.human=i ? !human : human;
            scene.civilizations[i]=slot.civilization=1;
            slot.diplomacy.fill(3);
            slot.diplomacy[i+1]=0;
        }
        const auto place=[&](uint32_t id,int unitId,int player,float x,float y) {
            ScenarioUnit unit;
            unit.x=40-y;
            unit.y=x;
            unit.spawnId=id;
            unit.unitId=unitId;
            unit.player=player;
            unit.state=2;
            scene.units.push_back(unit);
        };
        place(1,master,owner,20,20);
        place(2,master,owner,20,24);
        place(3,1034,1,17.1f,20);
        if (owner) place(4,83,2,21,21);
        Game game(assets);
        std::string error;
        check(game.initScenario(scene,&error),error.c_str());
        game.setAttackModeForTesting(3,3);
        check(game.issueAttackForTesting(3,1),"Order a stock probe droid to shoot one livestock animal");
        for (int step=0;step<100 && game.objectHitPoints(1)==7;++step) {
            uint32_t expected=game.worldCheckpointForTesting().value();
            game.update(.025f,{});
            if (!owner && game.objectHitPoints(1)<7) {
                genieRandomDraw(expected); // Projectile hit roll keeps the full CRT state.
                for (int draw=0;draw<5;++draw) expected=genieRandomDraw(expected);
                // The impact's owner notification reseeds before the owner and world-tail draws.
                check(game.worldCheckpointForTesting()==expected,"The neutral livestock impact uses the original owner notification seed");
            }
        }
        bool observedEscape=false;
        for (int step=0;step<12;++step) {
            uint32_t expected=game.worldCheckpointForTesting().value();
            game.update(.025f,{});
            if (!owner && !observedEscape && game.tacticalMovementStateForTesting(1)>=0) {
                observedEscape=true;
                for (int draw=0;draw<7;++draw) expected=genieRandomDraw(expected);
                // The hit notification and two livestock queries precede owner updates and the world-tail draws.
                check(game.worldCheckpointForTesting()==expected,"Gaia reseeds after the hit notification and both queries when livestock starts fleeing");
            }
        }
        check(game.projectilesLaunchedForTesting()==1 && game.objectHitPoints(1)==4 &&
              game.objectPlayer(1)==owner,"The probe bolt wounds the animal without changing ownership");
        const auto goal=game.pointMovementDestinationForTesting(1);
        check(owner ? game.objectPosition(1)==std::array<float,2>{20,20} :
              observedEscape && std::abs(goal[0]-21.4f)<.001f && std::abs(goal[1]-20.f)<.001f && game.objectPosition(1)[0]>20,
              "A wounded neutral animal flees 1.4 tiles from the shot while owned livestock stays");
        check(game.objectPlayer(2)==owner && game.objectHitPoints(2)==7 &&
              game.objectPosition(2)==std::array<float,2>{20,24},"The neighboring livestock animal stays in place");
    }
}

static void shelteredLivestockHuntChecks(swgb::Assets &assets) {
    using namespace swgb;
    for (int civilization : {1,4,8}) for (int variant : {0,1,2,3}) {
        Scenario scene;
        scene.map.width=scene.map.height=40;
        scene.map.tiles.resize(1600);
        scene.nextUnitId=6;
        scene.playerSlotCount=1;
        scene.players[0].active=scene.players[0].human=true;
        scene.players[0].civilization=scene.civilizations[0]=civilization;
        const auto place=[&](uint32_t id,int master,float x,float y) {
            ScenarioUnit unit;
            unit.spawnId=id; unit.unitId=master; unit.player=1; unit.state=2;
            unit.x=x; unit.y=y;
            scene.units.push_back(unit);
        };
        place(1,83,20.28f,20.5f);
        place(2,833,20.5f,20.5f);
        place(3,319,22.5f,20.5f);
        if (variant!=2) place(4,833,20.5f,19.f);
        place(5,109,17.f,22.5f);
        Game game(assets);
        std::string error;
        check(game.initScenario(scene,&error),error.c_str());
        check(game.issueGatherForTesting(1,2),"The worker starts slaughtering its livestock");
        for (int tick=1;tick<=5;++tick) game.update(.075f,{});
        const float health=game.objectHitPoints(2);
        const int attacking=game.objectGraphicForTesting(1);
        check(game.garrisonForTesting(2,3),"Send the animal to its Nursery during the hunter's blow");
        for (int tick=6;tick<=68;++tick) {
            if (tick==16 && variant==1)
                check(game.ejectGarrisonedUnitForTesting(3,2),"Release the livestock while the hunter approaches");
            game.update(.075f,{});
            if (tick==8) {
                check(game.objectTaskReferencesForTesting(2)==1 && game.aiGatherTargetForTesting(1)==2,
                      "The interrupted weapon child releases the animal and the hunt parent keeps it");
                check(game.objectGraphicForTesting(1)!=attacking,"The hunter changes from striking to walking");
            }
        }
        const auto position=game.objectPosition(1);
        check(std::abs(position[0]-21.7f)<.001f && std::abs(position[1]-18.7f)<.001f,
              "The hunter reaches the exterior corner of the Nursery's recorded footprint");
        check(game.aiGatherTargetForTesting(1)==2 && game.objectHitPoints(2)==health,
              "The parent keeps the unhurt animal until its approach and retries finish");
        if (variant==3) {
            check(game.issueGatherForTesting(1,4) && game.objectTaskReferencesForTesting(2)==0,
                  "A fresh hunt order releases the previous animal during the retries");
        } else if (variant==2) {
            for (int tick=69;tick<=100;++tick) game.update(.075f,{});
            const auto animal=game.spawnObjectForTesting(civilization,833,1,20.5f,19.f);
            for (int tick=101;tick<=195;++tick) game.update(.075f,{});
            check(game.aiGatherTargetForTesting(1)==2,"An empty search waits ten seconds before repeating");
            for (int tick=196;tick<=215;++tick) game.update(.075f,{});
            check(game.aiGatherTargetForTesting(1)==animal,"The next search finds newly visible livestock");
        } else {
            for (int tick=69;tick<=81;++tick) game.update(.075f,{});
            const auto target=game.aiGatherTargetForTesting(1);
            check(target==(variant==1 ? 2u : 4u),
                  "The hunter chooses available livestock after finishing the Nursery approach");
            check(game.objectTaskReferencesForTesting(target)>=1,"The new hunt owns its selected animal");
        }
        for (int tick=0;tick<200 && game.objectCarriedAmount(1)==0;++tick) game.update(.075f,{});
        check(game.objectCarriedAmount(1)>0.f,"The worker resumes slaughter and collection");
    }
    for (int civilization : {1,4,8}) {
        Scenario scene;
        scene.map.width=scene.map.height=40;
        scene.map.tiles.resize(1600);
        scene.nextUnitId=1;
        scene.playerSlotCount=2;
        for (int i=0;i<2;++i) {
            scene.players[i].active=true;
            scene.players[i].human=i==0;
            scene.players[i].civilization=scene.civilizations[i]=civilization;
        }
        Game game(assets);
        std::string error;
        check(game.initScenario(scene,&error),error.c_str());
        const auto hunter=game.spawnObjectForTesting(civilization,83,1,20.28f,20.5f);
        const auto animal=game.spawnObjectForTesting(civilization,833,1,20.5f,20.5f);
        const auto other=game.spawnObjectForTesting(civilization,833,1,20.5f,19.f);
        game.spawnObjectForTesting(civilization,109,1,17.f,22.5f);
        const auto scout=game.spawnObjectForTesting(civilization,550,2,12.5f,15.5f);
        game.setAttackModeForTesting(scout,3);
        check(game.issueGatherForTesting(hunter,animal),"Order the hunter to slaughter its animal");
        const auto start=game.objectPosition(hunter);
        for (int tick=1;tick<=27;++tick) {
            if (tick==3) check(game.damageObjectForTesting(animal,100.f,scout),"The enemy scout spoils the animal");
            game.update(.075f,{});
            if (tick==26) check(game.objectPosition(hunter)==start,
                "The replacement move and attack children finish admission before the hunter steps");
            if (tick==27) check(game.objectPosition(hunter)!=start,
                "The hunter starts pursuing its replacement on the next visit");
            if (tick>=3 && tick<=22) {
                check(game.objectResourceAmount(animal)==0.f && game.aiGatherTargetForTesting(hunter)!=other,
                      "The worker finishes the interrupted strike and checks the empty carcass while it remains visible");
                if (tick==8 || tick==11 || tick==14 || tick==17 || tick==20)
                    check(game.aiGatherTargetForTesting(hunter)==animal,"The worker can still select the dying animal");
            }
        }
        check(game.aiGatherTargetForTesting(hunter)==other && game.objectCarriedAmount(hunter)==0.f,
              "After the empty carcass retires, the worker targets the other animal");
    }
}

static void deliveryQueueCheck(swgb::Assets &assets) {
    swgb::Scenario scene;
    scene.map.width=scene.map.height=40;
    scene.map.tiles.resize(40*40);
    scene.nextUnitId=1;
    scene.playerSlotCount=2;
    scene.civilizations.fill(1);
    for (auto &player:scene.players) player.human=true;
    scene.players[0].active=scene.players[1].active=true;
    swgb::Game game(assets);
    std::string error;
    check(game.initScenario(scene,&error),error.c_str());
    // A one-tile lane between the depot and a tree line, narrowed by a second tree.
    const auto depot=game.spawnObjectForTesting(1,109,1,16.f,16.f);
    const auto row=game.spawnObjectForTesting(0,411,0,19.5f,15.5f);
    const auto near=game.spawnObjectForTesting(0,411,0,18.5f,16.5f);
    check(depot && row && near,"Set up the narrow carbon delivery lane");
    for (int i=-2;i<=3;++i)
        if (i) check(game.spawnObjectForTesting(0,411,0,19.5f,15.5f+i),"Extend the tree line");
    std::array<uint32_t,6> cutters{};
    for (int i=0;i<6;++i) {
        cutters[i]=game.spawnObjectForTesting(1,83,1,13.5f,14.5f+i*.55f);
        check(cutters[i] && game.issueGatherForTesting(cutters[i],i<2 ? near : row),
              "Send both groups through the same lane");
    }
    for (int tick=0;tick<961;++tick) game.update(.075f,{});
    check(game.objectCarriedAmount(cutters[1])>=9.99f && !game.objectCarriedAmount(cutters[2]),
          "A loaded carrier and an empty cutter meet in the lane");
    const auto carbon=game.resource(1,1);
    bool delivered=false,cutting=false;
    for (int tick=0;tick<140;++tick) {
        game.update(.075f,{});
        delivered|=game.objectCarriedAmount(cutters[1])==0.f;
        cutting|=game.objectCarriedAmount(cutters[2])>0.f;
    }
    check(delivered && cutting && game.resource(1,1)>carbon,
          "The follower resumes cutting and the delayed carrier delivers");
}

static void gatherLivestockWaitChecks(swgb::Assets &assets) {
    deliveryQueueCheck(assets);
    shelteredLivestockHuntChecks(assets);
    swgb::Scenario scenario;
    scenario.map.width=scenario.map.height=32;
    scenario.map.tiles.resize(32*32);
    scenario.nextUnitId=1;
    scenario.civilizations.fill(1);
    scenario.players[0].active=scenario.players[0].human=true;
    scenario.players[0].civilization=1;
    swgb::Game game(assets);
    std::string error;
    for (bool yieldAgain : {false,true}) {
        check(game.initScenario(scenario,&error),error.c_str());
        const auto first=game.spawnObjectForTesting(1,293,1,7.f,15.f);
        const auto second=game.spawnObjectForTesting(1,293,1,7.f,16.f);
        const auto worker=game.spawnObjectForTesting(1,293,1,10.f,18.f);
        const auto source=game.spawnObjectForTesting(1,833,1,14.f,18.f);
        check(first && second && worker && source && game.damageObjectForTesting(source,100),
              "Place a carcass and two peers that can interrupt the approach");
        for (int i=0;i<24;++i) game.update(.075f,{});
        check(game.issueGatherForTesting(worker,source),"Start the carcass approach");
        for (int i=0;i<6;++i) game.update(.075f,{});
        check(game.yieldMovingPeerForTesting(worker,first),"Request a yield after the worker's turn");
        game.update(.075f,{});
        const auto held=game.objectPosition(worker);
        for (int i=0;i<6;++i) game.update(.075f,{});
        check(game.objectPosition(worker)==held,"Resuming the approach admits the next step before moving");
        if (yieldAgain)
            check(game.yieldMovingPeerForTesting(worker,second),"Another peer requests a yield on the resume update");
        game.update(.075f,{});
        const auto next=game.objectPosition(worker);
        check(std::abs(next[0]-held[0]-.06f)<.0001f && next[1]==held[1],
              "A worker integrates its admitted step even when asked to yield again");
        game.update(.075f,{});
        check((game.objectPosition(worker)==next)==yieldAgain,"Only the second yield holds the following step");
    }
    for (bool opensEarly : {false,true}) {
        check(game.initScenario(scenario,&error),error.c_str());
        const auto place=[&](int unit,float x,float y) { return game.spawnObjectForTesting(1,unit,1,y,32.f-x); };
        const auto depot=place(109,14.f,16.f);
        const auto source=place(833,16.31012f,15.835457f);
        check(depot && game.damageObjectForTesting(source,100) &&
              game.damageObjectForTesting(place(833,16.30888f,15.1901f),100) &&
              game.damageObjectForTesting(place(833,opensEarly ? 16.46f : 16.34487f,16.46896f),100) &&
              game.damageObjectForTesting(place(833,16.35051f,17.47213f),100),
              "Place the row of carcasses beside the depot");
        for (int i=0;i<24;++i) game.update(.075f,{});
        const auto neighbor=place(293,16.95107f,15.31421f);
        const auto worker=place(293,17.92f,15.65f);
        check(neighbor && game.issueGatherForTesting(worker,source),"Start the unobstructed return leg");
        for (int i=0;i<5;++i) game.update(.075f,{});
        const auto blocker=opensEarly ? place(293,16.87f,16.f) : place(293,16.971054f,15.85763f);
        check(blocker!=0,"Close the remaining work face after the path is installed");
        if (opensEarly) {
            // The detour ends within work range even though a closer route is now available.
            for (int i=0;i<14;++i) game.update(.075f,{});
            check(game.moveObjectForTesting(blocker,20.f,10.f),"Open the direct route during the detour");
            for (int i=0;i<7;++i) game.update(.075f,{});
            const auto endpoint=game.objectPosition(worker);
            for (int i=0;i<4;++i) game.update(.075f,{});
            check(game.objectPosition(worker)==endpoint && game.objectCarriedAmount(worker)>0,
                  "A returning gatherer starts work at the reachable corner without another approach");
            continue;
        }
        for (int i=0;i<6;++i) game.update(.075f,{});
        const auto waiting=game.objectPosition(worker);
        for (int i=0;i<19;++i) {
            game.update(.075f,{});
            check(game.objectPosition(worker)==waiting && game.objectCarriedAmount(worker)==0,
                  "A partial return waits at its last reachable point while the work face is blocked");
        }
        check(game.moveObjectForTesting(blocker,20.f,10.f),"Open the work face");
        for (int i=0;i<20;++i) game.update(.075f,{});
        check(game.objectPosition(worker)!=waiting && game.objectCarriedAmount(worker)>0,
              "The return child resumes harvesting when the work face opens");
    }
    for (int killerMaster : {216,307}) {
        check(game.initScenario(scenario,&error),error.c_str());
        const auto killer=game.spawnObjectForTesting(1,killerMaster,1,16.5f,14.5f);
        const auto gameAnimal=game.spawnObjectForTesting(0,1249,0,16.5f,16.5f);
        const float food=game.objectResourceAmount(gameAnimal);
        check(killer && food>0 && game.damageObjectForTesting(gameAnimal,100.f,killer),
              "Kill large game through the damage handler");
        check(game.objectResourceAmount(gameAnimal)==(killerMaster==216 ? food : 0.f),
              "A hunter preserves the large animal's food and a trooper destroys it");
    }
    for (int attackerMaster : {216,307}) {
        check(game.initScenario(scenario,&error),error.c_str());
        const auto animal=game.spawnObjectForTesting(0,1249,0,16.5f,16.5f);
        const auto attacker=game.spawnObjectForTesting(1,attackerMaster,1,16.5f,14.5f);
        const auto closer=game.spawnObjectForTesting(1,83,1,16.5f,15.5f);
        for (int tick=0;tick<20;++tick) game.update(.075f,{});
        check(!game.attackTargetForTesting(animal),"Large game leaves nearby workers alone before being hit");
        check(game.damageObjectForTesting(animal,1.f,attacker),"Wound a large huntable animal");
        for (int tick=0;tick<12 && !game.attackTargetForTesting(animal);++tick) game.update(.075f,{});
        check(game.attackTargetForTesting(animal)==attacker,"Large game counterattacks the hunter or trooper that wounded it");
        check(game.damageObjectForTesting(animal,1.f,closer),"Wound the animal with a second worker");
        for (int tick=0;tick<4;++tick) game.update(.075f,{});
        check(game.attackTargetForTesting(animal)==attacker,"Large game finishes its current attack when a closer worker hits it");
    }
    {
        check(game.initScenario(scenario,&error),error.c_str());
        const auto cc=game.spawnObjectForTesting(1,109,1,14.f,14.f);
        const auto animal=game.spawnObjectForTesting(0,1249,0,17.f,14.f);
        const auto hunter=game.spawnObjectForTesting(1,216,1,21.f,14.f);
        check(game.damageObjectForTesting(animal,1.f,cc) && game.damageObjectForTesting(animal,1.f,hunter),
              "Wound the animal from the Command Center and a more distant hunter");
        for (int tick=0;tick<8;++tick) game.update(.075f,{});
        check(!game.attackTargetForTesting(animal),"Large game filters the nearest attacker after ranking candidates");
    }
    {
        check(game.initScenario(scenario,&error),error.c_str());
        const auto hunter=game.spawnObjectForTesting(1,83,1,16.5f,14.5f);
        const auto animal=game.spawnObjectForTesting(0,1249,0,16.5f,16.5f);
        const float initialHealth=game.objectHitPoints(hunter);
        check(game.issueGatherForTesting(hunter,animal),"Order a worker to hunt large game");
        for (int tick=0;tick<600 && game.objectHitPoints(hunter)==initialHealth;++tick) game.update(.075f,{});
        check(game.objectHitPoints(hunter)<initialHealth,"Large game strikes the worker who hunts it");
    }
    for (int preyMaster : {48,1469,1471,1473}) {
        check(game.initScenario(scenario,&error),error.c_str());
        const auto prey=game.spawnObjectForTesting(0,preyMaster,0,16.5f,16.5f);
        const auto shooter=game.spawnObjectForTesting(1,307,1,16.5f,13.5f);
        check(game.damageObjectForTesting(prey,1.f,shooter),"Wound a flee-class animal with an attack graphic");
        for (int tick=0;tick<36 && game.objectPosition(prey)[1]<16.75f;++tick) game.update(.075f,{});
        check(game.objectPosition(prey)[1]>=16.75f && !game.attackTargetForTesting(prey),
              "Wounded flee-class animals run away even when their master has a weapon");
    }
    for (int model:{48,1469,1471,1473,1475}) {
        swgb::Scenario field=scenario;
        field.map.width=field.map.height=40;
        field.map.tiles.resize(1600);
        field.playerSlotCount=2;
        field.players[1].active=field.players[1].human=true;
        field.players[1].civilization=1;
        check(game.initScenario(field,&error),error.c_str());
        const auto west=game.spawnObjectForTesting(1,83,1,13.7f,15.5f);
        const auto south=game.spawnObjectForTesting(1,83,1,16.7f,13.1f);
        const auto prey=game.spawnObjectForTesting(0,model,0,16.5f,15.5f);
        const float health=game.objectHitPoints(prey);
        check(west && south && prey && game.issueGatherForTesting(west,prey),"Order a worker to hunt Gaia prey");
        for (int tick=0;tick<7;++tick) game.update(.075f,{});
        const float firstHealth=game.objectHitPoints(prey);
        const auto initialGoal=game.pointMovementDestinationForTesting(prey);
        check(firstHealth<health && firstHealth>0.f && initialGoal[0]>16.5f &&
              std::abs(initialGoal[1]-15.5f)<.00001f,"The first worker bolt starts a real escape away from the hunt");
        check(game.issueGatherForTesting(south,prey),"A second hunter approaches from the side");
        for (int tick=0;tick<20 && game.objectHitPoints(prey)==firstHealth;++tick) game.update(.075f,{});
        check(game.objectHitPoints(prey)>0.f && game.objectHitPoints(prey)<firstHealth &&
              game.projectilesLaunchedForTesting()==2,"The second worker bolt wounds the prey during its escape");
        for (int tick=0;tick<8 && game.pointMovementDestinationForTesting(prey)==initialGoal;++tick) game.update(.075f,{});
        const auto goal=game.pointMovementDestinationForTesting(prey);
        const auto position=game.objectPosition(prey);
        const auto first=game.objectPosition(west),second=game.objectPosition(south);
        const float x=2.f*position[0]-first[0]-second[0],y=2.f*position[1]-first[1]-second[1];
        const float length=std::hypot(x,y);
        const float distance=2.f*assets.dat().civs[0].units[size_t(model)].speed;
        check(game.tacticalMovementStateForTesting(prey)==3 && goal[1]>initialGoal[1] &&
              std::abs(goal[0]-position[0]-x/length*distance)<.025f &&
              std::abs(goal[1]-position[1]-y/length*distance)<.025f &&
              !game.attackTargetForTesting(prey),"Gaia prey starts a fresh escape away from both real hunters");
    }
    {
        check(game.initScenario(scenario,&error),error.c_str());
        const auto depot=game.spawnObjectForTesting(1,109,1,16.f,16.f);
        const auto tree=game.spawnObjectForTesting(0,350,0,20.5f,17.5f);
        const auto cutter=game.spawnObjectForTesting(1,83,1,20.f,17.5f);
        check(game.issueGatherForTesting(cutter,tree),"Assign a cutter for the depot approach");
        for (int tick=0;tick<2000 && !game.objectCarriedAmount(cutter);++tick) game.update(.075f,{});
        game.setWorkerCargoForTesting(cutter,1,9.99f);
        game.update(.075f,{});
        game.update(.075f,{});
        const auto builder=game.spawnObjectForTesting(1,83,1,11.613f,15.818f);
        const auto foundation=game.spawnFoundationForTesting(1,70,1,7,13,{builder});
        const std::vector<std::array<float,2>> regions{{11.5f,15.5f},{18.5f,15.5f},{16.f,16.f}};
        check(game.moveObjectForTesting(cutter,11.003f,15.445f) &&
              game.restoreMovementRouteForTesting(cutter,16,16,regions,depot,0.f,regions),"Restore the occupied depot route");
        const std::vector<std::array<float,2>> crossing{{10.5f,14.5f},{7.f,13.f}};
        check(foundation && game.restoreMovementRouteForTesting(builder,7,13,crossing,foundation,0.f,crossing),"Cross the delivery route");
        for (int tick=0;tick<3;++tick) game.update(.075f,{});
        const auto contact=game.objectPosition(cutter),waiting=game.objectPosition(builder);
        for (int tick=0;tick<6;++tick) game.update(.075f,{});
        const auto passing=game.objectPosition(cutter);
        check(std::abs(passing[0]-contact[0]-.36f)<.001f && std::abs(passing[1]-contact[1])<.003f &&
              game.objectPosition(builder)==waiting,
              "The carrier skips the occupied turn on its own tile while the builder yields");
        game.update(.075f,{});
        const auto resumed=game.objectPosition(builder);
        check(std::abs(resumed[0]-waiting[0]+.06f)<.001f && std::abs(resumed[1]-waiting[1])<.001f,
              "The builder resumes on the replanned leg after the carrier passes");
        for (int tick=0;tick<80 && game.objectCarriedAmount(cutter)>0.f;++tick) game.update(.075f,{});
        check(game.objectCarriedAmount(cutter)==0.f,"The crossing preserves the cutter's delivery");
    }
    for (bool withLivestock : {false,true}) {
        swgb::Scenario depotScene=scenario;
        depotScene.map.width=depotScene.map.height=40;
        depotScene.map.tiles.resize(40*40);
        check(game.initScenario(depotScene,&error),error.c_str());
        const auto depot=game.spawnObjectForTesting(1,109,1,20.f,20.f);
        const auto tree=game.spawnObjectForTesting(0,350,0,24.5f,21.5f);
        const auto cutter=game.spawnObjectForTesting(1,83,1,24.f,21.5f);
        check(game.issueGatherForTesting(cutter,tree),"Assign a cutter for the depot approach");
        for (int tick=0;tick<2000 && !game.objectCarriedAmount(cutter);++tick) game.update(.075f,{});
        game.setWorkerCargoForTesting(cutter,1,9.99f);
        game.update(.075f,{});
        game.update(.075f,{});
        if (withLivestock) game.spawnObjectForTesting(0,833,0,17.6442413f,20.f);
        game.moveObjectForTesting(cutter,17.39421f,19.449997f);
        game.restoreMovementRouteForTesting(cutter,20.f,20.f,{{18.194237f,19.449997f},{20.f,20.f}},depot,0.f);
        for (int tick=0;tick<7;++tick) game.update(.075f,{});
        check(withLivestock ? game.objectCarriedAmount(cutter)==10.f : game.objectCarriedAmount(cutter)==0.f,
              "A grazing herd contact delays delivery until the cutter takes its direct depot step");
        game.update(.075f,{});
        check(game.objectCarriedAmount(cutter)==0.f,"The cutter unloads at the depot");
    }
    {
        check(game.initScenario(scenario,&error),error.c_str());
        const auto hunter=game.spawnObjectForTesting(1,83,1,16.5f,12.5f);
        const auto prey=game.spawnObjectForTesting(0,1365,0,16.5f,18.5f);
        check(hunter && prey && game.issueGatherForTesting(hunter,prey),"Assign a hunter to a live Eopie");
        for (int tick=0;tick<200 && !game.projectilesLaunchedForTesting();++tick) game.update(.075f,{});
        const float gap=game.objectPosition(prey)[1]-game.objectPosition(hunter)[1];
        check(game.projectilesLaunchedForTesting()==1 && gap>3.f && gap<=3.5f &&
              game.objectHitPoints(prey)==5.f,"The worker fires from its hunter master's range before the bolt hits");
        for (int tick=0;tick<20 && game.objectHitPoints(prey)==5.f;++tick) game.update(.075f,{});
        check(game.objectHitPoints(prey)>0.f && game.objectHitPoints(prey)<5.f,
              "The hunter's projectile damages the live animal");
        for (int tick=0;tick<300 && game.objectCarriedAmount(hunter)<=0.f;++tick) game.update(.075f,{});
        check(game.projectilesLaunchedForTesting()>=2 && game.resourceDeathStateForTesting(prey)==5 &&
              game.objectCarriedAmount(hunter)>0.f,"After shooting, the worker approaches and harvests the same animal");
    }
    {
        check(game.initScenario(scenario,&error),error.c_str());
        const auto hunter=game.spawnObjectForTesting(1,216,1,16.5f,14.5f);
        const auto prey=game.spawnObjectForTesting(0,1365,0,16.5f,16.5f);
        auto impactState=game.legacyRandomForTesting();
        const auto ownerSeed=swgb::genieRandomDraw(impactState);
        check(hunter && prey && game.damageObjectForTesting(prey,1.f,hunter),"A surviving Eopie receives a threat");
        check(game.legacyRandomForTesting()==ownerSeed,
              "A nonlethal hit on neutral wild game sends the immediate owner notification before flight");
        check(game.tacticalMovementStateForTesting(prey)==-1,"Damage leaves the escape order to the animal's owner update");
        game.update(.075f,{});
        const auto goal=game.pointMovementDestinationForTesting(prey);
        check(game.tacticalMovementStateForTesting(prey)==3 && std::abs(goal[0]-16.5f)<.00001f &&
              std::abs(goal[1]-17.98f)<.00001f,"The animal requests two seconds of travel directly away from its attacker");
        game.update(.075f,{});
        check(game.tacticalMovementStateForTesting(prey)==4 && game.objectPosition(prey)[1]==16.5f,
              "The animal turns to its destination before taking a step");
        game.update(.075f,{});
        const auto moving=game.objectPosition(prey);
        check(std::abs(moving[1]-16.5555f)<.00001f,"The first escape step uses the animal's movement speed");
        game.damageObjectForTesting(prey,1.f,hunter);
        for (int tick=0;tick<8 && game.pointMovementDestinationForTesting(prey)==goal;++tick) game.update(.075f,{});
        const float y=game.objectPosition(prey)[1];
        const auto renewed=game.pointMovementDestinationForTesting(prey);
        check(game.tacticalMovementStateForTesting(prey)==3 && y>moving[1] &&
              std::abs(renewed[0]-goal[0])<.00001f && std::abs(renewed[1]-y-1.48f)<.00001f,
              "A repeated hit starts a fresh escape from the position reached by the old movement child");
        game.update(.075f,{});
        check(game.tacticalMovementStateForTesting(prey)==4,"The replacement escape is ready to walk");
        game.damageObjectForTesting(prey,5.f,hunter);
        game.update(.075f,{});
        check(game.resourceDeathStateForTesting(prey)==4 && std::abs(game.objectPosition(prey)[1]-y-.0555f)<.00001f,
              "A lethally hit moving animal finishes its admitted step before the death animation");
    }
    {
        auto encounter=scenario;
        swgb::ScenarioUnit animal;
        animal.unitId=1365;animal.player=0;animal.spawnId=1;animal.state=2;
        animal.x=15.5f;animal.y=16.5f;
        encounter.units={animal};
        encounter.nextUnitId=2;
        check(game.initScenario(encounter,&error),error.c_str());
        const auto prey=animal.spawnId;
        const auto hunter=game.spawnObjectForTesting(1,216,1,16.5f,14.5f);
        check(hunter && game.damageObjectForTesting(prey,1.f,hunter),"Start a sustained escape");
        for (int tick=0;tick<6;++tick) game.update(.075f,{});
        const auto start=game.idleRandomFieldsForTesting(prey);
        check(start[1]>0 && game.tacticalMovementStateForTesting(prey)==4,"An escaping Eopie has a running timer");
        for (int tick=0;tick<18 && game.idleRandomFieldsForTesting(prey)[0]==start[0];++tick)
            game.update(.075f,{});
        const auto renewed=game.idleRandomFieldsForTesting(prey);
        check(game.tacticalMovementStateForTesting(prey)==4 && renewed[0]>=start[0]+start[1] &&
              renewed[1]>=750 && renewed[1]<1250,
              "Passive prey renews its secondary timer during flight");
    }
    {
        check(game.initScenario(scenario,&error),error.c_str());
        const auto hunter=game.spawnObjectForTesting(1,216,1,16.5f,14.5f);
        const auto prey=game.spawnObjectForTesting(0,1365,0,16.5f,16.5f);
        const auto neighbor=game.spawnObjectForTesting(0,1365,0,17.06f,18.55f);
        check(hunter && prey && neighbor && game.damageObjectForTesting(prey,1.f,hunter),"Place another Eopie at the corner of the requested escape point");
        game.update(.075f,{});
        const auto goal=game.pointMovementDestinationForTesting(prey);
        check(game.tacticalMovementStateForTesting(prey)==3 && (std::abs(goal[0]-16.5f)>.5f || std::abs(goal[1]-17.98f)>.5f),
              "The animal displaces an escape destination that overlaps another animal's rectangular footprint");
    }
    {
        check(game.initScenario(scenario,&error),error.c_str());
        const auto hunter=game.spawnObjectForTesting(1,216,1,16.5f,17.5f);
        const auto prey=game.spawnObjectForTesting(0,1365,0,16.5f,16.5f);
        auto impactState=game.legacyRandomForTesting();
        const auto ownerSeed=swgb::genieRandomDraw(impactState);
        check(hunter && prey && game.damageObjectForTesting(prey,5.f,hunter),"A hunter kills an Eopie");
        check(game.legacyRandomForTesting()==ownerSeed,
              "A lethal hit on passive wild game sends the same immediate owner notification");
        const float food=game.objectResourceAmount(prey);
        check(food>0 && game.resourceDeathStateForTesting(prey)==2,"The Eopie retains its food and identity at impact");
        game.update(.075f,{});
        check(game.resourceDeathStateForTesting(prey)==4,"The Eopie's owner starts its death animation");
        for (int i=0;i<30 && game.resourceDeathStateForTesting(prey)==4;++i) game.update(.075f,{});
        check(game.resourceDeathStateForTesting(prey)==5 && game.objectResourceAmount(prey)==food,
              "The hunted animal retains its food until its death animation finishes");
        game.update(.075f,{});
        check(game.objectResourceAmount(prey)<food,"The original Eopie object loses food as its carcass decays");
    }
    {
        check(game.initScenario(scenario,&error),error.c_str());
        const auto place=[&](int master,float x,float y) {
            return game.spawnObjectForTesting(1,master,1,y,32.f-x);
        };
        const auto prey=place(833,8.6217f,18.3677f);
        game.damageObjectForTesting(prey,100);
        game.update(.075f,{});
        place(109,10.f,16.f);
        place(833,10.f,13.6442f);
        place(833,7.6901f,16.2310f);
        place(833,12.4010f,16.5409f);
        place(833,9.5304f,18.3489f);
        const auto hunter=place(293,11.2348f,13.7482f);
        game.update(.075f,{});
        check(game.issueGatherForTesting(hunter,prey),"Hunter takes the regional route back to the carcass");
        for (int step=0;step<30;++step) game.update(.075f,{});
        const auto position=game.objectPosition(hunter);
        check(std::abs(32.f-position[1]-12.2f)<.001f && position[0]>14.4f,
              "The hunter follows the depot edge when a widened regional search remains blocked");
    }
    {
        auto field=scenario;
        field.map.width=field.map.height=120;
        field.map.tiles.resize(120*120);
        check(game.initScenario(field,&error),error.c_str());
        const auto place=[&](int master,float x,float y) {
            return game.spawnObjectForTesting(1,master,1,y,120.f-x);
        };
        const auto tree=game.spawnObjectForTesting(0,350,0,31.5f,36.5f);
        const auto helper=place(83,83.5f,30.75f);
        check(game.issueGatherForTesting(helper,tree),"Prepare the felled tree");
        for (int tick=0;tick<800 && !game.objectFelled(tree);++tick) game.update(.075f,{});
        check(game.objectFelled(tree) && game.stopUnitForTesting(helper) &&
              game.moveObjectForTesting(helper,30.f,44.f),"Clear the felled tree");
        place(70,84.f,33.f);
        const auto cutter=place(293,84.35886f,31.71698f);
        check(game.issueGatherForTesting(cutter,tree),"Start cutting just outside the stump");
        for (int tick=0;tick<3;++tick) game.update(.075f,{});
        const auto p=game.physicalPositionForTesting(cutter);
        check(std::hypot(p[0]-84.2425f,p[1]-31.6876f)<.002f && !game.objectCarriedAmount(cutter),
              "A new cutter walks to the stump before gathering carbon");
        for (int tick=0;tick<6;++tick) game.update(.075f,{});
        check(game.objectCarriedAmount(cutter)>0.f,"Gather carbon once the approach finishes");
    }
    {
        auto field=scenario;
        field.map.width=field.map.height=120;
        field.map.tiles.resize(120*120);
        check(game.initScenario(field,&error),error.c_str());
        const auto place=[&](int master,float x,float y) {
            return game.spawnObjectForTesting(1,master,1,y,120.f-x);
        };
        const auto prey=place(833,83.47940f,22.602962f);
        const auto other=place(833,84.27993f,22.681202f);
        game.damageObjectForTesting(other,100);
        game.damageObjectForTesting(prey,100);
        game.update(.075f,{});
        place(109,83.f,25.f);
        game.spawnObjectForTesting(0,349,0,21.5f,34.5f);
        place(293,84.85323f,22.737043f);
        const auto peer=place(293,81.f,21.8f);
        const auto hunter=place(83,85.25f,27.3f);
        game.update(.075f,{});
        check(game.issueGatherForTesting(hunter,prey),"Approach the hunt from behind the command center");
        for (int tick=0;tick<108;++tick) game.update(.075f,{});
        check(game.issuePointMoveForTesting(peer,21.8f,120.f-83.8f),"Cross the approach to force a local retry");
        bool loaded=false,clear=true,delivered=false;
        for (int tick=0;tick<550;++tick) {
            game.update(.075f,{});
            const float carried=game.objectCarriedAmount(hunter);
            if (carried>=9.9f) loaded=true;
            if (!loaded) continue;
            const auto p=game.physicalPositionForTesting(hunter);
            if (std::abs(p[0]-84.27993f)<.35f && std::abs(p[1]-22.681202f)<.35f) clear=false;
            if (carried==0.f) {
                delivered=true;
                break;
            }
        }
        check(clear && delivered,"A hunter with a pending retry delivers without crossing the adjacent carcass");
    }
    {
        auto field=scenario;
        field.map.width=field.map.height=120;
        field.map.tiles.resize(120*120);
        check(game.initScenario(field,&error),error.c_str());
        const auto place=[&](int master,float x,float y) {
            return game.spawnObjectForTesting(1,master,1,y,120.f-x);
        };
        const auto prey=place(833,16.249f,83.47213f);
        place(833,16.25f,84.35152f);
        place(833,15.55f,84.314438f);
        const auto hunter=place(293,14.41f,84.745758f);
        place(109,14.f,82.f);
        check(game.queueAiGatherForTesting(hunter,prey),"Assign a hunter behind two grazing animals");
        for (int step=0;step<90 && game.objectCarriedAmount(hunter)==0.f;++step) game.update(.075f,{});
        const auto stopped=game.physicalPositionForTesting(hunter);
        check(game.objectCarriedAmount(hunter)>0.f && stopped[0]==16.8f &&
              std::abs(stopped[1]-83.801514f)<.00001f,
              "The hunter gathers from the exact corner of the animal's expanded footprint");
    }
    {
        check(game.initScenario(scenario,&error),error.c_str());
        const auto place=[&](int master,float x,float y) {
            return game.spawnObjectForTesting(1,master,1,y,32.f-x);
        };
        const auto north=place(833,15.f,12.f), south=place(833,17.f,19.f);
        game.damageObjectForTesting(north,100);
        game.damageObjectForTesting(south,100);
        game.update(.075f,{});
        place(109,16.f,16.f);
        const auto outward=place(293,16.25f,18.75f);
        const auto returning=place(293,15.75f,11.5f);
        const auto trailing=place(293,15.875f,12.625f);
        check(game.issueGatherForTesting(outward,north),"First hunter leaves the depot");
        for (int tick=0;tick<6;++tick) game.update(.075f,{});
        check(game.issueGatherForTesting(returning,south),"Second hunter approaches the opposite carcass");
        for (int tick=6;tick<11;++tick) game.update(.075f,{});
        check(game.issueGatherForTesting(trailing,south),"Third hunter joins the same lane");
        for (int tick=11;tick<=107;++tick) game.update(.075f,{});
        const auto held=game.objectPosition(trailing), first=game.objectPosition(outward);
        for (int tick=108;tick<=112;++tick) game.update(.075f,{});
        check(game.objectPosition(trailing)==held && game.objectPosition(outward)!=first,
              "A new crossing contact refreshes the wait of the hunter already yielding");
        game.update(.075f,{});
        check(game.objectPosition(trailing)!=held,"The hunter resumes when the refreshed wait expires");
    }
    {
        auto clearing=scenario;
        clearing.map.width=clearing.map.height=120;
        clearing.map.tiles.resize(120*120);
        check(game.initScenario(clearing,&error),error.c_str());
        const auto place=[&](int owner,int master,float x,float y) {
            return game.spawnObjectForTesting(owner,master,owner,y,120.f-x);
        };
        place(1,109,47,13);
        const auto tree=place(0,350,53.5f,17.5f);
        const auto blocker=place(1,83,52.74f,17.5f);
        check(game.issueGatherForTesting(blocker,tree),"Fell the tree beside the regional waypoint");
        for (int tick=0;tick<800 && !game.objectFelled(tree);++tick) game.update(.075f,{});
        check(game.objectFelled(tree) && game.stopUnitForTesting(blocker) &&
              game.moveObjectForTesting(blocker,17.5f,120.f-52.74f),"Hold the last waypoint beside the stump");
        const auto cutter=place(1,83,45.491f,15.975f);
        check(game.setWorkerCargoForTesting(cutter,1,3.3f) && game.issueGatherForTesting(cutter,tree),
              "Send a cutter carrying timber back to the stump");
        for (int tick=0;tick<=131;++tick) {
            if (tick==130) check(game.moveObjectForTesting(blocker,20.5f,120.f-52.74f),"Clear the last regional waypoint");
            game.update(.075f,{});
            const auto pose=game.physicalPositionForTesting(cutter);
            if (tick>=118 && tick<=130)
                check(std::hypot(pose[0]-52.217155f,pose[1]-17.217157f)<.00001f,
                      "The cutter retries the obstructed waypoint from the same clipped position");
            if (tick==131)
                check(std::hypot(pose[0]-52.259583f,pose[1]-17.259584f)<.00001f,
                      "The first admitted movement returns to the regional waypoint");
        }
    }
    {
        auto clearing=scenario;
        clearing.map.width=clearing.map.height=120;
        clearing.map.tiles.resize(120*120);
        check(game.initScenario(clearing,&error),error.c_str());
        const auto place=[&](int owner,int master,float x,float y) {
            return game.spawnObjectForTesting(owner,master,owner,y,120.f-x);
        };
        place(1,109,14,82);
        const auto stump=place(0,350,20.5f,85.5f), helper=place(1,83,20.5f,84.75f);
        check(game.issueGatherForTesting(helper,stump),"Fell the tree beside the approach corner");
        for (int tick=0;tick<800 && !game.objectFelled(stump);++tick) game.update(.075f,{});
        check(game.objectFelled(stump) && game.stopUnitForTesting(helper) &&
              game.moveObjectForTesting(helper,78.f,108.f),"Clear the approach to the felled tree");
        const auto cutter=place(1,83,18.5f,84.95f);
        check(game.setWorkerCargoForTesting(cutter,1,3.3f) && game.issueGatherForTesting(cutter,stump),
              "Send a cutter carrying timber to the stump");
        game.update(.075f,{});
        check(game.moveObjectForTesting(cutter,84.9520721f,120.f-19.6421871f) &&
              game.restoreMovementRouteForTesting(cutter,85.5f,99.5f,
                  {{84.9343109f,120.f-19.7439766f},{85.5f,98.5f},{85.5f,99.5f}},stump,0.f),
              "Restore a route whose outgoing segment crosses the stump");
        game.update(.075f,{});
        const auto approach=game.physicalPositionForTesting(cutter);
        check(std::hypot(approach[0]-19.7012939f,approach[1]-84.9417572f)<.00002f,
              "The cutter advances along the clear incoming segment before the turn");
        game.update(.075f,{});
        const auto stopped=game.physicalPositionForTesting(cutter);
        check(std::hypot(stopped[0]-19.7439766f,stopped[1]-84.9343109f)<.00002f,
              "Contact on the outgoing segment stops the cutter at the corner");
    }
    {
        check(game.initScenario(scenario,&error),error.c_str());
        const auto place=[&](int owner,int master,float x,float y) {
            return game.spawnObjectForTesting(owner,master,owner,y,32.f-x);
        };
        const auto stump=place(0,350,15.5f,16.5f), helper=place(1,83,15.5f,15.75f);
        check(game.issueGatherForTesting(helper,stump),"Fell the tree for a returning cutter");
        for (int tick=0;tick<800 && !game.objectFelled(stump);++tick) game.update(.075f,{});
        check(game.objectFelled(stump) && game.stopUnitForTesting(helper) &&
              game.moveObjectForTesting(helper,5.f,5.f),"Clear the worker who felled the tree");
        place(1,83,16.212158f,16.430529f);
        const auto cutter=place(1,83,16.785065f,15.510645f);
        game.setWorkerCargoForTesting(cutter,1,3.3f);
        check(game.issueGatherForTesting(cutter,stump),"Return to the stump around another worker");
        for (int tick=0;tick<12;++tick) game.update(.075f,{});
        const auto pos=game.objectPosition(cutter);
        check(std::abs(32.f-pos[1]-16.20792f)<.002f && std::abs(pos[0]-15.82621f)<.002f,
              "The cutter takes the clear step toward the stump after the tangent hits its corner");
    }
    {
        auto clearing=scenario;
        clearing.map.width=clearing.map.height=120;
        clearing.map.tiles.resize(120*120);
        check(game.initScenario(clearing,&error),error.c_str());
        const auto place=[&](int owner,int master,float x,float y) {
            return game.spawnObjectForTesting(owner,master,owner,y,120.f-x);
        };
        const auto stump=place(0,350,65.5f,8.5f),helper=place(1,83,65.5f,7.75f);
        check(game.issueGatherForTesting(helper,stump),"Fell the tree beside the occupied approach");
        for (int tick=0;tick<800 && !game.objectFelled(stump);++tick) game.update(.075f,{});
        check(game.objectFelled(stump) && game.stopUnitForTesting(helper) &&
              game.moveObjectForTesting(helper,5.f,5.f),"Clear the worker who felled the tree");
        place(1,83,65.5f,9.25999832f);
        const auto cutter=place(1,83,65.90000153f,12.f);
        check(game.setWorkerCargoForTesting(cutter,1,3.3f) && game.issueGatherForTesting(cutter,stump),
              "Send a cutter carrying timber to the stump");
        game.update(.075f,{});
        const float side=120.f-65.90000153f;
        check(game.moveObjectForTesting(cutter,11.5f,54.5f),"Start at the intermediate regional waypoint");
        check(game.objectRegionLegForTesting(cutter,stump,9.5f,54.5f,0.f)==
                  std::vector<std::array<float,2>>{{9.65999794f,side},{9.5f,side}},
              "Equal rounded path scores select the original side of the occupied approach");
        check(game.moveObjectForTesting(cutter,9.31999874f,side) &&
              game.restoreMovementRouteForTesting(cutter,8.5f,54.5f,
                  {{8.85999870f,side},{8.5f,54.5f}},stump,0.f),
              "Restore the tangent around the worker already gathering from the stump");
        for (int tick=0;tick<4;++tick) game.update(.075f,{});
        check(game.physicalPositionForTesting(cutter)==std::array<float,2>{65.90000153f,9.25999832f} &&
              game.objectCarriedAmount(cutter)>3.3f,
              "When the direct step hits a peer, the returning cutter gathers from the tangent");
    }
    {
        auto clearing=scenario;
        clearing.map.width=clearing.map.height=120;
        clearing.map.tiles.resize(120*120);
        check(game.initScenario(clearing,&error),error.c_str());
        const auto place=[&](int owner,int master,float x,float y) {
            return game.spawnObjectForTesting(owner,master,owner,y,120.f-x);
        };
        const auto stump=place(0,350,53.5f,17.5f),helper=place(1,83,53.5f,16.75f);
        check(game.issueGatherForTesting(helper,stump),"Fell the tree for a collector approaching from the side");
        for (int tick=0;tick<800 && !game.objectFelled(stump);++tick) game.update(.075f,{});
        check(game.objectFelled(stump) && game.stopUnitForTesting(helper) &&
              game.moveObjectForTesting(helper,17.5f,120.f-52.800804f),"Place another worker beside the stump");
        const auto cutter=place(1,83,50.5f,17.5f);
        check(game.setWorkerCargoForTesting(cutter,1,3.3f) && game.issueGatherForTesting(cutter,stump),
              "Send a returning cutter toward the occupied tree");
        game.update(.075f,{});
        check(game.moveObjectForTesting(cutter,17.5f,67.5f) &&
              game.restoreMovementRouteForTesting(cutter,17.5f,66.5f,
                  {{17.1f,67.5f},{17.1f,120.f-53.200806f}},stump,0.f),
              "Restore the local approach alongside the other worker");
        for (int tick=0;tick<12;++tick) game.update(.075f,{});
        check(game.physicalPositionForTesting(cutter)==std::array<float,2>{52.800006866f,17.100000381f},
              "The cutter reaches the stump on its fifth step along the tangent");
        game.update(.075f,{});
        check(game.physicalPositionForTesting(cutter)==std::array<float,2>{52.800006866f,17.100000381f},
              "The cutter stops without a sixth step through the stump");
        for (int tick=0;tick<2;++tick) game.update(.075f,{});
        check(game.objectCarriedAmount(cutter)>3.3f,"The cutter resumes gathering from the tangent");
    }
    {
        swgb::Scenario field;
        field.map.width=field.map.height=120;
        field.map.tiles.resize(120*120);
        field.nextUnitId=1;
        field.playerSlotCount=2;
        field.civilizations.fill(1);
        swgb::Game herd(assets);
        check(herd.initScenario(field,&error) && herd.loadAiSourceForTesting(2,"herd","",{},&error),
              "Set up a collector returning to a moving herd");
        const auto place=[&](int owner,int master,float x,float y) {
            return herd.spawnObjectForTesting(owner?1:0,master,owner,y,120.f-x);
        };
        place(2,109,47,13);
        const auto animal=place(0,833,52.5f,1.5f);
        place(2,550,54.5f,1.5f);
        for (int tick=0;tick<40;++tick) herd.update(.075f,{});
        check(herd.objectPlayer(animal)==2 && herd.damageObjectForTesting(animal,100),
              "Slaughter the animal while it is walking home");
        for (int tick=0;tick<24;++tick) herd.update(.075f,{});
        check(herd.physicalPositionForTesting(animal)[0]!=120.f-herd.objectPosition(animal)[1],
              "Projecting the carcass onto the rotated map loses precision");
        const auto worker=place(2,83,58.5f,7.5f);
        check(herd.queueAiGatherForTesting(worker,animal),"Send a collector across a region boundary");
        const std::array<float,2> turn{55.5f,4.5f};
        for (int tick=0;tick<80 && herd.physicalPositionForTesting(worker)!=turn;++tick) herd.update(.075f,{});
        check(herd.physicalPositionForTesting(worker)==turn,
              "The collector reaches the final regional turn");
        for (int tick=0;tick<3;++tick) herd.update(.075f,{});
        check(herd.physicalPositionForTesting(worker)==std::array<float,2>{55.332611084f,4.433804989f},
              "The clipped approach steers toward the physical carcass position");
    }
    {
        swgb::Scenario field;
        field.map.width=field.map.height=40;
        field.map.tiles.resize(40*40);
        field.nextUnitId=1;
        field.playerSlotCount=2;
        field.civilizations.fill(1);
        swgb::Game herd(assets);
        check(herd.initScenario(field,&error) && herd.loadAiSourceForTesting(2,"herd","",{},&error),
              "Set up an AI herd at a shared Command Center entrance");
        const auto place=[&](int owner,int master,float x,float y) {
            return herd.spawnObjectForTesting(owner?1:0,master,owner,y,40.f-x);
        };
        place(2,109,20,20);
        for (float x : {21.5f,18.5f,17.5f}) place(0,594,x,27.5f);
        const auto animal=place(0,594,19.5f,27.5f);
        place(2,550,20,28.5f);
        for (int tick=0;tick<158;++tick) herd.update(.075f,{});
        const auto pos=herd.objectPosition(animal);
        check(std::abs(40.f-pos[1]-18.222622f)<.000006f && std::abs(pos[0]-22.269335f)<.000006f,
              "Livestock turn toward the retained waypoint on their final step beside another animal");
    }
    for (float homeX : {8.f, 17.f, 0.f}) {
        check(game.initScenario(scenario,&error),error.c_str());
        if (homeX) check(game.spawnObjectForTesting(1,109,1,homeX,16.f)!=0,"Livestock home fixture spawns");
        const auto worker=game.spawnObjectForTesting(1,83,1,21.f,17.f);
        const auto livestock=game.spawnObjectForTesting(1,833,1,21.f,16.f);
        check(worker && livestock && game.issueGatherForTesting(worker,livestock),"Assign a worker to owned livestock");
        const auto start=game.objectPosition(worker), animalStart=game.objectPosition(livestock);
        const float health=game.objectHitPoints(livestock);
        if (homeX==8.f) {
            const auto *signal=assets.dat().graphic(10481); // Civ 1 livestock task's proceeding graphic.
            check(signal && signal->frameDuration>0,"Livestock signal animation is available");
            game.update(.075f,{});
            check(std::abs(game.objectAnimationForTesting(worker)[0]-.075f)<.00001f,
                  "Worker finishes the approach before installing the herd signal");
            game.update(.075f,{});
            const float signalFrame=game.objectAnimationForTesting(worker)[0]/signal->frameDuration;
            check(std::abs(std::round(signalFrame)-signalFrame)<.00001f,
                  "Entering the herd wait installs the signal at a whole animation frame");
            for (int step=0;step<6;++step) game.update(.1f,{});
            check(game.objectPosition(livestock)[0]<animalStart[0] && game.objectPosition(worker)==start &&
                  game.objectHitPoints(livestock)==health,"Worker waits while owned livestock walks home");
            bool installedSnapshot=false;
            for (int step=0;step<65 && game.objectPosition(worker)==start;++step) {
                const int precedingGraphic=game.objectGraphicForTesting(worker);
                const auto before=game.objectPosition(livestock);
                game.update(.1f,{});
                for (const auto &unit:game.movingObjects()) {
                    if (unit.spawnId==worker && game.objectPosition(worker)==start &&
                        unit.targetX==before[0] && unit.targetY==before[1]) {
                        check(precedingGraphic==10481,"Worker retains its herd signal until the pursuit sprite is installed");
                        installedSnapshot=true;
                    }
                }
            }
            check(installedSnapshot,"Livestock pursuit installs the target snapshot one update before the worker moves");
            check(game.objectPosition(worker)!=start && game.objectHitPoints(livestock)==health,
                  "Worker resumes its approach when livestock moves beyond contact range");
            const int walking=game.objectGraphicForTesting(worker);
            bool retainedWalk=false;
            for (int step=0;step<240 && !retainedWalk;++step) {
                const auto before=game.objectPosition(worker);
                game.update(.075f,{});
                const auto moving=game.movingObjects();
                const bool workerMoving=std::any_of(moving.begin(),moving.end(),[&](const auto &o){ return o.spawnId==worker; });
                retainedWalk=!workerMoving && game.objectPosition(worker)==before && game.objectGraphicForTesting(worker)==walking;
            }
            check(retainedWalk,"Worker retains the walking graphic while the gather parent consumes the completed pursuit");
        }
        for (int step=0;step<400 && game.objectCarriedAmount(worker)==0;++step) game.update(.1f,{});
        check(game.objectCarriedAmount(worker)>0,"Worker finishes the livestock action and gathers food");
        if (homeX!=8.f) check(game.objectPosition(livestock)==animalStart,"Nearby or absent home leaves livestock in place");
    }
    {
        check(game.initScenario(scenario,&error),error.c_str());
        const auto center=game.spawnObjectForTesting(1,109,1,6,12);
        const auto source=game.spawnObjectForTesting(1,833,1,14,12);
        const auto nearby=game.spawnObjectForTesting(1,833,1,14,12.65f);
        const auto worker=game.spawnObjectForTesting(1,293,1,13.4f,12);
        check(center && worker && game.damageObjectForTesting(source,100) && game.damageObjectForTesting(nearby,100),
              "Prepare two carcasses within the worker's search radius");
        for (int i=0;i<24;++i) game.update(.075f,{});
        check(game.issueGatherForTesting(worker,source),"Start gathering at the first carcass");
        for (int i=0;i<30 && !game.objectCarriedAmount(worker);++i) game.update(.075f,{});
        check(game.objectCarriedAmount(worker)>0 && game.setWorkerCargoForTesting(worker,0,9.99f),
              "Prime the harvest for a return trip from the depot");
        for (int i=0;i<150 && game.objectCarriedAmount(worker)>0;++i) game.update(.075f,{});
        for (int i=0;i<30 && game.objectPosition(worker)[0]<9.f;++i) game.update(.075f,{});
        check(game.objectCarriedAmount(worker)==0 && game.aiGatherTargetForTesting(worker)==source &&
              game.objectPosition(worker)[0]<10.f,"The worker is travelling back to the original carcass");
        game.setObjectResourceForTesting(source,0);
        game.update(.075f,{});
        check(!game.aiGatherTargetForTesting(worker) && game.objectTaskReferencesForTesting(nearby)==0,
              "Losing the source releases its reference before reserving another carcass");
        for (int i=0;i<150 && game.objectPosition(worker)[0]<13.999f;++i) game.update(.075f,{});
        const int arrivalGraphic=game.objectGraphicForTesting(worker);
        game.update(.075f,{});
        check(game.objectGraphicForTesting(worker)!=arrivalGraphic && !game.aiGatherTargetForTesting(worker),
              "The parent restores standing one update after the lost-target movement ends");
        for (int i=0;i<150 && !game.aiGatherTargetForTesting(worker);++i) game.update(.075f,{});
        const auto arrival=game.objectPosition(worker);
        check(game.aiGatherTargetForTesting(worker)==nearby && std::hypot(arrival[0]-14.f,arrival[1]-12.f)<.001f,
              "The gatherer searches for food from the last position of the depleted source");
        const int standing=game.objectGraphicForTesting(worker);
        check(game.objectTaskReferencesForTesting(nearby)==2,"The new gather action and its move child both hold the target");
        game.update(.075f,{});
        check(game.objectTaskReferencesForTesting(nearby)==2 && game.objectGraphicForTesting(worker)==standing,
              "The in-range move child completes on its first turn");
        game.update(.075f,{});
        check(game.objectTaskReferencesForTesting(nearby)==1 && game.objectGraphicForTesting(worker)==standing,
              "The gather action releases its completed child before starting work");
        game.update(.075f,{});
        check(game.objectGraphicForTesting(worker)!=standing && game.objectCarriedAmount(worker)==0.f,
              "The hunter installs the harvest graphic before its first food transfer");
        for (int i=0;i<80 && !game.objectCarriedAmount(worker);++i) game.update(.075f,{});
        check(game.objectCarriedAmount(worker)>0,"The replacement gather action harvests the nearby carcass");
    }
    for (bool predictedContact : {false,true}) {
        check(game.initScenario(scenario,&error),error.c_str());
        const auto hunter=game.spawnObjectForTesting(1,293,1,16.f,16.f);
        const auto prey=game.spawnObjectForTesting(1,833,1,17.8f,16.f);
        check(game.queueAiGatherForTesting(hunter,prey),"Start a melee livestock pursuit");
        for (int step=0;step<6;++step) game.update(.075f,{});
        const auto position=game.objectPosition(hunter);
        const float targetX=position[0]+(predictedContact?.56f:.54f), targetY=position[1]+.54f;
        check(game.objectGraphicForTesting(hunter)==7060 &&
              game.moveObjectForTesting(prey,targetX,targetY),
              "Move the prey near the corner of the walking hunter's footprint");
        if (predictedContact)
            check(game.restoreMovementRouteForTesting(hunter,targetX,targetY,
                      {{position[0]+.2f,position[1]},{targetX,targetY}},prey,0.f),
                  "The next intermediate step would enter the livestock footprint");
        game.update(.075f,{});
        check(game.objectPosition(hunter)==position && game.objectGraphicForTesting(hunter)==7035,
              "The hunter starts its swing on current or predicted diagonal contact");
    }
    {
        check(game.initScenario(scenario,&error),error.c_str());
        const auto hunter=game.spawnObjectForTesting(1,293,1,16.f,16.f);
        const auto animal=game.spawnObjectForTesting(1,833,1,17.8f,16.f);
        check(game.queueAiGatherForTesting(hunter,animal),"Assign livestock within the initial herd range");
        const auto start=game.objectPosition(hunter);
        for (int tick=0;tick<2;++tick) game.update(.075f,{});
        check(game.objectPosition(hunter)==start && game.objectGraphicForTesting(hunter)==7041,
              "The gather parent consumes an already completed approach before installing pursuit");
        game.update(.075f,{});
        check(game.objectPosition(hunter)==start && game.objectGraphicForTesting(hunter)==7060,
              "The attack child installs its walking graphic before moving");
        game.update(.075f,{});
        check(game.objectPosition(hunter)!=start,"The first pursuit step follows installation");
        check(game.objectTaskReferencesForTesting(animal)==3,
              "The gather, attack and pursuit actions each hold the living animal");
        for (int tick=0;tick<60 && game.objectGraphicForTesting(hunter)!=7035;++tick) game.update(.075f,{});
        check(game.objectGraphicForTesting(hunter)==7035 && game.objectTaskReferencesForTesting(animal)==2,
              "The attack releases its pursuit reference before the first strike");
        const auto tree=game.spawnObjectForTesting(0,350,0,20.f,24.f);
        const auto cutter=game.spawnObjectForTesting(1,293,1,18.f,24.f);
        check(game.queueAiGatherForTesting(cutter,tree),"Assign a living tree outside contact range");
        for(int tick=0;tick<8 && game.objectTaskReferencesForTesting(tree)!=3;++tick) game.update(.075f,{});
        check(game.objectTaskReferencesForTesting(tree)==3 && game.stopUnitForTesting(cutter) &&
              game.objectTaskReferencesForTesting(tree)==0,"Stopping a felling approach releases all three actions");
    }
    {
        check(game.initScenario(scenario,&error),error.c_str());
        // The depot center is outside the short search window, but its north face clips the approach.
        const auto place=[&](int unit,float x,float y){return game.spawnObjectForTesting(1,unit,1,y,32.f-x);};
        const auto home=place(109,14.f,18.f), livestock=place(833,13.510732f,15.657089f);
        const auto worker=place(293,11.718649f,15.99189f);
        check(home && game.queueAiGatherForTesting(worker,livestock),"Order a worker around the depot's northwest face");
        for (int tick=0;tick<4;++tick) game.update(.075f,{});
        const auto first=game.objectPosition(worker);
        check(std::abs(32.f-first[1]-11.769775f)<.0002f && std::abs(first[0]-15.960487f)<.0002f,
              "The hunter follows the bypass around the registered depot edge");
    }
    {
        check(game.initScenario(scenario,&error),error.c_str());
        const auto carcass=game.spawnObjectForTesting(1,833,1,10.61481f,23.07703f);
        check(game.damageObjectForTesting(carcass,100),"Prepare a nearby livestock carcass");
        for (int tick=0;tick<24;++tick) game.update(.075f,{});
        game.spawnObjectForTesting(1,293,1,10.70540f,23.68609f);
        const auto worker=game.spawnObjectForTesting(1,83,1,10.54411f,24.84113f);
        check(game.issueGatherForTesting(worker,carcass),"Route past a worker beside the carcass");
        for (int tick=0;tick<21;++tick) game.update(.075f,{});
        const auto approach=game.objectPosition(worker);
        check(std::hypot(approach[0]-10.14016f,approach[1]-23.66346f)<.0002f &&
              game.objectGraphicForTesting(worker)==7060,"The hunter reaches the tangent in work range");
        game.update(.075f,{});
        check(game.objectPosition(worker)==approach && game.objectGraphicForTesting(worker)==7041,
              "The gather parent restores standing one update after the movement child finishes");
    }
    {
        auto clearing=scenario;
        const int size=120;
        clearing.map.width=clearing.map.height=size;
        clearing.map.tiles.resize(size*size);
        swgb::Game field(assets);
        check(field.initScenario(clearing,&error),error.c_str());
        const auto place=[&](int unit,float x,float y){return field.spawnObjectForTesting(1,unit,1,y,size-x);};
        place(109,47.f,13.f);
        const auto carcass=place(833,47.4691086f,15.34556f);
        check(field.damageObjectForTesting(carcass,100),"Prepare the carcass by the depot");
        for (int tick=0;tick<24;++tick) field.update(.075f,{});
        place(293,48.0191116f,15.2923565f);
        const auto worker=place(83,47.90f,15.69f);
        check(field.issueGatherForTesting(worker,carcass),"Gather beside the stationary worker");
        for(int tick=0;tick<180 && field.objectCarriedAmount(worker)==0.f;++tick) field.update(.075f,{});
        check(field.objectCarriedAmount(worker)>0.f && field.setWorkerCargoForTesting(worker,0,9.99f),
              "Prepare the last transfer of a full load");
        field.update(.075f,{});
        check(field.objectCarriedAmount(worker)==10.f &&
              field.moveObjectForTesting(worker,15.2723532f,size-48.4191132f),"Resume from the original deposit position");
        for(int tick=0;tick<14;++tick) field.update(.075f,{});
        const auto arrival=field.objectPosition(worker);
        check(arrival==std::array<float,2>{15.6923561f,size-48.1191063f} &&
              field.objectGraphicForTesting(worker)==7060,"The fifth westbound step enters the carcass work range");
        field.update(.075f,{});
        check(field.objectPosition(worker)==arrival && field.objectGraphicForTesting(worker)==7041,
              "The gather parent restores standing without an extra step");
    }
    {
        auto clearing=scenario;
        const int size=120;
        clearing.map.width=clearing.map.height=size;
        clearing.map.tiles.resize(size*size);
        swgb::Game field(assets);
        check(field.initScenario(clearing,&error),error.c_str());
        const auto place=[&](int owner,int master,float x,float y) {
            return field.spawnObjectForTesting(owner,master,owner,y,size-x);
        };
        place(1,109,47,13);
        const auto tree=place(0,350,49.5f,6.5f),worker=place(1,83,49.1024f,7.20845f);
        check(field.issueGatherForTesting(worker,tree),"Cut the tree north of the depot");
        for (int tick=0;tick<2000 && field.objectCarriedAmount(worker)==0.f;++tick) field.update(.075f,{});
        place(1,833,48.922955f,10.614812f);
        place(1,83,49.880714f,12.458071f);
        place(1,83,49.302460f,13.326174f);
        check(field.objectCarriedAmount(worker)>0.f && field.setWorkerCargoForTesting(worker,1,9.99f),
              "Prepare the last carbon transfer with an obstructed return route");
        for (int tick=0;tick<144;++tick) field.update(.075f,{});
        const auto at=field.objectPosition(worker);
        check(field.objectCarriedAmount(worker)==10.f &&
              std::hypot(size-at[1]-49.24054f,at[0]-13.79075f)<.0001f,
              "The cutter refines the clipped depot tile again and reaches its western tangent");
        field.update(.075f,{});
        check(field.objectCarriedAmount(worker)==0.f && field.objectPosition(worker)==at,
              "The cutter deposits from the tangent on the following update");
    }
    {
        auto clearing=scenario;
        const int size=120;
        clearing.map.width=clearing.map.height=size;
        clearing.map.tiles.resize(size*size);
        swgb::Game field(assets);
        check(field.initScenario(clearing,&error),error.c_str());
        const auto place=[&](int owner,int master,float x,float y) {
            return field.spawnObjectForTesting(owner,master,owner,y,size-x);
        };
        const auto home=place(1,109,14,82),tree=place(0,350,20.5f,85.5f);
        const auto cutter=place(1,83,20.5f,84.75f);
        check(field.issueGatherForTesting(cutter,tree),"Assign a cutter before its depot return");
        for (int tick=0;tick<2000 && !field.objectCarriedAmount(cutter);++tick) field.update(.075f,{});
        check(field.objectCarriedAmount(cutter)>0 && field.setWorkerCargoForTesting(cutter,1,9.99f),
              "Prepare the last transfer before the carrier's westbound leg");
        field.update(.075f,{}); field.update(.075f,{});
        check(field.moveObjectForTesting(cutter,60.5f,size-25.5f) &&
              field.restoreMovementRouteForTesting(cutter,82.f,size-14.f,{{60.5f,size-19.5f},{82.f,size-14.f}},home,0.f),
              "Restore the carrier's westbound intermediate leg");
        float x=25.5f;
        for (int tick=0;tick<5;++tick) {
            x-=.075f*.8f;
            field.update(.075f,{});
            check(field.objectPosition(cutter)==std::array<float,2>{60.5f,size-x},
                  "The carrier integrates each open step in the original map coordinates");
        }
    }
    {
        auto clearing=scenario;
        const int size=120;
        clearing.map.width=clearing.map.height=size;
        clearing.map.tiles.resize(size*size);
        clearing.nextUnitId=2200;
        const uint32_t first=2113,second=2121;
        // The second cutter has the earlier owner-list slot.
        for (auto id:{second,first}) {
            swgb::ScenarioUnit worker;
            worker.spawnId=id; worker.unitId=83; worker.player=1; worker.state=2;
            worker.x=id==second ? 13.750566f : 13.771369f;
            worker.y=id==second ? 78.477165f : 78.077164f;
            clearing.units.push_back(worker);
        }
        swgb::Game field(assets);
        check(field.initScenario(clearing,&error),error.c_str());
        const auto place=[&](int owner,int master,float x,float y) {
            return field.spawnObjectForTesting(owner,master,owner,y,size-x);
        };
        place(1,109,14,82);
        const auto tree=place(0,350,14.5f,78.5f);
        check(field.issueGatherForTesting(first,tree) && field.issueGatherForTesting(second,tree),
              "Assign both cutters to the same tree");
        for (int tick=0;tick<2000 && (!field.objectCarriedAmount(first) || !field.objectCarriedAmount(second));++tick)
            field.update(.075f,{});
        check(field.objectCarriedAmount(first)>0 && field.objectCarriedAmount(second)>0 &&
              field.moveObjectForTesting(first,78.077164f,size-13.771369f) &&
              field.moveObjectForTesting(second,78.477165f,size-13.750566f),"Restore the two occupied tree faces");
        place(1,83,12.91881f,79.30688f); place(1,303,13.510732f,79.657089f);
        place(1,83,13.8f,79.107086f); place(1,83,13.39478f,79.01881f);
        check(field.setWorkerCargoForTesting(first,1,8.558f) && field.setWorkerCargoForTesting(second,1,9.99f),
              "Both cutters carry carbon when the tree runs out");
        field.setObjectResourceForTesting(tree,.05f);
        for (int tick=0;tick<29;++tick) field.update(.075f,{});
        const auto at=field.objectPosition(second);
        check(std::hypot(size-at[1]-12.94345f,at[0]-78.64987f)<.001f,
              "The yielding carrier resumes along the retained depot leg when the other worker clears it");
    }
    {
        auto clearing=scenario;
        const int size=120;
        clearing.map.width=clearing.map.height=size;
        clearing.map.tiles.resize(size*size);
        swgb::Game field(assets);
        check(field.initScenario(clearing,&error),error.c_str());
        const auto place=[&](int owner,int master,float x,float y) {
            return field.spawnObjectForTesting(owner,master,owner,y,size-x);
        };
        const auto home=place(1,109,14,82),tree=place(0,350,14.5f,78.5f);
        const auto cutter=place(1,83,13.77555f,78.705864f);
        check(field.issueGatherForTesting(cutter,tree),"Start cutting near the crowded depot");
        for (int tick=0;tick<2000 && !field.objectCarriedAmount(cutter);++tick) field.update(.075f,{});
        check(field.objectCarriedAmount(cutter)>0 && field.setWorkerCargoForTesting(cutter,1,9.99f),
              "Prepare the last transfer for the depot");
        place(1,83,13.373333f,79.018837f);
        check(field.damageObjectForTesting(place(1,833,13.510732f,79.657089f),100.f),
              "Place the carcass at the south end of the lane");
        field.update(.075f,{}); field.update(.075f,{});
        check(field.moveObjectForTesting(cutter,78.885864f,size-13.77555f) &&
              field.restoreMovementRouteForTesting(cutter,82,size-14,{{78.611f,size-13.77555f},{82,size-14}},home,0.f),
              "Restore the carrier's approach before a worker enters the lane");
        field.update(.075f,{});
        const auto peer=place(1,83,13.577039f,78.500717f);
        field.update(.075f,{});
        const auto stopped=field.objectPosition(cutter);
        for (int tick=0;tick<3;++tick) {
            field.update(.075f,{});
            check(field.objectPosition(cutter)==stopped && field.objectCarriedAmount(cutter)==10.f,
                  "An exhausted carrier waits for the next local path attempt");
        }
        check(field.moveObjectForTesting(peer,74.f,size-9.f),"Clear the carrier's route");
        for (int tick=0;tick<180 && field.objectCarriedAmount(cutter)==10.f;++tick) field.update(.075f,{});
        check(field.objectCarriedAmount(cutter)==0.f,"The retried approach delivers after the lane clears");
    }
    {
        check(game.initScenario(scenario,&error),error.c_str());
        const auto carcass=game.spawnObjectForTesting(1,833,1,16.5f,18.5f);
        const auto hunter=game.spawnObjectForTesting(1,83,1,13.3f,15.1f);
        check(game.damageObjectForTesting(carcass,100.f),"Prepare a carcass beyond a walking corner");
        for (int tick=0;tick<24;++tick) game.update(.075f,{});
        check(game.issueGatherForTesting(hunter,carcass),"Send the hunter to the carcass");
        game.update(.075f,{});
        check(game.moveObjectForTesting(hunter,14.f,15.802f) &&
              game.restoreMovementRouteForTesting(hunter,16.5f,18.5f,{{14,16},{16.5f,16},{16.5f,18.5f}},carcass,.1f),
              "Restore the hunter's turn at the crossing");
        const auto peer=game.spawnObjectForTesting(1,83,1,14.28f,16.5f);
        check(game.restoreMovementRouteForTesting(peer,14.28f,15.f,{{14.28f,15.f}}),
              "Walk a second worker across the turn");
        for (int tick=0;tick<3;++tick) game.update(.075f,{});
        check(game.objectPosition(hunter)==std::array<float,2>{14,16},
              "The hunter reaches the previously admitted corner as the crossing worker enters it");
        const auto held=game.objectPosition(peer);
        game.update(.075f,{});
        check(game.objectPosition(hunter)[0]>14.05f && game.objectPosition(peer)==held,
              "The hunter takes the outgoing leg while the crossing worker yields");
    }
    {
        check(game.initScenario(scenario,&error),error.c_str());
        const auto spawn=[&](int master,float x,float y) { return game.spawnObjectForTesting(1,master,1,y,32.f-x); };
        spawn(109,10,8);
        const auto carcass=spawn(833,8.621674f,10.367676f);
        check(game.damageObjectForTesting(carcass,100),"Prepare a carcass beside the Command Center");
        for (int tick=0;tick<24;++tick) game.update(.075f,{});
        spawn(83,8.341225f,11.011742f);
        const auto collector=spawn(83,8.676094f,16.705566f);
        check(game.issueGatherForTesting(collector,carcass),"Route a collector past a stationary worker");
        for (int tick=0;tick<96;++tick) game.update(.075f,{});
        const auto corner=game.objectPosition(collector);
        check(std::hypot(32.f-corner[1]-8.90675f,corner[0]-11.02515f)<.001f,
              "The collector rounds the worker before approaching the near face of the carcass");
    }
    {
        check(game.initScenario(scenario,&error),error.c_str());
        const auto point=[](float x,float y) { return std::array<float,2>{y,32.f-x}; };
        const auto place=[&](int master,float x,float y) {
            const auto p=point(x,y);
            return game.spawnObjectForTesting(1,master,1,p[0],p[1]);
        };
        const auto home=place(109,14,14),carcass=place(833,22.5f,27.5f),worker=place(83,23.12f,27.5f);
        check(game.damageObjectForTesting(carcass,100.f),"Set up a food delivery to the Command Center");
        for (int tick=0;tick<24;++tick) game.update(.075f,{});
        check(game.issueGatherForTesting(worker,carcass),"Gather from the distant carcass");
        for (int tick=0;tick<160 && !game.objectCarriedAmount(worker);++tick) game.update(.075f,{});
        check(game.setWorkerCargoForTesting(worker,0,9.99f),"Fill the carrier before the return trip");
        for (int tick=0;tick<160 && game.objectCarriedAmount(worker)<10.f;++tick) game.update(.075f,{});
        game.update(.075f,{});
        place(833,15.651506f,16.314438f);
        const auto from=point(13.67058f,17.12188f),destination=point(14,14);
        const std::vector<std::array<float,2>> route{point(14.5f,16.5f),destination};
        check(game.moveObjectForTesting(worker,from[0],from[1]) &&
              game.restoreMovementRouteForTesting(worker,destination[0],destination[1],route,home,0.f,route),
              "Resume the return along the last regional waypoint");
        game.update(.075f,{});
        place(83,14.18605f,17.354889f);
        game.update(.075f,{}); game.update(.075f,{});
        const auto actual=game.objectPosition(worker),expected=point(13.81459f,17.01390f);
        check(std::hypot(actual[0]-expected[0],actual[1]-expected[1])<.001f,
              "A grazing movement contact preserves the clear regional leg to the depot");
    }
    for (const int civilization : {1,7}) {
        auto scene=scenario;
        scene.playerSlotCount=1;
        scene.civilizations[0]=scene.players[0].civilization=civilization;
        check(game.initScenario(scene,&error),error.c_str());
        // The recorded crossing translated into this fixture's 32-tile map.
        const auto point=[](float x,float y) { return std::array<float,2>{y,64.f-x}; };
        const auto place=[&](int master,float x,float y) {
            const auto p=point(x,y);
            return game.spawnObjectForTesting(civilization,master,1,p[0],p[1]);
        };
        const auto depot=place(109,47,13),carcass=place(833,54,18),worker=place(83,54.68f,18);
        check(game.damageObjectForTesting(carcass,100.f),"Prepare food for the automatic depot return");
        for (int tick=0;tick<24;++tick) game.update(.075f,{});
        check(game.issueGatherForTesting(worker,carcass),"Gather before crossing the final depot leg");
        for (int tick=0;tick<48 && !game.objectCarriedAmount(worker);++tick) game.update(.075f,{});
        check(game.objectCarriedAmount(worker)>0 && game.setWorkerCargoForTesting(worker,0,9.99f),
              "Fill the carrier before the final approach");
        game.update(.075f,{}); game.update(.075f,{});
        check(game.objectCarriedAmount(worker)==10.f,"The worker starts a normal food return");
        const auto from=point(47.761222839f,15.46745968f),end=point(47,13);
        check(game.moveObjectForTesting(worker,from[0],from[1]) &&
              game.restoreMovementRouteForTesting(worker,end[0],end[1],{point(47.563232f,15.269469f)},depot,.1f),
              "Restore the carrier's final depot approach");
        const auto peer=place(83,47.237346649f,15.6867237f);
        const auto across=point(48,15.6867237f);
        check(game.restoreMovementRouteForTesting(peer,across[0],across[1],{across}),
              "Walk another worker into grazing contact with the carrier");
        const float food=game.resource(1,0);
        game.update(.075f,{}); game.update(.075f,{});
        const auto before=game.objectPosition(worker);
        game.update(.075f,{});
        const auto after=game.objectPosition(worker);
        check(after[1]>before[1] && after[0]<before[0] && game.objectCarriedAmount(worker)==10.f,
              "The carrier takes the clear final ray to the depot after the moving contact");
        for (int tick=0;tick<16 && game.objectCarriedAmount(worker)>0;++tick) game.update(.075f,{});
        check(game.objectCarriedAmount(worker)==0.f && game.resource(1,0)==food+10.f,
              "The final leg delivers the entire food load");
    }
    {
        check(game.initScenario(scenario,&error),error.c_str());
        const auto peer=game.spawnObjectForTesting(1,83,1,11,14);
        const auto carcass=game.spawnObjectForTesting(1,833,1,16.5f,18.5f);
        const auto hunter=game.spawnObjectForTesting(1,83,1,13.3f,15.1f);
        check(game.damageObjectForTesting(carcass,100.f),"Set up two intersecting carcass approaches");
        for (int tick=0;tick<24;++tick) game.update(.075f,{});
        check(game.issueGatherForTesting(peer,carcass) && game.issueGatherForTesting(hunter,carcass),
              "Send both workers to gather");
        game.update(.075f,{});
        const std::vector<std::array<float,2>> hunterRoute{{14,16},{16.5f,16},{16.5f,18.5f}};
        const std::vector<std::array<float,2>> peerRoute{{13.6f,16},{16.5f,18.5f}};
        check(game.moveObjectForTesting(hunter,14,15.83f) &&
              game.restoreMovementRouteForTesting(hunter,16.5f,18.5f,hunterRoute,carcass,.1f,hunterRoute) &&
              game.moveObjectForTesting(peer,14.5f,15.96f) &&
              game.restoreMovementRouteForTesting(peer,16.5f,18.5f,peerRoute,carcass,.1f,peerRoute),
              "Restore the hunters on opposite sides of the corner");
        game.update(.075f,{}); game.update(.075f,{});
        const auto held=game.objectPosition(hunter);
        for (int tick=0;tick<7;++tick) game.update(.075f,{});
        check(game.objectPosition(hunter)==held,"The resumed hunter tests the incoming step before turning");
        for (int tick=0;tick<3;++tick) game.update(.075f,{});
        check(game.objectPosition(hunter)==hunterRoute.front(),"The hunter reaches the corner before taking the outgoing leg");
    }
    {
        auto clearing=scenario;
        const int size=40;
        clearing.map.width=clearing.map.height=size;
        clearing.map.tiles.resize(size*size);
        swgb::Game field(assets);
        check(field.initScenario(clearing,&error),error.c_str());
        const auto place=[&](int owner,int master,float x,float y) {
            return field.spawnObjectForTesting(owner,master,owner,y,size-x);
        };
        const auto home=place(1,109,20,20), tree=place(0,350,18.5f,24.5f);
        const auto cutter=place(1,83,18.5f,24.f);
        check(field.issueGatherForTesting(cutter,tree),"Assign a cutter outside the depot");
        for (int tick=0;tick<2000 && !field.objectCarriedAmount(cutter);++tick) field.update(.075f,{});
        check(field.objectCarriedAmount(cutter)>0 && field.setWorkerCargoForTesting(cutter,1,9.99f),
              "Prepare the last carbon transfer");
        field.update(.075f,{});
        field.update(.075f,{});
        // A herd occupies three sides of the depot.
        for (int i=0;i<6;++i) place(1,833,17.65f,17.9f+i*.7f);
        for (int i=0;i<6;++i) place(1,833,17.9f+i*.7f,22.35f);
        for (int i=0;i<3;++i) place(1,833,22.3f,20.5f+i*.7f);
        check(field.moveObjectForTesting(cutter,23.18f,size-18.16f) &&
              field.restoreMovementRouteForTesting(cutter,20,20,{{23.39566f,size-18.696945f},{20,20}},home,0.f),
              "Restore the carrier's approach to the occupied depot");
        field.update(.075f,{});
        place(1,83,18.6662f,22.976f);
        for (int tick=0;tick<4;++tick) field.update(.075f,{});
        const auto at=field.objectPosition(cutter);
        check(std::hypot(size-at[1]-18.43765f,at[0]-23.29361f)<.001f,
              "The carrier follows the partial local path after a worker enters its lane");
    }
    for (float gap : {.005f,.06f}) {
        check(game.initScenario(scenario,&error),error.c_str());
        game.spawnObjectForTesting(1,109,1,14.f,14.f);
        const auto carcass=game.spawnObjectForTesting(1,833,1,16.80f+gap,14.5f);
        check(game.damageObjectForTesting(carcass,100),"Prepare a carcass next to the depot");
        for (int tick=0;tick<24;++tick) game.update(.075f,{});
        const auto worker=game.spawnObjectForTesting(1,83,1,16.25f,14.5f);
        check(game.issueGatherForTesting(worker,carcass),"Work between the depot and the carcass");
        for (int tick=0;tick<60 && game.objectCarriedAmount(worker)==0.f;++tick) game.update(.075f,{});
        check(game.objectCarriedAmount(worker)>0.f && game.setWorkerCargoForTesting(worker,0,9.99f),
              "Prepare the last transfer before delivery");
        const float initial=game.resource(1,0);
        for (int tick=0;tick<30 && game.resource(1,0)==initial;++tick) game.update(.075f,{});
        check(game.resource(1,0)>initial && game.objectGraphicForTesting(worker)==(gap<.01f ? 7041 : 10424),
              "The return child enters standing on delivery only within the constructor's contact tolerance");
    }
    {
        check(game.initScenario(scenario,&error),error.c_str());
        const auto peer=game.spawnObjectForTesting(1,83,1,6.5f,14.f);
        const auto collector=game.spawnObjectForTesting(1,293,1,8.5f,16.5f);
        const auto carcass=game.spawnObjectForTesting(1,833,1,16.5f,16.5f);
        check(peer && game.damageObjectForTesting(carcass,100),"Set up a collector with a distant livestock carcass");
        for (int tick=0;tick<24;++tick) game.update(.075f,{});
        check(game.issueGatherForTesting(collector,carcass),"Send the collector along a regional approach");
        for (int tick=0;tick<106;++tick) game.update(.075f,{});
        const auto before=game.objectPosition(collector);
        const float crossX=before[0]+.47f, crossY=before[1]+1.8f;
        check(game.moveObjectForTesting(peer,crossX,before[1]-.37f) &&
              game.restoreMovementRouteForTesting(peer,crossX,crossY,{{crossX,crossY}}),
              "Move a worker across the last carcass approach after it was planned");
        for (int tick=0;tick<3;++tick) game.update(.075f,{});
        const auto bend=game.objectPosition(collector);
        check(bend[0]>before[0]+.16f && bend[1]>before[1]+.02f,
              "The collector integrates its accepted step and steers around the crossing worker");
        for (int tick=0;tick<40 && game.objectCarriedAmount(collector)==0.f;++tick) game.update(.075f,{});
        const float gap=16.5f-game.objectPosition(collector)[0]-.55f;
        check(game.objectCarriedAmount(collector)>0.f && gap>0.f && gap<=.1f,
              "The collector gathers from its task range outside the carcass footprint");
    }
    check(game.initScenario(scenario,&error),error.c_str());
    {
        const auto hunter=game.spawnObjectForTesting(1,83,1,8.5f,8.5f);
        const auto bantha=game.spawnObjectForTesting(0,833,0,13.5f,11.5f);
        check(game.issueGatherForTesting(hunter,bantha),"Gather a neutral Bantha");
        const auto start=game.objectPosition(hunter);
        game.update(.075f,{});
        check(game.objectPosition(hunter)==start,"A neutral-livestock pursuit installs before it moves");
        game.update(.075f,{});
        const auto moved=game.objectPosition(hunter);
        check(std::abs(moved[0]-8.55145f)<.0001f && std::abs(moved[1]-8.53087f)<.0001f,
              "The melee child heads for the neutral animal's center");
        auto last=moved;
        for (int tick=0;tick<64 && !game.objectPlayer(bantha);++tick) {
            last=game.objectPosition(hunter);
            game.update(.075f,{});
        }
        const auto captured=game.objectPosition(hunter);
        check(game.objectPlayer(bantha)==1 && captured!=last && game.objectGraphicForTesting(hunter)==7041,
              "Capture completes the neutral attack after the hunter's last movement step");
        game.update(.075f,{});
        check(game.objectPosition(hunter)==captured && game.objectGraphicForTesting(hunter)==7060,
              "The owned-animal movement child installs its walking sprite before displacing the hunter");
    }
    check(game.initScenario(scenario,&error),error.c_str());
    {
        const auto worker=game.spawnObjectForTesting(1,83,1,13.f,14.f);
        const auto tree=game.spawnObjectForTesting(0,349,0,17.f,14.f);
        check(worker && tree && game.issueGatherForTesting(worker,tree),"Approach a tree for the first strike");
        for (int tick=0;tick<55;++tick) game.update(.075f,{});
        const auto lastClear=game.objectPosition(worker);
        check(game.objectGraphicForTesting(worker)==7277,"Worker approaches the tree with its walk sprite");
        game.update(.075f,{});
        check(game.objectPosition(worker)==lastClear && game.objectGraphicForTesting(worker)==7245,
              "Predicted tree contact installs the strike sprite before advancing into the footprint");
    }
    check(game.initScenario(scenario,&error),error.c_str());
    {
        const auto cutter=game.spawnObjectForTesting(1,83,1,15.5f,19.5f);
        const auto tree=game.spawnObjectForTesting(0,350,0,9.5f,16.5f);
        check(game.spawnObjectForTesting(1,109,1,13.f,17.f) && game.issueGatherForTesting(cutter,tree),
              "Order a worker to cut a tree across the Command Center");
        float nearest=100.f;
        for (int tick=0;tick<150 && game.objectGraphicForTesting(cutter)!=7245;++tick) {
            game.update(.075f,{});
            const auto at=game.objectPosition(cutter);
            nearest=std::min(nearest,std::hypot(at[0]-10.8f,at[1]-19.2f));
        }
        const auto contact=game.objectPosition(cutter);
        check(nearest<.0001f && game.objectGraphicForTesting(cutter)==7245 &&
              std::hypot(contact[0]-9.8623f,contact[1]-17.2523f)<.025f,
              "The cutter rounds the original depot corner and strikes the near tree face");
    }
    check(game.initScenario(scenario,&error),error.c_str());
    {
        const auto place=[&](int owner,int master,float x,float y) {
            return game.spawnObjectForTesting(owner,master,owner,y,32.f-x);
        };
        place(1,109,14.f,10.f);
        place(0,350,10.5f,10.5f);
        const auto tree=place(0,350,14.5f,6.5f);
        place(1,833,13.5f,7.6056976f);
        place(1,833,14.47927f,7.60365f);
        const auto cutter=place(1,83,11.5f,12.5f);
        check(game.issueGatherForTesting(cutter,tree),"Order a cutter past the depot and livestock");
        float nearest=100.f;
        for (int tick=0;tick<160 && game.objectGraphicForTesting(cutter)!=7245;++tick) {
            game.update(.075f,{});
            const auto at=game.objectPosition(cutter);
            nearest=std::min(nearest,std::hypot(32.f-at[1]-11.5f,at[0]-7.5f));
        }
        const auto at=game.objectPosition(cutter);
        check(nearest<.0001f && game.objectGraphicForTesting(cutter)==7245 &&
              std::hypot(32.f-at[1]-13.8f,at[0]-5.8f)<.0001f,
              "The cutter takes the intermediate regional waypoint and strikes at the exposed tree corner");
        for (int tick=0;tick<60 && !game.objectFelled(tree);++tick) game.update(.075f,{});
        check(game.objectFelled(tree),"The cutter fells the tree at the corner");
        game.update(.075f,{});
        check(game.objectGraphicForTesting(cutter)==7258,"A cutter already touching the stump keeps its standing sprite");
        game.update(.075f,{});
        game.update(.075f,{});
        check(std::abs(game.objectCarriedAmount(cutter)-.02925f)<.00001f,
              "Harvesting starts two updates after the immediate movement child finishes");
    }
    check(game.initScenario(scenario,&error),error.c_str());
    {
        const auto place=[&](int owner,int master,float x,float y) {
            return game.spawnObjectForTesting(owner,master,owner,y,32.f-x);
        };
        place(1,109,14.f,10.f);
        place(0,350,10.5f,10.5f);
        place(1,293,11.015656f,8.791938f);
        place(1,293,11.758646f,8.391891f);
        const auto timber=place(0,350,8.5f,4.5f), cutter=place(1,83,9.20985f,5.20954f);
        check(game.issueGatherForTesting(cutter,timber),"Start a carbon delivery across the collectors' route");
        for (int tick=0;tick<200 && !game.objectCarriedAmount(cutter);++tick) game.update(.075f,{});
        check(game.objectCarriedAmount(cutter)>0 && game.moveObjectForTesting(cutter,5.20954f,32.f-9.20985f),
              "Position the cutter at the harvested tree face");
        place(1,833,13.50f,7.6057f);
        place(1,833,14.47927f,7.60365f);
        const auto west=place(1,833,11.679920f,9.949890f);
        const auto east=place(1,833,11.64745f,9.000526f);
        game.damageObjectForTesting(west,100.f);
        game.damageObjectForTesting(east,100.f);
        game.update(.075f,{});
        const auto lead=place(1,83,11.052631f,9.492203f), peer=place(1,83,11.358646f,8.372993f);
        check(game.issueGatherForTesting(lead,west) && game.issueGatherForTesting(peer,east),
              "Assign two collectors at a crowded depot");
        for (int tick=0;tick<200 && (!game.objectCarriedAmount(lead) || !game.objectCarriedAmount(peer));++tick)
            game.update(.075f,{});
        check(game.objectCarriedAmount(lead)>0 && game.objectCarriedAmount(peer)>0,"Both collectors start gathering");
        game.setWorkerCargoForTesting(lead,0,9.99f);
        for (int tick=0;tick<36;++tick) {
            if (tick==6) game.setWorkerCargoForTesting(cutter,1,9.99f);
            game.update(.075f,{});
        }
        game.setWorkerCargoForTesting(peer,0,9.99f);
        for (int tick=0;tick<3;++tick) game.update(.075f,{});
        const auto moving=game.objectPosition(peer);
        check(std::abs(moving[0]-8.312993f)<.0001f,"The second carrier takes its admitted first step");
        for (int tick=0;tick<7;++tick) game.update(.075f,{});
        const auto face=game.objectPosition(lead);
        check(game.objectPosition(peer)==moving && std::abs(32.f-face[1]-11.77865f)<.0001f &&
              std::abs(face[0]-7.97299f)<.0001f && game.objectCarriedAmount(lead)==10.f,
              "The second carrier yields while the leader reaches its new depot endpoint");
        game.update(.075f,{});
        check(game.objectCarriedAmount(lead)==0.f && game.objectCarriedAmount(peer)==10.f,
              "The leading carrier deposits on the next update");
        bool carbonDelivered=false;
        float westmost=32.f;
        for (int tick=0;tick<160 && game.objectCarriedAmount(peer)>0.f;++tick) {
            game.update(.075f,{});
            if (game.objectCarriedAmount(cutter)==0.f) carbonDelivered=true;
            westmost=std::min(westmost,32.f-game.objectPosition(peer)[1]);
        }
        check(carbonDelivered && westmost<9.81f && game.objectCarriedAmount(peer)==0.f &&
              game.objectPosition(peer)[0]>11.5f,
              "After yielding, the second collector takes the west route and delivers at the south face");
    }
    check(game.initScenario(scenario,&error),error.c_str());
    {
        const auto place=[&](int master,float x,float y) {
            return game.spawnObjectForTesting(1,master,1,y,32.f-x);
        };
        place(109,14.f,13.f);
        const auto animal=place(833,13.5f,20.5f);
        game.damageObjectForTesting(animal,100.f);
        for (int tick=0;tick<24;++tick) game.update(.075f,{});
        const auto carrier=place(83,13.5f,19.5f);
        check(game.issueGatherForTesting(carrier,animal),"Assign the depot carrier");
        for (int tick=0;tick<220 && !game.objectCarriedAmount(carrier);++tick) game.update(.075f,{});
        check(game.objectCarriedAmount(carrier)>0 && game.setWorkerCargoForTesting(carrier,0,9.99f),
              "Prepare a full delivery before a worker appears near the route");
        for (int tick=0;tick<32;++tick) game.update(.075f,{});
        const auto before=game.objectPosition(carrier);
        const auto recruit=place(293,32.f-before[1]-.08f,before[0]-.45f);
        const auto standing=game.objectPosition(recruit);
        game.update(.075f,{});
        const auto first=game.objectPosition(carrier);
        game.update(.075f,{});
        const auto second=game.objectPosition(carrier);
        check(game.objectPosition(recruit)==standing && first[0]<before[0]-.05f &&
              second[0]>first[0] && second[1]>first[1]+.059f,
              "The carrier integrates its admitted step and turns around a newly placed stationary worker");
    }
    check(game.initScenario(scenario,&error),error.c_str());
    {
        const auto animal=game.spawnObjectForTesting(1,833,1,15.65709f,18.48927f);
        game.damageObjectForTesting(animal,100.f);
        for (int tick=0;tick<24;++tick) game.update(.075f,{});
        const auto hunter=game.spawnObjectForTesting(1,83,1,15.01884f,18.62667f);
        check(game.queueAiGatherForTesting(hunter,animal),"Assign an in-range carcass");
        game.update(.075f,{});
        check(game.objectGraphicForTesting(hunter)==7041 && game.objectTaskReferencesForTesting(animal)==2,
              "The gather parent and completed move child both hold the target");
        game.update(.075f,{});
        check(game.objectGraphicForTesting(hunter)==7041 && game.objectTaskReferencesForTesting(animal)==1,
              "The parent consumes its move child before publishing the work graphic");
        game.update(.075f,{});
        check(game.objectGraphicForTesting(hunter)==10424 && game.objectCarriedAmount(hunter)==0.f,
              "The hunter starts the carcass work graphic on the third owner turn");
        game.update(.075f,{});
        check(game.objectCarriedAmount(hunter)>0.f,"Food transfer follows admission to harvesting");
    }
    check(game.initScenario(scenario,&error),error.c_str());
    {
        const auto hunter=game.spawnObjectForTesting(1,83,1,16.5f,15.5f);
        const auto livestock=game.spawnObjectForTesting(1,833,1,25.46558f,9.53419f);
        check(hunter && livestock && game.issueGatherForTesting(hunter,livestock),"Chase livestock over a long regional leg");
        game.update(.075f,{});
        game.update(.075f,{});
        const auto step=game.objectPosition(hunter);
        check(std::abs(step[0]-16.56f)<.0001f && std::abs(step[1]-15.5f)<.0001f,
              "The hunter follows the first tile turn toward the occupied destination");
    }
    check(game.initScenario(scenario,&error),error.c_str());
    {
        const auto hunter=game.spawnObjectForTesting(1,293,1,16.f,17.f);
        const auto prey=game.spawnObjectForTesting(1,833,1,16.f,16.f);
        check(hunter && prey && game.issueGatherForTesting(hunter,prey),"Approach a Bantha that shifts during the chase");
        game.update(.075f,{});
        game.update(.075f,{});
        game.update(.075f,{}); // The melee pursuit has installed its walking route.
        check(game.moveObjectForTesting(prey,16.1f,16.1f),"Move the Bantha across the saved approach");
        for (int step=0;step<6;++step) game.update(.075f,{});
        check(game.objectGraphicForTesting(hunter)==7035 && std::abs(game.objectPosition(hunter)[1]-16.7f)<.0001f,
              "The hunter stops on the sole predicted contact with the moving prey");
        for (int step=0;step<6;++step) game.update(.075f,{});
        check(game.objectHitPoints(prey)==0.f && std::abs(game.objectPosition(hunter)[1]-16.7f)<.0001f,
              "The contact keeps the hunter in its attack until the strike lands");
    }
    {
        check(game.initScenario(scenario,&error),error.c_str());
        const auto hunter=game.spawnObjectForTesting(1,83,1,16.f,17.8f);
        const auto prey=game.spawnObjectForTesting(1,833,1,16.f,16.f);
        check(game.issueGatherForTesting(hunter,prey),"Start the melee approach to an owned Bantha");
        game.update(.075f,{});
        game.update(.075f,{});
        game.update(.075f,{}); // The melee pursuit has installed its walking route.
        check(game.restoreMovementRouteForTesting(hunter,16.f,16.f,{{16.f,16.55f}},prey,0.f) &&
              game.moveObjectForTesting(prey,16.f,15.78f),"The Bantha moves away from the child’s stored endpoint");
        for (int tick=0;tick<20;++tick) game.update(.075f,{});
        const float animation=game.objectAnimationForTesting(hunter)[0];
        game.update(.075f,{});
        const auto arrival=game.objectPosition(hunter);
        check(std::abs(arrival[1]-16.55f)<.0001f && game.objectHitPoints(prey)==7.f &&
              game.objectGraphicForTesting(hunter)==7060 &&
              std::abs(game.objectAnimationForTesting(hunter)[0]-animation-.075f)<.0001f,
              "The worker reaches the stored endpoint and keeps its walking frame through child completion");
        game.update(.075f,{});
        check(game.objectPosition(hunter)==arrival && game.objectGraphicForTesting(hunter)==7035,
              "The following attack update switches from walking to the strike sprite");
    }
    check(game.initScenario(scenario,&error),error.c_str());
    const auto shepherd=game.spawnObjectForTesting(1,293,1,21.f,16.55f);
    const auto bantha=game.spawnObjectForTesting(1,833,1,21.f,16.f);
    check(shepherd && bantha && game.issueGatherForTesting(shepherd,bantha),"Assign shepherd at melee contact");
    for (int step=0;step<7;++step) game.update(.075f,{});
    check(game.objectHitPoints(bantha)==7.f,"Owned Bantha keeps full health before attack frame four");
    game.update(.075f,{});
    check(game.objectHitPoints(bantha)==0.f,"Shepherd's melee packet kills the Bantha on attack frame four");
    const auto finishWorldUpdate = [](uint32_t state) {
        state=swgb::genieRandomDraw(state); // Normal owner.
        state=swgb::genieRandomDraw(state); // Auxiliary pass.
        swgb::genieRandomDraw(state); // World checkpoint.
        return state;
    };
    uint32_t endOfAttack=game.worldCheckpointForTesting().value();
    swgb::genieRandomDraw(endOfAttack); // 423747 chooses the standing sprite's initial frame.
    swgb::genieRandomDraw(endOfAttack); // 423c68 chooses its animation time.
    endOfAttack=finishWorldUpdate(endOfAttack);
    game.update(.075f,{});
    check(game.legacyRandomForTesting()==endOfAttack,
          "Completing the herder's attack installs the randomized standing sprite");
    game.update(.075f,{});
    check(game.objectGraphicForTesting(shepherd)==7041,"The herder stands while facing the carcass");
    uint32_t workStart=game.worldCheckpointForTesting().value();
    swgb::genieRandomDraw(workStart); // 423747 and 423c68 initialize the working sprite.
    swgb::genieRandomDraw(workStart);
    workStart=finishWorldUpdate(workStart);
    game.update(.075f,{});
    check(game.legacyRandomForTesting()==workStart && game.objectGraphicForTesting(shepherd)==10424,
          "Herder installs the civilization's working sprite once on reaching gather state 7");
    check(game.objectCarriedAmount(shepherd)==0.f,"Carcass movement and facing finish before first food");
    game.update(.075f,{});
    check(game.objectCarriedAmount(shepherd)>0.f,"A herder in contact collects food on the fourth update after the strike");

    check(game.initScenario(scenario,&error),error.c_str());
    check(game.spawnObjectForTesting(1,109,1,13.f,25.f) && game.spawnObjectForTesting(0,350,0,6.5f,22.5f),
          "Create a livestock chase beside a tree");
    const auto hunter=game.spawnObjectForTesting(1,83,1,5.2775655f,32.f-8.319374f);
    const auto chaseTarget=game.spawnObjectForTesting(1,833,1,6.700256f,32.f-10.493706f);
    check(game.issueGatherForTesting(hunter,chaseTarget),"Order the hunter around the tree");
    const auto initial=game.objectPosition(hunter);
    game.update(.075f,{});
    check(game.objectPosition(hunter)==initial,"Installing the livestock chase holds the current position");
    game.update(.075f,{});
    const auto moved=game.objectPosition(hunter);
    check(std::abs(moved[0]-5.290945f)<.00002f && std::abs((32.f-moved[1])-8.377865f)<.00002f,
          "The hunter follows the original local bypass around a tree on the first step");

    {
        auto clearing=scenario;
        clearing.map.width=clearing.map.height=120;
        clearing.map.tiles.assign(120*120,{});
        clearing.units.clear();
        check(game.initScenario(clearing,&error),error.c_str());
        const auto place=[&](int master,float x,float y) {
            return game.spawnObjectForTesting(1,master,1,y,120.f-x);
        };
        place(109,14.f,82.f);
        const auto prey=place(833,16.308882f,81.190125f);
        place(83,14.66730f,78.98211f);
        place(83,15.09068f,79.72469f);
        const auto peer=place(83,12.86853f,79.30078f);
        const auto hunter=place(83,12.89751f,79.70078f);
        check(game.issuePointMoveForTesting(peer,79.30078f,120.f-11.5f),"Start the departing worker");
        game.update(.075f,{}); // Install its route before the hunter starts.
        check(game.issueGatherForTesting(hunter,prey),"Start a pursuit beside a departing worker");
        const auto start=game.objectPosition(hunter);
        game.update(.075f,{});
        check(game.objectPosition(hunter)==start,"The hunter installs the route before moving");
        game.update(.075f,{});
        const auto moved=game.objectPosition(hunter);
        check(std::hypot(moved[0]-79.66281f,120.f-moved[1]-12.94396f)<.00003f,
              "The hunter takes its predicted first step as the other worker crosses the route");
    }

    for (bool movingPrey : {false,true}) {
        check(game.initScenario(scenario,&error),error.c_str());
        const auto place=[&](int master,float x,float y) {
            return game.spawnObjectForTesting(1,master,1,y,32.f-x);
        };
        place(109,19.f,18.f);
        const auto prey=place(833,16.5f,17.4f);
        const auto peer=place(83,13.f,12.f),hunter=place(83,16.5f,15.f);
        check(game.issueGatherForTesting(hunter,prey),"Begin a pursuit toward the livestock near its depot");
        for (int tick=0;tick<5;++tick) game.update(.075f,{});
        const auto before=game.objectPosition(hunter);
        const float peerX=before[0]+.4f,peerY=before[1]+.48f;
        check(game.moveObjectForTesting(peer,peerX,peerY) &&
              game.restoreMovementRouteForTesting(peer,peerX,peerY-2.f,{{peerX,peerY-2.f}}),
              "Walk a peer across the hunter's final approach");
        for (int tick=5;tick<16;++tick) game.update(.075f,{});
        const auto held=game.objectPosition(hunter);
        check(std::abs(held[0]-15.36f)<.00003f,"The hunter holds its admitted position inside herd range");
        if (movingPrey) check(game.moveObjectForTesting(prey,21.f,15.5f),"Move the prey during the retry");
        for (int tick=16;tick<=40;++tick) game.update(.075f,{});
        if (movingPrey)
            check(game.objectPosition(hunter)[0]>held[0]+1.f,"The hunter follows the updated prey position");
        else {
            check(game.objectPosition(hunter)==held && game.objectHitPoints(prey)==7.f,
                  "A blocked pursuit keeps its child while the in-range searches return no nodes");
            check(game.loadAiSourceForTesting(1,"hunt-retry","(defrule (true) => (disable-self))",{},&error),
                  error.c_str());
            for (int tick=0;tick<16 && game.aiGatherTargetForTesting(hunter)==prey;++tick)
                game.update(.075f,{});
            check(game.aiGatherTargetForTesting(hunter)!=prey && game.objectHitPoints(prey)==7.f,
                  "After exhausting the pursuit the computer releases its claimed livestock");
        }
    }

    {
        auto huntMap=scenario;
        huntMap.map.width=huntMap.map.height=120;
        huntMap.map.tiles.assign(120*120,{});
        huntMap.units.clear();
        check(game.initScenario(huntMap,&error),error.c_str());
        const auto scoutHunter=game.spawnObjectForTesting(1,83,1,80.5f,111.5f);
        const auto herdTarget=game.spawnObjectForTesting(1,833,1,81.f,108.5f);
        check(scoutHunter && herdTarget && game.issueGatherForTesting(scoutHunter,herdTarget),
              "Start a live livestock pursuit on a straight diagonal");
        for (int step=0;step<16;++step) game.update(.075f,{});
        check(game.objectPosition(scoutHunter)==std::array<float,2>{80.6479721069336f,120.f-9.387761116027832f},
              "The gatherer retains its physical heading across movement updates during a live pursuit");
        const auto depot=game.spawnObjectForTesting(1,109,1,83.f,103.f);
        const auto detour=game.objectRegionLegForTesting(scoutHunter,depot,83.f,103.f,.1f);
        check(detour.size()==2 && detour.front()==std::array<float,2>{80.256843567f,108.270378113f},
              "The gatherer's next route uses its physical position for the tangent around the herd");
    }

    check(game.initScenario(scenario,&error),error.c_str());
    check(game.spawnObjectForTesting(1,109,1,10.f,18.f) && game.spawnObjectForTesting(0,350,0,6.5f,17.5f),
          "Create a carcass approach at the corner of a Command Center");
    const auto collector=game.spawnObjectForTesting(1,293,1,2.299217f,32.f-15.185607f);
    const auto carcass=game.spawnObjectForTesting(1,833,1,9.000526f,32.f-11.647450f);
    check(game.damageObjectForTesting(carcass,100),"Slaughter the livestock before assigning the collector");
    game.update(.075f,{});
    check(game.issueGatherForTesting(collector,carcass),"Order a distant worker to gather from the carcass");
    const auto origin=game.objectPosition(collector);
    game.update(.075f,{});
    check(game.objectPosition(collector)==origin,"The new carcass movement child holds its installation update");
    game.update(.075f,{});
    const auto first=game.objectPosition(collector);
    check(std::abs(first[0]-2.350793f)<.00002f && std::abs((32.f-first[1])-15.154951f)<.00002f,
          "The collector walks toward the last coarse tile before the carcass");
    for (int step=2;step<=118;++step) game.update(.075f,{});
    const auto arrived=game.objectPosition(collector);
    check(std::abs(arrived[0]-8.385318f)<.0002f && std::abs((32.f-arrived[1])-11.568165f)<.0002f &&
          game.objectGraphicForTesting(collector)==7060,"The movement child retains walking art on arrival");
    game.update(.075f,{});
    check(game.objectPosition(collector)==arrived && game.objectGraphicForTesting(collector)==7041,
          "The hunter faces the carcass and switches to standing");
    game.update(.075f,{});
    check(game.objectGraphicForTesting(collector)==10424 && game.objectCarriedAmount(collector)==0.f,
          "Work animation starts one update before gathering");
    game.update(.075f,{});
    check(std::abs(game.objectCarriedAmount(collector)-.02475f)<.00001f,
          "The collector receives its first food after the work animation begins");

    check(game.initScenario(scenario,&error),error.c_str());
    check(game.spawnObjectForTesting(1,109,1,13.f,25.f) && game.spawnObjectForTesting(0,350,0,6.5f,22.5f),
          "Create a livestock chase across the full width of a tree");
    const auto chaser=game.spawnObjectForTesting(1,83,1,5.485426f,32.f-9.132229f);
    const auto prey=game.spawnObjectForTesting(1,833,1,7.821183f,32.f-9.592033f);
    check(game.issueGatherForTesting(chaser,prey),"Order the hunter across a blocked direct leg");
    const auto preyPosition=game.objectPosition(prey);
    for (int step=0;step<9;++step) game.update(.075f,{});
    const auto corner=game.objectPosition(chaser);
    check(std::abs(corner[0]-5.8f)<.00001f && std::abs((32.f-corner[1])-8.8f)<.00001f,
          "The hunter reaches the expanded tree corner before beginning its attack chase");
    for (int step=0;step<45;++step) game.update(.075f,{});
    check(game.objectPosition(prey)==preyPosition && game.objectHitPoints(prey)==0.f &&
          game.objectCarriedAmount(chaser)>0.f,"Contact with the target alone permits slaughter without pushing it away");

    {
        check(game.initScenario(scenario,&error),error.c_str());
        check(game.spawnObjectForTesting(0,350,0,10.5f,21.5f),"Place a tree touching the last pursuit step");
        const auto stillPrey=game.spawnObjectForTesting(1,833,1,9.9487534f,32.f-11.6274328f);
        const auto hunter=game.spawnObjectForTesting(1,83,1,9.807043f,32.f-10.640433f);
        check(stillPrey && hunter && game.issueGatherForTesting(hunter,stillPrey),
              "Order a hunter toward a stationary Bantha from the west");
        for (int tick=0;tick<11;++tick) game.update(.075f,{});
        const auto contact=game.objectPosition(hunter);
        check(std::abs(contact[0]-9.87526f)<.0001f && std::abs(32.f-contact[1]-11.11556f)<.0001f,
              "The hunter crosses the last partial tile before stopping at the animal's footprint");
        for (int tick=0;tick<7;++tick) game.update(.075f,{});
        check(game.objectHitPoints(stillPrey)==0.f && game.objectPosition(hunter)==contact,
              "The stationary strike kills the Bantha from the contact position");
        for (int tick=0;tick<3;++tick) game.update(.075f,{});
        check(game.objectCarriedAmount(hunter)==0.f,"Entering the carcass work state transfers no food");
        game.update(.075f,{});
        check(std::abs(game.objectCarriedAmount(hunter)-.02475f)<.00001f,
              "The hunter receives food four updates after the lethal strike");
    }

    check(game.initScenario(scenario,&error),error.c_str());
    check(game.spawnObjectForTesting(1,109,1,13.f,25.f),"Place the Command Center between hunter and prey");
    const auto distantHunter=game.spawnObjectForTesting(1,83,1,15.5f,27.5f);
    const auto distantPrey=game.spawnObjectForTesting(1,833,1,9.118778f,19.5f);
    check(game.issueGatherForTesting(distantHunter,distantPrey),"Order the hunter around the Command Center");
    for (int step=0;step<2;++step) game.update(.075f,{});
    const auto firstStep=game.objectPosition(distantHunter);
    check(std::abs(firstStep[0]-15.44012f)<.0001f && std::abs(firstStep[1]-27.49618f)<.0001f,
          "The distant hunter approaches the near corner of the original coarse route");

    {
        check(game.initScenario(scenario,&error),error.c_str());
        const auto place=[&](int unit,float x,float y){return game.spawnObjectForTesting(1,unit,1,y,32.f-x);};
        const auto center=place(109,14,18),hunter=place(83,11.5f,20.5f),animal=place(833,14.47927f,15.60365f);
        check(center && place(83,16.5f,16.9f) && place(833,16.35150f,20.35150f) &&
              game.issueGatherForTesting(hunter,animal),"Pursue livestock around two occupied corners of the depot");
        for (int tick=0;tick<91;++tick) game.update(.075f,{});
        const auto corner=game.objectPosition(hunter);
        check(std::hypot(32.f-corner[1]-16.9015f,corner[0]-20.9015f)<.001f,
              "The hunter reaches the partial regional waypoint beside the herd");
        game.update(.075f,{});
        const auto next=game.objectPosition(hunter);
        check(std::abs(next[1]-corner[1])<.001f && std::abs(next[0]-corner[0]+.06f)<.001f,
              "The first step from the corner follows the next locally refined leg past the worker");
    }
    check(game.initScenario(scenario,&error),error.c_str());
    check(game.spawnObjectForTesting(1,109,1,10.f,18.f),"Spawn the depot beside the carcass");
    const auto carrier=game.spawnObjectForTesting(1,293,1,8.885345f,32.f-11.048071f);
    for (const auto &pose:std::array<std::array<float,2>,3>{{{13.5f,7.6057f},{14.47927f,7.60365f},{11.62743f,9.94875f}}})
        check(game.spawnObjectForTesting(1,833,1,pose[1],32.f-pose[0]),"Place the herd beside the depot");
    check(game.spawnObjectForTesting(0,350,0,6.5f,17.5f) && game.spawnObjectForTesting(0,350,0,10.5f,21.5f),
          "Place the trees bordering the depot");
    check(game.spawnObjectForTesting(1,293,1,11.212f,32.f-10.856f),"Place another worker south of the entrance");
    const auto source=game.spawnObjectForTesting(1,833,1,9.000526f,32.f-11.647450f);
    const auto neighbor=game.spawnObjectForTesting(1,293,1,8.39196f,32.f-11.564195f);
    check(neighbor,"Spawn a second worker at the depot corner");
    check(game.damageObjectForTesting(source,100),"Slaughter the livestock beside the depot");
    game.update(.075f,{});
    check(game.issueGatherForTesting(carrier,source),"Gather beside the occupied depot entrance");
    for (int step=0;step<40 && game.objectCarriedAmount(carrier)==0;++step) game.update(.075f,{});
    check(game.objectCarriedAmount(carrier)>0,"Carrier harvests the carcass");
    check(game.setWorkerCargoForTesting(carrier,0,9.888466835f),"Start the last food transfer");
    const auto harvestPosition=game.objectPosition(carrier);
    game.update(.075f,{});
    check(game.objectCarriedAmount(carrier)==10.f && game.objectGraphicForTesting(carrier)==10424,
          "The last harvest fills the load before changing the work sprite");
    game.update(.075f,{});
    check(game.objectPosition(carrier)==harvestPosition && game.objectGraphicForTesting(carrier)==10415,
          "The delivery child installs the civilization's carrying sprite before its first step");
    for (int step=0;step<24;++step) game.update(.075f,{});
    const auto atDepot=game.objectPosition(carrier);
    check(std::abs(atDepot[0]-7.99196f)<.0001f && std::abs((32.f-atDepot[1])-11.70419f)<.0001f &&
          game.objectCarriedAmount(carrier)==10.f,"The loaded worker reaches the near depot face around its neighbor");
    game.update(.075f,{});
    check(game.objectCarriedAmount(carrier)==0 && game.objectGraphicForTesting(carrier)==10415,
          "On deposit the completed child retains the carrying sprite");
    for (int step=0;step<16;++step) game.update(.075f,{});
    const auto returned=game.objectPosition(carrier);
    check(std::abs(returned[0]-8.35196f)<.0001f && std::abs((32.f-returned[1])-11.16419f)<.0001f &&
          game.objectGraphicForTesting(carrier)==7060,"The unloaded worker returns around the same neighbor");
    for (int step=0;step<3;++step) game.update(.075f,{});
    check(std::abs(game.objectCarriedAmount(carrier)-.02475f)<.00001f &&
          game.objectGraphicForTesting(carrier)==10424,"The return child retires before harvest resumes");
    check(game.moveObjectForTesting(neighbor,20.f,15.f) && game.setWorkerCargoForTesting(carrier,0,9.888466835f),
          "Remove the neighboring worker before the next delivery");
    for (int step=0;step<11;++step) game.update(.075f,{});
    const auto secondArrival=game.objectPosition(carrier);
    check(std::abs(secondArrival[0]-8.33718f)<.0001f && std::abs((32.f-secondArrival[1])-11.70398f)<.0001f &&
          game.objectCarriedAmount(carrier)==10.f,"The second delivery stops in range before the bypass waypoint");
    game.update(.075f,{});
    check(game.objectCarriedAmount(carrier)==0.f && game.objectGraphicForTesting(carrier)==10415,
          "The second loaded movement child deposits on the following update");
    for (int step=0;step<5;++step) game.update(.075f,{});
    check(std::abs(game.objectCarriedAmount(carrier)-.02475f)<.00001f,
          "The clear return leg reaches the carcass in one movement step");

    {
        check(game.initScenario(scenario,&error),error.c_str());
        const auto spawn=[&](int owner,int master,float x,float y) {
            return game.spawnObjectForTesting(owner?1:0,master,owner,y,32.f-x);
        };
        check(spawn(1,109,14,10),"Place the Command Center along the regional route");
        const auto carcass=spawn(1,833,11.64745f,9.00053f);
        check(game.damageObjectForTesting(carcass,100) && spawn(1,833,16.351507f,12.351517f) &&
              spawn(1,833,16.350506f,11.47213f),"Place a carcass beyond two settled herd members");
        const auto worker=spawn(1,83,21.73207f,9.68306f);
        game.update(.075f,{});
        check(game.issueGatherForTesting(worker,carcass),"Route a collector through the occupied region");
        for (int tick=0;tick<98;++tick) game.update(.075f,{});
        const auto near=game.objectPosition(worker);
        check(std::hypot(near[0]-12.901517f,32.f-near[1]-16.901507f)<.0001f,
              "The collector reaches the near corner of the herd before the regional waypoint");
        for (int tick=0;tick<18;++tick) game.update(.075f,{});
        const auto far=game.objectPosition(worker);
        check(std::hypot(far[0]-12.901517f,32.f-far[1]-15.801507f)<.0001f,
              "The collector follows the registered herd face to its far corner");
    }

    {
        check(game.initScenario(scenario,&error),error.c_str());
        const auto tree=game.spawnObjectForTesting(0,350,0,10.5f,21.5f);
        const auto forester=game.spawnObjectForTesting(1,83,1,10.5f,32.f-11.21f);
        check(game.issueGatherForTesting(forester,tree),"Assign the first worker to fell the tree");
        for (int tick=0;tick<400 && !game.objectFelled(tree);++tick) game.update(.075f,{});
        check(game.objectFelled(tree) && game.stopUnitForTesting(forester) && game.moveObjectForTesting(forester,20,20),
              "Leave a felled tree clear for the next worker");
        const auto collector=game.spawnObjectForTesting(1,293,1,12.5f,20.5f);
        check(game.issueGatherForTesting(collector,tree),"Send another worker to the existing stump");
        for (int tick=0;tick<25;++tick) game.update(.075f,{});
        const auto arrived=game.objectPosition(collector);
        check(std::hypot(arrived[0]-11.212035f,32.f-arrived[1]-10.856018f)<.0001f &&
              game.objectGraphicForTesting(collector)==7277,
              "The collector walks toward the center and stops beside the stump");
        for (int tick=0;tick<3;++tick) game.update(.075f,{});
        check(game.objectPosition(collector)==arrived && std::abs(game.objectCarriedAmount(collector)-.02925f)<.00001f,
              "The collector faces the stump and takes the first carbon on its third update after arrival");
    }

    {
        auto clearing=scenario;
        clearing.map.width=clearing.map.height=64;
        clearing.map.tiles.resize(64*64);
        check(game.initScenario(clearing,&error),error.c_str());
        const auto place=[&](int owner,int master,float x,float y) {
            return game.spawnObjectForTesting(owner?1:0,master,owner,y,64.f-x);
        };
        place(1,109,47,13);
        const auto tree=place(0,350,46.5f,19.5f),worker=place(1,83,47.03199f,18.79775f);
        place(1,303,47.46911f,15.34556f);
        place(1,303,46.83536f,15.31153f);
        place(1,83,46.82613f,15.86153f);
        check(game.issueGatherForTesting(worker,tree),"Gather north of an occupied depot entrance");
        for (int tick=0;tick<400 && !game.objectCarriedAmount(worker);++tick) game.update(.075f,{});
        check(game.objectCarriedAmount(worker)>0 && game.setWorkerCargoForTesting(worker,1,9.85f),
              "Complete the last transfer before returning to the depot");
        for (int tick=0;tick<73;++tick) game.update(.075f,{});
        const auto arrival=game.objectPosition(worker);
        check(game.objectCarriedAmount(worker)==10.f && std::abs(arrival[0]-15.17556f)<.001f &&
              std::abs((64.f-arrival[1])-48.01911f)<.001f,"The carrier reaches the near face via the regional waypoint");
        game.update(.075f,{});
        check(game.objectPosition(worker)==arrival && game.objectCarriedAmount(worker)==0.f,
              "Contact with the depot finishes the regional approach and credits the load on the next update");
    }
    {
        auto clearing=scenario;
        clearing.map.width=clearing.map.height=64;
        clearing.map.tiles.resize(64*64);
        check(game.initScenario(clearing,&error),error.c_str());
        const auto place=[&](int owner,int master,float x,float y) {
            return game.spawnObjectForTesting(owner?1:0,master,owner,y,64.f-x);
        };
        place(1,109,47,13);
        place(1,70,48,4);
        place(0,350,47.5f,9.5f);
        const auto tree=place(0,350,49.5f,6.5f),worker=place(1,83,44.5f,15.5f);
        check(game.issueGatherForTesting(worker,tree),"Send a cutter around the Command Center");
        const std::array<float,2> end{7.5f,14.5f};
        for (int tick=0;tick<250 && game.objectPosition(worker)!=end;++tick) game.update(.075f,{});
        check(game.objectPosition(worker)==end,"The regional path ends in the tile beside the tree");
        game.update(.075f,{});
        const auto step=game.objectPosition(worker);
        check(std::abs(step[0]-7.44f)<.0001f && step[1]==end[1],
              "The cutter moves toward the trunk on the very next update");
    }
    for (const auto [carrying,offTurn] : {std::pair{false,false},std::pair{true,false},std::pair{true,true}}) {
        auto clearing=scenario;
        clearing.map.width=clearing.map.height=120;
        clearing.map.tiles.resize(120*120);
        check(game.initScenario(clearing,&error),error.c_str());
        const auto place=[&](int owner,int master,float x,float y) {
            return game.spawnObjectForTesting(owner,master,owner,y,120.f-x);
        };
        place(1,109,47,13);
        place(1,70,48,4);
        place(0,350,47.5f,9.5f);
        const auto stump=place(0,350,49.5f,6.5f),helper=place(1,83,49.5f,7.2f);
        check(game.issueGatherForTesting(helper,stump),"Fell the tree beside the clipped regional endpoint");
        for (int tick=0;tick<200 && !game.objectFelled(stump);++tick) game.update(.075f,{});
        check(game.objectFelled(stump) && game.stopUnitForTesting(helper) && game.moveObjectForTesting(helper,20,20),
              "Leave the stump available to a second cutter");
        if (offTurn) game.update(.075f,{});
        const auto worker=place(1,83,49.161682f,14.504064f);
        check(game.issueGatherForTesting(worker,stump),"Send the second cutter back to the stump");
        const float initialCargo=carrying ? 3.308757f : 0.f;
        if (carrying)
            check(game.setWorkerCargoForTesting(worker,1,initialCargo),"Carry carbon during the blocked approach");
        const std::array<float,2> end{7.5f,70.5f};
        for (int tick=0;tick<250 && game.objectPosition(worker)!=end;++tick) game.update(.075f,{});
        check(game.objectPosition(worker)==end,"The regional return route reaches the neighboring tile");
        const int walking=game.objectGraphicForTesting(worker);
        for (int tick=0;tick<36;++tick) {
            game.update(.075f,{});
            check(game.objectPosition(worker)==end && game.objectGraphicForTesting(worker)==walking &&
                  game.objectCarriedAmount(worker)==initialCargo,"A zero-length final leg keeps its walking graphic across ten attempts");
        }
        game.update(.075f,{});
        if (carrying) {
            check(game.objectPosition(worker)==end && game.objectGraphicForTesting(worker)==walking,
                  "A failed gather action retains its carrying graphic until the parent releases");
            check((game.selectedActorOwnerForTesting()!=1)==offTurn,"Schedule the gather release on the intended owner turn");
            game.update(.075f,{});
            if (offTurn) {
                check(game.objectPosition(worker)==end && game.objectGraphicForTesting(worker)==walking,
                      "An unselected owner keeps the carrying graphic after the gather action releases");
                game.update(.075f,{});
            }
        }
        const int standing=game.objectGraphicForTesting(worker);
        check(game.objectPosition(worker)==end && standing!=walking,"The gather parent retires the failed movement");
        if (!carrying) {
            check(game.selectedActorOwnerForTesting()==1,"Release the empty gather on its owner turn");
            uint32_t expected=16473;
            game.seedLegacyRandomForTesting(expected);
            expected=swgb::genieRandomDraw(expected); // ActorAI forwards 505/613 to the owner.
            expected=swgb::genieRandomDraw(expected); // Normal owner update.
            expected=swgb::genieRandomDraw(expected); // Auxiliary world pass.
            const auto checkpoint=swgb::genieRandomDraw(expected);
            game.update(.075f,{});
            check(game.objectPosition(worker)==end && game.objectGraphicForTesting(worker)==standing,
                  "Releasing the gather action keeps the standing graphic");
            check(game.worldCheckpointForTesting()==checkpoint && game.legacyRandomForTesting()==expected,
                  "The gather failure reaches the normal owner even without a strategic AI");
        }
        for (int tick=0;tick<25 && game.objectCarriedAmount(worker)==initialCargo;++tick) game.update(.075f,{});
        check(std::abs(game.objectPosition(worker)[0]-7.2f)<.0001f && game.objectCarriedAmount(worker)>initialCargo,
              "The new gather action takes the direct final leg to the stump and starts collecting");
    }
    {
        auto clearing=scenario;
        clearing.map.width=clearing.map.height=120;
        clearing.map.tiles.resize(120*120);
        check(game.initScenario(clearing,&error),error.c_str());
        const auto place=[&](int owner,int master,float x,float y) {
            return game.spawnObjectForTesting(owner,master,owner,y,120.f-x);
        };
        place(1,109,14,82);
        const auto stump=place(0,350,14.5f,78.5f),helper=place(1,83,13.8f,78.6f);
        check(game.issueGatherForTesting(helper,stump),"Fell the tree beside the Command Center");
        for (int tick=0;tick<200 && !game.objectFelled(stump);++tick) game.update(.075f,{});
        check(game.objectFelled(stump) && game.stopUnitForTesting(helper) &&
              game.moveObjectForTesting(helper,88.f,107.f),"Clear the approach to the stump");
        place(1,833,14.47927f,79.60365f);
        const auto first=place(1,83,11.5f,84.5f);
        check(game.issueGatherForTesting(first,stump),"Send a cutter around the depot to its stump");
        for (int tick=0;tick<230 && !game.objectCarriedAmount(first);++tick) game.update(.075f,{});
        check(game.objectCarriedAmount(first)>0 && game.physicalPositionForTesting(first)==std::array<float,2>{13.8f,77.8f},
              "The gather child keeps the physical stump corner when correcting its position");
        check(game.stopUnitForTesting(first) && game.moveObjectForTesting(first,89.f,107.f),
              "Clear the stump for the crossing-worker approach");
        const auto cutter=place(1,83,11.3526f,82.59347f),crossing=place(1,83,13.35f,79.017f);
        check(game.issueGatherForTesting(cutter,stump),"Approach the stump around the depot");
        for (int tick=0;tick<66;++tick) game.update(.075f,{});
        const auto from=game.objectPosition(cutter);
        check(game.moveObjectForTesting(crossing,from[0]-.15f,from[1]-.49f) &&
              game.restoreMovementRouteForTesting(crossing,from[0],from[1]+1.f,{{from[0],from[1]+1.f}}),
              "Send a worker across the locally refined leg");
        for (int tick=66;tick<=92;++tick) game.update(.075f,{});
        const auto turn=game.objectPosition(cutter);
        check(std::hypot(120.f-turn[1]-13.54694f,turn[0]-78.94494f)<.001f,
              "The cutter replans toward the original regional tile after a moving obstruction crosses its detour");
    }
    {
        auto clearing=scenario;
        clearing.map.width=clearing.map.height=120;
        clearing.map.tiles.resize(120*120);
        check(game.initScenario(clearing,&error),error.c_str());
        const auto place=[&](int owner,int master,float x,float y) {
            return game.spawnObjectForTesting(owner,master,owner,y,120.f-x);
        };
        place(1,109,14,82);
        place(0,350,14.5f,78.5f);
        const auto carcass=place(1,833,14.47927f,79.60365f);
        check(game.damageObjectForTesting(carcass,100),"Prepare a carcass between the depot and a tree");
        for (int tick=0;tick<24;++tick) game.update(.075f,{});
        const float occupied[][2]={{12.97333f,79.30074f},{13.78478f,79.06575f},{12.89752f,79.70074f},
                                   {13.31060f,78.5256f},{13.37333f,79.01884f},{15.09068f,79.72468f},{15.08f,79.2f}};
        std::vector<uint32_t> neighbors;
        for (const auto &xy:occupied) neighbors.push_back(place(1,83,xy[0],xy[1]));
        const auto worker=place(1,83,13.11327f,78.13139f);
        check(game.issueGatherForTesting(worker,carcass),"Route a hunter through crowded workers");
        for (int tick=0;tick<16;++tick) game.update(.075f,{});
        for (auto neighbor:neighbors) game.moveObjectForTesting(neighbor,65.f,110.f);
        for (int tick=16;tick<=24;++tick) game.update(.075f,{});
        const auto next=game.objectPosition(worker);
        check(std::hypot(120.f-next[1]-13.78571f,next[0]-78.72402f)<.001f,
              "The gather child follows the new leg on the first update after its partial endpoint");
    }
    for (bool computer : {false,true}) {
        auto clearing=scenario;
        clearing.map.width=clearing.map.height=120;
        clearing.map.tiles.resize(120*120);
        check(game.initScenario(clearing,&error),error.c_str());
        const auto place=[&](int owner,int master,float x,float y) {
            return game.spawnObjectForTesting(owner,master,owner,y,120.f-x);
        };
        place(1,109,14,82);
        place(0,350,14.5f,78.5f);
        const auto carcass=place(1,833,13.51073f,79.65709f);
        check(game.damageObjectForTesting(carcass,100),"Prepare a carcass near the working area");
        for (int tick=0;tick<24;++tick) game.update(.075f,{});
        place(1,83,12.94791f,79.30074f);
        place(1,83,12.89752f,79.70074f);
        const auto peer=place(1,83,10.f,75.f),hunter=place(1,83,12.50609f,79.72450f);
        check(game.issueGatherForTesting(hunter,carcass),"Route the hunter past the other workers");
        for (int tick=0;tick<5;++tick) game.update(.075f,{});
        check(game.issuePointMoveForTesting(peer,75.5f,110.f),"Move the peer after the hunter plans its route");
        for (int tick=5;tick<16;++tick) game.update(.075f,{});
        check(game.moveObjectForTesting(peer,79.06575f,120.f-13.78478f),"Place the peer against the final approach");
        for (int tick=16;tick<=29;++tick) game.update(.075f,{});
        const auto held=game.objectPosition(hunter);
        const int walking=game.objectGraphicForTesting(hunter);
        for (int tick=30;tick<=65;++tick) {
            game.update(.075f,{});
            check(game.objectPosition(hunter)==held && game.objectGraphicForTesting(hunter)==walking &&
                  game.objectCarriedAmount(hunter)==0.f,"Hunter retries an obstructed final step inside work range");
        }
        game.update(.075f,{});
        check(game.objectGraphicForTesting(hunter)!=walking && game.objectCarriedAmount(hunter)==0.f,
              "The gather action releases its movement child after all retries");
        if (computer) {
            check(game.loadAiSourceForTesting(1,"gather-retry","(defrule (true) => (disable-self))",{},&error),
                  error.c_str());
            for (int tick=0;tick<12 && game.aiGatherTargetForTesting(hunter);++tick) game.update(.075f,{});
            check(!game.aiGatherTargetForTesting(hunter),"The failed order releases its worker for AI reassignment");
            continue;
        }
        for (int tick=0;tick<12 && game.objectCarriedAmount(hunter)==0.f;++tick) game.update(.075f,{});
        check(game.objectPosition(hunter)==held && game.objectCarriedAmount(hunter)>0.f,
              "The reissued order starts gathering in range from the same position");
    }
    {
        auto crossing=scenario;
        crossing.map.width=crossing.map.height=120;
        crossing.map.tiles.resize(120*120);
        check(game.initScenario(crossing,&error),error.c_str());
        const auto place=[&](int owner,int master,float x,float y) {
            return game.spawnObjectForTesting(owner,master,owner,y,120.f-x);
        };
        place(1,109,14,82);
        const auto stump=place(0,350,14.5f,78.5f),helper=place(1,83,13.786f,78.733f);
        check(game.issueGatherForTesting(helper,stump),"Prepare a felled tree near the depot");
        for (int i=0;i<200 && !game.objectFelled(stump);++i) game.update(.075f,{});
        check(game.objectFelled(stump) && game.stopUnitForTesting(helper),"Leave the felled tree available");
        const auto tree=place(0,350,20.5f,85.5f),cutter=place(1,83,11.780248f,79.99189f);
        place(1,83,11.758646f,80.39189f);
        const auto returning=place(1,83,11.80437f,82.957176f);
        place(1,83,11.04223f,81.59855f);
        place(1,83,11.00303f,81.19855f);
        place(1,83,11.635267f,82.582336f);
        const auto blocker=place(1,83,16.35f,84.35f);
        check(game.issueGatherForTesting(returning,stump),"Route a returning worker around the depot");
        for (int i=0;i<20;++i) game.update(.075f,{});
        check(game.issueGatherForTesting(cutter,tree),"Send the earlier cutter across the returning worker's route");
        for (int i=20;i<=46;++i) {
            if (i==32) check(game.moveObjectForTesting(blocker,90.5f,98.f),"Clear the next regional waypoint");
            game.update(.075f,{});
        }
        const auto turn=game.objectPosition(cutter),held=game.objectPosition(returning);
        check(std::hypot(120.f-turn[1]-10.60303f,turn[0]-80.79855f)<.005f &&
              std::hypot(120.f-held[1]-10.55482f,held[0]-81.16103f)<.007f,
              "Both workers commit the pending step while the cutter turns onto the revised path");
        for (int i=0;i<6;++i) game.update(.075f,{});
        check(game.objectPosition(returning)==held && 120.f-game.objectPosition(cutter)[1]<10.3f,
              "The cutter advances while the returning worker waits at the crossing");
        game.update(.075f,{});
        check(game.objectPosition(returning)!=held,"The returning worker resumes its regional approach");
        for (int i=54;i<=196;++i) game.update(.075f,{});
        check(game.physicalPositionForTesting(cutter)==std::array<float,2>{16.5f,84.5f},
              "After the crossing the cutter reaches the cleared regional waypoint");
    }
    {
        auto clearing=scenario;
        clearing.map.width=clearing.map.height=120;
        clearing.map.tiles.resize(120*120);
        check(game.initScenario(clearing,&error),error.c_str());
        const auto place=[&](int owner,int master,float x,float y) {
            return game.spawnObjectForTesting(owner,master,owner,y,120.f-x);
        };
        const auto depot=place(1,109,14,82),southTree=place(0,350,11.5f,93.5f);
        const auto east=place(1,83,19.75f,85.5f),south=place(1,83,11.5f,92.8f);
        place(1,12,11.5f,88.5f);
        place(1,87,14.5f,89.5f);
        const auto eastTree=place(0,350,20.5f,85.5f);
        check(game.issueGatherForTesting(south,southTree) && game.issueGatherForTesting(east,eastTree),
              "Assign cutters on two sides of the depot");
        for (int i=0;i<800 && (!game.objectCarriedAmount(south) || !game.objectCarriedAmount(east));++i)
            game.update(.075f,{});
        check(game.objectCarriedAmount(south)>0 && game.objectCarriedAmount(east)>0 &&
              game.setWorkerCargoForTesting(south,1,9.98f),"Start the southern delivery");
        for (int tick=0;tick<=163;++tick) {
            if (tick==135) check(game.setWorkerCargoForTesting(east,1,9.99f),"Start the eastern delivery");
            if (tick==150) {
                check(game.moveObjectForTesting(east,84.41495f,120.f-14.92865f) &&
                      game.restoreMovementRouteForTesting(east,82,106,{{82,106}},depot,.05f),
                      "Restore the eastern carrier heading into the shared entrance");
            }
            game.update(.075f,{});
            const auto pose=game.objectPosition(south);
            if (tick==151) check(pose==std::array<float,2>{84.5f,105.5f},"The southern carrier reaches its regional waypoint");
            if (tick>=152 && tick<=157)
                check(std::hypot(120.f-pose[1]-14.488235f,pose[0]-84.441162f)<.0001f,
                      "The waiting carrier integrates the first step toward the depot");
            if (tick==163) check(game.objectCarriedAmount(south)==0.f,"The carrier delivers after the crossing clears");
        }
    }
    {
        auto clearing=scenario;
        clearing.map.width=clearing.map.height=64;
        clearing.map.tiles.resize(64*64);
        check(game.initScenario(clearing,&error),error.c_str());
        game.spawnObjectForTesting(1,109,1,25,43);
        const auto east=game.spawnObjectForTesting(0,350,0,23.5f,36.5f);
        const auto south=game.spawnObjectForTesting(0,350,0,30.5f,40.5f);
        const auto crossing=game.spawnObjectForTesting(1,83,1,16.5f,40.5f);
        const auto cutter=game.spawnObjectForTesting(1,83,1,22.5f,47.5f);
        check(game.issueGatherForTesting(cutter,east),"Start a regional approach to a standing tree");
        const auto advance=[&](int count) {
            for (int i=0;i<count;++i) game.update(.075f,{});
            return game.objectPosition(cutter);
        };
        advance(24);
        check(game.issueGatherForTesting(crossing,south),"Cross the approach with another cutter");
        const auto before=advance(103),waiting=advance(1);
        check(advance(6)==waiting,"Cutter yields through the crossing");
        const auto resumed=advance(1);
        check(std::hypot(waiting[0]-before[0],waiting[1]-before[1])>.05f &&
              std::hypot(resumed[0]-2*waiting[0]+before[0],resumed[1]-2*waiting[1]+before[1])<.001f,
              "Cutter resumes the clear regional leg on its incoming heading");
        for (int i=0;i<500 && !game.objectFelled(east);++i) game.update(.075f,{});
        check(game.objectFelled(east),"Cutter reaches and fells the tree after yielding");
    }
    {
        auto clearing=scenario;
        clearing.map.width=clearing.map.height=120;
        clearing.map.tiles.resize(120*120);
        check(game.initScenario(clearing,&error),error.c_str());
        const auto place=[&](int owner,int master,float x,float y) {
            return game.spawnObjectForTesting(owner,master,owner,y,120.f-x);
        };
        place(1,109,14,82);
        place(1,12,11.5f,88.5f);
        place(1,87,14.5f,89.5f);
        const auto west=place(0,350,11.5f,93.5f),east=place(0,350,20.5f,85.5f);
        const auto first=place(1,83,11.5f,92.8f),second=place(1,83,19.75f,85.5f);
        check(game.issueGatherForTesting(first,west) && game.issueGatherForTesting(second,east),"Prepare the two stumps");
        for (int i=0;i<800 && (!game.objectFelled(west) || !game.objectFelled(east));++i) game.update(.075f,{});
        check(game.objectFelled(west) && game.objectFelled(east) &&
              game.stopUnitForTesting(first) && game.stopUnitForTesting(second) &&
              game.moveObjectForTesting(first,15,20) && game.moveObjectForTesting(second,15,25),"Clear both approaches");
        const auto crossing=place(1,83,15.10f,84.79f),returning=place(1,83,21.7538185f,77.778267f);
        place(0,217,10.5f,92.5f);
        place(1,833,16.35151f,84.35152f);
        place(1,833,15.65151f,84.31444f);
        check(game.setWorkerCargoForTesting(returning,1,3.3f) && game.issueGatherForTesting(returning,west),
              "Resume timber work with a partial load");
        for (int tick=0;tick<=281;++tick) {
            if (tick==162) {
                const auto p=game.objectPosition(returning);
                check(game.moveObjectForTesting(crossing,p[0]-.6f,p[1]+.8f) && game.issueGatherForTesting(crossing,east),
                      "Send another cutter across the returning worker's approach");
            }
            game.update(.075f,{});
        }
        const auto p=game.objectPosition(returning);
        check(std::hypot(120.f-p[1]-10.8f,p[0]-87.8f)<.001f,
              "The yielding cutter resumes its retained region and reaches the western building corner");
    }
    {
        auto stockMap=scenario;
        stockMap.map.width=stockMap.map.height=120;
        stockMap.map.tiles.resize(120*120);
        check(game.initScenario(stockMap,&error),error.c_str());
        const auto place=[&](int owner,int master,float x,float y) {
            return game.spawnObjectForTesting(owner,master,owner,y,120.f-x);
        };
        check(place(1,109,14.f,82.f),"Place the depot east of the stump");
        const auto first=place(1,83,10.54496002f,81.75773621f);
        const auto second=place(1,83,11.14587402f,82.48542023f);
        const auto tree=place(0,350,10.5f,82.5f);
        check(game.issueGatherForTesting(first,tree) && game.issueGatherForTesting(second,tree),
              "Assign cutters on opposite sides of the stump");
        for (int tick=0;tick<300 && (game.objectCarriedAmount(first)<.02f ||
                 game.objectCarriedAmount(second)<.02f);++tick) game.update(.075f,{});
        check(game.objectCarriedAmount(first)>.02f && game.objectCarriedAmount(second)>.02f &&
              game.setWorkerCargoForTesting(first,1,1.f) && game.setWorkerCargoForTesting(second,1,3.f),
              "Start both working transfers before the stump is exhausted");
        check(place(1,83,11.75869f,80.39201355f) && place(1,83,11.04229f,81.59867f) &&
              place(1,83,11.00307f,81.19868f) && place(1,83,11.63531f,82.58233f) &&
              place(1,303,11.67993f,81.94985f) && place(1,303,11.64750f,81.00070f),
              "Place stationary worker and livestock-sized obstructions along the depot entrance");
        game.setObjectResourceForTesting(tree,.025f);
        const float initial=game.resource(1,1);
        const auto waiting=game.objectPosition(second);
        for (int tick=1;tick<=45;++tick) {
            game.update(.075f,{});
            if (tick<=6) check(game.objectPosition(second)==waiting,"Blocked cutter waits for its local search retry");
            if (tick==7) check(game.objectPosition(second)[0]>waiting[0]+.05f,"The retry opens the south route");
            const float expected=tick<25 ? 0.f : tick<45 ? 3.01f : 4.045f;
            check(std::abs(game.resource(1,1)-initial-expected)<.00002f,
                  "Both cutters reach the depot on the original contact updates");
        }
        check(game.objectPosition(first)[0]==79.992012024f,
              "The north route reaches the stored obstacle face beside the stationary worker");
    }

    {
        check(game.initScenario(scenario,&error),error.c_str());
        const auto spawn=[&](int owner,int master,float x,float y) {
            return game.spawnObjectForTesting(owner?1:0,master,owner,y,32.f-x);
        };
        check(spawn(1,109,14,10),"Place the depot at the end of the carbon delivery");
        const auto obstacle=spawn(1,833,11.679920f,9.94989f);
        const auto tree=spawn(0,350,10.5f,10.5f);
        const auto worker=spawn(1,83,11.219660f,10.545349f);
        check(game.damageObjectForTesting(obstacle,100),"Leave the livestock carcass along the route");
        game.update(.075f,{});
        check(game.issueGatherForTesting(worker,tree),"Gather carbon west of the depot");
        for (int tick=0;tick<1500 && game.objectCarriedAmount(worker)==0.f;++tick) game.update(.075f,{});
        check(game.objectCarriedAmount(worker)>0.f && game.setWorkerCargoForTesting(worker,1,9.9f),
              "Bring the worker to its last carbon collection before delivery");
        for (int tick=0;tick<12;++tick) game.update(.075f,{});
        const auto arrived=game.objectPosition(worker);
        check(std::abs(arrived[0]-10.713165f)<.0001f && std::abs(32.f-arrived[1]-11.829633f)<.0001f &&
              game.objectCarriedAmount(worker)==10.f,"The terminal prediction lands on the carcass tangent");
        game.update(.075f,{});
        check(game.objectPosition(worker)==arrived && game.objectCarriedAmount(worker)==0.f,
              "The worker deposits from that tangent on the following update");
    }

    {
        check(game.initScenario(scenario,&error),error.c_str());
        const auto spawn=[&](int owner,int unit,float x,float y) {
            return game.spawnObjectForTesting(owner?1:0,unit,owner,y,32.f-x);
        };
        check(spawn(1,109,14,10) && spawn(0,350,14.5f,6.5f) && spawn(0,350,10.5f,10.5f),
              "Create a Command Center with trees on two sides");
        const auto builder=spawn(1,293,11.564209f,8.39196014f);
        check(spawn(1,293,11.164207f,8.3527451f) && spawn(1,293,10.8560181f,11.2120361f),
              "Place two workers in gaps around the Command Center");
        const auto carcass=spawn(1,833,11.6474504f,9.0005264f);
        for (auto v:std::array<std::array<float,2>,3>{{{13.5f,7.6057f},{14.47927f,7.60365f},{11.62743f,9.94875f}}})
            check(spawn(1,833,v[0],v[1]),"Place the herd at the depot");
        check(builder && carcass,"Set the builder beside the livestock carcass");
        const auto collector=spawn(1,83,11.5f,12.5f);
        check(game.damageObjectForTesting(carcass,100),"Slaughter the livestock behind the Command Center");
        game.update(.075f,{});
        check(game.issueGatherForTesting(collector,carcass),"Route the collector into the occupied group");
        for (int tick=0;tick<7;++tick) game.update(.075f,{});
        const auto foundation=game.spawnFoundationForTesting(1,70,1,16,9,{builder});
        check(foundation,"Place a foundation beyond the occupied Command Center");
        for (int tick=0;tick<=304;++tick) {
            game.update(.075f,{});
            const auto pos=game.objectPosition(builder);
            if (tick==54) {
                const auto other=game.objectPosition(collector);
                check(std::hypot(32.f-pos[1]-9.69276f,pos[0]-9.57071f)<.001f &&
                      std::hypot(32.f-other[1]-9.8f,other[0]-9.93999f)<.001f,
                      "Builder follows the new exterior corner while the incoming collector yields");
            }
            if (tick==56 || tick==57) {
                const auto other=game.objectPosition(collector);
                const std::array<float,2> expected=tick==56 ? std::array<float,2>{9.8f,9.93999f} :
                                                             std::array<float,2>{9.85348f,9.91279f};
                check(std::hypot(32.f-other[1]-expected[0],other[0]-expected[1])<.001f,
                      "Collector waits through the replan and resumes directly toward the carcass");
            }
            if (tick>=301) {
                const std::array<int,4> graphic{7085,7066,10334,10334};
                check(std::hypot(32.f-pos[1]-21.73003f,pos[0]-15.31617f)<.001f &&
                      game.objectGraphicForTesting(builder)==graphic[tick-301] &&
                      game.objectHitPoints(foundation)==(tick==304?4.f:1.f),
                      "Builder arrives, stands, selects the construction graphic, then credits work");
            }
        }
    }
    {
        auto clearing=scenario;
        const int size=120;
        clearing.map.width=clearing.map.height=size;
        clearing.map.tiles.resize(size*size);
        check(game.initScenario(clearing,&error),error.c_str());
        const auto place=[&](int owner,int master,float x,float y) {
            return game.spawnObjectForTesting(owner?1:0,master,owner,y,size-x);
        };
        place(1,109,69,14);
        place(0,350,65.5f,16.5f);
        place(0,350,68.5f,10.5f);
        const auto carcass=place(1,833,67.581024f,11.6350546f);
        check(game.damageObjectForTesting(carcass,100),"Prepare the carcass beyond the regional waypoint");
        place(1,83,66.200012f,16.5f);
        // A settled herd and the neighboring gatherers occupy the last regional turn.
        place(1,833,66.684975f,13.035054f);
        place(1,833,66.650002f,12.335054f);
        place(1,833,66.304062f,10.636476f);
        place(1,83,66.193893f,11.253462f);
        place(1,83,67.794556f,10.827926f);
        place(1,83,66.996193f,11.785054f);
        const auto hunter=place(1,83,69.39380f,22.70045f);
        game.update(.075f,{});
        check(game.issueGatherForTesting(hunter,carcass),"Route the hunter past the next timber site");
        for (int tick=0;tick<105;++tick) game.update(.075f,{});
        check(place(1,83,66.5f,16),"Occupy the regional approach after the hunter starts walking");
        for (int tick=105;tick<=114;++tick) game.update(.075f,{});
        const auto pos=game.objectPosition(hunter);
        check(std::hypot(size-pos[1]-66.83699f,pos[0]-16.462313f)<.0001f,
              "The hunter turns around the worker and tree before resuming the same regional waypoint");
        for (int tick=115;tick<=275;++tick) game.update(.075f,{});
        const auto turn=game.objectPosition(hunter);
        check(std::hypot(size-turn[1]-66.596191f,turn[0]-11.785054f)<.0001f,
              "The hunter commits the admitted corner beside a stationary herd member");
        for (int tick=276;tick<=289;++tick) game.update(.075f,{});
        const auto arrival=game.objectPosition(hunter);
        check(std::hypot(size-arrival[1]-66.931396f,arrival[0]-11.289554f)<.0001f &&
              game.objectGraphicForTesting(hunter)==7041,
              "Carcass movement ends in work range before the final route vertex");
    }
    for (float cargo : {0.f,.5f}) {
        check(game.initScenario(scenario,&error),error.c_str());
        const auto home=game.spawnObjectForTesting(1,109,1,13.f,17.f);
        const auto worker=game.spawnObjectForTesting(1,293,1,15.5f,19.5f);
        check(game.spawnObjectForTesting(1,833,1,12.75128f,14.66928f) &&
              game.spawnObjectForTesting(1,833,1,11.93799f,14.6088f),"Place livestock against the Command Center");
        const auto carcass=game.spawnObjectForTesting(1,833,1,13.46911f,14.65444f);
        check(home && worker && carcass && game.damageObjectForTesting(carcass,100),"Create carcass behind Command Center");
        game.update(.075f,{});
        check(game.issueGatherForTesting(worker,carcass),"Route worker to the carcass");
        if (cargo>0.f) check(game.setWorkerCargoForTesting(worker,0,cargo),"Retain food when resuming the hunt");
        for (int tick=0;tick<=101;++tick) {
            const auto prior=game.worldCheckpointForTesting().value_or(0);
            game.update(.075f,{});
            if (tick==100 && cargo>0.f)
                check(game.legacyRandomForTesting()==finishWorldUpdate(prior),
                      "A loaded hunter keeps the carrying animation when its movement child finishes");
            const auto pos=game.objectPosition(worker);
            if (tick==67)
                check(std::hypot(32.f-pos[1]-16.5f,pos[0]-15.5f)<.001f,
                      "Worker reaches the unobstructed regional waypoint before planning the carcass leg");
            if (tick==68)
                check(std::hypot(32.f-pos[1]-16.55515f,pos[0]-15.47637f)<.001f,
                      "The next local leg bends around the occupied Command Center");
            if (tick>=99) {
                const std::array<int,3> graphic{cargo>0.f?10415:7060,cargo>0.f?10415:7041,10424};
                check(std::hypot(32.f-pos[1]-17.29553f,pos[0]-14.06401f)<.001f &&
                      game.objectGraphicForTesting(worker)==graphic[tick-99],
                      "Worker reaches the carcass and starts collecting on the original child updates");
            }
        }
    }
    {
        auto clearing=scenario;
        const int size=120;
        clearing.map.width=clearing.map.height=size;
        clearing.map.tiles.resize(size*size);
        check(game.initScenario(clearing,&error),error.c_str());
        const auto place=[&](int master,float x,float y) {
            return game.spawnObjectForTesting(1,master,1,y,size-x);
        };
        place(109,47.f,13.f);
        const auto carcass=place(833,49.342575f,11.959584f);
        place(83,49.243053f,13.317758f);
        place(83,49.932602f,13.079092f);
        const auto otherCarcass=place(833,46.835369f,15.311531f);
        place(83,46.247181f,15.249815f);
        place(83,46.220596f,15.736082f);
        place(83,47.433342f,15.686724f);
        const auto peer=place(83,48.5f,15.5f);
        const auto hunter=place(83,41.5f,25.703941f);
        check(game.damageObjectForTesting(otherCarcass,100) && game.damageObjectForTesting(carcass,100),
              "Prepare two carcasses beside the Command Center");
        game.update(.075f,{});
        check(game.issueGatherForTesting(hunter,carcass),"Send the hunter across the occupied regional waypoint");
        for (int tick=0;tick<=211;++tick) {
            game.update(.075f,{});
            if (tick==1)
                check(game.moveObjectForTesting(peer,15.286724f,size-47.457344f),"Occupy the next leg after regional planning");
            if (tick==200 || tick==211) {
                const auto pos=game.objectPosition(hunter);
                const std::array<float,2> goal=tick==200 ? std::array<float,2>{47.869553f,15.653073f} :
                                                          std::array<float,2>{48.5f,15.5f};
                check(std::hypot(size-pos[1]-goal[0],pos[0]-goal[1])<.0001f,
                      "The hunter reaches the partial local endpoint and continues to the next regional waypoint");
            }
        }
    }
    {
        auto clearing=scenario;
        const int size=120;
        clearing.map.width=clearing.map.height=size;
        clearing.map.tiles.resize(size*size);
        check(game.initScenario(clearing,&error),error.c_str());
        game.spawnObjectForTesting(1,109,1,13.f,size-47.f);
        const auto builder=game.spawnObjectForTesting(1,293,1,15.6547136f,size-44.8913040f);
        const auto depot=game.spawnFoundationForTesting(1,562,1,27.f,size-41.f,{builder});
        check(depot,"Place a Carbon Processing Center over ten tiles from its builder");
        for (int tick=0;tick<75;++tick) game.update(.075f,{});
        check(game.objectPosition(builder)==std::array<float,2>{18.5f,size-41.5f},
              "The builder follows the tile route through its diagonal turn");
        for (int tick=75;tick<195;++tick) game.update(.075f,{});
        const auto end=game.objectPosition(builder);
        check(std::hypot(size-end[1]-41.5f,end[0]-25.699936f)<.0001f &&
              game.objectGraphicForTesting(builder)==7085 && game.objectHitPoints(depot)==1.f,
              "The builder reaches the north face before construction begins");
    }
    {
        check(game.initScenario(scenario,&error),error.c_str());
        const auto home=game.spawnObjectForTesting(1,109,1,13.f,17.f);
        const auto builder=game.spawnObjectForTesting(1,293,1,14.06242f,14.70434f);
        const auto carcass=game.spawnObjectForTesting(1,833,1,13.46911f,14.65444f);
        check(home && builder && carcass && game.damageObjectForTesting(carcass,100),"Create a carcass beside the builder");
        game.update(.075f,{});
        const auto prefab=game.spawnFoundationForTesting(1,70,1,12.f,8.f,{builder});
        check(prefab,"Place a foundation beyond the carcass");
        for (int tick=0;tick<=99;++tick) {
            game.update(.075f,{});
            const auto pos=game.objectPosition(builder);
            if(tick==5)
                check(std::hypot(32.f-pos[1]-17.57426f,pos[0]-14.21255f)<.001f,
                      "Builder follows the carcass bypass before turning toward its foundation");
            if(tick>=96) {
                const std::array<int,4> graphic{7085,7066,10334,10334};
                check(std::hypot(32.f-pos[1]-22.73680f,pos[0]-12.43494f)<.001f &&
                      game.objectGraphicForTesting(builder)==graphic[tick-96] &&
                      game.objectHitPoints(prefab)==(tick==99?4.f:1.f),
                      "The final ray reaches the building face before the first work credit");
            }
        }
    }
    {
        check(game.initScenario(scenario,&error),error.c_str());
        // Translate the original window into the 32-tile scenario using x-32.
        const auto place=[&](int unit,float x,float y) { return game.spawnObjectForTesting(1,unit,1,y,64.f-x); };
        const auto home=place(109,47,13), worker=place(293,49.2955284f,14.0640144f);
        const auto carcass=place(833,49.34555f,13.46911f);
        const auto nearAnimal=place(833,47.5f,16.46f), farAnimal=place(833,46.85f,16.45f);
        check(home && worker && nearAnimal && farAnimal && carcass && game.damageObjectForTesting(carcass,100),
              "Place the Command Center, carcass and herd beside the builder");
        game.update(.075f,{});
        check(game.spawnFoundationForTesting(1,68,1,12.f,27.f,{worker}),"Start the Food Processing Center");
        for (int tick=0;tick<=52;++tick) {
            if (tick==19) {
                const auto cross=[&](uint32_t animal,float x,float y) {
                    const float nativeY=64.f-x;
                    return game.moveObjectForTesting(animal,y+.42f,nativeY) &&
                           game.restoreMovementRouteForTesting(animal,y-.23f,nativeY,{{y-.23f,nativeY}});
                };
                check(cross(nearAnimal,47.4794083f,15.3970394f) && cross(farAnimal,47.2321205f,16.1467152f),
                      "Move two herd animals into the retained approach");
            }
            game.update(.075f,{});
            const auto pos=game.objectPosition(worker);
            if (tick==51 || tick==52)
                check(std::hypot(64.f-pos[1]-47.78212f,pos[0]-(tick==51?15.94704f:16.00704f))<.001f,
                      "Builder reaches the partial endpoint and then walks around the herd toward the next region");
        }
    }
    auto scheduled=scenario;
    scheduled.playerSlotCount=8;
    for (int p=0;p<8;++p) {
        auto &slot=scheduled.players[size_t(p)];
        slot.active=true;
        slot.human=p!=7;
        slot.civilization=1;
    }
    auto &computer=scheduled.players[7];
    computer.aiType=0;
    computer.aiName="idle-worker";
    computer.aiSource="(defrule (true) => (disable-self))";
    swgb::ScenarioUnit herder;
    herder.player=8; herder.unitId=293; herder.state=2; herder.spawnId=1;
    herder.x=16.f; herder.y=21.f;
    scheduled.units={herder}; scheduled.nextUnitId=2;
    check(game.initScenario(scheduled,&error,2,474),error.c_str());
    const auto livestock=game.spawnObjectForTesting(1,833,8,21.f,16.55f);
    check(game.issueGatherForTesting(herder.spawnId,livestock),"Schedule the herder's attack before its owner's turn");
    for (int step=0;step<8;++step) game.update(.075f,{});
    check(game.selectedActorOwnerForTesting()==8 && game.objectHitPoints(livestock)==0.f,
          "The herder finishes its attack when its computer owner is scheduled");
    uint32_t expected=game.worldCheckpointForTesting().value();
    for (int owner=1;owner<8;++owner) expected=swgb::genieRandomDraw(expected);
    swgb::genieRandomDraw(expected); // Standing sprite frame and animation.
    swgb::genieRandomDraw(expected);
    swgb::GenieTroopIdleClock sight;
    sight.updateSight(675,expected);
    expected=finishWorldUpdate(expected);
    game.update(.075f,{});
    check(game.legacyRandomForTesting()==expected && game.objectGraphicForTesting(herder.spawnId)==7041,
          "The gather action installs standing before ActorAI draws its next sight interval");

    check(game.initScenario(scenario,&error),error.c_str());
    const auto depot=game.spawnObjectForTesting(1,109,1,13.f,17.f);
    const auto carbon=game.spawnObjectForTesting(0,350,0,13.5f,20.5f);
    const auto cutter=game.spawnObjectForTesting(1,83,1,12.744735f,20.810562f);
    check(depot && carbon && cutter && game.issueGatherForTesting(cutter,carbon),
          "Gather carbon across the west face of a Command Center");
    bool full=false,delivered=false,working=false;
    for (int step=0;step<800 && !working;++step) {
        game.update(.075f,{});
        const float carried=game.objectCarriedAmount(cutter);
        const auto position=game.objectPosition(cutter);
        if (!delivered && full && carried==0.f) {
            const float edge=15.f-(32.f-position[1])-2.2f;
            check(edge>=0.f && edge<.06f,"Carbon delivery reaches the last clear step outside the depot");
            delivered=true;
        } else if (delivered && carried>0.f) {
            const float edge=(32.f-position[1])-11.5f-.7f;
            check(edge>=0.f && edge<.06f,"Carbon collection resumes on the last clear step outside the tree");
            working=true;
        }
        full|=carried==10.f;
    }
    check(working,"The worker completed a full carbon delivery and resumed gathering");

    {
        check(game.initScenario(scenario,&error),error.c_str());
        const auto spawn=[&](int unit,float x,float y){return game.spawnObjectForTesting(1,unit,1,y,32.f-x);};
        const auto depot=spawn(109,14.f,10.f), animal=spawn(833,11.64745f,9.000526f);
        const auto neighbor=spawn(83,11.758646f,8.39189f), herder=spawn(293,11.358646f,8.35348f);
        check(depot && neighbor && game.damageObjectForTesting(animal,100),"Place two workers beside slaughtered livestock");
        for (int tick=0;tick<25;++tick) game.update(.075f,{});
        game.setObjectResourceForTesting(animal,.25f);
        check(game.issueGatherForTesting(herder,animal),"Assign the last food from the settled carcass");
        for (int tick=0;tick<6;++tick) game.update(.075f,{});
        const auto position=game.objectPosition(herder);
        check(std::abs(32.f-position[1]-11.358646f)<.00001f && std::abs(position[0]-8.29348f)<.00001f,
              "The return path goes north around the neighbor while the exhausted carcass is still registered");
    }

    {
        auto match=scenario;
        match.players[1].active=true;
        match.players[1].human=false;
        match.players[1].civilization=1;
        check(game.initScenario(match,&error),error.c_str());
        const auto spawn=[&](int unit,float x,float y){return game.spawnObjectForTesting(1,unit,2,y,32.f-x);};
        const auto depot=spawn(109,14.f,10.f), animal=spawn(833,11.64745f,9.000526f);
        const auto other=spawn(833,15.f,12.f), herder=spawn(293,11.358646f,8.35348f);
        check(depot && other && game.damageObjectForTesting(animal,100),"Set up a computer herder beside two livestock");
        for (int tick=0;tick<25;++tick) game.update(.075f,{});
        game.setObjectResourceForTesting(animal,.25f);
        check(game.issueGatherForTesting(herder,animal),"Assign the computer herder to the last load");
        const auto before=game.resource(2,0);
        for (int tick=0;tick<40 && game.resource(2,0)==before;++tick) game.update(.075f,{});
        check(game.resource(2,0)>before && game.aiGatherTargetForTesting(herder)==0 &&
              game.objectGraphicForTesting(herder)==7041,
              "The exhausted livestock action finishes standing before the computer assigns another target");
        const auto *standing=assets.dat().graphic(7041);
        const float frame=game.objectAnimationForTesting(herder)[0]/standing->frameDuration;
        check(std::abs(frame-std::round(frame))<.00001f,
              "The final food delivery starts the standing animation on a whole frame");

    }

    {
        check(game.initScenario(scenario,&error),error.c_str());
        const auto depot=game.spawnObjectForTesting(1,109,1,16.f,16.f);
        const auto animal=game.spawnObjectForTesting(1,833,1,6.5f,16.5f);
        const auto herder=game.spawnObjectForTesting(1,293,1,6.5f,15.95f);
        check(depot && game.damageObjectForTesting(animal,100),"Place the last livestock load away from the depot");
        game.update(.075f,{});
        game.setObjectResourceForTesting(animal,.25f);
        check(game.issueGatherForTesting(herder,animal),"Assign the last livestock load");
        for (int tick=0;tick<32;++tick) game.update(.075f,{});
        check(game.objectCarriedAmount(herder)>0 && game.objectGraphicForTesting(herder)==10415,
              "The herder keeps the livestock carrying graphic after the carcass is removed");
    }

    {
        check(game.initScenario(scenario,&error),error.c_str());
        const auto center=game.spawnObjectForTesting(1,109,1,13.f,17.f);
        const auto collector=game.spawnObjectForTesting(1,83,1,10.70539f,15.68611f);
        const auto animal=game.spawnObjectForTesting(1,833,1,10.61481f,15.07705f);
        check(center && collector && animal && game.damageObjectForTesting(animal,100),"Place a carcass within reach of the depot");
        game.update(.075f,{});
        check(game.issueGatherForTesting(collector,animal),"Assign the worker standing between the depot and carcass");
        for (int tick=0;tick<30 && !game.objectCarriedAmount(collector);++tick)game.update(.075f,{});
        check(game.objectCarriedAmount(collector)>0 && game.setWorkerCargoForTesting(collector,0,9.89f),
              "Prime the last food transfer of the current load");
        const auto position=game.objectPosition(collector);
        const float before=game.resource(1,0);
        const int workingGraphic=game.objectGraphicForTesting(collector);
        for(int tick=0;tick<7;++tick) {
            game.update(.075f,{});
            check(game.objectPosition(collector)==position && game.resource(1,0)==before+(tick>=2 ? 10.f : 0.f),
                  "A worker already in range deposits on the next parent update without moving");
            check((game.objectGraphicForTesting(collector)==workingGraphic)==(tick!=4),
                  "The two completed movement children retain the gather sprite until standing is installed");
        }
        check(game.objectCarriedAmount(collector)>0.f,"Gathering resumes after the stationary delivery");
    }

    {
        check(game.initScenario(scenario,&error),error.c_str());
        const auto place=[&](int owner,int master,float x,float y) {
            return game.spawnObjectForTesting(owner,master,1,y-70.f,32.f-x);
        };
        const auto source=place(1,833,14.479271f,79.603653f);
        const auto neighbor=place(1,833,13.510732f,79.657089f);
        check(source && neighbor && game.damageObjectForTesting(source,100) &&
              game.damageObjectForTesting(neighbor,100) && place(1,109,14,82) &&
              place(0,350,14.5f,78.5f) && place(1,293,13.8f,79.107086f) &&
              place(1,293,15.090680f,79.724678f) && place(1,293,15.123055f,79.281761f),
              "Crowd the approach to a carcass beside a Command Center");
        const auto worker=place(1,293,15.666620f,79.745552f);
        game.update(.075f,{});
        check(worker && game.issueGatherForTesting(worker,source),"Assign the gatherer to the crowded carcass");
        for (int tick=0;tick<=40;++tick) {
            game.update(.075f,{});
            if (tick<3) continue;
            const auto pos=game.objectPosition(worker);
            check(std::hypot(32.f-pos[1]-15.490680f,pos[0]-9.681763f)<.0001f &&
                  game.objectCarriedAmount(worker)==0.f,
                  "The gatherer holds the partial waypoint outside harvesting range");
            check(game.objectGraphicForTesting(worker)==(tick==40 ? 7041 : 7060),
                  "The failed approach restores standing after its tenth path attempt");
        }
    }

    {
        check(game.initScenario(scenario,&error),error.c_str());
        const auto place=[&](int master,float x,float y) {
            return game.spawnObjectForTesting(1,master,1,y,32.f-x);
        };
        const auto center=place(109,14.f,18.f);
        const auto carcass=place(833,14.479271f,15.603651f);
        const auto carrier=place(83,15.084661f,15.324677f);
        check(center && place(83,14.667289f,14.98211f) && place(83,15.090679f,15.724685f) &&
              game.damageObjectForTesting(carcass,100),"Set up a crowded livestock depot");
        game.update(.075f,{});
        check(game.issueGatherForTesting(carrier,carcass),"Send the carrier to the carcass");
        for (int tick=0;tick<60 && !game.objectCarriedAmount(carrier);++tick) game.update(.075f,{});
        check(game.objectCarriedAmount(carrier)>0 && game.setWorkerCargoForTesting(carrier,0,9.99f),
              "Prepare the last bite before delivery");
        for (int tick=0;tick<3;++tick) game.update(.075f,{});
        const auto blocker=place(83,15.484665f,15.22467f);
        game.update(.075f,{});
        const auto held=game.objectPosition(carrier);
        const int carrying=game.objectGraphicForTesting(carrier);
        for (int tick=4;tick<52;++tick) game.update(.075f,{});
        check(blocker && game.moveObjectForTesting(blocker,8.f,7.f),"Clear the depot approach after ten failures");
        for (int tick=52;tick<=81;++tick) {
            game.update(.075f,{});
            check(game.objectPosition(carrier)==held && game.objectCarriedAmount(carrier)==10.f &&
                  game.objectGraphicForTesting(carrier)==carrying,"The loaded carrier waits for the depot order to restart");
        }
        game.update(.075f,{});
        check(game.objectPosition(carrier)!=held,"The next movement child resumes the delivery");
        for (int tick=83;tick<=94;++tick) game.update(.075f,{});
        const auto end=game.objectPosition(carrier);
        check(game.objectCarriedAmount(carrier)==0.f && std::abs(32.f-end[1]-15.490679f)<.0001f,
              "The carrier deposits its original load on the same side of the depot");
    }

    {
        check(game.initScenario(scenario,&error),error.c_str());
        const auto center=game.spawnObjectForTesting(1,109,1,10.f,18.f);
        const auto carcass=game.spawnObjectForTesting(1,833,1,9.000526f,32.f-11.64745f);
        const auto carrier=game.spawnObjectForTesting(1,293,1,8.397202f,32.f-11.69888f);
        check(center && carrier && carcass && game.damageObjectForTesting(carcass,100),"Place a carrier one step from its depot");
        game.update(.075f,{});
        check(game.issueGatherForTesting(carrier,carcass),"Gather within reach of the return leg");
        for (int tick=0;tick<30 && !game.objectCarriedAmount(carrier);++tick) game.update(.075f,{});
        check(game.objectCarriedAmount(carrier)>0 && game.setWorkerCargoForTesting(carrier,0,9.89f),
              "Prime the carrier's final harvest");
        for (int tick=0;tick<4;++tick) game.update(.075f,{});
        const auto arrived=game.objectPosition(carrier);
        check(game.objectCarriedAmount(carrier)==0 && game.objectGraphicForTesting(carrier)==10415,
              "The one-step delivery keeps its carrying sprite on deposit");
        game.update(.075f,{});
        check(game.objectPosition(carrier)==arrived && game.objectGraphicForTesting(carrier)==10415,
              "Installing an already-complete return child preserves the carrying sprite");
        game.update(.075f,{});
        check(game.objectGraphicForTesting(carrier)==7041,"Retiring the return child installs standing");
        game.update(.075f,{});
        check(game.objectGraphicForTesting(carrier)==10424 && game.objectCarriedAmount(carrier)==0,
              "The worker reinstalls work art before collecting more food");
    }

    {
        check(game.initScenario(scenario,&error),error.c_str());
        const auto place=[&](int unit,float x,float y) { return game.spawnObjectForTesting(1,unit,1,y,32.f-x); };
        const auto depot=place(109,14,10);
        const auto source=place(833,11.64745f,9.000526f);
        const auto neighbor=place(833,11.67992f,9.94989f);
        const auto carrier=place(293,11.027463f,8.89312f);
        check(depot && source && neighbor && carrier && place(293,11.758646f,8.391892f) &&
              place(293,11.358646f,8.352676f) && place(293,11.237201f,10.618179f) &&
              game.damageObjectForTesting(source,100) && game.damageObjectForTesting(neighbor,100),
              "Place a loaded return route between two carcasses and three gatherers");
        game.update(.075f,{});
        check(game.issueGatherForTesting(carrier,source),"Assign the carrier to the reachable carcass");
        for (int tick=0;tick<30 && !game.objectCarriedAmount(carrier);++tick) game.update(.075f,{});
        check(game.objectCarriedAmount(carrier)>0 && game.setWorkerCargoForTesting(carrier,0,9.89f),
              "Complete the current food load");
        for (int tick=0;tick<31;++tick) game.update(.075f,{});
        const auto lastStep=game.objectPosition(carrier);
        check(std::abs(32.f-lastStep[1]-11.758646f)<.00003f &&
              std::abs(lastStep[0]-7.952675f)<.00003f && game.objectCarriedAmount(carrier)==10.f,
              "The gatherer corrects to the local path endpoint beside the depot");
        game.update(.075f,{});
        check(game.objectPosition(carrier)==lastStep && game.objectCarriedAmount(carrier)==0,
              "Delivery follows on the next parent update");
    }

    for (bool grazing : {false,true}) {
        check(game.initScenario(scenario,&error),error.c_str());
        const auto peer=game.spawnObjectForTesting(1,83,1,6.5f,14.f);
        const auto depot=game.spawnObjectForTesting(1,109,1,12.f,16.f);
        const auto tree=game.spawnObjectForTesting(0,349,0,20.5f,16.5f);
        const auto cutter=game.spawnObjectForTesting(1,83,1,20.f,16.5f);
        check(peer && depot && game.issueGatherForTesting(cutter,tree),"Assign a cutter across from the depot");
        for (int i=0;i<200 && !game.objectCarriedAmount(cutter);++i) game.update(.075f,{});
        check(game.objectCarriedAmount(cutter)>0 && game.setWorkerCargoForTesting(cutter,1,9.89f),
              "Fill the cutter's last load from the felled tree");
        const auto initial=game.resource(1,1);
        for (int i=0;i<300 && (game.resource(1,1)==initial || game.objectPosition(cutter)[0]<17.5f);++i)
            game.update(.075f,{});
        const auto from=game.objectPosition(cutter);
        const float peerX=from[0]+(grazing ? -.05f : .48f);
        const float peerY=from[1]+(grazing ? .2f : -.3f);
        check(game.resource(1,1)>initial && from[0]>17.5f &&
              game.moveObjectForTesting(peer,peerX,peerY) &&
              game.restoreMovementRouteForTesting(peer,peerX,from[1]+1.8f,
                  {{peerX,from[1]+1.8f}}),"Walk a worker across the returning cutter's path");
        game.update(.075f,{});
        game.update(.075f,{});
        const auto bend=game.objectPosition(cutter);
        if (grazing) {
            game.update(.075f,{});
            const auto onward=game.objectPosition(cutter);
            check(onward[0]-bend[0]>.059f && std::abs(onward[1]-bend[1])<.001f,
                  "The cutter refines its tangent when the next step exits the moving worker's bounds");
            continue;
        }
        check(bend[0]>from[0]+.09f && bend[1]>from[1]+.03f,
              "The return child turns onto the single-worker tangent on the next step");
    }

    {
        check(game.initScenario(scenario,&error),error.c_str());
        const auto place=[&](int unit,float x,float y){return game.spawnObjectForTesting(1,unit,1,x,y);};
        const auto depot=place(109,16,16),source=place(833,8.5f,16.5f),other=place(833,11.f,11.5f);
        const auto carrier=place(293,8.5f,15.95f),crossing=place(293,11.f,18.5f);
        check(depot && game.damageObjectForTesting(source,100) && game.damageObjectForTesting(other,100),
              "Place two carcasses on opposite approaches to the depot");
        for (int tick=0;tick<24;++tick) game.update(.075f,{});
        check(game.issueGatherForTesting(carrier,source),"Assign the carrier to the nearby carcass");
        for (int tick=0;tick<50 && !game.objectCarriedAmount(carrier);++tick) game.update(.075f,{});
        check(game.objectCarriedAmount(carrier)>0 && game.setWorkerCargoForTesting(carrier,0,9.89f),
              "Send the next full food load toward the crossing");
        for (int tick=0;tick<6;++tick) game.update(.075f,{});
        check(game.issueGatherForTesting(crossing,other),"Start the other worker across the loaded carrier's path");
        for (int tick=6;tick<=44;++tick) game.update(.075f,{});
        const auto waiting=game.objectPosition(crossing);
        for (int tick=45;tick<=51;++tick) game.update(.075f,{});
        check(game.objectPosition(crossing)==waiting,"The carcass approach holds through the yield interval");
        game.update(.075f,{});
        const auto resumed=game.objectPosition(crossing);
        check(resumed[0]>waiting[0]+.05f && std::abs(resumed[1]-waiting[1])<.01f,
              "The carcass approach resumes along its updated local path when the carrier clears it");
    }

    auto &accuracy=const_cast<swgb::dat::Unit &>(assets.dat().civs[1].units[218]).accuracyPercent;
    struct RestoreAccuracy { int16_t &value, saved; ~RestoreAccuracy() { value=saved; } } restore{accuracy,accuracy};
    for (const int percent : {0,1,100}) {
        accuracy=int16_t(percent);
        check(game.initScenario(scenario,&error),error.c_str());
        const auto cutter=game.spawnObjectForTesting(1,293,1,21.f,16.55f);
        const auto tree=game.spawnObjectForTesting(0,350,0,21.f,16.f);
        check(game.issueGatherForTesting(cutter,tree),"Assign a worker at felling distance");
        for (int step=0;step<6;++step) game.update(.075f,{});
        check(game.objectHitPoints(tree)==50.f,"The tree takes damage only on the strike frame");
        uint32_t expected=game.worldCheckpointForTesting().value();
        const int roll=int(swgb::genieRandomDraw(expected))*100/32767;
        const bool hit=percent>0 && roll<=percent;
        expected=finishWorldUpdate(expected);
        game.update(.075f,{});
        check(game.legacyRandomForTesting()==expected && game.objectHitPoints(tree)==(hit?25.f:50.f),
              "The felling packet uses one roll and must meet the melee accuracy percentage");
    }
}

static void gatherResourceHealthChecks(swgb::Assets &assets) {
    herdHitChecks(assets);
    releasedHuntAttackerChecks(assets);
    releasedDocileHuntAttackerChecks(assets);
    wildPreyScenarioAttackChecks(assets);
    neutralLivestockHitChecks(assets);
    gatherLivestockWaitChecks(assets);
    {
        constexpr int size=80;
        swgb::Scenario scene;
        scene.map.width=scene.map.height=size;
        scene.map.tiles.resize(size*size);
        scene.nextUnitId=1;
        scene.playerSlotCount=1;
        scene.civilizations.fill(1);
        scene.players[0].active=scene.players[0].human=true;
        scene.players[0].civilization=1;
        swgb::Game match(assets);
        std::string err;
        check(match.initScenario(scene,&err),err.c_str());
        const auto place=[&](int unit,float x,float y,int owner=1) {
            return match.spawnObjectForTesting(owner?1:0,unit,owner,y,size-x);
        };
        place(109,47.f,13.f);
        const auto cutter=place(83,54.7479286f,9.5876598f);
        const auto tree=place(217,35.5f,27.5f,0);
        place(833,46.8353699f,15.3115311f);
        place(83,46.2471809f,15.2498154f);
        place(83,46.2111855f,15.6498146f);
        place(83,47.4365387f,15.6867237f);
        place(83,47.4573441f,15.2867241f);
        check(match.issueGatherForTesting(cutter,tree),"Order felling beyond the occupied regional waypoint");
        for (int tick=0;tick<150;++tick) match.update(.075f,{});
        place(83,47.62f,15.f);
        for (int tick=0;tick<13;++tick) match.update(.075f,{});
        const auto p=match.objectPosition(cutter);
        check(size-p[1]>47.98f && size-p[1]<48.05f && p[0]>15.75f && p[0]<16.f &&
              match.aiGatherTargetForTesting(cutter)==tree,
              "The cutter replans toward the original regional point when another worker blocks the local route");
    }
    auto &node=const_cast<swgb::dat::DatFile &>(assets.dat()).civs.at(0).units.at(102);
    struct Restore {
        swgb::dat::Unit &unit, original;
        ~Restore() { unit=std::move(original); }
    } restore{node,node};
    // Isolate the resource callback from felling and depletion, with observable HP.
    node.hitPoints=50;
    swgb::Game game(assets);std::string error;
    check(game.init(7,96,&error,1,1),error.c_str());
    const auto worker=game.spawnObjectForTesting(1,83,1,27.f,40.5f);
    const auto deposit=game.spawnObjectForTesting(0,102,0,27.5f,40.5f);
    check(worker && deposit && game.objectHitPoints(deposit)==50.f,
          "Positive-HP resource fixture");
    const float before=game.objectResourceAmount(deposit);
    check(game.issueGatherForTesting(worker,deposit),"Assign resource work");
    game.update(.1f,{});
    check(game.objectCarriedAmount(worker)>0.f && game.objectAnimationForTesting(worker)[0]==0.f,
          "Stationary worker advances its old sprite before changing to the gathering graphic");
    for(int step=0;step<300 && game.objectCarriedAmount(worker)<.25f;++step)
        game.update(.1f,{});
    check(game.objectResourceAmount(deposit)<before && game.objectCarriedAmount(worker)>0.f,
          "Resource callback actually transfers resources");
    check(game.objectHitPoints(deposit)==50.f,
          "Original resource subtraction does not damage the target");
    check(game.damageObjectForTesting(deposit,13),"Damage resource independently of gathering");
    check(game.objectHitPoints(deposit)==37.f,"Resource has independently damaged HP");
    const float damagedAmount=game.objectResourceAmount(deposit);
    for(int step=0;step<10;++step) game.update(.1f,{});
    check(game.objectResourceAmount(deposit)<damagedAmount && game.objectHitPoints(deposit)==37.f,
          "Gathering neither damages nor heals an already damaged resource");
    for (auto &storage:node.resourceStorages)
        if (storage.type>=0 && storage.type<=3 && storage.amount>0) storage.amount=2.f;
    swgb::Game exhausted(assets);
    check(exhausted.init(7,96,&error,1,1),error.c_str());
    const auto gatherer=exhausted.spawnObjectForTesting(1,83,1,27.f,40.5f);
    const auto living=exhausted.spawnObjectForTesting(0,102,0,27.5f,40.5f);
    check(exhausted.issueGatherForTesting(gatherer,living) && exhausted.selectObjectForTesting(living),
          "Selected living resource assigned for exhaustion");
    for(int step=0;step<200 && exhausted.objectResourceAmount(living)>0.f;++step)
        exhausted.update(.1f,{});
    check(exhausted.objectResourceAmount(living)==0.f && exhausted.objectCarriedAmount(gatherer)>0.f,
          "Living resource actually exhausted");
    for(int step=0;step<4;++step) exhausted.update(.1f,{});
    check(exhausted.objectActive(living) && exhausted.objectHitPoints(living)==50.f,
          "Exhaustion alone does not kill a living base resource");
    check(exhausted.objectSelected(living) && exhausted.selectObjectForTesting(living),
          "Exhausted living resource retains selection and inspection");

    swgb::Scenario blocked;
    blocked.map.width=blocked.map.height=32;
    blocked.map.tiles.resize(32*32);
    blocked.civilizations.fill(1);
    blocked.nextUnitId=1;
    blocked.players[0].active=blocked.players[0].human=true;
    blocked.players[0].civilization=1;
    swgb::Game recovery(assets);
    check(recovery.initScenario(blocked,&error),error.c_str());
    const auto center=recovery.spawnObjectForTesting(1,109,1,16.f,16.f);
    const auto buried=recovery.spawnObjectForTesting(0,349,0,16.f,16.f);
    const auto accessible=recovery.spawnObjectForTesting(0,349,0,19.5f,16.5f);
    const auto cutter=recovery.spawnObjectForTesting(1,83,1,18.5f,16.5f);
    check(center && buried && accessible && cutter &&
          recovery.setWorkerCargoForTesting(cutter,1,4.f) && recovery.issueGatherForTesting(cutter,buried),
          "Loaded worker ordered to a tree inside a Command Center footprint");
    const float bank=recovery.resource(1,1);
    for(int i=0;i<400 && recovery.resource(1,1)==bank;++i) recovery.update(.1f,{});
    check(recovery.objectTaskReferencesForTesting(buried)==0 && recovery.resource(1,1)==bank+4 &&
          recovery.aiGatherTargetForTesting(cutter)==accessible,
          "Failed felling releases the blocked tree, deposits partial carbon and resumes at the reachable tree");

    check(recovery.initScenario(blocked,&error),error.c_str());
    recovery.spawnObjectForTesting(1,109,1,16.f,16.f);
    const auto isolated=recovery.spawnObjectForTesting(0,349,0,16.f,16.f);
    const auto idle=recovery.spawnObjectForTesting(1,293,1,18.5f,16.5f);
    check(recovery.issueGatherForTesting(idle,isolated),"Empty worker assigned to isolated tree");
    for(int i=0;i<400 && recovery.aiGatherTargetForTesting(idle);++i) recovery.update(.1f,{});
    check(recovery.aiGatherTargetForTesting(idle)==0 && recovery.objectTaskReferencesForTesting(isolated)==0,
          "An empty worker releases an unreachable tree with no alternative");

    check(recovery.initScenario(blocked,&error),error.c_str());
    recovery.spawnObjectForTesting(1,109,1,12.f,16.f);
    const auto finisher=recovery.spawnObjectForTesting(1,83,1,17.f,16.5f);
    const auto lastTree=recovery.spawnObjectForTesting(0,349,0,17.5f,16.5f);
    const auto nextTree=recovery.spawnObjectForTesting(0,349,0,18.5f,16.5f);
    recovery.setObjectResourceForTesting(lastTree,2.f);
    check(recovery.issueGatherForTesting(finisher,lastTree),"Gather last two carbon beside another tree");
    const auto openingCarbon=recovery.resource(1,1);
    for(int i=0;i<1000 && recovery.resource(1,1)==openingCarbon;++i) recovery.update(.1f,{});
    check(std::abs(recovery.resource(1,1)-openingCarbon-2.f)<.05f &&
          recovery.aiGatherTargetForTesting(finisher)==nextTree,
          "Exhausting a tree deposits partial cargo before gathering from the next tree");

    for (bool firstCutterEmptiesTree : {false,true}) {
        check(recovery.initScenario(blocked,&error),error.c_str());
        recovery.spawnObjectForTesting(1,109,1,13.f,17.f);
        const auto first=recovery.spawnObjectForTesting(1,83,1,13.89126f,32.f-12.24716f);
        const auto second=recovery.spawnObjectForTesting(1,83,1,13.37793f,32.f-12.25915f);
        const auto tree=recovery.spawnObjectForTesting(0,350,0,13.5f,20.5f);
        check(recovery.issueGatherForTesting(first,tree) && recovery.issueGatherForTesting(second,tree),
              "Assign two cutters to the same tree near a depot");
        for (int tick=0;tick<200 && (recovery.objectCarriedAmount(first)<.02f ||
                 recovery.objectCarriedAmount(second)<.02f);++tick) recovery.update(.075f,{});
        if (firstCutterEmptiesTree) {
            check(recovery.setWorkerCargoForTesting(first,1,2.f) && recovery.setWorkerCargoForTesting(second,1,3.f),
                  "Restore the working loads before the first cutter empties the stump");
            recovery.setObjectResourceForTesting(tree,.025f);
            for (int tick=0;tick<5;++tick) {
                recovery.update(.075f,{});
                check(std::abs(recovery.objectCarriedAmount(first)-2.035f)<.00001f &&
                      std::abs(recovery.objectCarriedAmount(second)-3.01f)<.00001f,
                      "Each active gather action flushes its last transfer once before the stump disappears");
            }
            continue;
        }
        check(recovery.objectCarriedAmount(first)>.02f && recovery.objectCarriedAmount(second)>.02f &&
              recovery.setWorkerCargoForTesting(first,1,9.841285f) && recovery.setWorkerCargoForTesting(second,1,0.f),
              "Restore both working loads before the last carbon transfer");
        recovery.setObjectResourceForTesting(tree,.15692562f);
        const float initial=recovery.resource(1,1);
        for (int tick=1;tick<=13;++tick) {
            recovery.update(.075f,{});
            const float expected=tick<12 ? 0.f : tick==12 ? .13767563f : 10.00821f;
            check(std::abs(recovery.resource(1,1)-initial-expected)<.00002f,
                  "Both cutters deliver their partial loads on their original updates");
        }
        const auto a=recovery.objectPosition(first), b=recovery.objectPosition(second);
        check(std::hypot(a[0]-13.72493f,32.f-a[1]-12.76091f)<.001f &&
              std::hypot(b[0]-13.30417f,32.f-b[1]-12.79408f)<.001f,
              "Adjacent cutters pass without yielding before they reach the depot");
    }
    check(recovery.initScenario(blocked,&error),error.c_str());
    // A nearer depot across water or a continuous wall cannot receive this load.
    for (bool water : {true,false}) {
        check(recovery.initScenario(blocked,&error),error.c_str());
        for (int y=0;y<32;++y) {
            if (water) recovery.setTerrainForTesting(18,y,1);
            else recovery.spawnObjectForTesting(1,72,1,18.5f,y+.5f);
        }
        recovery.spawnObjectForTesting(1,562,1,21.5f,16.5f);
        recovery.spawnObjectForTesting(1,109,1,7.5f,16.5f);
        const auto carrier=recovery.spawnObjectForTesting(1,83,1,16.5f,16.5f);
        const auto tree=recovery.spawnObjectForTesting(0,349,0,16.f,16.f);
        check(recovery.issueGatherForTesting(carrier,tree) && recovery.setWorkerCargoForTesting(carrier,1,10),
              "Assign loaded worker on the Command Center side of the barrier");
        const float initial=recovery.resource(1,1);
        for(int i=0;i<600 && recovery.resource(1,1)==initial;++i) recovery.update(.1f,{});
        check(recovery.resource(1,1)==initial+10,
              "A worker deposits at the reachable building despite a nearer blocked processor");
    }

    check(recovery.initScenario(blocked,&error),error.c_str());
    const auto lumberjack=recovery.spawnObjectForTesting(1,83,1,16.f,16.5f);
    const auto timber=recovery.spawnObjectForTesting(0,349,0,16.5f,16.5f);
    check(recovery.issueGatherForTesting(lumberjack,timber),"Assign isolated lumberjack");
    for(int i=0;i<600 && recovery.objectCarriedAmount(lumberjack)<1.f;++i) recovery.update(.1f,{});
    const float beforeUpgrade=recovery.objectCarriedAmount(lumberjack);
    recovery.update(.1f,{});
    const float normalWork=recovery.objectCarriedAmount(lumberjack)-beforeUpgrade;
    check(normalWork>0 && recovery.researchTechnologyForTesting(1,160),"Upgrade active carbon gatherer");
    const float onUpgrade=recovery.objectCarriedAmount(lumberjack);
    recovery.update(.1f,{});
    check(std::abs(recovery.objectCarriedAmount(lumberjack)-onUpgrade-normalWork*1.2f)<.0001f,
          "Carbon upgrade applies to the working prototype during an existing order");
    for(int i=0;i<500;++i) recovery.update(.1f,{});
    check(recovery.objectCarriedAmount(lumberjack)==10 && recovery.researchTechnologyForTesting(1,128),
          "Standard worker stops at ten carbon without a depot");
    for(int i=0;i<150;++i) recovery.update(.1f,{});
    check(recovery.objectCarriedAmount(lumberjack)==13,"Worker carry upgrade rounds 12.5 up to 13 carbon");

}
