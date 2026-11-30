// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <array>
#include <cmath>
#include <optional>

namespace swgb {

// 558810 enumerates on the original map axes. The placement callback receives
// each attempted point, including all four offsets from a given perimeter slot.
template<class CanPlace,class HasWall,class Occupancy>
std::optional<std::array<float,2>> productionExit(
    std::array<float,2> center,std::array<float,2> buildingRadius,
    std::array<float,2> unitRadius,std::optional<std::array<float,2>> rally,
    CanPlace canPlace,HasWall hasWall,Occupancy occupancy) {
    using Point=std::array<float,2>;
    const auto [cx,cy]=center;
    const auto [rx,ry]=buildingRadius;
    const float sx=unitRadius[0]*2.f+.1f, sy=unitRadius[1]*2.f+.1f;
    const float left=cx-(rx+sx),right=cx+(rx+sx);
    const float top=cy+(ry+sy),bottom=cy-(ry+sy);
    const bool nw=hasWall(int(left),int(top-1)) && hasWall(int(left+1),int(top));
    const bool ne=hasWall(int(right-1),int(top)) && hasWall(int(right),int(top-1));
    const bool se=hasWall(int(right),int(bottom+1)) && hasWall(int(right-1),int(bottom));
    const bool sw=hasWall(int(left+1),int(bottom)) && hasWall(int(left),int(bottom+1));
    std::optional<Point> result;
    auto test=[&](float x,float y) {
        if (!canPlace(x,y)) return false;
        result=Point{x,y};
        return true;
    };
    auto quad=[&](float x,float y) {
        return test(x,y) || test(x,y-sy) || test(x+sx,y-sy) || test(x+sx,y);
    };
    auto east=[&](float start,float end,float y) {
        for(float x=start;x<end;x+=sx) if(quad(x,y)) return true;
        return false;
    };
    auto south=[&](float x,float start,float end) {
        for(float y=start;y>end;y-=sy) if(quad(x,y)) return true;
        return false;
    };
    const float dx=rally ? (*rally)[0]-cx : 0,dy=rally ? (*rally)[1]-cy : 0;
    const bool vertical=std::abs(dx)<=std::abs(dy);
    const float topSplit=left+rx*1.25f, westSplit=top-ry*1.25f;
    for(int pass=rally ? 0 : 1;pass<=1;++pass) {
        const bool north=pass || (vertical && dy>0),southward=pass || (vertical && dy<0);
        const bool west=pass || (!vertical && dx<0),eastward=pass || (!vertical && dx>0);
        if (!nw && north && (pass || dx<0) && east(left,topSplit,top)) return result;
        if (!nw && west && (pass || dy>0) && south(left,top,westSplit)) return result;
        if (!nw && !ne && north && east(topSplit,right,top)) return result;
        if (!nw && !sw && west && south(left,westSplit,bottom)) return result;
        if (!ne && eastward && (pass || dy>0) && south(right,top,top-ry)) return result;
        if (!ne && !se && eastward && south(right,top-ry,bottom)) return result;
        if (!sw && southward && (pass || dx<0) && east(left,left+rx,bottom)) return result;
        if (!sw && !se && southward && east(left+rx,right,bottom)) return result;
        if (pass && rally && ne && sw && !se) {
            for(float x=right;x>right-rx;x-=sx) if(quad(x,bottom)) return result;
            for(float y=bottom;y<bottom+ry;y+=sy) if(quad(right,y)) return result;
        }
    }

    // One-tile spacing along the outside edge, then the innermost edge.
    const float x0=cx-(rx+.5f),x1=cx+(rx+.5f),y0=cy-(ry+.5f),y1=cy+(ry+.5f);
    for(float x=x0+1;x<x1;x+=1) if(test(x,y1)) return result;
    for(float y=y1-1;y>y0;y-=1) if(test(x1,y)) return result;
    for(float x=x1-1;x>x0;x-=1) if(test(x,y0)) return result;
    for(float y=y0+1;y<y1;y+=1) if(test(x0,y)) return result;

    // 559c60 retains the least crowded registered tile when all four
    // positions are occupied. An empty tile ends the search immediately.
    unsigned least=255;
    auto inner=[&](float x,float y) {
        if (quad(x,y)) return true;
        const auto count=occupancy(int(x),int(y));
        if (count<least) {
            least=count;
            result=Point{x,y};
        }
        return count==0;
    };
    for(float x=x0+1;x<=x1-1;x+=1) if(inner(x,y1-1)) return result;
    for(float y=y1-2;y>=y0+1;y-=1) if(inner(x0+1,y)) return result;
    for(float y=y1-2;y>=y0+1;y-=1) if(inner(x1-1,y)) return result;
    for(float x=x0+2;x<=x1-1;x+=1) if(inner(x,y0+1)) return result;
    return result;
}

}
