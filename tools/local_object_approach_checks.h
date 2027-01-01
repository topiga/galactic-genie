// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "../src/engine/local_object_approach.h"

static void localObjectApproachChecks() {
    using namespace swgb;
    {
        // The same occupied approach takes opposite sides after translation.
        const auto firstStep=[](float y) {
            const LocalPathPoint start{52.5f,y}, goal{53.5f,y};
            const LocalPathRect tile{53.f,y-.5f,54.f,y+.5f};
            const float x=52.800006866f;
            const LocalPathRect peer{x-.2f,y-.2f,x+.2f,y+.2f};
            const LocalPathRect expanded{x-.4f,y-.4f,x+.4f,y+.4f};
            const auto result=localObjectApproachPath(start,goal,{49.f,y-3,56.f,y+3},.2f,
                {peer},tile,0.f,{tile},LocalApproachStart::Any,{expanded});
            check(result.path.size()==2,"A worker leaves the occupied start before approaching the tree");
            return result.path.empty() ? LocalPathPoint{} : result.path.front();
        };
        const auto low=firstStep(17.5f), high=firstStep(37.5f);
        check(low==LocalPathPoint{52.5f,17.9f} &&
              high==LocalPathPoint{52.5f,37.1f},
              "Queued path scores preserve the original side of a stationary worker");
    }
    {
        const LocalPathPoint start{85.5f,99.5f},goal{90.f,99.f};
        const LocalPathRect tile{90.f,99.f,91.f,100.f},point{90.f,99.f,90.f,99.f};
        const auto terminal=[&](float radius) {
            LocalSearchWindow window{{83+radius,97+radius,93-radius,102-radius},120};
            auto route=localObjectApproachPath(start,goal,window.bounds,radius,{tile},point,0.f,{},
                                               LocalApproachStart::IndependentPoint,{},&window);
            check(route.partial && route.path.size()==2,"Blocked point ends at its reachable ring sample");
            return route.path.back();
        };
        check(terminal(.25f)==LocalPathPoint{89.8086548f,98.5380630f} &&
              terminal(.2f)==LocalPathPoint{89.6304474f,98.8469238f},
              "Equal-cost search nodes retain the original exit for both footprint sizes");
    }
    {
        const LocalPathPoint start{31.5726166f,80.8043442f}, goal{30.5f,82.5f};
        const LocalPathRect obstacle{30.0726166f,81.3043442f,31.0726166f,82.3043442f};
        LocalSearchWindow window{{24.f,74.f,38.f,90.f},120};
        const auto result=localObjectApproachPath(start,goal,window.bounds,.5f,{obstacle},
            {goal[0],goal[1],goal[0],goal[1]},.5f,{},LocalApproachStart::Any,{},&window);
        check(result.path.empty() && result.exhausted && !result.partial,
              "A point search already within its substitute obstacle's range returns original status 3");
    }
    check(localPointWithinMoveRange({47.399334f,15.447873f},{47.469112f,15.345559f},.2f,.1f) &&
          localPointWithinMoveRange({10,10},{10.25f,10},.125f,.125f) &&
          !localPointWithinMoveRange({10,10},{std::nextafter(10.25f,11.f),10},.125f,.125f),
          "An untracked point at or inside movement range needs no local search");
    const auto actor = [](float x, float y, float radius) -> LocalPathRect {
        return {x-radius, y-radius, x+radius, y+radius};
    };
    {
        // A scout approaching a buried goal in a stepped grove can turn
        // diagonally only if the search keeps the node on its upper edge.
        std::vector<LocalPathRect> trees;
        const int left[]{64,62,61,59,60,61};
        for (int row=0; row<6; ++row)
            for (int x=left[row]; x<=(row==0 ? 64 : 66); ++x)
                trees.push_back(actor(x+.5f,106.5f+row,.75f));
        const auto clear=[&](LocalPathPoint a,LocalPathPoint b) {
            return local_exterior::clearSegment(a,b,trees,0.f);
        };
        const auto path=localObstaclePocketSearch({60.5f,108.5f},{64,109},
            {58.25f,106.25f,66.75f,111.75f},.25f,trees,clear).path;
        check(path==std::vector<LocalPathPoint>{{60.75f,107.75f},{61.75f,106.75f},{63.75f,106.75f}},
              "A node on the local search boundary keeps the diagonal through the grove");
    }
    {
        const LocalPathPoint start{49.5f,15.5f},goal{49.5f,13.5f};
        const LocalPathRect depot{45,11,49,15};
        const std::vector<LocalPathRect> crowd{
            {49.75854f,11.96343f,50.15854f,12.36343f},
            {49.08641f,13.114393f,49.48641f,13.514393f}
        };
        const auto search=[&](float range) {
            LocalSearchWindow window{{47.2f,11.2f,51.8f,17.8f},120};
            return localObjectApproachPath(start,goal,window.bounds,.2f,crowd,depot,range,
                                          {{47,11,49,15}},LocalApproachStart::Any,{},&window);
        };
        const auto shortRoute=search(0.f), inRange=search(.5f);
        check(shortRoute.partial && !shortRoute.path.empty() && shortRoute.path.back()!=goal,
              "A clipped regional waypoint outside depot reach reports partial progress");
        check(inRange.partial && inRange.path==shortRoute.path,
              "Trimming a blocked final segment retains partial status within depot range");
    }
    {
        const LocalPathPoint start{66.5f,8.5f},goal{67.5f,11.5f};
        const LocalPathRect depot{67,12,71,16};
        const std::vector<LocalPathRect> herd{
            {65.6146164f,9.90501118f,66.3146133f,10.6050119f},
            {67.0269089f,10.5105371f,67.7269058f,11.2105379f},
            {67.2310257f,11.2850542f,67.9310226f,11.985055f}
        };
        LocalSearchWindow window{{64.35f,6.35f,70.65f,13.65f},120};
        const auto route=localObjectApproachPath(start,goal,window.bounds,.35f,herd,depot,0.f,
                {{65,8,66,9},{68,10,69,11},{67,12,70,14}},LocalApproachStart::Any,{},&window);
        check(route.partial && route.path.size()==2 &&
              std::hypot(route.path.back()[0]-66.8532867f,route.path.back()[1]-11.7678785f)<.00001f,
              "A herd route trimmed by a neighboring animal keeps its last reachable depot approach");
    }
    {
        const LocalPathPoint start{16.34f,79.08f},goal{16.31f,81.84f};
        const LocalPathRect target{15.96f,81.49f,16.66f,82.19f};
        std::vector<LocalPathRect> crowd{
            {16.53f,78.91f,16.93f,79.31f},{15.96f,80.84f,16.66f,81.54f},
            {16.77f,81.66f,17.17f,82.06f},{16.79f,82.14f,17.19f,82.54f}
        };
        const auto search=[&] {
            LocalSearchWindow window{{14.2f,77.2f,18.8f,83.8f},120};
            return localObjectApproachPath(start,goal,window.bounds,.2f,crowd,target,.1f,
                                           {{14,80,16,84}},LocalApproachStart::Any,{},&window);
        };
        const auto approach=search();
        check(approach.partial && approach.path.size()==3 &&
              std::hypot(approach.path.front()[0]-16.329f,approach.path.front()[1]-79.51f)<.00002f &&
              std::hypot(approach.path.back()[0]-17.39f,approach.path.back()[1]-81.94f)<.00002f,
              "The bounded search keeps the closest approach to an object in a separate hull");
        crowd.erase(crowd.begin());
        const auto direct=search();
        check(!direct.partial && !direct.path.empty(),
              "A collector outside the first hull can complete the approach");
    }
    {
        const LocalPathPoint start{17.65f,81.8f},goal{14,82};
        const LocalPathRect depot{12,80,16,84};
        std::vector<LocalPathRect> crowd{
            {16,81.5f,16.7f,82.2f},{17.1f,81.1f,17.5f,81.5f},{17.8f,81.6f,18.2f,82},
            {16.8f,82.1f,17.2f,82.5f},{17.3f,82,17.7f,82.4f}
        };
        const auto search=[&] {
            LocalSearchWindow window{{12.2f,79.2f,19.8f,84.8f},120};
            return localObjectApproachPath(start,goal,window.bounds,.2f,crowd,depot,.1f,
                                           {depot},LocalApproachStart::Any,{},&window);
        };
        const auto trapped=search();
        check(trapped.exhausted && trapped.partial && trapped.path.size()==1 &&
              std::hypot(trapped.path[0][0]-16.9f,trapped.path[0][1]-81.9f)<.00001f,
              "A closed hull keeps its closest node while reporting the failed local approach");
        crowd.pop_back();
        const auto open=search();
        check(!open.exhausted && !open.partial && !open.path.empty(),
              "Opening an exit allows the same collector to reach the depot");
    }
    {
        const auto hull=localObstacleHull({{8,9,10,12},{10,11,12,13}});
        auto reversed=hull;
        std::reverse(reversed.begin(),reversed.end());
        for (const auto &polygon:{hull,reversed}) {
            check(localHullContainsByRay(polygon,{8,9}) && localHullContainsByRay(polygon,{8,11}) &&
                  !localHullContainsByRay(polygon,{12,11}) && !localHullContainsByRay(polygon,{12,13}),
                  "Obstacle hull boundary membership uses the same horizontal ray in either winding");
        }
    }
    {
        const LocalPathPoint start{5.7f,13.79f},goal{10,16};
        const LocalPathRect depot{8,14,12,18};
        const std::vector<LocalPathRect> crowd{
            {7.55f,13.38f,7.95f,13.78f},{9.65f,13.29f,10.35f,13.99f},{5,14,6,15},
            {7.31f,15.18f,8.01f,15.88f},{7.34f,15.88f,8.04f,16.58f},
            {7.59f,17.96f,8.29f,18.66f},{9.18f,18,9.88f,18.7f}
        };
        LocalSearchWindow window{{3.2f,11.2f,12.8f,18.8f},32};
        const auto result=localObjectApproachPath(start,goal,window.bounds,.2f,crowd,depot,0.f,
                                                  {depot,{5,14,6,15}},LocalApproachStart::Any,{},&window);
        check(window.clipped && result.partial && result.path.size()==2 &&
              std::hypot(result.path[0][0]-6.2f,result.path[0][1]-13.8f)<.001f &&
              std::hypot(result.path[1][0]-7.11f,result.path[1][1]-16.08f)<.001f,
              "The worker advances to the closest reachable corner when its depot search cannot widen");
    }
    {
        const LocalPathPoint goal{52.5f,17.5f},exit{52.2171555f,17.2171574f};
        const LocalPathRect stump{53,17,54,18};
        const std::vector<LocalPathRect> neighbor{{52.5400047f,17.2999992f,52.9400063f,17.7000008f}};
        const std::vector<LocalPathRect> expanded{{52.340004f,17.1000004f,53.140007f,17.8999996f}};
        const auto approach=[&](float x) {
            LocalSearchWindow window{{50.2f,15.2f,54.8f,19.8f},120};
            return localObjectApproachPath({x,exit[1]},goal,window.bounds,.2f,neighbor,stump,0.f,
                                           {stump},LocalApproachStart::Any,expanded,&window);
        };
        const auto advancing=approach(exit[0]-.05f),loop=approach(exit[0]);
        check(advancing.path.size()==2 && advancing.path.back()==exit && loop.noCloserNode && loop.path.empty(),
              "A clipped approach can reach a nearby exit but cannot return the mover to its starting point");
    }
    {
        const LocalPathPoint goal{16.5f,82.5f};
        const LocalPathRect depot{12,80,16,84};
        std::vector<LocalPathRect> crowd{
            actor(16.310120f,81.835457f,.35f),actor(16.860119f,81.826233f,.2f),
            actor(16.344872f,82.468964f,.35f),actor(16.900505f,82.922127f,.2f),
            actor(16.350506f,83.472130f,.35f),actor(16.351507f,84.351517f,.35f)
        };
        const std::vector<LocalPathRect> tiles{{14,80,16,84}};
        LocalSearchWindow window{{14.35f,80.35f,21.65f,89.65f},120};
        auto route=localObjectApproachPath({19.5f,87.5f},goal,window.bounds,.35f,crowd,depot,0.f,
                                           tiles,LocalApproachStart::Any,{},&window,true);
        const auto close=[](LocalPathPoint a,LocalPathPoint b){return std::hypot(a[0]-b[0],a[1]-b[1])<.00003f;};
        check(route.partial && route.path.size()==1 && close(route.path[0],{17.450504f,82.372124f}),
              "A herd child keeps the closest reachable corner beside an occupied regional waypoint");
        crowd.push_back(actor(18.601582f,85.5f,.2f));
        window={{14.35f,80.35f,20.65f,88.65f},120};
        route=localObjectApproachPath({18.941881f,86.033546f},goal,window.bounds,.35f,crowd,depot,0.f,
                                      tiles,LocalApproachStart::Any,{},&window,true);
        check(route.partial && route.path.size()==3 && close(route.path[0],{19.152582f,86.050003f}) &&
              close(route.path[1],{19.151583f,84.949997f}) && close(route.path[2],{17.450504f,82.372124f}),
              "A moving worker covering the herd child leaves it a partial route through the near exit");
    }
    {
        const LocalPathPoint start{48.5f,8.5f},goal{49.5f,13.5f};
        const LocalPathRect depot{45,11,49,15};
        std::vector<LocalPathRect> crowd{actor(49.265984f,11.336756f,.2f),actor(49.643055f,13.363431f,.2f)};
        const auto search=[&](LocalSearchWindow &window) {
            return localObjectApproachPath(start,goal,window.bounds,.2f,crowd,depot,0,{{46,11,49,15}},
                                           LocalApproachStart::Any,{},&window);
        };
        LocalSearchWindow window{{46.2f,6.2f,51.8f,15.8f},120};
        window.finalPass=true;
        auto route=search(window);
        check(!window.clipped && route.partial && route.path.size()==4 &&
              std::hypot(route.path.back()[0]-49.653072f,route.path.back()[1]-13.869552f)<.00003f,
              "The collector can approach an occupied waypoint from the far side");
        crowd.push_back(actor(49.443336f,14.370163f,.2f));
        route=search(window);
        check(window.clipped && route.partial && route.path.size()==2 &&
              std::hypot(route.path[0][0]-49.665985f,route.path[0][1]-10.936756f)<.00003f &&
              std::hypot(route.path[1][0]-50.043056f,route.path[1][1]-13.763431f)<.00003f,
              "With no room to widen the search the collector retains the nearest visited corner");
    }
    {
        const LocalPathPoint start{47.2f,18.8f},goal{47.5f,15.5f};
        const LocalPathRect depot{45,11,49,15};
        const std::vector<LocalPathRect> crowd{{47.27f,15.15f,47.67f,15.55f},{47.24f,15.62f,47.64f,16.02f}};
        const std::vector<LocalPathRect> tiles{{45,13,49,15}};
        LocalSearchWindow window{{45.2f,13.2f,49.8f,20.8f},120};
        const auto narrow=localObjectApproachPath(start,goal,window.bounds,.2f,crowd,depot,0,tiles,
                                                  LocalApproachStart::Any,{},&window);
        check(window.clipped && narrow.path.empty(),"An occupied regional waypoint requires a wider depot search");
        const auto wide=localObjectApproachPath(start,goal,{43.2f,11.2f,51.8f,22.8f},.2f,crowd,depot,0,tiles);
        check(wide.path.size()==2 && std::hypot(wide.path.back()[0]-49.2f,wide.path.back()[1]-12.8f)<.001f,
              "The expanded route stops at the depot perimeter");
    }
    {
        const LocalPathPoint start{106.232124f,83.146713f},goal{106,80};
        const LocalPathRect depot{104,78,108,82};
        std::vector<LocalPathRect> crowd{actor(108.372246f,81.392166f,.35f),actor(104.621674f,82.367676f,.35f),
            actor(105.530441f,82.348938f,.35f),actor(106.469215f,82.347565f,.35f),
            actor(107.351913f,82.322296f,.35f),actor(108.079781f,82.331307f,.35f)};
        LocalSearchWindow window{{104.35f,78.35f,108.65f,85.65f},120};
        localObjectApproachPath(start,goal,window.bounds,.35f,crowd,depot,0.f,{depot},LocalApproachStart::Any,{},&window);
        crowd.insert(crowd.end(),{actor(103.935959f,82.308975f,.35f),actor(103.985931f,82.858978f,.2f),
            actor(103.746696f,81.740768f,.2f),actor(103.690109f,80.231026f,.35f),
            actor(103.666595f,78.195488f,.35f),actor(103.644417f,78.882652f,.35f),actor(103.655136f,79.531029f,.35f)});
        const auto route=localObjectApproachPath(start,goal,{102.35f,76.35f,110.65f,87.65f},.35f,crowd,depot,0.f,{depot});
        check(window.clipped && route.path.size()>=3 &&
              std::hypot(route.path[0][0]-108.77978f,route.path[0][1]-83.03130f)<.00004f &&
              std::hypot(route.path[1][0]-109.07225f,route.path[1][1]-82.09215f)<.00004f,
              "The depot search widens when its first exterior turn leaves the local window");
    }
    {
        const LocalPathPoint start{102.956924f,77.773727f}, goal{106,80};
        const LocalPathRect depot{104,78,108,82};
        const std::vector<LocalPathRect> crowd{
            actor(103.083130f,77.067474f,.35f), {101,78,102,79}, actor(102.213631f,78.122307f,.2f),
            actor(103.666595f,78.195488f,.35f), actor(103.644409f,78.882660f,.35f),
            actor(103.655136f,79.531036f,.35f), actor(102.990112f,80.265839f,.35f),
            actor(103.685440f,80.986610f,.35f), actor(103.935966f,82.308937f,.35f)};
        // Adding two tiles on each side exceeds the 100-cell enlargement budget.
        LocalSearchWindow window{{100.35f,75.35f,108.65f,82.65f},120};
        const auto route=localObjectApproachPath(start,goal,window.bounds,.35f,crowd,depot,0.f,
                                                 {depot},LocalApproachStart::Any,{},&window);
        check(window.clipped && route.partial && route.path.size()==1 &&
              std::hypot(route.path[0][0]-102.944412f,route.path[0][1]-79.565842f)<.00003f,
              "A herd returning to a crowded depot follows the closest visited point inside its final search window");
    }
    {
        const auto herdApproach=[&](float startY) {
            return localObjectApproachPath({69.5f,startY},{69.5f,16.5f},{67.35f,14.35f,71.65f,19.65f},
                .35f,{actor(69.4792633f,16.3963528f,.35f)},{67,12,71,16});
        };
        const auto stalled=herdApproach(17.1015015f);
        const auto advancing=herdApproach(17.21f);
        check(stalled.path.empty() && advancing.path.size()==2 &&
              std::hypot(advancing.path.back()[0]-69.76788f,advancing.path.back()[1]-17.146715f)<.00002f,
              "A clipped herd approach retains its detour only when its endpoint advances");
    }
    {
        const LocalPathRect depot{104,78,108,82};
        const std::vector<LocalPathRect> crowd{{101,78,102,79},{101.77f,79,102.17f,79.4f},
            {108.02f,81.09f,108.72f,81.79f},{103.59f,81.96f,104.29f,82.66f},
            {106.12f,82,106.82f,82.7f},{107,81.97f,107.7f,82.67f}};
        const auto route=localObjectApproachPath({100.74079f,78.5f},{106,80},
            {98.2f,76.2f,108.8f,82.8f},.2f,crowd,depot,0,{depot});
        check(route.path.size()==3 && route.path[0]==LocalPathPoint{100.8f,79.2f} &&
              std::hypot(route.path[1][0]-101.57f,route.path[1][1]-79.6f)<.001f &&
              route.path.back()==LocalPathPoint{106,80},
              "A returning worker follows the destination hull entry around the blocking tree");
    }
    {
        // A herd crossing another animal leaves the first search window while circling the depot.
        const LocalPathPoint start{67.004814f,10.495237f},goal{67.5f,11.5f};
        const std::vector<LocalPathRect> crowd{actor(68.5f,10.5f,.5f),actor(65.5f,8.5f,.5f),
            actor(66.5889f,9.7531f,.35f),actor(67.581024f,11.635054f,.35f),
            actor(66.65f,12.335054f,.35f)};
        const LocalPathRect depot{67,12,71,16};
        LocalSearchWindow window{{65.35f,8.35f,69.65f,13.65f},120};
        localObjectApproachPath(start,goal,window.bounds,.35f,crowd,depot,0.f,{},LocalApproachStart::Any,{},&window);
        auto route=localObjectApproachPath(start,goal,{63.35f,6.35f,71.65f,15.65f},.35f,crowd,depot);
        check(window.clipped && route.path.size()==3 &&
              std::hypot(route.path[0][0]-65.95f,route.path[0][1]-11.635054f)<.001f &&
              std::hypot(route.path[2][0]-67.35f,route.path[2][1]-13.035054f)<.001f,
              "A clipped herd route reaches the depot around two animals after widening its local search");
    }
    {
        const LocalPathPoint start{44.5f,15.5f},goal{46.83537f,15.31153f};
        const std::vector<LocalPathRect> crowd{{45,11,49,15},actor(46.228142f,15.306714f,.2f),
            actor(46.82618f,15.861531f,.2f),actor(47.46911f,15.345559f,.35f),
            actor(48.019112f,15.292356f,.2f),actor(48.119106f,15.692356f,.2f)};
        const auto carcass=actor(goal[0],goal[1],.35f);
        const std::vector<LocalPathRect> tiles{{45,13,49,15}};
        LocalSearchWindow window{{42.2f,13.2f,48.8f,17.8f},120};
        localObjectApproachPath(start,goal,window.bounds,.2f,crowd,carcass,.1f,tiles,LocalApproachStart::Any,{},&window);
        auto path=localObjectApproachPath(start,goal,{40.2f,11.2f,50.8f,19.8f},.2f,crowd,carcass,.1f,tiles);
        check(window.clipped && path.partial && path.path.size()==2 &&
              std::hypot(path.path.front()[0]-46.426178f,path.path.front()[1]-16.261532f)<.00002f &&
              std::hypot(path.path.back()[0]-47.226181f,path.path.back()[1]-16.261532f)<.00002f,
              "The gatherer approaches the two exterior corners when no entrance reaches the carcass");
    }
    {
        const LocalPathPoint start{15.49019f,79.57996f},goal{14.47927f,79.60365f};
        const LocalPathRect carcass=actor(goal[0],goal[1],.35f),limits{12.2f,77.2f,17.8f,81.8f};
        std::vector<LocalPathRect> crowd{{14,78,15,79},{13.16f,79.31f,13.86f,80.01f},
            {13.60f,78.91f,14,79.31f},{14.89f,79.52f,15.29f,79.92f},
            {15.05f,79.05f,15.45f,79.45f},{12,80,16,84}};
        const auto search=[&] { return localObjectApproachPath(start,goal,limits,.2f,crowd,carcass,.1f); };
        const auto blocked=search();
        crowd.erase(crowd.begin()+3);
        const auto clear=search();
        check(blocked.noCloserNode && blocked.path.empty() && !clear.path.empty(),
              "A gatherer retries after the interior and exterior searches stall until its neighbor moves");
    }
    {
        const LocalPathPoint start{13.38366f,78.62315f},goal{14.48f,79.60f};
        LocalRangeTarget target{{14.13f,79.25f,14.83f,79.95f},.1f};
        const std::vector<LocalPathRect> faces{{13.38f,78.49f,14.18f,79.29f},
            {13.8f,77.8f,15.2f,79.2f},{12.96f,79.11f,14.06f,80.21f}};
        int visits=0;
        const auto blocked=[&](LocalPathPoint,LocalPathPoint end) {
            if (end==goal) ++visits;
            return false;
        };
        searchLocalPocket(start,goal,{11.2f,76.2f,16.8f,81.8f},.2f,faces,localObstacleHull(faces),
                          true,false,blocked,nullptr,&target);
        check(visits==61,"The 62nd visited node is within range of the target");
        visits=0;
        target.bounds[0]=14.45f;
        const auto farther=searchLocalPocket(start,goal,{11.2f,76.2f,16.8f,81.8f},.2f,faces,localObstacleHull(faces),
                                             true,false,blocked,nullptr,&target);
        check(visits==64 && farther.partial,"A blocked local search expands all 64 nodes after seeding the occupied origin");
    }
    {
        const LocalPathPoint goal{11.5f,79.5f};
        const auto carcass=actor(14.47927f,79.60365f,.35f);
        const auto route=[&](LocalPathPoint start,LocalPathPoint neighbor) {
            const std::vector<LocalPathRect> crowd{actor(neighbor[0],neighbor[1],.2f),
                actor(12.8975f,79.7008f,.2f),actor(11.67993f,81.94985f,.35f)};
            return localObjectApproachPath(start,goal,{9.2f,77.2f,13.8f,81.8f},.2f,crowd,carcass,.1f,{{12,80,14,82}});
        };
        const auto first=route({11.4078f,79.9536f},{11.771736f,79.76831f});
        check(first.partial && first.path.size()==2 && std::abs(first.path.back()[1]-79.1f)<.001f,
              "The hunter keeps two detour nodes that take it closer to the regional waypoint");
        const auto second=route({11.40041f,79.83383f},{11.630638f,79.39006f});
        check(second.exhausted && second.path.empty(),
              "A partial path ending farther from the same waypoint leaves the movement child with no local nodes");
    }
    {
        const LocalPathPoint start{9.35775f,12.54426f};
        const auto peer=actor(8.042572f,12.020103f,.5f);
        const std::vector<LocalPathRect> bounds{peer};
        for (const float gap : {.249f,.251f}) {
            const LocalPathPoint goal{peer[0]-gap,11.54426f};
            const auto route=localObjectApproachPath(start,goal,{3,6,16,19},.5f,bounds,
                                                     {goal[0],goal[1],goal[0],goal[1]},.5f);
            if (gap<.25f) check(route.path.empty(),"An in-range implicit point target leaves no local path");
            else check(route.path.size()==2 && std::abs(route.path[0][0]-9.042572f)<.001f &&
                       std::abs(route.path[0][1]-11.020103f)<.001f,
                       "Beyond half the mover radius the original partial path is retained");
        }
        check(localPointStartsInTargetRange({peer[2]+.3f,peer[1]}, {peer[0]-.125f,peer[1]-.125f},.25f,.5f,bounds) &&
              !localPointStartsInTargetRange({peer[2]+.3f,peer[1]}, {peer[0]-.126f,peer[1]},.25f,.5f,bounds),
              "The point lookup includes the expanded corners and scales with mover radius");
    }
    const auto verify = [](LocalPathPoint start, LocalPathPoint goal, LocalPathRect building,
                           float radius, float range, LocalPathRect tiles,
                           const std::vector<LocalPathRect> &actors,
                           const std::vector<LocalPathPoint> &expected,
                           LocalPathRect limits={0,0,120,120}) {
        const auto actual = localObjectApproachPath(start, goal, limits, radius,
                                                    actors, building, range, {tiles});
        check(!actual.exhausted && actual.path.size() == expected.size() &&
              std::equal(actual.path.begin(), actual.path.end(), expected.begin(),
                  [](LocalPathPoint a, LocalPathPoint b) {
                      return std::hypot(a[0]-b[0], a[1]-b[1]) < .00002f;
                  }), "Object approach follows the original waypoints to a reachable face");
    };
    // A herd member covers the regional waypoint outside the actual depot.
    verify({46.826305f,16.143637f},{47.5f,15.5f},{45,11,49,15},.35f,0.f,{45,13,49,15},
           {actor(47.47941f,15.39704f,.35f)},{{46.77941f,16.09704f},{47.23212f,16.146715f}});
    // A hunter reaches its prey by passing the near corner of a stationary herd member.
    verify({45.440922f,15.690516f},{47.469112f,15.345559f},
           actor(47.469112f,15.345559f,.35f),.2f,0.f,{45,13,49,15},
           {{45,11,49,15},actor(49.34556f,13.46911f,.35f),actor(46.835369f,15.311531f,.35f)},
           {{46.28537f,15.861531f},{47.469112f,15.831002f},{47.469112f,15.345559f}});
    // A worker leaving the depot can reach the last exit sample, but another worker
    // blocks the segment back to the stored regional waypoint (4abd88).
    verify({11.780248f,79.99189f},{11.5f,80.5f},{20,85,21,86},.2f,0.f,{12,80,14,83},
           {actor(11.758646f,80.39189f,.2f)},{{11.358646f,79.99189f},{11.346927f,80.13045f}},
           {9.2f,77.2f,13.8f,82.8f});
    // A worker and its regional destination are both inside the linked depot/herd hull.
    // The path outside it gets closer to the goal than the search along its interior faces.
    verify({11.346927f,80.130447f},{16.5f,84.5f},{20,85,21,86},.2f,0.f,{12,80,16,84},
           {actor(11.758646f,80.39189f,.2f),actor(11.64745f,81.000526f,.35f),
            actor(11.003031f,81.19855f,.2f),actor(16.31012f,81.83546f,.35f),
            actor(11.635266f,82.582336f,.2f),{12,80,16,84},
            actor(16.350506f,83.47213f,.35f),actor(16.351507f,84.35152f,.35f)},
           {{10.603031f,80.798546f},{10.603031f,81.59855f},{11.8f,84.2f},
            {15.801507f,84.90152f},{16.901506f,84.90152f}}, {9.2f,78.2f,18.8f,86.8f});
    // Herd approaches the occupied Command Center from a clear origin.
    verify({49.9049225f, 12.7701588f}, {49.5000000f, 13.5000000f}, {45,11,49,15},
           .35f, 0.f, {47,11,49,15}, {
               actor(48.9229546f, 10.6148119f, 0.35f),
               actor(48.8533249f, 10.0394230f, 0.20f),
               actor(49.3970413f, 13.4794083f, 0.35f),
           }, {{48.6970406f, 12.7794085f}});
    // A neighbor now covers the origin, forcing a diagonal escape.
    verify({49.7474289f, 12.7713661f}, {49.5000000f, 13.5000000f}, {45,11,49,15},
           .35f, 0.f, {47,11,49,15}, {
               actor(48.9229546f, 10.6148119f, 0.35f),
               actor(48.8533249f, 10.0394230f, 0.20f),
               actor(49.3455620f, 13.4691124f, 0.35f),
           }, {{49.1007118f, 12.5034876f}});
    // A carcass blocks the direct approach to the depot. The worker reaches its near corner in range.
    verify({49.959156f,13.351378f},{47,13},{45,11,49,15},.2f,.1f,{45,11,49,15},
           {actor(49.391197f,11.937990f,.35f),actor(49.330715f,12.751275f,.35f),
            actor(49.345562f,13.469112f,.35f),actor(46.835369f,15.311531f,.35f),
            actor(47.469112f,15.345559f,.35f)},{{49.895561f,14.019113f},{49.2f,15.2f}});
    // A carcass is outside the regional waypoint. The entrance at that waypoint keeps each hull turn.
    verify({40.5f,13.5f},{48.5f,15.5f},actor(49.345562f,13.469112f,.35f),.2f,0.f,{45,11,49,15},
           {actor(49.391197f,11.937990f,.35f),actor(49.330715f,12.751275f,.35f),{45,11,49,15},
            actor(49.959156f,13.351378f,.2f),actor(46.835369f,15.311531f,.35f),
            actor(47.469112f,15.345559f,.35f)},
           {{44.8f,15.2f},{46.28537f,15.861531f},{46.919113f,15.895559f},
            {48.019112f,15.895559f},{48.5f,15.5f}});
    // The next step uses an axial escape with the same building and waypoint.
    verify({49.6989250f, 12.7512751f}, {49.5000000f, 13.5000000f}, {45,11,49,15},
           .35f, 0.f, {47,11,49,15}, {
               actor(48.9229546f, 10.6148119f, 0.35f),
               actor(48.8533249f, 10.0394230f, 0.20f),
               actor(49.7360001f, 12.0580034f, 0.35f),
               actor(49.3455620f, 13.4691124f, 0.35f),
           }, {{48.9989243f, 12.7512751f}});
    // A worker approaches a different Command Center with a positive delivery range.
    verify({11.0480709f, 80.8853455f}, {14.0000000f, 82.0000000f}, {12,80,16,84},
           .2f, .1f, {12,80,16,84}, {
               actor(14.5000000f, 78.5000000f, 0.50f),
               actor(13.5000000f, 79.6056976f, 0.35f),
               actor(14.4792709f, 79.6036530f, 0.35f),
               actor(11.5641947f, 80.3919601f, 0.20f),
               actor(11.6274328f, 81.9487534f, 0.35f),
               actor(11.6474504f, 81.0005264f, 0.35f),
               actor(10.5000000f, 82.5000000f, 0.50f),
               actor(10.8560181f, 83.2120361f, 0.20f),
           }, {{11.1641951f, 79.9919586f}, {11.9641943f, 79.9919586f}});
    // A distant prey animal is in range of a corner on the stationary animal
    // occupying the requested coarse waypoint. The route ends at that corner.
    const std::vector<LocalPathRect> crowd{
        {45,11,49,15}, {47,9,48,10}, actor(43.18944f,12.74474f,.2f),
        actor(48.922955f,10.614812f,.35f)
    };
    verify({44.919605f,10.790303f}, {48.5f,10.5f}, actor(50.491825f,12.508092f,.35f),
           .2f, 1.5f, {45,11,49,13}, crowd,
           {{48.372955f,10.064812f},{49.472954f,10.064812f},{49.472954f,11.164812f}});
    auto waitingCrowd=crowd;
    waitingCrowd.push_back(actor(50.004658f,10.975130f,.35f));
    verify({45.801956f,10.604897f}, {49.933971f,13.065923f}, actor(49.933971f,13.065923f,.35f),
           .2f, 1.5f, {45,11,49,15}, waitingCrowd,
           {{48.372955f,10.064812f},{49.472954f,10.064812f},
            {50.554657f,10.425130f},{50.554657f,11.525130f}});
    // The hull of the Command Center, tree, hunter and livestock surrounds
    // this origin. The left-hand exit reaches the opposite building face.
    verify({46.683537f,10.419717f}, {49.397041f,13.479408f}, actor(49.397041f,13.479408f,.35f),
           .2f, 1.5f, {45,11,49,15},
           {actor(48.922955f,10.614812f,.35f),actor(48.853324f,10.039423f,.2f),
            {47,9,48,10},{45,11,49,15}},
           {{44.8f,10.799f},{44.8f,15.2f},{49.2f,15.2f}});
    // A worker approaches a carcass inside the hull of the depot and its herd.
    verify({11.5f,84.5f}, {11.6474504f,81.0005264f}, actor(11.6474504f,81.0005264f,.35f),
           .2f,.1f,{12,80,16,84},
           {actor(13.5f,79.605698f,.35f),actor(11.564209f,80.39196f,.2f),
            actor(11.164207f,80.35275f,.2f),actor(11.627441f,81.948715f,.35f),
            {10,82,11,83},{12,80,16,84},actor(10.856018f,83.212036f,.2f)},
           {{9.8f,83.2f},{9.8f,81.8f},{11.6474504f,81.0005264f}});
    // With six registered objects, the hunter reaches the carcass directly from the tree corner.
    const LocalPathPoint carcass{11.6474504f,81.0005264f};
    const auto foodRoute=localObjectApproachPath({11.5f,84.5f},carcass,{9.2f,79.2f,13.8f,86.8f},.2f,
        {actor(13.5f,79.605698f,.35f),{12,80,16,84},actor(11.1641951f,80.352745f,.2f),
         actor(11.6274328f,81.9487534f,.35f),{10,82,11,83},actor(11.234221f,82.714798f,.2f)},
        actor(carcass[0],carcass[1],.35f),.1f,{{10,82,11,83},{12,80,14,84}});
    check(foodRoute.path==std::vector<LocalPathPoint>{{9.8f,83.2f},{9.8f,81.8f},carcass},
          "The hunter approaches the carcass from the original near corner");
    // The carcass shares a hull with the depot. A partial inside route leaves the
    // worker out of range, but the exterior search can reach the western entrance.
    verify({15.5f,84.5f},carcass,actor(carcass[0],carcass[1],.35f),.2f,.1f,{12,80,16,84},
           {actor(14.479271f,79.603653f,.35f),actor(11.698881f,80.397202f,.2f),
            actor(11.627433f,81.948753f,.35f),actor(11.013628f,81.274826f,.2f),
            {10,82,11,83},{12,80,16,84},actor(16.351507f,84.351517f,.35f)},
           {{11.8f,84.200996f},{9.8f,83.2f},{9.8f,81.8f},{10.613628f,80.821396f},carcass},
           {9.2f,79.2f,17.8f,86.8f});
    // A carbon worker leaves the tree hull and enters the separate depot hull.
    verify({42.843063f,13.171530f},{47,13},{45,11,49,15},.2f,0.f,{45,11,49,15},
           {actor(43.189438f,12.744736f,.2f),{43,13,44,14}},
           {{42.799f,14.2f},{44.2f,14.2f},{47,13}});
    verify({51.156937f,13.171530f},{47,13},{45,11,49,15},.2f,0.f,{45,11,49,15},
           {actor(50.810562f,12.744736f,.2f),{50,13,51,14}},
           {{51.201f,14.2f},{49.8f,14.2f},{47,13}});
    // From the north, the original reverse search adds the depot's near-face midpoint.
    verify({47.171530f,8.843063f},{47,13},{45,11,49,15},.2f,0.f,{45,11,49,15},
           {actor(46.744736f,9.189438f,.2f),{47,9,48,10}},
           {{46.344736f,8.78844f},{46.344736f,9.589439f},{47,10.8f}});
    // The foundation is beyond this regional waypoint. Two stationary herd
    // animals block the waypoint, leaving a two-turn partial approach.
    verify({48.0782967f,15.397995f},{47.5f,15.5f},{36,11,38,13},.2f,.1f,{45,13,49,15},
           {{45,11,49,15},actor(49.34555f,13.46911f,.35f),actor(47.2321205f,16.1467152f,.35f),
            actor(47.4794083f,15.3970394f,.35f)},
           {{48.0294075f,15.94704f},{47.7821198f,15.94704f}});
    // A clear tile at the forest edge is inside the surrounding convex hull.
    // The original chooses different entry nodes when tile registration order changes.
    for (unsigned orientation=0;orientation<8;++orientation) {
        const auto place=[&](float x,float y) -> LocalPathPoint {
            if (orientation&1) x=30-x;
            if (orientation&2) y=30-y;
            if (orientation&4) std::swap(x,y);
            return {x,y};
        };
        std::vector<LocalPathRect> trees;
        constexpr const char *rows[]{"###","###","###","###","###","##.","...","##."};
        for (int y=0;y<8;++y) for (int x=0;x<3;++x) if (rows[y][x]=='#') {
            auto center=place(11.5f+x,10.5f+y);
            trees.push_back(actor(center[0],center[1],.5f));
        }
        std::sort(trees.begin(),trees.end(),[](auto a,auto b) {
            return std::pair{a[1],a[0]}<std::pair{b[1],b[0]};
        });
        const auto goal=place(13.5f,15.5f);
        const auto route=localObjectApproachPath(place(14.5f,12.5f),goal,{0,0,30,30},.25f,
            trees,{goal[0],goal[1],goal[0],goal[1]});
        std::vector<LocalPathPoint> expected;
        if (orientation==0 || orientation==1 || orientation==5)
            expected.push_back(place(14.25f,14.25f));
        expected.push_back(place(14.25f,15.25f));
        expected.push_back(goal);
        check(!route.exhausted && route.path==expected,"Scout joins the original exit route into the forest edge");
    }
    // 4aaa20 searches out of the occupied tree tile and joins a reachable entry to the forest.
    constexpr LocalPathPoint firstTurn[]{
        {8.7f,8.3f},{12.3f,8.4f},{10.8f,10.7f},{8.3f,11.3f},
        {11.3f,8.3f},{11.7f,11.3f},{9.2f,10.7f},{8.869672f,8.984836f}};
    for (int orientation=0;orientation<8;++orientation) {
        const auto place=[&](double x,double y) -> LocalPathPoint {
            if (orientation>=4) x=20-x;
            for (int turn=0;turn<orientation%4;++turn) {
                const double previous=x;
                x=20-y;
                y=previous;
            }
            return {float(x),float(y)};
        };
        std::vector<LocalPathRect> trees;
        constexpr const char *rows[]{"#####",".####","..###","..###","..###"};
        for (int y=0;y<5;++y) for (int x=0;x<5;++x) if (rows[y][x]=='#') {
            const auto center=place(8.5+x,5.5+y);
            trees.push_back(actor(center[0],center[1],.5f));
        }
        std::sort(trees.begin(),trees.end(),[](auto a,auto b) {
            return std::pair{a[1],a[0]}<std::pair{b[1],b[0]};
        });
        const auto start=place(8.13876,10.138786), goal=place(10.13876,7.138786);
        const auto ring=place(9.5844316,7.3683958);
        const auto approach=localObjectApproachPath(start,goal,{0,0,20,20},.3f,trees,
                                                    {goal[0],goal[1],goal[0],goal[1]},.5f);
        const auto near=[](LocalPathPoint a,LocalPathPoint b){return std::hypot(a[0]-b[0],a[1]-b[1])<.0001f;};
        if (orientation==7) {
            check(approach.path.empty(),"An exhausted reverse search falls through to the forest face");
            const auto hit=std::find_if(trees.begin(),trees.end(),[&](const auto &box){return localRectContains(box,goal);});
            check(hit!=trees.end(),"The wildlife destination lies inside a tree");
            const LocalRangeTarget target{*hit,.5f};
            const auto route=localExteriorSearch(start,goal,.3f,trees,local_exterior::buildHulls(trees,.3f),{},&target,&start);
            check(route.size()==1 && near(route.front(),firstTurn[orientation]),"The wildlife child stops at the original forest face");
        } else {
            check(approach.path.size()==2 && near(approach.path[0],firstTurn[orientation]) && near(approach.path[1],ring),
                  "The wildlife path joins the original forest entrance and ends on the last reachable ring sample");
        }

        // The wander target is clear, but the movers' expanded rectangles enclose it.
        const auto herd=[&](double x,double y,float radius){
            const auto center=place(x,y);
            return actor(center[0],center[1],radius);
        };
        std::vector<LocalPathRect> animals{herd(8.519226,7.564091,.5f),herd(10.442223,7.767284,.5f),
            herd(10.5,9.5,.3f),herd(9.5,11.5,.3f),herd(9.5,12.5,.3f),herd(12.5,12.5,.3f)};
        std::sort(animals.begin(),animals.end(),[](auto a,auto b){return std::pair{a[1],a[0]}<std::pair{b[1],b[0]};});
        const auto wander=place(10.5375671,8.8394241);
        const auto herdRoute=localObjectApproachPath(place(10.5375671,10.8394241),wander,{0,0,20,20},.5f,
            animals,{wander[0],wander[1],wander[0],wander[1]},.5f);
        constexpr LocalPathPoint entry[]{
            {9.61369f,10.23129f},{9.7f,11.3f},{10.3f,9.7f},{10.09481f,10.55778f},
            {10.38631f,10.23129f},{9.90519f,10.55778f},{9.7f,9.7f},{10.3f,11.3f}};
        constexpr LocalPathPoint sample[]{
            {9.61369f,9.22211f},{10.77789f,11.46145f},{10.38631f,10.77789f},{8.83942f,10.46243f},
            {10.38631f,9.22211f},{11.16058f,10.46243f},{9.61369f,10.77789f},{9.22211f,11.46145f}};
        const bool reached=orientation==3 || orientation==5;
        check(herdRoute.path.size()==(reached ? 3u : 2u) && near(herdRoute.path[0],entry[orientation]) &&
              near(herdRoute.path[1],sample[orientation]) && (!reached || near(herdRoute.path.back(),wander)),
              "A ranged wildlife child reaches the clear point only when its final segment clears the herd");
    }
    for (float x:{9.26f,9.27f}) {
        const LocalPathPoint start{7.252068f,11.743462f},goal{x,11.743462f};
        const auto peer=actor(8.810783f,11.982513f,.3f);
        const auto route=localObjectApproachPath(start,goal,{5,9,13,15},.3f,{peer},
                                                  {goal[0],goal[1],goal[0],goal[1]},.5f);
        const auto near=[](LocalPathPoint a,LocalPathPoint b){return std::hypot(a[0]-b[0],a[1]-b[1])<.0001f;};
        check(route.path.size()==(x==9.26f ? 1u : 2u) && near(route.path[0],{8.210783f,11.382513f}),
              "A point within half a mover radius of a peer uses the peer's face as its range target");
        if (x==9.27f)
            check(near(route.path.back(),{8.8457365f,11.3191986f}),
                  "Moving the goal beyond the face margin retains the original point-range waypoint");
    }
    const auto groups=localObstacleComponents({{0,0,2,4},{1,3,5,4},{2.5f,2,3,2.4f},{4.8f,0,5,.3f}});
    check(groups.size()==2 && groups[0]==std::vector<size_t>{0,1,2} && groups[1]==std::vector<size_t>{3},
          "Merged convex footprints absorb a covered object and preserve a separate corner");
    {
        // Two dense strips join at the far end. Their new hull spans the gap
        // and absorbs the isolated footprint, but not the one outside.
        std::vector<LocalPathRect> strips{{12,3,13,4},{12,8,13,9}};
        for (int i=0;i<32;++i) {
            const float x=float(i);
            strips.push_back({x,0,x+1,1});
            strips.push_back({x,6,x+1,7});
        }
        strips.push_back({31,1,32,6});
        std::vector<size_t> joined{0};
        for (size_t i=2;i<strips.size();++i) joined.push_back(i);
        const auto components=localObstacleComponents(strips);
        check(components.size()==2 && components.front()==joined && components.back()==std::vector<size_t>{1},
              "A late bridge merges both obstacle strips and preserves original registration order");
        const auto lines=localObstacleComponents({{1,1,1,5},{1,3,5,3},{2,2,2.5f,3.5f},{4,4,5,5}});
        check(lines==std::vector<std::vector<size_t>>{{0,1,2},{3}},
              "Intersecting line obstacles retain their endpoints when forming a polygon");
    }
    // The trees and cliffs enclose a clear point on the edge of the destination hull.
    const std::vector<LocalPathRect> forestEdge{
        {66,57,67,58},{68,58,69,59},{69,59,70,60},{62,60,63,61},{63,61,64,62},
        {64,61,65,62},{65,61,66,62},{66,61,67,62},{67,61,68,62},{69,61,70,62},
        {70,60,72,63},{72,60,75,63}};
    const auto scoutRoute=localObjectApproachPath({64.5f,56.5f},{72.5f,59.5f},{62,54,75,62},.25f,
        forestEdge,{72.5f,59.5f,72.5f,59.5f},0.f,{},LocalApproachStart::Exterior);
    check(scoutRoute.path==std::vector<LocalPathPoint>{{67.25f,56.75f},{72.5f,59.5f}},
          "The scout reaches the open point directly after rounding the forest");
    {
        const LocalPathRect depot{45,11,49,15};
        const std::vector<LocalPathRect> crowd{actor(49.8807144f,12.4580708f,.2f),
                                               actor(49.3024597f,13.3261738f,.2f)};
        const std::vector<LocalPathRect> expanded{{49.4807129f,12.0580711f,50.2807159f,12.8580704f},
                                                   {48.9024582f,12.9261742f,49.7024612f,13.7261734f}};
        const auto route=localObjectApproachPath({48.5f,8.5f},{49.5f,13.5f},
            {44.2f,4.2f,53.8f,17.8f},.2f,crowd,depot,0.f,{depot},LocalApproachStart::Any,expanded);
        check(route.path==std::vector<LocalPathPoint>{{50.2807159f,12.0580711f},
                  {50.2807159f,12.8580704f},{49.6530724f,14.2181854f},{49.6530724f,13.8695517f}},
              "A ray starting on a rounded sloping face reaches the far exit toward the depot");
    }
    {
        const std::vector<LocalPathRect> peers{actor(41.4329185f,28.4925079f,.5f),
                                              actor(40.5f,29.5f,.5f),actor(42.5f,30.5f,.3f)};
        const auto route=localObjectApproachPath({40.3688240f,28.0795097f},{41.5f,29.5f},
            {38.5f,26.5f,43.5f,31.5f},.5f,peers,{41.5f,29.5f,41.5f,29.5f},.5f);
        check(route.path==std::vector<LocalPathPoint>{{40.4329185f,27.4925079f},
                  {42.4329185f,27.4925079f},{42.4329185f,29.4925079f}},
              "The animal compares interior travel costs after storing each ray endpoint");
    }
    {
        const LocalPathPoint start{30.7652969f,84.6111221f},goal{30.7652969f,81.6111221f};
        const LocalPathRect peer{30.1857529f,81.0174484f,31.1857529f,82.0174484f};
        const std::vector<LocalPathRect> crowd{peer,{31.1636429f,84.0215912f,32.1636429f,85.0215912f}};
        const LocalPathRect limits{28.5f,79.5f,32.5f,86.5f};
        const auto point=localObjectApproachPath(start,goal,limits,.5f,crowd,
                                                {goal[0],goal[1],goal[0],goal[1]},.5f);
        const auto object=localObjectApproachPath(start,goal,limits,.5f,crowd,peer,.5f);
        check(point.partial && !object.partial && point.path==object.path && point.path.size()==2 &&
              point.path.back()==LocalPathPoint{31.6857529f,82.5174484f},
              "Reaching a nearby actor completes an explicit object order and leaves a point order partial");
    }
    {
        const LocalPathPoint start{31.8563938f,78.4947357f},goal{30.5f,82.5f};
        const std::vector<LocalPathRect> crowd{actor(30.5181427f,82.8853989f,.5f),
                                              actor(31.6082783f,84.5318527f,.5f)};
        const auto route=localObjectApproachPath(start,goal,{26,74,37,88},.5f,crowd,
            {goal[0],goal[1],goal[0],goal[1]},.5f);
        check(route.partial && !route.exhausted &&
              route.path==std::vector<LocalPathPoint>{{31.5181427f,81.8853989f}},
              "A point inside a blocking animal stops at the first corner in range of its footprint");
    }
    {
        const LocalPathPoint start{42.5246544f,31.8497734f},goal{40.5246544f,28.8497734f};
        const LocalPathRect terrain{40,26,42,28};
        const std::vector<LocalPathRect> expanded{{39.5f,25.5f,42.5f,28.5f},
            {39.7471733f,27.9823589f,41.7471733f,29.9823589f},
            {38.5333138f,29.0911674f,40.5333138f,31.0911674f},
            {41.7000008f,29.7000008f,43.2999992f,31.2999992f}};
        auto faces=expanded;
        for (auto &box:faces) box={box[0]+.5f,box[1]+.5f,box[2]-.5f,box[3]-.5f};
        const auto route=localObjectApproachPath(start,goal,{36.5f,24.5f,46.5f,34.5f},.5f,
            faces,{goal[0],goal[1],goal[0],goal[1]},.5f,{terrain},LocalApproachStart::Any,expanded);
        check(route.partial && !route.exhausted && route.path==std::vector<LocalPathPoint>{
              {38.5333138f,31.0911674f},{38.5333138f,29.0911674f},{39.5246544f,28.8497734f}},
              "Clipping the blocked last segment of a wildlife route preserves its partial result");
    }
    const auto blocked = localObjectApproachPath({5,5}, {6,6}, {0,0,10,10}, .2f,
                                                  {{4,4,7,7}}, {5.9f,5.9f,6.1f,6.1f});
    check(blocked.exhausted && blocked.path.empty(), "A fully covered escape ring exhausts the search");
    const auto outside = localObjectApproachPath({2,2}, {6,6}, {0,0,10,10}, .2f,
                                                  {{4,4,7,7}}, {5.9f,5.9f,6.1f,6.1f});
    check(!outside.exhausted && outside.path.empty(), "An exterior origin falls through to the other planners");
}
