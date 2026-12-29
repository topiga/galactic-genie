// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "../src/core/genie_random.h"

static constexpr int rangedFootTroopers[]{448,452,460,454,315,462,1556,1560};
static constexpr int rangedMountedScouts[]{550,552,556,554,258,558,927,932};

static void trooperWindupChecks(swgb::Assets &assets) {
    using namespace swgb;
    constexpr int padawans[]{180,183,232,204,52,239,647,652};
    constexpr int mountedMelee[]{359,361,376,370,289,378,1043,1047};
    constexpr float x=17.f,y=18.f,dt=.01f;
    for (int civ=1;civ<=8;++civ) for (const auto *family : {rangedFootTroopers,rangedMountedScouts,padawans,mountedMelee}) for (bool human : {false,true}) {
        const int unit=family[civ-1];
        const auto &master=assets.dat().civs[civ].units[unit];
        const bool melee=master.projectileUnitId<0;
        Scenario scene;
        scene.map.width=scene.map.height=40;
        scene.map.tiles.resize(1600);
        scene.nextUnitId=1;
        scene.playerSlotCount=2;
        for (int i=0;i<2;++i) {
            auto &slot=scene.players[i];
            slot.active=true;
            slot.human=i || human;
            scene.civilizations[i]=slot.civilization=i ? 1 : civ;
            slot.diplomacy.fill(3);
            slot.diplomacy[i+1]=0;
        }
        Game game(assets);
        std::string err;
        check(game.initScenario(scene,&err),err.c_str());
        game.seedLegacyRandomForTesting(1);
        const float reach=(melee ? .5f : master.maxRange)+master.collisionSize[0]+assets.dat().civs[1].units[83].collisionSize[0];
        const auto shooter=game.spawnObjectForTesting(civ,unit,1,x,y);
        const auto worker=game.spawnObjectForTesting(1,83,2,x+reach-.025f,y);
        game.setAttackModeForTesting(shooter,melee ? (human ? 3 : 1) : 0);
        game.setAttackModeForTesting(worker,3);
        check(game.issueAttackForTesting(shooter,worker),"Order the unit to attack the worker");
        for (int tick=0;tick<200 && !game.attackShotPendingForTesting(shooter);++tick) game.update(dt,{});
        check(game.attackShotPendingForTesting(shooter),"The attack has entered weapon windup");
        check(game.issuePointMoveForTesting(worker,30,y),"Order the targeted worker to run away");
        const float workerHp=game.objectHitPoints(worker);
        const auto released=[&] {
            return melee ? game.objectHitPoints(worker)<workerHp : game.projectilesLaunchedForTesting()==1;
        };
        for (int tick=0;tick<120 && !released();++tick) game.update(dt,{});
        check(game.targetVisibleForTesting(1,worker) && game.objectPosition(worker)[0]-x>reach,
              "The fleeing worker is still visible outside weapon range");
        check(released() && game.objectPosition(shooter)==std::array<float,2>{x,y},
              melee ? "The melee fighter completes its swing before pursuing the worker" :
                      "The ranged trooper fires its committed shot before pursuing the worker");
    }
    std::puts("PASS: stock ranged and melee fighters complete their committed attacks at fleeing workers");
}

static void mountedRangedApproachChecks(swgb::Assets &assets) {
    using namespace swgb;
    constexpr int walking[]{6503,6514,6523,6518,6508,6528,9507,9512};
    constexpr int firing[]{6501,6511,6521,6516,6506,6526,9506,9511};
    constexpr float pi=3.141592741f;
    const std::array<float,2> start{20.f,20.f};
    for (int civ=1;civ<=8;++civ) for (bool movingWorker : {false,true}) {
        Scenario scene;
        scene.map.width=scene.map.height=40;
        scene.map.tiles.resize(1600);
        scene.nextUnitId=1;
        scene.playerSlotCount=2;
        scene.civilizations.fill(civ);
        for (int i=0;i<2;++i) {
            auto &slot=scene.players[i];
            slot.active=slot.human=true;
            slot.civilization=civ;
            slot.diplomacy[i?1:2]=3;
        }
        Game game(assets);
        std::string error;
        check(game.initScenario(scene,&error),error.c_str());
        const auto scout=game.spawnObjectForTesting(civ,rangedMountedScouts[civ-1],2,start[0],start[1]);
        const auto worker=game.spawnObjectForTesting(civ,83,1,start[0],start[1]-3.f);
        game.setAttackModeForTesting(scout,3);
        game.setAttackModeForTesting(worker,3);
        check(game.issueAttackForTesting(scout,worker),"Order the mounted scout to attack beyond weapon range");
        if (movingWorker)
            check(game.issuePointMoveForTesting(worker,21.5f,17.5f),"Give the worker the original crossing order");
        const int arrival=movingWorker ? 4 : 5;
        const int release=arrival+(civ==2 ? 9 : 2);
        for (int visit=1;visit<=release;++visit) {
            game.seedLegacyRandomForTesting(1);
            game.update(.075f,{});
            const auto position=game.objectPosition(scout);
            if (visit==1)
                check(position==start,"The mounted target child plans before the first movement step");
            if (visit==2) {
                const float speed=civ==1 ? .1815f : .165f;
                check(std::abs(position[1]-(start[1]-speed))<.00005f &&
                      std::abs(std::remainder(game.objectFacing(scout)+.5f*pi,2.f*pi))<.00005f,
                      "The first mounted movement step keeps the original heading facet");
            }
            const int expected=visit<arrival ? walking[civ-1] : firing[civ-1];
            check(game.objectGraphicForTesting(scout)==expected,
                  "The mounted attack starts its firing graphic on the arrival visit");
            check(game.projectilesLaunchedForTesting()==size_t(visit==release),
                  "The mounted scout releases on the original visit against the stationary or moving worker");
        }
    }
    std::puts("PASS: original mounted attack planning, arrival and first release across eight civilizations");
}

static void rangedVolleyBearingChecks(swgb::Assets &assets) {
    using namespace swgb;
    constexpr float pi=3.141592741f;
    Scenario scene;
    scene.map.width=scene.map.height=40;
    scene.map.tiles.resize(1600);
    scene.nextUnitId=100;
    scene.playerSlotCount=2;
    scene.civilizations.fill(1);
    for (int i=0;i<2;++i) {
        auto &slot=scene.players[i];
        slot.active=true; slot.human=true; slot.civilization=1;
    }
    scene.players[0].diplomacy[2]=scene.players[1].diplomacy[1]=3;
    ScenarioUnit trooper;
    trooper.unitId=448; trooper.player=2; trooper.spawnId=1; trooper.state=2;
    trooper.x=19.5f; trooper.y=20.5f; trooper.rotation=1.5f*pi;
    auto worker=trooper;
    worker.unitId=83; worker.player=1; worker.spawnId=2; worker.x+=2.f;
    scene.units={trooper,worker};
    Game game(assets);
    std::string err;
    check(game.initScenario(scene,&err),err.c_str());
    for (auto id:{1u,2u}) game.setAttackModeForTesting(id,3);
    check(game.issueAttackForTesting(1,2), "The trooper can attack the crossing worker");
    check(game.issuePointMoveForTesting(2,22.f,19.f), "The worker can cross the firing line");
    for (int tick=1;tick<=33;++tick) {
        game.update(.075f,{});
        if (tick==14 || tick==15 || tick==33) {
            const float expected=tick==14 ? 0.f : .43071762f;
            const float originalAngle=game.objectFacing(1)+.5f*pi;
            check(std::abs(std::remainder(originalAngle-expected,2.f*pi))<.00005f,
                  "The trooper holds its firing angle until the stock sprite finishes");
        }
    }
    check(game.projectilesLaunchedForTesting()==2, "The trooper completes both original volleys");
    for (const auto &[unit,distance]:std::array<std::pair<int,float>,3>{{{448,3.f},{550,2.f},{485,4.f}}}) {
        trooper.unitId=unit;
        worker.x=trooper.x+distance;
        scene.units={trooper,worker};
        check(game.initScenario(scene,&err),err.c_str());
        for (auto id:{1u,2u}) game.setAttackModeForTesting(id,3);
        check(game.issuePointMoveForTesting(2,worker.y+1.5f,40.f-worker.x+.5f),
              "Order the worker across the gun's front before targeting it");
        for (int tick=0;tick<3;++tick) game.update(.075f,{});
        const auto shooter=game.objectPosition(1), accepted=game.objectPosition(2);
        const float angle=std::atan2(accepted[1]-shooter[1],accepted[0]-shooter[0]);
        check(game.issueAttackForTesting(1,2), "Order a ranged attack after the worker starts moving");
        check(std::abs(std::remainder(game.objectFacing(1)-angle,2.f*pi))<.00005f,
              "In-range order admission faces the worker's position before its next update");
        game.update(.075f,{});
        check(game.objectPosition(2)!=accepted &&
              std::abs(std::remainder(game.objectFacing(1)-angle,2.f*pi))<.00005f &&
              !game.projectilesLaunchedForTesting(),
              "The initial firing frame retains the admitted bearing while the worker moves again");
    }
    std::puts("PASS: original firing bearing at order admission, through a moving worker crossing and across volleys");
}

static void trooperDistanceMaintenanceChecks(swgb::Assets &assets) {
    using namespace swgb;
    struct Trial { int civ, target, suppression; bool computer, impactOnly, replaceOrder; };
    std::vector<Trial> trials;
    for (int civ=1;civ<=8;++civ)
        trials.push_back({civ,rangedFootTroopers[civ-1],0,true,false,false});
    for (int excluded : {72,50,63,109,83}) trials.push_back({1,excluded,0,true,false,false});
    trials.insert(trials.end(),{{1,448,0,false,false,false},{1,448,255,true,false,false},
                               {1,448,255,true,true,false},{1,448,0,true,false,true},
                               {1,448,50,true,false,false}});
    for (const auto &trial:trials) {
        Scenario scene;
        scene.map.width=scene.map.height=40;
        scene.map.tiles.resize(1600);
        scene.nextUnitId=100;
        scene.playerSlotCount=2;
        scene.civilizations.fill(trial.civ);
        for (int i=0;i<2;++i) {
            auto &slot=scene.players[i];
            slot.active=true;
            slot.human=i==0 || !trial.computer;
            slot.civilization=trial.civ;
            slot.diplomacy[i?1:2]=3;
        }
        Game game(assets);
        std::string error;
        check(game.initScenario(scene,&error),error.c_str());
        const auto configure=[&](int limit) {
            const std::string script="(defrule (true) => (set-difficulty-parameter ability-to-maintain-distance "+
                std::to_string(limit)+") (disable-self))";
            check(game.loadAiSourceForTesting(2,"distance",script,{},&error),error.c_str());
        };
        if (trial.computer) configure(trial.suppression);
        const auto shooter=game.spawnObjectForTesting(trial.civ,rangedFootTroopers[trial.civ-1],2,20.5f,20.5f);
        const int opposingTrooper=rangedFootTroopers[trial.civ-1];
        const float targetY=trial.target==opposingTrooper ? 18.5f : 17.5f;
        const auto target=game.spawnObjectForTesting(trial.civ,trial.target,1,20.5f,targetY);
        game.setAttackModeForTesting(shooter,3);
        game.setAttackModeForTesting(target,3);
        const auto start=game.objectPosition(shooter);
        const float hp=game.objectHitPoints(target);
        game.seedLegacyRandomForTesting(1);
        check(game.issueAttackForTesting(shooter,target),"Order a computer trooper to fire at an enemy");
        const auto advance=[&] { game.update(.075f,{}); };
        const bool suppressedRelease=trial.suppression==50;
        int visit=0;
        while (visit<18 && !game.projectilesLaunchedForTesting()) {
            ++visit;
            // The first owner's verified save-and-restore maps 10023 to 1.
            if (suppressedRelease && visit==6) game.seedLegacyRandomForTesting(10023);
            advance();
        }
        check(game.projectilesLaunchedForTesting()==1 && game.objectPosition(shooter)==start,
              "The first projectile leaves before the shooter displaces");
        if (trial.computer && trial.target==opposingTrooper && trial.suppression==0) {
            const int selectedVisit=((visit+2)/3)*3;
            while (visit<selectedVisit) {
                check(game.tacticalMovementStateForTesting(shooter)<0,
                      "Release waits for the selected ActorAI owner before admitting retreat");
                advance();
                ++visit;
            }
        }
        if (trial.impactOnly || suppressedRelease) {
            check(game.tacticalMovementStateForTesting(shooter)<0,
                  "The suppressed Event 512 at release leaves the attack active");
            if (trial.impactOnly) configure(0);
            for (int wait=0;wait<12 && game.tacticalMovementStateForTesting(shooter)<0;++wait) advance();
            check(game.objectHitPoints(target)<hp,
                  "The real impact admits retreat after the PER ability changes");
        }
        const bool retreats=trial.target==opposingTrooper && trial.computer &&
            (trial.suppression==0 || trial.impactOnly || suppressedRelease);
        if (!retreats) {
            for (int wait=0;wait<20;++wait) advance();
            check(game.objectPosition(shooter)==start && game.attackTargetForTesting(shooter)==target,
                  "Human owners, suppression and excluded target classes keep the attack in place");
            continue;
        }
        check(game.tacticalMovementStateForTesting(shooter)==3 && !game.attackTargetForTesting(shooter),
              "Event 512 installs the retreat while preserving the previous attack");
        advance();
        check(game.tacticalMovementStateForTesting(shooter)==4 && game.objectPosition(shooter)==start,
              "The retreat's first owner visit plans and faces without moving");
        advance();
        auto position=game.objectPosition(shooter);
        check(position[0]==start[0] && std::abs(position[1]-start[1]-.0675f)<.00005f,
              "The retreat starts with one original trooper movement step");
        if (trial.replaceOrder) {
            check(game.issuePointMoveForTesting(shooter,22,21),"Replace the retreat with an ordinary point command");
            for (int wait=0;wait<60;++wait) advance();
            check(game.objectPosition(shooter)==std::array<float,2>{22.f,21.f} &&
                  !game.attackTargetForTesting(shooter) && game.projectilesLaunchedForTesting()==1,
                  "The explicit replacement cancels restoration of the saved attack");
            continue;
        }
        for (int wait=0;wait<16 && !game.attackTargetForTesting(shooter);++wait) advance();
        position=game.objectPosition(shooter);
        check(position==std::array<float,2>{start[0],start[1]+1.f} &&
              game.attackTargetForTesting(shooter)==target && game.projectilesLaunchedForTesting()==1,
              "The retreat arrives at the tile center and restores the same attack");
        for (int wait=0;wait<15 && game.projectilesLaunchedForTesting()<2;++wait) advance();
        check(game.projectilesLaunchedForTesting()==2 && game.objectHitPoints(target)<hp,
              "The restored attack fires again without resetting the weapon reload");
    }
    std::puts("PASS: computer trooper retreat at release and impact, restoration and replacement across eight civilizations");
}

static void restoredTrooperPursuitCheck(swgb::Assets &assets) {
    swgb::Scenario scene;
    scene.map.width=scene.map.height=40;
    scene.map.tiles.resize(1600);
    scene.nextUnitId=1;
    scene.playerSlotCount=2;
    scene.civilizations.fill(4);
    for (int i=0;i<2;++i) {
        auto &slot=scene.players[i];
        slot.active=true;
        slot.human=i==0;
        slot.civilization=4;
        slot.diplomacy[i?1:2]=3;
    }
    swgb::Game game(assets);
    std::string error;
    check(game.initScenario(scene,&error),error.c_str());
    check(game.loadAiSourceForTesting(2,"restored attack",
        "(defrule (true) => (set-difficulty-parameter ability-to-maintain-distance 0) (disable-self))",{},&error),
        error.c_str());
    const auto shooter=game.spawnObjectForTesting(4,454,2,20.5f,20.5f);
    const auto moving=game.spawnObjectForTesting(4,454,1,20.5f,18.5f);
    game.setAttackModeForTesting(shooter,0);
    game.setAttackModeForTesting(moving,3);
    check(game.issueGroupAttackForTesting({shooter},moving),"Order the Naboo trooper to fire");
    for (int i=0;i<10 && game.tacticalMovementStateForTesting(shooter)!=4;++i) game.update(.075f,{});
    check(game.tacticalMovementStateForTesting(shooter)==4,"The trooper starts moving back");
    for (int i=0;i<6;++i) game.update(.075f,{});
    check(game.issuePointMoveForTesting(moving,20.5f,7.5f),"The target moves away while the trooper retreats");
    float last=game.objectPosition(shooter)[1];
    bool movingToward=false;
    for (int i=0;i<30 && !movingToward;++i) {
        game.update(.075f,{});
        const float y=game.objectPosition(shooter)[1];
        movingToward=game.attackTargetForTesting(shooter)==moving && y<last;
        last=y;
    }
    check(movingToward,"The original attack resumes against the moving target");
    for (int i=0;i<12;++i) {
        game.update(.075f,{});
        const float y=game.objectPosition(shooter)[1];
        check(y<last,"A target refresh advances the previous pursuit leg on the planning visit");
        last=y;
    }
}
static void activeRangedSecondaryCheck(swgb::Assets &assets,int civilization,int unitId,unsigned windupVisits,float targetDistance=2.f) {
    swgb::Scenario scene;
    scene.map.width=scene.map.height=40;
    scene.map.tiles.resize(1600);
    scene.nextUnitId=1;
    scene.playerSlotCount=2;
    scene.civilizations.fill(civilization);
    for (int i=0;i<2;++i) {
        auto &slot=scene.players[i];
        slot.active=true;
        slot.human=i==0;
        slot.civilization=civilization;
        slot.diplomacy[i?1:2]=3;
    }
    swgb::Game game(assets);
    std::string error;
    check(game.initScenario(scene,&error),error.c_str());
    const auto shooter=game.spawnObjectForTesting(civilization,unitId,2,20.5f,20.5f);
    game.setAttackModeForTesting(shooter,3);
    const auto initial=game.idleRandomFieldsForTesting(shooter);
    unsigned visit=0;
    while (visit<30 && game.idleRandomFieldsForTesting(shooter)==initial) {
        game.update(.075f,{});
        ++visit;
    }
    const auto clock=game.idleRandomFieldsForTesting(shooter);
    check(clock[0]==visit*75,"Idle ranged actor initializes the next secondary deadline");
    const unsigned due=3*((clock[0]+clock[1]+224)/225);
    while (visit+windupVisits<due) { game.update(.075f,{}); ++visit; }
    const auto enemy=game.spawnObjectForTesting(civilization,unitId,1,20.5f+targetDistance,20.5f);
    game.setAttackModeForTesting(shooter,0);
    game.setAttackModeForTesting(enemy,3);
    check(game.issueGroupAttackForTesting({shooter},enemy),"Order the ranged unit to fire");
    while (visit<due) { game.update(.075f,{}); ++visit; }
    const auto &unit=assets.dat().civs.at(civilization).units.at(unitId);
    check(game.attackTargetForTesting(shooter)==enemy && game.objectGraphicForTesting(shooter)==unit.attackGraphic &&
              !game.projectilesLaunchedForTesting(),
          "The selected owner visits an attack in progress");
    check(game.idleRandomFieldsForTesting(shooter)[0]==due*75,
          "A computer ranged unit checks its secondary timer during its firing cycle");
}
static void rangedFiringCycleCheck(swgb::Assets &assets,int civilization,int unitId,float distance) {
    swgb::Scenario scene;
    scene.map.width=scene.map.height=40;
    scene.map.tiles.resize(1600);
    scene.nextUnitId=1;
    scene.playerSlotCount=2;
    scene.civilizations.fill(civilization);
    for (int i=0;i<2;++i) {
        auto &slot=scene.players[i];
        slot.active=true;
        slot.human=true;
        slot.civilization=civilization;
        slot.diplomacy[i?1:2]=3;
    }
    swgb::Game game(assets);
    std::string error;
    check(game.initScenario(scene,&error),error.c_str());
    const auto shooter=game.spawnObjectForTesting(civilization,unitId,2,20.5f,20.5f);
    const auto enemy=game.spawnObjectForTesting(civilization,unitId,1,20.5f+distance,20.5f);
    game.setAttackModeForTesting(enemy,3);
    check(game.issueGroupAttackForTesting({shooter},enemy),"Order the ranged unit to fire");
    const auto &unit=assets.dat().civs.at(civilization).units.at(unitId);
    for (int visit=0;visit<8 && !game.projectilesLaunchedForTesting();++visit) game.update(.075f,{});
    check(game.projectilesLaunchedForTesting()==1 && game.objectGraphicForTesting(shooter)==unit.attackGraphic,
          "The ranged unit releases its first bolt in the firing sprite");
    game.update(.075f,{});
    check(game.projectilesLaunchedForTesting()==1 && game.objectGraphicForTesting(shooter)==unit.attackGraphic,
          "The ranged unit keeps its firing sprite until the next complete cycle after release");
    game.update(.075f,{});
    check(game.objectGraphicForTesting(shooter)==unit.standingGraphic[0],
          "The ranged unit enters standing reload when the post-release sprite cycle completes");
}
static void strikeMechRetreatReloadCheck(swgb::Assets &assets) {
    swgb::Scenario scene;
    scene.map.width=scene.map.height=40;
    scene.map.tiles.resize(1600);
    scene.nextUnitId=1;
    scene.playerSlotCount=2;
    scene.civilizations.fill(1);
    for (int i=0;i<2;++i) {
        auto &slot=scene.players[i];
        slot.active=true;
        slot.human=false;
        slot.civilization=1;
        slot.diplomacy[i?1:2]=3;
    }
    swgb::Game game(assets);
    std::string error;
    check(game.initScenario(scene,&error),error.c_str());
    const std::string rules="(defrule (true) => (set-difficulty-parameter ability-to-maintain-distance 50) (disable-self))";
    for (int owner:{1,2}) check(game.loadAiSourceForTesting(owner,"retreat",rules,{},&error),error.c_str());
    const auto rival=game.spawnObjectForTesting(1,485,2,20.5f,20.5f);
    const auto mech=game.spawnObjectForTesting(1,485,1,20.5f,17.5f);
    for (auto id:{rival,mech}) game.setAttackModeForTesting(id,0);
    check(game.issueGroupAttackForTesting({mech},rival) && game.issueGroupAttackForTesting({rival},mech),
          "Order two Strike Mechs to exchange fire");
    game.seedLegacyRandomForTesting(3);
    for (int i=0;i<13;++i) game.update(.075f,{});
    const auto moving=game.objectGraphicForTesting(mech);
    const auto standing=assets.dat().civs.at(1).units.at(485).standingGraphic[0];
    game.update(.075f,{});
    check(game.attackTargetForTesting(mech)==rival && game.attackPursuitStateForTesting(mech)==3 &&
          moving!=standing && game.objectGraphicForTesting(mech)==moving,
          "Replacing a Strike Mech retreat retains its movement graphic for the planning visit");
    const auto stop=game.objectPosition(mech);
    game.update(.075f,{});
    check(game.attackPursuitStateForTesting(mech)==0 && game.objectPosition(mech)==stop &&
          game.objectGraphicForTesting(mech)==standing && game.attackTargetForTesting(mech)==rival,
          "An in-range Strike Mech reloads standing on the next visit without an extra step");
}

static void mountedReloadPursuitCheck(swgb::Assets &assets) {
    swgb::Scenario scene;
    scene.map.width=scene.map.height=40;
    scene.map.tiles.resize(1600);
    scene.nextUnitId=1;
    scene.playerSlotCount=2;
    scene.civilizations.fill(1);
    for (int i=0;i<2;++i) {
        auto &slot=scene.players[i];
        slot.active=true;
        slot.human=true;
        slot.civilization=1;
        slot.diplomacy[i?1:2]=3;
    }
    swgb::Game game(assets);
    std::string error;
    check(game.initScenario(scene,&error),error.c_str());
    const auto shooter=game.spawnObjectForTesting(1,550,2,20.5f,20.5f);
    const auto target=game.spawnObjectForTesting(1,550,1,20.5f,18.5f);
    game.setAttackModeForTesting(shooter,0);
    game.setAttackModeForTesting(target,3);
    check(game.issueGroupAttackForTesting({shooter},target),"Order the scout to fire before its target moves");
    const auto &unit=assets.dat().civs.at(1).units.at(550);
    for (int visit=0;visit<8 && !game.projectilesLaunchedForTesting();++visit) game.update(.075f,{});
    check(game.projectilesLaunchedForTesting()==1,"The scout fires at the stationary target");
    for (int visit=0;visit<2;++visit) game.update(.075f,{});
    const auto start=game.objectPosition(shooter);
    check(game.objectGraphicForTesting(shooter)==unit.standingGraphic[0],"The scout is reloading while standing");
    check(game.issuePointMoveForTesting(target,20.5f,13.5f),"Move the target outside the scout's firing range");
    const float range=unit.maxRange+2.f*unit.collisionSize[0];
    bool crossed=false;
    for (int visit=0;visit<12 && !crossed;++visit) {
        game.update(.075f,{});
        crossed=game.objectPosition(shooter)[1]-game.objectPosition(target)[1]>range+.001f;
    }
    check(crossed && game.objectPosition(shooter)==start && game.attackTargetForTesting(shooter)==target,
          "The reloading scout installs a movement child when its target leaves range");
    game.update(.075f,{});
    check(game.objectPosition(shooter)==start,"The movement child plans before the scout moves");
    game.update(.075f,{});
    check(game.objectPosition(shooter)[1]<start[1],"The scout takes its first pursuit step after planning");
    float previousY=game.objectPosition(shooter)[1];
    for (int visit=0;visit<8;++visit) {
        game.update(.075f,{});
        const float y=game.objectPosition(shooter)[1];
        check(y<previousY,"The mounted scout follows its previous leg on target refresh");
        previousY=y;
    }
}
static void idleFootTimerOrderCheck(swgb::Assets &assets) {
    swgb::Scenario scene;
    scene.map.width=scene.map.height=40;
    scene.map.tiles.resize(1600);
    scene.nextUnitId=1;
    scene.playerSlotCount=2;
    scene.civilizations.fill(4);
    for (int i=0;i<2;++i) {
        auto &slot=scene.players[i];
        slot.active=true;
        slot.human=i==1;
        slot.civilization=4;
        slot.diplomacy[i?1:2]=3;
    }
    swgb::Game game(assets);
    std::string error;
    check(game.initScenario(scene,&error),error.c_str());
    const auto target=game.spawnObjectForTesting(4,454,1,20.5f,18.0f);
    game.setAttackModeForTesting(target,3);
    const auto initial=game.idleRandomFieldsForTesting(target);
    unsigned visit=0;
    while (visit<30 && game.idleRandomFieldsForTesting(target)==initial) {
        game.update(.075f,{});
        ++visit;
    }
    const auto clock=game.idleRandomFieldsForTesting(target);
    check(clock[0]==visit*75,"The idle trooper initializes the next secondary timer");
    unsigned due=(clock[0]+clock[1]+74)/75;
    while (due%3!=2) ++due;
    const auto source=game.spawnObjectForTesting(4,454,2,20.5f,21.0f);
    game.setAttackModeForTesting(source,3);
    while (visit+3<due) { game.update(.075f,{}); ++visit; }
    check(game.issueGroupAttackForTesting({source},target),"The Naboo trooper launches at an idle opponent");
    const auto initialHp=game.objectHitPoints(target);
    while (visit+1<due) { game.update(.075f,{}); ++visit; }
    check(game.projectilesLaunchedForTesting()==1 && game.objectHitPoints(target)==initialHp,
          "The projectile warning precedes contact on the owner's due visit");
    uint32_t expected=1;
    game.seedLegacyRandomForTesting(expected);
    expected=swgb::genieRandomDraw(expected); // Forward the warning.
    expected=swgb::genieRandomDraw(expected); // Notify the owner about the attacker.
    expected=swgb::genieRandomDraw(expected); // Rank the warning sender.
    swgb::genieRandomDraw(expected); // Renew the secondary timer after the messages.
    expected=swgb::genieRandomDraw(expected); // Player 1 owner wrapper.
    expected=swgb::genieRandomDraw(expected); // Player 2 owner wrapper.
    expected=swgb::genieRandomDraw(expected); // Wrap the auxiliary pass.
    expected=swgb::genieRandomDraw(expected); // Store the world checkpoint.
    game.update(.075f,{});
    const auto afterClock=game.idleRandomFieldsForTesting(target);
    check(afterClock[0]==due*75 && !game.attackTargetForTesting(target) && game.objectHitPoints(target)==initialHp,
          "The passive trooper processes the warning and updates its due timer before contact");
    check(game.worldCheckpointForTesting()==expected,
          "The original queued warning consumes its draws before the idle secondary timer");
}
static void activeMobileTargetScanCheck(swgb::Assets &assets,bool human,int otherTargets) {
    swgb::Scenario scene;
    scene.map.width=scene.map.height=40;
    scene.map.tiles.resize(1600);
    scene.nextUnitId=1;
    scene.playerSlotCount=2;
    scene.civilizations.fill(5);
    for (int i=0;i<2;++i) {
        auto &slot=scene.players[i];
        slot.active=true;
        slot.human=i==0 || human;
        slot.civilization=5;
        slot.diplomacy[i?1:2]=3;
    }
    swgb::Game game(assets);
    std::string error;
    check(game.initScenario(scene,&error),error.c_str());
    const auto shooter=game.spawnObjectForTesting(5,315,2,20.5f,20.5f);
    game.setAttackModeForTesting(shooter,3);
    const auto initial=game.idleRandomFieldsForTesting(shooter);
    unsigned visit=0;
    while (visit<30 && game.idleRandomFieldsForTesting(shooter)==initial) {
        game.update(.075f,{});
        ++visit;
    }
    const auto clock=game.idleRandomFieldsForTesting(shooter);
    check(clock[0]==visit*75,"The idle trooper starts its next secondary interval");
    const unsigned due=3*((clock[0]+clock[1]+224)/225);
    const auto target=game.spawnObjectForTesting(5,315,1,20.5f,15.5f);
    game.setAttackModeForTesting(shooter,0);
    game.setAttackModeForTesting(target,3);
    const std::array<std::array<float,2>,4> offsets{{{2.f,-2.f},{-2.f,-2.f},{2.f,-3.f},{-2.f,-3.f}}};
    uint32_t alternate=0;
    for (int i=0;i<otherTargets;++i) {
        const auto id=game.spawnObjectForTesting(5,315,1,20.5f+offsets[i][0],20.5f+offsets[i][1]);
        game.setAttackModeForTesting(id,3);
        if (!i) {
            alternate=id;
            check(game.damageObjectForTesting(alternate,game.objectHitPoints(alternate)-2.f),
                  "The closer alternative is wounded");
        }
    }
    check(game.issueGroupAttackForTesting({shooter},target),"Order the trooper to pursue a visible mobile target");
    while (visit+1<due) { game.update(.075f,{}); ++visit; }
    check(game.attackTargetForTesting(shooter)==target && game.projectilesLaunchedForTesting()==0 &&
              game.objectPosition(shooter)[1]<20.5f && game.objectPosition(shooter)[1]>18.4f,
          "The attack timer expires during the bound pursuit");
    uint32_t expected=1;
    game.seedLegacyRandomForTesting(expected);
    expected=swgb::genieRandomDraw(expected); // Player 1 owner wrapper.
    swgb::genieRandomDraw(expected); // Update the due secondary interval.
    expected=swgb::genieRandomDraw(expected); // First visible-target search.
    expected=swgb::genieRandomDraw(expected); // Target ranking's second search.
    expected=swgb::genieRandomDraw(expected); // Player 2 owner wrapper.
    expected=swgb::genieRandomDraw(expected); // Restore the draw for the auxiliary pass.
    swgb::genieRandomDraw(expected); // The world records its next checkpoint.
    game.update(.075f,{});
    check(game.idleRandomFieldsForTesting(shooter)[0]==due*75,"The mobile pursuit checks its due secondary timer");
    check(game.attackTargetForTesting(shooter)==(otherTargets>=4 ? alternate : target),
          "The current target is retained below five visible troopers");
    if (!otherTargets)
        check(game.legacyRandomForTesting()==expected,"An active mobile pursuit runs both original target searches");
}
static void computerFiringPursuitCheck(swgb::Assets &assets) {
    swgb::Scenario scene;
    scene.map.width=scene.map.height=40;
    scene.map.tiles.resize(1600);
    scene.nextUnitId=1;
    scene.playerSlotCount=2;
    scene.civilizations.fill(5);
    for (int i=0;i<2;++i) {
        auto &slot=scene.players[i];
        slot.active=true;
        slot.human=i==0;
        slot.civilization=5;
        slot.diplomacy[i?1:2]=3;
    }
    swgb::Game game(assets);
    std::string error;
    check(game.initScenario(scene,&error),error.c_str());
    const auto &unit=assets.dat().civs.at(5).units.at(315);
    const auto shooter=game.spawnObjectForTesting(5,315,2,20.5f,20.5f);
    const float edge=20.5f+unit.maxRange+2.f*unit.collisionSize[0]-.02f;
    const auto target=game.spawnObjectForTesting(5,315,1,edge,20.5f);
    game.setAttackModeForTesting(shooter,0);
    game.setAttackModeForTesting(target,3);
    check(game.issueGroupAttackForTesting({shooter},target),"Order the ranged trooper to fire at the edge");
    for (int i=0;i<15 && !game.projectilesLaunchedForTesting();++i) game.update(.075f,{});
    check(game.projectilesLaunchedForTesting()==1,"The target starts inside the trooper's range");
    const auto start=game.objectPosition(shooter);
    const auto firing=game.objectGraphicForTesting(shooter);
    check(game.issuePointMoveForTesting(target,edge+4.f,20.5f),"The target crosses out of range after release");
    for (int i=0;i<2;++i) {
        game.update(.075f,{});
        check(game.objectPosition(shooter)==start && game.objectGraphicForTesting(shooter)==firing,
              "The computer trooper finishes its firing sprite before pursuing");
    }
    check(game.objectPosition(target)[0]>edge+.02f,"The target moves beyond the weapon's footprint gap");
    game.update(.075f,{});
    check(game.objectPosition(shooter)==start && game.objectGraphicForTesting(shooter)==unit.standingGraphic[0],
          "Pursuit begins by restoring the standing sprite once firing finishes");
    for (int i=0;i<18 && game.objectPosition(shooter)==start;++i) game.update(.075f,{});
    check(game.objectPosition(shooter)[0]>start[0],"The computer trooper pursues after the target keeps moving");
}
static void retreatReloadGraphicCheck(swgb::Assets &assets,int stance) {
    swgb::Scenario scene;
    scene.map.width=scene.map.height=40;
    scene.map.tiles.resize(1600);
    scene.nextUnitId=1;
    scene.playerSlotCount=2;
    scene.civilizations.fill(2);
    for (int i=0;i<2;++i) {
        auto &slot=scene.players[i];
        slot.active=true;
        slot.human=false;
        slot.civilization=2;
        slot.diplomacy[i?1:2]=3;
    }
    swgb::Game game(assets);
    std::string error;
    check(game.initScenario(scene,&error),error.c_str());
    const std::string rules="(defrule (true) => (set-difficulty-parameter ability-to-maintain-distance 0) (disable-self))";
    for (int owner:{1,2}) check(game.loadAiSourceForTesting(owner,"retreat",rules,{},&error),error.c_str());
    const auto source=game.spawnObjectForTesting(2,452,2,20.5f,20.5f);
    const auto rival=game.spawnObjectForTesting(2,452,1,20.5f,18.5f);
    for (auto id:{source,rival}) game.setAttackModeForTesting(id,stance);
    game.seedLegacyRandomForTesting(1);
    check(game.issueGroupAttackForTesting({rival},source),"Order the two Gungan troopers to exchange fire");
    check(game.issueGroupAttackForTesting({source},rival),"Order the second Gungan trooper to return fire");
    const auto &unit=assets.dat().civs.at(2).units.at(452);
    for (int visit=0;visit<24 && game.tacticalMovementStateForTesting(rival)!=4;++visit)
        game.update(.075f,{});
    check(game.tacticalMovementStateForTesting(rival)==4 && game.objectHitPoints(rival)<unit.hitPoints,
          "The Gungan trooper retreats after the real exchange");
    const int walking=game.objectGraphicForTesting(rival);
    for (int visit=0;visit<8 && !game.attackTargetForTesting(rival);++visit)
        game.update(.075f,{});
    check(game.attackTargetForTesting(rival)==source && game.tacticalMovementStateForTesting(rival)<0,
          "The projectile interrupts the retreat and installs the new attack");
    const auto position=game.objectPosition(rival);
    check(walking!=unit.standingGraphic[0] && game.objectGraphicForTesting(rival)==walking,
          "The new attack child keeps the walking sprite until its next update");
    game.update(.075f,{});
    check(game.objectPosition(rival)==position && game.objectGraphicForTesting(rival)==unit.standingGraphic[0] &&
              game.projectilesLaunchedForTesting()==2,
          "The child finishes in range and restores the standing sprite while the weapon reloads");
}
static void readyRetreatAttackCheck(swgb::Assets &assets,int stance) {
    swgb::Scenario scene;
    scene.map.width=scene.map.height=40;
    scene.map.tiles.resize(1600);
    scene.nextUnitId=1;
    scene.playerSlotCount=2;
    scene.civilizations.fill(2);
    for (int i=0;i<2;++i) {
        auto &slot=scene.players[i];
        slot.active=true;
        slot.human=i==0;
        slot.civilization=2;
        slot.diplomacy[i?1:2]=3;
    }
    swgb::Game game(assets);
    std::string error;
    check(game.initScenario(scene,&error),error.c_str());
    const std::string rules="(defrule (true) => (set-difficulty-parameter ability-to-maintain-distance 0) (disable-self))";
    check(game.loadAiSourceForTesting(2,"retreat",rules,{},&error),error.c_str());
    const auto source=game.spawnObjectForTesting(2,452,2,20.5f,20.25f);
    const auto rival=game.spawnObjectForTesting(2,452,1,20.5f,18.25f);
    game.setAttackModeForTesting(source,stance);
    game.setAttackModeForTesting(rival,3);
    game.seedLegacyRandomForTesting(1);
    check(game.issueGroupAttackForTesting({source},rival),"Order the Gungan trooper to attack before retreating");
    bool retreated=false,restored=false;
    for (int visit=0;visit<40 && !restored;++visit) {
        game.update(.075f,{});
        retreated=retreated || game.tacticalMovementStateForTesting(source)==4;
        restored=retreated && game.attackTargetForTesting(source)==rival;
    }
    const auto &unit=assets.dat().civs.at(2).units.at(452);
    check(restored && game.projectilesLaunchedForTesting()==1,
          "The aggressive trooper resumes its original in-range attack after retreating");
    check(game.objectGraphicForTesting(source)==unit.standingGraphic[0],
          "Restoring the ready aggressive attack installs its movement child before firing");
    game.update(.075f,{});
    check(game.objectGraphicForTesting(source)==unit.attackGraphic && game.projectilesLaunchedForTesting()==1,
          "The in-range child enters firing on its next update");
}
static void passiveRejectedRestoreCheck(swgb::Assets &assets) {
    swgb::Scenario scene;
    scene.map.width=scene.map.height=40;
    scene.map.tiles.resize(1600);
    scene.nextUnitId=1;
    scene.playerSlotCount=2;
    scene.civilizations.fill(4);
    for (int i=0;i<2;++i) {
        auto &slot=scene.players[i];
        slot.active=true;
        slot.human=i==0;
        slot.civilization=4;
        slot.diplomacy[i?1:2]=3;
    }
    swgb::Game game(assets);
    std::string error;
    check(game.initScenario(scene,&error),error.c_str());
    const std::string rules="(defrule (true) => (set-difficulty-parameter ability-to-maintain-distance 0) (disable-self))";
    check(game.loadAiSourceForTesting(2,"retreat",rules,{},&error),error.c_str());
    const auto source=game.spawnObjectForTesting(4,454,2,20.5f,20.5f);
    const auto rival=game.spawnObjectForTesting(4,454,1,20.5f,18.5f);
    for (auto id:{source,rival}) game.setAttackModeForTesting(id,3);
    game.seedLegacyRandomForTesting(1);
    check(game.issueGroupAttackForTesting({source},rival),"Order the passive Naboo trooper to attack before retreating");
    const auto &unit=assets.dat().civs.at(4).units.at(454);
    const float footprintReach=unit.maxRange+2.f*unit.collisionSize[0];
    bool restoredOutsideRange=false;
    for (int visit=0;visit<56 && !restoredOutsideRange;++visit) {
        game.update(.075f,{});
        const float gap=game.objectPosition(source)[1]-game.objectPosition(rival)[1];
        restoredOutsideRange=game.attackTargetForTesting(source)==rival && gap>footprintReach &&
            !game.selectedActorOwnerForTesting();
    }
    check(restoredOutsideRange && game.projectilesLaunchedForTesting()==2,
          "The passive trooper finishes its second retreat outside its weapon range");
    const auto position=game.objectPosition(source);
    for (int i=0;i<2;++i) {
        game.update(.075f,{});
        check(game.attackTargetForTesting(source)==rival,
              "The rejected attack remains pending between the trooper's selected owner visits");
    }
    check(game.selectedActorOwnerForTesting()==2,"The next update selects the trooper's owner");
    game.update(.075f,{});
    check(!game.attackTargetForTesting(source) && game.objectPosition(source)==position,
          "The selected owner retires the rejected attack without another pursuit");
    check(game.idleClockForTesting(source)[0]==225,
          "The passive trooper starts its idle acquisition timer on the cancellation visit");
}
static void standGroundRestoreCheck(swgb::Assets &assets,float distance,bool resumes) {
    swgb::Scenario scene;
    scene.map.width=scene.map.height=40;
    scene.map.tiles.resize(1600);
    scene.nextUnitId=1;
    scene.playerSlotCount=2;
    scene.civilizations.fill(4);
    for (int i=0;i<2;++i) {
        auto &slot=scene.players[i];
        slot.active=true;
        slot.human=i==0;
        slot.civilization=4;
        slot.diplomacy[i?1:2]=3;
    }
    swgb::Game game(assets);
    std::string error;
    check(game.initScenario(scene,&error),error.c_str());
    const std::string rules="(defrule (true) => (set-difficulty-parameter ability-to-maintain-distance 0) (disable-self))";
    check(game.loadAiSourceForTesting(2,"retreat",rules,{},&error),error.c_str());
    const auto source=game.spawnObjectForTesting(4,454,2,20.5f,20.5f);
    const auto rival=game.spawnObjectForTesting(4,454,1,20.5f,20.5f-distance);
    game.setAttackModeForTesting(source,2);
    game.setAttackModeForTesting(rival,3);
    game.seedLegacyRandomForTesting(1);
    check(game.issueGroupAttackForTesting({source},rival),"Order the Stand Ground Naboo trooper to attack before retreating");
    const auto &unit=assets.dat().civs.at(4).units.at(454);
    const float footprintReach=unit.maxRange+2.f*unit.collisionSize[0];
    bool retreatStarted=false,completedOutsideRange=false;
    for (int visit=0;visit<56 && !completedOutsideRange;++visit) {
        game.update(.075f,{});
        const auto movement=game.tacticalMovementStateForTesting(source);
        retreatStarted=retreatStarted || movement==4;
        const float gap=game.objectPosition(source)[1]-game.objectPosition(rival)[1];
        completedOutsideRange=retreatStarted && movement<0 && gap>footprintReach &&
            !game.selectedActorOwnerForTesting();
    }
    check(completedOutsideRange,"The Stand Ground trooper reaches a retreat endpoint beyond weapon range");
    const auto endpoint=game.objectPosition(source);
    const auto projectiles=game.projectilesLaunchedForTesting();
    if (resumes) {
        check(game.attackTargetForTesting(source)==rival,
              "Stand Ground admits the original target within the new post's extra half tile");
        for (int visit=0;visit<2;++visit) {
            game.update(.075f,{});
            check(game.attackTargetForTesting(source)==rival && game.objectPosition(source)==endpoint,
                  "The failed attack stays pending until the next selected owner callback");
        }
        for (int visit=0;visit<12 && game.projectilesLaunchedForTesting()==projectiles;++visit)
            game.update(.075f,{});
        check(game.projectilesLaunchedForTesting()>projectiles,
              "The trooper can reacquire and shoot when the rival passes the post restriction");
    } else {
        check(!game.attackTargetForTesting(source),
              "Stand Ground rejects the original target outside the new post's extra half tile");
        for (int visit=0;visit<24;++visit) game.update(.075f,{});
        check(game.objectPosition(source)==endpoint && game.projectilesLaunchedForTesting()==projectiles,
              "Stand Ground stays at the retreat endpoint through the next idle target lookup");
    }
}
static void retreatEventSequenceCheck(swgb::Assets &assets) {
    swgb::Scenario scene;
    scene.map.width=scene.map.height=40;
    scene.map.tiles.resize(1600);
    scene.nextUnitId=1;
    scene.playerSlotCount=2;
    scene.civilizations.fill(2);
    for (int i=0;i<2;++i) {
        auto &slot=scene.players[i];
        slot.active=true;
        slot.human=i==0;
        slot.civilization=2;
        slot.diplomacy[i?1:2]=3;
    }
    swgb::Game game(assets);
    std::string error;
    check(game.initScenario(scene,&error),error.c_str());
    const std::string rules="(defrule (true) => (set-difficulty-parameter ability-to-maintain-distance 0) (disable-self))";
    check(game.loadAiSourceForTesting(2,"retreat",rules,{},&error),error.c_str());
    const auto source=game.spawnObjectForTesting(2,452,2,20.5f,20.5f);
    const auto rival=game.spawnObjectForTesting(2,452,1,20.5f,18.5f);
    for (auto id:{source,rival}) game.setAttackModeForTesting(id,0);
    game.seedLegacyRandomForTesting(1);
    check(game.issueGroupAttackForTesting({rival},source),"Order the two Gungan troopers to exchange fire");
    check(game.issueGroupAttackForTesting({source},rival),"Order the second Gungan trooper to return fire");
    for (int visit=0;visit<48 && (game.projectilesLaunchedForTesting()<4 ||
                                 game.tacticalMovementStateForTesting(source)<0);++visit)
        game.update(.075f,{});
    check(game.projectilesLaunchedForTesting()==4 && game.tacticalMovementStateForTesting(source)>=0,
          "The fourth projectile is launched during the second retreat");
    const auto sourceHealth=game.objectHitPoints(source);
    const auto rivalHealth=game.objectHitPoints(rival);
    for (int visit=0;visit<8 && !(game.objectHitPoints(source)<sourceHealth &&
                                game.objectHitPoints(rival)<rivalHealth);++visit)
        game.update(.075f,{});
    check(game.objectHitPoints(source)<sourceHealth && game.objectHitPoints(rival)<rivalHealth,
          "The two traveling projectiles both deal damage");
    for (int visit=0;visit<3 && game.selectedActorOwnerForTesting()!=2;++visit)
        game.update(.075f,{});
    check(!game.attackTargetForTesting(source) && game.tacticalMovementStateForTesting(source)==4,
          "The computer trooper is still retreating before its next selected visit");
    const auto clock=game.idleRandomFieldsForTesting(source);
    uint32_t expected=1;
    game.seedLegacyRandomForTesting(expected);
    expected=swgb::genieRandomDraw(expected); // Player 1 owner wrapper.
    expected=swgb::genieRandomDraw(expected); // Forward the real hit.
    expected=swgb::genieRandomDraw(expected); // Notify the owner about the attacker.
    expected=swgb::genieRandomDraw(expected); // Rank the hit sender.
    swgb::genieRandomDraw(expected); // Renew the secondary timer after the messages.
    expected=swgb::genieRandomDraw(expected); // Player 2 owner wrapper.
    expected=swgb::genieRandomDraw(expected); // Wrap the auxiliary pass.
    expected=swgb::genieRandomDraw(expected); // Store the world checkpoint.
    game.update(.075f,{});
    check(game.attackTargetForTesting(source)==rival && game.tacticalMovementStateForTesting(source)<0,
          "The hit changes the retreat back into an attack");
    check(game.idleRandomFieldsForTesting(source)[0]!=clock[0],
          "The secondary timer still runs after the successful hit response");
    check(game.worldCheckpointForTesting()==expected,
          "A successful hit response discards the later distance check without drawing");
}
static void reachableRetreatThreatCheck(swgb::Assets &assets,int stance) {
    swgb::Scenario scene;
    scene.map.width=scene.map.height=40;
    scene.map.tiles.resize(1600);
    scene.nextUnitId=1;
    scene.playerSlotCount=2;
    scene.civilizations.fill(5);
    for (int i=0;i<2;++i) {
        auto &slot=scene.players[i];
        slot.active=true;
        slot.human=false;
        slot.civilization=5;
        slot.diplomacy[i?1:2]=3;
    }
    swgb::Game game(assets);
    std::string error;
    check(game.initScenario(scene,&error),error.c_str());
    const std::string rules="(defrule (true) => (set-difficulty-parameter ability-to-maintain-distance ";
    check(game.loadAiSourceForTesting(1,"retreat",rules+"0) (disable-self))",{},&error),error.c_str());
    check(game.loadAiSourceForTesting(2,"keep firing",rules+"100) (disable-self))",{},&error),error.c_str());
    const auto &unit=assets.dat().civs.at(5).units.at(315);
    const auto shooter=game.spawnObjectForTesting(5,315,2,20.5f,20.5f);
    const auto retreater=game.spawnObjectForTesting(5,315,1,20.5f,18.5f);
    for (auto id:{shooter,retreater}) game.setAttackModeForTesting(id,stance);
    game.seedLegacyRandomForTesting(1);
    check(game.issueGroupAttackForTesting({retreater},shooter),"Order the first trooper to fire and retreat");
    check(game.issueGroupAttackForTesting({shooter},retreater),"Order the second trooper to return fire");
    bool retreatStarted=false;
    float healthOnRelease=0.f;
    const float footprintReach=unit.maxRange+2.f*unit.collisionSize[0];
    for (int visit=0;visit<54;++visit) {
        game.update(.075f,{});
        const float gap=game.objectPosition(shooter)[1]-game.objectPosition(retreater)[1];
        retreatStarted=retreatStarted || game.tacticalMovementStateForTesting(retreater)>=0;
        if (game.projectilesLaunchedForTesting()==3 && !healthOnRelease)
            healthOnRelease=game.objectHitPoints(retreater);
        if (retreatStarted && healthOnRelease>0.f && gap>footprintReach &&
            game.attackTargetForTesting(retreater)==shooter && game.tacticalMovementStateForTesting(retreater)<0) {
            check(game.objectHitPoints(retreater)==healthOnRelease,
                  "The projectile warning interrupts the retreat before the shot hits");
            for (int step=0;step<12;++step) {
                game.update(.075f,{});
                const auto distance=game.objectPosition(shooter)[1]-game.objectPosition(retreater)[1];
                if (distance>footprintReach) continue;
                check(game.objectGraphicForTesting(retreater)==unit.attackGraphic,
                      "The retaliating trooper enters its firing sprite on the step that reaches weapon range");
                const auto *standing=assets.dat().graphic(unit.standingGraphic[0]);
                const float animation=game.objectAnimationForTesting(shooter)[0];
                check(game.objectGraphicForTesting(shooter)==unit.standingGraphic[0] &&
                          std::fmod(animation,standing->frameDuration)==0.f,
                      "The other trooper initializes its standing animation on arrival while reloading");
                return;
            }
            check(false,"The warning's pursuit reaches weapon range");
        }
    }
    check(false,"The selected shooter interrupts the retreat while still outside firing range");
}
static void trooperMinimumRangeChecks(swgb::Assets &assets) {
    using namespace swgb;
    struct Trial { int source, target; bool computer; };
    for (const auto &trial : {Trial{485,448,true}, Trial{489,83,true}, Trial{485,448,false},
                              Trial{249,460,false}, Trial{277,460,true}}) {
        const bool heavy=trial.source==249 || trial.source==277;
        const int civilization=heavy ? 3 : 1;
        Scenario scene;
        scene.map.width=scene.map.height=40;
        scene.map.tiles.resize(1600);
        scene.nextUnitId=100;
        scene.playerSlotCount=2;
        scene.civilizations.fill(civilization);
        for (int i=0;i<2;++i) {
            auto &slot=scene.players[i];
            slot.active=true;
            slot.human=i==0 || !trial.computer;
            slot.civilization=civilization;
            slot.diplomacy[i?1:2]=3;
        }
        Game game(assets);
        std::string error;
        check(game.initScenario(scene,&error),error.c_str());
        if (trial.computer) check(game.loadAiSourceForTesting(2,"distance",
            "(defrule (true) => (set-difficulty-parameter ability-to-maintain-distance 255) (disable-self))",{},&error),
            error.c_str());
        const auto mech=game.spawnObjectForTesting(civilization,trial.source,2,20.5f,20.5f);
        const auto target=game.spawnObjectForTesting(civilization,trial.target,1,20.5f,20.5f-(heavy ? 3.45f : 2.f));
        game.setAttackModeForTesting(mech,3);
        game.setAttackModeForTesting(target,3);
        game.issueAttackForTesting(mech,target);
        check((game.attackTargetForTesting(mech)==target)!=trial.computer,
              "A computer order inside minimum range queues retreat without installing a weapon attack");
        while (game.selectedActorOwnerForTesting()!=2) {
            game.update(.075f,{});
            check(game.tacticalMovementStateForTesting(mech)<0,
                  "A minimum-range event waits for the selected ActorAI owner");
        }
        game.update(.075f,{});
        const auto start=game.objectPosition(mech);
        check(game.tacticalMovementStateForTesting(mech)==3 && !game.attackTargetForTesting(mech),
              "A below-minimum target prompts retreat for either owner even when distance maintenance is suppressed");
        game.update(.075f,{});
        check(game.tacticalMovementStateForTesting(mech)==4 && game.objectPosition(mech)==start,
              "The retreat's next owner visit plans the route without displacement");
        game.update(.075f,{});
        int visit=3;
        if (heavy) {
            const auto firstStep=game.objectPosition(mech);
            check(std::abs(firstStep[0]-20.47916f)<.0001f && std::abs(firstStep[1]-20.46882f)<.0001f,
                  "The Heavy Assault Mech takes its first step with the original partially turned heading");
            for (;visit<7;++visit) {
                game.update(.075f,{});
                check(game.objectPosition(mech)==firstStep,"The Heavy Assault Mech pauses while its heading turns");
            }
            game.update(.075f,{});
            ++visit;
            check(game.objectPosition(mech)[1]>firstStep[1],"The Heavy Assault Mech resumes retreat after turning");
        } else {
            check(game.objectPosition(mech)[1]>start[1],"The mech's first retreat step is away from its target");
        }
        for (;visit<(heavy ? 36 : 15);++visit) game.update(.075f,{});
        check(game.objectPosition(mech)==std::array<float,2>{20.5f,21.5f} &&
              !game.projectilesLaunchedForTesting(),
              "The retreat ends at the original tile center without firing during movement");
        if (game.selectedActorOwnerForTesting()!=0)
            do game.update(.075f,{}); while (game.selectedActorOwnerForTesting()!=0);
        check((game.attackTargetForTesting(mech)==target)!=trial.computer,
              "Only the human's previously installed attack survives the minimum-range retreat");
    }
    std::puts("PASS: minimum-range retreat, turn-limited movement and attack restoration for either owner");
}

static void trooperRetreatRetargetChecks(swgb::Assets &assets) {
    using namespace swgb;
    for (int civilization=1;civilization<=8;++civilization) for (float flankDistance:{1.5f,2.5f}) {
        Scenario scene;
        scene.map.width=scene.map.height=40;
        scene.map.tiles.resize(1600);
        scene.nextUnitId=100;
        scene.playerSlotCount=2;
        scene.civilizations.fill(civilization);
        for (int i=0;i<2;++i) {
            auto &slot=scene.players[i];
            slot.active=true;
            slot.human=i==0;
            slot.civilization=civilization;
            slot.diplomacy[i?1:2]=3;
        }
        Game game(assets);
        std::string error;
        check(game.initScenario(scene,&error),error.c_str());
        const std::string rules="(defrule (true) => (set-difficulty-parameter ability-to-maintain-distance 0) (disable-self))";
        check(game.loadAiSourceForTesting(2,"retreat target",rules,{},&error),error.c_str());
        const auto troop=rangedFootTroopers[civilization-1];
        const auto defender=game.spawnObjectForTesting(civilization,troop,2,20.5f,20.5f);
        const auto primary=game.spawnObjectForTesting(civilization,troop,1,20.5f,18.5f);
        const auto flanker=game.spawnObjectForTesting(civilization,troop,1,20.5f+flankDistance,20.5f);
        for (auto id:{defender,primary,flanker}) game.setAttackModeForTesting(id,3);
        game.seedLegacyRandomForTesting(1);
        check(game.issueAttackForTesting(flanker,defender),"The flank trooper attacks before the defender receives an order");
        const float initialHealth=game.objectHitPoints(defender);
        for (int i=0;i<12 && (i<9 || game.objectHitPoints(defender)==initialHealth);++i) game.update(.075f,{});
        check(game.objectHitPoints(defender)<initialHealth,"The first flank projectile really hits");
        check(game.issueAttackForTesting(defender,primary),"The defender fires toward the primary target");
        for (int i=0;i<18 && game.tacticalMovementStateForTesting(defender)!=4;++i) game.update(.075f,{});
        check(game.tacticalMovementStateForTesting(defender)==4 && game.projectilesLaunchedForTesting()==2,
              "The first outgoing projectile installs the diagonal retreat");
        const float healthBeforeWarning=game.objectHitPoints(defender);
        for (int i=0;i<30 && game.projectilesLaunchedForTesting()==2;++i) game.update(.075f,{});
        check(game.objectHitPoints(defender)==healthBeforeWarning,"The new shot is still in flight on release");
        const auto finishDefenderOwnerTurn=[&] {
            while (game.selectedActorOwnerForTesting()!=0) game.update(.075f,{});
        };
        finishDefenderOwnerTurn();
        const uint32_t target=game.attackTargetForTesting(defender);
        if (flankDistance>2.f) {
            check(game.projectilesLaunchedForTesting()==3 && !target &&
                  game.tacticalMovementStateForTesting(defender)==4,
                  "A lower-ranked projectile sender does not interrupt the retreat");
            if (civilization<=3) {
                for (int i=0;i<24 && game.projectilesLaunchedForTesting()==3;++i) game.update(.075f,{});
                finishDefenderOwnerTurn();
                check(game.projectilesLaunchedForTesting()==4 && game.tacticalMovementStateForTesting(defender)==3,
                      "The resumed attack fires and starts a second retreat");
                const auto before=game.objectPosition(defender);
                game.update(.075f,{});
                game.update(.075f,{});
                const auto step=game.objectPosition(defender);
                // The Empire flanker is still reloading. The Gungan flanker has released its pursuit child.
                check(step[1]>before[1] && (civilization==2 ? step[0]==before[0] : step[0]<before[0]),
                      "The second retreat includes the flanker only until its bound pursuit reference is released");
                if (civilization==2) {
                    for (int i=2;i<9;++i) game.update(.075f,{});
                    const auto resting=game.objectPosition(flanker);
                    game.update(.075f,{});
                    game.update(.075f,{});
                    check(game.objectPosition(flanker)==resting,
                          "A ready flanker stages its new pursuit before the first movement");
                } else if (civilization==3) {
                    for (int i=2;i<15;++i) game.update(.075f,{});
                    const auto priorStep=game.objectPosition(flanker);
                    game.update(.075f,{});
                    check(game.objectPosition(flanker)!=priorStep,
                          "A pursuit refresh advances its previous leg on the planning visit");
                }
            }
            continue;
        }
        check(game.projectilesLaunchedForTesting()==3 && target==flanker &&
              game.tacticalMovementStateForTesting(defender)<0,
              "The selected owner processes the flank warning and replaces the retreat target");
        const auto position=game.objectPosition(defender);
        const float primaryHealth=game.objectHitPoints(primary),flankerHealth=game.objectHitPoints(flanker);
        for (int i=0;i<18 && game.objectHitPoints(flanker)==flankerHealth;++i) game.update(.075f,{});
        check(game.objectHitPoints(flanker)<flankerHealth && game.objectHitPoints(primary)==primaryHealth,
              "The preserved reload fires on the new target instead of resuming the original order");
        check(position[0]<20.5f && position[1]>20.5f,"The switch follows actual movement away from both targets");
    }
    std::puts("PASS: a new projectile interrupts computer trooper retreat and replaces the target across eight civilizations");
}

static void trooperShelterChecks(swgb::Assets &assets) {
    using namespace swgb;
    constexpr float dt=.025f;
    for (int civ=1;civ<=8;++civ) for (const auto *family : {rangedFootTroopers,rangedMountedScouts}) {
        Scenario scene;
        scene.map.width=scene.map.height=40;
        scene.map.tiles.resize(1600);
        scene.nextUnitId=1;
        scene.playerSlotCount=3;
        for (int i=0;i<3;++i) {
            auto &slot=scene.players[i];
            slot.active=true;
            slot.human=i!=0;
            scene.civilizations[i]=slot.civilization=i ? 1 : civ;
            slot.diplomacy.fill(0);
        }
        scene.players[0].diplomacy[2]=scene.players[1].diplomacy[1]=3;
        Game game(assets);
        std::string err;
        check(game.initScenario(scene,&err),err.c_str());
        game.seedLegacyRandomForTesting(1);
        const auto shooter=game.spawnObjectForTesting(civ,family[civ-1],1,16,18);
        const auto center=game.spawnObjectForTesting(1,109,3,21,18);
        const auto worker=game.spawnObjectForTesting(1,83,2,18.3f,18);
        game.setAttackModeForTesting(shooter,0);
        game.setAttackModeForTesting(worker,3);
        check(game.issueAttackForTesting(shooter,worker),"Order the computer trooper to attack the worker");
        for (int tick=0;tick<200 && !game.attackShotPendingForTesting(shooter);++tick) game.update(dt,{});
        check(game.attackShotPendingForTesting(shooter),"The computer trooper is engaging the target");
        const auto next=game.spawnObjectForTesting(1,83,2,18.15f,17);
        game.setAttackModeForTesting(next,3);
        const auto board=[&](uint32_t passenger) {
            check(game.garrisonForTesting(passenger,center),"Order the targeted worker into the allied Command Center");
            for (int tick=0;tick<180 && game.garrisonContainerForTesting(passenger)<0;++tick) game.update(dt,{});
            check(game.garrisonContainerForTesting(passenger)==int(center),"The targeted worker boards the allied shelter");
            if (game.attackTargetForTesting(shooter)==passenger) game.update(dt,{});
            check(!game.objectTaskReferencesForTesting(passenger),"The computer releases its attack reference to the sheltered worker");
        };
        board(worker);
        check(game.attackTargetForTesting(shooter)==next,
              "The computer trooper immediately selects the other exposed worker");
        const auto retryPoint=game.objectPosition(next);
        board(next);
        check(!game.attackTargetForTesting(shooter) && game.pointMovementStatusForTesting(shooter)<0 &&
              game.moveAnchorForTesting(shooter)==retryPoint,
              "The replacement preserves the computer's attack order and retries its ordered point when the next worker boards");
    }
    std::puts("PASS: computer foot and mounted ranged troopers retarget as workers take shelter");
}

static void shelteredArmyChecks(swgb::Assets &assets) {
    constexpr int assaultMechs[]{500,502,514,508,249,517,919,923};
    constexpr int mountedTroopers[]{359,361,376,370,289,378,1043,1047};
    for (int civ=1;civ<=8;++civ) for (const int *family:{assaultMechs,mountedTroopers,rangedFootTroopers})
    for (bool human:{false,true}) for (int stance=0;stance<4;++stance) for (bool automatic:{false,true}) {
        if (automatic && stance>=2) continue;
        swgb::Scenario scene;
        scene.map.width=scene.map.height=40;
        scene.map.tiles.resize(1600);
        scene.nextUnitId=1;
        scene.playerSlotCount=3;
        for (int i=0;i<3;++i) {
            auto &slot=scene.players[i];
            slot.active=true;
            slot.human=i>0 || human;
            scene.civilizations[i]=slot.civilization=i ? 1 : civ;
            slot.diplomacy.fill(0);
        }
        scene.players[0].diplomacy[2]=scene.players[1].diplomacy[1]=3;
        swgb::Game game(assets);
        std::string err;
        check(game.initScenario(scene,&err),err.c_str());
        const bool assaultMech = family == assaultMechs;
        // Keep both workers outside the Assault Mech's minimum range so the
        // shelter transition determines which attack order is retained.
        const float attackerX = assaultMech ? 15.f : automatic && family==mountedTroopers ? 19.f : 16.f;
        const auto attacker=game.spawnObjectForTesting(civ,family[civ-1],1,attackerX,18);
        const auto center=game.spawnObjectForTesting(1,109,3,22,18);
        const auto worker=game.spawnObjectForTesting(1,83,2,19.5f,18);
        game.setAttackModeForTesting(attacker,stance);
        game.setAttackModeForTesting(worker,3);
        if (automatic) {
            for (int tick=0;tick<800 && !game.attackTargetForTesting(attacker);++tick) game.update(.025f,{});
            check(game.attackTargetForTesting(attacker)==worker,"The unit selects the exposed worker on an idle scan");
        } else {
            check(game.issueAttackForTesting(attacker,worker),"The unit accepts the explicit worker target");
        }
        const auto other=game.spawnObjectForTesting(1,83,2,assaultMech ? 19.5f : 16.45f,
                                                     assaultMech ? 17.2f : 18.3f);
        game.setAttackModeForTesting(other,3);
        const auto board=[&](uint32_t passenger) {
            check(game.garrisonForTesting(passenger,center),"The target accepts the allied Command Center");
            for (int tick=0;tick<200 && game.garrisonContainerForTesting(passenger)<0;++tick)
                game.update(.025f,{});
            check(game.garrisonContainerForTesting(passenger)==int(center),"The targeted worker boards");
            if (game.attackTargetForTesting(attacker)==passenger) game.update(.025f,{});
        };
        const auto orderedPoint=game.objectPosition(worker);
        board(worker);
        if (automatic) {
            check(!game.attackTargetForTesting(attacker) && game.pointMovementStatusForTesting(attacker)<0,
                  "An automatic attack clears on boarding before the next idle scan");
        } else if (human) {
            check(game.attackTargetForTesting(attacker)!=other && game.pointMovementStatusForTesting(attacker)>=0 &&
                  game.pointMovementDestinationForTesting(attacker)==game.objectPosition(worker),
                  "A human unit switches to the sheltered worker's coordinates");
        } else if (stance==3) {
            check(!game.attackTargetForTesting(attacker) && game.moveAnchorForTesting(attacker)==orderedPoint,
                  "A passive computer unit retries its ordered point while an enemy remains exposed");
        } else {
            check(game.attackTargetForTesting(attacker)==other,
                  "A computer unit immediately retargets the exposed worker");
            const auto retryPoint=game.objectPosition(other);
            board(other);
            check(!game.attackTargetForTesting(attacker) && game.moveAnchorForTesting(attacker)==retryPoint,
                  "A computer unit retries the replacement's ordered point after the last worker boards");
        }
    }
    std::puts("PASS: human and computer shelter responses for mounted troopers, foot troopers and assault mechs across eight civilizations");
}

static void trooperArtilleryWarningChecks(swgb::Assets &assets) {
    swgb::Scenario scene;
    scene.map.width=scene.map.height=40;
    scene.map.tiles.resize(1600);
    scene.nextUnitId=100;
    scene.playerSlotCount=scene.enabledPlayerCount=2;
    scene.civilizations.fill(1);
    for (int i=0;i<2;++i) {
        auto &slot=scene.players[i];
        slot.active=true;
        slot.human=true;
        slot.civilization=1;
        slot.diplomacy[i?1:2]=3;
    }
    swgb::Game game(assets);
    std::string error;
    for (int control=0;control<4;++control) {
        const bool human=control==1;
        const bool ordered=control!=2;
        const bool artillery=control!=3;
        scene.players[0].human=human;
        check(game.initScenario(scene,&error),error.c_str());
        if (!human) check(game.loadAiSourceForTesting(1,"missile-warning",
            "(defrule (true) => (set-difficulty-parameter ability-to-maintain-distance 100) (disable-self))",{},&error),error.c_str());
        const auto cannon=game.spawnObjectForTesting(1,artillery?983:448,2,20.5f,26.5f);
        const auto trooper=game.spawnObjectForTesting(1,448,1,20.5f,artillery?20.5f:23.5f);
        const auto target=game.spawnObjectForTesting(1,448,2,22,22);
        for (auto id:{cannon,trooper,target}) game.setAttackModeForTesting(id,3);
        if (ordered) check(game.issueAttackForTesting(trooper,target),"The defending trooper receives an ordinary attack");
        check(game.issueAttackForTesting(cannon,trooper),"The ranged unit targets the defending trooper");
        const auto start=game.objectPosition(trooper);
        bool dodged=false;
        for (int tick=0;tick<17;++tick) {
            game.update(.075f,{});
            if (game.tacticalMovementStateForTesting(trooper)<0) continue;
            const auto goal=game.moveAnchorForTesting(trooper);
            check(goal[0]!=start[0] && goal[1]!=start[1] &&
                  std::abs(goal[0]-start[0])<=4.f && std::abs(goal[1]-start[1])<=4.f,
                  "Artillery warning chooses an offset on both local axes");
            check(!game.actorUnderAttackForTesting(trooper) && !game.attackTargetForTesting(trooper) &&
                  game.objectTaskReferencesForTesting(target),
                  "A successful warning interrupts the trooper's attack while holding its reference");
            dodged=true;
            break;
        }
        check(dodged==(control==0),"An active computer trooper dodges artillery before impact");
        if (control==2) check(game.actorUnderAttackForTesting(trooper),
                              "An idle computer trooper handles the warning through the normal attacker list");
    }
    std::puts("PASS: original computer trooper artillery warning, idle fallback and owner controls");
}

static void trooperOccupiedStructureSelectionChecks(swgb::Assets &assets) {
    swgb::Scenario scene;
    scene.map.width=scene.map.height=40;
    scene.map.tiles.resize(1600);
    scene.nextUnitId=100;
    scene.playerSlotCount=scene.enabledPlayerCount=2;
    scene.civilizations.fill(1);
    for (int i=0;i<2;++i) {
        auto &slot=scene.players[i];
        slot.active=true;
        slot.human=true;
        slot.civilization=1;
        slot.diplomacy[i?1:2]=3;
    }
    swgb::Game game(assets);
    std::string error;
    for (bool human:{false,true}) for (bool workerNear:{false,true}) {
        scene.players[1].human=human;
        check(game.initScenario(scene,&error),error.c_str());
        const auto shooter=game.spawnObjectForTesting(1,448,2,20,20);
        const auto center=game.spawnObjectForTesting(1,109,1,21.5f,16.5f);
        const auto crew=game.spawnObjectForTesting(1,83,1,23,16);
        const auto trooper=game.spawnObjectForTesting(1,448,1,21.5f,21.5f);
        const auto worker=game.spawnObjectForTesting(1,83,1,workerNear?19.5f:18,workerNear?19:17.5f);
        for (auto id:{shooter,center,trooper,worker}) game.setAttackModeForTesting(id,3);
        check(game.garrisonForTesting(crew,center),"The hostile Command Center receives its crew");
        check(game.issueAttackForTesting(shooter,center),"Order a passive trooper to attack the occupied center");
        for (int tick=0;tick<24 && game.attackTargetForTesting(shooter)==center;++tick)
            game.update(.075f,{});
        check(game.attackTargetForTesting(shooter)==(human?center:workerNear?worker:trooper),
              "Only the computer trooper replaces its ordered structure with the higher ranked visible target");
    }
    std::puts("PASS: original active target selection around an occupied Command Center");
}

static void trooperTargetTrackingChecks(swgb::Assets &assets) {
    swgb::Scenario scene;
    scene.map.width=scene.map.height=40;
    scene.map.tiles.resize(1600);
    scene.nextUnitId=1;
    scene.playerSlotCount=2;
    scene.civilizations.fill(1);
    for (int i=0;i<2;++i) {
        auto &player=scene.players[i];
        player.active=true;
        player.human=i==1;
        player.civilization=1;
        player.diplomacy.fill(3);
        player.diplomacy[i+1]=0;
    }
    swgb::Game game(assets);
    std::string error;
    for (int unit:{307,448}) {
        check(game.initScenario(scene,&error),error.c_str());
        const auto attacker=game.spawnObjectForTesting(1,unit,1,20,20);
        const auto target=game.spawnObjectForTesting(1,unit==307?550:83,2,23.0759f,24.2692f);
        const auto spotter=game.spawnObjectForTesting(1,83,1,23.0759f,24.2692f);
        for (auto id:{target,spotter}) game.setAttackModeForTesting(id,3);
        check(game.issueAttackForTesting(attacker,target,true),"Start the automatic trooper attack");
        const auto moveGoal=[&] {
            for (const auto &order:game.movingObjects()) if (order.spawnId==attacker)
                return std::array<float,2>{order.targetX,order.targetY};
            return std::array<float,2>{-1,-1};
        };
        const auto initial=game.objectPosition(attacker);
        const auto firstTarget=game.objectPosition(target);
        game.update(.075f,{});
        check(game.objectPosition(attacker)==initial && moveGoal()==firstTarget,
              "The attack child installs the victim's live center before taking the first step");
        game.update(.075f,{});
        check(game.moveObjectForTesting(target,firstTarget[0]+.5f,firstTarget[1]+.5f),
              "Shift the trooper's victim by half a tile on both axes");
        for (int tick=3;tick<=7;++tick) game.update(.075f,{});
        check(moveGoal()==firstTarget,"Exactly half a tile on each axis preserves the current route");
        check(game.moveObjectForTesting(target,firstTarget[0]+.5f,firstTarget[1]+.625f),
              "Shift the victim over the threshold on one axis");
        game.update(.075f,{});
        check(moveGoal()==firstTarget,"Detect the changed position after advancing the old leg");
        game.update(.075f,{});
        check(moveGoal()==game.objectPosition(target),"Resnapshot the moving victim on the next child update");
        for (int tick=0;tick<150 && !game.projectilesLaunchedForTesting();++tick) game.update(.075f,{});
        check(game.attackTargetForTesting(attacker)==target && game.projectilesLaunchedForTesting()==1,
              "The trooper completes the corrected pursuit and fires on the acquired target");
    }
    check(game.initScenario(scene,&error),error.c_str());
    game.spawnObjectForTesting(1,87,1,19.5f,25.5f);
    const auto attacker=game.spawnObjectForTesting(1,307,1,21.5f,27.5f);
    const auto target=game.spawnObjectForTesting(1,550,2,20.8f,19.f);
    const auto spotter=game.spawnObjectForTesting(1,550,1,18.f,17.f);
    game.setAttackModeForTesting(attacker,0);
    game.setAttackModeForTesting(target,3);
    game.setAttackModeForTesting(spotter,3);
    check(game.issueAttackForTesting(attacker,target,true),
          "The trooper pursues the spotted enemy around the Barracks");
    constexpr std::array<float,2> corner{21.5f,23.5f};
    for (int tick=0;tick<120 && game.objectPosition(attacker)[1]>corner[1];++tick)
        game.update(.075f,{});
    check(game.objectPosition(attacker)==corner && game.attackTargetForTesting(attacker)==target,
          "The bound attack walk lands on the intermediate turn before following the final leg");
    game.update(.075f,{});
    check(game.objectPosition(attacker)[0]<corner[0] && game.objectPosition(attacker)[1]<corner[1],
          "The same pursuit order continues from the corrected turn on the next update");
    for (bool human:{false,true}) {
        scene.players[0].human=human;
        check(game.initScenario(scene,&error),error.c_str());
        const auto pursuer=game.spawnObjectForTesting(1,307,1,20.f,20.f);
        const auto scout=game.spawnObjectForTesting(1,550,2,28.f,20.f);
        const auto observer=game.spawnObjectForTesting(1,550,1,27.f,18.f);
        game.setAttackModeForTesting(scout,3);
        game.setAttackModeForTesting(observer,3);
        check(game.issueAttackForTesting(pursuer,scout,true),"Start a pursuit using the observer's sight");
        for (int tick=0;tick<5;++tick) game.update(.075f,{});
        const auto beforeFog=game.objectPosition(pursuer);
        check(beforeFog[0]>20.f && game.attackTargetForTesting(pursuer)==scout,
              "The trooper has started walking toward the spotted scout");
        check(game.moveObjectForTesting(observer,35.f,35.f) && !game.targetVisibleForTesting(1,scout),
              "The observer leaves a stationary scout in fog");
        game.update(.075f,{});
        const auto fogPosition=game.objectPosition(pursuer);
        check(fogPosition[0]>beforeFog[0] && game.attackTargetForTesting(pursuer)==scout,
              "A stationary scout remains the pursuit target after leaving sight");
        check(game.moveObjectForTesting(scout,28.2f,20.2f) && !game.targetVisibleForTesting(1,scout),
              "The scout changes position in fog");
        auto seed=game.worldCheckpointForTesting().value();
        swgb::genieRandomDraw(seed); // Initial standing frame.
        const auto phase=swgb::genieRandomDraw(seed);
        game.update(.075f,{});
        const auto stopped=game.objectPosition(pursuer);
        check(std::abs((stopped[0]-fogPosition[0])-(fogPosition[0]-beforeFog[0]))<.0001f &&
              std::abs((stopped[1]-fogPosition[1])-(fogPosition[1]-beforeFog[1]))<.0001f &&
              !game.attackTargetForTesting(pursuer) && !game.objectTaskReferencesForTesting(scout),
              "The trooper completes its old step and releases the moving scout after losing sight");
        const auto *standing=assets.dat().graphic(assets.dat().civs[1].units[307].standingGraphic[0]);
        check(standing && standing->frameDuration>0.f,"The pursuing trooper has an animated standing graphic");
        const float cycle=standing->frameCount*standing->frameDuration+standing->replayDelay;
        const int frame=std::min(int(standing->frameCount)-1,
            int(double(phase)*cycle*(1.f/32767.f)/standing->frameDuration));
        check(game.objectAnimationForTesting(pursuer)[0]==frame*standing->frameDuration,
              "Losing sight during automatic pursuit initializes the standing animation");
        game.update(.3f,{});
        check(game.objectPosition(pursuer)==stopped,
              "The automatic pursuit stops without a coordinate move");
        check(game.initScenario(scene,&error),error.c_str());
        const auto shooter=game.spawnObjectForTesting(1,307,1,20.f,20.f);
        const auto victim=game.spawnObjectForTesting(1,550,2,23.f,20.f);
        game.spawnObjectForTesting(1,109,2,35.f,35.f);
        game.setAttackModeForTesting(victim,3);
        check(game.issueAttackForTesting(shooter,victim,true),"Start the automatic attack on the nearby scout");
        for (int tick=0;tick<10 && !game.attackShotPendingForTesting(shooter);++tick)
            game.update(.075f,{});
        check(game.attackShotPendingForTesting(shooter),"The trooper enters weapon windup");
        check(game.damageObjectForTesting(victim,100000),"The targeted scout dies");
        const auto firingPosition=game.objectPosition(shooter);
        game.update(.075f,{});
        check(!game.attackTargetForTesting(shooter) && !game.objectTaskReferencesForTesting(victim) &&
              game.pointMovementStatusForTesting(shooter)<0,
              "The automatic attack releases the dead scout without installing a coordinate child");
        for (int tick=0;tick<8;++tick) game.update(.075f,{});
        check(game.objectPosition(shooter)==firingPosition,
              "An automatic attacker stays at its firing position when its target dies");
    }
    std::puts("PASS: original automatic trooper pursuit tracks the moving target and lands on intermediate turns");
}
