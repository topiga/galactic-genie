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
    add(1,5,307,58,58);add(2,6,83,29,32);add(2,7,83,29,33);add(1,8,307,56,58);field.nextUnitId=9;
    check(game.initScenario(field,&error) && game.loadAiSourceForTesting(2,"raid","",{},&error),error.c_str());
    game.setDiplomacyForTesting(2,1,3);
    game.setDiplomacyForTesting(1,2,3);
    game.setAttackModeForTesting(5,3);
    const auto advance=[&](int count){for(int i=0;i<count;++i)game.update(.075f,{});};
    advance(12);
    check(game.issueAttackForTesting(5,1) && !game.shelterUnderAttackForTesting(1),
          "An out-of-range order alone does not mark its target under attack");
    check(game.stopUnitForTesting(5),"Raider abandons the attack before firing");
    check(game.damageObjectForTesting(1,1,5),"Distant attacker notifies the owner");
    check(game.damageObjectForTesting(1,1,5) && game.damageObjectForTesting(1,1,8),
          "Repeated and distinct ranged senders hit the shelter");
    const auto ownerTurn=[&] {
        while(game.selectedActorOwnerForTesting()!=2)advance(1);
        advance(1);
    };
    ownerTurn();
    check(game.shelterUnderAttackForTesting(1),"First update prunes only one stale attacker");
    ownerTurn();
    check(game.shelterUnderAttackForTesting(1),"The flag stays set after the final stale sender is removed");
    ownerTurn();
    check(!game.shelterUnderAttackForTesting(1),"Repeated sender IDs do not occupy extra turns");
    advance(30);
    check(!game.shelterUnderAttackForTesting(1),"The shelter clears an inactive attacker on later owner turns");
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
    game.releaseBuildingVolleyForTesting(5,1);
    check(game.shelterUnderAttackForTesting(1),"A targeted ranged shot warns a shelter before impact");
    field.units.resize(1); // The unoccupied Command Center cannot fire at the artillery.
    for(const bool near:{false,true}) {
        check(game.initScenario(field,&error),error.c_str());
        const auto center=game.objectPosition(1);
        const auto cannon=game.spawnObjectForTesting(1,192,1,center[0]-8,center[1]);
        const float x=center[0]-(near?0.f:8.f),y=center[1]+(near?0.f:6.f);
        check(game.issueAttackGroundForTesting(cannon,x,y),"The human artillery accepts a ground order");
        for(int tick=0;tick<150 && !game.projectilesLaunchedForTesting();++tick)advance(1);
        check(game.projectilesLaunchedForTesting()>0 && game.shelterUnderAttackForTesting(1)==near,
              "Ground fire warns only computer shelters in the padded blast search");
    }
    // Stock phase 19 scans owned buildings, including garrisons present at scenario load.
    field.units.clear();
    add(2,1,109,32,32);add(2,2,87,46,46);
    const auto &units=assets.dat().civs[1].units;
    const auto passengerType=[&](auto predicate) {
        const auto it=std::find_if(units.begin(),units.end(),[&](const auto &u) {
            return u.id>=0 && u.type==dat::UT_Creatable && predicate(u);
        });
        check(it!=units.end(),"Original passenger prototype is available");return int(it->id);
    };
    const auto loadPassenger=[&](int owner,int id,int type,int building) {
        add(owner,id,type,32,32);field.units.back().garrisonedInId=building;
    };
    loadPassenger(2,10,83,1);
    loadPassenger(2,11,307,2);
    loadPassenger(1,12,307,2);
    loadPassenger(2,13,passengerType([](const auto &u){return u.cls==1;}),1);
    loadPassenger(2,14,passengerType([](const auto &u){return u.heroMode && u.cls!=1 && u.cls!=46;}),2);
    loadPassenger(2,15,passengerType([](const auto &u){return u.cls==46;}),2);
    field.nextUnitId=16;
    check(game.initScenario(field,&error) && game.loadAiSourceForTesting(2,"garrison","",{},&error),error.c_str());
    for(int tick=0;tick<450 && game.garrisonContainerForTesting(11)>=0;++tick)advance(1);
    check(game.garrisonContainerForTesting(10)<0 && game.garrisonContainerForTesting(11)<0,
          "The AI releases workers and troops from two different scenario garrisons");
    check(game.garrisonContainerForTesting(12)==2 && game.garrisonContainerForTesting(13)==1 &&
          game.garrisonContainerForTesting(14)==2 && game.garrisonContainerForTesting(15)==2,
          "The AI leaves other owners, livestock, heroes and class-46 passengers aboard");
    std::puts("PASS: computer workers shelter during a local raid and emerge once the threat leaves");
}
