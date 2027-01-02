// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "../src/engine/local_obstacle_path.h"

static void fellingTerrainGradeChecks(swgb::Assets &assets) {
    using namespace swgb;
    struct Case { int workerCorner; float damage; };
    for (const auto &test : {Case{7,25.f},Case{6,18.75f},Case{8,31.25f}}) {
        Scenario scene;
        scene.map.width=scene.map.height=40;
        scene.map.tiles.resize(40*40);
        scene.nextUnitId=1;
        scene.enabledPlayerCount=scene.playerSlotCount=1;
        scene.players[0].active=scene.players[0].human=true;
        scene.players[0].civilization=1;
        scene.civilizations.fill(1);
        for (auto &tile:scene.map.tiles) tile.elevation=7;
        Game game(assets);
        std::string error;
        check(game.initScenario(scene,&error),error.c_str());
        // The worker is next to a tree on a raised course. The map origin is below both.
        check(game.setCornerElevationForTesting(0,0,0) &&
              game.setCornerElevationForTesting(17,16,test.workerCorner) &&
              game.setCornerElevationForTesting(17,17,test.workerCorner),
              "Set the independent map corner and the worker's slope");
        const auto worker=game.spawnObjectForTesting(1,83,1,16.2592f,16.5f);
        const auto tree=game.spawnObjectForTesting(0,217,0,15.5f,16.5f);
        const float workerZ=game.elevationForTesting(16.2592f,16.5f);
        check((workerZ<7.f)==(test.workerCorner<7) && (workerZ>7.f)==(test.workerCorner>7),
              "The gatherer is level with, below or above the tree as authored");
        check(game.objectHitPoints(tree)==100.f && game.issueGatherForTesting(worker,tree),
              "Give the worker a real felling order");
        for (int tick=0;tick<30 && game.objectHitPoints(tree)==100.f;++tick) game.update(.075f,{});
        check(game.objectHitPoints(tree)==100.f-test.damage,
              "Felling damage uses the gatherer's elevation instead of the map origin");
    }
    std::puts("PASS: original level-ground, uphill and downhill felling damage");
}

static void importedFellingSlopeChecks(swgb::Assets &assets) {
    using namespace swgb;
    Scenario scene;
    scene.version="1.21";
    scene.map.width=scene.map.height=40;
    scene.map.tiles.resize(40*40);
    scene.nextUnitId=3;
    scene.enabledPlayerCount=scene.playerSlotCount=1;
    scene.players[0].active=scene.players[0].human=true;
    scene.players[0].civilization=1;
    scene.civilizations.fill(1);
    for (auto &tile:scene.map.tiles) tile.elevation=3;
    const auto setBase=[&](int x,int y,int z) {scene.map.tiles[y*40+x].elevation=uint8_t(z);};
    setBase(34,27,5);
    setBase(35,27,4);
    setBase(36,27,4);
    setBase(35,28,5);
    setBase(36,28,4);
    ScenarioUnit worker;
    worker.player=1; worker.unitId=83; worker.spawnId=1; worker.state=2;
    worker.x=36.2592f; worker.y=27.5f;
    ScenarioUnit tree=worker;
    tree.player=0; tree.unitId=217; tree.spawnId=2; tree.x=35.5f;
    scene.units={worker,tree};
    Game game(assets);
    std::string error;
    check(game.initScenario(scene,&error),error.c_str());
    const float treeY=40.f-35.5f,workerY=40.f-36.2592f;
    check(game.elevationForTesting(27.5f,treeY)==4.5f &&
          game.elevationForTesting(27.5f,workerY)==4.5f,
          "The imported source tile bases reconstruct the two original slopes and equal actor heights");
    check(game.objectHitPoints(tree.spawnId)==100.f && game.issueGatherForTesting(worker.spawnId,tree.spawnId),
          "Order a worker to cut the tree at the same elevation on the adjacent slope");
    for (int tick=0;tick<30 && game.objectHitPoints(tree.spawnId)==100.f;++tick) game.update(.075f,{});
    check(game.objectHitPoints(tree.spawnId)==75.f,"The first strike on the original imported slopes deals 25 damage");
    std::puts("PASS: original scenario tile elevations preserve equal-height felling across slopes");
}

static void fellingAttackReplacementChecks(swgb::Assets &assets) {
    using namespace swgb;
    struct Trial {int commandTick,first,second;};
    for (auto trial : {Trial{2,31,59},Trial{5,29,57},Trial{10,34,56},
                       Trial{15,33,56},Trial{23,30,58},Trial{30,59,0}}) {
        Scenario scene;
        scene.map.width=scene.map.height=64;
        scene.map.tiles.resize(64*64);
        scene.enabledPlayerCount=scene.playerSlotCount=2;
        scene.civilizations.fill(1);
        for (int i=0;i<2;++i) {
            auto &p=scene.players[i];
            p.active=true;
            p.human=i==0;
            p.civilization=1;
            p.diplomacy.fill(3);
            p.diplomacy[i+1]=0;
        }
        auto place=[&](int owner,int master,float x,float y) {
            ScenarioUnit u;
            u.x=64-y;u.y=x;
            u.spawnId=scene.nextUnitId++;
            u.unitId=master;u.player=owner;u.state=2;
            scene.units.push_back(u);
            return u.spawnId;
        };
        scene.nextUnitId=1;
        place(1,83,55,55);
        place(2,109,32,32);
        const auto worker=place(2,156,22,32);
        const auto tree=place(0,349,22,31.52f);
        const auto target=place(0,1251,21.55f,32);
        Game game(assets);
        std::string error;
        check(game.initScenario(scene,&error),error.c_str());
        check(game.issueGatherForTesting(worker,tree),"Start felling before tactical attack");
        for (int tick=1;tick<=80;++tick) {
            if (tick==trial.commandTick)
                check(game.queueAttackForTesting(worker,target),"Queue attack during tree work");
            game.update(.075f,{});
            float expected=50.f-(tick>=trial.first?3.f:0.f)-(trial.second && tick>=trial.second?3.f:0.f);
            check(game.objectHitPoints(target)==expected,"Felling reload survives tactical attack replacement");
        }
    }
    std::puts("PASS: tactical attacks preserve felling reload across six command times");
}

static void fellingAnimationChecks(swgb::Assets &assets) {
    fellingTerrainGradeChecks(assets);
    fellingAttackReplacementChecks(assets);
    importedFellingSlopeChecks(assets);
    swgb::Game game(assets);std::string error;
    swgb::Scenario scene;
    scene.map.width=scene.map.height=96;
    scene.map.tiles.resize(96*96);
    scene.nextUnitId=1;
    scene.players[0].active=scene.players[0].human=true;
    scene.players[0].civilization=1;
    scene.civilizations.fill(1);
    check(game.initScenario(scene,&error),error.c_str());
    const auto worker=game.spawnObjectForTesting(1,83,1,27.f,40.5f);
    const auto tree=game.spawnObjectForTesting(0,349,0,27.5f,40.5f);
    check(worker && tree && game.objectHitPoints(tree)==50.f &&
          game.issueGatherForTesting(worker,tree),"Original felling fixtures");
    game.update(.1f,{}); // Native in-range entry at the verified attack-state7 boundary.
    for(int phase=1;phase<=24;++phase) {
        game.update(.1f,{});
        const float hp=phase<4?50.f:phase<24?25.f:0.f;
        check(game.objectHitPoints(tree)==hp && game.objectResourceAmount(tree)==100.f &&
              !game.objectFelled(tree),"Frame crossing and preserved animation phase drive two felling hits");
        check(game.objectCarriedAmount(worker)==0.f,"Attack preparation does not gather resources");
        if(phase==3) {
            game.updatePaused(10.f,{});
            check(game.objectHitPoints(tree)==50.f,"Pause freezes felling animation and damage");
        }
    }
    // Stock world seed 20475 advances once before this isolated release/update.
    uint32_t releaseSeed=20475;
    swgb::genieRandomDraw(releaseSeed);
    game.seedLegacyRandomForTesting(releaseSeed);
    game.update(.1f,{});
    check(game.objectFelled(tree) && game.objectActive(tree),
          "Target owner admits felling on its next update without deleting the resource");
    for (bool obstructed : {false,true}) {
        swgb::Game shared(assets);
        check(shared.initScenario(scene,&error),error.c_str());
        const auto cutter=shared.spawnObjectForTesting(1,83,1,27.f,40.5f);
        const auto trunk=shared.spawnObjectForTesting(0,349,0,27.5f,40.5f);
        const auto incoming=shared.spawnObjectForTesting(1,83,1,33.5f,38.5f);
        if (obstructed) shared.spawnObjectForTesting(0,349,0,30.5f,39.5f);
        check(shared.issueGatherForTesting(cutter,trunk) && shared.issueGatherForTesting(incoming,trunk),
              "Two workers approach the same standing tree");
        for (int tick=0;tick<25;++tick) shared.update(.1f,{});
        const auto before=shared.physicalPositionForTesting(incoming);
        const int references=shared.objectTaskReferencesForTesting(trunk);
        check(!shared.objectFelled(trunk),"The approaching worker still has a live felling target");
        shared.update(.1f,{});
        const auto released=shared.physicalPositionForTesting(incoming);
        check(shared.objectFelled(trunk) && (released!=before)==obstructed,
              "Only a local path takes its admitted step when the attack releases");
        check(shared.objectTaskReferencesForTesting(trunk)==references-1,
              "Replacing the attack releases its pursuit reference to the tree");
        check(shared.objectGraphicForTesting(incoming)==7258,
              "The incoming forester restores the standing graphic on attack release");
        shared.update(.1f,{});
        check(shared.objectGraphicForTesting(incoming)==7277 &&
              shared.objectAnimationForTesting(incoming)[0]==0.f,
              "The incoming forester resumes walking with the gather approach");
        if (obstructed) {
            check(shared.physicalPositionForTesting(incoming)==released,
                  "A local path pauses while the gatherer replans from its last step");
            shared.update(.1f,{});
        }
        check(shared.physicalPositionForTesting(incoming)!=released,
              "The gather approach advances on the update after replanning");
        for (int tick=0;tick<100 && !shared.objectCarriedAmount(incoming);++tick) shared.update(.1f,{});
        check(shared.objectCarriedAmount(incoming)>0.f && shared.aiGatherTargetForTesting(incoming)==trunk,
              "The second worker gathers from the same felled tree");
    }
    const auto releaseAnimation=game.objectAnimationForTesting(worker);
    check(std::abs(releaseAnimation[0]-1.4f)<.0001f &&
          std::abs(releaseAnimation[1]-.931602f)<.0001f,
          "Releasing the felling attack initializes the forester's standing frame and replay delay");
    {
        swgb::Game forest(assets);
        check(forest.initScenario(scene,&error),error.c_str());
        const auto cutter=forest.spawnObjectForTesting(1,83,1,27.f,40.5f);
        const auto trunk=forest.spawnObjectForTesting(0,217,0,27.5f,40.5f);
        check(forest.issueGatherForTesting(cutter,trunk),"Order a worker to fell the type-30 tree");
        for (int tick=0;tick<100 && forest.objectHitPoints(trunk)>0.f;++tick) forest.update(.1f,{});
        forest.seedLegacyRandomForTesting(releaseSeed);
        forest.update(.1f,{});
        const auto release=forest.objectAnimationForTesting(cutter);
        check(forest.objectFelled(trunk) && release==releaseAnimation,
              "The dying tree consumes its sprite draw before the cutter selects its standing frame");
        check(forest.resourceDeathStateForTesting(trunk)==4,"The animated tree enters its dying state");
        forest.update(.1f,{});
        check(forest.resourceDeathStateForTesting(trunk)==5 && forest.objectResourceAmount(trunk)==100.f,
              "A one-frame dying sprite leaves harvestable carbon on the following owner update");
    }
    check(game.objectTaskReferencesForTesting(tree)==2,
          "Completed attack is replaced by a movement child retaining its own tree reference");
    for(int phase=0;phase<2;++phase) {
        game.update(.1f,{});
        if (phase==0)
            check(std::abs(game.objectAnimationForTesting(worker)[0]-releaseAnimation[0]-.1f)<.00001f,
                  "An in-range stump advances the existing standing animation when its movement child retires");
        check(game.objectTaskReferencesForTesting(tree)==1 && game.objectCarriedAmount(worker)==0.f,
              "Preparation retires the completed child, then enters work without transferring resources");
    }
    game.update(.1f,{});
    check(game.objectCarriedAmount(worker)>0.f && game.objectResourceAmount(tree)<100.f,
          "Completed animation preparation returns to resource gathering");
    check(game.stopUnitForTesting(worker),"Release felled tree before arrival test");
    const auto newcomer=game.spawnObjectForTesting(1,83,1,22.f,40.5f);
    check(game.issueGatherForTesting(newcomer,tree),"Approach an already-felled resource");
    const auto start=game.objectPosition(newcomer);
    game.update(.1f,{});
    check(game.objectTaskReferencesForTesting(tree)==2 && game.objectPosition(newcomer)==start,
          "Tree approach installs a movement child without displacing the worker");
    game.update(.1f,{});
    check(game.objectPosition(newcomer)!=start,"Tree movement child displaces the worker on its next update");
    game.moveObjectForTesting(newcomer,27.f,40.5f);
    const float remaining=game.objectResourceAmount(tree);
    for(int phase=0;phase<2;++phase) {
        game.update(.1f,{});
        check(game.objectTaskReferencesForTesting(tree)==1 &&
              game.objectCarriedAmount(newcomer)==0.f && game.objectResourceAmount(tree)==remaining,
              "Already-felled arrival retires movement then faces and enters work without gathering");
        game.updatePaused(1.f,{});
        check(game.objectCarriedAmount(newcomer)==0.f,"Pause cannot advance resource child completion");
    }
    game.update(.1f,{});
    check(game.objectCarriedAmount(newcomer)>0.f && game.objectResourceAmount(tree)<remaining,
          "Already-felled approach gathers only after facing and work entry");
    check(game.stopUnitForTesting(newcomer) && game.issueGatherForTesting(newcomer,tree),
          "Reassign beside the felled tree without a movement child");
    const float carried=game.objectCarriedAmount(newcomer);
    game.update(.1f,{});
    check(game.objectCarriedAmount(newcomer)>carried,
          "No-child in-range entry does not inherit a movement-completion delay");
    const auto dropSite=game.spawnObjectForTesting(1,109,1,45.f,45.f);
    game.moveObjectForTesting(newcomer,45.f,45.f);
    check(game.issueDropOffForTesting(newcomer,dropSite),"Drop carried carbon while retaining the resource primary");
    game.update(.1f,{});
    check(game.objectCarriedAmount(newcomer)==0.f && game.objectTaskReferencesForTesting(dropSite)==0 &&
          game.objectTaskReferencesForTesting(tree)==2,
          "Deposit clears secondary and immediately creates the return movement child");
    game.moveObjectForTesting(newcomer,27.f,40.5f);
    for(int phase=0;phase<2;++phase) {
        game.update(.1f,{});
        check(game.objectCarriedAmount(newcomer)==0.f && game.objectTaskReferencesForTesting(tree)==1,
              "Return child retires through the shared facing and work-entry transitions");
    }
    game.update(.1f,{});
    check(game.objectCarriedAmount(newcomer)>0.f,"Return dispatch resumes gathering after its entry transitions");
    check(game.stopUnitForTesting(newcomer),"Clear resource primary while retaining carried carbon");
    game.moveObjectForTesting(newcomer,45.f,45.f);
    check(game.issueDropOffForTesting(newcomer,dropSite),"Manual drop-off without a primary target");
    game.update(.1f,{});
    check(game.objectCarriedAmount(newcomer)==0.f && game.objectTaskReferencesForTesting(tree)==0 &&
          game.objectTaskReferencesForTesting(dropSite)==0,"No-primary drop-off does not invent a return child");
    {
        swgb::Scenario scene;
        scene.map.width=scene.map.height=32;
        scene.map.tiles.resize(32*32);
        scene.nextUnitId=1;
        scene.players[0].active=scene.players[0].human=true;
        scene.players[0].civilization=1;
        scene.civilizations.fill(1);
        swgb::Game field(assets);
        check(field.initScenario(scene,&error),error.c_str());
        const auto tree=field.spawnObjectForTesting(0,350,0,12.5f,12.5f);
        const auto cutter=field.spawnObjectForTesting(1,293,1,11.76303f,12.80309f);
        check(field.issueGatherForTesting(cutter,tree) && field.setWorkerCargoForTesting(cutter,1,6.15f),
              "Send a worker carrying carbon to fell another tree");
        for (int tick=0;tick<100 && !field.objectFelled(tree);++tick) field.update(.075f,{});
        check(field.objectFelled(tree) && field.objectGraphicForTesting(cutter)==7258,
              "The felling attack releases its standing graphic");
        field.update(.075f,{});
        const float carryTime=field.objectAnimationForTesting(cutter)[0];
        check(field.objectGraphicForTesting(cutter)==10433,"Approaching the new stump uses the carbon carrying graphic");
        field.update(.075f,{});
        check(field.objectGraphicForTesting(cutter)==10433 &&
              std::abs(field.objectAnimationForTesting(cutter)[0]-carryTime-.075f)<.0001f,
              "The same carrying animation advances as the movement child retires");
    }
    {
        swgb::Scenario scene;
        scene.map.width=scene.map.height=120;
        scene.map.tiles.resize(120*120);
        scene.nextUnitId=1;
        scene.players[0].active=scene.players[0].human=true;
        scene.players[0].civilization=1;
        scene.civilizations.fill(1);
        swgb::Game field(assets);
        check(field.initScenario(scene,&error),error.c_str());
        const auto tree=field.spawnObjectForTesting(0,350,0,19.5f,120.f-46.5f);
        const auto cutter=field.spawnObjectForTesting(1,293,1,19.5f,120.f-45.9f);
        check(field.issueGatherForTesting(cutter,tree),"Prepare a stump west of the final approach");
        for (int tick=0;tick<100 && !field.objectFelled(tree);++tick) field.update(.075f,{});
        check(field.objectFelled(tree) && field.stopUnitForTesting(cutter) && field.moveObjectForTesting(cutter,30.f,40.f),
              "Clear the felled tree for the approaching worker");
        const auto worker=field.spawnObjectForTesting(1,293,1,19.5f,120.f-47.5f);
        check(field.issueGatherForTesting(worker,tree) && field.setWorkerCargoForTesting(worker,1,5.89f),
              "Start the loaded gatherer one original tile from the stump");
        bool gathered=false;
        for (int tick=0;tick<30;++tick) {
            field.update(.075f,{});
            if (field.objectCarriedAmount(worker)<=5.89f) continue;
            const auto pose=field.objectPosition(worker);
            check(pose[0]==19.5f && pose[1]==120.f-47.25999450683594f,
                  "The original-axis sweep contacts the stump from the fourth walking step");
            gathered=true;
            break;
        }
        check(gathered,"The final approach reaches the stump and resumes carbon gathering");
    }
    for (const bool adjacentTree : {false,true}) {
        swgb::Scenario scene;
        scene.map.width=scene.map.height=120;
        scene.map.tiles.resize(120*120);
        scene.nextUnitId=1;
        scene.players[0].active=scene.players[0].human=true;
        scene.players[0].civilization=1;
        scene.civilizations.fill(1);
        swgb::Game field(assets);
        check(field.initScenario(scene,&error),error.c_str());
        const auto stump=field.spawnObjectForTesting(0,217,0,99.5f,120.f-85.5f);
        const auto cutter=field.spawnObjectForTesting(1,293,1,98.8f,120.f-85.5f);
        check(field.issueGatherForTesting(cutter,stump),"Fell the tree for the diagonal approach");
        for (int tick=0;tick<800 && !field.objectFelled(stump);++tick) field.update(.075f,{});
        check(field.objectFelled(stump) && field.stopUnitForTesting(cutter) && field.moveObjectForTesting(cutter,90.f,40.f),
              "Clear the stump for the second worker");
        if (adjacentTree)
            check(field.spawnObjectForTesting(0,217,0,100.5f,120.f-85.5f)!=0,"Place a tree beside the stump");
        const auto worker=field.spawnObjectForTesting(1,293,1,99.94339f,120.f-86.53234f);
        check(field.issueGatherForTesting(worker,stump),"Approach the stump past the tree corner");
        for (int tick=0;tick<10;++tick) field.update(.075f,{});
        const float carry=field.objectCarriedAmount(worker);
        check(adjacentTree ? carry==0.f : carry>0.f,
              "A sweep touching both registered trees delays stump gathering by one update");
        field.update(.075f,{});
        const auto pose=field.objectPosition(worker);
        const float expectedX=adjacentTree ? 86.14643f : 86.20156f;
        const float expectedY=adjacentTree ? 99.77762f : 99.80130f;
        check(field.objectCarriedAmount(worker)>carry &&
              std::abs(120.f-pose[1]-expectedX)<.0001f && std::abs(pose[0]-expectedY)<.0001f,
              "The gatherer takes the additional physical step before harvesting beside a tree");
    }
    auto &raw=const_cast<swgb::dat::DatFile &>(assets.dat()).civs.at(0).units.at(349);
    struct Restore { swgb::dat::Unit &unit, original; ~Restore(){unit=std::move(original);} } restore{raw,raw};
    for(auto &storage:raw.resourceStorages)
        if(storage.type==1)storage.amount=.2f;
    swgb::Game depletion(assets);
    check(depletion.init(7,96,&error,1,1),error.c_str());
    const auto cutter=depletion.spawnObjectForTesting(1,83,1,27.f,40.5f);
    const auto smallTree=depletion.spawnObjectForTesting(0,349,0,27.5f,40.5f);
    check(depletion.issueGatherForTesting(cutter,smallTree) && depletion.selectObjectForTesting(smallTree),
          "Selected tree assigned for deferred exhaustion");
    for(int tick=0;tick<200 && depletion.objectResourceAmount(smallTree)>0.f;++tick)
        depletion.update(.1f,{});
    check(depletion.objectResourceAmount(smallTree)==0.f && depletion.objectActive(smallTree) &&
          depletion.objectSelected(smallTree),"Gather exhaustion retains dying resource until its owner update");
    const auto pathOpen=[&] {return depletion.segmentClearForTesting(cutter,26.5f,40.5f,28.5f,40.5f);};
    const auto child=smallTree+1;
    const auto treePosition=depletion.objectPosition(smallTree);
    depletion.update(.1f,{});
    check(!depletion.objectActive(smallTree) && depletion.objectRegisteredForTesting(smallTree) &&
          !depletion.objectSelected(smallTree) && !pathOpen(),"State7 removes actionability and selection but preserves registration");
    check(depletion.objectUnitId(child)==415 && depletion.objectPlayer(child)==0 &&
          depletion.objectResourceAmount(child)==180.f && depletion.objectPosition(child)==treePosition &&
          depletion.objectFacing(child)==0.f,"Original dead master creates a separate lifetime object at its parent's position");
    depletion.update(.1f,{});
    check(depletion.objectRegisteredForTesting(smallTree) && !pathOpen(),"State8 remains registered for one further owner update");
    check(depletion.objectResourceAmount(child)==float(180.0-double(.1f)),
          "New child was admitted in the creation pass and decays on the following update");
    depletion.update(.1f,{});
    check(!depletion.objectRegisteredForTesting(smallTree) && pathOpen(),"Final owner update releases the dead resource and its obstruction");
    const float lifetime=depletion.objectResourceAmount(child);
    for(int tick=1;tick<=180;++tick) {
        depletion.update(1.f,{});
        check(depletion.objectActive(child) &&
              depletion.objectResourceAmount(child)==std::max(0.f,lifetime-float(tick)),
              "Dead unit decays through its resource lifetime, not a fixed remains timer");
    }
    depletion.update(1.f,{});
    check(!depletion.objectActive(child) && depletion.objectRegisteredForTesting(child),
          "Expired dead unit enters7 while retaining registration");
    depletion.update(1.f,{});
    check(depletion.objectRegisteredForTesting(child),"Expired dead unit enters8 before final removal");
    depletion.update(1.f,{});
    check(!depletion.objectRegisteredForTesting(child),"Expired dead unit is removed by live-list finalization");

    {
        swgb::Scenario scene;
        scene.map.width=scene.map.height=32;
        scene.map.tiles.resize(32*32);
        scene.nextUnitId=1;
        scene.players[0].active=scene.players[0].human=true;
        scene.civilizations.fill(1);
        swgb::Game field(assets);
        check(field.initScenario(scene,&error),error.c_str());
        const auto animal=field.spawnObjectForTesting(0,833,0,9.25f,11.75f);
        check(animal && field.damageObjectForTesting(animal,100),"Slaughter a Gaia Bantha");
        for (int tick=0;tick<30;++tick) field.update(.075f,{});
        const float facing=field.objectFacing(animal);
        field.setObjectResourceForTesting(animal,0.f);
        field.update(.075f,{});
        const auto bones=animal+1;
        check(!field.objectActive(animal) && field.objectUnitId(bones)==834 &&
              field.objectResourceAmount(bones)==300.f && field.objectFacing(bones)==facing &&
              field.objectPosition(bones)==field.objectPosition(animal),
              "A depleted Bantha leaves a new lifetime object at the original position and facing");
        field.update(.075f,{});
        check(std::abs(field.objectResourceAmount(bones)-299.925f)<.0001f,"The remains start decaying on the next update");
        field.setObjectResourceForTesting(bones,.05f);
        field.update(.075f,{});
        check(field.objectActive(bones) && field.objectResourceAmount(bones)==0.f,"Remains spend their last lifetime before retirement");
        field.update(.075f,{});
        check(!field.objectActive(bones),"The exhausted remains retire");

        const auto leaveBones=[&](float x,float y) {
            const auto id=field.spawnObjectForTesting(0,833,0,x,y);
            check(id && field.damageObjectForTesting(id,100),"Slaughter livestock near the farm site");
            for (int tick=0;tick<30;++tick) field.update(.075f,{});
            field.setObjectResourceForTesting(id,0.f);
            field.update(.075f,{});
            field.update(.075f,{});
            check(field.objectUnitId(id+1)==834 && field.objectResourceAmount(id+1)>0.f,
                  "Farm placement starts with decaying livestock remains");
            return id+1;
        };
        const auto covered=leaveBones(15.25f,16.75f);
        const auto nearby=leaveBones(14.95f,16.75f);
        check(field.spawnFoundationForTesting(1,50,1,16.5f,16.5f,{}),"Place a farm over one pile of remains");
        check(!field.objectActive(covered) && field.objectRegisteredForTesting(covered),
              "Farm placement retires covered remains before their lifetime expires");
        field.update(.075f,{});
        check(field.objectRegisteredForTesting(covered) && field.resourceDeathStateForTesting(covered)==8,
              "Covered remains reach state 8 on the first owner pass");
        field.update(.075f,{});
        check(!field.objectRegisteredForTesting(covered) && field.objectActive(nearby),
              "The second owner pass releases covered remains and preserves the adjacent tile");
    }

    swgb::Game canceled(assets);
    check(canceled.init(7,96,&error,1,1),error.c_str());
    const auto interrupted=canceled.spawnObjectForTesting(1,83,1,27.f,40.5f);
    const auto uncut=canceled.spawnObjectForTesting(0,349,0,27.5f,40.5f);
    check(canceled.issueGatherForTesting(interrupted,uncut),"Start interruptible felling");
    for(int tick=0;tick<4;++tick)canceled.update(.1f,{});
    check(canceled.stopUnitForTesting(interrupted),"Stop pending preparation attack");
    for(int tick=0;tick<10;++tick)canceled.update(.1f,{});
    check(canceled.objectHitPoints(uncut)==50.f,"Canceled preparation cannot deliver its pending hit");
    check(canceled.issueGatherForTesting(interrupted,uncut),"Reassign the same tree after Stop");
    for(int tick=0;tick<5;++tick)canceled.update(.1f,{});
    check(canceled.objectHitPoints(uncut)==25.f,"Reassigned preparation starts a fresh attack phase");

    auto &dead=const_cast<swgb::dat::DatFile &>(assets.dat()).civs.at(0).units.at(415);
    Restore restoreDead{dead,dead};
    dead.resourceStorages[1]={12,2.f,0};
    swgb::Game storageOrder(assets);
    check(storageOrder.init(7,96,&error,1,1),error.c_str());
    const auto lastWorker=storageOrder.spawnObjectForTesting(1,83,1,27.f,40.5f);
    const auto lastTree=storageOrder.spawnObjectForTesting(0,349,0,27.5f,40.5f);
    check(storageOrder.issueGatherForTesting(lastWorker,lastTree),"Assign last-storage factory fixture");
    for(int tick=0;tick<200 && !storageOrder.objectRegisteredForTesting(lastTree+1);++tick)
        storageOrder.update(.1f,{});
    check(storageOrder.objectUnitId(lastTree+1)==415 && storageOrder.objectResourceAmount(lastTree+1)==2.f,
          "Original base constructor retains the last mode0 resource storage");

}

static void fellingApproachChecks(swgb::Assets &assets) {
    const auto original=swgb::localObstacleBypasses({42.732128143f,12.731978416f},{43.5f,13.5f},
        {42.789398193f,13.144697189f},.2f,.2f);
    check(original && (*original)[0]==std::array<float,2>{43.189437866f,12.744735718f} &&
          (*original)[1]==std::array<float,2>{42.389358521f,13.544658661f},
          "Nearby blocker produces both original forester bypass points in search order");
    const auto crosses=[&](std::array<float,2> a,std::array<float,2> b) {
        return swgb::crossesRoundObstacle(a,b,{42.789398193f,13.144697189f},.4f);
    };
    check(original && !crosses({42.732128143f,12.731978416f},(*original)[0]) &&
          !crosses((*original)[0],{43.5f,13.5f}) &&
          crosses({42.732128143f,12.731978416f},(*original)[1]),
          "Only the outward forester bypass clears the working peer");
    const auto oblique=swgb::localObstacleBypasses({3.2f,5.3f},{8.f,9.f},{5.f,7.f},.25f,.35f);
    const auto reverse=swgb::localObstacleBypasses({8.f,9.f},{3.2f,5.3f},{5.f,7.f},.25f,.35f);
    check(oblique && reverse && (*oblique)[0]==std::array<float,2>{5.518033028f,6.327957153f} &&
          (*oblique)[1]==std::array<float,2>{4.481966972f,7.672042847f} && (*reverse)[0]==(*oblique)[1],
          "Reversing an oblique approach exchanges the two obstacle bypasses");
    swgb::Scenario scenario;
    scenario.map.width=scenario.map.height=64;
    scenario.map.tiles.resize(64*64);
    scenario.nextUnitId=1;
    scenario.playerSlotCount=2;
    scenario.civilizations.fill(1);
    for (int i=0;i<2;++i) {
        scenario.players[i].active=true;
        scenario.players[i].human=i==0;
        scenario.players[i].civilization=1;
    }
    swgb::Game game(assets);
    std::string error;
    check(game.initScenario(scenario,&error),error.c_str());
    const auto forester=game.spawnObjectForTesting(1,83,1,15.5f,19.5f);
    const auto forestEdge=game.spawnObjectForTesting(0,217,0,26.5f,28.5f);
    for (int x=0;x<4;++x) for (int y=-3;y<=3;++y)
        if (x || y) game.spawnObjectForTesting(0,217,0,26.5f+x,28.5f+y);
    check(game.issueGatherForTesting(forester,forestEdge),"Order a long approach to the forest edge");
    for (int tick=0;tick<101;++tick) game.update(.075f,{});
    const auto forestApproach=game.objectPosition(forester);
    check(std::abs(forestApproach[0]-19.7427f)<.002f && std::abs(forestApproach[1]-23.7427f)<.002f,
          "The forester follows the tile route to the clipped forest waypoint");
    check(game.initScenario(scenario,&error),error.c_str());
    for (bool previouslySeen : {false,true}) {
        game.setInitiallyExploredForTesting(false);
        const auto observer=game.spawnObjectForTesting(1,83,1,previouslySeen?26.5f:5.5f,40.5f);
        const auto target=game.spawnObjectForTesting(0,217,0,27.5f,40.5f);
        const auto cutter=game.spawnObjectForTesting(1,83,2,27.f,40.5f);
        game.update(.075f,{});
        check(game.moveObjectForTesting(observer,5.5f,40.5f),"Move the observer out of sight of the tree");
        game.update(.075f,{});
        check(game.issueGatherForTesting(cutter,target),"Fell the tree outside the observer's sight");
        for (int tick=0;tick<200 && game.objectHitPoints(target)>0.f;++tick) game.update(.075f,{});
        game.seedLegacyRandomForTesting(7946);
        game.update(.075f,{});
        check(game.objectFelled(target) && game.rememberedForTesting(target)==previouslySeen &&
              game.worldCheckpointForTesting()==(previouslySeen?19859u:4012u),
              "Felling creates a standing sprite only for an observer who explored the hidden tile");
        check(game.initScenario(scenario,&error),error.c_str());
    }
    const auto westWorker=game.spawnObjectForTesting(1,83,1,20.5f,20.5f);
    const auto eastTree=game.spawnObjectForTesting(0,350,0,21.5f,20.5f);
    check(game.issueGatherForTesting(westWorker,eastTree),"Approach a standing tree from one tile west");
    game.update(.075f,{});
    for (float dt : {.075f,.075f,.076f,.075f}) game.update(dt,{});
    const auto beforeContact=game.objectPosition(westWorker);
    game.update(.075f,{});
    check(std::abs(beforeContact[0]-20.7408f)<.0001f &&
          game.objectPosition(westWorker)==beforeContact,
          "The first predicted tree contact starts the attack at the last clear position");
    for (int tick=0;tick<5;++tick) game.update(.075f,{});
    check(game.objectHitPoints(eastTree)==50.f,"The west-side felling animation has not reached its strike");
    game.update(.075f,{});
    check(game.objectHitPoints(eastTree)==25.f,"The first felling strike lands six updates after contact");
    check(game.initScenario(scenario,&error),error.c_str());
    const auto regionalForester=game.spawnObjectForTesting(1,83,1,15.7f,21.2f);
    const auto regionalTree=game.spawnObjectForTesting(0,350,0,15.5f,26.5f);
    check(game.issueGatherForTesting(regionalForester,regionalTree),"Approach a tree just beyond five tiles");
    game.update(.075f,{});
    game.update(.075f,{});
    const auto regionalStep=game.objectPosition(regionalForester);
    check(std::abs(regionalStep[0]-15.69637f)<.00001f && std::abs(regionalStep[1]-21.25989f)<.00001f,
          "The forester's first step leads toward the original intermediate regional waypoint");
    check(game.initScenario(scenario,&error),error.c_str());
    const auto first=game.spawnObjectForTesting(1,83,1,12.5f,22.5f);
    const auto second=game.spawnObjectForTesting(1,83,1,11.5f,22.5f);
    const auto tree=game.spawnObjectForTesting(0,350,0,13.5f,20.5f);
    check(game.issueGatherForTesting(first,tree) && game.issueGatherForTesting(second,tree),
          "Two workers approach a standing tree");
    game.update(.075f,{});
    check(game.objectPosition(first)==std::array<float,2>{12.5f,22.5f} &&
          game.objectPosition(second)==std::array<float,2>{11.5f,22.5f},
          "Felling attack installs pursuit before the first movement update");
    game.update(.075f,{});
    const auto firstStep=game.objectPosition(first), secondStep=game.objectPosition(second);
    check(std::abs(firstStep[0]-12.526833f)<.0001f && std::abs(firstStep[1]-22.446334f)<.0001f &&
          std::abs(secondStep[0]-11.542426f)<.0001f && std::abs(secondStep[1]-22.457573f)<.0001f,
          "Clear melee pursuit approaches the tree center before adjusting for blockers");
    game.update(.075f,{});
    const auto steered=game.objectPosition(second);
    check(steered[0]==11.584867477f && steered[1]==64.f-41.584838867f,
          "The second diagonal pursuit update rotates the previous heading using the rounded dot product");
    for (int tick=0;tick<37;++tick) game.update(.075f,{});
    const auto firstArrival=game.objectPosition(first), secondArrival=game.objectPosition(second);
    check(std::abs(firstArrival[0]-13.144f)<.002f && std::abs(firstArrival[1]-21.211f)<.002f &&
          std::abs(secondArrival[0]-firstArrival[0]+.4f)<.0001f &&
          std::abs(secondArrival[1]-firstArrival[1]+.4f)<.0001f,
          "Second felling worker follows the nearby coworker's expanded footprint corner");

    check(game.stopUnitForTesting(second) && game.moveObjectForTesting(second, 24.5f, 28.5f),
          "Interrupt the first pursuit and relocate the forester");
    const auto newTree=game.spawnObjectForTesting(0,350,0,24.5f,25.5f);
    check(game.issueGatherForTesting(second,newTree),"Start the forester on another tree");
    game.update(.075f,{});
    game.update(.075f,{});
    const auto newStep=game.objectPosition(second);
    check(std::abs(newStep[0]-24.5f)<.0001f && std::abs(newStep[1]-28.44f)<.0001f,
          "A new felling child starts at the current position and follows its new target");

    check(game.initScenario(scenario, &error), error.c_str());
    const auto nearWorker = game.spawnObjectForTesting(1,83,1,13.144697189f,64.f-42.789398193f);
    const auto cornerWorker = game.spawnObjectForTesting(1,83,1,12.744735718f,64.f-43.189437866f);
    const auto sharedTree = game.spawnObjectForTesting(0,350,0,13.5f,64.f-43.5f);
    check(game.issueGatherForTesting(nearWorker,sharedTree) &&
          game.issueGatherForTesting(cornerWorker,sharedTree), "Foresters share the corner tree");
    for (int i=0; i<80 && !game.objectFelled(sharedTree); ++i) game.update(.075f,{});
    check(game.objectFelled(sharedTree), "Both foresters finish the felling attack");
    const auto &cutter = assets.dat().civs.at(1).units.at(123);
    check(game.objectGraphicForTesting(nearWorker)==cutter.standingGraphic[0] &&
          game.objectGraphicForTesting(cornerWorker)==cutter.standingGraphic[0],
          "Both attack children restore the forester's standing sprite");
    const auto startNear = game.objectPosition(nearWorker);
    const auto startCorner = game.objectPosition(cornerWorker);
    game.update(.075f,{});
    check(game.objectPosition(nearWorker)==startNear && game.objectPosition(cornerWorker)==startCorner &&
          game.objectGraphicForTesting(nearWorker)==cutter.walkingGraphic &&
          game.objectGraphicForTesting(cornerWorker)==cutter.walkingGraphic,
          "Post-felling child prepares displacement before moving either forester");
    game.update(.075f,{});
    const auto endNear = game.objectPosition(nearWorker);
    check(std::abs(endNear[0]-13.17152977f)<.00001f &&
          std::abs(endNear[1]-(64.f-42.843063354f))<.00001f &&
          game.objectPosition(cornerWorker)==startCorner &&
          game.objectGraphicForTesting(nearWorker)==cutter.walkingGraphic &&
          game.objectGraphicForTesting(cornerWorker)==cutter.standingGraphic[0],
          "Only the forester whose sweep clips its neighbor takes a final step");
    game.update(.075f,{});
    const auto *workGraphic = assets.dat().graphic(game.objectGraphicForTesting(cornerWorker));
    check(game.objectGraphicForTesting(nearWorker)==cutter.standingGraphic[0] &&
          workGraphic && workGraphic->name=="UNIT-WORKERA8-J-C1",
          "Completed movement displays the standing pose before starting the civilization's work sprite");
    game.update(.075f,{});
    check(game.objectCarriedAmount(nearWorker)==0.f &&
          std::abs(game.objectCarriedAmount(cornerWorker)-.02925f)<.00001f,
          "The unobstructed forester starts collecting one update earlier");
    game.update(.075f,{});
    check(std::abs(game.objectCarriedAmount(nearWorker)-.02925f)<.00001f,
          "The other forester begins work after completing its last step");
}
