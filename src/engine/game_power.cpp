// SPDX-License-Identifier: GPL-3.0-or-later
#include "game.h"
#include "ai_power_field.h"
#include "ai_conversion_eligibility.h"

namespace swgb {
void Game::refreshPowerFields() {
    powerTiles_.clear();
    detectorTiles_.clear();
    detectorAllies_.fill(0);
    if(mapSize_<=0)return;
    powerTiles_.assign(size_t(mapSize_)*size_t(mapSize_),0);
    detectorTiles_.assign(powerTiles_.size(),0);
    for(size_t viewer=1;viewer<=players_.size() && viewer<=8;++viewer)
        for(size_t emitter=0;emitter<players_.size() && emitter<8;++emitter)
            if(emitter+1==viewer || players_[emitter].diplomacy[viewer]==0)
                detectorAllies_[viewer]|=uint8_t(1u<<emitter);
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
}

// 41c530 queries virtual 48 before checking weapon and target classes.
bool Game::concealedFrom(int viewer,const Object &target) const {
    const auto &unit=*target.unit;
    if(!(unit.trait&4) && !((unit.cls==64 || aiConversionSourceVirtual34(unit.id,unit.copyId)) &&
        playerAttribute(target.player,56)>0))return false;
    if(target.attackTargetId || target.conversionTargetId || target.attackGroundActive ||
       objectGraphic(target,unit)==unit.dyingGraphic)return false;
    const Object *center=&target;
    if(target.garrisonedInId>=0)center=findObject(uint32_t(target.garrisonedInId));
    if(!center || viewer<1 || viewer>8)return true;
    const float ox=float(mapSize_)-center->y,oy=center->x;
    if(!(ox>=0 && ox<mapSize_ && oy>=0 && oy<mapSize_))return true;
    const size_t tile=size_t(mapSize_-1-int(ox))*mapSize_+int(oy);
    if(tile>=detectorTiles_.size())return true;
    // 48f810 uses opposing detector bits when the target owner queries its own status.
    const uint8_t allies=detectorAllies_[size_t(viewer)];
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

bool Game::isPowered(const Object &building,bool includeAllies) const {
    if(!building.unit)return false;
    //553150 delegates annex power to its parent before54bda0's prototype test.
    if(building.annexParentId) {
        const auto *parent=findObject(building.annexParentId);
        if(parent && parent!=&building)return isPowered(*parent,includeAllies);
    }
    if(originalPowerExempt(building.unit->id,building.unit->cls))return true;
    if(building.player<1 || building.player>8 || mapSize_<=0)return false;
    const Object *center=&building;
    if(building.garrisonedInId>=0) {
        center=findObject(uint32_t(building.garrisonedInId));
        if(!center)return false;
    }
    const float ox=float(mapSize_)-center->y,oy=center->x;
    if(!std::isfinite(ox) || !std::isfinite(oy) || ox<0 || oy<0 || ox>=mapSize_ || oy>=mapSize_)return false;
    const size_t tile=size_t(mapSize_-1-int(ox))*mapSize_+int(oy);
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
