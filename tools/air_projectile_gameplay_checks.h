// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

static void airCruiserRangeChecks(swgb::Assets &assets) {
    // Native regression from the Chewbacca finale. An upgraded AA tower reaches
    // 14 tiles between hulls. The cruiser's 12-tile ground shot can still hit
    // the tower's footprint with its four-tile blast from outside that range.
    swgb::Scenario scene;
    scene.map.width=scene.map.height=40;
    scene.map.tiles.resize(1600);
    scene.nextUnitId=1;
    scene.playerSlotCount=2;
    for (int i=0;i<2;++i) {
        auto &player=scene.players[i];
        player.active=player.human=true;
        scene.civilizations[i]=player.civilization=i ? 1 : 6;
        player.diplomacy.fill(3);
        player.diplomacy[i+1]=0;
        player.startingAge=4;
    }
    for (int distance : {15,16,17}) {
        swgb::Game game(assets);
        std::string err;
        check(game.initScenario(scene,&err),err.c_str());
        const auto ship=game.spawnObjectForTesting(6,636,1,6.5f,20.5f);
        const auto tower=game.spawnObjectForTesting(1,196,2,6.5f+distance,20.5f);
        check(ship && tower,"Create the air cruiser and upgraded anti-air tower");
        const auto origin=game.objectPosition(ship);
        const auto shipHp=game.objectHitPoints(ship),towerHp=game.objectHitPoints(tower);
        game.setAttackModeForTesting(ship,3);
        check(game.issueAttackGroundForTesting(ship,18.5f,20.5f),"Bombard the same ground point at each separation");
        for (int tick=0;tick<260;++tick) game.update(.075f,{});
        if (distance==15) {
            check(game.objectHitPoints(ship)==0,"The tower responds at its inclusive range limit");
        } else {
            check(game.objectPosition(ship)==origin && game.objectHitPoints(ship)==shipHp &&
                  game.projectilesLaunchedForTesting()==1,"The cruiser fires once without advancing into return fire");
            check((game.objectHitPoints(tower)<towerHp)==(distance==16),
                  "The blast reaches the tower footprint at 16 tiles but misses at 17");
        }
    }
}

static void airProjectileGameplayChecks(swgb::Assets &assets) {
    airCruiserRangeChecks(assets);
    using namespace swgb;
    constexpr int fighters[]{773,775,779,777,158,781,1525,1526};
    constexpr int bombers[]{762,764,769,766,127,771,1523,1524};
    enum class Evasion { Glance, Sidestep, Shelter };
    struct Flight {
        float victimDamage, neighbourDamage;
        bool centerDamaged;
        int updates;
    };
    const auto run=[&](int civ,int aircraft,int victimPrototype,Evasion evasion,bool lost,bool airNeighbour=false) {
        Scenario scene;
        scene.map.width=scene.map.height=40;
        scene.map.tiles.resize(1600);
        scene.nextUnitId=1;
        scene.playerSlotCount=2;
        for (int i=0;i<2;++i) {
            auto &player=scene.players[i];
            player.active=player.human=true;
            scene.civilizations[i]=player.civilization=i ? 1 : civ;
            player.diplomacy.fill(3);
            player.diplomacy[i+1]=0;
        }
        Game game(assets);
        std::string err;
        check(game.initScenario(scene,&err),err.c_str());
        game.seedLegacyRandomForTesting(1);
        const bool workerOnly=victimPrototype==83 && !airNeighbour;
        const float victimY=workerOnly && assets.dat().civs[civ].units[aircraft].cls==48 ? 22.6f : 22.1f;
        const auto center=game.spawnObjectForTesting(1,109,2,20,20);
        const auto victim=game.spawnObjectForTesting(1,victimPrototype,2,20,victimY);
        const auto shooter=game.spawnObjectForTesting(civ,aircraft,1,20,victimY+(workerOnly ? .75f : 1.5f));
        const auto neighbour=game.spawnObjectForTesting(1,airNeighbour ? 775 : 83,2,airNeighbour ? 20.f : 20.58f,victimY);
        if (airNeighbour) game.setAttackModeForTesting(neighbour,3);
        game.setAttackModeForTesting(shooter,3);
        game.setAttackModeForTesting(victim,3);
        constexpr float step=.025f;
        check(game.issueAttackForTesting(shooter,victim),"Order the stock aircraft to attack");
        for (int tick=0;tick<120 && !game.projectilesLaunchedForTesting();++tick) {
            // The original bystander control starts with a scattered shot. Choose that accuracy roll at release.
            if (airNeighbour && game.attackShotPendingForTesting(shooter)) game.seedLegacyRandomForTesting(30000);
            game.update(step,{});
        }
        check(game.projectilesLaunchedForTesting()==1 && game.projectileCountForTesting()==1,
              "The stock projectile is still in flight before the target reacts");
        const float victimHp=game.objectHitPoints(victim),neighbourHp=game.objectHitPoints(neighbour);
        const float centerHp=game.objectHitPoints(center);
        if (evasion==Evasion::Shelter) {
            check(game.garrisonForTesting(victim,center),"The targeted worker takes shelter during the flight");
        } else {
            check(game.moveObjectForTesting(victim,evasion==Evasion::Glance ? 20.25f : 20.65f,victimY),
                  "The exposed target moves sideways during the flight");
        }
        if (lost) {
            check(game.selectObjectForTesting(shooter) && game.destroyLastSelectedForTesting(),
                  "Delete the aircraft after its first weapon release");
        } else check(game.stopUnitForTesting(shooter),"Stop the aircraft after its first weapon release");
        int ticks=1;
        while (ticks<120 && game.projectileCountForTesting()) {
            game.update(step,{});
            ++ticks;
        }
        check(!game.projectileCountForTesting(),"The projectile has completed its own flight");
        if (evasion==Evasion::Shelter)
            check(game.garrisonContainerForTesting(victim)==int(center),"The worker boarded before impact");
        return Flight{victimHp-game.objectHitPoints(victim),neighbourHp-game.objectHitPoints(neighbour),
                      game.objectHitPoints(center)<centerHp,ticks};
    };
    for (int civ=1;civ<=int(std::size(fighters));++civ) {
        for (const auto evasion : {Evasion::Glance,Evasion::Sidestep,Evasion::Shelter}) {
            const auto before=run(civ,fighters[civ-1],83,evasion,false);
            const auto after=run(civ,fighters[civ-1],83,evasion,true);
            // The live aircraft uses 55bbc0's height grade. Its orphaned missile
            // keeps the weapon rows but uses 443e10's neutral projectile grade.
            check(before.updates==after.updates &&
                  after.victimDamage==(evasion==Evasion::Glance ? 9.f : 0.f),
                  "The orphaned fighter bolt retains its trajectory and weapon damage");
            check(before.victimDamage==(evasion==Evasion::Glance ? 11.25f : 0.f) &&
                  !before.neighbourDamage && !after.neighbourDamage && !before.centerDamaged && !after.centerDamaged,
                  "A fighter’s bolt hits only an exposed worker who stays in its path");
        }
        const auto bombing=run(civ,bombers[civ-1],83,Evasion::Shelter,false);
        check(!bombing.victimDamage && !bombing.neighbourDamage && bombing.centerDamaged,
              "A bomber’s ground splash reaches the shelter and leaves its passenger safe");
    }
    const auto liveScatter=run(1,773,83,Evasion::Sidestep,false,true);
    const auto lostScatter=run(1,773,83,Evasion::Sidestep,true,true);
    check(!liveScatter.neighbourDamage && lostScatter.neighbourDamage==9.5f &&
          !liveScatter.victimDamage && !lostScatter.victimDamage && lostScatter.updates==8,
          "The scattered bolt of a lost fighter admits another aircraft at half damage");
    const auto fighter=run(1,773,775,Evasion::Glance,true);
    check(fighter.victimDamage==19.f && !fighter.neighbourDamage,
          "The same fighter payload reaches another aircraft in its flight path");
    for (const auto evasion : {Evasion::Sidestep,Evasion::Shelter}) {
        const auto glider=run(1,1273,83,evasion,true);
        check(!glider.victimDamage && !glider.neighbourDamage && glider.updates==34,
              "An Ewok Glider bomb keeps the smaller shooter blast radius after the glider is lost");
    }
    std::puts("PASS: fixed aircraft missile headings, shelter impact and payload after aircraft loss");
}

static void airAttackApproachChecks(swgb::Assets &assets) {
    swgb::Scenario scene;
    scene.map.width=scene.map.height=40;
    scene.map.tiles.resize(1600);
    scene.nextUnitId=1;
    scene.playerSlotCount=2;
    scene.civilizations.fill(1);
    for (int i=0;i<2;++i) {
        auto &player=scene.players[i];
        player.active=player.human=true;
        player.civilization=1;
        player.diplomacy.fill(3);
        player.diplomacy[i+1]=0;
    }
    struct Approach { int aircraft; float dx,dy; int release; bool redirect=false; };
    // These are original 75 ms action updates after a scenario Task Object order.
    constexpr Approach cases[]{
        {733,0,-4,7}, {762,0,7,34}, {733,4,-4,12}, {773,7,0,12},
        {733,0,-7,43,true}
    };
    swgb::Game game(assets);
    std::string error;
    for (const auto &test:cases) {
        check(game.initScenario(scene,&error),error.c_str());
        const auto aircraft=game.spawnObjectForTesting(1,test.aircraft,1,20,20);
        const auto center=game.spawnObjectForTesting(1,109,2,20+test.dx,20+test.dy);
        const auto spotter=game.spawnObjectForTesting(1,83,1,20+test.dx,20+test.dy);
        uint32_t replacement=0;
        if (test.redirect) {
            replacement=game.spawnObjectForTesting(1,109,2,20,27);
            const auto scout=game.spawnObjectForTesting(1,83,1,20,27);
            game.setAttackModeForTesting(scout,3);
        }
        for (auto id:{aircraft,center,spotter}) game.setAttackModeForTesting(id,3);
        const auto order=[&](uint32_t target) {
            check(game.issueAttackForTesting(aircraft,target),"Order the aircraft to attack");
            check(game.attackTargetForTesting(aircraft)==target,"The aircraft accepts the current target order");
        };
        order(center);
        const auto origin=game.objectPosition(aircraft);
        std::array<float,2> redirectPoint{};
        for (int tick=1;tick<=test.release;++tick) {
            if (test.redirect && tick==6) {
                redirectPoint=game.objectPosition(aircraft);
                order(replacement);
            }
            game.update(.075f,{});
            const auto position=game.objectPosition(aircraft);
            if (tick==1)
                check(position==origin,"Aircraft installs a route and turns before its first displacement");
            if (tick==2)
                check((position[0]-origin[0])*test.dx+(position[1]-origin[1])*test.dy>0,
                      "Aircraft makes its first step toward the target on original update 2");
            if (test.redirect && tick==6)
                check(position==redirectPoint,"A replacement order installs and turns a new flight leg");
            if (test.redirect && tick==7)
                check(position[1]>redirectPoint[1],"Aircraft starts flying toward the replacement on update 7");
            check(game.projectilesLaunchedForTesting()==(tick==test.release?1u:0u),
                  "Aircraft starts firing on the original update after reaching the target footprint");
        }
    }
    for (int deniedVisits : {0,1,12}) {
        check(game.initScenario(scene,&error),error.c_str());
        std::array<uint32_t,6> transports{};
        for (size_t i=0;i<transports.size();++i)
            transports[i]=game.spawnObjectForTesting(1,1036,1,4.f+4.f*i,8.f);
        const auto bomber=game.spawnObjectForTesting(1,762,1,20.f,20.f);
        const auto worker=game.spawnObjectForTesting(1,83,2,20.f,18.f);
        for (auto id:{bomber,worker}) game.setAttackModeForTesting(id,3);
        check(game.issueAttackForTesting(bomber,worker),"Order a bomber to pursue the worker");
        const int firstMove=2+std::min(deniedVisits,11);
        for (int visit=1;visit<=firstMove+3;++visit) {
            if (visit<=deniedVisits) {
                for (size_t i=0;i<transports.size();++i)
                    check(game.issuePointMoveForTesting(transports[i],4.f+4.f*i,16.f),
                          "Fill the owner's six path slots before the bomber's turn");
            }
            game.update(.075f,{});
            const int steps=std::clamp(visit-firstMove+1,0,3);
            check(std::abs(game.objectPosition(bomber)[1]-(20.f-.1125f*steps))<.00002f &&
                  game.projectilesLaunchedForTesting()==(visit==firstMove+3 ? 1u : 0u),
                  "The bomber advances and releases on the original visits for its owner's path allowance");
        }
    }
    // A formation can leave a live building while its members are in firing range.
    {
        check(game.initScenario(scene,&error),error.c_str());
        const auto first=game.spawnObjectForTesting(1,762,1,7.5f,14.5f);
        const auto second=game.spawnObjectForTesting(1,762,1,7.5f,16.5f);
        const auto center=game.spawnObjectForTesting(1,109,2,14.f,16.f);
        for (auto id:{first,second}) game.setAttackModeForTesting(id,2);
        check(game.issueGroupAttackForTesting({first,second},center),"Bombers approach the Command Center");
        for (int tick=0;tick<40;++tick) game.update(.075f,{});
        for (auto id:{first,second})
            check(game.attackTargetForTesting(id)==center && game.objectPosition(id)[0]>10.f,
                  "Both bombers reach the attack approach before redirection");
        game.groupMoveForTesting({first,second},25.5f,16.5f);
        check(game.marchGroupForTesting(first) && game.marchGroupForTesting(first)==game.marchGroupForTesting(second),
              "The new point order forms a single flight");
        for (int tick=0;tick<320;++tick) game.update(.075f,{});
        for (auto id:{first,second}) {
            const auto pos=game.objectPosition(id);
            check(!game.attackTargetForTesting(id) && std::hypot(pos[0]-25.5f,pos[1]-16.5f)<2.f,
                  "Both bombers leave the old target and reach their formation slots");
        }
    }
    std::puts("PASS: original aircraft approach, first firing update and flight reversal on retarget");
}

static void airDestroyedTargetChecks(swgb::Assets &assets) {
    swgb::Scenario scene;
    scene.map.width=scene.map.height=40;
    scene.map.tiles.resize(1600);
    scene.nextUnitId=100;
    scene.playerSlotCount=2;
    scene.civilizations.fill(1);
    for (int i=0;i<2;++i) {
        auto &player=scene.players[i];
        player.active=player.human=true;
        player.civilization=1;
        player.diplomacy.fill(3);
        player.diplomacy[i+1]=0;
    }
    swgb::ScenarioEffect order;
    order.type=12;
    order.fields.assign(23,-1);
    order.fields[4]=1;
    order.fields[5]=101;
    order.selectedUnitIds={100};
    swgb::ScenarioTrigger trigger;
    trigger.enabled=true;
    trigger.effects={order};
    scene.triggers={trigger};
    struct Flight {
        int aircraft,target;
        float dx,dy;
        int death,resume,stop;
        float atDeath,atStop;
        unsigned launched;
        bool human=true;
        int stance=0;
        bool moving=false;
        bool ownerPass=false;
        bool authoredPoint=false;
    };
    // Update numbers and displacements measured from original Action 9 at 75 ms.
    constexpr Flight flights[]{
        {733,109,0,-7,1,3,51,0.f,5.5125f,0},
        {733,109,0,-7,2,4,51,.1125f,5.5125f,0},
        {733,109,0,-7,7,9,51,.675f,5.5125f,0},
        {733,109,7,0,7,9,51,.675f,5.5125f,0},
        {733,109,0,-4,8,10,27,.5625f,2.5875f,1},
        {773,109,0,-4,4,6,9,0.f,.63f,1},
        {733,83,0,-7,7,9,51,.675f,5.5125f,0},
        {733,83,4.5f,0,6,8,34,.5617f,3.5963f,0,true,0,true},
        {733,83,0,-7,7,0,7,.5625f,.5625f,0,true,0,false,true},
        {733,109,0,-7,7,9,51,.675f,5.5125f,0,true,0,false,false,true},
        {733,109,0,-7,7,0,7,.675f,.675f,0,false},
        {733,109,0,-7,7,0,7,.675f,.675f,0,true,1},
        {733,109,0,-7,7,0,7,.675f,.675f,0,true,2},
        {733,109,0,-7,7,0,7,.675f,.675f,0,true,3},
    };
    swgb::Game game(assets);
    std::string error;
    for (const auto &flight:flights) {
        scene.players[0].human=flight.human;
        scene.triggers[0].effects[0].fields[14]=flight.authoredPoint?12:-1;
        scene.triggers[0].effects[0].fields[15]=flight.authoredPoint?31:-1;
        check(game.initScenario(scene,&error),error.c_str());
        const auto aircraft=game.spawnObjectForTesting(1,flight.aircraft,1,20,20);
        const auto target=game.spawnObjectForTesting(1,flight.target,2,20+flight.dx,20+flight.dy);
        const auto spotter=game.spawnObjectForTesting(1,83,1,20+flight.dx,20+flight.dy);
        for (auto id:{aircraft,target,spotter}) game.setAttackModeForTesting(id,3);
        constexpr int ownersWithGaia=3;
        constexpr int updatesUntilTrigger=1000/75+1;
        const int standardDeathOwner=(updatesUntilTrigger+flight.death-1)%ownersWithGaia;
        if (flight.target==83 && ((standardDeathOwner==1)!=flight.ownerPass))
            game.update(.15f,{});
        for (int tick=0;tick<20 && !game.attackTargetForTesting(aircraft);++tick) game.update(.075f,{});
        check(game.attackTargetForTesting(aircraft)==target,"Task Object orders the aircraft to attack the visible target");
        game.setAttackModeForTesting(aircraft,flight.stance);
        const auto origin=game.objectPosition(aircraft);
        std::array<float,2> lossPosition{},stopPosition{};
        for (int tick=1;tick<=flight.stop+5;++tick) {
            if (flight.moving && (tick==2 || tick==4))
                check(game.moveObjectForTesting(target,25,tick==2 ? 20.5f : 20.625f),
                      "Move the live target far enough to request a fresh flight leg");
            if (tick==flight.death) {
                if (flight.target==83)
                    check((game.selectedActorOwnerForTesting()==1)==flight.ownerPass,
                          "Destroy the mobile target immediately before the intended owner pass");
                game.setLocalPlayerForTesting(2);
                check(game.selectObjectForTesting(target) && game.destroyLastSelectedForTesting(),
                      "Destroy the aircraft's targeted object before the aircraft update");
                game.setLocalPlayerForTesting(1);
            }
            game.update(.075f,{});
            const auto position=game.objectPosition(aircraft);
            if (tick==flight.death) {
                lossPosition=position;
                check(!game.attackTargetForTesting(aircraft) &&
                      std::abs(std::hypot(position[0]-origin[0],position[1]-origin[1])-flight.atDeath)<.001f,
                      "Target destruction consumes the already-admitted flight step and clears the target");
            }
            if (flight.resume && tick>flight.death && tick<flight.resume)
                check(position==lossPosition,"The coordinate child sets up its route before displacing");
            if (tick==flight.resume)
                check(position!=lossPosition,"The aircraft resumes flight on the original coordinate-child update");
            if (tick==flight.stop) {
                stopPosition=position;
                check(std::abs(std::hypot(position[0]-origin[0],position[1]-origin[1])-flight.atStop)<.001f,
                      "Flight stops at the original weapon range from the coordinate, or at the death step");
            }
            if (tick>flight.stop)
                check(position==stopPosition,"Aircraft holds position after completing the lost-target order");
            if (tick>=flight.death)
                check(game.projectilesLaunchedForTesting()==flight.launched,
                      "Target death cancels a pending shot and preserves any already-released payload");
        }
    }
    std::puts("PASS: original human aircraft coordinate pursuit after target death, cancelled shot and stance controls");
}
