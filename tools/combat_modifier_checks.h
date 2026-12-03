// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

static void combatModifierChecks(swgb::Assets &assets) {
    swgb::Game game(assets); std::string error;
    check(game.init(0x5A17,64,&error,1,1),error.c_str());
    {
        swgb::Game duel(assets);
        swgb::Scenario scenario;
        scenario.map.width=scenario.map.height=32;
        scenario.map.tiles.resize(32*32);
        scenario.nextUnitId=1;
        scenario.playerSlotCount=2;
        scenario.civilizations.fill(1);
        check(duel.initScenario(scenario,&error),error.c_str());
        const auto center=duel.spawnObjectForTesting(1,109,1,16.f,16.f);
        const auto enemy=duel.spawnObjectForTesting(1,550,2,20.f,16.f);
        duel.setDiplomacyForTesting(1,2,3);
        duel.setAttackModeForTesting(enemy,3);
        check(duel.issueAttackForTesting(center,enemy),"Order the Command Center to attack the scout");
        duel.update(.075f,{});
        check(duel.attackShotPendingForTesting(center),"The Command Center waits for its standing animation");
        for (int tick=1;tick<10;++tick) duel.update(.075f,{});
        check(duel.attackShotPendingForTesting(center),"The building keeps its shot pending before the midpoint");
        duel.update(.075f,{});
        check(!duel.attackShotPendingForTesting(center),"The building releases its volley at the standing sprite midpoint");
        for (int tick=11;tick<28;++tick) duel.update(.075f,{});
        check(duel.attackShotPendingForTesting(center),"Reload completes two seconds after the building prepared its first shot");
        for (int tick=28;tick<=32;++tick) duel.update(.075f,{});
        check(!duel.attackShotPendingForTesting(center),"The next standing animation crossing releases the reloaded shot");
    }
    const auto turret=game.spawnObjectForTesting(1,79,1,10.5f,10.5f);
    const auto infantry=game.spawnObjectForTesting(1,307,1,12.5f,10.5f);
    const auto troop=game.spawnObjectForTesting(1,307,2,16.5f,10.5f);
    const auto house=game.spawnObjectForTesting(1,70,2,20.5f,10.5f);
    const auto ship=game.spawnObjectForTesting(1,815,2,24.5f,10.5f);
    check(turret && infantry && troop && house && ship,"Combat modifier fixtures");
    check(game.objectAttackDamage(turret,troop)==10 &&
          game.objectAttackDamage(turret,house)==1 &&
          game.objectAttackDamage(turret,ship)==1,"Original unmodified Light Turret damage");
    const auto commandCenter = game.spawnObjectForTesting(1,109,1,7,8);
    const auto shots = game.projectilesLaunchedForTesting();
    uint32_t expected = 0x3ba2;
    game.setAmbientRandomForTesting(expected);
    swgb::genieRandomDraw(expected);
    game.releaseBuildingVolleyForTesting(commandCenter,troop);
    check(game.garrisonVolleyForTesting(commandCenter)==1 &&
          game.projectilesLaunchedForTesting()==shots && game.legacyRandomForTesting()==expected,
          "The empty Command Center spends its spread draw and releases no projectile");
    auto &centerMaster = const_cast<swgb::dat::Unit &>(*game.unitPrototypeForTesting(1,109));
    const float previousVolley = centerMaster.totalProjectiles;
    centerMaster.totalProjectiles = 3;
    // The first draw for this seed chooses two slots. Slot zero is reserved.
    expected = 6000;
    game.setAmbientRandomForTesting(expected);
    const auto firstRoll = swgb::genieRandomDraw(expected);
    swgb::genieRandomDraw(expected);
    swgb::genieRandomDraw(expected);
    game.releaseBuildingVolleyForTesting(commandCenter,troop);
    const bool firstBurst = game.projectilesLaunchedForTesting()==shots+1 &&
                            game.legacyRandomForTesting()==expected;
    for (int draw=0; draw<3; ++draw) swgb::genieRandomDraw(expected);
    game.releaseBuildingVolleyForTesting(commandCenter,troop);
    centerMaster.totalProjectiles = previousVolley;
    check(firstRoll>16383 && firstRoll<32767 && firstBurst &&
          game.projectilesLaunchedForTesting()==shots+2 && game.legacyRandomForTesting()==expected,
          "The first and remaining garrison bursts each release a secondary bolt immediately");
    {
        swgb::Game duel(assets);
        check(duel.init(27,96,&error,1,1),error.c_str());
        const auto center = duel.spawnObjectForTesting(1,109,1,16,16);
        const auto scout = duel.spawnObjectForTesting(1,550,2,23.5f,19.f);
        duel.spawnObjectForTesting(1,70,1,23.5f,20.f);
        duel.setDiplomacyForTesting(1,2,3);
        duel.setAttackModeForTesting(scout,3);
        const auto health = duel.objectHitPoints(scout);
        for (int tick=0; tick<80; ++tick) duel.update(.075f,{});
        check(duel.attackTargetForTesting(center)==scout &&
              duel.projectilesLaunchedForTesting()==0 && duel.objectHitPoints(scout)==health,
              "An empty Command Center tracks a visible scout within range of its footprint");
        check(duel.moveObjectForTesting(scout,84.f,84.f),
              "Move the scout beyond the Command Center's shared sight");
        bool heldHiddenTarget=false, failedMovement=false;
        for (int tick=0; tick<30; ++tick) {
            duel.update(.075f,{});
            heldHiddenTarget |= duel.attackTargetForTesting(center)==scout;
            if (duel.tacticalMovementStateForTesting(center)==13) {
                failedMovement=true;
                check(duel.attackTargetForTesting(center)==0,
                      "The failed pursuit replaces the building's attack action");
                duel.update(.075f,{});
                break;
            }
        }
        check(heldHiddenTarget && failedMovement && duel.tacticalMovementStateForTesting(center)==-1 &&
              duel.projectilesLaunchedForTesting()==0,
              "The garrison retains its hidden target to the sprite boundary and retires the failed move");
    }
    const int infantryDamage=game.objectAttackDamage(infantry,troop);
    check(game.researchTechnologyForTesting(1,174),"Research Ion Accu-Accelerator");
    // Original FUN_00489d20: class-specific unsigned percentage, rounded after each command.
    check(game.objectAttackDamage(turret,troop)==22,
          "Ion Accu-Accelerator applies packed 225 percent only to matching attack classes");
    check(game.objectAttackDamage(turret,house)==5,
          "Packed multiplier preserves zero attacks and subtracts building armour");
    const int shipDamage=game.objectAttackDamage(turret,ship);
    check(shipDamage==8,
          "Original cruiser comparison: naval multiplier yields eight damage per hit");
    check(game.objectAttackDamage(infantry,troop)==infantryDamage,
          "Turret technology leaves infantry attacks unchanged");
    check(game.researchTechnologyForTesting(1,174) && game.objectAttackDamage(turret,troop)==22,
          "Repeated research does not apply the multiplier twice");

    // Replace only this test's effect temporarily; restore before assertions or other fixtures run.
    auto &data=const_cast<swgb::dat::DatFile &>(assets.dat());
    auto &commands=data.effects[size_t(data.techs[174].effectId)].commands;
    const auto original=commands;
    auto multiplier=original.front();
    multiplier.type=5; multiplier.a=79; multiplier.b=-1; multiplier.c=9;
    multiplier.d=float(14*256+110);
    commands={multiplier,multiplier};game.invalidateUnitPrototypesForTesting();
    const int twiceRoundedDamage=game.objectAttackDamage(turret,troop);
    commands=original;game.invalidateUnitPrototypesForTesting();
    check(twiceRoundedDamage==10,
          "Two 110 percent commands each round attack 4 back to 4, not 5 after combining");
    std::puts("PASS: packed combat multipliers, armour subtraction, naval class, research isolation and per-command rounding");
}
