// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

static void townAttackGameplayChecks(swgb::Assets &assets) {
    using namespace swgb;
    const std::string rules=
        "(defrule (town-under-attack) => (set-goal 21 1))\n"
        "(defrule (not (town-under-attack)) => (set-goal 21 2))";
    for(int civ=1;civ<=8;++civ) {
        Scenario scenario;
        scenario.map.width=scenario.map.height=80;
        scenario.map.tiles.resize(80*80);
        scenario.nextUnitId=1;
        scenario.enabledPlayerCount=scenario.playerSlotCount=2;
        scenario.civilizations.fill(civ);
        for(int p=0;p<2;++p) {
            auto &owner=scenario.players[p];
            owner.active=true;owner.human=p==0;owner.civilization=civ;
            owner.diplomacy.fill(3);owner.diplomacy[size_t(p+1)]=0;
        }
        Game game(assets);std::string error;
        check(game.initScenario(scenario,&error),error.c_str());
        const auto center=game.spawnObjectForTesting(civ,109,2,40,40);
        const auto remote=game.spawnObjectForTesting(civ,307,2,12,12);
        const auto attacker=game.spawnObjectForTesting(civ,307,1,7,67);
        check(center && remote && attacker,"Create occupied town and remote patrol");
        const auto read=[&] {
            check(game.loadAiSourceForTesting(2,"town",rules,{},&error),error.c_str());
            for(int i=0;i<8 && game.aiGoalForTesting(2,21)==-1;++i)game.update(.075f,{});
            return game.aiGoalForTesting(2,21);
        };
        check(read()==2,"The original town-under-attack fact starts false");
        game.damageObjectForTesting(remote,1,attacker);
        check(read()==2,"A hit on a distant patrol leaves the town quiet");
        game.damageObjectForTesting(center,1,attacker);
        check(read()==1,"A hit on the Command Center immediately alerts the town across PER reload");
        game.damageObjectForTesting(remote,1,attacker);
        check(read()==1,"A later distant attack leaves the current town alert set");
        for(int i=0;i<160;++i)game.update(.075f,{});
        check(read()==2,"Town refresh clears the alert after the attacker's departure");
        const auto initialHp=game.objectHitPoints(center);
        check(game.moveObjectForTesting(attacker,45,40) && game.issueAttackForTesting(attacker,center),
              "Trooper starts a normal attack at the base");
        for(int i=0;i<176;++i)game.update(.075f,{});
        check(game.objectHitPoints(center)<initialHp && read()==1,
              "Continuing trooper fire keeps the town alert through the next refresh");
        check(game.stopUnitForTesting(attacker) && game.moveObjectForTesting(attacker,7,67),
              "Trooper withdraws from the base");
        for(int i=0;i<164;++i)game.update(.075f,{});
        check(read()==2,"A garrison's town alert clears after the real shooter withdraws");
    }
    std::puts("PASS: attacks at home and in the field drive the original PER town alert across eight civilizations");
}

static void aiAttackMemoryGameplayChecks(swgb::Assets &assets) {
    townAttackGameplayChecks(assets);
    swgb::Scenario scenario;scenario.map.width=scenario.map.height=64;scenario.map.tiles.resize(64*64);
    scenario.nextUnitId=1;scenario.playerSlotCount=2;scenario.civilizations.fill(1);
    for(int i=0;i<2;++i) {
        scenario.players[i].active=true;scenario.players[i].human=i==0;scenario.players[i].civilization=1;
        scenario.players[i].diplomacy.fill(3);scenario.players[i].diplomacy[size_t(i+1)]=0;
    }
    swgb::Game game(assets);std::string error;
    check(game.initScenario(scenario,&error),error.c_str());
    const auto source=game.spawnObjectForTesting(1,307,1,21.f,20.f);
    const auto victim=game.spawnObjectForTesting(1,307,2,20.f,20.f);
    check(source && victim,"Attack-memory native damage fixtures");
    check(game.loadAiSourceForTesting(2,"attack-memory", "(defrule (true) => (disable-self))",{},&error),error.c_str());
    game.setAmbientRandomForTesting(1);
    check(game.damageObjectForTesting(victim,1,source),"Admit nonfatal damage notification adapter");
    check(game.attackMemoryQuarterForTesting(2,10).received==1 &&
          game.attackMemoryVictimCountForTesting(2)==1 && game.legacyRandomForTesting()==41,
          "Original X44 quarter10 and normal-owner15-bit RNG reseed reach runtime");
    game.damageObjectForTesting(victim,1,source);
    check(game.attackMemoryQuarterForTesting(2,10).received==1 &&
          game.attackMemoryVictimCountForTesting(2)==1 && game.legacyRandomForTesting()==172,
          "Repeated victim is deduplicated while owner notification still wraps RNG");
    game.update(0,{}); // First loaded-AI evaluation admits its military tick.
    check(game.attackMemoryVictimCountForTesting(2)==0,
          "Admitted native military tick clears processed victims even with no military groups");
    game.damageObjectForTesting(victim,1,source);
    check(game.attackMemoryQuarterForTesting(2,10).received==2,
          "Next admitted notification interval can record the same victim again");
    game.setAmbientRandomForTesting(1);
    game.damageObjectForTesting(source,1,victim);
    check(game.legacyRandomForTesting()==41 && game.attackMemoryQuarterForTesting(1,10).received==0,
          "Human/no-AI owner preserves wrapper RNG without tactical memory");
    game.setAmbientRandomForTesting(1);
    game.damageObjectForTesting(victim,1);
    check(game.legacyRandomForTesting()==41 && game.attackMemoryQuarterForTesting(2,10).received==2,
          "Sourceless damage wraps owner530 RNG without recording an attacker");
    const auto friendly=game.spawnObjectForTesting(1,307,2,22.f,20.f);
    check(friendly!=0,"Same-owner damage fixture");
    game.setAmbientRandomForTesting(1);
    game.damageObjectForTesting(friendly,1,victim);
    check(game.legacyRandomForTesting()==1 && game.attackMemoryQuarterForTesting(2,10).received==2,
          "Surviving same-owner hit skips immediate owner notification");
    game.damageObjectForTesting(friendly,100000,victim);
    check(game.legacyRandomForTesting()==1 && game.attackMemoryQuarterForTesting(2,10).received==2,
          "Fatal same-owner hit skips immediate owner notification");
    const auto doomed=game.spawnObjectForTesting(1,307,2,20.f,20.f);
    check(doomed!=0,"Fatal notification fixture");
    game.damageObjectForTesting(doomed,100000,source);
    check(game.attackMemoryQuarterForTesting(2,10).received==3,
          "Fatal damage records registered victim before native death removal");
    check(game.initScenario(scenario,&error),error.c_str());
    check(game.attackMemoryQuarterForTesting(2,10).received==0 &&
          game.attackMemoryVictimCountForTesting(2)==0,"New session clears attack memory and dedup state");
    std::puts("PASS: native attack-memory damage adapter, dedup lifecycle, fatal event and owner RNG wrapping");
}
