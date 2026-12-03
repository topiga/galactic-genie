// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

static void aiRaidShelterChecks(swgb::Assets &assets) {
    using namespace swgb;
    Game game(assets);
    std::string error;
    Scenario field;
    field.map.width=field.map.height=64;
    field.map.tiles.resize(64*64);
    field.playerSlotCount=field.enabledPlayerCount=2;
    field.civilizations.fill(1);
    for(int p=0;p<2;++p) {
        field.players[p].active=true;
        field.players[p].human=p==0;
        field.players[p].civilization=1;
    }
    const auto add=[&](int owner,int id,int type,float x,float y) {
        ScenarioUnit u;u.spawnId=id;u.unitId=type;u.player=owner;u.state=2;u.x=x;u.y=y;
        field.units.push_back(u);
    };
    add(2,1,109,32,32);add(2,2,83,32,35);add(2,3,83,32,29);add(2,4,83,16,16);
    add(1,5,307,58,58);add(2,6,83,29,32);add(2,7,83,29,33);field.nextUnitId=8;
    check(game.initScenario(field,&error) && game.loadAiSourceForTesting(2,"raid","",{},&error),error.c_str());
    game.setDiplomacyForTesting(2,1,3);
    game.setDiplomacyForTesting(1,2,3);
    game.setAttackModeForTesting(5,3);
    const auto advance=[&](int count){for(int i=0;i<count;++i)game.update(.075f,{});};
    advance(12);
    check(game.damageObjectForTesting(1,1,5),"Distant attacker notifies the owner");
    advance(30);
    check(game.garrisonedCount(1)==0,"A distant shooter does not make the town shelter");
    const auto cc=game.objectPosition(1);
    game.moveObjectForTesting(5,cc[0]+4,cc[1]);
    check(game.issueAttackForTesting(6,5) && game.queueAttackForTesting(7,5),"Direct and tactical worker attacks are installed");
    for(int i=0;i<8 && game.attackTargetForTesting(7)!=5;++i)advance(1);
    check(game.attackTargetForTesting(7)==5,"Worker receives the priority-50 tactical attack");
    check(game.damageObjectForTesting(2,1,5),"Nearby attacker hits the worker");
    check(game.garrisonedCount(1)==0,"An incoming raid order does not instantly board a worker");
    for(int i=0;i<200 && game.garrisonedCount(1)<3;++i)advance(1);
    check(game.garrisonContainerForTesting(2)==1 && game.garrisonContainerForTesting(3)==1 &&
          game.garrisonContainerForTesting(4)<0 && game.garrisonContainerForTesting(6)<0 &&
          game.garrisonContainerForTesting(7)==1 && !game.alarmActiveForTesting(1),
          "AI shelters nearby workers without ringing the town bell or recalling distant workers");
    game.moveObjectForTesting(5,58,58);
    for(int i=0;i<450 && game.garrisonedCount(1);++i)advance(1);
    check(game.garrisonedCount(1)==0,"Tactical phase 19 releases AI workers when the raider leaves");
    std::puts("PASS: computer workers shelter during a local raid and emerge once the threat leaves");
}
