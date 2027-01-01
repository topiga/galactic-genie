// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "../src/core/genie_visible_targets.h"
#include "../src/core/genie_auto_gather.h"
static void visibleTargetIndexChecks() {
    swgb::GenieAutoGather resources;
    resources.observe(1,0,10,10,1);
    resources.observe(2,0,15,12,3);
    resources.observe(3,0,13,13,1);
    resources.observe(2,0,20,20,3);
    check(resources.records(0,0).size()==3 && resources.records(1,0).size()==1 &&
          resources.distance(10,10,resources.records(0,0)[1])==6 &&
          resources.distance(10,10,resources.records(0,0)[2])==4,"Auto-gather retains first-seen tiles and original tile distances");
    resources.forget(1,1);
    resources.observe(2,2,20,20,1);
    check(resources.records(0,0).size()==1 && resources.records(0,0).front().id==3 &&
          resources.records(1,0).empty() && resources.records(0,2).front().id==2,
          "Auto-gather swaps removed records and reclassifies a changed prototype");
    swgb::GenieVisibleTargets index;
    for(uint32_t id:{10u,11u,12u})index.update(id,6,5);
    check(index.bucket(0,6)==std::vector<uint32_t>({10,11,12}),"Original visible-index append order");
    index.update(10,6,4);
    check(index.bucket(0,6)==std::vector<uint32_t>({12,11}) && index.slot(0,12)==0 &&
          index.bucket(2,6)==std::vector<uint32_t>({10,11,12}),"Loss swaps last and repairs only the affected viewer slot");
    index.update(10,6,5);index.update(10,6,5);
    check(index.bucket(0,6)==std::vector<uint32_t>({12,11,10}),"Reappearance appends; unchanged masks retain order");
    index.update(12,7,5);
    check(index.bucket(0,6)==std::vector<uint32_t>({10,11}) && index.bucket(0,7)==std::vector<uint32_t>({12}),
          "Class replacement removes old membership before inserting new membership");
    for(uint32_t id=20;id<400;++id)index.update(id,6,1);
    index.update(10,6,0);
    check(index.slot(0,399)==0 && index.slot(0,10)==size_t(-1),"Growth preserves ID slot repair without record pointers");
    index.clear();check(index.bucket(0,6).empty() && index.slot(0,399)==size_t(-1),"New session clears visible membership");
    using namespace swgb;
    check(genieQueryDistance(50,50,5,{1,0,2,55,51})==5,
          "Original generated distance admits diagonal beyond center radius");
    check(genieQueryDistance(50,50,5,{1,1,2,56,50})==5 &&
          genieQueryDistance(50,50,5,{1,7,2,56,50})==1,
          "Original footprint adjustment and minimum distance");
    check(genieQueryDistance(50,50,5,{1,255,2,62,50})==1 &&
          genieQueryDistance(50,50,5,{1,255,2,63,50})==-1,
          "Coarse query bounds precede footprint subtraction");
    check(genieQueryDistance(50,50,100,{1,0,2,66,50})==-1 &&
          genieQueryDistance(50,50,0,{1,0,2,50,50})==0,
          "Original radius cap and zero-distance record");
    check(genieTargetQueryRadius(4.9f,6.9f)==7 && genieTargetQueryRadius(12.9f,4.f)==12 &&
          genieTargetQueryRadius(100.f,100.f)==15,"Query radius truncates search and sight independently");
    check(genieDiplomacyPartition(1,0,3)==0 && genieDiplomacyPartition(1,1,3)==1 &&
          genieDiplomacyPartition(1,2,0)==2 && genieDiplomacyPartition(1,2,1)==3 &&
          genieDiplomacyPartition(1,2,3)==4,"Original diplomacy query partitions");
    std::array<uint8_t,17> partitions{};
    const int classes[]={6};
    for(uint8_t owner=0;owner<5;++owner) {
        partitions[owner]=owner;
        for(uint32_t n=0;n<260;++n)index.update(1+owner*260+n,6,1,owner,50,50);
    }
    const auto groups=index.query(0,50,50,5,classes,partitions);
    bool caps=true;
    for(size_t n=0;n<5;++n)caps=caps && groups[n].size()==256 && groups[n].front().id==1+n*260 &&
        groups[n].back().id==256+n*260;
    check(caps,"Five independent 256-record caps preserve bucket order");
    index.clear();index.update(1,6,1,2,50,50);index.update(2,6,1,2,50,50);
    index.update(1,6,1,2,90,90);
    const int repeated[]={6,6};
    const auto moved=index.query(0,50,50,5,repeated,partitions);
    check(index.slot(0,1)==0 && moved[2].size()==2 && moved[2][0].id==2 && moved[2][1].id==2,
          "Metadata moves without bucket reordering; repeated query classes repeat records");
    std::puts("PASS: visible-index append, swap removal, reappearance, class changes and reset");
}
static void standGroundWorkerChecks(swgb::Assets &assets, swgb::Scenario scenario) {
    std::string error;
    for (int civ = 1; civ <= 8; ++civ) {
        const auto &units = assets.dat().civs.at(civ).units;
        const auto trooper = std::find_if(units.begin(), units.end(), [civ](const auto &unit) {
            return unit.exists && unit.civilization == civ && unit.name2 == "UNIT-LASER2" &&
                   unit.name.rfind("UNIT-TTRP", 0) == 0 && unit.name.size() == 10;
        });
        check(trooper != units.end(), "Civilization has a basic laser trooper");
        scenario.civilizations[0] = scenario.players[0].civilization = civ;
        for (int trial = 0; trial < 4; ++trial) {
            swgb::Game game(assets);
            check(game.initScenario(scenario, &error), error.c_str());
            game.setDiplomacyForTesting(1, 2, 3);
            game.setDiplomacyForTesting(2, 1, 3);
            const auto guard = game.spawnObjectForTesting(civ, trooper->id, 1, 24.f, 24.f);
            game.setAttackModeForTesting(guard, trial >= 2 ? 0 : 2);
            const float range = game.unitAttributeForTesting(guard, 12, trooper->maxRange);
            const float workerX = 24.f + range + (trial == 0 ? .25f : 1.5f);
            const auto worker = game.spawnObjectForTesting(1, 83, 2, workerX, 24.f);
            game.setAttackModeForTesting(worker, 3);
            const auto observer = game.spawnObjectForTesting(civ, 83, 1, workerX, 26.f);
            game.setAttackModeForTesting(observer, 3);
            for (int tick = 0; tick < 40 && !game.combatStats().automaticTargetsAcquired; ++tick)
                game.update(.1f, {});
            check(bool(game.combatStats().automaticTargetsAcquired) == (trial != 1),
                  "Stand-ground trooper only acquires workers in reach of its post");
            if (trial >= 2) {
                for (int tick=0;tick<100 && !game.combatStats().projectilesLaunched;++tick)
                    game.update(.075f,{});
                const auto post=game.objectPosition(guard);
                check(game.combatStats().projectilesLaunched && post[0]>24.5f &&
                      game.selectObjectForTesting(guard),"Switch stance after pursuing a distant worker");
                swgb::InputState command;
                if (trial==2) {
                    game.setClassicHud(true);
                    enableAdvancedCommands(game);
                    command.pointerX=command.boxStartX=(26.f+41.f*2)*1.2f;
                    command.pointerY=command.boxStartY=340.f+(23.f+41.f)*1.2f;
                    command.pointerPressed=command.pointerHeld=true;
                    game.update(0,command);
                    command.pointerPressed=command.pointerHeld=false;
                    command.selectPressed=true;
                } else {
                    command.cycleAttackMode=true;
                    game.update(.075f,command);
                }
                game.update(.075f,command);
                check(game.attackModeForTesting(guard)==2,"Set Stand Ground from the HUD or stance cycle");
                const auto shots=game.combatStats().projectilesLaunched;
                for (int tick=0;tick<110 && game.combatStats().projectilesLaunched==shots;++tick)
                    game.update(.075f,{});
                check(game.combatStats().projectilesLaunched>shots && game.objectPosition(guard)==post,
                      "Stand Ground reacquires the worker from the new firing position");
            }
            if (trial == 0) {
                for (int tick = 0; tick < 60 && !game.combatStats().projectilesLaunched; ++tick)
                    game.update(.1f, {});
                check(game.combatStats().projectilesLaunched && game.objectPosition(guard) ==
                      std::array<float, 2>{24.f, 24.f},
                      "Stand-ground trooper fires from its post when the worker footprint is in range");
            }
        }
    }
}

static void guardSightChecks(swgb::Assets &assets, swgb::Scenario scene) {
    std::string error;
    scene.playerSlotCount=3;
    scene.players[2].active=scene.players[2].human=true;
    scene.players[2].civilization=1;
    const auto clickOrder=[](swgb::Game &game,uint32_t unit,uint32_t target,int slot) {
        game.setClassicHud(true);
        enableAdvancedCommands(game);
        check(game.selectObjectForTesting(unit) && game.lookAtObject(target),"Select an escort and center its leader");
        check(game.classicHudIconForTesting(slot)==(slot==1 ? 7 : 8),"Find Guard or Follow in its original slot");
        swgb::InputState click;
        click.pointerX=click.boxStartX=(26.f+41.f*slot)*1.2f;
        click.pointerY=click.boxStartY=340.f+23.f*1.2f;
        click.pointerPressed=click.pointerHeld=true;
        game.update(0,click);
        click.pointerPressed=click.pointerHeld=false;
        click.selectPressed=true;
        game.update(0,click);
        check(game.objectScreenPosition(target,960,544,click.pointerX,click.pointerY),"Locate the leader in the viewport");
        click.pointerY-=8;
        game.update(0,click);
    };
    for (int civ=1;civ<=8;++civ) {
        const auto &units=assets.dat().civs.at(civ).units;
        const auto trooper=std::find_if(units.begin(),units.end(),[&](const auto &u) {
            return u.exists && u.civilization==civ && u.name2=="UNIT-LASER2" &&
                u.name.rfind("UNIT-TTRP",0)==0 && u.name.size()==10;
        });
        check(trooper!=units.end(),"Find the faction trooper for the Guard order");
        scene.civilizations[0]=scene.players[0].civilization=civ;
        for (int targetOwner:{0,2,3}) {
            swgb::Game game(assets);
            check(game.initScenario(scene,&error),error.c_str());
            game.setDiplomacyForTesting(1,2,3);
            game.setDiplomacyForTesting(1,3,1);
            const auto escort=game.spawnObjectForTesting(civ,trooper->id,1,16.f,24.f);
            const auto target=game.spawnObjectForTesting(targetOwner==0 ? 0 : 1,targetOwner==0 ? 1251 : 83,targetOwner,19.5f,24.f);
            game.setAttackModeForTesting(escort,3);
            game.update(0,{});
            clickOrder(game,escort,target,2);
            check(game.followTargetForTesting(escort)==target,
                  "Follow accepts a visible enemy worker, neutral worker or Gaia animal through the HUD");
            game.update(.075f,{});
            check(game.followTargetForTesting(escort)==target && !game.attackTargetForTesting(escort),
                  "The follower continues tracking the clicked object without attacking it");
            check(!game.issueGuardForTesting(escort,target),"Guard refuses the same non-allied target");
        }
        for (float offset:{-.03125f,.03125f}) {
            swgb::Game game(assets);
            check(game.initScenario(scene,&error),error.c_str());
            const auto escort=game.spawnObjectForTesting(civ,trooper->id,1,16.f,24.f);
            const auto &leaderUnit=assets.dat().civs.at(1).units.at(83);
            const float distance=.5f*game.unitAttributeForTesting(escort,1,trooper->lineOfSight)+
                trooper->collisionSize[0]+leaderUnit.collisionSize[0]+offset;
            const auto leader=game.spawnObjectForTesting(1,83,1,16.f+distance,24.f);
            check(game.issueFollowForTesting(escort,leader),"Follow a worker near the faction trooper's spacing limit");
            check(game.tacticalMovementStateForTesting(escort)==(offset>0 ? 3 : -1) &&
                  game.objectTaskReferencesForTesting(leader)==(offset>0 ? 1u : 0u),
                  "Follow only starts an object-bound move outside half the follower's sight");
            if (offset<0) {
                check(game.moveObjectForTesting(leader,36.f,24.f),"Move the protected worker away");
                for(int tick=0;tick<6 && game.tacticalMovementStateForTesting(escort)<0;++tick)game.update(.1f,{});
                check(game.tacticalMovementStateForTesting(escort)>=0,"A waiting follower reacts when its leader moves");
            }
            check(game.stopUnitForTesting(escort) && !game.objectTaskReferencesForTesting(leader) &&
                  !game.followTargetForTesting(escort),"Stop releases the followed worker");
            clickOrder(game,escort,leader,2);
            check(game.followTargetForTesting(escort)==leader,"The Follow button targets the selected worker");
            if (offset<0) {
                for (int tick=0;tick<450;++tick) game.update(.075f,{});
                const auto arrived=game.objectPosition(escort);
                const auto at=game.objectPosition(leader);
                const float gap=std::hypot(arrived[0]-at[0],arrived[1]-at[1]);
                check(std::abs(gap-(distance-offset))<.075f && !game.objectTaskReferencesForTesting(leader),
                      "A follower settles within one movement step of its sight-based spacing");
                for (int tick=0;tick<15;++tick) game.update(.075f,{});
                check(game.objectPosition(escort)==arrived,"The follower holds its position beside its leader");
                check(game.moveObjectForTesting(leader,36.f,37.f),"Move the leader after the follower settles");
                for (int tick=0;tick<40;++tick) game.update(.075f,{});
                check(game.objectPosition(escort)!=arrived && game.followTargetForTesting(escort)==leader,
                      "The follower picks up the same leader again after arrival");
            }
        }
        for (float offset:{-.03125f,.03125f}) {
            swgb::Game game(assets);
            check(game.initScenario(scene,&error),error.c_str());
            game.setDiplomacyForTesting(1,2,3);
            game.setDiplomacyForTesting(2,1,3);
            const auto escort=game.spawnObjectForTesting(civ,trooper->id,1,16.f,24.f);
            const auto &worker=assets.dat().civs.at(1).units.at(83);
            const float edge=16.f+game.unitAttributeForTesting(escort,12,trooper->maxRange)+5.f+worker.collisionSize[0];
            const auto leader=game.spawnObjectForTesting(1,83,1,edge,26.f);
            const auto enemy=game.spawnObjectForTesting(1,83,2,edge+offset,24.f);
            game.setAttackModeForTesting(escort,1);
            game.setAttackModeForTesting(enemy,3);
            game.update(0,{});
            check(game.issueGuardForTesting(escort,leader),"Set a defensive guard beside a visible enemy");
            game.update(.075f,{});
            check(game.attackTargetForTesting(escort)==(offset<0 ? enemy : 0u),
                  "A defensive guard checks weapon range plus five from its post to the enemy footprint");
        }
        {
            swgb::Game game(assets);
            check(game.initScenario(scene,&error),error.c_str());
            const auto escort=game.spawnObjectForTesting(civ,trooper->id,1,16.f,24.f);
            const auto &worker=assets.dat().civs.at(1).units.at(83);
            const float edge=.5f*game.unitAttributeForTesting(escort,1,trooper->lineOfSight)+
                trooper->collisionSize[0]+worker.collisionSize[0];
            const float start=16.f+edge-.25f;
            const auto leader=game.spawnObjectForTesting(1,83,3,start,24.f);
            game.setDiplomacyForTesting(1,3,0);
            game.setDiplomacyForTesting(3,1,3);
            check(game.issueFollowForTesting(escort,leader),"Follow a locally visible ally");
            game.moveObjectForTesting(leader,start+1.f,24.f);
            for(int tick=0;tick<4;++tick)game.update(.075f,{});
            check(game.followTargetForTesting(escort)==leader && !game.objectTaskReferencesForTesting(leader) &&
                  game.objectPosition(escort)[0]==16.f,"A one-tile leader move leaves a waiting follower in place");
            game.moveObjectForTesting(leader,start+1.03125f,24.f);
            for(int tick=0;tick<4;++tick)game.update(.075f,{});
            check(game.objectTaskReferencesForTesting(leader)==1,"The follower moves when the leader exceeds one tile");
            game.setDiplomacyForTesting(1,3,3);
            game.update(.075f,{});
            check(game.followTargetForTesting(escort)==leader,"Changing diplomacy leaves a visible Follow order in progress");
            game.moveObjectForTesting(leader,57.f,56.f);
            game.update(.075f,{});
            check(!game.followTargetForTesting(escort) && !game.objectTaskReferencesForTesting(leader),
                  "Losing sight of the followed unit releases its order and movement reference");
        }
        for(float offset:{-.03125f,.03125f}) {
            swgb::Game game(assets);
            check(game.initScenario(scene,&error),error.c_str());
            const auto escort=game.spawnObjectForTesting(civ,trooper->id,1,16.f,24.f);
            const auto &worker=assets.dat().civs.at(1).units.at(83);
            const float edge=3.5f+trooper->collisionSize[0]+worker.collisionSize[0];
            const auto leader=game.spawnObjectForTesting(1,83,1,16.f+edge+offset,24.f);
            check(game.issueGuardForTesting(escort,leader) && game.tacticalMovementStateForTesting(escort)<0,
                  "A Guard packet stores the order before the actor starts its approach");
            for(int tick=0;tick<4;++tick)game.update(.075f,{});
            check((game.tacticalMovementStateForTesting(escort)>=0)==(offset>0) &&
                  game.objectTaskReferencesForTesting(leader)==(offset>0 ? 1u : 0u),
                  "Guard movement starts beyond 3.5 footprint tiles and retains the protected object");
            if(offset>0) {
                for(int tick=0;tick<70;++tick)game.update(.075f,{});
                const auto a=game.objectPosition(escort),b=game.objectPosition(leader);
                check(std::abs(std::hypot(a[0]-b[0],a[1]-b[1])-(edge-1.f))<.1f &&
                      !game.objectTaskReferencesForTesting(leader),"A moving guard stops 2.5 footprint tiles from the leader");
                game.setDiplomacyForTesting(1,2,3);
                game.setDiplomacyForTesting(2,1,3);
                game.moveObjectForTesting(leader,a[0]+5.5f,a[1]);
                for(int tick=0;tick<5 && !game.objectTaskReferencesForTesting(leader);++tick)game.update(.075f,{});
                check(game.objectTaskReferencesForTesting(leader)==1,"The guard resumes approaching its moving leader");
                const auto threat=game.spawnObjectForTesting(1,83,2,a[0]+2.5f,a[1]);
                game.setAttackModeForTesting(threat,3);
                for(int tick=0;tick<8 && !game.attackTargetForTesting(escort);++tick)game.update(.075f,{});
                check(game.attackTargetForTesting(escort)==threat && game.guardTargetForTesting(escort)==leader &&
                      !game.objectTaskReferencesForTesting(leader),"Engaging a threat releases the guard's movement reference");
            }
        }
        {
            swgb::Game game(assets);
            check(game.initScenario(scene,&error),error.c_str());
            const auto escort=game.spawnObjectForTesting(civ,trooper->id,1,16.f,24.f);
            const auto leader=game.spawnObjectForTesting(1,83,1,26.f,24.f);
            const auto shelter=game.spawnObjectForTesting(1,109,1,27.5f,24.f);
            const auto follower=game.spawnObjectForTesting(civ,trooper->id,1,18.f,25.f);
            check(game.issueFollowForTesting(follower,leader),"Follow a worker approaching shelter");
            check(game.issueGuardForTesting(escort,leader) && game.garrisonForTesting(leader,shelter),
                  "Guard a worker as it enters a Command Center");
            for(int tick=0;tick<150 && game.garrisonContainerForTesting(leader)<0;++tick)game.update(.075f,{});
            game.update(.075f,{});
            check(game.garrisonContainerForTesting(leader)==int32_t(shelter) &&
                  game.guardTargetForTesting(escort)==leader,"The guard keeps its order when its worker takes shelter");
            check(game.followTargetForTesting(follower)==leader,"Follow remains valid when the visible worker takes shelter");
            const auto cargo=game.spawnObjectForTesting(civ,931,1,15.f,28.f);
            game.setClassicHud(true);
            enableAdvancedCommands(game);
            game.setKeyboardMouseControls(true);
            check(game.selectObjectForTesting(cargo) && game.classicHudIconForTesting(0)==6 &&
                  game.classicHudIconForTesting(1)<0 && game.classicHudIconForTesting(2)==8 &&
                  game.classicHudIconForTesting(3)==3,
                  "Freighter omits Guard without shifting Patrol, Follow or Stop");
            check(!game.issueGuardForTesting(cargo,leader) && game.issueFollowForTesting(cargo,escort),
                  "The cargo ship can Follow a friendly unit and refuses Guard");
        }
        for (int owner:{1,3}) for (int beyond:{0,1}) {
            swgb::Game game(assets);
            check(game.initScenario(scene,&error),error.c_str());
            game.setDiplomacyForTesting(1,2,3);
            game.setDiplomacyForTesting(2,1,3);
            game.setDiplomacyForTesting(1,3,0);
            game.setDiplomacyForTesting(3,1,0);
            const auto protectedWorker=game.spawnObjectForTesting(1,83,owner,28.5f,28.5f);
            const int radius=int(game.unitAttributeForTesting(protectedWorker,1,assets.dat().civs.at(1).units.at(83).lineOfSight));
            const float x=28.5f+radius+beyond;
            const auto escort=game.spawnObjectForTesting(civ,trooper->id,1,x-1.f,28.5f);
            const auto target=game.spawnObjectForTesting(1,83,2,x,28.5f);
            game.spawnObjectForTesting(civ,83,1,x,31.5f);
            game.spawnObjectForTesting(1,83,owner,x,26.f);
            game.setAttackModeForTesting(escort,2);
            game.setAttackModeForTesting(target,3);
            game.update(0,{});
            check(game.issueGuardForTesting(escort,protectedWorker),"Guard an owned or allied worker");
            game.update(.075f,{});
            check(game.attackTargetForTesting(escort)==(beyond ? 0u : target),
                  "Guard uses the protected worker's sight boundary, including in Stand Ground stance");
            check(game.stopUnitForTesting(escort),"Release the guarded worker");
            clickOrder(game,escort,protectedWorker,1);
            check(game.guardTargetForTesting(escort)==protectedWorker,"The Guard button targets an owned or allied worker");
        }
    }
}

static void visibleTargetIndexGameplayChecks(swgb::Assets &assets) {
    swgb::Game game(assets);std::string error;swgb::Scenario scenario;
    scenario.map.width=scenario.map.height=64;scenario.map.tiles.resize(64*64);
    scenario.nextUnitId=1;scenario.playerSlotCount=2;scenario.civilizations.fill(1);
    for(int i=0;i<2;++i){scenario.players[i].active=true;scenario.players[i].human=i==0;scenario.players[i].civilization=1;}
    standGroundWorkerChecks(assets, scenario);
    guardSightChecks(assets,scenario);
    check(game.initScenario(scenario,&error),error.c_str());
    game.setDiplomacyForTesting(1,2,3);game.setDiplomacyForTesting(2,1,3);
    const auto observer=game.spawnObjectForTesting(1,83,1,27.f,40.5f);
    game.setAttackModeForTesting(observer,3);
    const auto a=game.spawnObjectForTesting(1,307,2,29.f,40.f);
    const auto b=game.spawnObjectForTesting(1,307,2,29.f,41.f);
    const auto c=game.spawnObjectForTesting(1,307,2,30.f,40.5f);
    for(auto id:{a,b,c})game.setAttackModeForTesting(id,3);
    const int cls=game.unitPrototypeForTesting(1,307)->cls;
    check(game.visibleTargetsForTesting(1,cls)==std::vector<uint32_t>({a,b,c}),"Sight populates actual target buckets");
    game.moveObjectForTesting(a,55.f,55.f);
    check(game.visibleTargetsForTesting(1,cls)==std::vector<uint32_t>({c,b}),"Leaving sight swaps the last target into its slot");
    game.moveObjectForTesting(a,29.f,40.f);
    check(game.visibleTargetsForTesting(1,cls)==std::vector<uint32_t>({c,b,a}),"Returning sight appends instead of restoring spawn order");
    game.damageObjectForTesting(c,100000);
    check(game.visibleTargetsForTesting(1,cls)==std::vector<uint32_t>({a,b}),"Destroyed targets leave viewer membership");
    const auto actor=game.spawnObjectForTesting(1,307,1,27.f,40.5f);
    // a,b are equally distant and in the same class; deliberately put b first via loss/reappearance.
    game.moveObjectForTesting(a,55.f,55.f);game.visibleTargetsForTesting(1,cls);
    game.moveObjectForTesting(a,29.f,40.f);game.visibleTargetsForTesting(1,cls);
    for(int tick=0;tick<20 && !game.attackTargetForTesting(actor);++tick)game.update(.1f,{});
    check(game.attackTargetForTesting(actor)==b,"Scored acquisition consumes persistent visible order, not spawn or cell order");
    auto &troop=const_cast<swgb::dat::DatFile &>(assets.dat()).civs.at(1).units.at(307);
    struct Restore {swgb::dat::Unit &unit,original;~Restore(){unit=std::move(original);}} restore{troop,troop};
    troop.lineOfSight=6;troop.searchRadius=4;troop.maxRange=1;
    swgb::Game queryGame(assets);
    check(queryGame.initScenario(scenario,&error),error.c_str());
    queryGame.setDiplomacyForTesting(1,2,3);queryGame.setDiplomacyForTesting(2,1,3);
    const auto spotter=queryGame.spawnObjectForTesting(1,83,1,34.f,38.f);
    queryGame.setAttackModeForTesting(spotter,3);
    const auto distant=queryGame.spawnObjectForTesting(1,307,2,34.75f,40.5f);
    queryGame.setAttackModeForTesting(distant,3);
    const auto seeker=queryGame.spawnObjectForTesting(1,307,1,27.25f,40.5f);
    for(int tick=0;tick<20 && !queryGame.attackTargetForTesting(seeker);++tick)queryGame.update(.1f,{});
    check(queryGame.attackTargetForTesting(seeker)==distant,
          "Native acquisition uses truncated query coordinates and LOS+1 beyond the old circle");
    troop.lineOfSight = 12;
    troop.maxRange = 3;
    for (float distance : {7.875f, 8.f, 8.75f}) {
        swgb::Game defense(assets);
        check(defense.initScenario(scenario, &error), error.c_str());
        defense.setDiplomacyForTesting(1, 2, 3);
        defense.setDiplomacyForTesting(2, 1, 3);
        const auto defender = defense.spawnObjectForTesting(1, 307, 1, 24.f, 24.f);
        defense.setAttackModeForTesting(defender, 1);
        const auto worker = defense.spawnObjectForTesting(1, 83, 2, 24.f + distance, 24.f);
        defense.setAttackModeForTesting(worker, 3);
        for (int tick = 0; tick < 40; ++tick) defense.update(.1f, {});
        const auto stats = defense.combatStats();
        check(bool(stats.automaticTargetsAcquired) == (distance <= 8.f),
              "Defensive trooper admits a worker by its footprint within weapon range plus five");
        check((defense.objectPosition(defender)[0] > 24.f) == (distance < 8.f),
              "Defensive trooper pursues only inside the five-tile post limit");
    }
    std::puts("PASS: native visibility membership and equal-score reacquisition ordering");
}
