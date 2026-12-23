// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

static void workerRepairAdmissionChecks(swgb::Assets &assets) {
    swgb::Scenario scene;
    scene.map.width = scene.map.height = 24;
    scene.map.tiles.resize(24 * 24);
    scene.nextUnitId = 1;
    scene.playerSlotCount = 2;
    for (int p = 0; p < 2; ++p) {
        scene.players[p].active = scene.players[p].human = true;
        scene.civilizations[p] = scene.players[p].civilization = 1;
    }
    struct Target { int civ, id; bool repair; };
    for (const Target target : {Target{1,83,true}, {2,83,false}, {6,293,false},
                                {7,83,true}, {8,83,false}, {1,13,true}, {2,13,false},
                                {5,292,true}, {5,301,true}, {1,448,false}, {1,939,true},
                                {1,1229,true}, {1,434,false}, {1,26,true}, {1,50,false}, {1,1021,false}}) {
        scene.civilizations[1] = scene.players[1].civilization = target.civ;
        swgb::Game game(assets); std::string error;
        check(game.initScenario(scene,&error),error.c_str());
        game.setDiplomacyForTesting(1,2,0);
        game.setDiplomacyForTesting(2,1,0);
        for (int res = 0; res < 4; ++res) game.setResourceForTesting(1,res,100);
        const auto worker = game.spawnObjectForTesting(1,83,1,11,12);
        const auto patient = game.spawnObjectForTesting(target.civ,target.id,2,12,12);
        check(!game.issueRepairForTesting(worker,patient),"Full-health targets decline repair");
        check(game.damageObjectForTesting(patient,10),"Damage stock repair target");
        const float hp = game.objectHitPoints(patient);
        check(game.issueRepairForTesting(worker,patient) == target.repair,"Stock repairer selects the original target class and appearance");
        game.update(.125f,{});
        check((game.objectHitPoints(patient) > hp) == target.repair,"Accepted stock repair jobs restore HP on the worker update");
        if (target.id == 83 && target.civ == 2) {
            check(game.transferObjectForTesting(patient,1) && !game.issueRepairForTesting(worker,patient),"A captured Gungan worker retains its biological appearance");
        }
    }
    scene.civilizations[1] = scene.players[1].civilization = 1;
    swgb::Game game(assets); std::string error;
    check(game.initScenario(scene,&error),error.c_str());
    for (int res = 0; res < 4; ++res) game.setResourceForTesting(1,res,100);
    const auto worker = game.spawnObjectForTesting(1,293,1,10,12);
    const auto center = game.spawnObjectForTesting(1,109,2,12,12);
    const auto patient = game.spawnObjectForTesting(1,83,2,11,12);
    game.setDiplomacyForTesting(1,2,0);
    game.setDiplomacyForTesting(2,1,3);
    check(game.damageObjectForTesting(worker,10) && !game.issueRepairForTesting(worker,worker),"A wounded mechanical worker cannot repair itself");
    check(game.damageObjectForTesting(patient,10) && !game.issueRepairForTesting(worker,patient),"A target whose owner opposes repair declines it");
    game.setDiplomacyForTesting(1,2,3);
    game.setDiplomacyForTesting(2,1,0);
    const float hp = game.objectHitPoints(patient);
    check(game.issueRepairForTesting(worker,patient),"The target owner's stance admits the repair order");
    game.update(.125f,{});
    check(!game.repairTargetForTesting(worker) && game.objectHitPoints(patient)==hp,"The repair action cancels when the worker owner opposes the target");
    game.setDiplomacyForTesting(1,2,0);
    check(game.garrisonForTesting(patient,center),"Board a damaged mechanical worker");
    for (int i=0; i<10 && game.garrisonContainerForTesting(patient)<0; ++i) game.update(.1f,{});
    check(game.garrisonContainerForTesting(patient)==int32_t(center) && !game.issueRepairForTesting(worker,patient),"Boarded workers decline repair");
    const auto transport = game.spawnObjectForTesting(1,1036,1,17,17);
    check(game.damageObjectForTesting(transport,20) && game.issueRepairForTesting(worker,transport),"Explicit repair accepts a damaged air transport");
    game.stopUnitForTesting(worker);
    game.setKeyboardMouseControls(true);
    const auto fighter=game.spawnObjectForTesting(1,773,1,7,9);
    check(fighter && game.selectObjectsForTesting({fighter,worker}) && game.lookAtObject(transport),
          "Select a fighter before the worker and center their transport");
    int response=-1;
    game.setUnitSoundPlayer([&](int id,int){response=id;});
    swgb::InputState click;
    click.screenW=960; click.screenH=544; click.commandPressed=true;
    check(game.objectScreenPosition(transport,960,544,click.pointerX,click.pointerY),"Locate the transport in the game viewport");
    game.update(.125f,click);
    const auto &passenger=assets.dat().civs[1].units[293];
    const int expected=passenger.moveSound>=0?passenger.moveSound:passenger.selectionSound;
    check(expected>=0 && response==expected,"Only an accepted passenger acknowledges the boarding command");
    check(game.statusMessageForTesting()==assets.localizedString(19012)+" (1)",
          "The localized boarding count excludes ineligible aircraft");
    for (int i=0; i<180 && game.garrisonContainerForTesting(worker)<0; ++i) game.update(.1f,{});
    check(game.garrisonContainerForTesting(worker)==int32_t(transport) &&
          game.garrisonContainerForTesting(fighter)<0 && !game.repairTargetForTesting(worker),
          "Only the worker boards the damaged transport on a normal right-click");
    std::puts("PASS: stock repair targets, worker and workboat appearance, directed diplomacy and garrisoned units");
}

static void aircraftRepairChecks(swgb::Assets &assets) {
    constexpr int aircraft[][8]={{773,775,779,777,158,781,1525,1526},
                                 {762,764,769,766,127,771,1523,1524},
                                 {1036,1040,1046,1042,1038,1044,1521,1522}};
    swgb::Scenario scene;
    scene.map.width=scene.map.height=40;
    scene.map.tiles.resize(40*40);
    scene.playerSlotCount=1;
    scene.nextUnitId=1;
    scene.players[0].active=scene.players[0].human=true;
    swgb::Game game(assets);
    std::string error;
    for (int i=0;i<8;++i) for (const auto &line:aircraft) for (int role:{83,13}) {
        const int civ=i+1;
        for (auto &tile:scene.map.tiles) tile.terrain=role==13 ? 22 : 0;
        scene.civilizations[0]=scene.players[0].civilization=civ;
        check(game.initScenario(scene,&error),error.c_str());
        for (int resource=0;resource<4;++resource) game.setResourceForTesting(1,resource,100);
        const auto repairer=game.spawnObjectForTesting(civ,role,1,12.f,16.f);
        const auto target=game.spawnObjectForTesting(civ,line[i],1,13.f,16.f);
        if (role==83 && &line==&aircraft[2]) {
            const auto worker=game.spawnObjectForTesting(civ,83,1,13.f,17.f);
            check(game.garrisonForTesting(worker,target),"Order a worker to board the air transport");
            for (int tick=0;tick<80 && !game.garrisonedCount(target);++tick) game.update(.075f,{});
            check(game.garrisonedCount(target)==1,"The air transport is occupied during repair");
        }
        check(game.damageObjectForTesting(target,20),"Damage the stock aircraft");
        const bool mechanical=civ!=2 || &line==&aircraft[2];
        check(game.issueRepairForTesting(repairer,target)==mechanical,
              "The stock worker and Trawler repair eligible aircraft");
        if (!mechanical) continue;
        const float initialHealth=game.objectHitPoints(target);
        game.update(.125f,{});
        const float first=game.objectHitPoints(target);
        check(first>initialHealth,"Complete the first repair pulse with the aircraft stationary");
        check(game.moveObjectForTesting(target,13.125f,16.f),"Shift the aircraft without leaving repair range");
        game.update(.125f,{});
        check(game.objectHitPoints(target)==first && game.repairTargetForTesting(repairer)==target,
              "Aircraft movement pauses the repair pulse and preserves its order");
        game.update(.125f,{});
        const float resumed=game.objectHitPoints(target);
        check(resumed>first,"Repair resumes on the first update with a stationary aircraft");
        const auto servicePoint=game.objectPosition(repairer);
        check(game.moveObjectForTesting(target,14.625f,16.f),"Move the aircraft near the edge of ongoing repair reach");
        game.update(.125f,{});
        check(game.objectHitPoints(target)==resumed,"A larger in-range reposition also skips repair");
        game.update(.125f,{});
        check(game.objectHitPoints(target)>resumed && game.objectPosition(repairer)==servicePoint,
              "After the aircraft settles within active reach, repairs resume from the same spot");
        const float parked=game.objectHitPoints(target);
        check(game.moveObjectForTesting(target,20.f,16.f),"Move the aircraft outside repair reach");
        game.update(.125f,{});
        check(game.objectHitPoints(target)==parked && game.repairTargetForTesting(repairer)==target,
              "A distant aircraft stops receiving repairs while the order stays active");
        for (int tick=0;tick<240 && game.objectHitPoints(target)==parked;++tick) game.update(.125f,{});
        check(game.objectHitPoints(target)>parked && game.objectPosition(repairer)[0]>servicePoint[0]+4.f,
              "The assigned repair unit approaches and resumes repair at the new location");
    }
    std::puts("PASS: stock aircraft repair admission, movement interruptions and resumption across eight civilizations");
}

static void supportTaskReferenceChecks(swgb::Assets &assets) {
    workerRepairAdmissionChecks(assets);
    aircraftRepairChecks(assets);
    for (int owner:{1,2}) {
        swgb::Game duel(assets);
        swgb::Scenario scene;
        scene.map.width=scene.map.height=24;
        scene.map.tiles.resize(24*24);
        scene.nextUnitId=1;
        scene.playerSlotCount=2;
        for (int i=0;i<2;++i) {
            scene.players[i].active=scene.players[i].human=true;
            scene.civilizations[i]=scene.players[i].civilization=1;
        }
        std::string error;
        check(duel.initScenario(scene,&error),error.c_str());
        const auto cannon=duel.spawnObjectForTesting(1,986,owner,12,12);
        const auto worker=duel.spawnObjectForTesting(1,83,owner,11,12);
        duel.setResourceForTesting(owner,1,100);
        duel.setResourceForTesting(owner,3,0);
        check(duel.damageObjectForTesting(cannon,60) && duel.issueRepairForTesting(worker,cannon),
              "A worker approaches a damaged cannon without nova");
        const auto prior=duel.statusMessageForTesting();
        int alerts=0;
        duel.setInterfaceSoundPlayer([&](int sound){ if (sound==50303) ++alerts; });
        for (int i=0;i<40 && duel.repairTargetForTesting(worker);++i) duel.update(.075f,{});
        check(!duel.repairTargetForTesting(worker),"An unfunded cannon repair ends for either owner");
        const auto &message=assets.localizedString(3018);
        const std::string local=message.empty() ? "NOT ENOUGH RESOURCES TO REPAIR" : message;
        check(duel.statusMessageForTesting()==(owner==1 ? local : prior) && alerts==(owner==1 ? 1 : 0),
              "Only the repairing player receives the localized shortage message and sound");
    }
    {
        swgb::Scenario scene;
        scene.map.width=scene.map.height=24;
        scene.map.tiles.resize(24*24);
        scene.nextUnitId=1;
        scene.playerSlotCount=1;
        scene.players[0].active=scene.players[0].human=true;
        scene.civilizations[0]=scene.players[0].civilization=1;
        for (const int id : {70,500,169,468,309,1001}) {
            scene.civilizations[0]=scene.players[0].civilization=id==1001?2:1;
            swgb::Game game(assets); std::string error;
            check(game.initScenario(scene,&error),error.c_str());
            const auto target=game.spawnObjectForTesting(id==309?5:scene.civilizations[0],id,1,12,12);
            const auto first=game.spawnObjectForTesting(1,83,1,11,12);
            const auto second=game.spawnObjectForTesting(1,222,1,13,12);
            for (int res=0;res<4;++res) game.setResourceForTesting(1,res,100);
            check(game.damageObjectForTesting(target,20) && game.issueRepairForTesting(first,target),"Start one repairer");
            const float hp=game.objectHitPoints(target);
            game.update(.125f,{});
            const float step=id==70 || id==1001 ? 1.5f : .375f;
            check(std::abs(game.objectHitPoints(target)-hp-step)<.001f,"Mobile repairs use a quarter of the building work rate");
            check(game.issueRepairForTesting(second,target),"Start a second repairer");
            game.update(.125f,{});
            const float together=game.objectHitPoints(target);
            game.update(.125f,{});
            check(std::abs(game.objectHitPoints(target)-together-3.f*step)<.001f,"Two working repairers each receive half an extra work rate");
            check(game.stopUnitForTesting(second),"Interrupt one repairer");
            const float before=game.objectHitPoints(target);
            game.update(.125f,{});
            check(std::abs(game.objectHitPoints(target)-before-step)<.001f,"An interrupted repairer ceases helping the other worker");
            for (int res=0;res<4;++res) game.setResourceForTesting(1,res,.0001f);
            const float waterCharge=1.5f*25.f/1600.f;
            if (id==1001) game.setResourceForTesting(1,1,1.5f*waterCharge);
            const float starved=game.objectHitPoints(target);
            game.update(.125f,{});
            if (id==309) {
                check(std::abs(game.objectHitPoints(target)-starved-step)<.001f && game.resource(1,1)==.0001f,
                      "The worker can restore droid infantry with an empty resource bank");
            } else if (id==1001) {
                check(game.objectHitPoints(target)==starved && std::abs(game.resource(1,1)-.5f*waterCharge)<.000001f && !game.repairTargetForTesting(first),
                      "Underwater prefabs debit the building installment before the second charge fails");
            } else {
                check(game.objectHitPoints(target)==starved && game.resource(1,1)==.0001f &&
                      !game.repairTargetForTesting(first),"Unaffordable repair work releases the order and preserves the resource balance");
            }
        }
    }
    swgb::Game game(assets);std::string error;
    check(game.init(7,96,&error,1,1),error.c_str());
    const auto worker=game.spawnObjectForTesting(1,83,1,27.f,40.5f);
    const auto building=game.spawnObjectForTesting(1,70,1,28.5f,40.5f);
    check(game.setBuildingFrozenForTesting(building,true) && game.objectFrozenForTesting(building) &&
          game.objectPendingSleepForTesting(building) && game.objectUpdateListForTesting(building)==0,
          "Explicit building freeze requests deferred sleep");
    check(game.setBuildingFrozenForTesting(building,true) && game.objectPendingSleepForTesting(building),
          "Repeated freeze preserves its pending transition");
    game.update(.1f,{});
    check(game.objectUpdateListForTesting(building)==1 && game.objectFrozenForTesting(building),
          "Frozen building commits migration and remains asleep");
    check(game.damageObjectForTesting(building,1) && !game.objectFrozenForTesting(building) &&
          game.objectUpdateListForTesting(building)==0,"Nonlethal building damage thaws before applying damage");
    game.setBuildingFrozenForTesting(building,true);
    check(game.issueRepairForTesting(worker,building) && !game.objectFrozenForTesting(building) &&
          !game.objectPendingSleepForTesting(building),"Repair acquisition cancels pending frozen migration");
    game.stopUnitForTesting(worker);
    game.setBuildingFrozenForTesting(building,true);game.update(.1f,{});
    check(game.issueRepairForTesting(worker,building) && game.objectUpdateListForTesting(building)==0 &&
          !game.objectFrozenForTesting(building),"Repair acquisition wakes an already migrated frozen building");
    game.stopUnitForTesting(worker);
    game.setBuildingFrozenForTesting(building,true);
    check(game.transferObjectForTesting(building,0) && game.objectFrozenForTesting(building) &&
          game.transferObjectForTesting(building,1),"Frozen membership survives owner transfer");
    check(game.setBuildingFrozenForTesting(building,false) && game.objectUpdateListForTesting(building)==0,
          "Explicit thaw restores primary membership after transferred pending sleep");
    check(game.damageObjectForTesting(building,20) && game.issueRepairForTesting(worker,building),
          "Accept repair reference fixture");
    check(game.objectTaskReferencesForTesting(building)==1,"Repair parent acquires its building target");
    check(!game.issueRepairForTesting(worker,worker) && game.objectTaskReferencesForTesting(building)==1,
          "Rejected repair preserves the current parent reference");
    check(game.issueRepairForTesting(worker,building) && game.objectTaskReferencesForTesting(building)==1,
          "Replacing repair on the same target does not accumulate references");
    check(game.stopUnitForTesting(worker) && game.objectTaskReferencesForTesting(building)==0,
          "Stop releases repair target");
    check(game.issueRepairForTesting(worker,building),"Restart repair before worker removal");
    check(game.damageObjectForTesting(worker,100000) && game.objectTaskReferencesForTesting(building)==0,
          "Worker death releases repair references");

    const auto medic=game.spawnObjectForTesting(1,939,1,45.f,40.5f);
    const auto patient=game.spawnObjectForTesting(1,307,1,45.5f,40.5f);
    check(game.damageObjectForTesting(patient,10) && game.issueHealForTesting(medic,patient),
          "Accept heal reference fixture");
    check(game.objectTaskReferencesForTesting(patient)==1,"Heal parent acquires patient");
    check(!game.issueHealForTesting(medic,building) && game.objectTaskReferencesForTesting(patient)==1,
          "Rejected healing leaves current target ownership intact");
    check(game.stopUnitForTesting(medic) && game.objectTaskReferencesForTesting(patient)==0,
          "Stop releases healer target");
    check(game.issueHealForTesting(medic,patient),"Restart healing");
    for(int tick=0;tick<80;++tick)game.update(.1f,{});
    check(game.objectHitPoints(patient)==game.objectMaxHitPoints(patient) &&
          game.objectTaskReferencesForTesting(patient)==0,"Healing completion releases target on the next controller update");

    const auto builder=game.spawnObjectForTesting(1,83,1,60.f,60.f);
    const auto foundation=game.spawnFoundationForTesting(1,70,1,62.f,60.f,{builder});
    check(foundation && game.objectTaskReferencesForTesting(foundation)==1,
          "Successful builder assignment acquires foundation");
    check(game.stopUnitForTesting(builder) && game.objectTaskReferencesForTesting(foundation)==0,
          "Stopping construction releases foundation reference");
    const auto finisher=game.spawnObjectForTesting(1,83,1,70.f,60.f);
    const auto finished=game.spawnFoundationForTesting(1,70,1,72.f,60.f,{finisher});
    check(finished && game.objectTaskReferencesForTesting(finished)==1 &&
          game.completeFoundationForTesting(finished),"Finish a referenced foundation");
    game.update(.1f,{});
    check(game.objectTaskReferencesForTesting(finished)==1,
          "The finishing worker holds the foundation until its next update");
    game.update(.1f,{});
    check(game.objectTaskReferencesForTesting(finished)==0,
          "Building completion releases the builder's original primary slot");
    const auto orphan=game.spawnObjectForTesting(1,83,1,60.f,70.f);
    const auto destroyed=game.spawnFoundationForTesting(1,70,1,62.f,70.f,{orphan});
    check(destroyed && game.objectTaskReferencesForTesting(destroyed)==1 &&
          game.damageObjectForTesting(destroyed,100000),"Destroy a referenced foundation");
    game.update(.1f,{});
    check(!game.objectActive(destroyed) && game.objectTaskReferencesForTesting(destroyed)==1,
          "The builder retains its assigned foundation across its death turn");
    game.update(.1f,{});
    check(game.objectTaskReferencesForTesting(destroyed)==0,
          "Invalid construction target cancels builder action and releases its reference");
    const auto wall=game.spawnFoundationForTesting(1,72,1,80.f,60.f,{});
    check(wall && game.completeFoundationForTesting(wall),"Complete original light wall");
    game.update(.1f,{});
    check(game.objectFrozenForTesting(wall) && game.objectUpdateListForTesting(wall)==1,
          "Owned light-wall completion enters frozen sleeping membership");
    check(!game.objectFrozenForTesting(finished),"Ordinary completed buildings do not inherit the light-wall freeze rule");
    check(game.damageObjectForTesting(wall,1) && !game.objectFrozenForTesting(wall),
          "Damage thaws naturally frozen light wall");
    const auto center=game.spawnObjectForTesting(1,109,1,12.f,60.f);
    game.setResourceForTesting(1,0,1000.f);
    check(game.queueUnitForTesting(center,83),"Queue production before explicit freeze");
    const float remaining=game.productionRemainingForTesting(center);
    game.setBuildingFrozenForTesting(center,true);game.update(1.f,{});
    check(game.productionRemainingForTesting(center)==remaining,
          "Frozen building skips production even though native production uses a separate phase");
    game.setBuildingFrozenForTesting(center,false);game.update(1.f,{});
    check(game.productionRemainingForTesting(center)<remaining,"Explicit thaw resumes production");
    const auto passenger=game.spawnObjectForTesting(1,83,1,12.f,64.f);
    game.setBuildingFrozenForTesting(center,true);
    check(game.garrisonForTesting(passenger,center) && game.objectTaskReferencesForTesting(center)==1 &&
          !game.objectFrozenForTesting(center),"Accepted garrison acquires and thaws its container");
    check(!game.garrisonForTesting(passenger,wall) && game.objectTaskReferencesForTesting(center)==1,
          "Rejected garrison preserves the existing container reference");
    game.stopUnitForTesting(passenger);
    check(game.objectTaskReferencesForTesting(center)==0,"Stop releases pending garrison reference");
    check(game.garrisonForTesting(passenger,center),"Restart accepted boarding");
    for(int tick=0;tick<200 && game.garrisonContainerForTesting(passenger)<0;++tick)game.update(.1f,{});
    check(game.garrisonContainerForTesting(passenger)==int32_t(center) &&
          game.objectTaskReferencesForTesting(center)==0,
          "Boarding completes garrison action; containment is not a task reference");
    const auto latePassenger=game.spawnObjectForTesting(1,83,1,12.f,68.f);
    check(game.garrisonForTesting(latePassenger,center),"Acquire container before destruction");
    game.damageObjectForTesting(center,100000);game.update(.1f,{});
    check(game.objectTaskReferencesForTesting(center)==0,"Destroyed container releases pending garrison action target");
    std::puts("PASS: repair, heal and build primary references, rejection, replacement, death and completion");
}
