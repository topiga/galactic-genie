// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
[[gnu::noinline]] static void deliveryCorridorGameplayChecks(swgb::Assets &assets) {
    swgb::Scenario scenario;scenario.map.width=scenario.map.height=120;scenario.map.tiles.resize(14400);
    scenario.nextUnitId=1;scenario.playerSlotCount=2;scenario.civilizations.fill(1);
    for(int i=0;i<2;++i) {scenario.players[i].active=true;scenario.players[i].human=true;scenario.players[i].civilization=1;}
    swgb::Game game(assets);std::string error;check(game.initScenario(scenario,&error),error.c_str());
    game.setResourceForTesting(2,3,0);
    const auto center=game.spawnObjectForTesting(1,109,2,82,106);
    check(center && game.spawnObjectForTesting(1,562,2,82,109) && game.spawnObjectForTesting(1,562,2,85,109),
          "Delivery fixture has a Command Center and two depots making a single-file corridor");
    const auto idle=game.spawnObjectForTesting(1,83,2,83.618759f,110.022751f);
    check(idle && game.setWorkerCargoForTesting(idle,0,4.9f),"Idle loaded worker occupies the corridor entrance");
    std::vector<uint32_t> carriers;
    for(const auto &position:std::vector<std::array<float,2>>{
        {84.060547f,110.671234f},{84.025383f,110.217865f},{83.933456f,111.110970f},
        {83.522705f,110.915237f},{83.647972f,110.482437f}}) {
        const auto worker=game.spawnObjectForTesting(1,83,2,position[0],position[1]);
        check(worker && game.setWorkerCargoForTesting(worker,3,10) && game.issueDropOffForTesting(worker,center),
              "A loaded worker receives a real drop-off action");carriers.push_back(worker);
    }
    game.updatePaused(1,{});
    check(game.resource(2,3)==0,"Paused delivery cannot credit queued cargo");
    for(int tick=0;tick<2700 && game.resource(2,3)<50;++tick)game.update(1.f/30,{});
    check(game.resource(2,3)==50,"Five loaded workers reach free drop-off perimeter points within ninety seconds");
    for(uint32_t worker:carriers)check(game.objectActive(worker) && game.objectHitPoints(worker)>0 && game.objectUnitId(worker)==83,"Delivery preserves all workers");
    check(game.initScenario(scenario,&error),error.c_str());
    check(game.spawnObjectForTesting(1,109,2,82,106) &&
          game.spawnObjectForTesting(1,562,2,82,109) &&
          game.spawnObjectForTesting(1,562,2,85,109),
          "Fractional point fixture retains the static corridor without any crowd");
    const auto walker=game.spawnObjectForTesting(1,83,2,83.70832062f,109.01177216f);
    check(walker && game.issuePointMoveForTesting(walker,84.35f,106),
          "An ordinary move targets a fractional point beyond a building corner");
    for(int tick=0;tick<900;++tick)game.update(1.f/30,{});
    const auto reached=game.objectPosition(walker);
    check(std::hypot(reached[0]-84.35f,reached[1]-106)<0.25f,
          "An unobstructed final segment completes a partial point route without crowd recovery");
    check(game.initScenario(scenario,&error),error.c_str());
    const auto place=[&](int owner,int master,float x,float y) {
        return game.spawnObjectForTesting(owner,master,owner,y,120.f-x);
    };
    const auto depot=place(1,109,47,13);
    place(1,83,46.825382f,15.861531f);
    place(1,83,47.302517f,15.971616f);
    place(1,833,46.835366f,15.311531f);
    place(1,833,47.469109f,15.345559f);
    place(0,350,46.5f,19.5f);
    place(1,833,49.345558f,13.469113f);
    place(1,83,49.263931f,14.10923f);
    place(1,83,49.703995f,14.49523f);
    const auto woodcutter=place(1,83,46.828556f,18.748173f);
    const auto path=game.objectRegionLegForTesting(woodcutter,depot,15.5f,72.5f,0.f);
    check(path.size()==2 && std::hypot(path[0][0]-16.26153f,120.f-path[0][1]-46.42538f)<.001f &&
          std::hypot(path[1][0]-12.8f,120.f-path[1][1]-44.8f)<.001f,
          "The clipped delivery leg rounds the workers and reaches the Command Center's west face");
    check(game.initScenario(scenario,&error),error.c_str());
    const auto crowdedDepot=place(1,109,47,13);
    const auto returningCutter=place(1,83,46.5f,18.8f);
    place(0,350,46.5f,19.5f);
    place(1,833,49.342575f,11.959585f);
    for (const auto &p:std::array<std::array<float,2>,6>{{
            {49.880714f,12.58127f},{49.243046f,13.317745f},{46.20797f,15.649806f},
            {47.469116f,15.345559f},{47.443935f,15.817829f},{47.199997f,18.799999f}}})
        place(1,83,p[0],p[1]);
    const auto expanded=game.objectRegionLegForTesting(returningCutter,crowdedDepot,15.5f,72.5f,0.f);
    check(expanded.size()==2 && std::hypot(expanded.front()[0]-16.04981f,120.f-expanded.front()[1]-45.80797f)<.001f &&
          std::hypot(expanded.back()[0]-12.8f,120.f-expanded.back()[1]-44.8f)<.001f,
          "The expanded search admits nearby workers and retains the original west depot entrance");
    check(game.initScenario(scenario,&error),error.c_str());
    const auto home=place(1,109,14.f,82.f);
    const auto carrier=place(1,83,11.5f,91.5f);
    check(place(1,12,11.5f,88.5f),"Place a prefab beside the depot approach");
    const auto tangent=game.objectRegionLegForTesting(carrier,home,87.5f,120.f-10.5f,0.f);
    check(tangent.size()==2 && std::hypot(120.f-tangent.front()[1]-10.539608f,tangent.front()[0]-88.740097f)<.00001f,
          "The collector turns around a prefab when its local ray touches the corner");
    const auto clearGoal=std::array<float,2>{87.5f,120.f-10.4999f};
    check(game.objectRegionLegForTesting(carrier,home,clearGoal[0],clearGoal[1],0.f)==
          std::vector<std::array<float,2>>{clearGoal},"The neighboring clear ray stays direct");
    check(game.initScenario(scenario,&error),error.c_str());
    const auto timber=place(0,350,18.5f,76.5f);
    const auto cutter=place(1,83,10.611189f,87.454865f);
    place(1,83,10.909884f,87.689170f);
    place(1,833,16.351507f,84.351517f);
    place(1,12,11.5f,88.5f);
    place(1,87,14.5f,89.5f);
    const auto partial=game.objectRegionLegForTesting(cutter,timber,84.5f,120.f-16.5f,0.f);
    const std::array<std::array<float,2>,5> expected{{
        {10.458116f,87.824417f},{10.8f,89.2f},{12.2f,89.2f},{12.8f,87.8f},{16.463499f,84.901520f}}};
    check(partial.size()==expected.size(),"A worker and livestock covering different parts of the route leave a partial path");
    for (size_t i=0;i<expected.size();++i)
        check(std::hypot(120.f-partial[i][1]-expected[i][0],partial[i][0]-expected[i][1])<.00003f,
              "The cutter leaves its pocket and approaches the occupied waypoint within the local search bounds");
    std::puts("PASS: congested object-goal delivery preserves cargo and reaches alternate perimeter entrances");
}
