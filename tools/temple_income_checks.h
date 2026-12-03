// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

static void templeIncomeChecks(swgb::Assets &assets) {
    for (int civilization=1; civilization<=8; ++civilization) {
        swgb::Scenario scene;
        scene.map.width=scene.map.height=24;
        scene.map.tiles.resize(24*24);
        scene.playerSlotCount=1;
        scene.civilizations.fill(civilization);
        scene.players[0].active=scene.players[0].human=true;
        scene.players[0].civilization=civilization;
        scene.nextUnitId=20;
        swgb::ScenarioUnit temple;
        temple.spawnId=12; temple.unitId=104; temple.player=1;
        temple.x=temple.y=12.5f; temple.state=2;
        auto relic=temple;
        relic.player=0; relic.unitId=285; relic.garrisonedInId=12; relic.spawnId=13;
        scene.units={relic,temple};
        relic.spawnId=14; scene.units.push_back(relic);
        swgb::Game game(assets);std::string error;
        check(game.initScenario(scene,&error),error.c_str());
        // Exact float payments returned by 555418 with two holocrons at 1 s, then one at 3 s.
        const bool fast=civilization==4 || civilization==7;
        const float first=fast ? 2.f : std::nextafter(1.5f,2.f);
        const float total=first+(fast ? std::nextafter(3.f,4.f) : 2.25f);
        check(game.garrisonedCount(12)==2 && game.resource(1,7)==2,"Stored holocrons count even when loaded before their temple");
        game.update(.999f,{});
        check(game.resource(1,3)==0 && game.resource(1,100)==0,"A Jedi Temple pays only on whole world seconds");
        game.update(.001f,{});
        check(game.resource(1,3)==first && game.resource(1,100)==first,"Both holocrons pay the civilization's Nova rate");
        check(game.ejectGarrisonedUnitForTesting(12,13) && game.resource(1,7)==1,"Taking out a holocron reduces the owner's stored total");
        game.update(3.125f,{});
        check(game.resource(1,3)==total && game.resource(1,100)==total,"The remaining holocron earns every elapsed whole second");
        check(game.ejectGarrisonedUnitForTesting(12,14) && game.resource(1,7)==0,"Emptying a temple releases its last holocron");
        game.update(2.f,{});
        check(game.resource(1,3)==total && game.resource(1,100)==total,"Ejected holocrons stop earning Nova");
    }
}
