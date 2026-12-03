// SPDX-License-Identifier: GPL-3.0-or-later
#include "game.h"

namespace swgb {

Game::Object *Game::spawnGaiaHolocron(float x,float y,float height,int32_t garrison) {
    const auto *master=findUnit(0,285);
    if (!master) return nullptr;
    auto *relic=addObject(master,0,x,y,0.f,nextSpawnId_++,0,garrison>=0,garrison);
    relic->heightAboveGround=height;
    relic->idleAcquisition.initializeHolocron(legacyRandomState_);
    classifyObject(objects_.size()-1);
    if (garrison<0) pathGridCache_.clear();
    return relic;
}

void Game::flushHolocronDeathDrops() {
    for (const auto &pose:holocronDeathDrops_) spawnGaiaHolocron(pose[0],pose[1],pose[2]);
    holocronDeathDrops_.clear();
}

void Game::dropCarriedHolocron(Object &source) {
    if (!source.active || source.hidden || source.garrisonedInId>=0 || source.unit->cls!=51) return;
    const auto *master=findUnit(0,285);
    const int unitId=holocronUnladenUnitId(source.unit->id);
    if (!master || !findUnit(civilizationForPlayer(source.player),unitId)) return;
    const float z=elevationAt(source.x,source.y)+source.heightAboveGround;
    const float originalX=float(mapSize_)-source.y;
    const auto &a=source.unit->collisionSize,&b=master->collisionSize;
    // 5bce00 tests the four sides in original axis order before falling back to
    // the carrier's position. Only the two negative directions add 0.01.
    const std::array<float,3> candidates[]={
        {source.x,float(mapSize_)-float(double(originalX)-a[1]-b[1]-.01f),z},
        {float(double(source.x)+a[0]+b[0]),source.y,z},
        {source.x,float(mapSize_)-float(double(originalX)+a[1]+b[1]),z},
        {float(double(source.x)-a[0]-b[0]-.01f),source.y,z},
    };
    Object probe;
    probe.unit=master;
    const auto placeable=[&](const std::array<float,3> &pose) {
        const auto x=pose[0],y=pose[1];
        if (x-b[0]<0 || y-b[1]<0 || x+b[0]>=mapSize_ || y+b[1]>=mapSize_ ||
            !terrainPassable(probe,x,y)) return false;
        return std::none_of(objects_.begin(),objects_.end(),[&](const Object &other) {
            if (&other==&source || !other.active || other.hidden || !other.unit->obstructionType || isAirUnit(other))
                return false;
            const auto &half=other.unit->collisionSize;
            return std::abs(double(x)-other.x)<double(b[0])+half[0] &&
                   std::abs(double(y)-other.y)<double(b[1])+half[1];
        });
    };
    const auto *side=std::find_if(std::begin(candidates),std::end(candidates),placeable);
    const uint32_t sourceId=source.spawnId;
    const auto pose=side!=std::end(candidates) ? *side : std::array<float,3>{source.x,source.y,z};
    spawnGaiaHolocron(pose[0],pose[1],pose[2]-elevationAt(pose[0],pose[1]));
    if (auto *carrier=findObject(sourceId)) {
        // The original master switch clears the action list after spawning.
        stopUnit(*carrier);
        changeHolocronUnit(*carrier,unitId);
    }
}
} // namespace swgb
