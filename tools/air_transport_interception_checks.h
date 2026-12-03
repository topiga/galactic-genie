// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

static void airTransportInterceptionChecks(swgb::Assets &assets) {
    constexpr int fighters[]{773,775,779,777,158,781,1525,1526};
    constexpr int transports[]{1036,1040,1046,1042,1038,1044,1521,1522};
    swgb::Scenario scene;
    scene.map.width=scene.map.height=48;
    scene.map.tiles.resize(48*48);
    scene.nextUnitId=1;
    scene.playerSlotCount=2;
    swgb::Game game(assets);
    game.setClassicHud(true);
    game.setKeyboardMouseControls(true);
    std::string error;
    for (int i=0;i<8;++i) for (bool automatic:{false,true}) for (bool escort:{false,true}) {
        const int civ=i+1;
        for (auto &player:scene.players) {
            player.active=player.human=true;
            player.civilization=civ;
            player.diplomacy.fill(3);
        }
        scene.players[0].diplomacy[1]=scene.players[1].diplomacy[2]=0;
        scene.civilizations.fill(civ);
        check(game.initScenario(scene,&error),error.c_str());
        const auto fighter=game.spawnObjectForTesting(civ,fighters[i],1,16.f,18.f);
        const auto transport=game.spawnObjectForTesting(civ,transports[i],2,21.5f,18.f);
        const auto passenger=game.spawnObjectForTesting(civ,83,2,21.5f,19.f);
        check(game.garrisonForTesting(passenger,transport),"Order the worker to board the air transport");
        game.setAttackModeForTesting(fighter,3);
        for (int tick=0;tick<120 && game.garrisonContainerForTesting(passenger)<0;++tick) game.update(.075f,{});
        check(game.garrisonContainerForTesting(passenger)==int(transport),"The air transport takes its worker aboard");
        check(game.targetVisibleForTesting(1,transport) && !game.objectVisibleForTesting(passenger),
              "Normal fighter sight sees the loaded transport and hides its passenger");
        const auto originalPoint=game.objectPosition(transport);
        game.setAttackModeForTesting(fighter,0);
        if (automatic) {
            for (int tick=0;tick<150 && !game.attackTargetForTesting(fighter);++tick) game.update(.075f,{});
        } else {
            check(game.selectObjectForTesting(fighter) && game.lookAtObject(transport),
                  "Select the fighter and locate the visible transport");
            swgb::InputState click;
            check(game.objectScreenPosition(transport,960,544,click.pointerX,click.pointerY),
                  "Locate the transport for a normal attack order");
            click.commandPressed=true;
            game.update(0,click);
        }
        check(game.attackTargetForTesting(fighter)==transport,"The fighter starts intercepting the transport");
        check(game.issuePointMoveForTesting(transport,11.f,18.f),"Order the transport to fly past the interceptor");
        uint32_t other=0;
        if (escort) {
            other=game.spawnObjectForTesting(civ,fighters[i],2,13.f,21.f);
            game.setAttackModeForTesting(other,3);
        }
        for (int tick=0;tick<900 && game.objectActive(transport);++tick) game.update(.075f,{});
        check(game.projectilesLaunchedForTesting()>0 && !game.objectActive(transport) &&
              game.objectPosition(transport)[0]<originalPoint[0]-5.f,
              "The fighter shoots down the occupied air transport through ordinary weapons fire");
        for (int tick=0;tick<8 && (game.objectActive(passenger) || game.attackTargetForTesting(fighter)==transport);++tick) game.update(.075f,{});
        check(!game.objectActive(passenger) && game.garrisonContainerForTesting(passenger)<0,
              "The boarded worker dies in the crash without entering target selection");
        if (escort) {
            check(game.attackTargetForTesting(fighter)==other,
                  "A visible eligible escort replaces the shot-down transport");
        } else {
            check(game.attackTargetForTesting(fighter)==0 &&
                  game.pointMovementDestinationForTesting(fighter)==originalPoint,
                  "Without an eligible replacement, the fighter flies toward the original attack point");
            const auto turn=game.objectPosition(fighter);
            for (int tick=0;tick<15;++tick) game.update(.075f,{});
            check(game.objectPosition(fighter)[0]>turn[0]+1.f,
                  "The fighter's newly installed point order resumes movement toward the attack point");
        }
    }
    std::puts("PASS: stock fighter interception of moving occupied transports across eight civilizations");
}
