// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "naval_combat_checks.h"

static void stealthGameplayChecks(swgb::Assets &assets,swgb::SoftRenderer &renderer) {
    swgb::Scenario scene;
    scene.map.width=scene.map.height=64;scene.map.tiles.resize(64*64);
    scene.nextUnitId=1;scene.playerSlotCount=2;scene.civilizations[0]=1;scene.civilizations[1]=7;
    for(int i=0;i<2;++i) {
        scene.players[i].active=true;scene.players[i].human=true;scene.players[i].civilization=scene.civilizations[i];
    }
    swgb::Game game(assets);std::string error;
    check(game.initScenario(scene,&error),error.c_str());
    game.setDiplomacyForTesting(1,2,3);game.setDiplomacyForTesting(2,1,3);
    const auto spawn=[&](int owner,int id,float x,float y) {
        const auto actor=game.spawnObjectForTesting(scene.civilizations[owner-1],id,owner,x+.5f,63.5f-y);
        game.setAttackModeForTesting(actor,3);
        return actor;
    };
    const auto aa=spawn(1,702,25,19),troop=spawn(1,307,27,19);
    game.lookAt(25.5f,45.5f);
    const auto frame=[&]() {
        game.render(renderer,800,600);
        return renderer.pixels();
    };
    const auto empty=frame();
    const auto fighter=spawn(2,641,25,18);
    const auto beforeResearch=frame();
    check(beforeResearch!=empty && game.renderObjectVisibleForTesting(fighter),
          "An enemy fighter draws on the revealed terrain before research");
    const auto master=spawn(2,643,26,19);
    const auto mara=spawn(2,1116,26,20);
    check(game.canAttackTargetForTesting(aa,fighter) && game.canAttackTargetForTesting(troop,master) &&
          !game.canAttackTargetForTesting(troop,mara),"Mara conceals herself before Jedi Mind Trick");
    check(game.researchTechnologyForTesting(2,159) && game.playerAttributeForTesting(2,56)>0,
          "Jedi Mind Trick enables the target owner's resource 56");
    check(frame()==empty && !game.objectVisibleForTesting(fighter),
          "A concealed fighter, master and Mara leave the terrain pixels unchanged");
    const auto padawan=spawn(2,647,27,20),utric=spawn(2,1090,28,21);
    check(game.canAttackTargetForTesting(troop,utric),"The campaign Bothan spy Utric Sandov has no concealment");
    check(game.issueGroupAttackForTesting({aa},fighter) && !game.attackTargetForTesting(aa) &&
          !game.canAttackTargetForTesting(troop,master) && game.canAttackTargetForTesting(troop,padawan),
          "An undetected fighter receives no attack task and a Padawan remains targetable");
    game.stopUnitForTesting(aa);
    check(game.issueAttackForTesting(master,troop) && game.canAttackTargetForTesting(troop,master),
          "Attacking reveals a concealed master");
    game.stopUnitForTesting(master);
    const auto scout=spawn(1,550,15,15);
    check(!game.canAttackTargetForTesting(aa,fighter),"Creating a scout leaves the previous detector field in place");
    game.update(.1f,{});
    game.render(renderer,800,600);
    check(game.renderObjectVisibleForTesting(fighter) && game.issueGroupAttackForTesting({aa},fighter) && game.attackTargetForTesting(aa)==fighter,
          "A scout at the original 10 by 3 tile boundary allows the anti-air attack order");
    game.stopUnitForTesting(aa);
    game.moveObjectForTesting(fighter,25.5f,44.5f);
    check(!game.canAttackTargetForTesting(aa,fighter),"Moving one tile beyond the detector boundary conceals the fighter");
    game.moveObjectForTesting(fighter,25.5f,45.5f);
    game.damageObjectForTesting(scout,100000);
    game.update(.1f,{});
    check(!game.canAttackTargetForTesting(aa,fighter),"Destroying the scout removes coverage on the next world step");
    std::puts("PASS: Mind Trick, scout coverage and attack orders");
    navalCombatChecks(assets);
}
