// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

static void navalCombatChecks(swgb::Assets &assets) {
    swgb::Scenario scene;
    scene.map.width=scene.map.height=48;
    scene.map.tiles.resize(48*48);
    for (auto &tile:scene.map.tiles) tile.terrain=22;
    scene.nextUnitId=1; scene.playerSlotCount=2;
    for (int i=0;i<2;++i) {
        scene.civilizations[i]=scene.players[i].civilization=i+1;
        scene.players[i].human=scene.players[i].active=true;
    }
    swgb::Game game(assets);
    std::string err;
    const auto reset=[&]() {
        check(game.initScenario(scene,&err),err.c_str());
        game.setDiplomacyForTesting(1,2,3);
        game.setDiplomacyForTesting(2,1,3);
    };
    const auto spawn=[&](int owner,int master,float x,float y) {
        const auto id=game.spawnObjectForTesting(scene.civilizations[owner-1],master,owner,x,y);
        check(id!=0,"Spawn the stock encounter participant");
        game.setAttackModeForTesting(id,3);
        return id;
    };
    for (const int sub:{876,886,896}) for (int stance=0;stance<4;++stance) {
        reset();
        const auto destroyer=spawn(1,898,13.5f,18.5f);
        const auto sensor=spawn(1,868,23.5f,21.5f);
        spawn(1,838,24.5f,16.5f);
        const auto bongo=spawn(2,sub,22.5f,18.5f);
        game.update(.075f,{});
        check(game.canAttackTargetForTesting(destroyer,bongo),"A nearby detector reveals the Bongo to the destroyer");
        game.setClassicHud(true); game.setKeyboardMouseControls(true);
        check(game.selectObjectForTesting(destroyer) && game.lookAtObject(bongo),"Select the destroyer and locate the revealed submarine");
        swgb::InputState click;
        check(game.objectScreenPosition(bongo,960,544,click.pointerX,click.pointerY),"Locate the submarine for a normal attack order");
        game.setAttackModeForTesting(destroyer,stance);
        click.commandPressed=true;
        game.update(0,click);
        check(game.attackTargetForTesting(destroyer)==bongo,"An ordinary attack order targets the detected submarine");
        game.update(.075f,{});
        const auto lastSeen=game.objectPosition(bongo);
        game.moveObjectForTesting(sensor,40.5f,38.5f);
        game.moveObjectForTesting(bongo,26.5f,20.5f);
        game.update(.075f,{});
        check(game.targetVisibleForTesting(1,bongo) && !game.canAttackTargetForTesting(destroyer,bongo),
              "The transport sees the water but cannot detect the silent Bongo");
        check(game.attackTargetForTesting(destroyer)==0,"The ship clears its attack reference to the concealed target");
        if (stance!=0) {
            check(game.pointMovementDestinationForTesting(destroyer)==std::array<float,2>{-1,-1},
                  "A commanded ship in the other three stances does not pursue a lost contact");
            continue;
        }
        check(game.pointMovementDestinationForTesting(destroyer)==lastSeen,
              "After the Bongo recloaks, an explicitly commanded destroyer pursues its last known point");
        for (int i=0;i<250;++i) game.update(.075f,{});
        const auto arrival=game.objectPosition(destroyer);
        check(std::hypot(arrival[0]-lastSeen[0],arrival[1]-lastSeen[1])<1.2f && game.objectHitPoints(bongo)>0,
              "The destroyer reaches the last contact without homing on the submerged vessel");
    }
    for (const int sub:{876,886,896}) for (bool onShore:{false,true}) {
        reset();
        for (int y=0;y<48;++y) for (int x=26;x<48;++x)
            game.setTerrainForTesting(x,y,0);
        const auto bongo=spawn(2,sub,23.5f,18.5f);
        const auto target=spawn(1,onShore?83:838,onShore?26.5f:20.5f,18.5f);
        const auto destroyer=spawn(1,898,18.5f,20.5f);
        const auto antiAir=spawn(1,918,18.5f,21.5f);
        const auto fighter=spawn(1,641,22.5f,24.5f);
        game.update(.075f,{});
        check(!game.canAttackTargetForTesting(destroyer,bongo) &&
              !game.canAttackTargetForTesting(bongo,fighter),
              "A silent Bongo is concealed from an ordinary destroyer and cannot target a fighter");
        const auto hp=game.objectHitPoints(target);
        check(game.issueAttackForTesting(bongo,target),"The Bongo accepts a surface attack");
        check(game.canAttackTargetForTesting(destroyer,bongo) && !game.canAttackTargetForTesting(antiAir,bongo),
              "An attacking Bongo is exposed but still occupies the surface weapon layer");
        bool sawBolt=false;
        for (int i=0;i<200 && game.objectHitPoints(target)==hp;++i) {
            game.update(.075f,{});
            sawBolt|=game.firstProjectileUnitForTesting()==16;
        }
        check(sawBolt && game.objectHitPoints(target)<hp,
              "The stock Bongo bolt damages its target across water or on the shore");
        game.stopUnitForTesting(bongo);
        check(!game.canAttackTargetForTesting(destroyer,bongo),"Stopping the attack conceals the Bongo again");
    }
    std::puts("PASS: original Gungan Bongo detection and naval pursuit after contact is lost");
    {
        reset();
        const auto destroyer=spawn(1,186,18.5f,18.5f);
        const auto city=spawn(2,1292,22.5f,18.5f);
        game.update(.075f,{});
        check(game.targetVisibleForTesting(1,city) && !game.objectVisibleForTesting(city) &&
              !game.canAttackTargetForTesting(destroyer,city),
              "A destroyer sees the water without detecting the underwater city");
        const auto frigate=spawn(1,187,19.5f,20.5f);
        game.update(.075f,{});
        check(game.objectVisibleForTesting(city) && game.issueAttackForTesting(destroyer,city),
              "The light frigate reveals the city for a destroyer attack");
        const float hp=game.objectHitPoints(city);
        for (int tick=0;tick<160 && game.objectHitPoints(city)==hp;++tick)
            game.update(.075f,{});
        check(game.objectHitPoints(city)<hp,"The destroyer damages the detected city");
        game.moveObjectForTesting(frigate,40.5f,38.5f);
        game.update(.075f,{});
        check(!game.objectVisibleForTesting(city) && !game.canAttackTargetForTesting(destroyer,city),
              "The city is concealed again when the detector leaves");
    }
    std::puts("PASS: destroyer attacks on a submerged city require light frigate detection");
}
