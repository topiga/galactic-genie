// SPDX-License-Identifier: GPL-3.0-or-later
#include "../src/engine/ai_build_placement.h"
#include <cassert>
#include <iostream>
#include <utility>
#include <vector>
// Independent original588b30 scan controls retained in
// build-placement-scan-controls-2026-11-18.json. Grid and master callbacks were
// controlled in that executable, not claimed to be original grid preparation.
int main() {
    using P=std::pair<int,int>;
    auto run=[](int footprint,int draw,int rejection,int edge,int scoreBoost) {
        int draws=0;std::vector<P> checks;
        const auto result=swgb::aiScanPrefabPlacement(64,64,edge?0:2,edge?0:2,
            edge?2:4,edge?2:4,edge?0:3,edge?0:3,footprint,
            [&](int x,int y){return rejection==2 && P(x,y)==P(3,3)?255:
                scoreBoost && P(x,y)==P(4,4)?9:1;},
            [&]{++draws;return draw;},
            [&](int x,int y){return rejection==3 && P(x,y)==P(3,3);},
            [&](float x,float y){assert(x-int(x)==0.5f && y-int(y)==0.5f);
                checks.emplace_back(int(x),int(y));return rejection!=1 || checks.back()!=P(3,3);});
        if(edge){assert(result.x==0 && result.y==0 && draws==2);assert(checks==std::vector<P>({{0,0}}));}
        else if(scoreBoost){assert(result.x==4 && result.y==4 && result.score==9);}
        else if(draw){assert(result.x==4 && result.y==4 && draws==8 && checks.size()==9);}
        else if(rejection){assert(result.x==2 && result.y==2 && draws==7);
            assert(checks== (rejection==1?std::vector<P>{{2,2},{3,3}}:std::vector<P>{{2,2}}));}
        else {assert(result.x==3 && result.y==3 && result.score==footprint*footprint && draws==5);
            assert(checks==std::vector<P>({{2,2},{3,3}}));}
    };
    run(1,0,0,0,0);run(1,1,0,0,0);run(2,0,0,0,0);run(3,0,0,0,0);
    run(1,0,1,0,0);run(1,0,2,0,0);run(1,0,0,1,0);run(1,0,3,0,0);run(1,0,0,0,1);
    // Two legal prefab footprints score 480 and lie at squared distance 10 from the center.
    const auto tiedPrefabs=[](int tieDraw,bool allowSecond) {
        const P first{4,6}, second{8,10};
        int draws=0;
        std::vector<P> checked;
        const auto site=swgb::aiScanPrefabPlacement(16,16,0,0,15,15,7,7,2,
            [&](int x,int y) {
                for(auto [cx,cy]:{first,second})
                    if(x>=cx-1 && x<=cx && y>=cy-1 && y<=cy)return 120;
                return 255;
            },[&]{++draws;return tieDraw;},[](int,int){return false;},
            [&](float x,float y) {
                checked.emplace_back(int(x),int(y));
                return checked.back()==first || allowSecond;
            });
        const bool trySecond=tieDraw%2!=0;
        assert(draws==1 && site.score==480);
        assert(checked==(trySecond?std::vector<P>{first,second}:std::vector<P>{first}));
        assert(P(site.x,site.y)==(trySecond && allowSecond?second:first));
    };
    tiedPrefabs(452,true);
    tiedPrefabs(6703,true);
    tiedPrefabs(6703,false);
    // 589740 always scans the first column. A deadline of 1000 at time 1000
    // saved best (2,2), score 1 and next column 3 in the original control.
    swgb::AiBuildScan scan;
    std::vector<P> ties;
    const auto slice=[&](bool expired) {
        return swgb::aiScanBuildingPlacement(10,64,64,2,2,4,4,3,3,1,
            [](int,int){return 1;},[&](int x,int y){ties.emplace_back(x,y);return 0;},[](int,int){return false;},
            [](float,float){return true;},[](int,int,int){return false;},scan,[&]{return expired;});
    };
    auto partial=slice(true);
    assert(scan.nextX==3 && partial.x==2 && partial.y==2 && partial.score==1);
    assert((ties==std::vector<P>{{2,3},{2,4}}));
    auto complete=slice(false);
    assert(scan.nextX==-1 && complete.x==3 && complete.y==3 && complete.score==1);
    assert((ties==std::vector<P>{{2,3},{2,4},{3,2},{3,4},{4,3}}));
    std::cout<<"AI prefab placement checks passed\n";
}
