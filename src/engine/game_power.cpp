// SPDX-License-Identifier: GPL-3.0-or-later
#include "game.h"
#include "ai_power_field.h"
#include "ai_conversion_eligibility.h"

namespace swgb {
void Game::refreshPowerFields() {
    powerTiles_.clear();
    detectorTiles_.clear();
    shieldTiles_.clear();
    fieldAllies_.fill(0);
    if(mapSize_<=0)return;
    powerTiles_.assign(size_t(mapSize_)*size_t(mapSize_),0);
    detectorTiles_.assign(powerTiles_.size(),0);
    shieldTiles_.assign(powerTiles_.size(),0);
    for(size_t viewer=1;viewer<=players_.size() && viewer<=8;++viewer)
        for(size_t emitter=0;emitter<players_.size() && emitter<8;++emitter)
            if(emitter+1==viewer || players_[emitter].diplomacy[viewer]==0)
                fieldAllies_[viewer]|=uint8_t(1u<<emitter);
    //61ef05 clears the field once before the world's per-owner updates. This
    // snapshot must not be refreshed lazily by queries or while paused.
    for(const auto &source:objects_) {
        if(!source.unit || source.player<1 || source.player>8 ||
           source.updateOwner<0 || source.updateList!=0)continue;
        const int state=source.active && !source.underConstruction && !source.resourceDeathState?2:0;
        const bool contained=source.garrisonedInId>=0;
        const int radius=originalPowerRadius(source.unit->id,source.unit->cls,contained,state,
            playerAttribute(source.player,18),playerAttribute(source.player,30));
        const int cls=source.unit->cls;
        const bool detector=state==2 && ((source.unit->trait&8) ||
            ((cls==50 || cls==51) && playerAttribute(source.player,58)>0) ||
            ((cls==11 || cls==13 || cls==15 || cls==16) && playerAttribute(source.player,23)>0));
        if(!radius && !detector)continue;
        const Object *center=&source;
        if(contained) {
            center=findObject(uint32_t(source.garrisonedInId));
            if(!center)continue;
        }
        const uint16_t bit=uint16_t(1u<<(source.player-1));
        if(radius)forEachOriginalPowerTile(mapSize_,mapSize_,float(mapSize_)-center->y,center->x,radius,
            [&](int x,int y){powerTiles_[size_t(mapSize_-1-x)*mapSize_+y]|=bit;});
        // 61f279 selects sight family 0, radius 10, for every detector.
        if(detector)forEachOriginalPowerTile(mapSize_,mapSize_,float(mapSize_)-center->y,center->x,10,
            [&](int x,int y){detectorTiles_[size_t(mapSize_-1-x)*mapSize_+y]|=uint8_t(bit);});
    }
    // 61f3b4 makes a second pass so generators see the completed power field.
    for(auto &source:objects_) {
        source.shieldFieldGraphic=-1;
        if(!source.unit || !source.active || source.underConstruction || source.resourceDeathState ||
           source.updateOwner<0 || source.updateList!=0 || source.player<1 || source.player>8)continue;
        const bool mobile=source.unit->cls==57;
        if(source.unit->id==335) {
            if(!isPowered(source,true))continue;
        } else if(!mobile || source.garrisonedInId>=0)continue;
        // Stock high-detail single player selects the animated mobile ring at 61f4b5.
        source.shieldFieldGraphic=mobile ? (assets_.dat().graphic(10284) ? 10284 : 5033) :
                                          source.unit->garrisonGraphic;
        const float range=playerAttribute(source.player,mobile ? 29 : 24);
        if(!(range>=1.f))continue;
        const Object *center=source.garrisonedInId<0 ? &source : findObject(uint32_t(source.garrisonedInId));
        if(center)forEachOriginalPowerTile(mapSize_,mapSize_,float(mapSize_)-center->y,center->x,
            int(std::min(range,20.f)),[&](int x,int y){
                shieldTiles_[size_t(mapSize_-1-x)*mapSize_+y]|=uint8_t(1u<<(source.player-1));
            });
    }
}

// 41c530 queries virtual 48 before checking weapon and target classes.
bool Game::concealedFrom(int viewer,const Object &target) const {
    const auto &unit=*target.unit;
    if(!(unit.trait&4) && !((unit.cls==64 || aiConversionSourceVirtual34(unit.id,unit.copyId)) &&
        playerAttribute(target.player,56)>0))return false;
    if(target.attackTargetId || target.conversionTargetId || target.attackGroundActive ||
       objectGraphic(target,unit)==unit.dyingGraphic)return false;
    if(viewer<1 || viewer>8)return true;
    const size_t tile=fieldTile(target);
    if(tile>=detectorTiles_.size())return true;
    // 48f810 uses opposing detector bits when the target owner queries its own status.
    const uint8_t allies=fieldAllies_[size_t(viewer)];
    return !(detectorTiles_[tile] & (viewer==target.player ? uint8_t(~allies) : allies));
}

bool Game::requiresPower(const Object &building) const {
    if(!building.unit)return false;
    if(building.annexParentId) {
        const auto *parent=findObject(building.annexParentId);
        if(parent && parent!=&building)return requiresPower(*parent);
    }
    return originalBuildingRequiresPower(building.unit->id);
}

size_t Game::fieldTile(const Object &object) const {
    const Object *center=object.garrisonedInId<0 ? &object : findObject(uint32_t(object.garrisonedInId));
    if(!center)return size_t(-1);
    const float x=float(mapSize_)-center->y,y=center->x;
    if(!(x>=0 && x<mapSize_ && y>=0 && y<mapSize_))return size_t(-1);
    return size_t(mapSize_-1-int(x))*mapSize_+int(y);
}

bool Game::isShielded(const Object &object) const {
    if(!object.unit)return false;
    const auto &unit=*object.unit;
    if(unit.trait&0x40)return true;
    // 54bc40 returns directly for these classes, even on a generator tile.
    switch(unit.cls) {
    case 6: case 59:return false;
    case 48: case 63: case 64: case 62: case 43:
        return unit.id!=1273 && playerAttribute(object.player,38)>0;
    }
    if((unit.id==4 || unit.id==977) && playerAttribute(object.player,51)>0)return true;
    if(unit.id==12 && playerAttribute(object.player,33)>0)return true;
    if(object.player<1 || object.player>8)return false;
    const size_t tile=fieldTile(object);
    return tile<shieldTiles_.size() && (shieldTiles_[tile]&fieldAllies_[size_t(object.player)]);
}

bool Game::isPowered(const Object &building,bool includeAllies) const {
    if(!building.unit)return false;
    //553150 delegates annex power to its parent before54bda0's prototype test.
    if(building.annexParentId) {
        const auto *parent=findObject(building.annexParentId);
        if(parent && parent!=&building)return isPowered(*parent,includeAllies);
    }
    if(originalPowerExempt(building.unit->id,building.unit->cls))return true;
    if(building.player<1 || building.player>8 || mapSize_<=0)return false;
    const size_t tile=fieldTile(building);
    if(tile>=powerTiles_.size())return false;
    const uint16_t field=powerTiles_[tile];
    if(field & (1u<<(building.player-1)))return true;
    // 48f970 mode 1 checks the emitting player's stance toward the recipient.
    if(includeAllies && field) {
        for(size_t source=0;source<players_.size() && source<8;++source) {
            const auto &stance=players_[source].diplomacy;
            if((field & (1u<<source)) && size_t(building.player)<stance.size() &&
               stance[size_t(building.player)]==0)return true;
        }
    }
    return false;
}
} // namespace swgb
