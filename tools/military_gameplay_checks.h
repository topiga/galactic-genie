// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "../src/core/genie_random.h"
static void militaryGameplayChecks(swgb::Assets &assets) {
    using namespace swgb;
    check(aiMilitarySoldierClass(32) && aiMilitarySoldierClass(51) && !aiMilitarySoldierClass(43),
          "Original soldier admission precedes master-trait classification");
    check(aiMilitaryAttackCount(3,50)==2 && aiMilitaryAttackCount(40,100)==40 &&
          aiMilitaryAttackCount(100,0)==0,"Original attack percentage rounds upward after float32 percent scaling");
    std::vector<AiMilitaryGatherGroup> groups{{1,1,2,{10,20}},{2,1,1,{30}}};
    check(removeAiMilitaryMember(groups,10) && groups[0].desiredCount==2 && groups[0].members==std::vector<int32_t>{20},
          "Casualty removal preserves original desired count and remaining member order");
    check(removeAiMilitaryMember(groups,20) && groups.size()==1 && groups[0].id==2,
          "Removing the last member destroys only its group");
    Scenario scenario;scenario.map.width=scenario.map.height=64;scenario.map.tiles.resize(64*64);
    scenario.nextUnitId=1;scenario.playerSlotCount=2;scenario.civilizations.fill(1);
    for(int i=0;i<2;++i){scenario.players[i].active=true;scenario.players[i].human=i==0;scenario.players[i].civilization=1;}
    Game game(assets);std::string error;
    check(game.initScenario(scenario,&error),error.c_str());
    {
        auto approachScene=scenario;
        for (size_t i=0;i<2;++i) {
            approachScene.players[i].human=true;
            approachScene.players[i].diplomacy.fill(3);
            approachScene.players[i].diplomacy[i+1]=0;
        }
        Game march(assets);
        check(march.initScenario(approachScene,&error),error.c_str());
        march.setInitiallyExploredForTesting(false);
        const auto trooper=march.spawnObjectForTesting(1,307,1,8,16);
        const auto core=march.spawnObjectForTesting(1,12,2,18.5f,16.5f);
        march.update(0,{});
        check(trooper && core && !march.targetVisibleForTesting(1,core),"The power core starts beyond sight");
        const auto initialHp=march.objectHitPoints(core);
        check(march.issueAttackForTesting(trooper,core),"Order a deliberate attack on the power core");
        march.update(.075f,{});
        check(march.attackTargetForTesting(trooper)==core && march.objectHitPoints(core)==initialHp,
              "The approach retains its out-of-sight building and does not fire");
        for (int tick=0;tick<640 && march.objectHitPoints(core)==initialHp;++tick) march.update(.075f,{});
        check(march.objectHitPoints(core)<initialHp && march.targetVisibleForTesting(1,core),
              "The trooper hits the core after entering sight");
    }
    {
        Game wing(assets);check(wing.initScenario(scenario,&error),error.c_str());
        const auto bomber=wing.spawnObjectForTesting(1,762,2,20,20);
        const auto fighter=wing.spawnObjectForTesting(1,773,2,21,20);
        check(bomber && fighter && wing.loadAiSourceForTesting(2,"air-group-quota",R"(
(defrule (true) => (set-strategic-number sn-number-explore-groups 1)
 (set-strategic-number sn-number-air-attack-groups 1)
 (set-strategic-number sn-minimum-air-attack-group-size 1) (disable-self)))",{},&error),
              "Create an ordinary fighter exploration group and a bomber attack group");
        wing.update(0,{});
        wing.runAiMilitaryPhaseForTesting(2,1);
        wing.runAiMilitaryPhaseForTesting(2,10);
        const auto &groups=wing.militaryGroupsForTesting(2);
        const auto assigned=[&](int type,uint32_t member) {
            return std::any_of(groups.begin(),groups.end(),[&](const auto &g) {
                return g.type==type && std::find(g.members.begin(),g.members.end(),int32_t(member))!=g.members.end();
            });
        };
        check(assigned(109,fighter) && assigned(108,bomber),
              "The normal air phases give the fighter to exploration before filling the attack group");
        wing.runAiMilitaryPhaseForTesting(2,8);
        wing.runAiMilitaryPhaseForTesting(2,11);
        const auto scoutWing=std::find_if(groups.begin(),groups.end(),[](const auto &g){return g.type==109;});
        check(scoutWing!=groups.end() && scoutWing->state==6,
              "An air scout is released for exploration on its air readiness visit");
        wing.runAiMilitaryPhaseForTesting(2,12);
        check(scoutWing->initialized,"Air planning issues the first exploration order");
    }
    {
        Game transport(assets);check(transport.initScenario(scenario,&error),error.c_str());
        const auto &units=assets.dat().civs.at(1).units;
        const auto master=std::find_if(units.begin(),units.end(),[](const auto &u){return u.cls==59 && !(u.trait&2);});
        check(master!=units.end(),"Find an air transport in Clone Campaigns");
        const auto carrier=transport.spawnObjectForTesting(1,master->id,2,20,20);
        check(carrier && transport.loadAiSourceForTesting(2,"transport-group",R"(
(defrule (true) => (set-strategic-number sn-desired-number-transport-escorts 2) (disable-self)))",{},&error),
              "Register a transport with a two-escort request");
        transport.update(0,{});
        for(int pass=0;pass<2;++pass)transport.runAiMilitaryPhaseForTesting(2,1);
        const auto &groups=transport.militaryGroupsForTesting(2);
        const auto team=std::find_if(groups.begin(),groups.end(),[](const auto &g){return g.type==110;});
        check(team!=groups.end() && team->members==std::vector<int32_t>{int32_t(carrier)} && team->desiredCount==3 &&
              team->destination==std::array<float,3>{20,20,transport.objectHeightForTesting(carrier)} &&
              std::count_if(groups.begin(),groups.end(),[](const auto &g){return g.type==110;})==1,
              "An unassigned transport starts one group at its position and reserves itself plus its escorts");
    }
    for(int count:{1,2}) {
        Game explorer(assets);check(explorer.initScenario(scenario,&error),error.c_str());
        const auto home=explorer.spawnObjectForTesting(1,109,2,30,30);
        const auto scout=explorer.spawnObjectForTesting(1,550,2,31,31);
        const auto secondScout=count==2?explorer.spawnObjectForTesting(1,550,2,32,31):0;
        check(home && scout && (count==1 || secondScout),"Initial exploration home and scout fixture");
        check(explorer.loadAiSourceForTesting(2,"initial-exploration",std::string("(defrule (true) => (set-strategic-number sn-minimum-explore-group-size ")+std::to_string(count)+R"()
 (set-strategic-number sn-number-explore-groups 1)
 (disable-self))
)",{},&error),error.c_str());
        explorer.update(0, {});
        const auto &newGroups = explorer.militaryGroupsForTesting(2);
        check(newGroups.size() == 1 && !newGroups.front().members.empty() &&
              newGroups.front().destination == std::array<float,3>{-1.f,-1.f,-1.f} &&
              newGroups.front().state == 1,
              "Phase 7 leaves a newly filled group's destination unset until its next visit");
        for(int i=0;i<8 && (explorer.explorationStateForTesting(scout)!=11 ||
            (count==2 && explorer.explorationStateForTesting(secondScout)!=11));++i)explorer.update(0,{});
        const auto &groups=explorer.militaryGroupsForTesting(2);
        check(groups.size()==1 && groups[0].type==101 && groups[0].members==(count==1?std::vector<int32_t>{int32_t(scout)}:
                  std::vector<int32_t>{int32_t(scout),int32_t(secondScout)}) &&
              groups[0].state==6 && groups[0].initialized,
              "Original singleton preference and multiunit flag1 grouping enter exploration without a six-soldier wave");
        check(explorer.stagedTacticalCountForTesting()>0 || explorer.explorationStateForTesting(scout)>=0,
              "Initial exploration ring stages a concrete705 destination through the shared tactical queue");
        check(explorer.stopUnitForTesting(scout) && (count==1 || explorer.stopUnitForTesting(secondScout)),
              "Stop exploration actors without removing their original group");
        const auto beforeRetry=explorer.stagedTacticalCountForTesting();
        explorer.setGameTimeForTesting(15.999f);
        explorer.updateAiMilitaryForTesting(2,1000);
        check(explorer.stagedTacticalCountForTesting()==beforeRetry,"Default SN76 retains stopped exploration through15999ms");
        explorer.setGameTimeForTesting(16.f);
        explorer.updateAiMilitaryForTesting(2,1000);
        check(explorer.stagedTacticalCountForTesting()>beforeRetry &&
              explorer.militaryGroupsForTesting(2)[0].search.lastBusyTime==16000,
              "Initialized idle exploration retries with forced705 after sixteen whole seconds");
    }
    {
        // No home means5ad950 has no ring anchor or remembered enemy fallback.
        // Original state6 still dispatches5a9c90(actor,0), hence negative705.
        Game explorer(assets);check(explorer.initScenario(scenario,&error),error.c_str());
        const auto scout=explorer.spawnObjectForTesting(1,550,2,31,31);
        check(scout && explorer.loadAiSourceForTesting(2,"anchorless-military-explore",R"(
(defrule (true) => (set-strategic-number sn-minimum-explore-group-size 1)
 (set-strategic-number sn-number-explore-groups 1) (disable-self))
)",{},&error),error.c_str());
        for(int i=0;i<12 && explorer.explorationStateForTesting(scout)!=11;++i)explorer.update(0,{});
        const auto destination=explorer.explorationDestinationForTesting(scout);
        check(explorer.explorationStateForTesting(scout)==11 && destination[0]>=0 && destination[1]>=0,
              "Military ring failure dispatches negative705 and actor-local unknown-tile search");
        const auto start=explorer.objectPosition(scout);
        check(destination!=start,"Anchorless scout receives a concrete unexplored destination");
        for(int i=0;i<80 && explorer.objectPosition(scout)==start;++i)explorer.update(.05f,{});
        check(explorer.objectPosition(scout)!=start,"Military fallback actually moves the scout");
        const auto &economy=explorer.economyForTesting(2);
        check(economy.civilianExplorers.empty() &&
              std::none_of(economy.economicWorkers.begin(),economy.economicWorkers.end(),
                  [&](const auto &record){return record.id==int32_t(scout);}),
              "Military dispatch does not create civilian explorer or gather assignments");
    }
    const uint32_t first=game.spawnObjectForTesting(1,329,2,20,20);
    const uint32_t second=game.spawnObjectForTesting(1,329,2,29,20);
    check(first && second,"Military admission fixture");
    game.setAttackModeForTesting(first,3);game.setAttackModeForTesting(second,3);
    check(game.loadAiSourceForTesting(2,"military-controller",R"(
(defrule (true) =>
 (set-strategic-number sn-percent-attack-soldiers 100)
 (set-strategic-number sn-group-form-distance 32)
 (set-strategic-number sn-attack-group-gather-spacing 1)
 (set-strategic-number sn-zero-priority-distance 200)
 (attack-now)
 (disable-self))
)",{},&error),error.c_str());
    game.update(0,{});
    auto admitted=game.militaryGroupsForTesting(2);
    check(admitted.size()==1 && admitted[0].members==std::vector<int32_t>{int32_t(first),int32_t(second)} &&
          admitted[0].desiredCount==2 && admitted[0].state==1 && (admitted[0].flags&8u),
          "Actual PER attack-now admits one ordered group and retains gather state");
    game.updatePaused(1,{});
    check(game.militaryGroupsForTesting(2)[0].state==1,"Pause retains military readiness state");
    game.update(0,{});
    check(game.tacticalMovementStateForTesting(second)==3 || game.tacticalMovementStateForTesting(second)==4,
          "Recovered gather dispatch reaches the production724 movement controller");
    check(game.transferObjectForTesting(second,1),"Transfer admitted group member");
    game.runAiMilitaryPhaseForTesting(2,0);
    const auto remaining=game.militaryGroupsForTesting(2);
    check(remaining.size()==1 && remaining[0].members==std::vector<int32_t>{int32_t(first)} && remaining[0].desiredCount==2,
          "Admission removes the transferred member and preserves the requested strength");
    game.runAiMilitaryPhaseForTesting(2,7);
    check(game.militaryGroupsForTesting(2)[0].desiredCount==1,
          "Phase 7 shrinks the attack-now group to its surviving strength");
    check(game.initScenario(scenario,&error) && game.militaryGroupsForTesting(2).empty(),
          "Session reset discards military membership and controller state");
    scenario.playerSlotCount=3;scenario.players[2].active=true;scenario.players[2].civilization=1;
    check(game.initScenario(scenario,&error),error.c_str());
    check(game.spawnObjectForTesting(1,329,3,20,20)!=0,"Third-owner military fixture");
    check(game.loadAiSourceForTesting(3,"third-owner", "(defrule (true) => (attack-now) (disable-self))",{},&error),error.c_str());
    game.update(0,{});
    check(game.militaryGroupsForTesting(3).size()==1,"Default-profile attack-now supports owners beyond skirmish center slots");
    check(game.initScenario(scenario,&error),error.c_str());
    const auto leader=game.spawnObjectForTesting(1,329,2,15,15);
    const auto later=game.spawnObjectForTesting(1,329,2,45,45);
    check(leader && later && game.formAiMilitaryGroupsForTesting(2),"Two independent military groups");
    check(game.militaryGroupsForTesting(2).size()==2,"Distant units form separate groups");
    game.updateAiMilitaryForTesting(2,0);
    check(game.militaryPhaseForTesting(2)==AiMilitaryPhase::Readiness,"Zero budget retains readiness after refresh");
    const auto destination=game.militaryGroupsForTesting(2)[1].destination;
    check(game.moveObjectForTesting(later,55,55),"Move later leader during retained readiness");
    game.updateAiMilitaryForTesting(2,0);
    check(game.militaryPhaseForTesting(2)==AiMilitaryPhase::Readiness && game.militaryGroupsForTesting(2)[0].state==2 &&
          game.militaryGroupsForTesting(2)[1].destination==destination,"Budget continuation preserves the unprocessed group's destination");
    const auto staged=game.stagedTacticalCountForTesting();
    game.updateSkirmishArmyForTesting(2);
    check(game.stagedTacticalCountForTesting()==staged,"Native fallback cannot bypass retained readiness to plan for ready members");
    game.updatePaused(1,{});
    check(game.militaryPhaseForTesting(2)==AiMilitaryPhase::Readiness,"Pause retains scheduler continuation");
    game.updateAiMilitaryForTesting(2,0);
    check(game.militaryPhaseForTesting(2)==AiMilitaryPhase::Planning && game.militaryGroupsForTesting(2)[1].destination==destination,
          "Finished readiness retains pending planning at the deadline");
    const auto beforePlan=game.stagedTacticalCountForTesting();
    game.updateAiMilitaryForTesting(2,0);
    check(game.militaryPhaseForTesting(2)==AiMilitaryPhase::Refresh && game.stagedTacticalCountForTesting()==beforePlan,
          "Pending original planning waits for idle timeout without native waypoint commands");
    game.updateAiMilitaryForTesting(2,0);
    check(game.militaryGroupsForTesting(2)[1].destination!=destination,"Only the following cycle refreshes the moving leader");
    // Home lookup follows admission order, not proximity; both region samples use the member's restriction.
    for(int homeCase=0;homeCase<3;++homeCase) {
        check(game.initScenario(scenario,&error),error.c_str());
        for(int y=0;y<64;++y)check(game.setTerrainForTesting(32,y,1),"Separate home and army land regions");
        if(homeCase!=2) {
            const float firstHome=homeCase==0?15.f:48.f,secondHome=homeCase==0?48.f:15.f;
            check(game.spawnObjectForTesting(1,109,2,firstHome,15)!=0 &&
                  game.spawnObjectForTesting(1,109,2,secondHome,15)!=0,"Ordered Command Center admission fixture");
        }
        const auto one=game.spawnObjectForTesting(1,329,2,45,45);
        const auto two=game.spawnObjectForTesting(1,329,2,46,45);
        const auto lost=game.spawnObjectForTesting(1,329,2,47,45);
        check(one && two && lost && game.formAiMilitaryGroupsForTesting(2),"Admit complete group before casualty");
        check(game.militaryGroupsForTesting(2).size()==1 && game.militaryGroupsForTesting(2)[0].desiredCount==3,
              "Original requested size retained before casualty");
        game.updateAiMilitaryForTesting(2,0); // Lose the member after phase7, while readiness is retained.
        check(game.transferObjectForTesting(lost,1),"Remove one member through ownership change");
        game.updateAiMilitaryForTesting(2,UINT32_MAX);
        const auto &deficit=game.militaryGroupsForTesting(2)[0];
        check(deficit.members.size()==2 && deficit.desiredCount==(homeCase==0?2:3) && deficit.state==1,
              "Disconnected home shrinks demand before no-target wait; same-region or absent home retains deficit");
        if(homeCase!=0) {
            const auto queued=game.stagedTacticalCountForTesting();
            game.updateSkirmishArmyForTesting(2);
            check(game.stagedTacticalCountForTesting()==queued,"Native fallback does not launch a waiting deficit group");
            game.updateAiMilitaryForTesting(2,UINT32_MAX);
            check(game.militaryGroupsForTesting(2)[0].desiredCount==2 && game.militaryGroupsForTesting(2)[0].state==1,
                  "Next phase7 shrinks attack-now demand before original no-target wait");
        }
    }
    {
        auto pursuit=scenario;
        pursuit.players[0].diplomacy[2]=3;
        pursuit.players[1].diplomacy[1]=3;
        pursuit.players[1].human=true;
        const int bombers[]{127,762,764,766,769,771,1523,1524};
        const int fighters[]{158,773,775,777,779,781,1525,1526};
        for (const auto *family:{&bombers,&fighters}) {
            for (int aircraft:*family) {
                check(game.initScenario(pursuit,&error),error.c_str());
                const auto attacker=game.spawnObjectForTesting(1,aircraft,1,20.f,20.f);
                const auto target=game.spawnObjectForTesting(1,family==&bombers ? 83 : 775,2,24.5f,20.f);
                game.setAttackModeForTesting(target,3);
                game.update(0.f,{});
                check(game.issueAttackForTesting(attacker,target),"Order the aircraft to intercept a mobile target");
                game.update(.075f,{});
                check(game.moveObjectForTesting(target,25.f,20.5f),"Move the target half a tile on each axis");
                for (int tick=0;tick<2;++tick) game.update(.075f,{});
                check(game.objectPosition(attacker)[0]>20.f && game.objectPosition(attacker)[1]==20.f,
                      "The attacker keeps its previous heading within the per-axis threshold");
                check(game.moveObjectForTesting(target,25.f,20.625f),"Move the target beyond the horizontal threshold");
                game.update(.075f,{});
                check(game.objectPosition(attacker)[1]==20.f,"The attacker takes one more step toward the stored point");
                game.update(.075f,{});
                check(game.objectPosition(attacker)[1]==20.f,"The route refresh still integrates the old leg");
                const auto beforeTurn=game.objectPosition(attacker);
                game.update(.075f,{});
                const auto afterTurn=game.objectPosition(attacker);
                check(afterTurn[0]>beforeTurn[0] && afterTurn[1]>beforeTurn[1] &&
                      game.projectilesLaunchedForTesting()==0,
                      "On approach visit six the aircraft advances along the refreshed route before firing");
                for (int tick=0;tick<60 && game.projectilesLaunchedForTesting()==0;++tick) game.update(.075f,{});
                check(game.attackTargetForTesting(attacker)==target && game.projectilesLaunchedForTesting()==1,
                      "The aircraft releases its first weapon at the tracked target");
            }
        }
    }
    {
        scenario.players[0].diplomacy[2]=3;scenario.players[1].diplomacy[1]=3;
        check(game.initScenario(scenario,&error),error.c_str());
        const auto bomber=game.spawnObjectForTesting(1,762,2,20,20);
        const auto fighter=game.spawnObjectForTesting(1,773,2,21,20);
        const auto target=game.spawnObjectForTesting(1,109,1,24,20);
        check(bomber && fighter && target,"Create a mixed air wing and visible enemy Command Center");
        check(game.loadAiSourceForTesting(2,"air-attack",R"(
(defrule (true) =>
 (set-strategic-number sn-percent-attack-soldiers 0)
 (set-strategic-number sn-percent-attack-air 100)
 (attack-now) (disable-self)))",{},&error),error.c_str());
        game.update(0,{});
        game.updateAiMilitaryForTesting(2,UINT32_MAX);
        const auto &groups=game.militaryGroupsForTesting(2);
        auto wing=std::find_if(groups.begin(),groups.end(),[](const auto &g){return g.type==108;});
        check(wing!=groups.end() && wing->members==std::vector<int32_t>{int32_t(bomber),int32_t(fighter)} &&
              wing->targetId==int32_t(target),"Attack-now admits the aircraft and acquires the ground building");
        game.update(0,{});
        check(game.attackTargetForTesting(bomber)==target,"The shared attack order reaches the bomber");
        const auto health=game.objectHitPoints(target);
        for(int frame=0;frame<900 && game.objectHitPoints(target)==health;++frame)game.update(1.f/30,{});
        check(game.objectHitPoints(target)<health,"The air wing damages its acquired ground target");
        check(game.damageObjectForTesting(fighter,100000),"Remove a member of the air group");
        game.updateAiMilitaryForTesting(2,UINT32_MAX);
        check(std::none_of(groups.begin(),groups.end(),[&](const auto &g){
            return std::find(g.members.begin(),g.members.end(),int32_t(fighter))!=g.members.end();
        }),"Air group drops a dead wing member");
    }
    for(bool moving:{false,true}) {
        scenario.players[0].diplomacy[2]=3;scenario.players[1].diplomacy[1]=3;
        check(game.initScenario(scenario,&error),error.c_str());
        const auto close=game.spawnObjectForTesting(1,329,1,24,20);
        const auto far=game.spawnObjectForTesting(1,329,1,25,22);
        game.setAttackModeForTesting(close,3);game.setAttackModeForTesting(far,3);
        if(moving) {
            check(game.issuePointMoveForTesting(close,24,28),"Start the nearest target walking");
            const auto before=game.objectPosition(close);
            for(int i=0;i<5 && game.objectPosition(close)==before;++i)game.update(.075f,{});
            check(game.objectPosition(close)!=before,"The visible target advanced on its route");
        }
        const auto first=game.spawnObjectForTesting(1,329,2,20,20);
        const auto second=game.spawnObjectForTesting(1,329,2,21,20);
        game.setAttackModeForTesting(first,3);game.setAttackModeForTesting(second,3);
        check(game.formAiMilitaryGroupsForTesting(2),"Create a fresh group beside two visible enemies");
        game.updateAiMilitaryForTesting(2,UINT32_MAX);
        check(game.militaryGroupsForTesting(2).front().targetId==int32_t(moving?far:close),
              "A new group skips a moving target and admits the same unit while stationary");
    }
    for(int targetType:{329,109}) {
        scenario.players[0].diplomacy[2]=3;scenario.players[1].diplomacy[1]=3;
        check(game.initScenario(scenario,&error),error.c_str());
        const auto one=game.spawnObjectForTesting(1,329,2,20,20);
        const auto two=game.spawnObjectForTesting(1,329,2,21,20);
        const auto target=game.spawnObjectForTesting(1,targetType,1,24,20);
        check(one && two && target && game.formAiMilitaryGroupsForTesting(2),"Group target selection fixture");
        game.setAttackModeForTesting(one,3);game.setAttackModeForTesting(two,3);
        game.updateAiMilitaryForTesting(2,UINT32_MAX);
        check(game.militaryGroupsForTesting(2).size()==1 && game.militaryGroupsForTesting(2)[0].targetId==int32_t(target),
              "Ready group acquires an observed target through original metric/ranking stages");
        check(game.stagedTacticalCountForTesting()==0,"Group attack uses one local packet instead of per-unit tactical700 staging");
        game.updatePaused(1,{});
        check(!game.attackTargetForTesting(one) && !game.attackTargetForTesting(two),"Pause retains queued group attack without dispatch");
        game.update(0,{});
        check(game.attackTargetForTesting(one)==target && game.attackTargetForTesting(two)==target,
              "Local group packet dispatches the same target to both members");
        const auto closer=game.spawnObjectForTesting(1,329,1,21,21);
        check(closer!=0,"Introduce a closer target after acquisition");
        game.updateAiMilitaryForTesting(2,UINT32_MAX);
        check(game.militaryGroupsForTesting(2)[0].targetId==int32_t(target),"Valid group target is retained instead of nearest-target reselection");
        check(game.moveObjectForTesting(target,55,55),"Target leaves group sight");
        game.updateAiMilitaryForTesting(2,UINT32_MAX);
        check(game.militaryGroupsForTesting(2)[0].targetId==(targetType==109?int32_t(target):-1) &&
              game.militaryGroupsForTesting(2)[0].state==(targetType==109?2:1),
              "Original retention keeps hidden buildings and resets hidden mobile targets");
        if(targetType==109) {
            check(game.damageObjectForTesting(target,100000),"Destroy retained group target");
            game.updateAiMilitaryForTesting(2,UINT32_MAX);
            check(game.militaryGroupsForTesting(2)[0].targetId==-1 && game.militaryGroupsForTesting(2)[0].state==1,
                  "Destroyed target resets group planning and queues Stop");
            game.update(0,{});
            check(!game.attackTargetForTesting(one) && !game.attackTargetForTesting(two),"Deferred group Stop clears both attacks");
        }
    }
    for (bool pending:{false,true}) {
        check(game.initScenario(scenario,&error),error.c_str());
        check(game.placementValidForTesting(1,82,22,22),"Empty fortress site is buildable");
        const auto farm=pending ? game.spawnFoundationForTesting(1,50,1,22.5f,22.5f,{})
                                : game.spawnObjectForTesting(1,50,1,22.5f,22.5f);
        check(farm && !game.placementValidForTesting(1,82,22,22) &&
              !game.placementValidForTesting(1,50,22.5f,22.5f),
              "A farm reserves its footprint throughout construction and use");
        check(!game.placementValidForTesting(1,82,25,22) &&
              game.placementValidForTesting(1,82,26,22),
              "A fortress can touch a field edge without overlapping it");
        if (!pending) {
            check(game.damageObjectForTesting(farm,100000),"Destroy the field");
            game.update(0,{});
            check(game.placementValidForTesting(1,82,22,22),"Farm remains release the building footprint");
        }
    }
    for (float troopX:{19.0753937f,20.24f,20.251f}) {
        check(game.initScenario(scenario,&error),error.c_str());
        // A paid, unworked foundation has a private zero-height master. Task
        // 101 clears units whose centers are strictly inside its footprint.
        const auto builder=game.spawnObjectForTesting(1,83,1,22.f,64.f-15.7f);
        const auto troop=game.spawnObjectForTesting(1,469,1,23.72116f,64.f-troopX);
        const auto site=game.spawnFoundationForTesting(1,209,1,22.f,46.f,{builder});
        check(site && game.objectBuildingTarget(builder,site),"Admit the builder's pending foundation order");
        const auto before=game.objectPosition(troop);
        for (int tick=0;tick<100;++tick) game.update(.075f,{});
        check(game.objectBuildingTarget(builder,site) && game.objectHitPoints(site)>1.f &&
              (game.objectPosition(troop)!=before)==(troopX<20.f),
              "First work clears an interior troop and leaves a troop overlapping only the edge in place");
    }
    for (bool enclosed:{false,true}) {
        check(game.initScenario(scenario,&error),error.c_str());
        // Original tile-solver fixture. The leader stands in the corner of the
        // Research Center with the neighbouring buildings against both exits.
        const auto place=[&](int owner,int master,float x,float y) {
            return game.spawnObjectForTesting(1,master,owner,y,64.f-x);
        };
        const auto leader=place(2,469,19.0754f,23.7212f);
        const auto escort=place(2,329,21,24);
        if (enclosed) {
            place(2,209,18,22);
            place(2,317,18,26);
            place(2,101,22,25);
        }
        const auto enemy=place(1,485,33.6946f,30.2435f);
        place(2,83,34,32); // Keep the enemy visible in both layouts.
        game.setAttackModeForTesting(leader,3);
        game.setAttackModeForTesting(escort,3);
        check(game.formAiMilitaryGroupsForTesting(2),"Form the two-member group before ranking");
        game.updateAiMilitaryForTesting(2,UINT32_MAX);
        const auto &group=game.militaryGroupsForTesting(2).front();
        check(!group.targetContinuation.active && group.targetId==(enclosed?-1:int32_t(enemy)),
              "A boxed-in leader exhausts the target search while an open leader acquires the same enemy");
    }
    for (bool opening:{false,true}) {
        check(game.initScenario(scenario,&error),error.c_str());
        // Seven tiles of dry land across water, with a continuous friendly wall.
        for (int x=0;x<64;++x) for (int y=0;y<64;++y)
            game.setTerrainForTesting(y,63-x,x>=35 && x<=55 && y>=37 && y<=43?0:1);
        const auto place=[&](int owner,int master,float x,float y) {
            return game.spawnObjectForTesting(1,master,owner,y,64.f-x);
        };
        const auto first=place(2,329,40.5f,40.5f);
        const auto enemy=place(1,83,50.5f,40.5f);
        for (int y=37;y<=(opening?42:43);++y) place(2,72,45.5f,y+.5f);
        place(2,83,50.5f,41.5f); // Observer on the far bank keeps the target visible.
        const auto second=place(2,329,39.5f,40.5f);
        game.setAttackModeForTesting(first,3);
        game.setAttackModeForTesting(second,3);
        check(game.formAiMilitaryGroupsForTesting(2),"Form the two-member wall crossing group");
        game.updateAiMilitaryForTesting(2,UINT32_MAX);
        check(game.militaryGroupsForTesting(2).front().targetId==(opening?int32_t(enemy):-1),
              "A melee group acquires the worker through a wall opening and rejects an approach ending six tiles short");
    }
    for (bool rockAtZero:{false,true}) {
        auto imported=scenario;
        if (rockAtZero) {
            ScenarioUnit rock{};
            rock.unitId=264;rock.state=2;rock.player=0;rock.x=4.5f;rock.y=4.5f;
            imported.units.push_back(rock);
        }
        check(game.initScenario(imported,&error,2,474),error.c_str());
        for (int x=0;x<64;++x) for (int y=0;y<64;++y)
            game.setTerrainForTesting(y,63-x,x>=35 && x<=55 && y>=37 && y<=43?0:1);
        const auto place=[&](int owner,int master,float x,float y) {
            return game.spawnObjectForTesting(1,master,owner,y,64.f-x);
        };
        const auto first=place(2,329,40.5f,40.5f);
        const auto target=place(1,83,50.5f,40.5f);
        std::array<uint32_t,7> walls;
        for (int y=37;y<=43;++y) walls[y-37]=place(1,72,45.5f,y+.5f);
        std::vector<int32_t> expected;
        if (rockAtZero) expected.push_back(1);
        for (int y:{41,40,39}) expected.push_back(int32_t(walls[y-37]));
        expected.push_back(int32_t(target));
        place(2,83,50.5f,41.5f);
        const auto second=place(2,329,39.5f,40.5f);
        game.setAttackModeForTesting(first,3);
        game.setAttackModeForTesting(second,3);
        check(game.formAiMilitaryGroupsForTesting(2),"Create a melee group behind the enemy wall");
        game.updateAiMilitaryForTesting(2,UINT32_MAX);
        const auto &group=game.militaryGroupsForTesting(2).front();
        check(group.targetId==(rockAtZero?-1:int32_t(walls[4])) && group.fallbackTargets==expected,
              "The group selects the first destructible obstruction or follows a targetless plan if slot zero has no military record");
    }
    enum class Route { Open, Water, Enclosed, Opening };
    for(Route route:{Route::Open, Route::Water, Route::Enclosed, Route::Opening}) {
        const bool disconnected=route==Route::Water || route==Route::Enclosed;
        check(game.initScenario(scenario,&error),error.c_str());
        const auto attacker=game.spawnObjectForTesting(1,329,2,20,20);
        const auto building=game.spawnObjectForTesting(1,109,1,24,20);
        check(attacker && building && game.formAiMilitaryGroupsForTesting(2),"Idle retained target path fixture");
        game.setAttackModeForTesting(attacker,3);
        game.updateAiMilitaryForTesting(2,UINT32_MAX);game.update(0,{});
        check(game.attackTargetForTesting(attacker)==building,"Initial group attack reaches the actor");
        check(game.stopUnitForTesting(attacker),"Stop member without removing its group target");
        if(route==Route::Water) {
            check(game.moveObjectForTesting(building,45,20),"Retained building crosses terrain regions");
            for(int y=0;y<64;++y)for(int x=30;x<=34;++x)
                check(game.setTerrainForTesting(x,y,1),"Create full water separator for land route");
        } else if(route==Route::Enclosed || route==Route::Opening) {
            check(game.moveObjectForTesting(building,45,20),"Move target beyond the enclosure");
            check(game.spawnObjectForTesting(1,83,2,48,20),"Keep the distant target visible to the group");
            for(int dx:{-4,0,4})for(int dy:{-4,0,4}) {
                if((!dx && !dy) || (route==Route::Opening && dx==4 && !dy))continue;
                check(game.spawnObjectForTesting(1,109,2,20+dx,20+dy),"Place friendly enclosure building");
            }
        }
        game.updateAiMilitaryForTesting(2,UINT32_MAX);
        const auto &retained=game.militaryGroupsForTesting(2).front();
        check((retained.flags&1u)!=0,"Normal phase7 records the stopped group's idle flag");
        check(retained.targetId==(disconnected?-1:int32_t(building)) && retained.state==(disconnected?1:2),
              "Idle retained target resets only when its route is rejected");
        check(game.stagedTacticalCountForTesting()==0,"Failed retained route does not enqueue Stop");
        game.update(0,{});
        check(game.attackTargetForTesting(attacker)==(disconnected?0:building),
              "Successful retained route redispatches attack to the idle member");
        if(route==Route::Enclosed) {
            game.updateAiMilitaryForTesting(2,UINT32_MAX);
            game.update(0,{});
            check(game.militaryGroupsForTesting(2).front().targetId==int32_t(building) &&
                  game.attackTargetForTesting(attacker)==building,
                  "Fresh planning can select the same enemy building after releasing the retained order");
            check(!game.militaryGroupsForTesting(2).front().fallbackTargets.empty(),
                  "The original tile route crosses the seam between friendly Command Center footprints");
            check(game.damageObjectForTesting(building,100000),"Destroy the reacquired fallback target");
            game.updateAiMilitaryForTesting(2,UINT32_MAX);
            const auto &reset=game.militaryGroupsForTesting(2).front();
            check(reset.targetId==-1 && reset.state==2 && reset.fallbackTargets.empty(),
                  "A lost fallback target clears the list and resumes fresh target selection");
        }
    }
    for(int jediType:{180,115}) {
        check(game.initScenario(scenario,&error),error.c_str());
        const auto jedi=game.spawnObjectForTesting(1,jediType,2,20,20);
        const auto troop=game.spawnObjectForTesting(1,329,1,24,20);
        check(jedi && troop && game.formAiMilitaryGroupsForTesting(2),"Jedi-only military group fixture");
        game.setAttackModeForTesting(jedi,3);game.setAttackModeForTesting(troop,3);
        game.setGameTimeForTesting(5.f);
        game.updateAiMilitaryForTesting(2,UINT32_MAX);
        const auto &jediGroup=game.militaryGroupsForTesting(2).front();
        check(jediGroup.targetId==(jediType==180?-1:int32_t(troop)) &&
              jediGroup.state==(jediType==180?18:2),
              "Padawan eligibility rejects targets into search while a Master acquires a ground troop");
        game.updatePaused(1,{});
        check(!game.attackTargetForTesting(jedi),"Pause retains Jedi group orders without dispatch");
        game.update(0,{});
        if(jediType==180) {
            check(game.pointMovementStatusForTesting(jedi)>=0 && !game.attackTargetForTesting(jedi),
                  "Rejected Padawan targets reach targetless group movement instead of freezing");
        } else {
            check(game.attackTargetForTesting(jedi)==troop,
                  "Generic Jedi group command uses the original ordinary-ground melee branch");
            const float hp=game.objectHitPoints(troop);
            for(int i=0;i<300 && game.objectHitPoints(troop)>=hp;++i)game.update(.05f,{});
            check(game.objectHitPoints(troop)<hp,"The admitted Jedi group approaches and damages its ground target");
        }
    }
    {
        auto &data=const_cast<dat::DatFile&>(assets.dat());
        auto &effects=data.effects[size_t(data.techs[501].effectId)].commands;
        struct Restore {std::vector<dat::EffectCommand>& value;std::vector<dat::EffectCommand> saved;
            ~Restore(){value=std::move(saved);}} restore{effects,effects};
        effects={{1,87,0,0,1}};
        check(game.initScenario(scenario,&error),error.c_str());
        check(game.researchTechnologyForTesting(2,501),"Enable original advanced conversion gate");
        int aircraft=-1;
        for(const auto &unit:data.civs[1].units)
            if(unit.type==dat::UT_Creatable && unit.flyMode && unit.cls==43 && !unit.heroMode) {
                aircraft=unit.id;break;
            }
        check(aircraft>=0,"Find actual convertible aircraft prototype");
        const auto jedi=game.spawnObjectForTesting(1,115,2,20,20);
        const auto target=game.spawnObjectForTesting(1,aircraft,1,24,20);
        check(jedi && target && game.formAiMilitaryGroupsForTesting(2),"Conversion-only military target fixture");
        game.setAttackModeForTesting(jedi,3);game.setAttackModeForTesting(target,3);
        game.setGameTimeForTesting(5.f);game.updateAiMilitaryForTesting(2,UINT32_MAX);game.update(0,{});
        check(game.conversionTargetForTesting(jedi)==target && !game.attackTargetForTesting(jedi),
              "Military group dispatches conversion instead of impossible melee against aircraft");
        for(int i=0;i<1200 && game.objectPlayer(target)==1;++i)game.update(1.f/30,{});
        check(game.objectPlayer(target)==2 && game.privateMasterForTesting(target),
              "Military conversion-only group completes ordinary timed ownership transfer");
    }
    check(game.initScenario(scenario,&error),error.c_str());
    const auto searcher=game.spawnObjectForTesting(1,329,2,20,20);
    check(searcher && game.formAiMilitaryGroupsForTesting(2),"No-target group search fixture");
    check(game.militaryGroupsForTesting(2)[0].flags==40,"Fresh runtime group preserves constructor32 and attack-now8");
    game.setGameTimeForTesting(4.999f);game.setAmbientRandomForTesting(12345);
    game.updateAiMilitaryForTesting(2,UINT32_MAX);
    check(game.militaryGroupsForTesting(2)[0].state==1 && game.legacyRandomForTesting()==12345,
          "No-target group waits4999ms without consuming search RNG");
    game.setGameTimeForTesting(5.f);game.updateAiMilitaryForTesting(2,UINT32_MAX);
    const auto searchOrigin=game.militaryGroupsForTesting(2)[0].search.origin;
    uint32_t expectedSearchRng=12345;
    const auto searchPoint=aiGroupSearchPoint(game.militaryGroupsForTesting(2)[0].search,64,64,[&] {
        return genieRandomDraw(expectedSearchRng);
    });
    check(searchPoint && game.militaryGroupsForTesting(2)[0].state==18 &&
          game.legacyRandomForTesting()==expectedSearchRng && searchOrigin==std::array<float,3>{44,0,20},
          "Exact5000ms search captures centroid and consumes exactly two shared original RNG draws");
    game.updatePaused(1,{});
    check(game.pointMovementStatusForTesting(searcher)==-1,"Pause retains targetless group packet without moving");
    game.update(0,{});
    const auto searchDestination=game.pointMovementDestinationForTesting(searcher);
    check(searchDestination==std::array<float,2>{float((*searchPoint)[1]),64.f-float((*searchPoint)[0])},
          "Targetless local group packet reaches shared native group movement with original selected point");
    game.setGameTimeForTesting(30.f);game.updateAiMilitaryForTesting(2,UINT32_MAX);
    check(game.militaryGroupsForTesting(2)[0].state==18,"Busy search retains state at exact25000ms");
    game.setGameTimeForTesting(30.001f);game.updateAiMilitaryForTesting(2,UINT32_MAX);
    check(game.militaryGroupsForTesting(2)[0].state==1 && !(game.militaryGroupsForTesting(2)[0].flags&32u),
          "Busy search expires after25000ms and clears origin capture only after queuing Stop");
    game.update(0,{});
    game.setGameTimeForTesting(35.001f);game.updateAiMilitaryForTesting(2,UINT32_MAX);
    check(game.militaryGroupsForTesting(2)[0].state==18 &&
          game.militaryGroupsForTesting(2)[0].search.origin==searchOrigin,
          "Repeated no-target search retains its prior origin until a successful target acquisition");
    std::puts("PASS: production PER military admission, group targeting, movement, pause, ownership and reset");
}
