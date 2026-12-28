// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

// Exercise each mobile creatable in isolation, including scenario-only units
// and worker variants. This does not imply that every entry is trainable.
static void mobileRosterChecks(swgb::Assets &assets) {
    for(int civ=1;civ<=8;++civ) {
        int tested=0,carcasses=0,interruptions=0,armedDeaths=0;
        for(const auto &unit:assets.dat().civs.at(civ).units) {
            if(!unit.exists || unit.type!=swgb::dat::UT_Creatable || unit.speed<=0 ||
               (unit.civilization && unit.civilization!=civ)) continue;
            swgb::Game game(assets);
            std::string err;
            if(!game.init(7,96,&err,civ,3)) throw std::runtime_error(err);
            game.setLocalPlayerForTesting(1);
            // Stock ship and fishing boat movement restrictions require water.
            const bool water=unit.terrainRestriction==3 || unit.terrainRestriction==13;
            for(int y=15;y<26;++y) for(int x=40;x<60;++x)
                game.setTerrainForTesting(x,y,water?1:0);
            const auto id=game.spawnObjectForTesting(civ,unit.id,1,44.5f,20.5f);
            const auto require=[&](bool ok,const char *stage) {
                if(!ok) throw std::runtime_error("Roster civ "+std::to_string(civ)+
                    ", unit "+std::to_string(unit.id)+" failed at "+stage);
            };
            const auto step=[&](int count) {
                for(int i=0;i<count;++i) game.update(1.f/30,{});
            };
            require(id && game.objectActive(id),"spawn");
            step(1);
            const auto start=game.objectPosition(id);
            require(game.issuePointMoveForTesting(id,54.5f,20.5f),"move");
            step(30);
            const auto mid=game.objectPosition(id);
            require(mid[0]>start[0],"advance");
            require(game.stopUnitForTesting(id),"stop");
            step(15);
            require(game.objectPosition(id)==mid,"stay stopped");
            require(game.issuePointMoveForTesting(id,54.5f,20.5f),"resume");
            step(20);
            require(game.objectPosition(id)[0]>mid[0],"advance again");
            // Check cancellation immediately, before automatic acquisition
            // can pick up a new target. Pursuit may hold a second reference.
            uint32_t firstVictim=0;
            float y=18.5f;
            for(int target:{83,32,13}) { // worker, aircraft, fishing boat
                const auto victim=game.spawnObjectForTesting(1,target,2,52.5f,y);
                y+=2;
                require(victim && game.objectActive(victim),"target spawn");
                if(!game.canAttackTargetForTesting(id,victim)) continue;
                if(!firstVictim) firstVictim=victim;
                const int refs=game.objectTaskReferencesForTesting(victim);
                require(game.issueAttackForTesting(id,victim) &&
                        game.attackTargetForTesting(id)==victim &&
                        game.objectTaskReferencesForTesting(victim)>refs,"attack");
                require(game.stopUnitForTesting(id) && !game.attackTargetForTesting(id) &&
                        !game.attackShotPendingForTesting(id) &&
                        game.objectTaskReferencesForTesting(victim)==refs,"cancel attack");
                ++interruptions;
            }
            if(firstVictim) {
                // Let the action start so death can interrupt a pending release.
                const auto pos=game.objectPosition(id);
                require(game.moveObjectForTesting(firstVictim,pos[0]+3,pos[1]),"position victim");
                require(game.issueAttackForTesting(id,firstVictim),"restart attack");
                step(1);
            }
            const bool armed=game.attackShotPendingForTesting(id);
            require(game.damageObjectForTesting(id,1e6f),"lethal damage");
            step(1);
            if(armed || !game.objectActive(id)) {
                require(!game.objectActive(id),"pending shot survived lethal damage");
                if(armed) ++armedDeaths;
                require(!game.attackShotPendingForTesting(id) &&
                        !game.attackTargetForTesting(id),"attack retained after death");
            }
            step(59);
            if(unit.cls==1) {
                // Slaughtered livestock keep the ID as a decaying food source.
                const float food=game.objectResourceAmount(id);
                require(game.objectActive(id) && game.objectHitPoints(id)<=0 && food>0,"carcass");
                step(30);
                require(game.objectResourceAmount(id)<food,"decay");
                ++carcasses;
            } else require(!game.objectActive(id),"death");
            ++tested;
        }
        check(tested>0 && interruptions>0 && armedDeaths>0,"No mobile actors or attack orders tested");
        std::printf("PASS: civ %d, %d mobile entries, %d carcasses, %d attack cancellations, %d pending shots interrupted by death\n",
                    civ,tested,carcasses,interruptions,armedDeaths);
    }
}
