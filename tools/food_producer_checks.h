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
    }
    std::puts("PASS: farm and seafood reserves feed the original on-hand stock across eight civilizations");
}
