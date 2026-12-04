// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
// Original 481560: no member default task ->481860 movement; task7 ->481ed0.
[[gnu::noinline]] static void groupDefaultTaskGameplayChecks(swgb::Assets &assets) {
    const auto makeGame=[&] {
        swgb::Scenario s;s.map.width=s.map.height=64;s.map.tiles.resize(64*64);
        s.nextUnitId=1;s.playerSlotCount=2;s.civilizations.fill(1);
        for(size_t p=0;p<s.players.size();++p) {
            s.players[p].active=p<2;s.players[p].human=true;s.players[p].civilization=1;
            s.players[p].diplomacy.fill(3);if(p<2)s.players[p].diplomacy[p+1]=0;
        }
        auto g=std::make_unique<swgb::Game>(assets);std::string error;
        check(g->initScenario(s,&error),error.c_str());return g;
    };
    {
        auto game=makeGame();auto &g=*game;
        const auto rear=g.spawnObjectForTesting(1,307,1,8,11);
        const auto lead=g.spawnObjectForTesting(1,307,1,13,12);
        const auto artillery=g.spawnObjectForTesting(1,691,1,10,14);
        const auto target=g.spawnObjectForTesting(1,87,2,38,12);
        for (auto id:{rear,lead,artillery,target}) g.setAttackModeForTesting(id,3);
        g.update(0,{});
        const float initialHP=g.objectHitPoints(target);
        check(g.issueGroupAttackForTesting({rear,lead,artillery},target),"Ground group accepts its building attack order");
        const auto group=g.marchGroupForTesting(rear);
        check(group && g.marchGroupForTesting(lead)==group && g.marchGroupForTesting(artillery)==group &&
              !g.attackTargetForTesting(rear) && !g.attackTargetForTesting(artillery),
              "Distant ranks retain one group attack until a rank enters its release distance");
        bool artilleryReleased=false,troopsReleased=false;
        for (int tick=0;tick<1100;++tick) {
            g.update(.075f,{});
            const bool rearEngaged=g.attackTargetForTesting(rear)==target;
            const bool leadEngaged=g.attackTargetForTesting(lead)==target;
            check(rearEngaged==leadEngaged,"Members of the same formation rank engage on the same update");
            if (!leadEngaged && g.attackTargetForTesting(artillery)==target) artilleryReleased=true;
            if (leadEngaged) troopsReleased=true;
            if (troopsReleased && g.objectHitPoints(target)<initialHP) break;
        }
        check(artilleryReleased && troopsReleased && g.objectHitPoints(target)<initialHP,
              "The long-range rank engages first and the marching infantry follow into combat");
    }
    {
        auto game=makeGame();auto &g=*game;
        const auto first=g.spawnObjectForTesting(1,702,1,12,12);
        const auto second=g.spawnObjectForTesting(1,702,1,12,14);
        const auto target=g.spawnObjectForTesting(1,87,2,36,12);
        check(first && second && target,"Create actual anti-air and Troop Center assets");
        for(auto id:{first,second,target})g.setAttackModeForTesting(id,3);
        g.update(0,{});
        check(!g.canAttackTargetForTesting(first,target),"Anti-air still cannot damage ground buildings");
        const float hp=g.objectHitPoints(target);
        check(g.issueGroupAttackForTesting({first,second},target),"No default task uses original group movement fallback");
        g.updatePaused(5,{});
        check(g.objectPosition(first)[0]==12,"Paused fallback movement does not advance");
        for(int i=0;i<180;++i)g.update(1.f/30,{});
        check(g.objectPosition(first)[0]>14 && g.objectPosition(second)[0]>14,
              "Both rejected attackers move toward the target instead of remaining idle");
        check(g.attackTargetForTesting(first)==0 && g.attackTargetForTesting(second)==0 &&
              g.objectHitPoints(target)==hp,"Movement fallback never grants a ground attack");
    }
    {
        auto game=makeGame();auto &g=*game;
        const auto aa=g.spawnObjectForTesting(1,702,1,12,12);
        const auto troop=g.spawnObjectForTesting(1,329,1,13,15);
        const auto nearby=g.spawnObjectForTesting(1,702,1,32,12);
        const auto target=g.spawnObjectForTesting(1,87,2,36,12);
        for(auto id:{aa,troop,nearby,target})g.setAttackModeForTesting(id,3);
        g.update(0,{});
        check(g.issueGroupAttackForTesting({aa,troop,nearby},target),"Mixed group finds a ground-attack task");
        check(g.attackTargetForTesting(troop)==target,"Valid attack dispatch is retained");
        for(int i=0;i<60;++i)g.update(1.f/30,{});
        check(g.objectPosition(aa)[0]>12 && !g.attackTargetForTesting(aa),
              "Distant anti-air accompanies the attack without acquiring a ground target");
        check(g.objectPosition(nearby)[0]>32 &&
              !g.attackTargetForTesting(nearby),"An independent anti-air trooper approaches the ground object without acquiring an attack");
    }
    {
        auto game=makeGame();auto &g=*game;
        const auto aa=g.spawnObjectForTesting(1,702,1,32,12);
        const auto target=g.spawnObjectForTesting(1,87,2,36,12);
        g.setAttackModeForTesting(aa,3);
        g.setAttackModeForTesting(target,3);
        g.update(0,{});
        const float initialHP=g.objectHitPoints(target);
        check(g.issueGroupAttackForTesting({aa},target) && g.tacticalMovementStateForTesting(aa)==3 &&
              g.objectTaskReferencesForTesting(target)==1,
              "An individual no-task order installs a movement reference to the clicked building");
        for (int i=0;i<240;++i) g.update(1.f/30,{});
        check(g.objectPosition(aa)[0]>32 && g.objectPosition(aa)[0]<36 &&
              !g.attackTargetForTesting(aa) && g.objectHitPoints(target)==initialHP &&
              g.objectTaskReferencesForTesting(target)==0,
              "The anti-air trooper finishes at the building footprint and releases its move reference");
        g.moveObjectForTesting(aa,32,12);
        g.issueGroupAttackForTesting({aa},target);
        g.groupMoveForTesting({aa},16,12);
        check(!g.objectTaskReferencesForTesting(target),"A new ground order releases the old object move");
        const auto troop=g.spawnObjectForTesting(1,329,2,43,12);
        g.setAttackModeForTesting(troop,3);
        check(g.issueGroupAttackForTesting({aa},troop),"The same default action can track a moving ground unit");
        g.update(.075f,{});
        check(g.tacticalMovementStateForTesting(aa)==4,"An object-bound move starts toward its target");
        g.moveObjectForTesting(troop,43.5f,12);
        g.update(.075f,{});
        check(g.tacticalMovementStateForTesting(aa)==4,"Exactly half a tile retains the original target snapshot");
        g.moveObjectForTesting(troop,43.6f,12);
        g.update(.075f,{});
        check(g.tacticalMovementStateForTesting(aa)==3,"A larger displacement requests a new target snapshot");
        g.damageObjectForTesting(troop,10000);
        g.update(.075f,{});
        check(g.resourceDeathStateForTesting(troop)==4 && g.objectTaskReferencesForTesting(troop)>0,
              "The tracked move holds its target through the death animation");
        // 4084bb tests the target's stage against seven. Owner 1 visits before owner 2.
        for (int visit=2;visit<=27;++visit) g.update(.075f,{});
        check(g.resourceDeathStateForTesting(troop)==7 && g.objectTaskReferencesForTesting(troop)>0,
              "The tracked trooper reaches stage seven on its own visit");
        g.update(.075f,{});
        check(g.tacticalMovementStateForTesting(aa)==-1 && !g.objectTaskReferencesForTesting(troop),
              "A retired target releases the tracked action and reference");
    }
    {
        auto game=makeGame();auto &g=*game;
        int aircraft=-1;
        for(const auto &unit:assets.dat().civs[1].units)
            if(unit.type==70 && unit.cls==48 && unit.speed>0 && unit.hitPoints>0) {aircraft=unit.id;break;}
        check(aircraft>=0,"Actual DAT provides an aircraft target");
        const auto aa=g.spawnObjectForTesting(1,702,1,20,20);
        const auto target=g.spawnObjectForTesting(1,aircraft,2,24,20);
        g.setAttackModeForTesting(aa,3);g.setAttackModeForTesting(target,3);g.update(0,{});
        check(g.canAttackTargetForTesting(aa,target) && g.issueGroupAttackForTesting({aa},target),
              "Anti-air still selects its attack task against aircraft");
        check(g.attackTargetForTesting(aa)==target,"Aircraft order remains an attack rather than fallback movement");
    }
}
