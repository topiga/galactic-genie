// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

// Exercise both command interruption and carrier death for every mobile
// passenger prototype. Eligibility comes from the installed task table.
static void transportRosterChecks(swgb::Assets &assets) {
    constexpr int aircraft[]={1036,1040,1046,1042,1038,1044,1521,1522};
    constexpr int ships[]={838,839,841,840,191,842,1513,1515};
    swgb::Scenario scene;
    scene.map.width=scene.map.height=40;
    scene.map.tiles.resize(1600);
    scene.nextUnitId=1;
    scene.enabledPlayerCount=scene.playerSlotCount=1;
    scene.players[0].active=scene.players[0].human=true;
    const auto &data=assets.dat();
    for(int civ=1;civ<=8;++civ) for(bool naval:{false,true}) {
        scene.players[0].civilization=scene.civilizations[0]=civ;
        const auto &units=data.civs.at(civ).units;
        const int carrierId=naval?ships[civ-1]:aircraft[civ-1];
        const auto &carrier=units.at(carrierId);
        int accepted=0,rejected=0;
        for(const auto &unit:units) {
            if(!unit.exists || unit.type!=swgb::dat::UT_Creatable || unit.speed<=0 ||
               (unit.civilization && unit.civilization!=civ)) continue;
            const auto &tasks=data.unitHeaders.at(unit.id).tasks;
            const bool eligible=std::any_of(tasks.begin(),tasks.end(),[&](const auto &task){
                return task.actionType==3 && task.classId==carrier.cls;
            });
            const auto require=[&](bool ok,const char *stage) {
                if(!ok) throw std::runtime_error("Transport roster civ "+std::to_string(civ)+
                    ", carrier "+std::to_string(carrierId)+", passenger "+std::to_string(unit.id)+
                    " failed at "+stage);
            };
            for(bool destroyOnApproach:{true,false}) {
                swgb::Game game(assets);
                std::string err;
                if(!game.initScenario(scene,&err)) throw std::runtime_error(err);
                if(naval) for(int y=8;y<32;++y) for(int x=20;x<32;++x)
                    game.setTerrainForTesting(x,y,22);
                const auto host=game.spawnObjectForTesting(civ,carrierId,1,naval?20.5f:20.f,20.5f);
                const auto rider=game.spawnObjectForTesting(civ,unit.id,1,14.5f,20.5f);
                require(host && rider,"spawn");
                const auto step=[&](int count) {
                    for(int i=0;i<count;++i) game.update(.075f,{});
                };
                require(game.garrisonForTesting(rider,host)==eligible,"task admission");
                if(!eligible) {
                    require(!game.objectTaskReferencesForTesting(host),"rejected target retained");
                    ++rejected;
                    break;
                }
                if(destroyOnApproach) {
                    step(1);
                    require(game.garrisonContainerForTesting(rider)<0 &&
                            game.damageObjectForTesting(host,1e6f),"intercept before boarding");
                    step(6);
                    require(!game.objectActive(host) && !game.objectTaskReferencesForTesting(host) &&
                            game.objectActive(rider) && game.garrisonContainerForTesting(rider)<0,
                            "release lost carrier");
                    const auto stopped=game.objectPosition(rider);
                    step(10);
                    require(game.objectPosition(rider)==stopped,"chasing lost carrier");
                    continue;
                }
                step(2);
                require(game.stopUnitForTesting(rider) && !game.objectTaskReferencesForTesting(host),
                        "interrupt boarding");
                for(int trip=0;trip<2;++trip) {
                    require(game.garrisonForTesting(rider,host),"resume boarding");
                    for(int i=0;i<320 && game.garrisonContainerForTesting(rider)<0;++i) step(1);
                    require(game.garrisonContainerForTesting(rider)==int(host),"board");
                    if(!trip) require(game.ejectGarrisonedUnitForTesting(host,rider) &&
                                     game.garrisonContainerForTesting(rider)<0,"disembark");
                }
                require(game.damageObjectForTesting(host,1e6f),"intercept after boarding");
                step(60);
                require(!game.objectActive(host) && !game.objectActive(rider) &&
                        game.garrisonContainerForTesting(rider)<0,"loaded carrier loss");
                ++accepted;
            }
        }
        check(accepted && rejected,"Empty transport roster category");
        std::printf("PASS: civ %d %s, %d boarding cycles, %d refused passengers\n",
                    civ,naval?"ship":"air",accepted,rejected);
    }
}
