// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "../src/core/genie_target_selection.h"
#include "../src/core/genie_ai_timing.h"
#include "../src/core/genie_ai_constructor_metadata.h"
#include "../src/core/genie_graphic_random.h"
static void troopControllerRosterChecks(swgb::Assets &assets, swgb::Scenario scenario) {
    // Recorded branch destinations from the original constructor for every shipped class.
    constexpr int generic[] = {0, 2, 13, 15, 19, 38, 39, 43, 44, 47, 48, 49, 52, 53, 55, 56, 57, 61, 62, 63, 64};
    for (int cls = 0; cls <= 64; ++cls)
        check(swgb::genieGenericTroopController(cls) ==
                  (std::find(std::begin(generic), std::end(generic), cls) != std::end(generic)),
              "Actor controller matches the original class dispatch");
    scenario.nextUnitId = 1;
    std::string error;
    for (int civ = 1; civ <= 8; ++civ) {
        scenario.civilizations[0] = scenario.players[0].civilization = civ;
        swgb::Game game(assets);
        check(game.initScenario(scenario, &error), error.c_str());
        for (const auto &unit : assets.dat().civs.at(civ).units) {
            if (!unit.exists || unit.type != swgb::dat::UT_Creatable || unit.civilization != civ ||
                !swgb::genieGenericTroopController(unit.cls)) continue;
            uint32_t rng = game.legacyRandomForTesting();
            swgb::GenieTroopIdleClock expected;
            expected.initialize(rng);
            const auto actor = game.spawnObjectForTesting(civ, unit.id, 1, 16.f, 16.f);
            check(actor && game.legacyRandomForTesting() == rng &&
                  game.idleClockForTesting(actor)[1] == expected.threshold,
                  "Civilization unit receives the original troop controller and scan timer");
        }
    }
}

static void defaultAttackStanceChecks(swgb::Assets &assets) {
    swgb::Scenario scenario;
    scenario.map.width = scenario.map.height = 32;
    scenario.map.tiles.resize(32 * 32);
    scenario.civilizations.fill(1);
    for (int i = 0; i < 2; ++i) {
        auto &player = scenario.players[i];
        player.active = true;
        player.human = i == 0;
        player.civilization = 1;
        player.populationLimit = 25;
    }
    const struct { int unit, human, computer; } cases[] = {
        {550, 2, 0}, // Scout
        {1239, 3, 0}, // Explosive trooper
        {2, 3, 0}, // Mobile shield generator
        {17, 1, 1}, // Han Solo's Millennium Falcon
        {1430, 3, 3}, // Fambaa
        {307, 0, 0}, // Standard military unit
    };
    uint32_t spawn = 1;
    for (const auto &fixture : cases)
        for (int owner : {1, 2}) {
            swgb::ScenarioUnit unit;
            unit.unitId = fixture.unit;
            unit.player = owner;
            unit.spawnId = spawn++;
            unit.state = 2;
            unit.x = 2.f * unit.spawnId;
            unit.y = 12.f;
            scenario.units.push_back(unit);
        }
    scenario.nextUnitId = spawn;
    swgb::Game game(assets);
    std::string error;
    check(game.initScenario(scenario, &error), error.c_str());
    spawn = 1;
    for (const auto &fixture : cases) {
        check(game.attackModeForTesting(spawn)==fixture.human &&
              game.attackModeForTesting(spawn+1)==fixture.computer,
              "Imported actor defaults match original human and computer constructors");
        spawn += 2;
    }
    game.setClassicHud(true);
    enableAdvancedCommands(game);
    check(game.selectObjectForTesting(1) && game.classicHudIconForTesting(6)==51,
          "The imported scout shows the pressed Stand Ground command");
    check(game.spawnObjectForTesting(1,109,1,7,23) &&
          game.spawnObjectForTesting(1,70,1,14,23), "Recruitment housing fixture");
    const auto producer=game.spawnObjectForTesting(1,101,1,23,23);
    check(producer && game.queueUnitForTesting(producer,550), "Queue a scout at the Mech Factory");
    for(int tick=0;tick<30 && game.productionQueueSizeForTesting(producer);++tick)
        game.update(.05f,{});
    check(!game.productionQueueSizeForTesting(producer) && game.objectUnitId(producer+1)==550 &&
          game.attackModeForTesting(producer+1)==2, "A recruited scout starts in Stand Ground");
    check(game.initSkirmish(0x5A17, &error) && game.attackModeForTesting(11)==0,
          "The compact match starts its troopers on Aggressive");
    check(game.initCompactTestMap(0x5A17, 64, &error) && game.attackModeForTesting(11)==1,
          "The sandbox still starts its troopers on Defensive");
}

static void stationaryPredatorAcquisitionChecks(swgb::Assets &assets) {
    swgb::Scenario scene;
    scene.map.width=scene.map.height=40;
    scene.map.tiles.resize(1600);
    scene.nextUnitId=4;
    scene.civilizations.fill(1);
    scene.players[0].active=scene.players[0].human=true;
    scene.players[0].civilization=1;
    swgb::ScenarioUnit hazard;
    hazard.x=hazard.y=12.f;hazard.unitId=1465;hazard.spawnId=2;hazard.state=2;
    auto trooper=hazard;
    trooper.x=13.f;trooper.unitId=307;trooper.spawnId=3;trooper.player=1;
    auto worker=trooper;
    worker.unitId=83;worker.spawnId=1;
    struct Fixture {int difficulty;float workerX;uint32_t expected;};
    for (int id:{1465,696}) for (int civ=1;civ<=8;++civ) for (const Fixture test: {Fixture{0,13.85f,1},{4,13.85f,1},{4,15.25f,0},{4,0.f,3}}) {
        hazard.unitId=id;
        scene.players[0].civilization=scene.civilizations[0]=civ;
        scene.units={hazard,trooper};
        worker.x=test.workerX;
        if (worker.x>0.f) scene.units.push_back(worker);
        swgb::Game game(assets);std::string error;
        check(game.initScenario(scene,&error,test.difficulty),error.c_str());
        if (id==696) check(!game.canAttackTargetForTesting(3,2),"Troopers cannot target a destructive Lava Bubble");
        const auto start=game.objectPosition(2);
        for (int tick=0;tick<6 && !game.attackTargetForTesting(2);++tick) game.update(.075f,{});
        check(game.attackTargetForTesting(2)==test.expected &&
              game.objectPosition(2)==start,
              "The stationary predator scans for workers first and applies original difficulty range");
        check(game.idleClockForTesting(2)[1]==0,
              "Stationary predator scans do not install a mobile predator timer");
    }
}

static void predatorCasualtyChecks(swgb::Assets &assets) {
    using namespace swgb;
    enum class Casualty { Quick, Late, Predator };
    for (const int workerOwner : {1,2}) for (const bool scoutClose : {false,true})
        for (const auto casualty : {Casualty::Quick,Casualty::Late,Casualty::Predator}) {
            Scenario scene;
            scene.map.width=scene.map.height=40;
            scene.map.tiles.resize(1600);
            scene.playerSlotCount=2;
            for (int i=0;i<2;++i) {
                scene.players[i].active=true;
                scene.players[i].human=i==0;
                scene.players[i].civilization=scene.civilizations[i]=1;
                scene.players[i].diplomacy.fill(3);
                scene.players[i].diplomacy[i+1]=0;
            }
            const auto place=[&](uint32_t id,int master,int owner,float x,float y) {
                ScenarioUnit unit;
                unit.x=40-y;
                unit.y=x;
                unit.spawnId=id;
                unit.unitId=master;
                unit.player=owner;
                unit.state=2;
                scene.units.push_back(unit);
            };
            constexpr uint32_t animal=1,worker=2,scout=3,passive=4,herd=5;
            scene.nextUnitId=6;
            place(animal,1251,0,20,20);
            place(worker,83,workerOwner,casualty==Casualty::Predator?19.78f:18.75f,20);
            place(scout,550,3-workerOwner,scoutClose?21.25f:24.f,20);
            place(passive,48,0,17.f,21.5f);
            place(herd,1249,0,18.75f,22.f);
            Game game(assets);
            std::string error;
            check(game.initScenario(scene,&error),error.c_str());
            game.setAttackModeForTesting(scout,3);
            for (int tick=0;tick<120 && !game.attackTargetForTesting(animal);++tick)
                game.update(.075f,{});
            check(game.attackTargetForTesting(animal)==worker,"A natural predator searches for the worker first");
            if (casualty==Casualty::Late) {
                for (int tick=0;tick<30 && (game.idleClockForTesting(animal)[0]<1300 ||
                                           game.selectedActorOwnerForTesting()!=0);++tick)
                    game.update(.075f,{});
                check(game.attackTargetForTesting(animal)==worker && game.idleClockForTesting(animal)[0]>=1300 &&
                      game.selectedActorOwnerForTesting()==0,"An active predator keeps counting elapsed time");
            }
            const auto workerHp=game.objectHitPoints(worker);
            const auto passiveHp=game.objectHitPoints(passive);
            const auto herdHp=game.objectHitPoints(herd);
            check(workerHp>0,"The worker is alive when the predator acquires it");
            if (casualty==Casualty::Predator) {
                check(game.damageObjectForTesting(worker,workerHp-1),"Leave the worker within one hit of death");
                for (int tick=0;tick<36 && game.objectHitPoints(worker)>0;++tick)
                    game.update(.075f,{});
                check(game.objectHitPoints(worker)==0,"The animal kills its worker target");
            } else {
                check(game.damageObjectForTesting(worker,workerHp,scout),
                      "The enemy scout lands a fatal hit during the predator's attack");
                game.update(.075f,{});
            }
            const auto next=game.attackTargetForTesting(animal);
            if (casualty!=Casualty::Late) {
                check(!next,"A quick casualty does not immediately select a new target");
                if (casualty==Casualty::Quick)
                    check(game.idleClockForTesting(animal)[1]>=4500,
                          "The casualty leaves the clock alone until Gaia processes the completion");
                for (int tick=0;tick<3 && game.idleClockForTesting(animal)[1]>=4500;++tick)
                    game.update(.075f,{});
                const auto waiting=game.idleClockForTesting(animal);
                check(waiting[1]>=750 && waiting[1]<1250,
                      "Gaia processes the casualty by shortening the timed wildlife search");
            } else {
                check(next==(scoutClose?scout:0) && game.idleClockForTesting(animal)[1]>=4500,
                      "An overdue wildlife scan applies the scout range on the casualty update");
            }
            for (int tick=0;tick<20 && !game.attackTargetForTesting(animal);++tick)
                game.update(.075f,{});
            check(game.attackTargetForTesting(animal)==(scoutClose?scout:0),
                  "The next wildlife scan admits only the nearby scout");
            check(!game.attackTargetForTesting(passive) && !game.attackTargetForTesting(herd) &&
                  game.objectHitPoints(passive)==passiveHp && game.objectHitPoints(herd)==herdHp,
                  "Nearby unhit game stays outside the fight when a worker dies");
        }
}

static void troopIdleQueryRandomChecks(swgb::Assets &assets,swgb::Scenario scene) {
    using namespace swgb;
    for (int civ : {1,4}) for (int owner : {1,2}) for (int stance : {0,3}) {
        scene.nextUnitId=1;
        scene.civilizations.fill(civ);
        for (auto &slot:scene.players) slot.civilization=civ;
        Game game(assets);
        std::string error;
        check(game.initScenario(scene,&error),error.c_str());
        const auto troop=game.spawnObjectForTesting(civ,307,owner,15,16);
        check(troop!=0,"Create an idle trooper with no target");
        game.setAttackModeForTesting(troop,stance);
        const auto fields=game.idleRandomFieldsForTesting(troop);
        GenieTroopIdleClock original;
        original.initialOffset=fields[0];
        original.secondaryThreshold=fields[1];
        original.threshold=fields[2];
        unsigned scans=0;
        uint32_t ownerMs=0;
        for (uint32_t visit=1;visit<=60 && scans<2;++visit) {
            uint32_t state=*game.worldCheckpointForTesting();
            ownerMs+=75;
            for (int p : {1,2}) {
                if (p==owner && game.selectedActorOwnerForTesting()==uint32_t(owner)) {
                    original.updateSecondary(visit*75,state);
                    if (original.advance(ownerMs,true)) {
                        // Each completed idle scan restores the 419ee0 draw, including Passive.
                        state=genieRandomDraw(state);
                        ++scans;
                    }
                    if (!scene.players[size_t(p-1)].human) original.updateSight(ownerMs,state);
                    ownerMs=0;
                }
                state=genieRandomDraw(state);
            }
            state=genieRandomDraw(state); // Auxiliary world pass.
            const auto checkpoint=genieRandomDraw(state);
            game.update(.075f,{});
            check(game.worldCheckpointForTesting()==checkpoint && game.legacyRandomForTesting()==state,
                  "The selected owner processes idle acquisition and computer sight in original order");
            check(!game.attackTargetForTesting(troop),"The empty sight lookup leaves the trooper idle");
        }
        check(scans==2,"The trooper visits two idle acquisition deadlines");
    }
    std::puts("PASS: human and computer troopers restore the original idle sight draw in either stance");
}

static void actorAiTimingChecks(swgb::Assets &assets) {
    stationaryPredatorAcquisitionChecks(assets);
    predatorCasualtyChecks(assets);
    defaultAttackStanceChecks(assets);
    for(uint8_t flags=0;flags<8;++flags)for(int angles:{1,8})for(uint32_t seed:{1u,12345u}) {
        uint32_t actual=seed,expected=seed;
        const int draws=(flags&4?2+int(bool(flags&1)):0)+int(bool(flags&2)&&angles>1);
        for(int i=0;i<draws;++i)swgb::genieRandomDraw(expected);
        swgb::genieScenarioGraphicConstructorRandom(actual,flags,angles);
        check(actual==expected,"Original leaf graphic constructor flags preserve pre-AI RNG stages");
    }
    uint32_t rng=1;swgb::GenieTroopIdleClock timer;timer.initialize(rng);
    check(timer.initialOffset==41&&timer.secondaryThreshold==1084&&timer.threshold==1375&&rng==3884216597u,
          "Generic AI constructor preserves four original CRT draws including overwritten base threshold");
    check(!timer.advance(1375,true)&&timer.elapsed==1375,"Idle comparison is strict at threshold equality");
    check(timer.advance(1,true)&&timer.elapsed==0&&timer.threshold==1375,"Idle scan resets elapsed without resampling");
    check(!timer.advance(2000,false)&&timer.elapsed==2000&&timer.advance(0,true),"Active task defers scan without losing elapsed time");
    // Windows 418557 installation for the three adjacent seed-2 Banthas (2083 through 2085).
    const uint32_t herdSeeds[] = {0x4fc3786b, 0x38d3b090, 0x883df879};
    const uint32_t herdIntervals[] = {2576, 2257, 2676};
    for (size_t i = 0; i < 3; ++i) {
        swgb::GenieTroopIdleClock herd;
        auto state = herdSeeds[i];
        herd.threshold = herd.initializeBase(state);
        check(herd.threshold == herdIntervals[i] && herd.advance(2330, true) == (i == 1),
              "Only the middle Gaia Bantha crosses its Windows idle threshold at 2330 ms");
    }
    uint32_t secondaryRng = 1;
    swgb::GenieTroopIdleClock animal;
    animal.initializeBase(secondaryRng);
    animal.updateSecondary(0,secondaryRng);
    check(animal.initialOffset==0 && animal.secondaryThreshold==750 && secondaryRng==3884216597u,
          "Gaia secondary clock wraps when the first world time precedes its constructor offset");
    animal.updateSecondary(749,secondaryRng);
    check(secondaryRng==3884216597u,"Gaia clock preserves RNG before its deadline");
    animal.updateSecondary(750,secondaryRng);
    check(animal.initialOffset==750 && secondaryRng!=3884216597u,"Gaia clock resamples at equality");
    // Original Gaia 2050 callbacks on three consecutive deadlines with session seed 474.
    uint32_t wildlifeRng = 0x0194d082;
    check(!swgb::genieWildlifeDestination(31.5f,70.5f,31.5f,70.5f,wildlifeRng) &&
          wildlifeRng == 0xf450b53d, "Wildlife can decline its move with a single draw");
    wildlifeRng = 0x1e7b7a26;
    auto wander = swgb::genieWildlifeDestination(31.5f,70.5f,31.5f,70.5f,wildlifeRng);
    check(wander && *wander == std::array<float,2>{31.5f,71.5f} && wildlifeRng == 0x809f0153,
          "Successful wildlife move draws original X before Y");
    wildlifeRng = 0x07513c5b;
    wander = swgb::genieWildlifeDestination(31.5f,70.7558556f,31.5f,70.5f,wildlifeRng);
    check(wander && *wander == std::array<float,2>{30.5f,70.7558556f} && wildlifeRng == 0xb1dca1bc,
          "Next wildlife destination is relative to its current position");
    wildlifeRng = 0x1e7b7a26;
    wander = swgb::genieWildlifeDestination(33.5f,71.5f,31.5f,70.5f,wildlifeRng);
    check(wander && *wander == std::array<float,2>{31.5f,70.5f} && wildlifeRng == 0xdf984851,
          "Wildlife beyond two tiles returns to its anchor without drawing offsets");
    swgb::GenieTroopIdleClock spotter;
    uint32_t sightState=2395;
    spotter.updateSight(0,sightState);
    check(sightState==2395,"Sight reporting waits at the initial timer equality");
    spotter.updateSight(376,sightState);
    check(sightState==1208125841 && spotter.sightElapsed==0 &&
          spotter.sightInterval==4000+((sightState>>16)&32767)%1000,
          "Computer sight report restores both saved draws before choosing its next interval");
    spotter.updateSight(spotter.sightInterval,sightState);
    check(sightState==1208125841,"Sight report deadline is strict on subsequent owner turns");
    swgb::GenieOwnerSchedule owners;
    const uint32_t expected[]={75,150,225,225,225,225};
    for(uint32_t step=0;step<6;++step){
        check(owners.selected==step%3,"Owner rotation includes Gaia");
        for(uint32_t owner=0;owner<3;++owner){owners.beginOwner(owner,75);check(owners.delta(owner)==(owner==step%3?expected[step]:0),"Owner receives accumulated step milliseconds only on its turn");}
        owners.finish(3);
    }
    owners.elapsed[1]=0xfffffff0u;owners.beginOwner(1,33);check(owners.elapsed[1]==17,"Owner accumulator uses original unsigned wrap");
    owners.finish(3);check(owners.selected==1,"Admitted zero-duration step still rotates owner");
    swgb::Scenario scenario;scenario.map.width=scenario.map.height=32;scenario.map.tiles.resize(32*32);
    scenario.playerSlotCount=2;scenario.civilizations.fill(1);
    for(int i=0;i<2;++i){scenario.players[i].active=true;scenario.players[i].human=i==0;scenario.players[i].civilization=1;}
    troopControllerRosterChecks(assets,scenario);
    troopIdleQueryRandomChecks(assets,scenario);
    {
        swgb::Game field(assets);
        std::string error;
        auto clearing=scenario;
        clearing.nextUnitId=1;
        check(field.initScenario(clearing,&error),error.c_str());
        const auto walker=field.spawnObjectForTesting(0,1249,0,9.82854f,21.76615f);
        field.spawnObjectForTesting(0,1249,0,10.54454f,20.94718f);
        check(field.queueTacticalMoveForTesting(walker,11.82854f,21.76615f,.5f),
              "Start a clear wildlife route beside a stationary peer");
        for (int tick=0;tick<6 && field.tacticalMovementStateForTesting(walker)!=4;++tick)
            field.update(.075f,{});
        const auto start=field.objectPosition(walker);
        for (int tick=0;tick<15;++tick) field.update(.075f,{});
        const auto end=field.objectPosition(walker);
        check(std::abs(end[0]-start[0]-1.0125f)<.001f && std::abs(end[1]-start[1])<.001f &&
              field.tacticalMovementStateForTesting(walker)==1,
              "A clear local route stays straight and reaches its half-tile stopping range in fifteen steps");
    }
    {
        swgb::Game field(assets);
        std::string error;
        auto clearing=scenario;
        clearing.nextUnitId=1;
        check(field.initScenario(clearing,&error),error.c_str());
        const auto walker=field.spawnObjectForTesting(0,1249,0,9.19277f,32.f-10.187492f);
        field.spawnObjectForTesting(0,1249,0,10.544537f,32.f-11.052818f);
        check(field.queueTacticalMoveForTesting(walker,11.5f,21.5f,.5f),"Approach a point around a stationary animal");
        for (int tick=0;tick<6 && field.tacticalMovementStateForTesting(walker)!=4;++tick)
            field.update(.075f,{});
        for (int tick=0;tick<22;++tick) field.update(.075f,{});
        check(field.tacticalMovementStateForTesting(walker)==4,"The animal is outside spacing on the incoming leg");
        field.update(.075f,{});
        const auto end=field.objectPosition(walker);
        check(field.tacticalMovementStateForTesting(walker)==1 &&
              std::hypot(32.f-end[1]-9.67724f,end[0]-10.65998f)<.001f,
              "The animal reaches spacing and stops before its first bypass turn");
    }
    {
        swgb::Game field(assets);
        std::string error;
        auto clearing=scenario;
        clearing.nextUnitId=1;
        check(field.initScenario(clearing,&error),error.c_str());
        const auto walker=field.spawnObjectForTesting(0,1249,0,7.786873f,22.529728f);
        field.spawnObjectForTesting(0,1249,0,9.5f,21.5f);
        check(field.queueTacticalMoveForTesting(walker,9.5f,20.5f,.5f),"Start wildlife returning past a peer");
        bool tookBend=false;
        for (int tick=0;tick<6;++tick) {
            field.update(.075f,{});
            for (const auto &m:field.movingObjects()) if (m.spawnId==walker)
                tookBend|=std::hypot(m.waypointX-8.41928f,m.waypointY-20.58784f)<.001f;
        }
        check(tookBend,"A wildlife path includes the original bend before reaching its stationary neighbor");
    }
    {
        swgb::Game field(assets);
        std::string error;
        auto clearing=scenario;
        clearing.nextUnitId=1;
        check(field.initScenario(clearing,&error),error.c_str());
        const auto walker=field.spawnObjectForTesting(0,1249,0,7.5f,32.f-9.44590f);
        const auto peer=field.spawnObjectForTesting(0,1249,0,8.5f,32.f-8.513401f);
        check(peer && field.queueTacticalMoveForTesting(walker,10.5f,24.5f,.5f),
              "Order wildlife past a stationary herd member");
        for (int tick=0;tick<28;++tick) field.update(.075f,{});
        const auto turn=field.objectPosition(walker);
        check(std::hypot(turn[0]-9.269592f,32.f-turn[1]-9.699879f)<.0001f,
              "The animal turns at the tangent on the original movement update");
        for (int tick=0;tick<21;++tick) field.update(.075f,{});
        const auto stopped=field.objectPosition(walker);
        check(std::hypot(stopped[0]-9.961510f,32.f-stopped[1]-8.462738f)<.0001f &&
              field.tacticalMovementStateForTesting(walker)==1,
              "The animal completes its return on the same update as Clone Campaigns");
    }
    for (bool mirror:{false,true}) {
        auto clearing=scenario;
        clearing.nextUnitId=1;
        swgb::Game field(assets);
        std::string error;
        check(field.initScenario(clearing,&error),error.c_str());
        // Original-space positions from the two occupied hulls, reflected as a second control.
        const auto nativeY=[&](float x){return mirror ? 12.f+x : 32.f-x;};
        field.spawnObjectForTesting(0,1249,0,12.521606f,nativeY(11.663572f));
        field.spawnObjectForTesting(0,1249,0,9.517654f,nativeY(10.685797f));
        const auto walker=field.spawnObjectForTesting(0,1249,0,12.611153f,nativeY(10.765263f));
        check(field.queueTacticalMoveForTesting(walker,9.611153f,nativeY(10.765263f),.5f),
              "Order an animal through its origin hull toward an occupied point");
        for (int tick=0;tick<6 && field.tacticalMovementStateForTesting(walker)!=4;++tick)
            field.update(.075f,{});
        bool turned=false;
        for (int tick=0;tick<45 && field.tacticalMovementStateForTesting(walker)==4;++tick) {
            for (const auto &m:field.movingObjects()) if (m.spawnId==walker)
                turned|=std::hypot(m.waypointX-11.521606f,m.waypointY-nativeY(10.662572f))<.001f;
            field.update(.075f,{});
        }
        const auto end=field.objectPosition(walker);
        check(turned && field.tacticalMovementStateForTesting(walker)==1 &&
              std::hypot(end[0]-10.517654f,end[1]-nativeY(11.685797f))<.001f,
              "The animal reaches the occupied footprint's corner and finishes on its corrected waypoint");
    }
    {
        auto clearing=scenario;
        clearing.nextUnitId=1;
        swgb::Game field(assets);
        std::string error;
        check(field.initScenario(clearing,&error),error.c_str());
        field.spawnObjectForTesting(1,562,1,11.f,32.f-11.f);
        const auto animal=field.spawnObjectForTesting(0,1249,0,12.834923f,32.f-10.267628f);
        check(field.queueTacticalMoveForTesting(animal,9.834923f,32.f-8.267628f,.5f),
              "Start a wildlife point order across the processor corner");
        bool tookTangent=false;
        for (int tick=0;tick<6 && !tookTangent;++tick) {
            field.update(.075f,{});
            for (const auto &m:field.movingObjects()) if (m.spawnId==animal)
                tookTangent=std::hypot(32.f-m.waypointY-9.234955f,m.waypointX-12.176697f)<.001f;
        }
        check(tookTangent,"A short wildlife point order rounds the processor on its measured tangent");
    }
    {
        auto clearing=scenario;
        clearing.nextUnitId=1;
        swgb::Game field(assets);
        std::string error;
        check(field.initScenario(clearing,&error),error.c_str());
        field.spawnObjectForTesting(1,562,1,11,32.f-9.f);
        const auto animal=field.spawnObjectForTesting(0,1249,0,10.950451f,32.f-7.652138f);
        check(field.queueTacticalMoveForTesting(animal,13.5f,32.f-9.5f,.5f),"Start wildlife at the processor's edge");
        bool tookTangent=false;
        for (int tick=0;tick<6 && !tookTangent;++tick) {
            field.update(.075f,{});
            for (const auto &m:field.movingObjects()) if (m.spawnId==animal)
                tookTangent=std::hypot(32.f-m.waypointY-7.282379f,m.waypointX-12.244898f)<.001f;
        }
        check(tookTangent,"The animal rounds the building corner on the original tangent");
    }
    {
        auto clearing=scenario;
        clearing.nextUnitId=1;
        swgb::Game field(assets);
        std::string error;
        check(field.initScenario(clearing,&error),error.c_str());
        const auto place=[&](int master,int owner,float x,float y) {
            return field.spawnObjectForTesting(owner,master,owner,y,32.f-x);
        };
        place(562,1,9,11);
        place(1249,0,7.65221f,10.95045f);
        place(1249,0,7.53345f,14.09133f);
        place(1365,0,10.5f,14.5f);
        place(1365,0,9.5f,16.5f);
        const auto walker=place(1249,0,7.52465f,12.84977f);
        check(field.queueTacticalMoveForTesting(walker,16.5f,32.f-11.5f,.5f),"Start the animal between two occupied regions");
        std::array<bool,3> reached{};
        const std::array<std::array<float,2>,3> original{{{8.31778f,12.91447f},{8.5f,13.5f},{11.3f,13.7f}}};
        for(int tick=0;tick<110;++tick) {
            field.update(.075f,{});
            for(const auto &m:field.movingObjects()) if(m.spawnId==walker) {
                for(size_t n=0;n<original.size();++n) if(std::hypot(32.f-m.waypointY-original[n][0],m.waypointX-original[n][1])<.001f)
                    reached[n]=true;
            }
        }
        check(reached[0] && reached[1] && reached[2],"The wildlife route rounds both obstacles through the original region waypoint");
    }
    {
        auto clearing=scenario;
        clearing.nextUnitId=1;
        swgb::Game field(assets);
        std::string error;
        check(field.initScenario(clearing,&error),error.c_str());
        const auto place=[&](int master,int owner,float x,float y) {
            return field.spawnObjectForTesting(owner,master,owner,y,32.f-x);
        };
        check(place(562,1,11.f,9.f) && place(1249,0,10.74726f,10.98253f) &&
              place(1249,0,9.53345f,12.09133f) && place(1365,0,12.5f,12.5f),
              "Place the processing center, two stationary animals and the Eopie");
        const auto walker=place(1249,0,12.52464f,13.84977f);
        check(field.queueTacticalMoveForTesting(walker,10.84977f,32.f-10.52464f,.5f),
              "Order a point move into the occupied tile");
        bool lastLeg=false;
        for (int tick=0;tick<110 && !lastLeg;++tick) {
            field.update(.075f,{});
            for (const auto &m:field.movingObjects()) if (m.spawnId==walker)
                lastLeg=std::abs(m.waypointX-10.84977f)<.001f &&
                        std::abs(32.f-m.waypointY-9.52464f)<.001f;
        }
        check(lastLeg,"A ranged point move follows the entry into the occupied hull after its exterior corners");
    }
    for (bool mirror : {false,true}) {
        auto clearing=scenario;
        clearing.nextUnitId=1;
        swgb::Game field(assets);
        std::string error;
        check(field.initScenario(clearing,&error),error.c_str());
        const auto nativeY=[&](float x){return 32.f-(mirror ? 22.f-x : x);};
        check(field.spawnObjectForTesting(1,562,1,9.f,nativeY(11.f)),"Place a Carbon Processing Center");
        const auto walker=field.spawnObjectForTesting(0,1249,0,10.982526779f,nativeY(10.747261047f));
        const std::array<float,2> goal{7.982526779f,nativeY(9.747261047f)};
        check(walker && field.queueTacticalMoveForTesting(walker,goal[0],goal[1],.5f),
              "Send wildlife past the corner of the processing center");
        bool corner=false,finalLeg=false;
        for (int tick=0;tick<60 && !finalLeg;++tick) {
            field.update(.075f,{});
            for (const auto &m:field.movingObjects()) if (m.spawnId==walker) {
                corner|=m.waypointX==10.5f && m.waypointY==nativeY(9.5f);
                finalLeg|=corner && m.waypointX==goal[0] && m.waypointY==goal[1];
            }
        }
        check(finalLeg,"The local route rounds the building corner and retains the fractional point goal");
        for (int tick=0;tick<23;++tick)
            field.update(.075f,{});
        const auto end=field.objectPosition(walker);
        check(std::abs(end[0]-8.955f)<.002f && std::abs(end[1]-nativeY(9.652f))<.002f,
              "The animal follows the local clearance diagonally until in range");
    }
    {
        swgb::Game field(assets);
        std::string error;
        auto clearing=scenario;
        clearing.nextUnitId=1;
        check(field.initScenario(clearing,&error),error.c_str());
        const auto walker=field.spawnObjectForTesting(0,1249,0,12.5f,18.5f);
        const std::array<std::array<float,2>,4> animals{{{12.5f,10.5f},{14.5f,13.5f},{11.5f,12.5f},{11.5f,13.5f}}};
        for (auto point:animals) field.spawnObjectForTesting(0,1365,0,point[1],32.f-point[0]);
        field.spawnObjectForTesting(0,1249,0,9.5f,21.5f);
        check(field.queueTacticalMoveForTesting(walker,10.5f,19.5f,.5f),"Start wildlife moving to an occupied point");
        bool tookCorner=false;
        for (int tick=0;tick<24;++tick) {
            field.update(.075f,{});
            for (const auto &m:field.movingObjects()) if (m.spawnId==walker)
                tookCorner|=std::hypot(m.waypointX-11.3f,m.waypointY-18.7f)<.001f;
        }
        const auto stop=field.objectPosition(walker);
        check(tookCorner && std::hypot(stop[0]-11.36722f,stop[1]-18.68880f)<.001f,
              "Wildlife stops in range while approaching the reachable corner of an occupied point");
    }
    {
        auto clearing=scenario;
        clearing.map.width=clearing.map.height=40;
        clearing.map.tiles.resize(40*40);
        clearing.nextUnitId=1;
        auto &computer=clearing.players[1];
        computer.aiType=0;
        computer.aiName="idle";
        computer.aiSource="(defrule (true) => (disable-self))";
        swgb::Game field(assets);
        std::string error;
        check(field.initScenario(clearing,&error),error.c_str());
        field.spawnObjectForTesting(1,109,2,10,26);
        const auto herd=field.spawnObjectForTesting(0,833,0,23.5f,9.5f);
        field.spawnObjectForTesting(1,329,2,25.5f,8.5f);
        field.spawnObjectForTesting(0,349,0,14.5f,17.5f);
        bool tookFirstTileTurn=false;
        for (int tick=0;tick<20;++tick) {
            field.update(.075f,{});
            for (const auto &m:field.movingObjects()) if (m.spawnId==herd)
                tookFirstTileTurn|=m.waypointX==15.5f && m.waypointY==17.5f;
        }
        check(field.objectPlayer(herd)==2 && tookFirstTileTurn,
              "A captured herd refines its long first leg even when another region waypoint follows");
    }
    {
        auto clearing=scenario;
        clearing.nextUnitId=1;
        swgb::Game field(assets);
        std::string error;
        check(field.initScenario(clearing,&error),error.c_str());
        const auto walker=field.spawnObjectForTesting(0,1249,0,10.5f,20.5f);
        const auto peer=field.spawnObjectForTesting(0,1249,0,11.69f,19.65f);
        check(field.queueTacticalMoveForTesting(walker,12.5f,18.5f,.5f),"Start a diagonal wildlife route");
        field.update(.075f,{});
        check(field.issuePointMoveForTesting(peer,10.1f,19.65f),"Start the crossing peer's point route");
        field.update(.075f,{});
        check(field.tacticalMovementStateForTesting(walker)==4 &&
              field.restoreMovementRouteForTesting(walker,12.5f,18.5f,{{12.5f,18.5f}}),
              "Restore the diagonal route as the crossing peer starts moving");
        bool firstTurn=false,secondTurn=false;
        for (int tick=0;tick<23;++tick) {
            field.update(.075f,{});
            for (const auto &m:field.movingObjects()) if (m.spawnId==walker) {
                if (tick==1) firstTurn=std::hypot(m.waypointX-10.6225f,m.waypointY-18.65f)<.001f;
                if (tick==22) secondTurn=std::hypot(m.waypointX-11.13319f,m.waypointY-18.28089f)<.001f;
            }
        }
        check(firstTurn && secondTurn,"A single moving blocker changes the bypass with the approach angle");
    }
    {
        auto clearing=scenario;
        clearing.nextUnitId=1;
        swgb::Game field(assets);
        std::string error;
        check(field.initScenario(clearing,&error),error.c_str());
        const auto peer=field.spawnObjectForTesting(0,1249,0,8.8689f,21.f);
        const auto walker=field.spawnObjectForTesting(0,1249,0,6.45f,19.63216f);
        check(field.queueTacticalMoveForTesting(walker,9.5f,20.5f,.5f),"Start wildlife returning home");
        for (int tick=0;tick<10 && field.tacticalMovementStateForTesting(walker)!=4;++tick)
            field.update(.075f,{});
        check(field.restoreMovementRouteForTesting(walker,9.5f,20.5f,{{9.01252f,19.63216f}}) &&
              field.issuePointMoveForTesting(peer,8.8689f,20.24921f),"Move a peer into the already planned route");
        bool tookTileTurn=false;
        for (int tick=0;tick<40;++tick) {
            field.update(.075f,{});
            for (const auto &m:field.movingObjects()) if (m.spawnId==walker)
                tookTileTurn|=m.waypointX==9.5f && m.waypointY==19.5f;
        }
        check(tookTileTurn && field.objectPosition(walker)[0]>8.7f,
              "A recently stopped peer blocks the local goal and the next prediction uses a tile turn");
    }
    for (bool mirrored:{false,true}) {
        auto clearing=scenario;
        clearing.nextUnitId=1;
        swgb::Game field(assets);
        std::string error;
        check(field.initScenario(clearing,&error),error.c_str());
        const float fromX=mirrored ? 7.458794f : 13.541206f;
        const float goalX=mirrored ? 10.458794f : 10.541206f;
        field.spawnObjectForTesting(0,217,0,8.5f,21.5f);
        const auto walker=field.spawnObjectForTesting(0,1249,0,10.819592f,32.f-fromX);
        check(field.queueTacticalMoveForTesting(walker,8.819592f,32.f-goalX,.5f),"Start wildlife moving into forest");
        bool tookCorner=false;
        for (int tick=0;tick<45;++tick) {
            field.update(.075f,{});
            for (const auto &m:field.movingObjects()) if (m.spawnId==walker)
                tookCorner|=m.waypointX==9.5f && m.waypointY==(mirrored ? 22.5f : 20.5f);
        }
        check(tookCorner,"A point inside a tree's footprint resolves to the reachable forest corner");
    }
    {
        swgb::Game field(assets);
        std::string error;
        auto clearing=scenario;
        clearing.nextUnitId=1;
        check(field.initScenario(clearing,&error),error.c_str());
        // The Windows Food Processing Center has no randomized standing facet.
        for (int id:{68,562}) {
            field.seedLegacyRandomForTesting(0x7749u);
            const auto depot=field.spawnFoundationForTesting(1,id,1,id==68 ? 8.f : 20.f,12.f,{});
            check(depot && field.legacyRandomForTesting()==0xc57252a2u &&
                  field.idleRandomFieldsForTesting(depot)==std::array<uint32_t,3>{455,1028,0},
                  "Economic foundations install the three original base-controller draws before a builder moves");
        }
    }
    swgb::ScenarioUnit troop;troop.unitId=329;troop.player=1;troop.spawnId=1;troop.state=2;troop.x=10;troop.y=10;
    scenario.units={troop};scenario.nextUnitId=2;
    swgb::Game game(assets);std::string error;check(game.initScenario(scenario,&error),error.c_str());
    const auto initial=game.idleClockForTesting(1);check(initial[0]==0&&initial[1]>=1125&&initial[1]<=1874,"Imported generic troop starts with original randomized idle threshold");
    uint32_t elapsed=0;bool scanned=false;
    for(int step=0;step<40;++step){
        const auto selected=game.selectedActorOwnerForTesting();game.update(.075f,{});
        if(selected==1){elapsed+=step==1?150:225;if(elapsed>initial[1]){elapsed=0;scanned=true;}}
        const auto clock=game.idleClockForTesting(1);check(clock[0]==elapsed&&clock[1]==initial[1],"Native idle clock follows selected-owner cadence and retains threshold after empty scans");
    }
    check(scanned,"Integration crosses at least one idle scan");
    const auto before=game.idleClockForTesting(1);const auto owner=game.selectedActorOwnerForTesting();game.updatePaused(3,{});
    check(game.idleClockForTesting(1)==before&&game.selectedActorOwnerForTesting()==owner,"Pause freezes actor clock and owner scheduling");
    {
        auto clearing = scenario;
        auto wildlife = troop;
        wildlife.unitId = 1364;
        wildlife.player = 0;
        wildlife.x = wildlife.y = 16.5f;
        clearing.units = {wildlife};
        check(game.initScenario(clearing,&error),error.c_str());
        const auto start = game.objectPosition(wildlife.spawnId);
        for (int step = 0; step < 100 && game.tacticalMovementStateForTesting(wildlife.spawnId) < 0; ++step) {
            game.seedLegacyRandomForTesting(0x1e7b7a26); // Isolate the successful Windows wander draw.
            game.update(.075f,{});
        }
        check(game.tacticalMovementStateForTesting(wildlife.spawnId) == 3 &&
              game.objectPosition(wildlife.spawnId) == start &&
              game.pointMovementDestinationForTesting(wildlife.spawnId) == std::array<float,2>{start[0],start[1]+1.f},
              "Wildlife installs task 610 at its current position on the dispatch frame");
        // Clone Campaigns frames following 4,730 ms. Four displacements bring the footprint into range.
        const int milliseconds[] = {75,75,76,75,75,75};
        const int movingMilliseconds[] = {0,75,151,226,301,301};
        const int actionState[] = {4,4,4,4,1,-1};
        for (int frame = 0; frame < 6; ++frame) {
            game.update(milliseconds[frame]*.001f,{});
            const auto position = game.objectPosition(wildlife.spawnId);
            check(game.tacticalMovementStateForTesting(wildlife.spawnId) == actionState[frame] &&
                  position[0] == start[0] && std::abs(position[1] - start[1] - .00085f*movingMilliseconds[frame]) < .00001f,
                  "Wildlife prepares, walks to footprint range, and retires on the next frame");
        }
        // A three-tile diagonal keeps task 610 walking across a secondary-clock deadline.
        constexpr uint32_t longWanderSeed = 224;
        for (int tick = 0; tick < 100 && game.tacticalMovementStateForTesting(wildlife.spawnId) < 0; ++tick) {
            game.seedLegacyRandomForTesting(longWanderSeed);
            game.update(.075f,{});
        }
        check(game.tacticalMovementStateForTesting(wildlife.spawnId) == 3,"Gaia dispatches the next wildlife move");
        bool renewedWhileWalking = false;
        for (int tick = 0; tick < 30 && !renewedWhileWalking; ++tick) {
            const auto owner = game.selectedActorOwnerForTesting();
            const auto before = game.idleRandomFieldsForTesting(wildlife.spawnId);
            const auto wasWalking = game.tacticalMovementStateForTesting(wildlife.spawnId) == 4;
            game.seedLegacyRandomForTesting(longWanderSeed);
            game.update(.075f,{});
            const auto after = game.idleRandomFieldsForTesting(wildlife.spawnId);
            if (!wasWalking || game.tacticalMovementStateForTesting(wildlife.spawnId) != 4) continue;
            if (after[0] == before[0]) continue;
            uint32_t rng = longWanderSeed;
            check(owner == 0 && after[0]-before[0] >= before[1] &&
                  after[1] == 750 + swgb::genieRandomDraw(rng)%500,
                  "Active wildlife move renews an expired secondary interval on its Gaia turn");
            renewedWhileWalking = true;
        }
        check(renewedWhileWalking,"Wildlife polls its secondary timer during movement before reaching its destination");
    }
    {
        auto clearing=scenario;
        clearing.map.width=clearing.map.height=120;
        clearing.map.tiles.assign(120*120,scenario.map.tiles.front());
        clearing.units.clear();
        check(game.initScenario(clearing,&error,2,474),error.c_str());
        const auto animal=game.spawnObjectForTesting(0,1249,0,84.5318527f,120.f-31.6082783f);
        check(game.queueTacticalMoveForTesting(animal,81.5318527f,120.f-33.6082783f,.5f),
              "Start a diagonal wildlife movement across open ground");
        for (int i=0;i<4 && game.tacticalMovementStateForTesting(animal)!=4;++i)
            game.update(.075f,{});
        for (int step=0;step<36;++step)
            game.update(step==1 || step==15 ? .076f : .075f,{});
        auto position=game.physicalPositionForTesting(animal);
        check(game.tacticalMovementStateForTesting(animal)==4 &&
              std::abs(position[0]-32.9571800f)<.00002f && std::abs(position[1]-82.5085831f)<.00002f,
              "The animal remains outside point spacing after its penultimate diagonal step");
        game.update(.075f,{});
        position=game.physicalPositionForTesting(animal);
        check(game.tacticalMovementStateForTesting(animal)==1 &&
              std::abs(position[0]-32.9946213f)<.00002f && std::abs(position[1]-82.4524231f)<.00002f,
              "The final physical step crosses point spacing before the animal stands");
    }
    for (const float travel : {4.f,4.1f}) {
        auto wildlife=troop;
        wildlife.unitId=1249;wildlife.player=0;wildlife.spawnId=20;wildlife.x=14.5f;wildlife.y=16.5f;
        auto clearing=scenario;clearing.units={wildlife};clearing.nextUnitId=21;
        check(game.initScenario(clearing,&error,2,474),error.c_str());
        const auto start=game.objectPosition(wildlife.spawnId);
        check(game.queueTacticalMoveForTesting(wildlife.spawnId,start[0]+travel,start[1],.5f),"Start wildlife task 610");
        for (int i=0;i<80 && game.tacticalMovementStateForTesting(wildlife.spawnId)!=1;++i)
            game.update(.075f,{});
        const auto before=game.idleClockForTesting(wildlife.spawnId);
        const bool gaiaTurn=game.selectedActorOwnerForTesting()==0;
        check(game.tacticalMovementStateForTesting(wildlife.spawnId)==1 && before[0]>before[1] && gaiaTurn==(travel>4.f),
              "The two routes end with an overdue timer on different owners' turns");
        game.update(.075f,{});
        const auto after=game.idleClockForTesting(wildlife.spawnId);
        check(game.tacticalMovementStateForTesting(wildlife.spawnId)==-1 && after[0]==(gaiaTurn ? 0u : before[0]),
              "Action retirement clears task 610 before Gaia polls its expired primary timer");
    }
    {
        auto clearing=scenario;
        clearing.map.width=clearing.map.height=64;
        clearing.map.tiles.resize(64*64);
        clearing.units.clear();
        clearing.nextUnitId=1;
        swgb::Game field(assets);
        check(field.initScenario(clearing,&error),"Initialize the wildlife crossing beside a depot");
        field.spawnObjectForTesting(1,562,1,27.f,23.f);
        const auto walker=field.spawnObjectForTesting(0,1249,0,26.8041973f,64.f-38.6679688f);
        check(field.queueTacticalMoveForTesting(walker,29.5f,22.5f,.5f),"Walk around the depot");
        for (int i=0;i<6 && field.tacticalMovementStateForTesting(walker)!=4;++i)
            field.update(.075f,{});
        const auto peer=field.spawnObjectForTesting(0,1249,0,29.1337337f,64.f-39.15602f);
        check(field.queueTacticalMoveForTesting(peer,29.1337337f,64.f-40.55f,.5f),"Stop beside the incoming leg");
        for (int tick=1;tick<=92;++tick) {
            const bool longStep=tick==26 || tick==27 || tick==51 || tick==55 || tick==59;
            field.update(longStep ? .076f : .075f,{});
            const auto pos=field.physicalPositionForTesting(walker);
            const auto q=field.physicalPositionForTesting(peer);
            // Original 4a47b0 follows the admitted step before turning west.
            if (tick==22) {
                check(std::hypot(q[0]-39.56102f,q[1]-29.133734f)<.001f,
                      "The second animal has stopped beside the depot");
                check(std::hypot(pos[0]-39.334095f,pos[1]-28.131403f)<.001f,
                      "Wildlife keeps the clear step just outside a newly stopped peer");
            }
            if (tick==23)
                check(std::hypot(pos[0]-39.266594f,pos[1]-28.131519f)<.001f,
                      "The next prediction turns around the stopped animal without waiting");
            if (tick==92)
                check(field.tacticalMovementStateForTesting(walker)==1 &&
                      std::hypot(pos[0]-40.518551f,pos[1]-30.133734f)<.001f,
                      "The animal reaches the far side of the depot on the original update");
        }
    }
    {
        auto clearing=scenario;
        clearing.units.clear();
        clearing.nextUnitId=1;
        swgb::Game field(assets);
        std::string error;
        check(field.initScenario(clearing,&error),"Initialize the crossing wildlife fixture");
        using Point=std::array<float,2>;
        const auto place=[](float x,float y){return Point{y-20.f,64.f-x};};
        const auto start=place(40.8655243f,29.7254276f),waiting=place(39.7292709f,29.7350998f);
        const auto walker=field.spawnObjectForTesting(0,1249,0,start[0],start[1]);
        const auto crossing=field.spawnObjectForTesting(0,1249,0,waiting[0],waiting[1]);
        const auto turn=place(40.51370f,30.91168f),end=place(38.2120476f,30.5571365f);
        const auto goal=place(41.7292709f,28.7350998f);
        field.queueTacticalMoveForTesting(walker,end[0],end[1],.5f);
        for(int tick=0;tick<6 && field.tacticalMovementStateForTesting(walker)!=4;++tick)
            field.update(.075f,{});
        field.restoreMovementRouteForTesting(walker,end[0],end[1],{turn,end});
        field.queueTacticalMoveForTesting(crossing,goal[0],goal[1],.5f);
        const auto near=[&](uint32_t actor,Point reference){
            auto pos=field.objectPosition(actor);
            return std::hypot(pos[0]-reference[0],pos[1]-reference[1])<.001f;
        };
        for(int tick=0;tick<=17;++tick) {
            field.update(.075f,{});
            if(tick==2) check(near(crossing,place(39.7896461f,29.7049122f)),"A clear first step passes the moving peer");
            if(tick==3) check(near(walker,place(40.7887497f,29.9842815f)),"The first walker integrates its previously admitted step");
            if(tick>=3 && tick<=9) check(near(crossing,place(39.8129234f,29.6415520f)),"Wildlife yields for the original crossing interval");
            if(tick==10) check(near(crossing,place(39.873943f,29.612690f)),"A clear direct sweep resumes movement after yielding");
            if(tick>=11) check(near(crossing,place(39.9349518f,29.5838070f)),"The next predicted crossing yields again");
        }
    }
    for (bool clearDuringRetry : {false,true}) {
        auto clearing=scenario;
        clearing.nextUnitId=1;
        swgb::Game field(assets);
        std::string error;
        check(field.initScenario(clearing,&error),error.c_str());
        const auto walker=field.spawnObjectForTesting(0,1249,0,11.552582f,21.22847f);
        const auto peer=field.spawnObjectForTesting(0,1249,1,12.706108f,20.074425f);
        const auto start=field.objectPosition(walker);
        check(field.queueTacticalMoveForTesting(walker,start[0]+1.f,start[1]-1.f,.5f),
              "Request a point covered by a stopped animal");
        for (int tick=0;tick<6 && field.tacticalMovementStateForTesting(walker)!=4;++tick)
            field.update(.075f,{});
        for (int tick=1;tick<=36;++tick) {
            if (tick==9 && clearDuringRetry)
                check(field.moveObjectForTesting(peer,17.f,17.f),"Free the requested point between retries");
            field.update(.075f,{});
            if (!clearDuringRetry || tick<12)
                check(field.objectPosition(walker)==start,"A failed local solve holds the original position");
            if (!clearDuringRetry && tick<36)
                check(field.tacticalMovementStateForTesting(walker)==4 && field.objectGraphicForTesting(walker)==21,
                      "The waiting point action retains its walking graphic between searches");
            if (clearDuringRetry && field.objectPosition(walker)!=start) break;
        }
        if (clearDuringRetry)
            check(field.objectPosition(walker)!=start,"The next search resumes movement after the obstruction clears");
        else
            check(field.tacticalMovementStateForTesting(walker)==13 && field.objectGraphicForTesting(walker)==17,
                  "The tenth unsuccessful search fails the action and restores the standing graphic");
    }
    for (bool blockerFirst : {true,false}) {
        auto blocker = troop;
        blocker.unitId = 1249;
        blocker.player = 0;
        blocker.spawnId = blockerFirst ? 20 : 21;
        blocker.x = 14.5f;
        blocker.y = 16.5f;
        auto mover = blocker;
        mover.spawnId = blockerFirst ? 21 : 20;
        mover.x += 1.f;
        auto clearing = scenario;
        clearing.units = {blocker,mover};
        clearing.nextUnitId = 22;
        check(game.initScenario(clearing,&error),error.c_str());
        const auto parked = game.objectPosition(blocker.spawnId);
        const auto start = game.objectPosition(mover.spawnId);
        const auto initialTimer = game.idleRandomFieldsForTesting(blocker.spawnId);
        check(game.queueTacticalMoveForTesting(mover.spawnId,start[0]-2.f,start[1]+3.f,.5f),
              "Send Gaia wildlife across an idle neighbor's footprint");
        // Original 4aa650, translated from (41.5,29.5) past its stationary peer toward (38.5,27.5).
        const std::array<float,2> bend{start[0]-1.1766968f,start[1]+.215535f};
        for (int i=0;i<4 && game.tacticalMovementStateForTesting(mover.spawnId)!=4;++i)
            game.update(.075f,{});
        check(game.objectPosition(mover.spawnId)==start && game.tacticalMovementStateForTesting(mover.spawnId)==4,
              "The prepared movement starts at rest");
        bool reachedBend=false;
        for (int timeMs=7209;timeMs<10662;) {
            const int dt=(timeMs==8184 || timeMs==10135 || timeMs==10511) ? 76 : 75;
            game.update(dt*.001f,{});
            timeMs+=dt;
            const auto position=game.objectPosition(mover.spawnId);
            if (!reachedBend) check(game.objectPosition(blocker.spawnId)==parked,"Wildlife contact leaves the idle neighbor in place");
            reachedBend |= std::hypot(position[0]-bend[0],position[1]-bend[1])<.0001f;
            check(game.tacticalMovementStateForTesting(mover.spawnId)==(timeMs==10662 ? 1 : 4),
                  "The detour stays active until the original arrival update");
            if (timeMs==10361 || timeMs==10662) {
                // Displacements measured in the translated original-executable control.
                const auto offset=timeMs==10361 ? std::array<float,2>{-1.636301f,1.769913f}
                                                : std::array<float,2>{-1.713089f,2.029703f};
                check(std::hypot(position[0]-start[0]-offset[0],position[1]-start[1]-offset[1])<.00015f,
                      "Walking and arrival positions follow the original movement trace");
            }
        }
        check(reachedBend,"Both object orders reach the original perpendicular waypoint before turning");
        check(game.objectPosition(mover.spawnId)!=start &&
              game.idleRandomFieldsForTesting(blocker.spawnId)[0]!=initialTimer[0],
              "The moving animal keeps its order and the stationary neighbor renews its actor timer");
        if (blockerFirst) {
            check(game.initScenario(clearing,&error),error.c_str());
            check(game.queueTacticalMoveForTesting(mover.spawnId,start[0]-2.f,start[1]+3.f,.5f),
                  "Prepare the same wildlife route before another animal enters it");
            for (int i=0;i<4 && game.tacticalMovementStateForTesting(mover.spawnId)!=4;++i)
                game.update(.075f,{});
            const auto third=game.spawnObjectForTesting(0,1249,0,bend[0],bend[1]);
            check(third && game.tacticalMovementStateForTesting(mover.spawnId)==4,"Place a third animal on the installed route");
            for (int i=0;i<18;++i) {
                game.update(.075f,{});
                const auto moving=game.objectPosition(mover.spawnId), other=game.objectPosition(third);
                check(std::hypot(moving[0]-other[0],moving[1]-other[1])>=1.f,
                      "A wildlife bypass keeps collision checks against other animals");
            }
        }
    }
    {
        auto actor=troop; actor.player=0; actor.unitId=1249; actor.spawnId=2;
        actor.x=9.357704f; actor.y=12.544334f;
        auto blocker=actor; blocker.spawnId=1; blocker.x=8.042297f; blocker.y=12.020098f;
        auto clearing=scenario; clearing.units={blocker,actor}; clearing.nextUnitId=3;
        check(game.initScenario(clearing,&error),error.c_str());
        const auto start=game.objectPosition(2);
        check(game.queueTacticalMoveForTesting(2,start[0]-1.f,start[1]+2.f,.5f),
              "Request the point beside a stationary animal");
        for (int step=0;step<4 && game.tacticalMovementStateForTesting(2)!=4;++step)
            game.update(.075f,{});
        game.update(.075f,{});
        const auto first=game.objectPosition(2);
        check(std::hypot(32.f-first[1]-9.366817f,first[0]-12.477453f)<.001f,
              "Rejected local path enters the tile route through the open neighbor");
        for (int step=0;step<45 && game.tacticalMovementStateForTesting(2)==4;++step)
            game.update(.075f,{});
        const auto arrived=game.objectPosition(2);
        check(game.tacticalMovementStateForTesting(2)==1 && game.objectGraphicForTesting(2)==17 &&
              std::hypot(32.f-arrived[1]-8.352482f,arrived[0]-11.5f)<.001f,
              "Animal reaches standing range on the original final tile leg");
    }
    // 5b2a10 renews the predator timer before its worker-first target search.
    for (bool hasWorker:{false,true}) {
        auto predator=troop;predator.unitId=1129;predator.spawnId=2;predator.player=0;
        auto worker=troop;worker.unitId=83;worker.x=predator.x+2;
        auto contest=scenario;contest.units={predator};
        if (hasWorker) contest.units.push_back(worker);
        check(game.initScenario(contest,&error),error.c_str());
        const auto initial=game.idleClockForTesting(2);
        check(initial[1]>=4500 && initial[1]<7500,"Predator starts with its 6000 ms base interval");
        bool dispatched=false;
        for (int step=0;step<110 && !dispatched;++step) {
            const auto before=game.idleClockForTesting(2);
            game.update(.075f,{});
            dispatched=before[0]>0 && game.idleClockForTesting(2)[0]==0;
            if (!dispatched) check(game.attackTargetForTesting(2)==0,"Predator waits for its selected-owner deadline");
        }
        const auto renewed=game.idleClockForTesting(2);
        check(dispatched && renewed[1]>=4500 && renewed[1]<7500 &&
              game.attackTargetForTesting(2)==(hasWorker?1u:0u),
              "Predator renews its idle timer and acquires an eligible worker on expiry");
    }
    // 40875b sends the predator a moving-target notification on the first
    // update where either target coordinate differs by more than half a tile.
    for (int prey : {550,83}) for (int offset:{0,1}) {
        auto predator=troop; predator.unitId=1251; predator.spawnId=2; predator.player=0;
        predator.x=10.5f; predator.y=10.5f;
        auto target=predator; target.unitId=prey; target.spawnId=1; target.player=1; target.x+=2.f;
        auto contest=scenario; contest.units={predator,target}; contest.nextUnitId=3;
        check(game.initScenario(contest,&error),error.c_str());
        const auto start=game.objectPosition(2);
        for (int step=0;step<110 && !game.attackTargetForTesting(2);++step) game.update(.075f,{});
        check(game.attackTargetForTesting(2)==1 && game.objectTaskReferencesForTesting(1)==2 &&
              game.objectPosition(2)==start && game.objectGraphicForTesting(2)==89,
              "Predator acquisition retains prey for both actions before moving");
        game.update(.075f,{});
        check(game.objectPosition(2)==start && game.objectGraphicForTesting(2)==93,
              "Predator movement child installs its route to the prey on the next update");
        for (int i=0;i<offset;++i) game.update(.075f,{});
        const auto origin=game.objectPosition(1);
        game.groupMoveForTesting({1},origin[0]+5.f,origin[1]+3.f);
        for (int step=0;step<16 && game.objectPosition(1)[0]-origin[0]<=.5f;++step)
            game.update(.075f,{});
        check(game.objectPosition(1)[0]-origin[0]>.5f && game.attackTargetForTesting(2)==1,
              "Pursuit keeps its target through the last update below the movement threshold");
        // A non-selected owner can refresh the route before the queued 508 is delivered.
        for (int step=0;step<3;++step) {
            const bool gaiaTurn=game.selectedActorOwnerForTesting()==0;
            const auto before=game.objectPosition(2);
            game.update(.075f,{});
            const bool released=game.attackTargetForTesting(2)==0;
            check(before!=game.objectPosition(2) && released==(gaiaTurn && prey==550),
                  "The predator follows its child until Gaia processes the moving-prey notification");
            if (gaiaTurn) break;
        }
        if (prey==550) {
            const auto stopped=game.objectPosition(2);
            game.update(.075f,{});
            check(game.objectPosition(2)==stopped && game.objectTaskReferencesForTesting(1)==0 &&
                  game.objectGraphicForTesting(2)==89,"Abandoned prey releases both references and restores standing art");
        } else {
            bool polledWhileMoving=false;
            for (int step=0;step<60 && !polledWhileMoving;++step) {
                const auto before=game.idleRandomFieldsForTesting(2)[0];
                const bool pursuing=game.objectGraphicForTesting(2)==93 && game.attackTargetForTesting(2)==1;
                game.update(.075f,{});
                polledWhileMoving=pursuing && game.objectGraphicForTesting(2)==93 &&
                    game.idleRandomFieldsForTesting(2)[0]!=before;
            }
            check(polledWhileMoving,"The predator's actor timer renews while its pursuit child is walking");
        }
    }
    for(int prototype:{349,217,66,102,285,833,1365,1129,1249,83,293,550,109}) {
        auto wooded=scenario;
        auto tree=troop;tree.unitId=prototype;tree.player=(prototype==83 || prototype==293 || prototype==550 || prototype==109)?1:0;tree.spawnId=2;
        wooded.units.insert(wooded.units.begin(),tree);wooded.nextUnitId=3;
        check(game.initScenario(wooded,&error,2,1),error.c_str());
        uint32_t rng=swgb::genieNormalSessionComputerConstructorState(1);
        swgb::geniePlayerConstructorRandom(rng); // remaining scenario owner
        swgb::genieRandomDraw(rng); // after player creation
        // Original owner factory entry/exit traces, including graphics and AI controller construction.
        int draws=3;
        switch(prototype) {
        case 349: draws=1;break;
        case 285: draws=6;break;
        case 83: case 293: case 833: case 1249: draws=7;break;
        case 550: case 1365: case 1129: draws=8;break;
        case 109: draws=4;break;
        }
        for(int i=0;i<draws;++i)swgb::genieRandomDraw(rng);
        if (prototype==285) {
            const uint32_t threshold = 3750 + ((rng>>16)&32767) % 2500;
            check(game.idleClockForTesting(2)==std::array<uint32_t,2>{0,threshold},
                  "Imported holocron retains the 5000 ms controller's fourth draw");
        }
        if(prototype==109) {
            const uint32_t threshold=750+((rng>>16)&32767)%500;
            check(game.idleClockForTesting(2)==std::array<uint32_t,2>{0,threshold},
                  "Imported Command Center retains its own constructor scan interval");
            rng=swgb::genieRandomDraw(rng);
        }
        const auto &master=assets.dat().civs[1].units[329];
        const auto *graphic=assets.dat().graphic(master.standingGraphic[0]);
        check(graphic!=nullptr,"Mounted trooper graphic exists");
        swgb::genieScenarioGraphicConstructorRandom(rng,graphic->sequenceType,graphic->angleCount);
        swgb::GenieTroopIdleClock expected;expected.initialize(rng);
        check(game.idleClockForTesting(1)==std::array<uint32_t,2>{0,expected.threshold},
              "Imported object consumes its factory draws before the next troop constructor");
    }
    {
        auto opening=scenario;
        auto relic=troop;relic.player=0;relic.unitId=285;relic.spawnId=2;
        auto herd=relic;herd.unitId=833;herd.spawnId=3;
        opening.units={relic,herd,troop};opening.nextUnitId=4;
        check(game.initScenario(opening,&error),error.c_str());
        uint32_t state=*game.worldCheckpointForTesting();
        state=swgb::genieRandomDraw(state); // Gaia's first relic search.
        if(game.idleRandomFieldsForTesting(3)[0]>0)swgb::genieRandomDraw(state);
        for(int i=0;i<3;++i)state=swgb::genieRandomDraw(state); // Two owners and the auxiliary pass.
        const auto checkpoint=swgb::genieRandomDraw(state);
        game.update(0,{});
        check(game.worldCheckpointForTesting()==checkpoint,
              "Gaia runs its first timer callbacks while the herd action installs");

        check(game.initScenario(opening, &error, 2, 474), error.c_str());
        game.update(.075f, {});
        const auto inherited = game.idleClockForTesting(herd.spawnId);
        check(game.objectPlayer(herd.spawnId) == 0 && inherited[0] == 75,
              "Installing a Bantha’s default action leaves the animal with Gaia for the first turn");
        game.update(.075f, {});
        check(game.objectPlayer(herd.spawnId) == 1 &&
              game.idleClockForTesting(herd.spawnId) == std::array<uint32_t,2>{225,inherited[1]},
              "New owner adds its accumulated 150 ms without reconstructing the Bantha's timer");
        check(game.issuePointMoveForTesting(herd.spawnId, 27.f, 27.f), "Captured herd accepts a long move order");
        for (int step = 0; step < 51; ++step) game.update(.075f, {});
        check(game.idleClockForTesting(herd.spawnId)[0] > inherited[1],
              "A moving, explicitly ordered herd accumulates time past its idle lookup deadline");

        auto otherHerd = herd;
        otherHerd.spawnId = 4;
        otherHerd.x += 8;
        opening.units = {herd, otherHerd};
        opening.nextUnitId = 5;
        check(game.initScenario(opening, &error, 2, 474), error.c_str());
        std::array<swgb::GenieTroopIdleClock, 2> clocks{};
        for (size_t i = 0; i < clocks.size(); ++i) {
            auto &clock = clocks[i];
            const auto [offset, secondary, interval] = game.idleRandomFieldsForTesting(herd.spawnId + i);
            clock.initialOffset = offset;
            clock.secondaryThreshold = secondary;
            clock.threshold = interval;
            check(interval >= 2250 && interval < 3750, "Gaia livestock retains the 3000 ms base timer");
        }
        bool independentLookup = false;
        for (int step = 0; step < 55; ++step) {
            state = *game.worldCheckpointForTesting();
            int lookups = 0;
            if (step % 3 == 0) {
                for (auto &clock : clocks) {
                    clock.updateSecondary((step + 1) * 75, state);
                    clock.elapsed += step == 0 ? 75 : 225;
                    if (clock.elapsed > clock.threshold) {
                        clock.elapsed = 0;
                        state = swgb::genieRandomDraw(state);
                        ++lookups;
                    }
                }
            }
            independentLookup |= lookups == 1;
            for (int wrap = 0; wrap < 3; ++wrap) state = swgb::genieRandomDraw(state);
            const auto world = swgb::genieRandomDraw(state);
            game.update(.075f, {});
            check(game.worldCheckpointForTesting() == world && game.legacyRandomForTesting() == state,
                  "Each Gaia Bantha polls its secondary timer before its own idle lookup");
        }
        check(independentLookup, "One Gaia Bantha can search while its sibling stays idle");

        auto otherRelic = relic;
        otherRelic.spawnId = 4;
        otherRelic.x += 8;
        opening.units = {relic,otherRelic};
        check(game.initScenario(opening, &error), error.c_str());
        const std::array<uint32_t,2> intervals = {game.idleClockForTesting(relic.spawnId)[1],
                                                  game.idleClockForTesting(otherRelic.spawnId)[1]};
        std::array<uint32_t,2> relicElapsed{}, expirations{};
        bool singleExpiration = false;
        for (int step = 0; step < 180; ++step) {
            state = *game.worldCheckpointForTesting();
            if (step % 3 == 0) {
                unsigned due = 0;
                for (size_t i = 0; i < intervals.size(); ++i) {
                    state = swgb::genieRandomDraw(state); // Each holocron always polls on its Gaia turn.
                    relicElapsed[i] += step ? 225 : 75;
                    if (relicElapsed[i] > intervals[i]) {
                        relicElapsed[i] = 0;
                        ++expirations[i];
                        ++due;
                        state = swgb::genieRandomDraw(state);
                    }
                }
                singleExpiration |= due == 1;
            }
            for (int wrap = 0; wrap < 3; ++wrap) state = swgb::genieRandomDraw(state);
            const auto world = swgb::genieRandomDraw(state);
            game.update(.075f, {});
            check(game.worldCheckpointForTesting() == world && game.legacyRandomForTesting() == state &&
                  game.idleClockForTesting(relic.spawnId)[0] == relicElapsed[0] &&
                  game.idleClockForTesting(otherRelic.spawnId)[0] == relicElapsed[1],
                  "Each holocron repeats its normal search and makes a second search only on its own deadline");
        }
        check(singleExpiration && expirations[0] >= 2 && expirations[1] >= 2,
              "One holocron can expire independently while both retain their intervals across cycles");

        auto nearbyScout=troop;
        nearbyScout.unitId=550;
        nearbyScout.x=relic.x+6;
        auto rival=nearbyScout;
        rival.spawnId=5;
        rival.x=relic.x+1;
        for (int otherOwner : {-1,0,1,2}) {
            opening.units={relic,nearbyScout};
            if (otherOwner>=0) {
                rival.player=otherOwner;
                opening.units.push_back(rival);
            }
            opening.nextUnitId=6;
            check(game.initScenario(opening,&error),error.c_str());
            for (int tick=0;tick<4;++tick) game.update(.075f,{});
            const bool soleOwner=otherOwner<0 || otherOwner==1;
            check(game.objectPlayer(relic.spawnId)==0 &&
                  game.idleClockForTesting(relic.spawnId)[0]==(soleOwner?0u:300u),
                  "A holocron resets its clock for the sole owner despite a missing recipient master, "
                  "and keeps time when contested or when a neutral scout is closer");
        }

        nearbyScout.x=relic.x+8;
        auto lookout=relic;
        lookout.spawnId=5;
        lookout.x=relic.x+11;
        for (bool extraSight : {false,true}) {
            opening.units={relic,nearbyScout};
            if (extraSight) opening.units.push_back(lookout);
            check(game.initScenario(opening,&error),error.c_str());
            game.update(.075f,{});
            check(game.idleClockForTesting(relic.spawnId)[0]==(extraSight?0u:75u),
                  "The eighth tile is within capture range only while a Gaia sight source reveals the scout");
        }

        auto center = troop;
        center.unitId = 109;
        opening.units = {center};
        check(game.initScenario(opening, &error, 2, 474), error.c_str());
        const auto interval = game.idleClockForTesting(center.spawnId)[1];
        check(interval >= 750 && interval < 1250, "Command Center uses the original one-second base interval");
        auto secondary = game.idleRandomFieldsForTesting(center.spawnId);
        uint32_t elapsed = 0;
        for (int step = 0; step < 40; ++step) {
            state = *game.worldCheckpointForTesting();
            if (step % 3 == 1) {
                const auto now = uint32_t(step + 1) * 75;
                if (now - secondary[0] >= secondary[1]) {
                    secondary[0] = now;
                    secondary[1] = 750 + swgb::genieRandomDraw(state) % 500;
                }
                elapsed += step == 1 ? 150 : 225;
                if (elapsed > interval) {
                    elapsed = 0;
                    state = swgb::genieRandomDraw(state);
                }
            }
            for (int wrap = 0; wrap < 3; ++wrap) state = swgb::genieRandomDraw(state);
            const auto world = swgb::genieRandomDraw(state);
            game.update(.075f, {});
            check(game.idleRandomFieldsForTesting(center.spawnId) == secondary &&
                  game.worldCheckpointForTesting() == world && game.legacyRandomForTesting() == state,
                  "The human Command Center polls its secondary timer before its scheduled target lookup");
        }

        auto scout = troop;
        scout.unitId = 550;
        opening.units = {scout};
        check(game.initScenario(opening, &error, 2, 474), error.c_str());
        check(game.issueExploreForTesting(scout.spawnId,26.f,26.f), "Scout accepts a distant exploration order");
        bool renewedWhileMoving = false;
        for (uint32_t step = 1; step <= 30 && !renewedWhileMoving; ++step) {
            const auto before = game.idleRandomFieldsForTesting(scout.spawnId);
            const auto pos = game.objectPosition(scout.spawnId);
            game.update(.075f, {});
            if (game.objectPosition(scout.spawnId) != pos &&
                game.explorationChildStatusForTesting(scout.spawnId) == int(swgb::GenieMovementStatus::Active) &&
                step * 75 >= before[0] + before[1] &&
                game.idleRandomFieldsForTesting(scout.spawnId)[0] == step * 75)
                renewedWhileMoving = true;
        }
        check(renewedWhileMoving, "The exploration movement child keeps the actor secondary timer running");

        check(game.initScenario(opening, &error, 2, 474), error.c_str());
        const auto scoutStart = game.objectPosition(scout.spawnId);
        check(game.issueExploreForTesting(scout.spawnId,scoutStart[0]+2.f,scoutStart[1]),
              "Scout accepts a reachable exploration waypoint");
        bool completedExplore = false, retiredExplore = false;
        for (uint32_t step = 1; step <= 30 && !retiredExplore; ++step) {
            state = *game.worldCheckpointForTesting();
            const auto secondary = game.idleRandomFieldsForTesting(scout.spawnId);
            if (game.selectedActorOwnerForTesting() == 1 && step*75-secondary[0] >= secondary[1])
                swgb::genieRandomDraw(state);
            game.update(.075f, {});
            retiredExplore = completedExplore && game.explorationChildStatusForTesting(scout.spawnId) == -1;
            completedExplore |= game.explorationChildStatusForTesting(scout.spawnId) == int(swgb::GenieMovementStatus::Completed);
            if (retiredExplore) {
                // Windows scout 1963 installs UNIT-MBIKE (6500) with 423747 and 423c68 at arrival.
                swgb::genieRandomDraw(state);
                swgb::genieRandomDraw(state);
            }
            for (int wrap = 0; wrap < 3; ++wrap) state = swgb::genieRandomDraw(state);
            const auto world = swgb::genieRandomDraw(state);
            check(game.worldCheckpointForTesting() == world && game.legacyRandomForTesting() == state,
                  "Scout initializes its standing graphic only on the move-to-idle transition");
        }
        check(retiredExplore, "Scout finished its movement child and its parent restored the standing sprite");

        opening.units = {herd};
        check(game.initScenario(opening, &error), error.c_str());
        bool deferred = false, refreshed = false;
        for (uint32_t step = 1; step <= 80; ++step) {
            const auto before = game.idleRandomFieldsForTesting(herd.spawnId);
            const bool gaiaTurn = game.selectedActorOwnerForTesting() == 0;
            game.update(.075f, {});
            const auto after = game.idleRandomFieldsForTesting(herd.spawnId);
            if (!gaiaTurn) {
                check(before == after, "Other owners leave an expired Gaia animal timer pending");
                deferred |= step * 75 - before[0] >= before[1];
            } else if (before != after) {
                refreshed = true;
            }
        }
        check(deferred && refreshed, "The animal timer crosses a deadline and refreshes on a Gaia turn");
    }
    {
        auto opening = scenario;
        auto &computer = opening.players[1];
        computer.aiType = 0;
        computer.aiName = "idle-worker";
        computer.aiSource = "(defrule (true) => (disable-self))";
        auto worker = troop;
        worker.player = 2;
        for (int prototype : {83, 293}) {
            worker.unitId = prototype;
            opening.units = {worker};
            check(game.initScenario(opening, &error, 2, 474), error.c_str());
            const auto initial = game.idleRandomFieldsForTesting(worker.spawnId);
            check(game.aiRuleCountForTesting(2) == 1 && initial[1] >= 750 && initial[1] < 1250,
                  "Computer worker has an initialized secondary timer");
            for (int step = 0; step < 30; ++step) game.update(.075f, {});
            check(game.idleRandomFieldsForTesting(worker.spawnId) == initial,
                  "Idle worker controller preserves its secondary timer beyond the deadline");
        }
        auto center = worker;
        center.unitId = 109;
        opening.units = {center};
        check(game.initScenario(opening, &error, 2, 474), error.c_str());
        const auto [offset, secondary, primary] = game.idleRandomFieldsForTesting(center.spawnId);
        swgb::GenieTroopIdleClock clock;
        clock.initialOffset = offset;
        clock.secondaryThreshold = secondary;
        clock.threshold = primary;
        bool coincided = false;
        for (uint32_t step = 1; step <= 600 && !coincided; ++step) {
            auto state = *game.worldCheckpointForTesting();
            state = swgb::genieRandomDraw(state); // P1
            if (game.selectedActorOwnerForTesting() == 2) {
                clock.updateSecondary(step*75, state);
                const bool lookup = clock.advance(225, true);
                if (lookup) state = swgb::genieRandomDraw(state);
                coincided = lookup && clock.sightElapsed+225 > clock.sightInterval;
                clock.updateSight(225, state);
            }
            state = swgb::genieRandomDraw(state); // P2
            state = swgb::genieRandomDraw(state); // Auxiliary pass
            const auto world = swgb::genieRandomDraw(state);
            game.update(.075f, {});
            check(game.worldCheckpointForTesting() == world && game.legacyRandomForTesting() == state,
                  "Computer Command Center checks its target before reporting sight on the same owner turn");
        }
        check(coincided, "The Command Center test crosses both acquisition and sight deadlines together");
        for (const int civilization : {1, 7}) {
            for (const bool human : {false, true}) for (const uint32_t step : {75u, 80u}) {
                const float dt = float(step) / 1000.f;
                const uint32_t period = 3 * step;
                computer.human = human;
                computer.civilization = civilization;
                opening.civilizations[1] = civilization;
                check(game.initScenario(opening, &error, 2, 474), error.c_str());
                uint32_t t = 0;
                const auto startupClock = game.idleRandomFieldsForTesting(center.spawnId);
                do {
                    game.update(dt, {});
                    t += step;
                } while (t < 2400 && game.idleRandomFieldsForTesting(center.spawnId) == startupClock);
                const auto initial = game.idleRandomFieldsForTesting(center.spawnId);
                check(initial[0] == t, "The idle Command Center refreshes before the attack begins");
                const uint32_t firstEligible = t + ((initial[1] + period - 1) / period) * period;
                while (t + 2 * step < firstEligible) {
                    game.update(dt, {});
                    t += step;
                }
                const auto scout = game.spawnObjectForTesting(1, 550, 1, center.y + 4.f, float(opening.map.height) - center.x);
                check(scout, "Spawn a Scout in the Command Center firing range");
                game.setDiplomacyForTesting(2, 1, 3);
                game.setAttackModeForTesting(scout, 3);
                check(game.issueAttackForTesting(center.spawnId, scout), "Order a standing volley at the Scout");
                uint32_t firstRefresh = 0;
                for (const uint32_t stop = t + 2400; t < stop;) {
                    t += step;
                    const bool centerTurn = game.selectedActorOwnerForTesting() == 2;
                    auto state = *game.worldCheckpointForTesting();
                    state = swgb::genieRandomDraw(state); // P1
                    game.update(dt, {});
                    check(game.attackTargetForTesting(center.spawnId) == scout, "The volley keeps its target while the timer runs");
                    if (!centerTurn || t - initial[0] < initial[1]) {
                        check(game.idleRandomFieldsForTesting(center.spawnId) == initial,
                              "A building volley timer waits for its deadline on its owner turn");
                        continue;
                    }
                    // Only the 2400 ms deadline coincides with the standing sprite midpoint.
                    // On the other visits the shot is pending and the timer takes the first draw.
                    const bool released = !game.attackShotPendingForTesting(center.spawnId);
                    check(released == (firstEligible == 2400), "The timer fixture covers both pending and released shots");
                    if (released) swgb::genieRandomDraw(state);
                    const auto timer = game.idleRandomFieldsForTesting(center.spawnId);
                    check(timer[1] == 750 + swgb::genieRandomDraw(state) % 500,
                          "The Command Center releases a due volley before refreshing its secondary timer");
                    firstRefresh = timer[0];
                    check(firstRefresh == t, "A building volley refreshes its secondary timer on the first eligible owner turn");
                    break;
                }
                check(firstRefresh, "The active Command Center reaches its original timer deadline");
            }
        }
    }
    auto second=troop;second.spawnId=2;second.player=2;second.x=20;second.y=20;
    scenario.units.push_back(second);scenario.nextUnitId=3;
    struct SeedCase {uint32_t seed,first,second;};
    for(const auto &c: {SeedCase{0,1251,1589},SeedCase{1,1359,1351},
                       SeedCase{24305,1360,1862},SeedCase{0xffffffffu,1653,1861}}) {
        check(game.initScenario(scenario,&error,2,c.seed),error.c_str());
        check(game.idleClockForTesting(1)==std::array<uint32_t,2>{0,c.first}&&
              game.idleClockForTesting(2)==std::array<uint32_t,2>{0,c.second},
              "Resolved startup seed reaches graphic construction before each generic AI four-draw slice");
        check(game.initScenario(scenario,&error,2,c.seed)&&game.idleClockForTesting(1)[1]==c.first,
              "Explicit startup seed reproduces native constructor phases on reload");
    }
    // Captured original scene: seed13575, three human and two computer mounted troopers.
    scenario.map.width=scenario.map.height=144;scenario.map.tiles.resize(144*144);
    scenario.units.clear();scenario.nextUnitId=5;
    const float positions[5][2]={{70.5f,71.5f},{69.5f,72.5f},{68.5f,73.5f},{71.5f,73.5f},{70.5f,74.5f}};
    for(uint32_t i=0;i<5;++i){auto u=troop;u.spawnId=i;u.player=i<3?1:2;u.x=positions[i][0];u.y=positions[i][1];scenario.units.push_back(u);}
    check(game.initScenario(scenario,&error,3,13575),error.c_str());
    const std::array<uint32_t,3> originalFields[5]={
        {118,828,1363},{34,763,1740},{265,968,1412},{372,811,1671},{442,1116,1632}};
    for(uint32_t i=0;i<5;++i)check(game.idleRandomFieldsForTesting(i?i:5)==originalFields[i],
        "Original Windows startup capture matches offset, secondary and acquisition timer for every troop");
    check(game.legacyRandomForTesting()==2662558189u,
          "Original startup final CRT matches after per-owner activation wrappers and final checkpoint");
    check(game.initScenario(scenario,&error,3,18062),error.c_str());
    const std::array<uint32_t,3> secondCapture[5]={
        {138,1144,1550},{335,1206,1431},{8,1187,1735},{105,1067,1593},{435,1186,1419}};
    for(uint32_t i=0;i<5;++i)check(game.idleRandomFieldsForTesting(i?i:5)==secondCapture[i],
        "Fresh independent Windows restart matches every troop random field with its observed seed");
    check(game.legacyRandomForTesting()==398728675u,
          "Second Windows restart matches its fully populated time-zero startup boundary");
    std::puts("PASS: original constructor RNG, strict idle scans, retained phase, owner rotation/elapsed, pause and explicit startup seeds");
}
