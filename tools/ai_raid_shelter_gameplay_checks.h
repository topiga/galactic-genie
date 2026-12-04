// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

static void twoRaiderShelterChecks(swgb::Assets &assets) {
    using namespace swgb;
    constexpr int troopers[]={448,452,460,454,315,462,1556,1560};
    enum class Roster { BoardedFirst, ExposedFirst, Human };
    for (int civilization=1;civilization<=8;++civilization)
        for (const auto roster : {Roster::BoardedFirst,Roster::ExposedFirst,Roster::Human}) {
            Scenario field;
            field.map.width=field.map.height=64;
            field.map.tiles.resize(64*64);
            field.playerSlotCount=field.enabledPlayerCount=2;
            for (int i=0;i<2;++i) {
                auto &player=field.players[i];
                player.active=true;
                player.human=i==0 || roster==Roster::Human;
                field.civilizations[i]=player.civilization=civilization;
                player.diplomacy.fill(3);
                player.diplomacy[i+1]=0;
            }
            const auto place=[&](uint32_t id,int master,int owner,float x,float y,int container=-1) {
                ScenarioUnit unit;
                unit.x=64-y;
                unit.y=x;
                unit.spawnId=id;
                unit.unitId=master;
                unit.player=owner;
                unit.state=2;
                unit.garrisonedInId=container;
                field.units.push_back(unit);
            };
            constexpr uint32_t full=1,partial=2,firstWorker=3,secondWorker=4,firstTrooper=6,secondTrooper=7;
            constexpr uint32_t firstTree=8,secondTree=9,neighborTree=10,neighbor=5;
            place(full,109,2,25,25);
            place(partial,109,2,37,25);
            const auto reserve=[&] {
                for (uint32_t i=0;i<15;++i) place(11+i,156,2,25,25,full);
                for (uint32_t i=0;i<14;++i) place(26+i,156,2,37,25,partial);
            };
            if (roster==Roster::BoardedFirst) reserve();
            place(firstWorker,156,2,26,22);
            place(secondWorker,156,2,36,22);
            place(neighbor,156,2,39,22);
            if (roster!=Roster::BoardedFirst) reserve();
            place(firstTrooper,troopers[civilization-1],1,27,20);
            place(secondTrooper,troopers[civilization-1],1,35,20);
            place(firstTree,349,0,26.5f,22);
            place(secondTree,349,0,36.5f,22);
            place(neighborTree,349,0,39.5f,22);
            field.nextUnitId=40;

            Game game(assets);
            std::string error;
            check(game.initScenario(field,&error),error.c_str());
            if (roster!=Roster::Human)
                check(game.loadAiSourceForTesting(2,"raid","",{},&error),error.c_str());
            for (const uint32_t id : {full,partial,firstTrooper,secondTrooper}) game.setAttackModeForTesting(id,3);
            check(game.garrisonedCount(full)==15 && game.garrisonedCount(partial)==14,
                  "Only the second Command Center starts with a free physical slot");
            check(game.issueGatherForTesting(firstWorker,firstTree) &&
                  game.issueGatherForTesting(secondWorker,secondTree) &&
                  game.issueGatherForTesting(neighbor,neighborTree),"The three civilians begin woodcutting");
            check(game.issueAttackForTesting(firstTrooper,firstWorker) &&
                  game.issueAttackForTesting(secondTrooper,secondWorker),"Two troopers open a raid on different workers");
            const bool boards=roster==Roster::ExposedFirst;
            const auto firstHp=game.objectHitPoints(firstWorker);
            const auto secondHp=game.objectHitPoints(secondWorker);
            const auto advance=[&] {game.update(.075f,{});};
            for (int tick=0;tick<65;++tick) {
                advance();
                if (game.objectHitPoints(firstWorker)<firstHp &&
                    (boards ? game.garrisonedCount(partial)==15 : game.objectHitPoints(secondWorker)<secondHp)) break;
            }
            check(game.projectilesLaunchedForTesting()>=2 && game.objectHitPoints(firstWorker)<firstHp,
                  "Both troopers fire and at least one hits an exposed woodcutter");
            check(game.garrisonedCount(full)==15 && game.aiGatherTargetForTesting(neighbor)==neighborTree,
                  "The full shelter stays full and the untouched neighbor keeps working");
            check(game.garrisonedCount(partial)==(boards?15u:14u) &&
                  game.garrisonContainerForTesting(secondWorker)==(boards?int(partial):-1),
                  "The original registration order determines whether an exposed worker takes the last slot");
            if (roster==Roster::BoardedFirst)
                check(game.objectHitPoints(secondWorker)<secondHp &&
                      game.aiGatherTargetForTesting(firstWorker)==firstTree &&
                      game.aiGatherTargetForTesting(secondWorker)==secondTree,
                      "Both hit workers keep gathering when earlier registered civilians consume the shelter orders");
            if (roster==Roster::Human) {
                check(game.objectHitPoints(secondWorker)<secondHp &&
                      game.pointMovementStatusForTesting(firstWorker)>=0 &&
                      game.pointMovementStatusForTesting(secondWorker)>=0,
                      "Human workers flee the two hits without automatically boarding either center");
                continue;
            }

            // The surviving shooter stays visible and in range of the partially occupied center.
            check(game.stopUnitForTesting(firstTrooper) && game.stopUnitForTesting(secondTrooper) &&
                  game.moveObjectForTesting(firstTrooper,10,10),"The first trooper withdraws");
            for (int tick=0;tick<430 && game.garrisonedCount(full)>0;++tick) advance();
            check(!game.garrisonedCount(full) && game.garrisonedCount(partial)==(boards?15u:14u),
                  "Only the full shelter can release its occupants while the second trooper remains");
            check(game.moveObjectForTesting(secondTrooper,52,10),"The second trooper withdraws alive");
            for (int tick=0;tick<430 && game.garrisonedCount(partial)>0;++tick) advance();
            check(!game.garrisonedCount(partial),"The second shelter releases its occupants after the last threat leaves");
            if (boards)
                check(game.aiGatherTargetForTesting(secondWorker)==0,
                      "Ordinary AI ejection leaves no automatic recall to the previous tree");
        }
}

static void actorAttackerLifecycleChecks(swgb::Assets &assets) {
    using namespace swgb;
    for (int prototype:{448,83,109}) for (bool human:{true,false}) {
        Scenario field;
        field.map.width=field.map.height=40;
        field.map.tiles.resize(1600);
        field.playerSlotCount=field.enabledPlayerCount=2;
        field.civilizations.fill(1);
        field.nextUnitId=100;
        for (int i=0;i<2;++i) {
            auto &slot=field.players[i];
            slot.active=true;
            slot.human=i==0 || human;
            slot.civilization=1;
            slot.diplomacy[i?1:2]=3;
        }
        Game game(assets);
        std::string error;
        check(game.initScenario(field,&error),error.c_str());
        const auto shooter=game.spawnObjectForTesting(1,448,1,20.5f,20.5f);
        const auto victim=game.spawnObjectForTesting(1,prototype,2,20.5f,17.5f);
        game.setAttackModeForTesting(shooter,3);
        game.setAttackModeForTesting(victim,3);
        game.seedLegacyRandomForTesting(1);
        const float initialHP=game.objectHitPoints(victim);
        check(game.issueAttackForTesting(shooter,victim),"The human trooper attacks through the ordinary command");
        const auto advance=[&] { game.update(.075f,{}); };
        for (int i=0;i<15 && !game.projectilesLaunchedForTesting();++i) advance();
        check(game.projectilesLaunchedForTesting()==1,"The trooper launches a real primary projectile");
        if (prototype!=109) {
            check(game.actorUnderAttackForTesting(victim)==(!human && prototype==448),
                  "Release warns the computer trooper without flagging human owners or the delegated worker");
        }
        for (int i=0;i<12 && game.objectHitPoints(victim)==initialHP;++i) advance();
        check(game.objectHitPoints(victim)<initialHP,"The launched projectile hits the intended actor");
        while (game.selectedActorOwnerForTesting()!=2) advance();
        advance();
        const bool tracksAttackers=prototype!=83 || human;
        check(game.actorUnderAttackForTesting(victim)==tracksAttackers &&
              game.actorAttackerCountForTesting(victim)==size_t(tracksAttackers),
              "Damage and warning from one shooter register one attacker only when the controller records it");
        if (!tracksAttackers) continue;
        check(game.issuePointMoveForTesting(shooter,22,22),"Replacing the attack releases the target reference");
        for (int i=0;i<6 && game.actorAttackerCountForTesting(victim);++i) advance();
        check(game.actorAttackerCountForTesting(victim)==0 && game.actorUnderAttackForTesting(victim),
              "A combat reference release removes its sender before the actor clears the flag");
        for (int i=0;i<6 && game.actorUnderAttackForTesting(victim);++i) advance();
        check(!game.actorUnderAttackForTesting(victim),"The victim clears the flag on its next owner visit");
    }
    std::puts("PASS: original ActorAI warning, damage, release and flag transitions for troopers, workers and Command Centers");
}

static void aiRaidShelterChecks(swgb::Assets &assets) {
    actorAttackerLifecycleChecks(assets);
    twoRaiderShelterChecks(assets);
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
    const auto visitShelterOwner=[&] {
        while (game.selectedActorOwnerForTesting()!=2) advance(1);
        advance(1);
    };
    advance(12);
    check(game.issueAttackForTesting(5,1) && !game.actorUnderAttackForTesting(1),
          "An out-of-range order alone does not mark its target under attack");
    check(game.stopUnitForTesting(5),"Raider abandons the attack before firing");
    check(game.damageObjectForTesting(1,1,5),"Distant attacker notifies the owner");
    check(game.damageObjectForTesting(1,1,5) && game.damageObjectForTesting(1,1,8),
          "Repeated and distinct ranged senders hit the shelter");
    visitShelterOwner();
    check(game.actorUnderAttackForTesting(1) && game.actorAttackerCountForTesting(1)==2,
          "The owner registers each distinct incoming sender once");
    visitShelterOwner();
    check(game.actorUnderAttackForTesting(1) && game.actorAttackerCountForTesting(1)==1,
          "Each owner visit prunes only one stale attacker");
    visitShelterOwner();
    check(game.actorUnderAttackForTesting(1) && game.actorAttackerCountForTesting(1)==0,
          "The flag stays set after the final stale sender is removed");
    visitShelterOwner();
    check(!game.actorUnderAttackForTesting(1),"The next owner visit clears an empty attacker list");
    advance(30);
    check(!game.actorUnderAttackForTesting(1),"The shelter clears an inactive attacker on later owner turns");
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
    visitShelterOwner();
    check(game.actorUnderAttackForTesting(1),"A targeted ranged shot warns a shelter before impact");
    field.units.resize(1); // The unoccupied Command Center cannot fire at the artillery.
    for(const bool near:{false,true}) {
        check(game.initScenario(field,&error),error.c_str());
        const auto center=game.objectPosition(1);
        const auto cannon=game.spawnObjectForTesting(1,192,1,center[0]-8,center[1]);
        const float x=center[0]-(near?0.f:8.f),y=center[1]+(near?0.f:6.f);
        check(game.issueAttackGroundForTesting(cannon,x,y),"The human artillery accepts a ground order");
        for(int tick=0;tick<150 && !game.projectilesLaunchedForTesting();++tick)advance(1);
        visitShelterOwner();
        check(game.projectilesLaunchedForTesting()>0 && game.actorUnderAttackForTesting(1)==near,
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
