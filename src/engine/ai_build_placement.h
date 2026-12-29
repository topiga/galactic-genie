// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "ai_prefab_grid.h"
#include <cmath>
#include <cstdint>
#include <optional>
namespace swgb {
struct AiBuildPlacementResult {
    int x=-1, y=-1, score=-1;
};
struct AiBuildScan {
    AiBuildPlacementResult best;
    int nextX=-1;
};
struct AiBuildSearch {
    std::optional<AiBuildPlacementGrid> grid;
    AiBuildScan scan;
    int sequence=-1,originX=0,originY=0,extent=0;
    enum class Stage {Resources,Terrain,OwnedBuildings,KnownBuildings,Walls,Complete};
    Stage stage=Stage::Resources;
    size_t bucket=0,record=0;
    int terrainColumn=-1;
};
inline bool aiBuildingPlacementScanSupported(int category) {
    return category==1 || category==2 || category==8 || category==10 ||
           category==11 || category==13 || category==15 || category==16;
}
// Original 588b30 exhaustive site scan.
// The caller supplies the prepared score grid, search bounds and master placement validator.
// Validator receives half-tile coordinates even for an even-sized footprint;
// final result allocation converts even-sized footprints to integer positions.
template<class Grid, class Random, class Blacklisted, class Validator, class PlannedNearby,class Expired>
AiBuildPlacementResult aiScanBuildingPlacement(int category,int mapWidth,int mapHeight,
    int minX,int minY,int maxX,int maxY,int originX,int originY,int footprint,
    Grid grid,Random random,Blacklisted blacklisted,Validator valid,PlannedNearby plannedNearby,
    AiBuildScan &scan,Expired expired) {
    auto &best=scan.best;
    if(footprint<=0 || mapWidth<=0 || mapHeight<=0 ||
       !aiBuildingPlacementScanSupported(category))return best;
    const bool resourceDepot=category==1 || category==2 || category==11 || category==13;
    const int margin=(resourceDepot || category==15 || category==16)?1:0;
    const int half=footprint/2;
    const int first=scan.nextX<0?minX:scan.nextX;
    for(int x=first;x<=maxX;++x) {
        if(x!=first && expired()){scan.nextX=x;return best;}
        for(int y=minY;y<=maxY;++y) {
            const int left=x-half-margin,top=y-half-margin;
            const int right=x+half-(footprint%2==0)+margin,bottom=y+half-(footprint%2==0)+margin;
            if(left<0 || top<0 || right>=mapWidth || bottom>=mapHeight)continue;
            int score=0;bool blocked=false;
            for(int gx=left;gx<=right && !blocked;++gx)for(int gy=top;gy<=bottom;++gy) {
                const auto value=grid(gx,gy);
                if(value==255){blocked=true;break;}
                score+=value;
            }
            if(blocked)continue;
            if((category==15 || category==16) && plannedNearby(x,y,footprint))score/=10;
            if(resourceDepot) {
                //589b5c/58f190: same-prototype status1 planned-position records
                // within an inclusive10-tile square reduce preference. Registration
                // also creates these records; they are distinct from failed/status2
                // positions and must not be inferred only from live buildings.
                if(plannedNearby(x,y,10))score/=10;
                const int64_t dx=int64_t(originX)-x,dy=int64_t(originY)-y;
                const int distance=int(std::sqrt(double(dx*dx+dy*dy)));
                if(distance>10) {
                    const int reduced=score-(distance-10)/5;
                    //588ceb computes this from the actual, unexpanded footprint.
                    if(reduced>int64_t(footprint)*footprint*60)score=reduced;
                }
            }
            bool replace=best.score<0 || score>best.score;
            if(score==best.score) {
                const auto distance=[&](int px,int py) {
                    const int64_t dx=int64_t(originX)-px,dy=int64_t(originY)-py;
                    return dx*dx+dy*dy;
                };
                const auto difference=distance(x,y)-distance(best.x,best.y);
                replace=difference>-2 && difference<2 ? random(x,y)%2!=0 : difference<0;
            }
            // The original consumes tie RNG before blacklist/placement rejection.
            if(replace && !blacklisted(x,y) && valid(float(x)+0.5f,float(y)+0.5f))
                best={x,y,score};
        }
    }
    scan.nextX=-1;
    return best;
}
template<class Grid,class Random,class Blacklisted,class Validator,class PlannedNearby>
AiBuildPlacementResult aiScanBuildingPlacement(int category,int mapWidth,int mapHeight,
    int minX,int minY,int maxX,int maxY,int originX,int originY,int footprint,
    Grid grid,Random random,Blacklisted blacklisted,Validator valid,PlannedNearby plannedNearby) {
    AiBuildScan scan;
    return aiScanBuildingPlacement(category,mapWidth,mapHeight,minX,minY,maxX,maxY,originX,originY,
        footprint,grid,[&](int,int){return random();},blacklisted,valid,plannedNearby,scan,[]{return false;});
}
template<class Grid, class Random, class Blacklisted, class Validator>
AiBuildPlacementResult aiScanPrefabPlacement(int mapWidth,int mapHeight,
    int minX,int minY,int maxX,int maxY,int originX,int originY,int footprint,
    Grid grid,Random random,Blacklisted blacklisted,Validator valid) {
    return aiScanBuildingPlacement(10,mapWidth,mapHeight,minX,minY,maxX,maxY,
        originX,originY,footprint,grid,random,blacklisted,valid,
        [](int,int,int){return false;});
}
} // namespace swgb
