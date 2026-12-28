// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

static void buildingFireChecks(swgb::Assets &assets) {
    const auto initialize=[](swgb::Game &game,int civ) {
        swgb::Scenario scene;scene.map.width=scene.map.height=40;scene.map.tiles.resize(1600);
        scene.nextUnitId=1;scene.playerSlotCount=2;
        for (int i=0;i<2;++i) {
            auto &slot=scene.players[i];slot.active=slot.human=true;
            scene.civilizations[i]=slot.civilization=i==0?civ:1;
            slot.diplomacy.fill(0);
        }
        std::string error;
        check(game.initScenario(scene,&error),error.c_str());
    };
    const auto board=[](swgb::Game &game,uint32_t center,const std::vector<uint32_t> &crew) {
        for (auto id:crew) {
            check(game.garrisonForTesting(id,center),"A member of the mixed crew can board");
            for (int i=0;i<200 && game.garrisonContainerForTesting(id)<0;++i) game.update(.075f,{});
            check(game.garrisonContainerForTesting(id)==int(center),"The crew member entered the Command Center");
        }
    };
    constexpr int troops[]{448,452,460,454,315,462,1556,1560};
    for (int civ=1;civ<=8;++civ) for (int upgrades=0;upgrades<4;++upgrades) for (bool inside:{false,true}) {
        swgb::Game game(assets);
        initialize(game,civ);
        const auto center=game.spawnObjectForTesting(civ,109,1,16,16);
        const auto victim=game.spawnObjectForTesting(1,109,2,23,16);
        const auto worker=game.spawnObjectForTesting(civ,83,1,17,16);
        std::vector<uint32_t> crew{worker};
        for(int i=0;i<3;++i) crew.push_back(game.spawnObjectForTesting(civ,troops[civ-1],1,17,16));
        const auto research=[&] {
            if (upgrades&1) check(game.researchTechnologyForTesting(1,66),"Research Primary Focusing Coils");
            if (upgrades&2) check(game.researchTechnologyForTesting(1,63),"Research Elevation Tracking");
        };
        if (!inside) research();
        board(game,center,crew);
        if (inside) research();
        const int slots[]{6,7,5,6};
        check(game.garrisonVolleyForTesting(center)==slots[upgrades],"The mixed Command Center gets its original number of firing slots");
        game.setAttackModeForTesting(center,3);
        game.setAttackModeForTesting(victim,3);
        game.setDiplomacyForTesting(1,2,3);
        game.setDiplomacyForTesting(2,1,3);
        const auto before=game.projectilesLaunchedForTesting();
        game.setAmbientRandomForTesting(6000);
        int bursts=0;
        while (game.releaseBuildingVolleyForTesting(center,victim)) check(++bursts<12,"Command Center finishes one volley");
        check(game.projectilesLaunchedForTesting()-before==size_t(slots[upgrades]-1),
              "The reserved slot leaves only the stock number of secondary bolts");
        const auto victimHp=game.objectHitPoints(victim);
        for (int i=0;i<200 && game.projectileCountForTesting();++i) game.update(.025f,{});
        const float damage=victimHp-game.objectHitPoints(victim);
        check(damage==5*(slots[upgrades]-1),
              "Every bolt that hits the enemy Command Center deals five damage");
        for (size_t j=2;j<crew.size();++j) {
            check(game.ejectGarrisonedUnitForTesting(center,crew[j]),"Unload two troopers");
            game.setAttackModeForTesting(crew[j],3);
        }
        check(game.garrisonVolleyForTesting(center)==3,"One worker plus one trooper retains two usable bolt slots");
        const auto exposed=game.spawnObjectForTesting(1,83,2,10,16);
        game.setAttackModeForTesting(exposed,3);
        const float initial=game.objectHitPoints(exposed);
        for (int attempt=0;attempt<8 && game.objectHitPoints(exposed)==initial;++attempt) {
            int releases=0;
            while (game.releaseBuildingVolleyForTesting(center,exposed)) check(++releases<12,"Finish firing at the worker");
            for (int i=0;i<200 && game.projectileCountForTesting();++i) game.update(.025f,{});
        }
        const float lost=initial-game.objectHitPoints(exposed);
        const int hit=(upgrades&2)?6:5;
        check(lost==hit || lost==2*hit,"A stock garrison bolt uses its owner's researched attack against the worker");
    }

    // 5d4a10 refreshes only the research owner's primary objects. A guest's
    // upgrade changes the amount subtracted on exit from a foreign center.
    for (bool inside:{false,true}) {
        swgb::Game game(assets);
        initialize(game,1);
        const auto center=game.spawnObjectForTesting(1,109,1,16,16);
        std::vector<uint32_t> crew{game.spawnObjectForTesting(1,83,1,17,16)};
        for (int i=0;i<3;++i) crew.push_back(game.spawnObjectForTesting(1,448,2,17,16));
        if (!inside) check(game.researchTechnologyForTesting(2,66),"Upgrade the guest troopers before boarding");
        board(game,center,crew);
        if (inside) check(game.researchTechnologyForTesting(2,66),"Upgrade the guest troopers while inside");
        const int slotsBefore[]{7,5,3,2,1},slotsInside[]{6,4,3,1,1};
        const auto &slots=inside?slotsInside:slotsBefore;
        for (size_t i=0;i<crew.size();++i) {
            check(game.garrisonVolleyForTesting(center)==slots[i],"A foreign center retains its stored garrison firepower");
            check(game.ejectGarrisonedUnitForTesting(center,crew[crew.size()-1-i]),"Eject one allied crew member");
        }
        check(game.garrisonVolleyForTesting(center)==slots[4],"The empty Command Center restores its base firepower");
        board(game,center,crew);
        check(game.garrisonVolleyForTesting(center)==7,"Reboarding counts the guest's finished weapon research");
    }
    std::puts("PASS mixed and allied Command Center garrison firepower");

    // These buildings have a primary weapon but no attack graphic or extra volley slots.
    for (int civ=1;civ<=8;++civ) for (int type:{236,1206,1208}) {
        swgb::Game duel(assets);
        initialize(duel,civ);
        duel.setDiplomacyForTesting(1,2,3);
        const auto turret=duel.spawnObjectForTesting(civ,type,1,16.5f,16.5f);
        const auto worker=duel.spawnObjectForTesting(1,83,2,18.5f,16.5f);
        const auto fighter=duel.spawnObjectForTesting(1,773,2,20.5f,13.5f);
        check(turret && worker && fighter,"Create an anti-air gun and mixed targets");
        duel.setAttackModeForTesting(worker,3);
        duel.setAttackModeForTesting(fighter,3);
        check(!duel.canAttackTargetForTesting(turret,worker) && duel.canAttackTargetForTesting(turret,fighter),
              "A single-shot anti-air gun accepts aircraft and rejects ground targets");
        const auto hp=duel.objectHitPoints(fighter);
        for (int tick=0;tick<100 && !duel.projectileCountForTesting();++tick) duel.update(.075f,{});
        check(duel.attackTargetForTesting(turret)==fighter && duel.projectileCountForTesting()==1 &&
              duel.firstProjectileUnitForTesting()==1133,"The gun automatically fires one missile at the fighter");
        for (int tick=0;tick<100 && duel.objectHitPoints(fighter)==hp;++tick) duel.update(.075f,{});
        check(duel.objectHitPoints(fighter)<hp,"The anti-air missile damages its target");
    }
    std::puts("PASS: single-shot anti-air turrets and fortress guns across eight civilizations");
}

static void flyingMeleeHeightChecks(swgb::Assets &assets) {
    // 54fd20 tracks six flight classes a unit above the ground under their feet.
    for (const int id:{640,642}) for (const auto levels:{std::pair{0,0},std::pair{1,1},std::pair{0,1},std::pair{0,2}}) {
        swgb::Scenario scene;scene.map.width=scene.map.height=40;scene.map.tiles.resize(1600);
        scene.nextUnitId=1;scene.playerSlotCount=2;
        for (int i=0;i<2;++i) {
            scene.players[i].active=scene.players[i].human=true;
            scene.civilizations[i]=scene.players[i].civilization=8;
            scene.players[i].diplomacy.fill(0);
        }
        swgb::Game game(assets);std::string err;check(game.initScenario(scene,&err),err.c_str());
        // Leave a tile between flat platforms so their independent heights survive corner interpolation.
        for (int y=14;y<=15;++y) for (int x=14;x<=15;++x) {
            game.setCornerElevationForTesting(x,y,levels.first);
            game.setCornerElevationForTesting(x+2,y,levels.second);
        }
        const auto source=game.spawnObjectForTesting(8,id,1,14.9f,14.5f);
        const auto center=game.spawnObjectForTesting(8,109,2,16.1f,14.5f);
        check(game.objectHeightForTesting(source)==1 && game.objectHeightForTesting(center)==0,
              "The Geonosian hovers one level above its tile and the Command Center rests on the ground");
        const int difference=levels.first+1-levels.second;
        const float damage=difference>0?2.5f:difference<0?1.5f:2.f;
        check(game.objectAttackDamage(source,center)==damage,"Geonosian melee damage compares both actors' world heights");
        game.setDiplomacyForTesting(1,2,3);
        game.setAttackModeForTesting(center,3);
        const float hp=game.objectHitPoints(center);
        check(game.issueAttackForTesting(source,center),"Order the hovering Geonosian to attack the Command Center");
        for (int tick=0;tick<150 && game.objectHitPoints(center)==hp;++tick) game.update(.075f,{});
        check(hp-game.objectHitPoints(center)==damage,"The first melee strike uses the original height grade");
    }
    swgb::Scenario scene;scene.map.width=scene.map.height=40;scene.map.tiles.resize(1600);
    scene.nextUnitId=100;scene.playerSlotCount=2;
    for (int i=0;i<2;++i) {
        scene.players[i].active=scene.players[i].human=true;
        scene.civilizations[i]=scene.players[i].civilization=8-i;
    }
    // Scenario import and runtime additions both use the same height rule.
    for (const int id:{1518,546,1522,620,640,638,83,109}) {
        swgb::ScenarioUnit actor;actor.unitId=id;actor.player=id==638?2:1;
        actor.spawnId=uint32_t(id);actor.x=14.5f;actor.y=14.5f;scene.units.push_back(actor);
    }
    swgb::Game game(assets);std::string err;check(game.initScenario(scene,&err),err.c_str());
    for (const auto &actor:scene.units)
        check(game.objectHeightForTesting(actor.spawnId)==(actor.unitId==83 || actor.unitId==109?0.f:1.f),
              "Six stock flight classes hover above their terrain while workers and buildings stay grounded");
    std::puts("PASS: terrain-relative flight heights and Geonosian melee strikes");
}

static void interruptedGarrisonVolleyChecks(swgb::Assets &assets) {
    swgb::Scenario scene;scene.map.width=scene.map.height=40;scene.map.tiles.resize(1600);
    scene.nextUnitId=1;scene.playerSlotCount=2;
    for (int i=0;i<2;++i) {
        auto &slot=scene.players[i];slot.active=slot.human=true;
        scene.civilizations[i]=slot.civilization=1;
        slot.diplomacy.fill(0);
    }
    const auto board=[](swgb::Game &game,uint32_t unit,uint32_t host) {
        check(game.garrisonForTesting(unit,host),"Order the crew member aboard");
        game.update(0,{});
        check(game.garrisonContainerForTesting(unit)==int(host),"The crew member entered before the next burst");
    };
    enum Change { unchanged, join, leave, empty };
    for (Change change:{unchanged,join,leave,empty}) {
        swgb::Game game(assets);std::string error;check(game.initScenario(scene,&error),error.c_str());
        const auto host=game.spawnObjectForTesting(1,109,1,16,16);
        const auto target=game.spawnObjectForTesting(1,109,2,23,16);
        const auto worker=game.spawnObjectForTesting(1,83,1,17,16);
        const auto a=game.spawnObjectForTesting(1,448,1,17,16),b=game.spawnObjectForTesting(1,448,1,17,16);
        const auto extra=game.spawnObjectForTesting(1,83,1,17,16);
        for (auto id:{worker,a,b}) board(game,id,host);
        game.setAttackModeForTesting(host,3);game.setAttackModeForTesting(target,3);
        game.setAmbientRandomForTesting(6000);
        check(game.releaseBuildingVolleyForTesting(host,target) && game.projectilesLaunchedForTesting()==1,
              "The opening Command Center burst releases one bolt with further slots pending");
        if (change==join) board(game,extra,host);
        if (change==leave || change==empty)
            check(game.ejectGarrisonedUnitForTesting(host,worker),"Unload the worker between bursts");
        if (change==empty)
            for (auto id:{a,b}) check(game.ejectGarrisonedUnitForTesting(host,id),"Empty the remaining seats");
        int bursts=0;
        while (game.releaseBuildingVolleyForTesting(host,target)) check(++bursts<12,"Finish this volley");
        const int expected[]{4,5,3,1};
        check(game.projectilesLaunchedForTesting()==size_t(expected[change]),
              "A running volley uses the current crew without recalling bolts already airborne");
    }
    enum class VolleyEvent { hold, boardWorker, unloadWorker, killTarget, replaceTarget };
    for (auto event:{VolleyEvent::hold,VolleyEvent::boardWorker,VolleyEvent::unloadWorker,
                     VolleyEvent::killTarget,VolleyEvent::replaceTarget}) {
        swgb::Game game(assets);std::string error;check(game.initScenario(scene,&error),error.c_str());
        const auto host=game.spawnObjectForTesting(1,109,1,16,16);
        const auto victim=game.spawnObjectForTesting(1,83,2,20,16);
        const auto replacement=game.spawnObjectForTesting(1,83,2,20,16.2f);
        const auto worker=game.spawnObjectForTesting(1,83,1,17,16);
        board(game,worker,host);
        for (int i=0;i<2;++i) board(game,game.spawnObjectForTesting(1,448,1,17,16),host);
        const auto extra=game.spawnObjectForTesting(1,83,1,17,16);
        for (auto id:{host,victim,replacement}) game.setAttackModeForTesting(id,3);
        game.setDiplomacyForTesting(1,2,3);
        game.setAmbientRandomForTesting(6000);
        check(game.issueAttackForTesting(host,victim),"Command Center accepts the visible hostile worker");
        std::vector<int> releases{11,22,32,43};
        if (event==VolleyEvent::boardWorker) releases.push_back(54);
        if (event==VolleyEvent::unloadWorker) releases={11,22,32};
        if (event==VolleyEvent::killTarget) releases={11};
        if (event==VolleyEvent::replaceTarget) releases={11,22,22,32};
        const int lastTick=event==VolleyEvent::boardWorker ? 54 : 43;
        for (int tick=1;tick<=lastTick;++tick) {
            if (tick==22 && event==VolleyEvent::replaceTarget) game.seedLegacyRandomForTesting(6000);
            game.update(.075f,{});
            const size_t expected=std::upper_bound(releases.begin(),releases.end(),tick)-releases.begin();
            check(game.projectilesLaunchedForTesting()==expected,"Garrison bursts follow the stock firing frames and crew slots");
            if (tick==11) {
                if (event==VolleyEvent::boardWorker) check(game.garrisonForTesting(extra,host),"Board during reload");
                if (event==VolleyEvent::unloadWorker) check(game.ejectGarrisonedUnitForTesting(host,worker),"Unload during reload");
                if (event==VolleyEvent::killTarget || event==VolleyEvent::replaceTarget)
                    check(game.damageObjectForTesting(victim,10000),"Destroy the first target after release");
            }
            if (tick==16 && event==VolleyEvent::replaceTarget) {
                check(!game.attackTargetForTesting(host),"The Command Center gave up its dead target");
                check(game.issueAttackForTesting(host,replacement),"Resume the volley against another visible worker");
            }
            if (tick==22 && event==VolleyEvent::replaceTarget)
                check(game.attackTargetForTesting(host)==replacement,"The resumed burst uses the new target");
        }
    }
    for (auto [id,damage]:{std::pair{79,6},std::pair{234,8},std::pair{235,10},std::pair{82,13}}) {
        for (bool lost:{false,true}) {
            swgb::Game game(assets);std::string error;check(game.initScenario(scene,&error),error.c_str());
            const auto host=game.spawnObjectForTesting(1,id,1,16,16);
            const auto target=game.spawnObjectForTesting(1,83,2,20,16);
            game.setAttackModeForTesting(host,3);game.setAttackModeForTesting(target,3);
            game.setDiplomacyForTesting(1,2,3);
            game.setAmbientRandomForTesting(6000);
            game.releaseBuildingVolleyForTesting(host,target);
            check(game.projectileCountForTesting()==1,"A primary bolt is airborne");
            const auto hp=game.objectHitPoints(target);
            if (lost) check(game.damageObjectForTesting(host,game.objectHitPoints(host)+1),"Destroy the firing building");
            for (int tick=0;tick<200 && game.projectileCountForTesting();++tick) game.update(.025f,{});
            check(hp-game.objectHitPoints(target)==damage,"An airborne primary bolt retains its turret or Fortress weapon after loss");
        }
    }
    for (const int hostId:{79,109}) for (bool killTarget:{false,true}) {
        swgb::Game game(assets);std::string error;check(game.initScenario(scene,&error),error.c_str());
        const auto host=game.spawnObjectForTesting(1,hostId,1,16,16);
        const auto target=game.spawnObjectForTesting(1,83,2,20,16);
        if (hostId==109) board(game,game.spawnObjectForTesting(1,83,1,17,16),host);
        game.setAttackModeForTesting(host,3);game.setAttackModeForTesting(target,3);
        game.setDiplomacyForTesting(1,2,3);
        game.setAmbientRandomForTesting(6000);
        game.releaseBuildingVolleyForTesting(host,target);
        check(game.projectileCountForTesting()==1,"The projectile has left the defended building");
        if (killTarget) check(game.damageObjectForTesting(target,game.objectHitPoints(target)+1),"Remove the original target in flight");
        else check(game.damageObjectForTesting(host,game.objectHitPoints(host)+1),"Destroy the sender in flight");
        const auto replacement=killTarget?game.spawnObjectForTesting(1,83,2,20,16):target;
        game.setAttackModeForTesting(replacement,3);
        const auto hp=game.objectHitPoints(replacement);
        for (int tick=0;tick<200 && game.projectileCountForTesting();++tick) game.update(.025f,{});
        const float damage=hostId==109 ? (killTarget?2.5f:5.f) : (killTarget?0.f:6.f);
        check(hp-game.objectHitPoints(replacement)==damage,
              "An untargeted turret bolt misses the replacement while a scattered garrison bolt hits at half strength");
    }
    std::puts("PASS: mixed garrison crew changes during volleys and airborne primary weapons after shooter loss");
}

static void mobileVolleyCadenceChecks(swgb::Assets &assets) {
    swgb::Scenario scene;scene.map.width=scene.map.height=40;scene.map.tiles.resize(1600);
    scene.nextUnitId=1;scene.playerSlotCount=2;
    for (int i=0;i<2;++i) {
        auto &slot=scene.players[i];slot.active=slot.human=true;
        scene.civilizations[i]=slot.civilization=1;
        slot.diplomacy[i?1:2]=3;
    }
    struct Replay { int unit; unsigned seed; std::vector<int> shotTicks; };
    for (const Replay &run:std::array<Replay,4>{{
        {1204,1,{4,8,12,26,30,34}}, {1204,6000,{4,4,8,22,22,26,40,40}},
        {1314,1,{5,6,21,22,37,38}}, {1314,6000,{5,5,19,19,33,33}}
    }}) {
        swgb::Game game(assets);std::string error;check(game.initScenario(scene,&error),error.c_str());
        const auto source=game.spawnObjectForTesting(1,run.unit,1,20,20);
        const auto target=game.spawnObjectForTesting(1,109,2,20,16);
        game.setAttackModeForTesting(target,3);
        check(game.issueAttackForTesting(source,target),"Order a mobile volley against a Command Center");
        for (int tick=1;tick<=40;++tick) {
            // The original 55be20 traces use the same burst draw for every release.
            game.seedLegacyRandomForTesting(run.seed);
            game.update(.075f,{});
            const size_t expected=std::upper_bound(run.shotTicks.begin(),run.shotTicks.end(),tick)-run.shotTicks.begin();
            check(game.projectilesLaunchedForTesting()==expected,
                  "Mobile volleys follow the original partial-burst and whole-volley reload frames");
        }
    }
    std::puts("PASS: Simon and ship mobile volleys on the original release frames");
}

static void rangedTrooperReloadSpriteCheck(swgb::Assets &assets) {
    swgb::Scenario scene;
    scene.map.width=scene.map.height=40;
    scene.map.tiles.resize(1600);
    scene.nextUnitId=1;
    scene.playerSlotCount=2;
    scene.civilizations.fill(6);
    for (int i=0;i<2;++i) {
        auto &slot=scene.players[i];
        slot.active=true;
        slot.human=i==0;
        slot.civilization=6;
        slot.diplomacy[i?1:2]=3;
    }
    swgb::Game game(assets);
    std::string error;
    check(game.initScenario(scene,&error),error.c_str());
    const auto source=game.spawnObjectForTesting(6,462,2,20.5f,20.5f);
    const auto target=game.spawnObjectForTesting(6,462,1,20.5f,18.5f);
    game.setAttackModeForTesting(source,3);
    game.setAttackModeForTesting(target,3);
    check(game.issueGroupAttackForTesting({source},target),"Order the Wookiee trooper to fire");
    for (int visit=1;visit<=7;++visit) game.update(.075f,{});
    check(game.projectilesLaunchedForTesting()==1 && game.objectGraphicForTesting(source)==7007,
          "The Wookiee trooper holds its original firing sprite through release");
    game.update(.075f,{});
    const float phase=game.objectAnimationForTesting(source)[0];
    check(game.objectGraphicForTesting(source)==7006 && phase>=0.f && phase<=7.f && phase==std::floor(phase),
          "The Wookiee trooper initializes the randomized standing sprite on the first reload frame");
}

static void deployedSiegeCannonFiringChecks(swgb::Assets &assets) {
    struct Trial { int civ, cannon, firingGraphic, releaseFrame, firstVolley, secondVolley; };
    const Trial trials[]={
        {1,983,5751,6,8,142},
        {2,984,5767,3,4,0},
        {3,986,5784,6,8,0},
        {4,985,5775,6,8,0},
        {5,468,5759,6,8,0},
        {6,987,5793,6,8,0},
        {7,1537,9069,6,8,0},
        {8,1538,9071,5,7,0},
    };
    for (const auto &trial:trials) {
        swgb::Scenario scene;scene.map.width=scene.map.height=40;scene.map.tiles.resize(1600);
        scene.nextUnitId=1;scene.playerSlotCount=2;scene.civilizations.fill(trial.civ);
        for (int i=0;i<2;++i) {
            auto &slot=scene.players[i];slot.active=slot.human=true;
            slot.civilization=trial.civ;slot.diplomacy[i?1:2]=3;
        }
        swgb::Game game(assets);std::string error;check(game.initScenario(scene,&error),error.c_str());
        const auto cannon=game.spawnObjectForTesting(trial.civ,trial.cannon,2,20,20);
        const auto worker=game.spawnObjectForTesting(trial.civ,83,1,20,13);
        game.setAttackModeForTesting(cannon,3);game.setAttackModeForTesting(worker,3);
        const int standing=game.objectGraphicForTesting(cannon);
        check(game.issueAttackForTesting(cannon,worker),"Order the deployed cannon to attack the worker");
        check(game.objectGraphicForTesting(cannon)==trial.firingGraphic &&
              game.objectInitialFrameForTesting(cannon)==0,"The attack order starts the deployed cannon's firing graphic");
        const int lastVisit=trial.secondVolley ? trial.secondVolley : trial.firstVolley;
        for (int visit=1;visit<=lastVisit;++visit) {
            // The original cannon misses an idle worker with this release draw.
            game.seedLegacyRandomForTesting(6000);
            game.update(.075f,{});
            const size_t expected=(visit>=trial.firstVolley)+(trial.secondVolley && visit>=trial.secondVolley);
            check(game.projectilesLaunchedForTesting()==expected,"The deployed cannon fires on the original owner visit");
            if (visit==trial.firstVolley)
                check(game.objectGraphicForTesting(cannon)==trial.firingGraphic &&
                      game.objectInitialFrameForTesting(cannon)==trial.releaseFrame,
                      "The cannon releases on its configured one-shot sprite frame");
            if (trial.secondVolley && visit==11)
                check(game.objectGraphicForTesting(cannon)==standing,"The completed one-shot sprite returns to the reload pose");
        }
    }
    std::puts("PASS: deployed siege cannon firing and reload frames across eight civilizations");
}

static void packedCannonGateChecks(swgb::Assets &assets) {
    swgb::Scenario scene;
    scene.map.width=scene.map.height=40;
    scene.map.tiles.resize(1600);
    scene.nextUnitId=1;
    scene.playerSlotCount=2;
    swgb::Game game(assets);
    std::string error;
    for (int civ=1;civ<=8;++civ) for (int type:{169,951}) {
        scene.civilizations.fill(civ);
        for (int i=0;i<2;++i) {
            auto &slot=scene.players[i];
            slot.active=slot.human=true;
            slot.civilization=civ;
            slot.diplomacy[i?1:2]=3;
        }
        check(game.initScenario(scene,&error),error.c_str());
        const auto gate=game.spawnObjectForTesting(civ,64,1,20.5f,20.f);
        const auto cannon=game.spawnObjectForTesting(civ,type,1,17.5f,20.5f);
        const auto outsider=game.spawnObjectForTesting(civ,type,2,30.f,30.f);
        check(gate && cannon && outsider,"Place a gate and two packed cannons");
        check(!game.positionPassableForTesting(outsider,20.5f,20.f),
              "A closed enemy gate blocks a packed cannon");
        game.setDiplomacyForTesting(1,2,0);
        check(game.positionPassableForTesting(outsider,20.5f,20.f),
              "A gate admits an allied packed cannon");
        check(game.setGateLockedForTesting(gate,true) && !game.positionPassableForTesting(cannon,20.5f,20.f),
              "Locking a gate blocks even the owner's packed cannon");
        check(game.setGateLockedForTesting(gate,false) && game.pathReachesForTesting(cannon,20.5f,20.f) &&
              game.issuePointMoveForTesting(cannon,24.5f,20.5f),"Route a packed cannon through an unlocked gate");
        for (int i=0;i<200;++i) game.update(.075f,{});
        const auto pos=game.objectPosition(cannon);
        check(std::hypot(pos[0]-24.5f,pos[1]-20.5f)<.25f,
              "The packed cannon crosses the gate instead of sliding along its footprint");
    }
}

static void packedCannonContextChecks(swgb::Assets &assets) {
    constexpr int packed[]={951,952,954,953,169,955,1531,1532};
    constexpr int deployed[]={983,984,986,985,468,987,1537,1538};
    swgb::Scenario scene;
    scene.map.width=scene.map.height=40;
    scene.map.tiles.resize(1600);
    scene.nextUnitId=1;
    scene.playerSlotCount=2;
    swgb::Game game(assets);
    game.setClassicHud(true);
    game.setKeyboardMouseControls(true);
    std::string error;
    for (int i=0;i<8;++i) for (bool aircraft:{false,true}) {
        const int civ=i+1;
        scene.civilizations.fill(civ);
        for (int p=0;p<2;++p) {
            auto &slot=scene.players[p];
            slot.active=slot.human=true;
            slot.civilization=civ;
            slot.diplomacy[p?1:2]=3;
        }
        check(game.initScenario(scene,&error),error.c_str());
        const auto cannon=game.spawnObjectForTesting(civ,packed[i],1,13.f,20.f);
        const auto target=game.spawnObjectForTesting(civ,aircraft?773:317,2,23.f,20.f);
        game.setAttackModeForTesting(target,3);
        game.update(.075f,{});
        check(cannon && target && game.selectObjectForTesting(cannon) && game.lookAtObject(target),
              "Select a packed cannon and center the target");
        swgb::InputState click;
        click.screenW=960;
        click.screenH=544;
        check(game.objectVisibleForTesting(target) &&
              game.objectScreenPosition(target,960,544,click.pointerX,click.pointerY),
              "Locate the visible target for a right-click");
        check(!game.canAttackTargetForTesting(cannon,target),"Packed cannons cannot fire directly");
        click.commandPressed=true;
        game.update(0,click);
        for (int tick=0;tick<170;++tick) game.update(.075f,{});
        if (aircraft) {
            check(game.objectUnitId(cannon)==packed[i] && !game.attackTargetForTesting(cannon),
                  "An enemy aircraft does not trigger deployment");
        } else {
            check(game.objectUnitId(cannon)==deployed[i] && game.attackTargetForTesting(cannon)==target &&
                  std::abs(game.objectPosition(cannon)[0]-13.f)<.01f,
                  "Right-clicking an in-range airbase deploys the cannon in place and keeps the target");
        }
    }
    // Republic 7 starts with a pair of cannons. After deployment each still
    // accepts Pack, but neither can travel until the transform completes.
    for (int i=0;i<8;++i) {
        const int civ=i+1;
        scene.civilizations.fill(civ);
        for (int p=0;p<2;++p) {
            auto &slot=scene.players[p];
            slot.active=slot.human=true;
            slot.civilization=civ;
            slot.diplomacy[p?1:2]=3;
        }
        check(game.initScenario(scene,&error),error.c_str());
        const auto first=game.spawnObjectForTesting(civ,deployed[i],1,18,20);
        const auto second=game.spawnObjectForTesting(civ,deployed[i],1,21,20);
        const auto enemy=game.spawnObjectForTesting(civ,deployed[i],2,19,23);
        check(first && second && enemy && game.lookAtObject(first),"Locate the cannon battery");
        auto select=[&](uint32_t id,bool add) {
            swgb::InputState click;
            check(game.objectScreenPosition(id,960,544,click.pointerX,click.pointerY),
                  "Project the cannon for mouse selection");
            click.selectPressed=true;
            click.addToSelection=add;
            game.update(0,click);
        };
        select(first,false);
        select(second,true);
        const std::vector<uint32_t> pair{first,second};
        check(game.selectedObjectIds()==pair,"Shift-click joins two deployed cannons");
        select(enemy,true);
        check(game.selectedObjectIds()==pair,"A hostile cannon cannot join the group");
        select(second,true);
        check(game.selectedObjectIds()==std::vector<uint32_t>{first},"Shift-click removes a deployed cannon");
        select(first,false);
        select(first,false);
        check(game.selectedObjectIds()==pair,"Double-click selects only friendly deployed cannons");
        check(game.classicHudIconForTesting(1)==12,"The battery offers Pack");
        swgb::InputState pack;
        pack.pointerX=pack.boxStartX=62*1.2f;
        pack.pointerY=pack.boxStartY=340+20*1.2f;
        pack.pointerPressed=pack.pointerHeld=true;
        game.update(0,pack);
        pack.pointerPressed=pack.pointerHeld=false;
        pack.selectPressed=true;
        game.update(0,pack);
        for (int tick=0;tick<160;++tick) game.update(.075f,{});
        check(game.objectUnitId(first)==packed[i] && game.objectUnitId(second)==packed[i] &&
              game.objectUnitId(enemy)==deployed[i],"One Pack command transforms both friendly cannons");
    }
}

static void deployedSiegeCannonOrderChecks(swgb::Assets &assets) {
    swgb::Scenario scene;
    scene.map.width=scene.map.height=40;
    scene.map.tiles.resize(1600);
    scene.nextUnitId=1;
    scene.playerSlotCount=2;
    scene.civilizations.fill(1);
    for (int i=0;i<2;++i) {
        auto &slot=scene.players[i];
        slot.active=slot.human=true;
        slot.civilization=1;
        slot.diplomacy[i?1:2]=3;
    }
    swgb::Game game(assets);
    std::string error;
    for (bool human:{true,false}) {
        scene.players[1].human=human;
        for (float gap:{3.98f,4.f,4.02f,15.98f,16.f,16.02f}) {
            check(game.initScenario(scene,&error),error.c_str());
            const auto cannon=game.spawnObjectForTesting(1,983,2,20.5f,20.5f);
            const auto enemy=game.spawnObjectForTesting(1,469,1,20.5f,20.5f-gap-.75f);
            game.setAttackModeForTesting(cannon,3);
            game.setAttackModeForTesting(enemy,3);
            const bool inRange=gap>=4.f && gap<=16.f;
            const bool packs=!human && !inRange;
            check(game.issueGroupAttackForTesting({cannon},enemy),"Order the deployed cannon to attack a mech");
            check(game.attackTargetForTesting(cannon)==(packs?0:enemy),
                  "The computer starts packing without saving an out-of-range target");
            game.update(.075f,{});
            check(game.attackTargetForTesting(cannon)==(inRange?enemy:0),
                  "A deployed cannon uses inclusive minimum and maximum weapon range");
            if (!packs) continue;

            const bool resumes=gap>16.f;
            const auto replacement=game.spawnObjectForTesting(1,resumes?109:469,1,30.5f,20.5f);
            game.setAttackModeForTesting(replacement,3);
            for (int visit=2;visit<149;++visit) {
                if (visit==12) game.issueGroupAttackForTesting({cannon},replacement);
                if (visit==20) game.issuePointMoveForTesting(cannon,23.5f,20.5f);
                game.update(.075f,{});
            }
            check(game.objectUnitId(cannon)==983 && !game.attackTargetForTesting(cannon),
                  "Replacement attack and move orders leave the pack action in progress");
            game.update(.075f,{});
            check(game.objectUnitId(cannon)==951 && !game.attackTargetForTesting(cannon),
                  "The original pack order completes on visit 149 without a target");

            if (resumes) game.setAttackModeForTesting(cannon,0);
            check(game.issueGroupAttackForTesting({cannon},replacement),"Order the traveling cannon to deploy");
            for (int visit=1;visit<150;++visit) {
                if (visit==12) game.issueGroupAttackForTesting({cannon},enemy);
                if (visit==20) game.issuePointMoveForTesting(cannon,23.5f,20.5f);
                game.update(.075f,{});
            }
            check(game.objectUnitId(cannon)==951,"Deployment stays active through replacement orders");
            game.update(.075f,{});
            check(game.objectUnitId(cannon)==983,"Deployment completes after the approach and 149 work updates");
            check(!game.attackTargetForTesting(cannon),
                  "The deployment target waits until the cannon's owner is selected");
            check(game.selectedActorOwnerForTesting()==2,"Deployment completes just before the selected owner visit");
            game.update(.075f,{});
            check(game.attackTargetForTesting(cannon)==(resumes?replacement:0),
                  "The cannon's selected owner admits its eligible deployment target when stance allows");
        }
    }
    std::puts("PASS: deployed cannon range boundaries and uninterrupted transformations");
}

static void projectileAccuracyChecks(swgb::Assets &assets) {
    struct Trial {
        int civ, shooter, victim;
        float distance;
        unsigned seed;
        int damage, impactVisit;
        bool moving=false;
    };
    const Trial trials[] = {
        {2,452,83,3,45,8,10},
        {2,452,83,3,6000,0,0,true},
        {1,983,83,7,6000,0,0},
        {1,448,83,3,45,0,0},
        {1,773,1036,3,6000,14,5},
    };
    for (const auto &trial : trials) {
        swgb::Scenario scene;
        scene.map.width=scene.map.height=40;
        scene.map.tiles.resize(1600);
        scene.nextUnitId=1;
        scene.playerSlotCount=2;
        scene.civilizations.fill(trial.civ);
        for (int i=0;i<2;++i) {
            auto &slot=scene.players[i];
            slot.active=slot.human=true;
            slot.civilization=trial.civ;
            slot.diplomacy[i?1:2]=3;
        }
        swgb::Game game(assets);
        std::string err;
        check(game.initScenario(scene,&err),err.c_str());
        const auto shooter=game.spawnObjectForTesting(trial.civ,trial.shooter,1,20,20);
        const auto victim=game.spawnObjectForTesting(trial.civ,trial.victim,2,20,20-trial.distance);
        game.setAttackModeForTesting(shooter,3);
        game.setAttackModeForTesting(victim,3);
        check(game.issueAttackForTesting(shooter,victim),"Issue the targeted attack");
        const auto hp=game.objectHitPoints(victim);
        bool launched=false;
        int hit=0;
        for (int tick=1;tick<=80;++tick) {
            if (tick==1 && trial.moving)
                check(game.issuePointMoveForTesting(victim,21.5f,20.5f-trial.distance),"Move the worker across the shot");
            if (!launched) game.seedLegacyRandomForTesting(trial.seed);
            game.update(.075f,{});
            launched=game.projectilesLaunchedForTesting()>0;
            if (game.objectHitPoints(victim)!=hp) {
                hit=tick;
                break;
            }
            if (launched && !game.projectileCountForTesting()) break;
        }
        check(launched && (hit || !game.projectileCountForTesting()),"Resolve the projectile before checking damage");
        check(hit==trial.impactVisit && hp-game.objectHitPoints(victim)==trial.damage,
              "The projectile's seeded accuracy, impact visit and damage match the original");
    }
    std::puts("PASS: original projectile construction and accuracy against stationary and moving units");
}

static void combatModifierChecks(swgb::Assets &assets) {
    projectileAccuracyChecks(assets);
    mobileVolleyCadenceChecks(assets);
    rangedTrooperReloadSpriteCheck(assets);
    deployedSiegeCannonFiringChecks(assets);
    deployedSiegeCannonOrderChecks(assets);
    packedCannonGateChecks(assets);
    packedCannonContextChecks(assets);
    interruptedGarrisonVolleyChecks(assets);
    flyingMeleeHeightChecks(assets);
    buildingFireChecks(assets);
    {
        swgb::Game duel(assets);std::string setupError;
        check(duel.init(0x5A17,64,&setupError,6,1),setupError.c_str());
        const auto missileShip=duel.spawnObjectForTesting(6,926,1,18.5f,18.5f);
        const auto watchpost=duel.spawnObjectForTesting(1,79,2,20.5f,18.5f);
        check(missileShip && watchpost,"Place the Wookiee missile ship opposite an Imperial turret");
        const int before=duel.objectAttackDamage(watchpost,missileShip);
        check(duel.researchTechnologyForTesting(1,183),"Research Redesigned Specifications");
        check(duel.unitArmourForTesting(missileShip,10)==1000 &&
              before==4 && duel.objectAttackDamage(watchpost,missileShip)==3,
              "Redesigned Specifications keeps the missile ship's missing armour class and its damage fallback");
    }
    {
        swgb::Scenario scene;
        scene.map.width=scene.map.height=24;
        scene.map.tiles.resize(24*24);
        scene.nextUnitId=1;
        scene.playerSlotCount=2;
        scene.civilizations.fill(1);
        for (auto &player:scene.players) player.human=true;
        scene.players[0].active=scene.players[1].active=true;
        swgb::Game duel(assets);
        std::string error;
        check(duel.initScenario(scene,&error),error.c_str());
        auto engagement=scene;
        engagement.players[0].diplomacy[2]=engagement.players[1].diplomacy[1]=3;
        for (int civ = 1; civ <= 8; ++civ) {
            auto scene = engagement;
            scene.civilizations[0] = scene.players[0].civilization = civ;
            check(duel.initScenario(scene, &error), error.c_str());
            const auto &units = assets.dat().civs.at(civ).units;
            const auto mech = std::find_if(units.begin(), units.end(), [civ](const auto &unit) {
                return unit.exists && unit.civilization == civ && unit.name.rfind("UNIT-M3TR", 0) == 0;
            });
            check(mech != units.end() && mech->rotationSpeed == .1f, "Faction has its eight-direction assault mech");
            for (const bool ground : {false,true}) {
                const auto walker = duel.spawnObjectForTesting(civ, mech->id, 1, 13.f, 8.f);
                if (ground) {
                    check(duel.issueAttackGroundForTesting(walker, 6.f, 8.f), "Order the mech to bombard a point behind it");
                } else {
                    const auto rear = duel.spawnObjectForTesting(1, 70, 2, 6.f, 8.f);
                    check(duel.issueAttackForTesting(walker, rear), "Order the mech to attack a prefab behind it");
                }
                duel.update(.05f, {});
                check(duel.objectFacing(walker) == 0.f && !duel.attackShotPendingForTesting(walker) &&
                      duel.projectilesLaunchedForTesting() == 0, "A rear target must wait for the first turn");
                duel.update(.1f, {});
                check(std::abs(duel.objectFacing(walker) + .7853982f) < .001f &&
                      !duel.attackShotPendingForTesting(walker), "The mech turns one facet before starting its salvo");
                // Original world updates at 200, 250, 300, 350, 400, 450 and 500 ms.
                for (int facet : {1,2,2,3,3,3,4}) {
                    duel.update(.05f, {});
                    const float expected = -facet * .7853981634f;
                    check(std::cos(duel.objectFacing(walker)-expected) > .99999f,
                          "The mech follows the original turn clock through its rear arc");
                    if (facet < 4)
                        check(!duel.attackShotPendingForTesting(walker) && !duel.projectilesLaunchedForTesting(),
                              "The mech holds its weapon until aligned");
                }
                for (int step=0; step<60 && !duel.projectilesLaunchedForTesting(); ++step) duel.update(.05f, {});
                check(duel.projectilesLaunchedForTesting() > 0 && std::cos(duel.objectFacing(walker)) < -.99f,
                      "The mech fires after completing its turn");
                check(duel.initScenario(scene, &error), error.c_str());
            }
            const auto padawan = std::find_if(units.begin(), units.end(), [civ](const auto &unit) {
                return unit.exists && unit.civilization == civ && unit.name2 == "UNIT-JEDI2" && unit.cls == 50;
            });
            check(padawan != units.end(), "Civilization has a melee Force user");
            const auto fighter = duel.spawnObjectForTesting(civ, padawan->id, 1, 10.f, 12.f);
            const auto target = duel.spawnObjectForTesting(1, 70, 2, 11.f, 12.f);
            check(duel.issueAttackForTesting(fighter, target), "Order a melee attack on a prefab");
            const auto *graphic = assets.dat().graphic(padawan->attackGraphic);
            check(graphic && graphic->frameCount >= 4, "Melee fixture has an attack animation");
            const float hp = duel.objectHitPoints(target);
            const float midpoint = (graphic->frameCount / 2) * graphic->frameDuration;
            int ticks = 0;
            while (ticks * .05f < midpoint + .15f && duel.objectHitPoints(target) == hp) {
                duel.update(.05f, {});
                ++ticks;
            }
            check(duel.objectHitPoints(target) < hp && ticks * .05f >= midpoint,
                  "A melee Force user deals the first hit when the attack sprite reaches its midpoint");
        }
        {
            check(duel.initScenario(engagement, &error), error.c_str());
            const auto worker = duel.spawnObjectForTesting(1, 83, 2, 12.f, 12.f);
            for (int prototype : {949, 1109, 1256}) {
                const auto actor = duel.spawnObjectForTesting(1, prototype, 1, 10.f, 12.f);
                check(actor && worker && !duel.canAttackTargetForTesting(actor, worker) &&
                      !duel.issueAttackForTesting(actor, worker),
                      "An attack graphic alone does not let a campaign character attack a worker");
            }
        }
        {
            check(duel.initScenario(engagement,&error),error.c_str());
            const auto cannon=duel.spawnObjectForTesting(1,169,1,7.5f,7.5f);
            duel.setClassicHud(true);
            duel.setKeyboardMouseControls(true);
            check(duel.selectObjectForTesting(cannon) && duel.classicHudIconForTesting(0)==13,
                  "A packed cannon offers Deploy in the original command slot");
            auto clickAt=[&](float x,float y) {
                swgb::InputState input;
                input.pointerX=input.boxStartX=x*1.2f;
                input.pointerY=input.boxStartY=340+y*1.2f;
                input.pointerPressed=input.pointerHeld=true;
                duel.update(0,input);
                input.pointerPressed=input.pointerHeld=false;
                input.selectPressed=true;
                duel.update(0,input);
            };
            auto click=[&](size_t slot) {clickAt(20+float(slot%4)*42,20+float(slot/4)*42);};
            const auto shortcut=[&](swgb::Game::HudShortcut command,int slot) {
                swgb::InputState click;
                check(duel.collectHudShortcut(command,click) &&
                      swgb::ClassicHudLayout(960,544).slot(click.pointerX,click.pointerY)==slot,
                      "Cannon shortcut follows the current transform state");
                return click;
            };
            check(duel.damageObjectForTesting(cannon,60.f),"Damage the traveling cannon");
            duel.update(0,shortcut(swgb::Game::HudShortcut::Deploy,0));
            check(duel.objectGraphicForTesting(cannon)==332,
                  "Deploy starts the packed cannon's construction animation");
            for (int i=0;i<148;++i) duel.update(.075f,{});
            check(duel.objectUnitId(cannon)==169,"The cannon remains packed until its final work update");
            duel.update(.075f,{});
            check(duel.objectUnitId(cannon)==468 && std::abs(duel.objectHitPoints(cannon)-90.f)<.001f,
                  "Deploy replaces the prototype on the same living cannon");
            check(duel.classicHudIconForTesting(1)==12 && duel.classicHudIconForTesting(2)==60,
                  "A deployed cannon offers Pack and Attack Ground in their original slots");
            shortcut(swgb::Game::HudShortcut::AttackGround,2);
            duel.update(0,shortcut(swgb::Game::HudShortcut::Pack,1));
            for (int i=0;i<148;++i) duel.update(.075f,{});
            check(duel.objectUnitId(cannon)==468,"Pack also accumulates 149 work updates");
            duel.update(.075f,{});
            check(duel.objectUnitId(cannon)==169,"Pack restores the traveling cannon");
            click(0);
            duel.update(.075f,{});
            clickAt(200,140);
            for (int i=0;i<160;++i) duel.update(.075f,{});
            check(duel.objectUnitId(cannon)==169 && duel.classicHudIconForTesting(0)==13,
                  "Cancel preserves the packed cannon and restores its command");
            const auto enemy=duel.spawnObjectForTesting(2,109,2,18.5f,7.5f);
            check(duel.issueGroupAttackForTesting({cannon},enemy),"A packed cannon accepts an enemy target");
            for (int i=0;i<150;++i) duel.update(.075f,{});
            while (duel.selectedActorOwnerForTesting()!=1) duel.update(.075f,{});
            duel.update(.075f,{});
            check(duel.objectUnitId(cannon)==468 && duel.attackTargetForTesting(cannon)==enemy,
                  "Targeted deployment retains the original enemy for the attack action");
            check(duel.issuePointMoveForTesting(cannon,3.5f,7.5f),"A move request starts packing a deployed cannon");
            for (int i=0;i<149;++i) duel.update(.075f,{});
            check(duel.objectUnitId(cannon)==169,"The deployed weapon finishes packing for travel");
            const auto distant=duel.spawnObjectForTesting(1,169,1,1.5f,1.5f);
            const auto farEnemy=duel.spawnObjectForTesting(2,109,2,21.5f,21.5f);
            check(duel.issueGroupAttackForTesting({distant},farEnemy),"Accept the distant cannon target");
            for(int i=0;i<600 && duel.objectUnitId(distant)==169;++i) duel.update(.075f,{});
            check(duel.objectUnitId(distant)==468 && duel.objectPosition(distant)[0]>2.5f,
                  "A packed cannon travels into weapon range before deploying");
        }
        {
            auto gateScene=engagement;
            swgb::ScenarioUnit gate;
            gate.unitId=64;gate.spawnId=21;gate.player=2;gate.state=2;gate.x=gate.y=12.f;
            gateScene.units.push_back(gate);
            gateScene.nextUnitId=22;
            for (float offset:{-5.4f,-5.1f,5.1f,5.4f}) {
                check(duel.initScenario(gateScene,&error),error.c_str());
                const auto attacker=duel.spawnObjectForTesting(1,307,1,12.f,12.f+offset);
                check(duel.issueAttackForTesting(attacker,21),"Trooper accepts the gate target");
                duel.update(.075f,{});
                check(duel.attackShotPendingForTesting(attacker)==(std::abs(offset)<5.2f),
                      "The original firing range includes the two live gate posts");
            }
        }
        {
            check(duel.initScenario(engagement,&error),error.c_str());
            const auto attacker=duel.spawnObjectForTesting(1,307,1,5,5);
            const auto gate=duel.spawnObjectForTesting(2,64,2,10,5);
            const auto post=duel.spawnObjectForTesting(2,81,2,10,6.5f);
            check(duel.linkAnnexForTesting(post,gate),"Attach the test gate post");
            auto &weapon=*const_cast<swgb::dat::Unit *>(duel.unitPrototypeForTesting(1,307));
            auto &center=*const_cast<swgb::dat::Unit *>(duel.unitPrototypeForTesting(2,64));
            auto &part=*const_cast<swgb::dat::Unit *>(duel.unitPrototypeForTesting(2,81));
            const auto attacks=weapon.attacks, armor=center.armours, postArmor=part.armours;
            weapon.attacks={{4,10}};center.armours={{4,2}};part.armours={{4,9}};
            const float hp=duel.objectHitPoints(gate),postHp=duel.objectHitPoints(post);
            duel.resolveContactForTesting(attacker,post,10,6.5f);
            weapon.attacks=attacks;center.armours=armor;part.armours=postArmor;
            check(duel.objectHitPoints(gate)==hp-8.f && duel.objectHitPoints(post)==postHp,
                  "A gate-post impact applies the parent's armor and health");
            const auto cannon=duel.spawnObjectForTesting(1,192,1,3,5);
            check(duel.issueAttackForTesting(cannon,post) && duel.attackTargetForTesting(cannon)==gate,
                  "An artillery order against an attached gate post targets its parent");
            check(duel.issueAttackForTesting(attacker,post) && duel.attackTargetForTesting(attacker)==post,
                  "A single-target trooper retains the post as its physical target");
        }
        for (float gapOffset:{-.005f,.005f}) {
            check(duel.initScenario(engagement,&error),error.c_str());
            const auto attacker=duel.spawnObjectForTesting(1,307,1,7.f,7.f);
            duel.spawnObjectForTesting(1,83,1,13.f,8.f);
            const auto target=duel.spawnObjectForTesting(2,83,2,14.f,7.f);
            duel.setAttackModeForTesting(target,3);
            check(duel.issueAttackForTesting(attacker,target),"The trooper pursues a distant worker");
            duel.update(.075f,{});
            const int refs=duel.objectTaskReferencesForTesting(target);
            check(refs>=2,"Both the attack and its movement child refer to the worker");
            const auto pos=duel.objectPosition(attacker);
            const auto *weapon=duel.unitPrototypeForTesting(1,307);
            const auto *body=duel.unitPrototypeForTesting(2,83);
            const float distance=weapon->maxRange+weapon->collisionSize[0]+body->collisionSize[0]+gapOffset;
            check(duel.moveObjectForTesting(target,pos[0]+distance,pos[1]),"The target crosses the weapon boundary");
            duel.update(.001f,{});
            check(duel.attackShotPendingForTesting(attacker)==(gapOffset<0),
                  "An existing chase releases at the weapon range between footprints");
        }
        for (const int master : {83,307}) {
            const bool melee = master==83;
            const auto *weapon = duel.unitPrototypeForTesting(1,master);
            const auto *body = duel.unitPrototypeForTesting(2,83);
            const float edgeLimit = melee ? .5f : weapon->maxRange;
            const float width=weapon->collisionSize[0]+body->collisionSize[0];
            const float height=weapon->collisionSize[1]+body->collisionSize[1];
            for (float offset : {-.025f,.025f}) {
                check(duel.initScenario(engagement,&error),error.c_str());
                const auto attacker=duel.spawnObjectForTesting(1,master,1,7.f,7.f);
                const float diagonal=(edgeLimit+offset)/std::sqrt(2.f);
                const auto target=duel.spawnObjectForTesting(2,83,2,
                    7.f+width+diagonal,
                    7.f+height+diagonal);
                check(duel.issueAttackForTesting(attacker,target),"The unit accepts the diagonal target");
                const float before=duel.objectHitPoints(target);
                duel.update(.075f,{});
                check(duel.objectHitPoints(target)==before &&
                      duel.attackShotPendingForTesting(attacker)==(offset<0.f),
                      "The attack starts its animation only within weapon range between both rectangular bodies");
            }
        }
        check(duel.initScenario(scene,&error),error.c_str());
        {
            const auto rear=duel.spawnObjectForTesting(1,691,1,7.7791f,16.4193f);
            const auto front=duel.spawnObjectForTesting(1,691,1,8.3392f,15.5309f);
            check(front && rear && duel.issueAttackGroundForTesting(front,10.75f,6.25f) &&
                  duel.issueAttackGroundForTesting(rear,10.75f,6.25f),
                  "Order both artillery pieces to bombard the same point");
            const int firing=assets.dat().civs.at(1).units.at(691).attackGraphic;
            for (int tick=0;tick<400 && duel.objectGraphicForTesting(rear)!=firing;++tick)
                duel.update(.075f,{});
            check(duel.objectGraphicForTesting(rear)==firing && duel.objectPosition(rear)[1]<16.f,
                  "Rear artillery can detour past a firing gun and begin its own volley");
        }
        check(duel.initScenario(scene,&error),error.c_str());
        const auto cannon=duel.spawnObjectForTesting(1,192,1,3.5f,9.5f);
        const auto worker=duel.spawnObjectForTesting(1,83,1,11.5f,9.5f);
        const auto hp=duel.objectHitPoints(worker);
        check(duel.issueAttackGroundForTesting(cannon,11.5f,9.5f),"Heavy artillery accepts the ground point");
        for (int tick=0;tick<150 && !duel.projectilesLaunchedForTesting();++tick)
            duel.update(.075f,{});
        check(duel.projectileCountForTesting()==2 && duel.projectileUnitForTesting(0)==369 &&
              duel.projectileUnitForTesting(1)==656,"Ground volley fires the scattered bolt before the primary");
        check(duel.objectHitPoints(worker)==hp,"The ground order waits for physical impact");
        for (int tick=0;tick<150 && duel.objectHitPoints(worker)==hp;++tick)
            duel.update(.075f,{});
        check(duel.objectHitPoints(worker)<hp,"An artillery ground impact reaches a friendly worker in its footprint");
        scene.players[0].diplomacy[2]=scene.players[1].diplomacy[1]=3;
        check(duel.initScenario(scene,&error),error.c_str());
        const auto battery=duel.spawnObjectForTesting(1,192,1,3.5f,9.5f);
        const auto enemy=duel.spawnObjectForTesting(1,83,2,11.5f,9.5f);
        duel.spawnObjectForTesting(1,83,1,12.f,9.5f);
        duel.setAttackModeForTesting(enemy,3);
        check(duel.issueAttackForTesting(battery,enemy),"Heavy artillery accepts the unit target");
        for (int tick=0;tick<150 && !duel.projectilesLaunchedForTesting();++tick)
            duel.update(.075f,{});
        check(duel.projectileCountForTesting()==2 && duel.projectileUnitForTesting(0)==369 &&
              duel.projectileUnitForTesting(1)==656,"A mobile object-targeted volley publishes the same original bolt order");
    }

    {
        swgb::Scenario scene;
        scene.map.width=scene.map.height=24;
        scene.map.tiles.resize(24*24);
        scene.nextUnitId=1;
        scene.playerSlotCount=2;
        scene.civilizations.fill(1);
        for (auto &player : scene.players) player.human=true;
        scene.players[0].active=scene.players[1].active=true;
        swgb::Game duel(assets);
        std::string error;
        check(duel.initScenario(scene,&error),error.c_str());
        const auto shooter=duel.spawnObjectForTesting(1,192,1,1.5f,1.5f);
        const auto spawn=[&](int owner,float x,float y) {
            const auto body=duel.spawnObjectForTesting(1,83,owner,x,y);
            duel.setAttackModeForTesting(body,3);
            return body;
        };
        const auto first=spawn(1,9.5f,9.5f);
        const auto second=spawn(1,9.5f,9.5f);
        const auto last=spawn(1,9.5f,9.5f);
        const auto side=spawn(1,10.625f,9.5f);
        const auto outside=spawn(1,10.625f,10.625f);
        duel.moveObjectForTesting(first,14.5f,14.5f);
        duel.moveObjectForTesting(first,9.5f,9.5f);
        auto &artillery=*const_cast<swgb::dat::Unit *>(duel.unitPrototypeForTesting(1,192));
        artillery.accuracyPercent=50;
        // The departed member swaps with the last; re-entry appends. The next
        // original map row contains the worker whose footprint clips the blast.
        const std::array<uint32_t,4> order={last,second,first,side};
        std::array<float,4> health{};
        uint32_t expected=1;
        duel.setAmbientRandomForTesting(expected);
        for (size_t n=0;n<order.size();++n) {
            health[n]=duel.objectHitPoints(order[n]);
            if (swgb::genieRandomDraw(expected)*100/32767<=50)
                health[n]-=duel.objectAttackDamage(shooter,order[n]);
        }
        duel.resolveContactForTesting(shooter,second,9.5f,9.5f);
        for (size_t n=0;n<order.size();++n)
            check(duel.objectHitPoints(order[n])==health[n],"Blast rolls follow the original map tile and member order");
        check(duel.legacyRandomForTesting()==expected && duel.objectHitPoints(outside)==duel.objectMaxHitPoints(outside),
              "A clipped rectangular footprint consumes one blast roll, a diagonal outside it consumes none");
        artillery.accuracyPercent=100;
        artillery.cls=35;
        duel.resolveContactForTesting(shooter,0,9.5f,9.5f);
        check(duel.legacyRandomForTesting()==expected,"Class 35 ground splash skips untargeted mobile units");
        duel.resolveContactForTesting(shooter,second,9.5f,9.5f);
        swgb::genieRandomDraw(expected);
        check(duel.legacyRandomForTesting()==expected && duel.objectHitPoints(second)<health[1],
              "Class 35 retains its explicit mobile target for a ranged blast");
        artillery.cls=32;
        artillery.maxRange=.5f;
        const float sideBefore=duel.objectHitPoints(side);
        duel.resolveContactForTesting(shooter,side,9.5f,9.5f);
        swgb::genieRandomDraw(expected);
        check(duel.legacyRandomForTesting()==expected && duel.objectHitPoints(side)<sideBefore,
              "Point-blank splash skips friendlies before the separate direct-target roll");
        check(duel.researchTechnologyForTesting(1,179),"Research Heavy Weapons Engineers");
        // Reacquire the master after research and isolate the two range boundaries.
        auto &upgraded=*const_cast<swgb::dat::Unit *>(duel.unitPrototypeForTesting(1,192));
        upgraded.accuracyPercent=100;
        upgraded.maxRange=0.f;
        check(duel.unitAttributeForTesting(shooter,12,upgraded.maxRange)==1.f,
              "Research adds one tile to the artillery test weapon");
        const auto atBoundary=duel.objectHitPoints(side);
        duel.resolveContactForTesting(shooter,side,9.5f,9.5f);
        check(duel.objectHitPoints(side)==atBoundary,
              "A one-tile blast skips friends and has no separate point-blank hit");
        upgraded.maxRange=.5f;
        const auto bystander=spawn(1,16.5f,16.5f);
        const auto beforeRangedShot=duel.objectHitPoints(bystander);
        duel.resolveContactForTesting(shooter,0,16.5f,16.5f);
        check(duel.objectHitPoints(bystander)<beforeRangedShot,
              "An upgraded blast beyond one tile includes friendly bystanders");
    }

    {
        swgb::ProjectileContactGrid grid;
        grid.reset(32);
        const auto place=[&](size_t id,float x,float y) {
            grid.registerBody(id,{x-.2f,y-.2f,x+.2f,y+.2f});
        };
        const auto query=[&](float lo,float hi) {
            std::vector<size_t> ids;
            grid.visit({lo-.1f,14.9f,hi+.1f,15.1f},[&](size_t id) {ids.push_back(id);return true;});
            return ids;
        };
        for (size_t id : {3,4,5}) place(id,11.f+.5f*(id-3),15);
        place(2,13,15);
        place(3,20,20);
        check(query(10,13)==std::vector<size_t>({2,4,5}),"Leaving a contact cell moves its last body into the released slot");
        place(3,11,15);
        check(query(10,13)==std::vector<size_t>({2,4,5,3}),"Returning to the contact cell appends the body");
        swgb::ProjectileContactGrid crossed;
        crossed.reset(32);
        for (size_t id : {3,4,5}) {
            const float x=15.5f+.5f*(id-3);
            crossed.registerBody(id,{x-.2f,14.8f,x+.2f,15.2f});
        }
        std::vector<size_t> order;
        crossed.visit({14.9f,14.9f,17.1f,15.1f},[&](size_t id){order.push_back(id);return true;});
        check(order==std::vector<size_t>({4,3,5}),"A straddling shape precedes the smaller cells on both sides");
    }

    {
        // Original 55bbc0/4449c0. A light turret does six damage to a
        // worker on level ground; its projectile must retain fractional HP.
        for (const int profile : {-2,-1,0,9}) {
            for (const bool reverse : {false,true}) {
                swgb::Scenario scene;
                scene.map.width=scene.map.height=24;
                scene.map.tiles.resize(24*24);
                scene.nextUnitId=4;
                scene.playerSlotCount=2;
                scene.civilizations.fill(1);
                for (auto &player : scene.players) player.human=true;
                scene.players[0].active=scene.players[1].active=true;
                scene.players[0].diplomacy[2]=scene.players[1].diplomacy[1]=3;
                if (profile==-2) {
                    for (int y=0;y<24;++y) for (int x=8;x<24;++x)
                        scene.map.tiles[size_t(y)*24+x].elevation=1;
                }
                const auto place=[&](int owner,int master,uint32_t id,float x,float face) {
                    swgb::ScenarioUnit object;
                    object.player=owner; object.unitId=master; object.spawnId=id;
                    object.x=x; object.y=7.5f; object.rotation=face; object.state=2;
                    scene.units.push_back(object);
                };
                if (profile>=0) place(0,264,1,7.5f,float(profile));
                place(1,79,2,reverse?9.5f:5.5f,0);
                place(2,83,3,reverse?5.5f:9.5f,0);
                swgb::Game duel(assets);
                std::string error;
                check(duel.initScenario(scene,&error),error.c_str());
                const float expected=profile==-2?(reverse?7.5f:4.5f):
                                     profile==0 && reverse?7.5f:6.f;
                if (profile==-1 && !reverse) {
                    auto &worker=*const_cast<swgb::dat::Unit *>(duel.unitPrototypeForTesting(2,83));
                    const auto saved=worker.armours;
                    const auto &turret=*duel.unitPrototypeForTesting(1,79);
                    const int attackClass=turret.attacks.front().cls;
                    worker.armours.push_back({int16_t(attackClass),100});
                    const float first=duel.objectAttackDamage(2,3);
                    worker.armours.push_back({int16_t(attackClass),-5});
                    const float last=duel.objectAttackDamage(2,3);
                    worker.armours=saved;
                    check(last>first,"An attack uses the last matching armour entry");
                }
                const float health=duel.objectHitPoints(3);
                check(duel.objectAttackDamage(2,3)==expected,
                      "Directional cliff and ground elevation change the estimated turret damage");
                duel.setAttackModeForTesting(3,3);
                duel.queueAttackForTesting(2,3);
                for (int tick=0;tick<200 && duel.objectHitPoints(3)==health;++tick)
                    duel.update(.075f,{});
                check(duel.objectHitPoints(3)==health-expected,
                      "An original turret shot preserves uphill and downhill fractional hit points");
                if (profile==-1 && !reverse) {
                    // Genuine type-zero turret, type-one tracking and type-three instant shots.
                    // Allied actors keep their automatic controllers from firing a second bolt.
                    scene.players[0].diplomacy[2]=scene.players[1].diplomacy[1]=0;
                    {
                        auto remote=scene;
                        remote.units.back().x=21.5f;
                        remote.units.back().y=21.5f;
                        remote.players[0].diplomacy[2]=remote.players[1].diplomacy[1]=1;
                        check(duel.initScenario(remote,&error),error.c_str());
                        duel.setLocalPlayerForTesting(2);
                        const auto origin=duel.objectPosition(2);
                        const auto aroundShooter=[&] {
                            int visible=0;
                            for (int dy=-5;dy<=5;++dy)
                                for (int dx=-5;dx<=5;++dx)
                                    visible+=duel.worldSoundVisibleForTesting(origin[0]+dx,origin[1]+dy);
                            return visible;
                        };
                        check(aroundShooter()==0,"The distant shooter starts outside the victim's sight");
                        duel.releaseBuildingVolleyForTesting(2,3);
                        check(duel.objectUnitId(4)==112 && duel.objectPlayer(4)==2 &&
                              duel.resourceDeathStateForTesting(4)==2 && aroundShooter()==97,
                              "A turret volley gives its victim a radius-five sight actor at the shooter");
                        for (int i=0;i<95;++i) duel.update(.075f,{});
                        check(duel.resourceDeathStateForTesting(4)==3 && aroundShooter()==97,
                              "The zero-HP sight actor still reveals the shooter on its last decay tick");
                        duel.update(.075f,{});
                        check(duel.resourceDeathStateForTesting(4)==7 && aroundShooter()==0 &&
                              duel.observedForTesting(2,int(origin[0]),int(origin[1])),
                              "Attack sight expires while the explored terrain remains on the map");
                        duel.update(.075f,{});
                        duel.update(.075f,{});
                        check(!duel.objectRegisteredForTesting(4),"The original sight actor retires on turn 98");
                        duel.releaseBuildingVolleyForTesting(2,3);
                        check(duel.objectUnitId(5)==112 && duel.objectPlayer(5)==2 && aroundShooter()==97,
                              "A later shot receives a fresh world ID and reveals the shooter again");
                        // The original 55c0c0 secondary factory passes no shooter to action 8.
                        auto garrison=scene;
                        garrison.units.front().unitId=109;
                        garrison.units.back().x=12.5f;
                        garrison.players[0].diplomacy[2]=garrison.players[1].diplomacy[1]=1;
                        check(duel.initScenario(garrison,&error),error.c_str());
                        auto &center=*const_cast<swgb::dat::Unit *>(duel.unitPrototypeForTesting(1,109));
                        auto &bolt=*const_cast<swgb::dat::Unit *>(duel.unitPrototypeForTesting(1,54));
                        const auto savedCount=center.totalProjectiles;
                        const auto savedAttack=bolt.attacks;
                        center.totalProjectiles=3;
                        duel.setAmbientRandomForTesting(6000);
                        duel.releaseBuildingVolleyForTesting(2,3);
                        center.totalProjectiles=savedCount;
                        check(duel.firstProjectileUnitForTesting()==54,"The Command Center fires its actual secondary bolt");
                        const float before=duel.objectHitPoints(3);
                        for (auto &entry:bolt.attacks) if (entry.amount>0) entry.amount+=11;
                        for (int i=0;i<60 && duel.projectileCountForTesting();++i) duel.update(.075f,{});
                        bolt.attacks=savedAttack;
                        check(duel.objectHitPoints(3)<=before-11.f,
                              "A secondary bolt applies its own attack table at impact");
                        remote.units.front().unitId=468; // Class-36 deployed heavy weapon.
                        check(duel.initScenario(remote,&error),error.c_str());
                        duel.releaseBuildingVolleyForTesting(2,3);
                        check(duel.objectUnitId(4)==112 && duel.objectResourceAmount(4)==14.f,
                              "A class-36 attack doubles the victim's sight-marker lifetime");
                        remote.units.front().unitId=109;
                        check(duel.initScenario(remote,&error),error.c_str());
                        duel.releaseBuildingVolleyForTesting(2,3);
                        check(!duel.objectRegisteredForTesting(4) && !duel.projectileCountForTesting(),
                              "An empty Command Center creates neither a sight actor nor a projectile");
                    }
                    {
                        check(duel.initScenario(scene,&error),error.c_str());
                        auto &turret=*const_cast<swgb::dat::Unit *>(duel.unitPrototypeForTesting(1,79));
                        const auto saved=turret.accuracyPercent;
                        turret.accuracyPercent=100;
                        duel.releaseBuildingVolleyForTesting(2,3);
                        turret.accuracyPercent=0;
                        for (int tick=0;tick<80 && duel.projectileCountForTesting();++tick)
                            duel.update(.075f,{});
                        turret.accuracyPercent=saved;
                        check(!duel.projectileCountForTesting() && duel.objectHitPoints(3)==40,
                              "A bolt reaches the worker, but zero attacker accuracy rejects its impact packet");
                    }
                    for (bool killShooter : {false,true}) {
                        check(duel.initScenario(scene,&error),error.c_str());
                        auto &turret=*const_cast<swgb::dat::Unit *>(duel.unitPrototypeForTesting(1,79));
                        auto &bolt=*const_cast<swgb::dat::Unit *>(duel.unitPrototypeForTesting(1,turret.projectileUnitId));
                        const auto savedAccuracy=bolt.accuracyPercent;
                        bolt.accuracyPercent=100; // Keep impact independent of the orphaned bolt's accuracy roll.
                        const auto savedAttacks=turret.attacks;
                        duel.releaseBuildingVolleyForTesting(2,3);
                        check(duel.projectileCountForTesting()==1,"The turret launched before its attack changed");
                        if (killShooter) {
                            check(duel.damageObjectForTesting(2,10000),"Remove the turret while its bolt is airborne");
                        } else {
                            for (auto &entry:turret.attacks)
                                if (entry.amount>0) entry.amount+=2;
                        }
                        const float impactDamage=killShooter?6.f:duel.objectAttackDamage(2,3);
                        for (int tick=0;tick<80 && duel.projectileCountForTesting();++tick)
                            duel.update(.075f,{});
                        bolt.accuracyPercent=savedAccuracy;
                        turret.attacks=savedAttacks;
                        check((killShooter || impactDamage>6.f) && duel.objectHitPoints(3)==40.f-impactDamage,
                              "Impact uses current attack values or the copied weapon after the turret dies");
                    }
                    {
                        auto opposing=scene;
                        opposing.units.back().unitId=79;
                        check(duel.initScenario(opposing,&error),error.c_str());
                        auto &first=*const_cast<swgb::dat::Unit *>(duel.unitPrototypeForTesting(1,79));
                        auto &second=*const_cast<swgb::dat::Unit *>(duel.unitPrototypeForTesting(2,79));
                        const auto savedFirst=first.projectileUnitId,savedSecond=second.projectileUnitId;
                        first.projectileUnitId=second.projectileUnitId=478; // Instant, empty attack table on the bolt.
                        duel.damageObjectForTesting(2,duel.objectHitPoints(2)-1.f);
                        duel.damageObjectForTesting(3,duel.objectHitPoints(3)-1.f);
                        duel.releaseBuildingVolleyForTesting(3,2);
                        duel.releaseBuildingVolleyForTesting(2,3);
                        first.projectileUnitId=savedFirst;
                        second.projectileUnitId=savedSecond;
                        check(duel.projectileCountForTesting()==2 && duel.registeredProjectilesForTesting()==2,
                              "Both turrets have an admitted instant projectile");
                        duel.update(.075f,{});
                        check(duel.objectHitPoints(2)<=0 && duel.objectHitPoints(3)<=0 &&
                              duel.projectileCountForTesting()==0 && duel.registeredProjectilesForTesting()==2,
                              "Both lethal bolts arrive even when the earlier owner destroys the other turret first");
                        duel.update(.075f,{});
                        check(duel.registeredProjectilesForTesting()==2,
                              "The two spent projectiles remain registered while displaying their dying sprites");
                        int visits=1;
                        while (visits<40 && duel.registeredProjectilesForTesting()) {
                            duel.update(.075f,{});
                            ++visits;
                        }
                        check(visits==20 && !duel.registeredProjectilesForTesting(),
                              "An 18-frame impact sprite releases its owner slot on the twentieth 75 ms visit");
                    }
                    for (int targetMaster : {70,1426}) {
                        check(duel.initScenario(scene,&error),error.c_str());
                        const auto cannon=duel.spawnObjectForTesting(1,468,1,7.5f,7.5f);
                        const auto building=duel.spawnObjectForTesting(1,targetMaster,2,12.5f,7.5f);
                        uint32_t expectedState=45;
                        duel.setAmbientRandomForTesting(expectedState);
                        swgb::genieRandomDraw(expectedState); // Firing slot.
                        // Projectile 371 chooses its facet, base frame and animated phase.
                        for (int draw=0;draw<3;++draw) swgb::genieRandomDraw(expectedState);
                        swgb::genieRandomDraw(expectedState); // 43 percent, between the two accuracy thresholds.
                        if (targetMaster==70) {
                            swgb::genieRandomDraw(expectedState);
                            swgb::genieRandomDraw(expectedState);
                        }
                        duel.releaseBuildingVolleyForTesting(cannon,building);
                        check(cannon && building && duel.legacyRandomForTesting()==expectedState,
                              "The cannon's small-target accuracy applies to a half-tile arch end");
                    }
                    for (int accuracy : {0,100}) {
                        check(duel.initScenario(scene,&error),error.c_str());
                        auto &turret=*const_cast<swgb::dat::Unit *>(duel.unitPrototypeForTesting(1,79));
                        const auto savedAccuracy=turret.accuracyPercent;
                        const float savedDispersion=turret.accuracyDispersion;
                        turret.accuracyPercent=accuracy;
                        turret.accuracyDispersion=1.f;
                        uint32_t expectedState=6000;
                        duel.setAmbientRandomForTesting(expectedState);
                        swgb::genieRandomDraw(expectedState); // Turret volley slot count.
                        const unsigned roll=swgb::genieRandomDraw(expectedState);
                        if (!accuracy) {
                            swgb::genieRandomDraw(expectedState);
                            swgb::genieRandomDraw(expectedState);
                        }
                        duel.releaseBuildingVolleyForTesting(2,3);
                        turret.accuracyPercent=savedAccuracy;
                        turret.accuracyDispersion=savedDispersion;
                        check(roll*100/32767>0 && duel.legacyRandomForTesting()==expectedState,
                              "Aimed projectile admission rolls once and consumes two scatter draws on a miss");
                        for (int tick=0;tick<80 && duel.projectileCountForTesting();++tick)
                            duel.update(.075f,{});
                        check(duel.objectHitPoints(3)==(accuracy?34.f:40.f),
                              "The inaccurate turret bolt passes the stationary worker at its scattered angle");
                    }
                    // A missed turret roll changes the bolt to contact mode one. Two
                    // overlapping workers are visited in reverse registration order.
                    for (bool missed : {false,true}) for (bool friendly : {false,true}) {
                        auto crowded=scene;
                        crowded.players[0].diplomacy[2]=crowded.players[1].diplomacy[1]=3;
                        for (int id : {4,5}) {
                            auto bystander=crowded.units.back();
                            bystander.player=friendly?1:2;
                            bystander.spawnId=id;
                            bystander.x=8.5f;
                            crowded.units.push_back(bystander);
                        }
                        crowded.nextUnitId=6;
                        check(duel.initScenario(crowded,&error),error.c_str());
                        auto &turret=*const_cast<swgb::dat::Unit *>(duel.unitPrototypeForTesting(1,79));
                        const auto savedAccuracy=turret.accuracyPercent;
                        const float savedDispersion=turret.accuracyDispersion;
                        turret.accuracyPercent=missed?0:100;
                        turret.accuracyDispersion=0;
                        duel.setAmbientRandomForTesting(6000);
                        duel.releaseBuildingVolleyForTesting(2,3);
                        turret.accuracyPercent=savedAccuracy;
                        turret.accuracyDispersion=savedDispersion;
                        for (int tick=0;tick<7 && duel.projectileCountForTesting();++tick)
                            duel.update(.075f,{});
                        const bool intervenes=missed && !friendly;
                        check(duel.objectHitPoints(4)==40.f && duel.objectHitPoints(5)==(intervenes?37.f:40.f)
                              && duel.objectHitPoints(3)==(intervenes?40.f:34.f),
                              "A missed bolt strikes the last registered enemy bystander for half damage");
                    }
                    // Mode-one contact checks the shooter's diplomacy toward the victim.
                    scene.players[0].diplomacy[2]=3;
                    for (bool scatterAfterLaunch : {false,true}) {
                        check(duel.initScenario(scene,&error),error.c_str());
                        auto &turret=*const_cast<swgb::dat::Unit *>(duel.unitPrototypeForTesting(1,79));
                        const auto savedProjectile=turret.projectileUnitId;
                        const auto savedAccuracy=turret.accuracyPercent;
                        const float savedDispersion=turret.accuracyDispersion;
                        turret.projectileUnitId=1192;
                        turret.accuracyPercent=100;
                        duel.releaseBuildingVolleyForTesting(2,3);
                        check(duel.moveObjectForTesting(2,1.f,1.f),"Isolate the tracking bolt from subsequent volleys");
                        if (scatterAfterLaunch) {
                            turret.accuracyPercent=0;
                            turret.accuracyDispersion=10.f;
                        }
                        for (int tick=0;tick<18;++tick) duel.update(.075f,{});
                        turret.projectileUnitId=savedProjectile;
                        turret.accuracyPercent=savedAccuracy;
                        turret.accuracyDispersion=savedDispersion;
                        check(duel.objectHitPoints(3)==(scatterAfterLaunch?40.f:34.f),
                              "A tracking bolt resamples the surviving shooter's accuracy on each live target update");
                    }
                    for (int projectileId : {511,1192,478,16}) {
                        check(duel.initScenario(scene,&error),error.c_str());
                        auto &turret=*const_cast<swgb::dat::Unit *>(duel.unitPrototypeForTesting(1,79));
                        const auto saved=turret.projectileUnitId;
                        turret.projectileUnitId=projectileId;
                        duel.releaseBuildingVolleyForTesting(2,3);
                        turret.projectileUnitId=saved;
                        // Move the turret beyond acquisition range to isolate its first bolt.
                        check(duel.projectileCountForTesting()==1 && duel.moveObjectForTesting(2,1.f,1.f) &&
                              duel.moveObjectForTesting(3,10.5f,14.5f),
                              "An airborne projectile has a laterally moving target");
                        for (int tick=0;tick<55 && duel.projectileCountForTesting();++tick)
                            duel.update(.075f,{});
                        const float expectedHealth=projectileId==1192 || projectileId==478?34.f:40.f;
                        check(!duel.projectileCountForTesting() && duel.objectHitPoints(3)==expectedHealth,
                              "A fixed bolt misses the sidestep; tracking and instant projectiles hit");
                    }
                }
            }
        }
    }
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
        check(duel.initScenario(scenario,&error),error.c_str());
        const auto idleCenter=duel.spawnObjectForTesting(1,109,1,16.f,16.f);
        for (int tick=0;tick<2986;++tick) duel.update(.075f,{});
        const auto lateScout=duel.spawnObjectForTesting(1,550,2,20.f,16.f);
        duel.setDiplomacyForTesting(1,2,3);
        duel.setAttackModeForTesting(lateScout,3);
        check(duel.issueAttackForTesting(idleCenter,lateScout),"Order a long-idle Command Center to attack");
        duel.update(.03f,{});
        check(duel.attackShotPendingForTesting(idleCenter),"The long-idle building waits before the cycle wraps");
        duel.update(.021f,{});
        check(!duel.attackShotPendingForTesting(idleCenter),"The late volley releases as the standing cycle wraps");

    }
    // Isolate the existing research/armour controls from the generated hill.
    for (const int x : {10,12,16,20,24})
        for (int dy=0;dy<2;++dy) for (int dx=0;dx<2;++dx)
            game.setCornerElevationForTesting(x+dx,10+dy,0);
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
    for (int draw=0;draw<3;++draw) swgb::genieRandomDraw(expected); // X/Y spread and action 8 aim.
    game.releaseBuildingVolleyForTesting(commandCenter,troop);
    const bool firstBurst = game.projectilesLaunchedForTesting()==shots+1 &&
                            game.legacyRandomForTesting()==expected;
    for (int draw=0; draw<4; ++draw) swgb::genieRandomDraw(expected);
    game.releaseBuildingVolleyForTesting(commandCenter,troop);
    centerMaster.totalProjectiles = previousVolley;
    check(firstRoll>16383 && firstRoll<32767 && firstBurst &&
          game.projectilesLaunchedForTesting()==shots+2 && game.legacyRandomForTesting()==expected,
          "The first and remaining garrison bursts each release a secondary bolt immediately");
    for (const auto [training,keepVisible] : {std::pair{false,false},std::pair{true,false},std::pair{false,true}}) {
        swgb::Scenario scene;
        scene.map.width=scene.map.height=96;
        scene.map.tiles.resize(96*96);
        scene.playerSlotCount=2;
        scene.nextUnitId=2;
        scene.civilizations.fill(1);
        for (int i=0;i<2;++i) {
            scene.players[i].active=true;
            scene.players[i].human=true;
            scene.players[i].civilization=1;
        }
        swgb::ScenarioUnit base;
        base.unitId=109; base.spawnId=1; base.player=1; base.state=2;
        base.x=80; base.y=16;
        scene.units.push_back(base);
        swgb::Game duel(assets);
        check(duel.initScenario(scene,&error),error.c_str());
        const auto center=base.spawnId;
        const auto scout = duel.spawnObjectForTesting(1,550,2,23.5f,19.f);
        duel.spawnObjectForTesting(1,70,1,23.5f,20.f);
        duel.setDiplomacyForTesting(1,2,3);
        duel.setAttackModeForTesting(scout,3);
        const auto health = duel.objectHitPoints(scout);
        for (int tick=0; tick<80; ++tick) duel.update(.075f,{});
        check(duel.attackTargetForTesting(center)==scout &&
              duel.projectilesLaunchedForTesting()==0 && duel.objectHitPoints(scout)==health,
              "An empty Command Center tracks a visible scout within range of its footprint");
        if (keepVisible) duel.spawnObjectForTesting(1,70,1,84.f,83.f);
        check(duel.moveObjectForTesting(scout,84.f,84.f),
              "Move the scout beyond firing range");
        check(duel.targetVisibleForTesting(1,scout)==keepVisible,
              "The out-of-range scout's visibility follows the observer");
        bool heldTarget=false, failedMovement=false;
        for (int tick=0; tick<30; ++tick) {
            const auto selected=duel.selectedActorOwnerForTesting();
            if (training && selected==1 && !duel.productionQueueSizeForTesting(center))
                check(duel.queueUnitForTesting(center,83),"Keep the command center producing during the lost-target retry");
            duel.update(.075f,{});
            heldTarget |= duel.attackTargetForTesting(center)==scout;
            if (duel.tacticalMovementStateForTesting(center)==13) {
                failedMovement=true;
                const auto lookup=duel.idleClockForTesting(center);
                check(training ? lookup[0]==0 : lookup[0]>0 && lookup[0]<lookup[1],
                      "The owner retains elapsed search time when it clears the failed point task");
                check(selected==1,"The Command Center retries its lost target on its owner's selected turn");
                check(duel.attackTargetForTesting(center)==0,
                      "The failed pursuit replaces the building's attack action");
                duel.update(.075f,{});
                break;
            }
        }
        check(heldTarget && failedMovement && duel.tacticalMovementStateForTesting(center)==-1 &&
              duel.projectilesLaunchedForTesting()==0,
              "The garrison retains its target to the sprite boundary and retires the failed move");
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
