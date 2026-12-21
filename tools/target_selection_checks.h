// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "../src/core/genie_target_selection.h"
#include <cstdio>
#include <cstdint>
#include <cstring>
#include <memory>

static void advanceSelectedCombatOwner(swgb::Game &game,uint32_t owner) {
    while (game.selectedActorOwnerForTesting()!=owner) game.update(.075f,{});
    game.update(.075f,{});
}

static void targetSelectionChecks() {
    // Actual original 41b050/41b300/41b450 controls retained locally as
    // visible-score-{producer,stage}-controls-oracle-2026-11-17.json.
    // Actual551b80 controls include overlap, touching, asymmetry, reversed deltas,
    // and unchanged results with different height/annex metadata (not helper inputs).
    struct DistanceCase { float v[8]; uint32_t bits; };
    const DistanceCase distances[] = {
        {{0.0f,0.0f,0.0f,0.0f,3.0f,4.0f,0.0f,0.0f},1084227584u}, // center_zero_radii
        {{0.0f,0.0f,0.5f,0.5f,3.0f,4.0f,0.5f,0.5f},1080475994u}, // unit_half_radii
        {{1.0f,2.0f,2.0f,1.0f,8.0f,6.0f,1.0f,2.0f},1082388603u}, // asymmetric_building
        {{0.0f,0.0f,1.0f,1.0f,0.5f,0.5f,1.0f,1.0f},0u}, // overlap
        {{0.0f,0.0f,1.0f,1.0f,2.0f,2.0f,1.0f,1.0f},0u}, // touch
        {{0.0f,0.0f,1.0f,1.0f,1.0f,5.0f,1.0f,1.0f},1077936128u}, // one_axis_gap
        {{3.0f,4.0f,0.5f,0.5f,0.0f,0.0f,0.5f,0.5f},1080475994u}, // negative_delta
        {{0.0f,0.0f,0.5f,0.5f,3.0f,4.0f,0.5f,0.5f},1080475994u}, // height_ignored
        {{0.0f,0.0f,0.5f,0.5f,3.0f,4.0f,0.5f,0.5f},1080475994u}, // annex_pointer_ignored
    };
    for (const auto& c : distances) {
        const float value = swgb::genieTargetDistance(c.v[0],c.v[1],c.v[2],c.v[3],
                                                    c.v[4],c.v[5],c.v[6],c.v[7]);
        uint32_t raw = 0; std::memcpy(&raw,&value,sizeof(raw));
        check(raw == c.bits, "Original axis-aligned footprint distance matches exact float result");
    }
    using swgb::GenieTargetCandidate;
    using swgb::genieRankTargets;
    const float metric = swgb::genieTargetMetric(101, 3, 7, false);
    uint32_t bits = 0; std::memcpy(&bits, &metric, sizeof(bits));
    check(bits == 1083828127u, "Original producer stores HP/damage before reload division");
    check(swgb::genieTargetMetric(100, 0, 2, true) == 5 &&
          swgb::genieTargetMetric(100, 0, 2, false) == std::numeric_limits<float>::max(),
          "Original low-damage producer distinguishes capability fallback");
    std::vector<GenieTargetCandidate> input = {
        {1,false,2,10,1,49,0}, {2,false,6,30,1,49,0}, {3,false,4,20,1,49,15}};
    check(genieRankTargets(input,false,false).scores == std::vector<float>({85,0,57.5f}),
          "Original normalized damage and distance weights plus current bonus");
    input = {{1,false,4,9,1,49,0},{2,false,4,9,1,49,0}};
    check(genieRankTargets(input,false,false).scores == std::vector<float>({85,85}),
          "Equal extrema receive full original weights");
    input = {{1,true,2,4,1,49,0},{2,true,4,8,1,49,0},{3,false,10,20,1,49,0}};
    check(genieRankTargets(input,true,false).scores == std::vector<float>({85,0,0}),
          "Mobile-capable records use their separate normalization extrema");
    input = {{1,false,0,0,1,49,0},{2,false,5e-8f,5e-8f,1,49,0}};
    check(genieRankTargets(input,false,false).scores == std::vector<float>({85,85}),
          "Sub-threshold spread uses full weights");
    input = {{10,true,0,0,1,49,0},{11,true,0,0,1,49,0},{12,true,0,0,1,49,0}};
    check(genieRankTargets(input,true,false).indices == std::vector<size_t>({0,1,2}),
          "Original equal-score mobile tier preserves input order");
    input = {{10,false,0,0,1,49,15},{11,true,0,0,1,49,0},
             {12,false,0,0,1,7,115},{13,true,0,0,1,49,0}};
    check(genieRankTargets(input,true,false).indices == std::vector<size_t>({1,3,0,2}),
          "Mobile preference and class7 tier outrank raw score");
    check(genieRankTargets(input,false,false).indices == std::vector<size_t>({0,2}),
          "Original final mobile loop uses total-count bound and leaves unwritten slots");
    input = {{10,false,0,0,1,49,100},{11,true,0,0,1,49,1},
             {12,true,0,0,1,49,3},{13,true,0,0,1,49,2}};
    check(genieRankTargets(input,false,false).indices == std::vector<size_t>({0,2,3}),
          "One static and three mobile candidates write only three original slots");
    input = {{10,false,0,0,1,7,100},{11,false,0,0,1,49,1},{12,true,0,0,1,49,2}};
    check(genieRankTargets(input,false,true).indices == std::vector<size_t>({0,1}),
          "Original owner-mode range tier precedes non-class7 tier");
    check(genieRankTargets(input,false,false,2).scores == std::vector<float>({205,106,107}),
          "Zeroed producer category applies uniform history contribution");
    check(genieRankTargets({},true,false).indices.empty(), "Empty selection is safe");
    input.assign(140,{10,true,0,0,1,49,0});
    const auto capped = genieRankTargets(input,true,false);
    check(capped.indices.size()==128 && capped.scores.size()==128 && capped.indices.back()==127,
          "Original candidate cap is128 with stable equal-score order");
    check(swgb::genieRetainHitTarget(4,true,true,4) && !swgb::genieRetainHitTarget(5,true,true,5),
          "Original hit retention stops at five mobile records");
    check(swgb::genieRetainHitTarget(0,false,false,0) && !swgb::genieRetainHitTarget(1,false,true,1),
          "Static current retains only when no mobile records compete");
    check(!swgb::genieRetainHitTarget(2,true,false,1) && swgb::genieRetainHitTarget(2,true,false,0),
          "Harmless current yields when another record threatens the actor");
    swgb::GenieTargetSlots slots;
    input={{10,false,0,0,1,49,0},{11,true,0,0,1,49,0}};
    slots.update(genieRankTargets(input,false,false));
    check(slots.candidate(input,0).id==10 && slots.candidate(input,1).id==10,
          "Initially zeroed original sort slots retain duplicate candidate zero");
    std::vector<GenieTargetCandidate> prime;
    for(int i=0;i<8;++i)prime.push_back({100+i,true,0,0,1,49,float(i)});
    slots.update(genieRankTargets(prime,true,false));
    slots.update(genieRankTargets(input,false,false));
    check(slots.candidate(input,0).id==10 && slots.candidate(input,1).id==0 &&
          !slots.candidate(input,1).positiveSpeed,
          "Previous query slot6 resolves to cleared ID0, not the omitted mobile candidate");
    slots.update(genieRankTargets({},true,false));
    check(slots.candidate(prime,1).id==106,"Empty query preserves shared output slots");
    std::puts("PASS: original target metric, normalization, preference tiers, stable ties and bounded output");
}

static void targetSelectionGameplayChecks(swgb::Assets &assets) {
    swgb::Game game(assets);std::string error;swgb::Scenario scenario;
    scenario.map.width=scenario.map.height=64;scenario.map.tiles.resize(64*64);
    scenario.nextUnitId=1;scenario.playerSlotCount=2;scenario.civilizations.fill(1);
    for(int i=0;i<2;++i){scenario.players[i].active=true;scenario.players[i].human=i==0;scenario.players[i].civilization=1;}
    check(game.initScenario(scenario,&error),error.c_str());
    game.setDiplomacyForTesting(1,2,3);game.setDiplomacyForTesting(2,1,3);
    const auto actor=game.spawnObjectForTesting(1,307,1,27.f,40.5f);
    const auto wall=game.spawnObjectForTesting(1,72,2,29.f,40.5f);
    const auto mobile=game.spawnObjectForTesting(1,307,2,30.f,40.5f);
    game.setAttackModeForTesting(mobile,3);
    for(int tick=0;tick<20 && !game.attackTargetForTesting(actor);++tick)game.update(.1f,{});
    check(wall && game.attackTargetForTesting(actor)==mobile,
          "Generic troop acquisition prioritizes mobile-capable target over nearer static target");
    game.stopUnitForTesting(actor);game.setAttackModeForTesting(actor,3);
    const auto tiedActor=game.spawnObjectForTesting(1,307,1,27.f,20.5f);
    const auto first=game.spawnObjectForTesting(1,307,2,30.f,20.f);
    const auto second=game.spawnObjectForTesting(1,307,2,30.f,21.f);
    game.setAttackModeForTesting(first,3);game.setAttackModeForTesting(second,3);
    for(int tick=0;tick<20 && !game.attackTargetForTesting(tiedActor);++tick)game.update(.1f,{});
    check(game.attackTargetForTesting(tiedActor)==first,
          "Equal candidate scores preserve native query order within one class and cell");
    // Two half-tile artillery footprints. The centers are over ten tiles
    // apart, but the near diagonal leaves only 8.97 tiles between edges.
    for (bool hit : {false,true}) for (bool inRange : {true,false}) {
        auto guns=std::make_unique<swgb::Game>(assets);
        check(guns->initScenario(scenario,&error),error.c_str());
        guns->setDiplomacyForTesting(1,2,3);
        guns->setDiplomacyForTesting(2,1,3);
        const auto gun=guns->spawnObjectForTesting(1,693,1,20.f,20.f);
        const auto enemy=guns->spawnObjectForTesting(1,693,2,inRange ? 29.f : 29.2f,25.05f);
        guns->setAttackModeForTesting(gun,2);
        guns->setAttackModeForTesting(enemy,3);
        guns->update(0,{});
        const auto start=guns->objectPosition(gun);
        const auto hp=guns->objectHitPoints(enemy);
        if (hit) {
            guns->damageObjectForTesting(gun,1,enemy);
            check(guns->attackTargetForTesting(gun)==(inRange ? enemy : 0),
                  "Stand Ground artillery retaliates only within diagonal weapon reach");
        }
        for (int tick=0;tick<120;++tick) guns->update(.075f,{});
        check(guns->objectPosition(gun)==start && (guns->objectHitPoints(enemy)<hp)==inRange,
              "Stand Ground artillery covers its full weapon range without pursuing");
    }
    // A hit during Attack Ground must not replace the human's coordinates with the shooter.
    {
        auto guns=std::make_unique<swgb::Game>(assets);
        check(guns->initScenario(scenario,&error),error.c_str());
        guns->setDiplomacyForTesting(1,2,3);
        guns->setDiplomacyForTesting(2,1,3);
        const auto gun=guns->spawnObjectForTesting(1,693,1,20.f,20.f);
        const auto enemy=guns->spawnObjectForTesting(1,693,2,28.f,20.f);
        guns->setAttackModeForTesting(gun,2);
        guns->setAttackModeForTesting(enemy,3);
        guns->update(0,{});
        check(guns->issueAttackGroundForTesting(gun,20.f,28.f),"Order artillery to fire away from the attacker");
        const auto hp=guns->objectHitPoints(enemy);
        for (int tick=0;tick<160;++tick) {
            if (tick==0 || tick==60)
                check(guns->damageObjectForTesting(gun,1,enemy),"Hit the gun during its ground order");
            guns->update(.075f,{});
            check(guns->attackGroundActiveForTesting(gun) && !guns->attackTargetForTesting(gun),
                  "Artillery retains the ground order while under fire");
        }
        check(guns->projectilesLaunchedForTesting()>=2 && guns->objectHitPoints(enemy)==hp,
              "Ground fire continues through reload without switching to the shooter");
        check(guns->stopUnitForTesting(gun) && !guns->attackGroundActiveForTesting(gun),
              "Stop cancels the protected ground order");
        guns->damageObjectForTesting(gun,1,enemy);
        check(guns->attackTargetForTesting(gun)==enemy,"Stopped artillery may retaliate again");
    }
    swgb::Game siege(assets);
    check(siege.initScenario(scenario,&error),error.c_str());
    siege.setDiplomacyForTesting(1,2,3);
    siege.setDiplomacyForTesting(2,1,3);
    const auto ram=siege.spawnObjectForTesting(1,231,1,27.5f,30.5f);
    siege.spawnObjectForTesting(1,83,2,29.5f,30.5f);
    const auto scout=siege.spawnObjectForTesting(1,550,2,29.5f,32.5f);
    siege.setAttackModeForTesting(scout,3);
    for(int tick=0;tick<20;++tick)siege.update(.1f,{});
    check(ram && siege.attackTargetForTesting(ram)==0,
          "Ram does not automatically pursue an enemy worker or scout");
    const auto center=siege.spawnObjectForTesting(1,109,2,32.5f,30.5f);
    for(int tick=0;tick<20 && !siege.attackTargetForTesting(ram);++tick)siege.update(.1f,{});
    check(center && siege.attackTargetForTesting(ram)==center,
          "Ram automatically pursues the Command Center past closer mobile targets");
    auto &troop=const_cast<swgb::dat::DatFile &>(assets.dat()).civs.at(1).units.at(307);
    struct Restore {swgb::dat::Unit &unit,original;~Restore(){unit=std::move(original);}} restore{troop,troop};
    troop.maxRange=1;
    swgb::Game fallback(assets);
    check(fallback.initScenario(scenario,&error),error.c_str());
    fallback.setDiplomacyForTesting(1,2,3);fallback.setDiplomacyForTesting(2,1,3);
    for(int y=17;y<=23;++y)for(int x=30;x<=36;++x)fallback.setTerrainForTesting(x,y,1);
    fallback.setTerrainForTesting(33,20,0);
    const auto chooser=fallback.spawnObjectForTesting(1,307,1,28.5f,20.5f);
    const auto islandTarget=fallback.spawnObjectForTesting(1,307,2,33.5f,20.5f);
    const auto reachable=fallback.spawnObjectForTesting(1,72,2,27.f,20.5f);
    fallback.setAttackModeForTesting(islandTarget,3);
    check(!fallback.positionPassableForTesting(chooser,31.5f,20.5f),"Mobile preference fixture has an impassable water barrier");
    for(int tick=0;tick<20 && !fallback.attackTargetForTesting(chooser);++tick)fallback.update(.1f,{});
    check(fallback.attackTargetForTesting(chooser)==reachable,
          "Failed mobile approach permits a reachable static target in the fallback phase");
    swgb::Game replacement(assets);
    check(replacement.initScenario(scenario,&error),error.c_str());
    replacement.setDiplomacyForTesting(1,2,3);replacement.setDiplomacyForTesting(2,1,3);
    const auto shooter=replacement.spawnObjectForTesting(1,307,1,27.f,40.5f);
    const auto oldTarget=replacement.spawnObjectForTesting(1,307,2,28.f,40.5f);
    const auto newTarget=replacement.spawnObjectForTesting(1,307,2,27.f,41.5f);
    replacement.setAttackModeForTesting(oldTarget,3);replacement.setAttackModeForTesting(newTarget,3);
    check(replacement.issueAttackForTesting(shooter,oldTarget),"Explicit attack establishes a registered target");
    replacement.damageObjectForTesting(oldTarget,100000);
    replacement.update(.1f,{});
    check(replacement.attackTargetForTesting(shooter)==newTarget &&
          replacement.objectTaskReferencesForTesting(oldTarget)==0,
          "Registered non-building target death reselects immediately, including explicit attack orders");
    const auto thirdTarget=replacement.spawnObjectForTesting(1,307,2,27.f,39.5f);
    replacement.setAttackModeForTesting(thirdTarget,3);
    replacement.moveObjectForTesting(newTarget,55.f,55.f);
    replacement.damageObjectForTesting(newTarget,100000);replacement.update(.1f,{});
    check(replacement.attackTargetForTesting(shooter)==thirdTarget &&
          replacement.objectTaskReferencesForTesting(newTarget)==0,
          "Registered non-building death precedes lost-sight pursuit, as in the original event order");
    replacement.stopUnitForTesting(shooter);
    const auto deadBuilding=replacement.spawnObjectForTesting(1,72,2,27.f,41.5f);
    check(replacement.issueAttackForTesting(shooter,deadBuilding),"Building death discriminator");
    replacement.damageObjectForTesting(deadBuilding,100000);replacement.update(.1f,{});
    check(replacement.attackTargetForTesting(shooter)==deadBuilding && !replacement.objectActive(deadBuilding),
          "The shooter retains the building through the later owner's death turn");
    replacement.update(.1f,{});
    check(replacement.attackTargetForTesting(shooter)==0,"Building death does not use the non-building immediate event");
    swgb::Game pursuit(assets);
    check(pursuit.initScenario(scenario,&error),error.c_str());
    pursuit.setDiplomacyForTesting(1,2,3);pursuit.setDiplomacyForTesting(2,1,3);
    const auto pursuer=pursuit.spawnObjectForTesting(1,307,1,27.f,40.5f);
    const auto distant=pursuit.spawnObjectForTesting(1,307,2,30.5f,40.5f);
    const auto hitter=pursuit.spawnObjectForTesting(1,307,2,28.f,40.5f);
    check(pursuit.issueAttackForTesting(pursuer,distant,true),"Automatic pursuit before a different attacker hits");
    check(pursuit.objectTaskReferencesForTesting(distant)==2,
          "The attack action and its movement child both reference the distant target");
    pursuit.damageObjectForTesting(pursuer,1,hitter);
    advanceSelectedCombatOwner(pursuit,1);
    check(pursuit.attackTargetForTesting(pursuer)==distant && pursuit.objectTaskReferencesForTesting(distant)==2 &&
          pursuit.objectTaskReferencesForTesting(hitter)==0,"Human troop retains both references to the distant target when hit");
    auto &special=const_cast<swgb::dat::DatFile &>(assets.dat()).civs.at(1).units.at(72);
    Restore restoreSpecial{special,special};special.cls=6;
    swgb::Game exception(assets);
    check(exception.initScenario(scenario,&error),error.c_str());
    exception.setDiplomacyForTesting(1,2,3);exception.setDiplomacyForTesting(2,1,3);
    const auto defender=exception.spawnObjectForTesting(1,307,1,27.f,40.5f);
    const auto specialTarget=exception.spawnObjectForTesting(1,72,2,31.f,40.5f);
    const auto newAttacker=exception.spawnObjectForTesting(1,307,2,28.f,40.5f);
    check(exception.issueAttackForTesting(defender,specialTarget,true),"Special current-class retaliation discriminator");
    exception.damageObjectForTesting(defender,1,newAttacker);
    advanceSelectedCombatOwner(exception,1);
    check(exception.attackTargetForTesting(defender)==newAttacker,
          "Current class6 is not blocked by the ordinary-target retention veto");
    troop.cls=43;special=restoreSpecial.original;
    swgb::Game staticFirst(assets);
    check(staticFirst.initScenario(scenario,&error),error.c_str());
    staticFirst.setDiplomacyForTesting(1,2,3);staticFirst.setDiplomacyForTesting(2,1,3);
    const auto artillery=staticFirst.spawnObjectForTesting(1,307,1,27.f,40.5f);
    const auto nearerTroop=staticFirst.spawnObjectForTesting(1,307,2,29.f,40.5f);
    staticFirst.setAttackModeForTesting(nearerTroop,3);
    const auto fartherWall=staticFirst.spawnObjectForTesting(1,72,2,31.f,41.f);
    for(int tick=0;tick<20 && !staticFirst.attackTargetForTesting(artillery);++tick)staticFirst.update(.1f,{});
    check(staticFirst.attackTargetForTesting(artillery)==fartherWall,
          "Class43 consumes static-first ranking even with a nearer mobile target");
    std::puts("PASS: acquisition, fallback, dead-target reselection and pursuit retention on hit");
}

static void hitReselectionGameplayChecks(swgb::Assets &assets) {
    swgb::Scenario scenario;scenario.map.width=scenario.map.height=64;scenario.map.tiles.resize(64*64);
    scenario.nextUnitId=1;scenario.playerSlotCount=2;scenario.civilizations.fill(1);
    for(int i=0;i<2;++i){scenario.players[i].active=true;scenario.players[i].human=i==0;scenario.players[i].civilization=1;}
    auto &wall=const_cast<swgb::dat::DatFile &>(assets.dat()).civs.at(1).units.at(72);
    struct Restore {swgb::dat::Unit &unit,original;~Restore(){unit=std::move(original);}} restore{wall,wall};
    wall.cls=6;
    for(bool thirdWins:{false,true}) {
        swgb::Game game(assets);std::string error;check(game.initScenario(scenario,&error),error.c_str());
        game.setDiplomacyForTesting(1,2,3);game.setDiplomacyForTesting(2,1,3);
        const auto actor=game.spawnObjectForTesting(1,307,1,27.f,40.5f);
        const auto current=game.spawnObjectForTesting(1,72,2,28.f,41.f);
        const auto attacker=game.spawnObjectForTesting(1,307,2,30.f,40.5f);
        game.setAttackModeForTesting(attacker,3);
        uint32_t third=0;
        if(thirdWins){third=game.spawnObjectForTesting(1,307,2,28.5f,39.f);game.setAttackModeForTesting(third,3);}
        check(game.issueAttackForTesting(actor,current,true),"Current special-class attack before hit selection");
        check(game.targetVisibleForTesting(1,attacker),"Hit attacker is visible in controlled fixture");
        game.visibleTargetsForTesting(1,52);
        game.damageObjectForTesting(actor,1,attacker);
        advanceSelectedCombatOwner(game,1);
        check(game.attackTargetForTesting(actor)==(thirdWins?current:attacker),
              "Hit response switches only when the attacker wins; it never redirects to a third winner");
        check(!third || game.objectTaskReferencesForTesting(third)==0,"Unchosen hit-query winner owns no attack reference");
        game.stopUnitForTesting(actor);
        check(game.issueAttackForTesting(actor,current,false),"Explicit-order hit boundary fixture");
        check(game.targetVisibleForTesting(1,attacker),"Hit attacker is visible in controlled fixture");
        game.visibleTargetsForTesting(1,52);
        game.damageObjectForTesting(actor,1,attacker);
        advanceSelectedCombatOwner(game,1);
        check(game.attackTargetForTesting(actor)==current,"Unmapped explicit-order replacement retains native policy");
    }
    const auto &troop=assets.dat().civs.at(1).units.at(307);
    wall.speed=1;wall.attacks=troop.attacks;
    for(int mobileCount:{4,5}) {
        swgb::Game game(assets);std::string error;check(game.initScenario(scenario,&error),error.c_str());
        game.setDiplomacyForTesting(1,2,3);game.setDiplomacyForTesting(2,1,3);
        const auto spotter=game.spawnObjectForTesting(1,83,1,31.f,43.f);game.setAttackModeForTesting(spotter,3);
        const auto actor=game.spawnObjectForTesting(1,307,1,27.f,40.5f);
        const auto current=game.spawnObjectForTesting(1,72,2,31.f,40.5f);
        const auto attacker=game.spawnObjectForTesting(1,307,2,28.5f,39.f);
        game.setAttackModeForTesting(attacker,3);
        for(int i=0;i<mobileCount-2;++i) {
            const auto other=game.spawnObjectForTesting(1,307,2,31.f+i*.4f,41.5f);
            game.setAttackModeForTesting(other,3);
        }
        game.visibleTargetsForTesting(1,52);
        check(game.issueAttackForTesting(actor,current,true),"Mobile-capability current retention boundary fixture");
        game.damageObjectForTesting(actor,1,attacker);
        advanceSelectedCombatOwner(game,1);
        check(game.attackTargetForTesting(actor)==(mobileCount==4?current:attacker),
              "Native hit selector retains four mobile records but ranks at five");
    }
    struct IdleComputerHitCase { float workerDistance, militaryDistance; bool retaliates; };
    for (auto trial : {IdleComputerHitCase{4.f,1.5f,false}, {1.5f,4.f,true}, {4.f,0.f,true}}) {
        swgb::Game game(assets);
        std::string error;
        check(game.initScenario(scenario,&error),error.c_str());
        game.setDiplomacyForTesting(1,2,3);
        game.setDiplomacyForTesting(2,1,3);
        const auto defender = game.spawnObjectForTesting(1,307,2,27.f,40.5f);
        const auto worker = game.spawnObjectForTesting(1,83,1,27.f + trial.workerDistance,40.5f);
        const auto turret = game.spawnObjectForTesting(1,236,1,27.f,43.5f);
        const auto core = game.spawnObjectForTesting(1,12,1,27.f,37.f);
        if (trial.militaryDistance > 0) {
            const auto military = game.spawnObjectForTesting(1,307,1,27.f - trial.militaryDistance,40.5f);
            check(military && game.targetVisibleForTesting(2,military),"Idle computer hit fixture has a visible military target");
        }
        check(defender && worker && turret && core && game.targetVisibleForTesting(2,worker),
              "Idle computer hit fixture has a worker, Anti-Air Turret and Power Core");
        game.visibleTargetsForTesting(2,52);
        game.damageObjectForTesting(defender,1,worker);
        advanceSelectedCombatOwner(game,2);
        check(game.attackTargetForTesting(defender) == (trial.retaliates ? worker : 0),
              "Idle computer trooper retaliates only when the worker that hit it wins the mixed target search");
    }
    for (bool human : {false,true}) for (int attackerOwner : {1,0}) {
        swgb::Game game(assets);
        std::string error;
        auto explorationScene = scenario;
        explorationScene.players[0].human = !human;
        explorationScene.players[1].human = human;
        check(game.initScenario(explorationScene,&error),error.c_str());
        game.setDiplomacyForTesting(1,2,3);
        game.setDiplomacyForTesting(2,1,3);
        const auto scout = game.spawnObjectForTesting(1,550,2,28.f,40.5f);
        const auto attacker = game.spawnObjectForTesting(attackerOwner,attackerOwner ? 307 : 1249,attackerOwner,27.f,42.5f);
        check(scout && attacker && game.issueExploreForTesting(scout,37.f,40.5f,true),
              "Install an original Explore order beside a live attacker");
        const auto goal = game.explorationDestinationForTesting(scout);
        const float health = game.objectHitPoints(scout);
        check(game.targetVisibleForTesting(2,attacker),"The scout sees the attacker when struck");
        game.damageObjectForTesting(scout,1,attacker);
        advanceSelectedCombatOwner(game,2);
        const bool preservesExplore = human || attackerOwner > 0;
        check(game.objectHitPoints(scout) < health &&
              (game.attackTargetForTesting(scout) == (preservesExplore ? 0 : attacker)) &&
              (game.explorationDestinationForTesting(scout) == goal) == preservesExplore,
              "Hit preserves a human Explore and a computer Explore struck by a player");
        if (preservesExplore) {
            for (int tick=0;tick<5;++tick) game.update(.075f,{});
            check(game.objectPosition(scout)[0] > 28.f,"The scout continues moving toward its original Explore goal");
        }
    }
    std::puts("PASS: hit candidate competition, static-current switch and preserved explicit-order boundary");
}
