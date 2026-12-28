// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

static void supportRosterChecks(swgb::Assets &assets) {
    constexpr int medics[]{939,941,945,943,167,947,996,1005};
    swgb::Scenario scene;
    scene.map.width=scene.map.height=40;
    scene.map.tiles.resize(1600);
    scene.nextUnitId=1;
    scene.enabledPlayerCount=scene.playerSlotCount=1;
    scene.players[0].active=scene.players[0].human=true;
    const auto &data=assets.dat();
    for(int civ=1;civ<=8;++civ) {
        scene.players[0].civilization=scene.civilizations[0]=civ;
        int healed=0,repaired=0;
        for(const auto &unit:data.civs.at(civ).units) {
            if(!unit.exists || unit.type!=swgb::dat::UT_Creatable || unit.speed<=0 ||
               (unit.civilization && unit.civilization!=civ)) continue;
            const auto require=[&](bool ok,const char *stage) {
                if(!ok) throw std::runtime_error("Support roster civ "+std::to_string(civ)+
                    ", patient "+std::to_string(unit.id)+" failed at "+stage);
            };
            // Worker and fishing boat variants inherit their appearance from
            // the faction, even where the generic prototype trait differs.
            const bool organic=unit.cls==58 || unit.cls==14 ?
                (civ==2 || civ==6 || civ==8) : (unit.trait & 0x20)!=0;
            for(bool losePatient:{false,true}) {
                swgb::Game game(assets);
                std::string err;
                if(!game.initScenario(scene,&err)) throw std::runtime_error(err);
                for(int i=0;i<4;++i) game.setResourceForTesting(1,i,1000);
                const auto medic=game.spawnObjectForTesting(civ,medics[civ-1],1,16,20);
                const auto worker=game.spawnObjectForTesting(civ,83,1,24,20);
                const auto patient=game.spawnObjectForTesting(civ,unit.id,1,20,20);
                require(medic && worker && patient,"spawn");
                const auto heal=[&]{return game.issueHealForTesting(medic,patient);};
                const auto repair=[&]{return game.issueRepairForTesting(worker,patient);};
                const auto refs=[&]{return game.objectTaskReferencesForTesting(patient);};
                require(!heal() && !repair() && !refs(),"healthy target");
                require(game.damageObjectForTesting(patient,game.objectHitPoints(patient)*.5f),"damage");
                const float start=game.objectHitPoints(patient);
                const auto provider=organic?medic:worker;
                require(heal()==organic && repair()!=organic && refs()==1,"support admission");
                game.update(.075f,{});
                require(game.stopUnitForTesting(provider) && !refs(),"stop");
                require((organic?heal():repair()) && refs()==1,"reissue");
                if(!losePatient) {
                    require(game.damageObjectForTesting(provider,1e6f) && !refs(),"provider death");
                    continue;
                }
                for(int i=0;i<180 && game.objectHitPoints(patient)<=start;++i) game.update(.075f,{});
                require(game.objectHitPoints(patient)>start,"restore health");
                require(game.damageObjectForTesting(patient,1e6f),"patient death");
                // Slaughtered livestock keep the same ID as a food source.
                for(int i=0;i<(unit.cls==1?60:10);++i) game.update(.075f,{});
                require(game.objectActive(patient)==(unit.cls==1) && game.objectActive(provider) &&
                        !refs() && !heal() && !repair(),
                        "release patient");
            }
            if(organic) ++healed;
            else ++repaired;
        }
        check(healed && repaired,"Empty support roster category");
        std::printf("PASS: civ %d, %d medic patients, %d worker repairs\n",civ,healed,repaired);
    }
}
