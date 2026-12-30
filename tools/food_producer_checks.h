// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
static void foodProducerChecks(swgb::Assets &assets) {
    swgb::Scenario scene;
    scene.map.width=scene.map.height=40;scene.map.tiles.resize(1600);
    scene.nextUnitId=1;scene.playerSlotCount=1;
    scene.players[0].active=scene.players[0].human=true;
    for(int civ=1;civ<=8;++civ) {
        scene.players[0].civilization=scene.civilizations[0]=civ;
        swgb::Game game(assets);std::string error;
        check(game.initScenario(scene,&error),error.c_str());
        const auto farm=game.spawnObjectForTesting(civ,50,1,6.5f,6.5f);
        const auto trap=game.spawnObjectForTesting(civ,199,1,18.5f,18.5f);
        const auto scenarioTrap=game.spawnObjectForTesting(civ,1284,1,23.5f,18.5f);
        check(farm && trap && scenarioTrap,"Register the three stock food producers");
        game.update(.075f,{});
        check(game.objectResourceAmount(farm)==0 && game.objectResourceAmount(trap)==15,
              "The land farm starts its growing cycle empty and the seafood harvester starts stocked");
        check(game.foodReserveForTesting(farm)==game.playerAttributeForTesting(1,36) &&
              game.foodReserveForTesting(trap)==700 && game.foodReserveForTesting(scenarioTrap)==700,
              "Growers take their reserve from the matching player attribute");
        const auto initial=game.resource(1,0);
        game.setObjectResourceForTesting(trap,0);
        game.setObjectResourceForTesting(scenarioTrap,0);
        game.updatePaused(10,{});
        check(game.objectResourceAmount(trap)==0,"Paused seafood production does not consume any reserve");
        game.update(.075f,{});
        check(game.objectResourceAmount(farm)==.0300000012f &&
              game.objectResourceAmount(trap)==.0187500007f &&
              game.objectResourceAmount(scenarioTrap)==.0187500007f,
              "The original farm and both unpowered seafood producers refill at their measured rates");
        check(game.foodReserveForTesting(trap)==700.f-.0187500007f && game.resource(1,0)==initial,
              "Refilling the available stock draws down the reserve and awaits a delivery");
        check(game.spawnObjectForTesting(civ,12,1,18.5f,16.5f),"Supply power to the trawler's trap");
        const auto before=game.objectResourceAmount(trap);
        game.update(.075f,{});
        check(game.objectResourceAmount(trap)==before+.075f,"Power restores the full DAT food production rate");
        game.setObjectResourceForTesting(trap,14.99f);
        game.update(.075f,{});
        check(game.objectResourceAmount(trap)==15,"The fish stock on hand stops at the building's capacity");
        const auto reserve=game.foodReserveForTesting(trap);
        game.update(.075f,{});
        check(game.foodReserveForTesting(trap)==reserve,"A full harvester spends no reserve");
        game.setFoodReserveForTesting(trap,.01f);
        game.setObjectResourceForTesting(trap,0);
        game.update(.075f,{});
        check(game.objectResourceAmount(trap)==.075f && game.foodReserveForTesting(trap)<0,
              "A finite harvester completes its last whole production step");
        game.update(.075f,{});
        check(game.objectHitPoints(trap)>0 && game.objectResourceAmount(trap)==.075f,
              "Exhaustion preserves food already on hand");
        game.setObjectResourceForTesting(trap,0);
        game.update(.075f,{});
        check(game.objectHitPoints(trap)==0 && game.objectActive(trap),
              "Exhausted production marks its own building for death on the owner turn");
        game.update(.075f,{});
        check(!game.objectActive(trap),"The following owner update removes the exhausted harvester");
        const auto checkAlert=[&](int label,const char *fallback,float x,float y) {
            const auto text=assets.localizedString(label);
            game.lookAt(x,y);
            const auto expected=game.cameraForTesting();
            game.lookAt(30,30);
            check(game.statusMessageForTesting()==(text.empty()?fallback:text) &&
                  game.goToLastNotification() && game.cameraForTesting()==expected,
                  "Exhaustion names the lost producer and remembers its site after removal");
        };
        checkAlert(37163,"-- Aqua Harvester exhausted --",18.5f,18.5f);
        game.setFoodReserveForTesting(farm,0);
        game.setObjectResourceForTesting(farm,0);
        game.update(.075f,{});
        checkAlert(37163,"-- Aqua Harvester exhausted --",18.5f,18.5f);
        game.update(.075f,{});
        check(!game.objectActive(farm),"An exhausted farm without a reseed order is removed");
        checkAlert(37162,"-- Farm exhausted --",6.5f,6.5f);
    }
    std::puts("PASS: farm and seafood reserves feed the original on-hand stock across eight civilizations");
}

static void fieldWorkChecks(swgb::Assets &assets) {
    {
        swgb::Scenario scene;
        scene.map.width=scene.map.height=40;scene.map.tiles.resize(1600);
        scene.nextUnitId=1;scene.playerSlotCount=1;
        scene.players[0].active=scene.players[0].human=true;
        scene.players[0].civilization=scene.civilizations[0]=1;
        swgb::Game game(assets);std::string error;
        check(game.initScenario(scene,&error),error.c_str());
        const auto first=game.spawnObjectForTesting(1,50,1,16.5f,16.5f);
        const auto second=game.spawnObjectForTesting(1,50,1,19.5f,16.5f);
        const auto a=game.spawnObjectForTesting(1,83,1,17.5f,16.5f);
        const auto b=game.spawnObjectForTesting(1,83,1,15.5f,18.5f);
        game.update(.075f,{});
        game.seedLegacyRandomForTesting(3);
        check(game.issueGatherForTesting(a,first) && game.issueGatherForTesting(b,second),
              "Send two farmers across each other's paths on adjacent fields");
        for (int i=0;i<300 && (game.objectCarriedAmount(a)==0 || game.objectCarriedAmount(b)==0);++i)
            game.update(.075f,{});
        check(game.objectCarriedAmount(a)>0 && game.objectCarriedAmount(b)>0 &&
              game.aiGatherTargetForTesting(a)==first && game.aiGatherTargetForTesting(b)==second,
              "Both farmers start gathering after a reciprocal obstruction");
    }

    swgb::GenieFieldWork work;
    const float farmSize[3]={1.5f,1.5f,0.f}, trapSize[3]={.5f,.5f,0.f};
    uint32_t random=1;
    work.previous={46,91};
    check(work.choosePosition(random,{45.5f,90.5f},farmSize)==std::array<int,2>{45,90} &&
          random==3884216597u,"A repeated farm position retries both original coordinates");
    random=1;
    check(work.choosePosition(random,{45.5f,90.5f},trapSize)==std::array<int,2>{45,90} &&
          random==2503793637u,"A single-tile harvester makes ten attempts at its previous position");

    for (int civ=1;civ<=8;++civ) for (bool workerFirst:{false,true}) {
        swgb::Scenario scene;
        scene.map.width=scene.map.height=40;scene.map.tiles.resize(1600);
        scene.nextUnitId=1;scene.playerSlotCount=1;
        scene.players[0].active=scene.players[0].human=true;
        scene.players[0].civilization=scene.civilizations[0]=civ;
        swgb::Game game(assets);std::string error;
        check(game.initScenario(scene,&error),error.c_str());
        const auto center=game.spawnObjectForTesting(civ,109,1,13,16);
        // An older worker can retain its reference until the next owner update.
        const auto spawnWorker=[&]{return game.spawnObjectForTesting(civ,83,1,17.5f,16.5f);};
        auto worker=workerFirst?spawnWorker():0u;
        const auto farm=game.spawnObjectForTesting(civ,50,1,16.5f,16.5f);
        if (!workerFirst) worker=spawnWorker();
        game.update(.075f,{});
        game.setObjectResourceForTesting(farm,10);
        game.setAmbientRandomForTesting(1);
        check(center && game.issueGatherForTesting(worker,farm),"Order work beside the Command Center");
        const float initialFood=game.resource(1,0);
        bool firstLoad=true, delivered=false, resumed=false;
        for (int i=0;i<1500 && (i<1200 || !resumed);++i) {
            game.update(1.f/30,{});
            check(game.aiGatherTargetForTesting(worker)==farm,"A blocked corner must not cancel the farm order");
            if (firstLoad && game.objectCarriedAmount(worker)>0) {
                // The selected corner (15,17) lies on the Command Center wall.
                const auto p=game.objectPosition(worker);
                check(std::hypot(p[0]-15.282843f,p[1]-17.282843f)<.001f,
                      "The farmer works at the reachable offset from the blocked corner");
                firstLoad=false;
            }
            if (!delivered && game.resource(1,0)>initialFood) {
                const auto p=game.objectPosition(worker);
                const auto c=game.objectPosition(center);
                const float dx=std::max(0.f,std::abs(p[0]-c[0])-2.f);
                const float dy=std::max(0.f,std::abs(p[1]-c[1])-2.f);
                check(std::hypot(dx,dy)<=.25f,"A farmer reaches the Command Center before depositing food");
                delivered=true;
            }
            if (delivered && game.objectCarriedAmount(worker)>0) resumed=true;
        }
        check(!firstLoad && delivered && resumed,
              "The farmer delivers a load and returns to a reachable position on the field");

        const auto replacement=game.spawnObjectForTesting(civ,50,1,19.5f,16.5f);
        for (int i=0;i<1200 && (game.objectCarriedAmount(worker)<1 || game.objectCarriedAmount(worker)>3);++i)
            game.update(1.f/30,{});
        const float partial=game.objectCarriedAmount(worker);
        check(replacement && partial>=1 && partial<=3,"Exhaust a worked farm with a partial load");
        game.setObjectResourceForTesting(replacement,10);
        game.setFoodReserveForTesting(farm,0);
        game.setObjectResourceForTesting(farm,0);
        const float before=game.resource(1,0);
        for (int i=0;i<900 && game.resource(1,0)<=before;++i) {
            const bool fieldGone=!game.objectActive(farm);
            game.update(1.f/30,{});
            game.visitFarmTargetsForTesting([&](uint32_t,uint32_t target,int,uint32_t) {
                check(game.objectActive(target),"Farm trace must release a field on the update it disappears");
            });
            if (fieldGone && game.resource(1,0)<=before)
                check(game.objectTaskReferencesForTesting(farm)<=0,
                      "The farmer releases the exhausted field during delivery");
            check(game.resource(1,0)>before || game.aiGatherTargetForTesting(worker)!=replacement,
                  "A farmer must deliver the last partial load before switching fields");
        }
        check(std::abs(game.resource(1,0)-before-partial)<.001f && game.objectCarriedAmount(worker)==0,
              "The last load reaches the depot intact");
        for (int i=0;i<30 && game.aiGatherTargetForTesting(worker)!=replacement;++i) game.update(1.f/30,{});
        check(game.aiGatherTargetForTesting(worker)==replacement,
              "After delivery the farmer can claim a nearby free field");
    }

    for (int civ=1;civ<=8;++civ) for (bool temporary:{true,false}) {
        swgb::Scenario scene;
        scene.map.width=scene.map.height=40;scene.map.tiles.resize(1600);
        scene.nextUnitId=1;scene.playerSlotCount=2;
        for (int p=0;p<2;++p) {
            scene.players[p].active=scene.players[p].human=true;
            scene.players[p].civilization=scene.civilizations[p]=civ;
        }
        swgb::Game game(assets);std::string error;
        check(game.initScenario(scene,&error),error.c_str());
        const auto center=game.spawnObjectForTesting(civ,109,1,13,16);
        const auto farm=game.spawnObjectForTesting(civ,50,1,16.5f,16.5f);
        const auto worker=game.spawnObjectForTesting(civ,83,1,17.5f,16.5f);
        game.update(.075f,{});
        game.setObjectResourceForTesting(farm,10);
        game.setAmbientRandomForTesting(1);
        check(center && game.issueGatherForTesting(worker,farm),"Order a farmer onto a clear field");
        game.update(.075f,{});
        // Occupy the chosen work position after the route has been planned.
        const auto peer=game.spawnObjectForTesting(civ,83,2,17,17);
        check(peer!=0,"Place another worker on the field route");
        for (int i=0;i<12;++i) {
            game.update(.075f,{});
            check(game.aiGatherTargetForTesting(worker)==farm && game.objectTaskReferencesForTesting(farm)==1,
                  "A brief obstruction must not release the farm claim");
            check(game.objectCarriedAmount(worker)==0,"A blocked farmer cannot work from a distance");
        }
        if (temporary) check(game.moveObjectForTesting(peer,20,20),"Clear the work position");
        for (int i=0;i<160 && game.aiGatherTargetForTesting(worker)==farm &&
             game.objectCarriedAmount(worker)==0;++i) game.update(.075f,{});
        if (temporary)
            check(game.aiGatherTargetForTesting(worker)==farm && game.objectCarriedAmount(worker)>0,
                  "The farmer starts work when the position clears");
        else
            check(!game.aiGatherTargetForTesting(worker) && game.objectTaskReferencesForTesting(farm)==0,
                  "A permanently blocked farmer eventually releases the claim");
    }

    for (int civ=1;civ<=8;++civ) for (bool boat:{false,true}) {
        swgb::Scenario scene;
        scene.map.width=scene.map.height=40;scene.map.tiles.resize(1600);
        for (auto &tile:scene.map.tiles) tile.terrain=boat ? 22 : 0;
        scene.nextUnitId=1;scene.playerSlotCount=1;
        scene.players[0].active=scene.players[0].human=true;
        scene.players[0].civilization=scene.civilizations[0]=civ;
        swgb::Game game(assets);std::string error;
        check(game.initScenario(scene,&error),error.c_str());
        check(game.spawnObjectForTesting(civ,boat?45:109,1,13.5f,19.5f),"Create a food depot");
        const auto field=game.spawnObjectForTesting(civ,boat?199:50,1,23.5f,23.5f);
        const auto actor=game.spawnObjectForTesting(civ,boat?13:(civ%2?83:293),1,17.5f,24.5f);
        game.update(.075f,{});
        game.setObjectResourceForTesting(field,15.f);
        check(game.issueGatherForTesting(actor,field),"Start field work from outside its footprint");
        const float initial=game.resource(1,0);
        std::array<int,2> previous{};
        int starts=0;bool harvesting=false;
        int previousPhase=-1,departure=-1,departures=0,approach=-1;
        std::array<float,2> origin{};
        for (int tick=0;tick<1500 && game.resource(1,0)==initial;++tick) {
            const float carried=game.objectCarriedAmount(actor);
            const auto before=game.objectPosition(actor);
            game.update(.075f,{});
            if (!boat) {
                game.visitFarmTargetsForTesting([&](uint32_t id,uint32_t target,int phase,uint32_t depot) {
                    if (id!=actor || target!=field) return;
                    if (previousPhase<0 && phase==4) {
                        approach=tick;
                        check(game.objectPosition(actor)==before,"Farm assignment does not move the worker immediately");
                    }
                    if (approach>=0 && tick==approach+1)
                        check(game.objectPosition(actor)!=before,"A new farmer walks on the next owner visit");
                    if (previousPhase==6 && phase==7)
                        check(game.objectCarriedAmount(actor)==carried,
                              "Entering the work phase does not transfer food");
                    if (previousPhase==7 && phase==7 && carried==0)
                        check(game.objectCarriedAmount(actor)>0,
                              "The next work visit transfers food from a stocked field");
                    if (previousPhase==7 && phase==4 && !depot) {
                        origin=before;
                        departure=tick;
                        ++departures;
                    }
                    previousPhase=phase;
                });
                if (departure>=0) {
                    const bool stationary=game.objectPosition(actor)==origin;
                    check(stationary==(tick-departure<2),"Field movement starts after choosing and installing the route");
                    if (!stationary) departure=-1;
                }
            }
            const bool transfer=game.objectCarriedAmount(actor)>carried;
            if (transfer && !harvesting) {
                const auto p=game.objectPosition(actor);
                const std::array<int,2> at{int(std::round(p[0])),int(std::round(p[1]))};
                check(std::hypot(p[0]-at[0],p[1]-at[1])<.001f,"The gatherer reaches an integer field position before working");
                if (boat) check(at==std::array<int,2>{23,24},"Every seafood position is the registered trap's sole tile");
                else check(at[0]>=22 && at[0]<=24 && at[1]>=23 && at[1]<=25 && at!=previous,
                           "A farmer changes positions within the original three-by-three footprint");
                previous=at;++starts;
            }
            harvesting=transfer;
        }
        if (!boat) {
            check(previousPhase==4,"A farmer chooses the next work position when depositing food");
            const auto depotPosition=game.objectPosition(actor);
            game.update(.075f,{});
            check(game.objectPosition(actor)==depotPosition,"The return route takes one planning update");
            game.update(.075f,{});
            check(game.objectPosition(actor)!=depotPosition,"A clear return starts two updates after the deposit");
        }
        if (!boat) check(approach>=0 && departures==3 && departure<0,"Each field change starts a movement child");
        check(starts==4 && game.resource(1,0)>initial,"Work pauses at three position changes before delivering a full load");
    }
    std::puts("PASS: farm and seafood gatherers visit four original work positions per load across eight civilizations");
}

static void contestedFieldChecks(swgb::Assets &assets) {
    for (int civ=1;civ<=8;++civ) for (bool boat:{false,true}) for (bool alreadyWorking:{false,true}) {
        swgb::Scenario scene;
        scene.map.width=scene.map.height=40;scene.map.tiles.resize(1600);
        for (auto &tile:scene.map.tiles) tile.terrain=boat ? 22 : 0;
        scene.nextUnitId=1;scene.playerSlotCount=1;
        scene.players[0].active=scene.players[0].human=true;
        scene.players[0].civilization=scene.civilizations[0]=civ;
        swgb::Game game(assets);std::string error;
        check(game.initScenario(scene,&error),error.c_str());
        const auto field=game.spawnObjectForTesting(civ,boat?199:50,1,25.5f,25.5f);
        const auto actor=game.spawnObjectForTesting(civ,boat?13:83,1,24.f,26.f);
        const auto other=game.spawnObjectForTesting(civ,boat?13:293,1,2.5f,2.5f);
        game.update(.075f,{});
        game.setObjectResourceForTesting(field,15.f);
        check(game.issueGatherForTesting(actor,field),"Claim the field or harvester");
        if (alreadyWorking) {
            for (int i=0;i<200 && game.objectCarriedAmount(actor)==0;++i) game.update(.075f,{});
            check(game.objectCarriedAmount(actor)>0,"The initial gatherer has started its load");
        }
        check(game.issueGatherForTesting(other,field) && game.objectTaskReferencesForTesting(field)==2,
              "Two ordinary gather orders hold the same producer");
        int ticks=0;
        while (ticks<400 && game.aiGatherTargetForTesting(actor)==field) {
            game.update(.075f,{});++ticks;
        }
        check(ticks>=14 && game.aiGatherTargetForTesting(actor)==0 && game.aiGatherTargetForTesting(other)==field,
              "A gatherer arriving at a claimed field waits before releasing its order");
        check(game.objectTaskReferencesForTesting(field)==1,"The distant gatherer's claim survives");
        if (alreadyWorking) {
            const auto p=game.objectPosition(actor);
            check(std::hypot(p[0]-25.5f,p[1]-25.5f)<=.1f && game.objectCarriedAmount(actor)>0,
                  "A gatherer who has worked returns to the producer's center, keeping the partial load");
        } else check(game.objectCarriedAmount(actor)==0,"A contested first arrival collects no food");
        game.groupMoveForTesting({actor},31.5f,25.5f);
        for (int i=0;i<900 && game.objectCarriedAmount(other)==0;++i) game.update(.075f,{});
        check(game.objectCarriedAmount(other)>0,"The surviving claimant harvests after the field is free");
    }
    std::puts("PASS: contested farms and harvesters retain the original claimant references, work state and cargo");
}

static void capturedFieldChecks(swgb::Assets &assets) {
    for (int civ=1;civ<=8;++civ) for (bool boat:{false,true}) {
        swgb::Scenario scene;
        scene.map.width=scene.map.height=40;scene.map.tiles.resize(1600);
        for (auto &tile:scene.map.tiles) tile.terrain=boat ? 22 : 0;
        scene.nextUnitId=1;scene.playerSlotCount=2;
        for (int p=0;p<2;++p) scene.players[p].active=scene.players[p].human=true;
        scene.players[0].civilization=scene.civilizations[0]=civ;
        scene.players[1].civilization=scene.civilizations[1]=civ%8+1;
        swgb::Game game(assets);std::string error;check(game.initScenario(scene,&error),error.c_str());
        game.setKeyboardMouseControls(true);
        const auto field=game.spawnObjectForTesting(civ%8+1,boat?199:50,2,23.5f,23.5f);
        const auto home=game.spawnObjectForTesting(civ,boat?199:50,1,7.5f,8.5f);
        const auto gatherer=game.spawnObjectForTesting(civ,boat?13:83,1,19.5f,24.5f);
        const auto depot=game.spawnObjectForTesting(civ,boat?45:109,1,15.5f,19.5f);
        game.update(.075f,{});
        const float fullReserve=game.foodReserveForTesting(home);
        game.setFoodReserveForTesting(field,72.25f);game.setObjectResourceForTesting(field,4.f);
        check(depot && game.selectObjectForTesting(gatherer) && game.lookAtObject(field),"Select the gatherer and locate the foreign producer");
        swgb::InputState click;click.commandPressed=true;
        check(game.objectScreenPosition(field,960,544,click.pointerX,click.pointerY),"Locate the foreign field on screen");
        game.update(.075f,click);
        check(game.aiGatherTargetForTesting(gatherer)==field && game.objectPlayer(field)==2,
              "Right-click orders work at the other player's field before ownership changes");
        for (int i=0;i<180 && game.objectPlayer(field)==2;++i) game.update(.075f,{});
        check(game.objectPlayer(field)==1,"Arriving at the foreign field transfers the same building to the gatherer");
        for (int i=0;i<4 && game.foodReserveForTesting(field)<fullReserve-1.f;++i) game.update(.075f,{});
        check(game.foodReserveForTesting(field)>=fullReserve-1.f && game.objectResourceAmount(field)>=4.f,
              "The new owner supplies a fresh reserve while retaining food already produced");
        const auto start=game.resource(1,0),other=game.resource(2,0);
        for (int i=0;i<2000 && game.resource(1,0)==start;++i) game.update(.075f,{});
        check(game.resource(1,0)>start && game.resource(2,0)==other,"The gatherer delivers captured food to its own depot");
        if (!boat) {
            const auto occupied=game.spawnObjectForTesting(civ%8+1,50,2,21.5f,15.5f);
            const auto occupant=game.spawnObjectForTesting(civ%8+1,293,2,22.5f,13.5f);
            check(game.issueGatherForTesting(occupant,occupied) && !game.issueGatherForTesting(gatherer,occupied),
                  "The ordinary worker gather selector skips a foreign farm with an existing task reference");
        }
    }
    std::puts("PASS: workers and trawlers claim foreign fields on arrival and supply them from the new owner's reserve");
}
