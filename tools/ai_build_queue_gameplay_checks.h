// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <tuple>
[[gnu::noinline]] static void aiBuildQueueGameplayChecks(swgb::Assets &assets) {
    swgb::Game game(assets);std::string error;
    const auto &prefab=assets.dat().civs[1].units[70];
    auto reset=[&] {
        check(game.initSkirmish(0x5A17,&error,false,1,1),error.c_str());
        for(int player:{1,2})check(game.loadAiSourceForTesting(player,"build-queue-passive",
            "(defrule (true) => (disable-self))",{},&error),error.c_str());
        game.update(0,{});
        for(int type=0;type<4;++type)game.setResourceForTesting(1,type,1000);
    };
    auto prefabFoundations=[&] {
        std::vector<uint32_t> ids;
        for(uint32_t id:game.underConstructionObjectIds())if(game.objectUnitId(id)==70)ids.push_back(id);
        return ids;
    };
    reset();
    const auto costs=game.unitCostsForTesting(1,prefab);
    check(game.admitAiBuildForTesting(1,prefab),"Production admission accepts first prefab request");
    check(!game.admitAiBuildForTesting(1,prefab),"Duplicate pending prototype is rejected before another request exists");
    check(game.aiPendingBuildsForTesting(1,70)==1 && prefabFoundations().empty(),
          "Build request is pending without creating a foundation");
    for(const auto &cost:costs)if(cost.flag && cost.type>=0 && cost.amount>0)
        check(game.resource(1,cost.type)==1000,"Request admission does not spend resources");
    game.updateAiBuildRequestsForTesting(1);
    check(prefabFoundations().empty(),"Scheduler dispatch remains deferred until world command drain");
    check(game.loadAiSourceForTesting(1,"build-queue-reloaded",
        "(defrule (true) => (disable-self))",{},&error),error.c_str());
    check(game.aiPendingBuildsForTesting(1,70)==1,
          "Successful script reload preserves a pending request and its queued command identity");
    game.update(0,{});
    auto foundations=prefabFoundations();check(foundations.size()==1,"World command creates exactly one foundation");
    for(const auto &cost:costs)if(cost.flag && cost.type>=0 && cost.amount>0)
        check(game.resource(1,cost.type)==1000-cost.amount,"World command charges construction once");
    check(game.aiPendingBuildsForTesting(1,70)==1 && !game.admitAiBuildForTesting(1,prefab),
          "Pending deduplication lasts throughout construction");
    const auto site = foundations.front();
    const auto builder = game.constructionBuilderId(site);
    constexpr float step = .075f;
    const float initialHealth = game.objectHitPoints(site);
    auto previous = game.objectPosition(builder);
    std::array<float,2> lastAnimation{}, arrivalAnimation{};
    for (int tick = 0; tick < 800 && game.objectHitPoints(site) == initialHealth; ++tick) {
        previous = game.objectPosition(builder);
        arrivalAnimation = lastAnimation;
        lastAnimation = game.objectAnimationForTesting(builder);
        game.seedLegacyRandomForTesting(12345678u);
        game.update(step,{});
    }
    check(arrivalAnimation[0] > 0 && arrivalAnimation[1] > 0,
          "Builder initializes the standing sprite phase on arrival before crediting work");
    const float firstGain = game.objectHitPoints(site) - initialHealth;
    check(game.objectPosition(builder) == previous &&
          std::abs(firstGain - step * game.objectMaxHitPoints(site) / game.constructionDurationForTesting(site)) < .001f,
          "Stationary prefab builder adds the first full work increment to existing health");
    check(game.completeFoundationForTesting(foundations.front()),"Complete queued foundation through shared completion path");
    game.update(0,{});
    check(game.aiPendingBuildsForTesting(1,70)==0,"Original completion acknowledgement releases pending prototype");
    check(game.admitAiBuildForTesting(1,prefab),"A later request is admitted after construction completes");

    reset();
    check(game.loadAiSourceForTesting(1,"replacement-builder",
        "(defrule (true) => (set-strategic-number sn-cap-civilian-builders 2) (disable-self))",{},&error),error.c_str());
    check(game.admitAiBuildForTesting(1,prefab),"Admit a shelter before its worker is lost");
    game.updateAiBuildRequestsForTesting(1);
    game.update(0,{});
    foundations=prefabFoundations();
    check(foundations.size()==1,"Replacement fixture creates one original shelter");
    const auto orphan=foundations.front();
    const auto firstBuilder=game.constructionBuilderId(orphan);
    check(firstBuilder && game.damageObjectForTesting(firstBuilder,10000),"Lose the assigned builder during construction");
    for(int tick=0;tick<30*180 && game.aiPendingBuildsForTesting(1,70);++tick)game.update(1.f/30,{});
    check(!game.aiPendingBuildsForTesting(1,70) && game.objectHitPoints(orphan)>0 && prefabFoundations().empty(),
          "A surviving worker finishes the same shelter and acknowledges its request");

    reset();check(game.admitAiBuildForTesting(1,prefab),"Admit failure-and-retry fixture");
    game.updateAiBuildRequestsForTesting(1);
    for(const auto &cost:costs)if(cost.flag && cost.type>=0 && cost.amount>0)game.setResourceForTesting(1,cost.type,0);
    game.update(0,{});
    check(prefabFoundations().empty() && game.aiPendingBuildsForTesting(1,70)==1,
          "Execution-time cost failure creates nothing and retains pending request for retry");
    for(int type=0;type<4;++type)game.setResourceForTesting(1,type,1000);
    game.updateAiBuildRequestsForTesting(1);game.update(0,{});
    foundations=prefabFoundations();check(foundations.size()==1,"Retained failed request can choose another site and retry");
    check(game.aiPendingBuildsForTesting(1,70)==1,"Successful retry remains pending until completion");
    check(game.setConstructionProgressForTesting(foundations.front(),.25f),"Partially construct cancellation fixture");
    std::array<float,4> before{};for(int type=0;type<4;++type)before[size_t(type)]=game.resource(1,type);
    check(game.selectObjectForTesting(foundations.front()) && game.destroyLastSelectedForTesting(),
          "Actual selected-foundation cancellation routes the original failure notification");
    check(prefabFoundations().empty(),"Cancelled foundation is removed");
    for(const auto &cost:costs)if(cost.flag && cost.type>=0 && cost.type<4 && cost.amount>0)
        check(std::abs(game.resource(1,cost.type)-before[size_t(cost.type)]-.75f*cost.amount)<.001f,
              "Explicit cancellation refunds only the unfinished construction fraction");
    check(game.aiPendingBuildsForTesting(1,70)==1,"Cancellation preserves pending request rather than granting a duplicate");
    check(!game.aiBuildRequestInProgressForTesting(1),"Cancellation clears in-progress so original request may retry");
    game.updateAiBuildRequestsForTesting(1);game.update(0,{});
    check(prefabFoundations().size()==1,"Cancelled request retries through actual world command execution");
    reset();
    const int workers=game.aiObjectCountForTesting(1,"UNIT-WORKER",false);
    check(workers>0 && workers<20,"Repeated-build fixture has a bounded original worker roster");
    for(int build=0;build<=workers;++build) {
        check(game.admitAiBuildForTesting(1,prefab),"Admit successive completed-worker request");
        for(int tick=0;tick<45 && prefabFoundations().empty();++tick)game.update(0,{});
        foundations=prefabFoundations();
        check(foundations.size()==1,"Admitted tactical passes release reservations so existing workers can build again");
        check(game.completeFoundationForTesting(foundations.front()),"Complete each successive request");
        game.update(0,{});
        check(game.aiPendingBuildsForTesting(1,70)==0,"Successive completion releases pending count");
    }
    {
        swgb::Scenario scene;
        scene.map.width=scene.map.height=120;
        scene.map.tiles.resize(120*120);
        scene.nextUnitId=1;
        scene.civilizations.fill(1);
        scene.players[0].active=scene.players[0].human=true;
        scene.players[0].civilization=1;
        swgb::Game field(assets);
        check(field.initScenario(scene,&error),error.c_str());
        field.setInitiallyExploredForTesting(false);
        check(field.spawnObjectForTesting(1,109,1,25,25) &&
              field.spawnObjectForTesting(1,83,1,28,25),"Sparse construction fixture has a center and a worker");
        check(field.loadAiSourceForTesting(1,"initial-construction-exploration",
            "(defrule (true) => (disable-self))",{},&error),error.c_str());
        field.setResourceForTesting(1,1,1000);
        check(field.admitAiBuildForTesting(1,prefab),"Admit an initial request before exploring");
        for (int tick=0;tick<64;++tick) field.update(.075f,{});
        check(field.aiPendingBuildsForTesting(1,70)==1 && field.underConstructionObjectIds().empty(),
              "The default exploration requirement defers initial construction");
        for (float x:{35.f,44.f,53.f,62.f})
            check(field.spawnObjectForTesting(1,550,1,x,25)!=0,"Scouts reveal additional territory");
        for (int tick=0;tick<64 && field.underConstructionObjectIds().empty();++tick)
            field.update(.075f,{});
        check(field.underConstructionObjectIds().size()==1,
              "The pending request dispatches after enough of the map is explored");
    }
    // Translate the seed-2 short approach onto clear ground, then put a tree across it.
    {
        swgb::Scenario clearing;
        clearing.map.width=clearing.map.height=120;
        clearing.map.tiles.resize(120*120);
        clearing.nextUnitId=1;
        clearing.players[0].active=clearing.players[0].human=true;
        clearing.civilizations.fill(1);
        swgb::Game field(assets);
        std::string error;
        check(field.initScenario(clearing,&error),error.c_str());
        const auto place=[&](int owner,int master,float x,float y) {
            return field.spawnObjectForTesting(owner,master,owner,y,120.f-x);
        };
        place(1,109,47,13);
        place(1,70,48,4);
        place(0,350,47.5f,9.5f);
        place(0,350,49.5f,6.5f);
        place(1,293,49.5f,7.2f);
        place(1,83,46.74695f,9.8626f);
        const auto builder=place(1,293,47.369778f,10.213366f);
        check(field.spawnFoundationForTesting(1,70,1,4,70,{builder}),"Place a prefab across two region boundaries");
        for (int tick=0;tick<=120;++tick) {
            field.update(.075f,{});
            const auto position=field.objectPosition(builder);
            if (tick==62 || tick==79) {
                const float originalX=tick==62 ? 47.5f : 48.5f;
                check(position==std::array<float,2>{7.5f,120.f-originalX},
                      "The builder reaches the retained region waypoint before refining its next leg");
            } else if (tick==120) {
                check(std::hypot(120.f-position[1]-49.15677f,position[0]-5.26195f)<.001f &&
                      field.objectGraphicForTesting(builder)==7066,
                      "The builder finishes the final bypass and enters construction at the foundation face");
            }
        }
    }
    {
        swgb::Scenario scene;
        scene.map.width=scene.map.height=120;
        scene.map.tiles.resize(120*120);
        scene.nextUnitId=1;
        scene.players[0].active=scene.players[0].human=true;
        scene.civilizations.fill(1);
        swgb::Game field(assets);
        std::string error;
        check(field.initScenario(scene,&error),error.c_str());
        const auto builder=field.spawnObjectForTesting(1,83,1,11.2213459f,120.f-66.8334808f);
        field.spawnObjectForTesting(0,833,0,10.6364756f,120.f-66.3040619f);
        check(field.spawnFoundationForTesting(1,70,1,10.f,60.f,{builder}),
              "Assign the builder across a regional boundary beside the livestock");
        field.update(.075f,{});
        field.update(.075f,{});
        const auto position=field.objectPosition(builder);
        check(std::hypot(120.f-position[1]-66.7753067f,position[0]-11.2360458f)<.0001f,
              "The builder starts along the tangent around the livestock toward the regional waypoint");
    }
    for (bool tree : {false, true}) {
        reset();
        if (tree) check(game.spawnObjectForTesting(0,350,0,42.5f,16.5f), "Place builder route obstruction");
        const auto worker = game.spawnObjectForTesting(1,83,1,43.5f,16.5f);
        check(game.spawnFoundationForTesting(1,70,1,40,18,{worker}), "Place builder route foundation");
        const auto start = game.objectPosition(worker);
        game.update(.075f,{});
        check(game.objectPosition(worker) == start, "Builder prepares the movement child before walking");
        game.update(.075f,{});
        const auto next = game.objectPosition(worker);
        const float dx = tree ? -.023636f : -.055149f;
        const float dy = tree ? .055149f : .023636f;
        check(std::abs(next[0]-start[0]-dx) < .00001f && std::abs(next[1]-start[1]-dy) < .00001f,
              "Builder follows the centerline or turns around the tree corner");
    }
    {
        swgb::Scenario clearing;
        clearing.map.width=clearing.map.height=120;
        clearing.map.tiles.resize(120*120);
        clearing.nextUnitId=1;
        clearing.playerSlotCount=1;
        clearing.players[0].active=clearing.players[0].human=true;
        clearing.civilizations.fill(1);
        check(game.initScenario(clearing,&error),error.c_str());
        const auto builder=game.spawnObjectForTesting(1,83,1,43.f,77.7f);
        const auto site=game.spawnFoundationForTesting(1,12,1,45.5f,74.5f,{builder});
        for (int tick=0;tick<=52;++tick) game.update(.075f,{});
        const auto arrival=game.objectPosition(builder);
        check(site && game.objectGraphicForTesting(builder)==7066,
              "The builder stands after reaching work range at the foundation corner");
        game.update(.075f,{});
        check(game.objectPosition(builder)==arrival && game.objectGraphicForTesting(builder)==10333,
              "Construction starts from the corner reached by the movement child");
        game.update(.075f,{});
        check(game.objectHitPoints(site)>1.f,"The following update credits construction work");
    }
    for (const int master : {68,562,70}) {
        swgb::Scenario clearing;
        clearing.map.width=clearing.map.height=32;
        clearing.map.tiles.resize(32*32);
        clearing.playerSlotCount=1;
        clearing.players[0].active=clearing.players[0].human=true;
        clearing.civilizations[0]=clearing.players[0].civilization=1;
        clearing.nextUnitId=1;
        check(game.initScenario(clearing,&error),error.c_str());
        const auto builder=game.spawnObjectForTesting(1,83,1,16,16);
        const auto site=game.spawnFoundationForTesting(1,master,1,18,18,{builder});
        check(site && game.setWorkerCargoForTesting(builder,0,1.125f) &&
              game.setConstructionProgressForTesting(site,.99f),"Place a builder with fractional food at a nearly finished site");
        const auto food=game.resource(1,0);
        for(int tick=0;tick<200 && game.underConstructionObjectCount()!=0;++tick)game.update(.075f,{});
        const float credit=master==70 ? 0.f : 1.125f;
        check(game.underConstructionObjectCount()==0 && game.resource(1,0)==food+credit &&
              game.objectCarriedAmount(builder)==1.125f-credit,
              "The finishing builder credits its current load exactly once at an original economic site");
    }
    // Original 3,305 ms worker callback, starting at its incoming owner RNG.
    for (const auto &[civilization, building, expectedPhase] :
         {std::tuple{1,70,.35f}, {2,70,.8f}, {1,50,.8f}, {2,50,.6f}}) {
        swgb::Scenario clearing;
        clearing.map.width = clearing.map.height = 32;
        clearing.map.tiles.resize(32*32);
        clearing.playerSlotCount = 1;
        clearing.players[0].active = clearing.players[0].human = true;
        clearing.civilizations[0] = clearing.players[0].civilization = civilization;
        clearing.nextUnitId = 1;
        check(game.initScenario(clearing,&error),error.c_str());
        const auto worker = game.spawnObjectForTesting(civilization,83,1,15.5f,16.5f);
        const auto foundation = game.spawnFoundationForTesting(civilization,building,1,18,18,{worker});
        check(worker && foundation,"Construction graphic fixture has a worker and an assigned site");
        const float initialHP = game.objectHitPoints(foundation);
        std::array<float,2> phase{};
        uint32_t checkpoint = 0;
        for (int tick = 0; tick < 80 && game.objectHitPoints(foundation) == initialHP; ++tick) {
            phase = game.objectAnimationForTesting(worker);
            checkpoint = game.worldCheckpointForTesting().value_or(0);
            game.seedLegacyRandomForTesting(0x6ea);
            game.update(.075f,{});
        }
        check(game.objectHitPoints(foundation) > initialHP && checkpoint == 4943 &&
              std::abs(phase[0]-expectedPhase) < .00001f && phase[1] == 0.f,
              "Construction starts at the randomized phase of the civilization and target-specific work sprite");
    }
    std::puts("PASS: deferred build cost/factory, pending-through-completion, reload, retries, cancellation refund and worker reuse");
}
