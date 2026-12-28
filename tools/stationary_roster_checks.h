// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

// Positive-HP buildings and immobile creatables include scenario props.
// Test each authored prototype in isolation, without claiming trainability.
static void stationaryRosterChecks(swgb::Assets &assets) {
    swgb::Scenario scene;
    scene.map.width=scene.map.height=40;
    scene.map.tiles.resize(1600);
    scene.nextUnitId=1;
    scene.enabledPlayerCount=scene.playerSlotCount=2;
    scene.players[0].diplomacy[2]=3;
    scene.players[1].diplomacy[1]=3;
    scene.players[1].civilization=scene.civilizations[1]=3;
    for(int i=0;i<2;++i) scene.players[i].active=scene.players[i].human=true;
    for(int civ=1;civ<=8;++civ) {
        scene.players[0].civilization=scene.civilizations[0]=civ;
        int buildings=0,stationary=0,rallies=0,evacuations=0,attacks=0;
        for(const auto &unit:assets.dat().civs.at(civ).units) {
            if(!unit.exists || unit.hitPoints<=0 || (unit.civilization && unit.civilization!=civ)) continue;
            const bool building=unit.type==swgb::dat::UT_Building;
            if(!building && (unit.type!=swgb::dat::UT_Creatable || unit.speed>0)) continue;
            const auto require=[&](bool ok,const char *stage) {
                if(!ok) throw std::runtime_error("Stationary roster civ "+std::to_string(civ)+
                    ", unit "+std::to_string(unit.id)+" failed at "+stage);
            };
            swgb::Game game(assets);
            std::string err;
            if(!game.initScenario(scene,&err)) throw std::runtime_error(err);
            const auto step=[&](int count) {
                for(int i=0;i<count;++i) game.update(.075f,{});
            };
            const auto host=game.spawnObjectForTesting(civ,unit.id,1,20,20);
            step(1);
            require(host && game.objectActive(host),"spawn");
            if(game.setGatherPointForTesting(host,10,20)) {
                require(game.gatherPointActiveForTesting(host),"rally");
                ++rallies;
            }
            uint32_t boarded=0;
            if(unit.garrisonCapacity) {
                const auto worker=game.spawnObjectForTesting(civ,83,1,25.5f,20.5f);
                const auto refs=game.objectTaskReferencesForTesting(host);
                if(game.garrisonForTesting(worker,host)) {
                    step(2);
                    require(game.stopUnitForTesting(worker) &&
                            game.objectTaskReferencesForTesting(host)==refs,"interrupt boarding");
                    require(game.garrisonForTesting(worker,host),"resume boarding");
                    for(int i=0;i<140 && game.garrisonContainerForTesting(worker)<0;++i) step(1);
                    require(game.garrisonContainerForTesting(worker)==int(host),"board");
                    boarded=worker;
                }
            }
            for(int target:{83,32,13}) {
                const auto victim=game.spawnObjectForTesting(1,target,2,24.5f,20.5f);
                require(victim && game.objectActive(victim),"target spawn");
                if(!game.canAttackTargetForTesting(host,victim)) continue;
                const int refs=game.objectTaskReferencesForTesting(victim);
                require(game.issueAttackForTesting(host,victim) &&
                        game.attackTargetForTesting(host)==victim,"attack");
                // Static defenses do not share the mobile Stop command.
                const auto replacement=game.spawnObjectForTesting(1,target,2,20.5f,24.5f);
                require(game.issueAttackForTesting(host,replacement) &&
                        game.attackTargetForTesting(host)==replacement &&
                        game.objectTaskReferencesForTesting(victim)==refs,"retarget attack");
                ++attacks;
            }
            require(game.damageObjectForTesting(host,1e6f),"lethal damage");
            step(60);
            require(!game.objectActive(host) && !game.attackTargetForTesting(host) &&
                    !game.attackShotPendingForTesting(host),"death");
            require(!game.setGatherPointForTesting(host,12,20),"dead rally");
            if(boarded) {
                require(game.objectActive(boarded) && game.garrisonContainerForTesting(boarded)<0,
                        "evacuate worker to open terrain");
                ++evacuations;
            }
            if(building) ++buildings;
            else ++stationary;
        }
        check(buildings && stationary && rallies && evacuations && attacks,"Empty stationary test category");
        std::printf("PASS: civ %d, %d buildings, %d stationary creatables, %d rallies, %d evacuations, %d attack replacements\n",
                    civ,buildings,stationary,rallies,evacuations,attacks);
    }
}
