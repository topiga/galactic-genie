// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

static void wildlifePursuitChecks(swgb::Assets &assets) {
    using namespace swgb;
    Scenario scene;
    scene.map.width=scene.map.height=40;
    scene.map.tiles.resize(1600);
    scene.playerSlotCount=1;
    scene.players[0].active=scene.players[0].human=true;
    scene.players[0].civilization=scene.civilizations[0]=1;
    scene.nextUnitId=100;

    for (int master : {1459,126}) {
        Game game(assets);
        std::string error;
        check(game.initScenario(scene,&error),error.c_str());
        const auto source=game.spawnObjectForTesting(0,master,0,25.5f,20);
        const auto target=game.spawnObjectForTesting(1,109,1,20,20);
        game.setAttackModeForTesting(target,3);
        const auto hp=game.objectHitPoints(target);
        check(game.issueAttackForTesting(source,target,true),"Start automatic pursuit outside melee reach");
        bool approached=false;
        for(int tick=0;tick<200 && game.objectHitPoints(target)==hp;++tick) {
            game.update(.075f,{});
            approached|=game.objectTaskReferencesForTesting(target)==2;
        }
        check(approached && game.objectHitPoints(target)<hp && game.objectTaskReferencesForTesting(target)==1,
              "A stopped automatic pursuit returns to melee reach and releases the movement reference");
    }

    struct Predator { int master, attack, walk, damage; };
    for (const auto animal : {Predator{1459,71,74,1}, Predator{126,71,74,1}, Predator{1129,52,55,1}}) {
        Game game(assets);
        std::string error;
        check(game.initScenario(scene,&error),error.c_str());
        const auto source=game.spawnObjectForTesting(0,animal.master,0,20,20);
        const auto target=game.spawnObjectForTesting(1,109,1,20.2f,20);
        game.setAttackModeForTesting(target,3);
        check(game.issueGroupAttackForTesting({source},target),"Direct a stock predator at the Command Center");
        const auto hp=game.objectHitPoints(target);
        for (int tick=1;tick<=21;++tick) {
            if (tick==9) check(game.moveObjectForTesting(target,26.2f,20),"Move the target outside contact");
            if (tick==19) check(game.moveObjectForTesting(target,20.2f,20),"Bring the target back during pursuit");
            game.update(.075f,{});
            if (tick==18) {
                check(game.attackPursuitStateForTesting(source)==4 &&
                      game.objectGraphicForTesting(source)==animal.walk &&
                      game.objectTaskReferencesForTesting(target)==2,
                      "Target-following action 1 owns the target and uses the task's movement sprite");
            }
            if (tick==19 || tick==20) {
                check(game.attackPursuitStateForTesting(source)==(tick==19 ? 3 : 1) &&
                      game.attackPursuitGoalForTesting(source)==std::array<float,2>{26.2f,20.f} &&
                      game.objectGraphicForTesting(source)==animal.walk &&
                      game.objectTaskReferencesForTesting(target)==2 &&
                      game.objectHitPoints(target)==hp-animal.damage,
                      "A returning target invalidates the snapshot before arrival and retains the movement sprite");
            }
        }
        check(game.attackPursuitStateForTesting(source)==0 && game.attackTargetForTesting(source)==target &&
              game.objectTaskReferencesForTesting(target)==1 && game.objectGraphicForTesting(source)==animal.attack,
              "The parent consumes the completed child and then resumes its existing attack");
    }

    for (int axis : {0,1}) for (float shift : {-.51f,-.5f,.5f,.51f}) {
        Game game(assets);
        std::string error;
        check(game.initScenario(scene,&error),error.c_str());
        const auto source=game.spawnObjectForTesting(0,1459,0,20,20);
        const auto target=game.spawnObjectForTesting(1,109,1,26.f,20.f);
        game.setAttackModeForTesting(target,3);
        check(game.issueGroupAttackForTesting({source},target) && game.attackPursuitStateForTesting(source)==3,
              "A distant target binds the planned child when the order is issued");
        game.update(.075f,{});
        const std::array<float,2> oldGoal{26.f,20.f};
        auto newGoal=oldGoal;
        newGoal[axis]+=shift;
        check(game.attackPursuitStateForTesting(source)==4 &&
              game.moveObjectForTesting(target,newGoal[0],newGoal[1]),
              "Install the route and displace the target by the comparison threshold");
        game.update(.075f,{});
        const bool changed=std::abs(shift)>.5f;
        check(game.attackPursuitStateForTesting(source)==(changed ? 3 : 4) &&
              game.attackPursuitGoalForTesting(source)==oldGoal &&
              game.objectTaskReferencesForTesting(target)==2,
              "Only movement beyond half a tile on an axis invalidates the cached goal");
        game.update(.075f,{});
        check(game.attackPursuitStateForTesting(source)==4 &&
              game.attackPursuitGoalForTesting(source)==(changed ? newGoal : oldGoal),
              "Planning refreshes the same target's position on the following update");

        if (axis==0 && shift==.51f) {
            const auto replacement=game.spawnObjectForTesting(1,109,1,20,26);
            game.setAttackModeForTesting(replacement,3);
            check(game.issueGroupAttackForTesting({source},replacement) &&
                  game.attackTargetForTesting(source)==replacement &&
                  game.attackPursuitGoalForTesting(source)==std::array<float,2>{20.f,26.f} &&
                  game.objectTaskReferencesForTesting(target)==0 &&
                  game.objectTaskReferencesForTesting(replacement)==2,
                  "Retargeting releases both old references and binds the new movement child");
            const auto hp=game.objectHitPoints(replacement);
            for (int tick=0;tick<200 && game.objectHitPoints(replacement)==hp;++tick) game.update(.075f,{});
            check(game.objectHitPoints(replacement)<hp && game.attackPursuitStateForTesting(source)==0,
                  "A complete pursuit travels to the replacement's footprint and releases the first real swing");
        }
    }

    {
        Game game(assets);
        std::string error;
        check(game.initScenario(scene,&error),error.c_str());
        for (int y=0;y<40;++y) for (int x=0;x<40;++x)
            game.setTerrainForTesting(x,y,x==20 && y==20 ? 0 : 1);
        const auto source=game.spawnObjectForTesting(0,1459,0,20.5f,20.5f);
        const auto target=game.spawnObjectForTesting(1,109,1,26.5f,20.5f);
        check(game.issueGroupAttackForTesting({source},target),"Bind a target with no passable route");
        game.update(.075f,{});
        check(game.attackPursuitStateForTesting(source)==13 && game.objectTaskReferencesForTesting(target)==2,
              "The movement child reports failure and retains its references until the parent reads it");
        game.update(.075f,{});
        check(game.attackPursuitStateForTesting(source)==0 && !game.attackTargetForTesting(source) &&
              !game.objectTaskReferencesForTesting(target),"Consuming a failed route releases the attack order");
    }

    std::puts("PASS: original explicit predator pursuit, movement sprites, target snapshots and attack handoff");
}
