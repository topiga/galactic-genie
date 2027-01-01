// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include "minimap_view.h"

namespace swgb {
// Fixed-size Diplomacy sheet, centered at every desktop resolution.
struct DiplomacyLayout {
    int x,y;
    DiplomacyLayout(int width,int height):x(width/2-370),y(height/2-232) {}
    static constexpr int columns[]={536,585,632,683};
    static constexpr int resources[]={1,0,3,2};
    static constexpr int rowY(int row) { return 131+30*row; }
    static constexpr int footerX(int index) { return 34+232*index; }
    static constexpr int footerY=418;
};
// GAME.SIN (interface resource 53290). Non-stock widths retain the scaled
// compact layout, including the 960x544 desktop default.
inline bool hasLargeHud(int width) { return width==1024 || width==1280; }

inline float classicHudHeight(int width,bool legacy=false) {
    if(legacy) return 170.f*width/800;
    return width==1024?200.f:width==1280?250.f:170.f*width/800;
}

struct ClassicHudLayout {
    float scale,top;
    int skinBase=51100,minimapSheet=50788;
    float gridX=6,gridY=3,pitch=41;
    float mapX=586,mapY=98,rx=133,ry=67;
    // Popup Help frames include a transparent tail. Only the round
    // control at the top is interactive, leaving the map below usable.
    float helpX=680,helpY=38,helpSize=25;
    bool idleHit(float px,float py) const {
        return px>=idleX && px<idleX+idleSize && py>=idleY && py<idleY+idleSize;
    }
    bool helpHit(float px,float py) const {
        const float radius=helpSize/2;
        const float dx=px-helpX-radius,dy=py-helpY-radius;
        return dx*dx+dy*dy<=radius*radius;
    }
    // GAME.SIN boxes include long decorative leads. Use the round ends
    // for hit testing, so the transparent part never intercepts the map.
    enum MapButton { Advanced, Normal, Combat, Economic, Terrain, Flare, Statistics, ButtonCount };
    struct MapControl { int frame, label, x, y, inset, diameter; int clipLeft=0, clipWidth=240; };
    MapControl mapControl(int index) const {
        static constexpr MapControl controls[3][ButtonCount]={
            {{14,4128,516,39,136,25},{8,40050,631,133,22,25},{4,40051,672,113,21,25,1,45},
             {10,40053,679,133,0,25},{18,40049,495,133,0,25,0,46},{2,4140,454,40,0,42},{6,4116,682,59,12,25}},
            {{14,4128,698,42,149,29},{8,40050,816,153,29,30},{4,40051,869,131,22,30},
             {10,40053,874,154,0,30},{18,40049,661,154,0,30,1,51},{2,4140,621,42,0,47},{6,4116,877,62,16,30}},
            {{14,4128,865,68,206,30},{8,40050,1036,194,34,30},{4,40051,1087,172,31,30},
             {10,40053,1100,193,0,30},{18,40049,833,193,0,30},{2,4140,783,69,0,47},{6,4116,1100,89,18,30}}
        };
        return controls[minimapSheet-50788][index];
    }
    int mapControlAt(float px,float py,bool advanced) const {
        for(int i=0;i<(advanced?ButtonCount:1);++i) {
            const auto c=mapControl(i);
            const float radius=c.diameter*.5f;
            const float dx=px-c.x-c.inset-radius,dy=py-c.y-radius;
            if(dx*dx+dy*dy<=radius*radius)return i;
        }
        return -1;
    }
    float idleX=450,idleY=116,idleSize=42;
    float sideX=743,menuY=37,objectivesY=62,chatY=87,diplomacyY=112,treeY=137;
    float ageX=353,ageY=4,inventoryY=6;
    std::array<float,5> inventoryRight={503,574,645,716,787};
    // Keep portrait, queue and garrison cells at their natural size inside
    // the larger object panels. All their hit tests use the same inset.
    float panelX=0,panelY=0;
    // The single-object readout has its own anchor, separate from the
    // clickable queue, garrison and multi-selection grids.
    float infoX=0,infoY=0;
    ClassicHudLayout(int w,int h,bool legacy=false):
        scale(!legacy && hasLargeHud(w)?1.f:w/800.f),top(h-classicHudHeight(w,legacy)) {
        if(legacy) return;
        if(w==1024) {
            skinBase=51120;minimapSheet=50789;
            gridX=16;gridY=18;pitch=42;
            mapX=770;mapY=113;rx=163;ry=82;
            helpX=876;helpY=41;helpSize=30;
            idleX=615;idleY=137;idleSize=47;
            sideX=959;menuY=49;objectivesY=76;chatY=101;diplomacyY=128;treeY=154;
            ageX=475;ageY=4;inventoryRight={679,757,837,915,994};
            panelX=66;panelY=15;
            infoX=70;infoY=8;
        } else if(w==1280) {
            skinBase=51140;minimapSheet=50790;
            gridX=27;gridY=29;pitch=51;
            mapX=966;mapY=145;rx=197;ry=99;
            helpX=1099;helpY=69;helpSize=30;
            idleX=780;idleY=179;idleSize=47;
            sideX=1206;menuY=67;objectivesY=96;chatY=125;diplomacyY=153;treeY=183;
            ageX=585;ageY=11;inventoryY=14;inventoryRight={849,948,1047,1144,1240};
            panelX=139;panelY=40;
            infoX=130;infoY=29;
        }
    }
    float x(float v) const {return v*scale;}
    float y(float v) const {return top+v*scale;}
    int slot(float px,float py) const {
        const float dx=px/scale-gridX,dy=(py-top)/scale-gridY;
        if(dx<0 || dy<0 || dx>=4*pitch || dy>=4*pitch ||
           std::fmod(dx,pitch)>=41 || std::fmod(dy,pitch)>=41) return -1;
        return int(dy/pitch)*4+int(dx/pitch);
    }
    bool cameraPoint(float px,float py,int size,float &tx,float &ty,const MinimapView *view) const {
        if(!view)return mapPoint(px,py,size,tx,ty);
        const float u=px/scale-mapX+rx,v=(py-top)/scale-mapY+ry;
        if(!(u>=0 && u<2*rx && v>=0 && v<2*ry))return false;
        MinimapView::Point tile;
        if(!view->pick(int(u),int(v),tile))return false;
        tx=tile.y+.5f;
        ty=size-tile.x-.5f;
        return true;
    }
    bool mapPoint(float px,float py,int size,float &tx,float &ty) const {
        const float dx=(px/scale-mapX)/rx,dy=((py-top)/scale-mapY)/ry;
        if(std::abs(dx)+std::abs(dy)>1) return false;
        tx=std::clamp((dy+1+dx)*size/2,0.f,size-0.001f);
        ty=std::clamp((dy+1-dx)*size/2,0.f,size-0.001f);
        return true;
    }
    std::array<float,2> markerOrigin(float tx,float ty,int size,const MinimapView *view,int inset=0) const {
        if(!view)return project(tx,ty,size);
        const auto center=view->center(int(size-ty),int(tx));
        return {x(mapX-rx+center.x-inset),y(mapY-ry+center.y-inset)};
    }
    std::array<float,2> project(float tx,float ty,int size) const {
        return {x(mapX+(tx-ty)*rx/size),y(mapY+((tx+ty)/size-1)*ry)};
    }
};
}
