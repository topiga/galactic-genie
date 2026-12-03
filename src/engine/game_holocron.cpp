// SPDX-License-Identifier: GPL-3.0-or-later
#include "game.h"

namespace swgb {
namespace {
// The Windows master table at 668988, including campaign heroes.
constexpr int holocronUnits[][2]={
    {180,151},{183,152},{232,157},{204,154},{52,15},{239,178},{647,648},{652,649},
    {44,36},{61,39},{74,41},{62,40},{97,22},{77,42},{1569,1565},{1567,1563},
    {115,98},{125,100},{136,111},{134,107},{89,33},{140,114},{643,1564},{645,1566},
    {1075,609},{1077,610},{1078,738},{1081,1111},{1079,739},{1076,740},{1085,741},
    {1082,742},{1084,743},{1083,1000},{1080,1095},{725,726},{728,729},{731,732},
    {747,749},{753,757},{761,763},{770,772},{778,780},{784,788},{792,794},{800,802},
    {806,808},{814,817},{824,827},
};
}

int Game::holocronCarrierUnitId(int prototype) {
    for (const auto &pair:holocronUnits)
        if (pair[0]==prototype) return pair[1];
    return prototype;
}

int Game::holocronUnladenUnitId(int prototype) {
    for (const auto &pair:holocronUnits)
        if (pair[1]==prototype) return pair[0];
    return prototype;
}

bool Game::changeHolocronUnit(Object &source,int unitId) {
    const auto *next=effectiveUnitForPlayer(source.player,findUnit(civilizationForPlayer(source.player),unitId));
    if (!next) return false;
    // 55abf0 discards any private master. 5503b0 transfers relative health.
    const double healthRatio=source.maxHitPoints>0.f ? double(source.hitPoints)/source.maxHitPoints : 0.;
    source.unit=next;
    source.privatePrototype.reset();
    source.maxHitPoints=modifiedUnitAttribute(source,0,next->hitPoints);
    source.hitPoints=float((healthRatio+1e-7f)*source.maxHitPoints);
    resetObjectGraphicAnimation(source,objectGraphic(source,*next));
    updateProjectileContactBody(size_t(&source-objects_.data()));
    rebuildMobileOccupancy();
    return true;
}

const dat::Task *Game::holocronTask(const Object &source,const Object &target) const {
    if (!source.active || source.hidden || source.garrisonedInId>=0 ||
        !target.active || target.hidden || target.resourceDeathState>=7) return nullptr;
    const int id=source.unit->id;
    if (size_t(id)>=assets_.dat().unitHeaders.size()) return nullptr;
    for (const auto &task:assets_.dat().unitHeaders[size_t(id)].tasks) {
        const bool pickup=task.actionType==132 && target.unit->cls==28;
        if (!pickup && task.actionType!=136) continue;
        // 5b9757 tests a live target's combat level and the task's targeting flag
        // before matching the destination master. Campaign return rows enable this pass.
        const bool generalReturn=task.actionType==136 && task.enableTargeting &&
            target.unit->combatLevel>0 && target.resourceDeathState<3;
        if (!generalReturn && ((task.unitId>=0 && task.unitId!=target.unit->id) ||
            (task.classId>=0 && task.classId!=target.unit->cls))) continue;
        const int next=pickup ? holocronCarrierUnitId(id) : holocronUnladenUnitId(id);
        if (findUnit(civilizationForPlayer(source.player),next)) return &task;
    }
    return nullptr;
}

const dat::Task *Game::holocronOrderTask(const Object &source,const Object &target) const {
    const auto *task=holocronTask(source,target);
    if (!task || &source==&target) return nullptr;
    if (task->actionType==136 && target.unit->id!=104 && canContextGarrison(source,target)) return nullptr;
    if (task->actionType==136 && target.player>0) {
        if (source.player==target.player && target.underConstruction) return nullptr;
        if (!isFriendlyPlayer(source.player,target.player) || !isFriendlyPlayer(target.player,source.player)) return nullptr;
    }
    return task;
}

void Game::beginHolocronApproach(Object &source,const Object &target,float range) {
    source.holocronPhase=Object::HolocronPhase::Approach;
    installPointMoveAction(source,target.x,target.y,range,0);
    source.tacticalMovement.taskRetained=false;
    setTaskReference(source.tacticalMovement.targetId,target.spawnId);
}

bool Game::issueHolocronOrder(Object &source,Object &target) {
    const auto *task=holocronOrderTask(source,target);
    if (!task) return false;
    stopUnit(source);
    setTaskReference(source.holocronTargetId,target.spawnId);
    // 56dabe puts non-Temple returns directly into state 13 without a movement child.
    if (task->actionType==136 && target.unit->id!=104)
        source.holocronPhase=Object::HolocronPhase::Rejected;
    else
        beginHolocronApproach(source,target,task->workRange);
    return true;
}

bool Game::updateHolocronAction(Object &source,float dt,uint8_t childState) {
    Object *target=findObject(source.holocronTargetId);
    const auto *task=target ? holocronTask(source,*target) : nullptr;
    if (!task) {
        stopUnit(source);
        return false;
    }
    using Phase=Object::HolocronPhase;
    switch (source.holocronPhase) {
    case Phase::Rejected:
        stopUnit(source);
        break;
    case Phase::Approach:
        if (!source.tacticalMovement.present) {
            // 56ec4e consumes the holocron on the next action update after child success.
            source.holocronPhase=childState==1 ? Phase::Ready : Phase::Retry;
            source.holocronRetry=-.5f;
        }
        break;
    case Phase::Retry: {
        const double remaining=double(source.holocronRetry)+dt;
        source.holocronRetry=float(remaining);
        if (remaining>0.) beginHolocronApproach(source,*target,task->workRange);
        break;
    }
    case Phase::Ready: {
        if (task->actionType==136) return !target->underConstruction && target->resourceDeathState==0;
        stopUnit(source);
        // Original virtual e0 retires it immediately without a death sprite or kill credit.
        target->dyingSoundPlayed=true;
        killObject(*target,false,DeathMode::WithoutRemains);
        changeHolocronUnit(source,holocronCarrierUnitId(source.unit->id));
        break;
    }
    }
    return false;
}

void Game::finishHolocronReturn(size_t carrierIndex) {
    // 56dcba creates a Gaia object, boards it, then switches the same carrier back to its unladen master.
    const auto templeId=objects_[carrierIndex].holocronTargetId;
    const Object *host=findObject(templeId);
    const bool space=garrisonedCount(*host)<host->unit->garrisonCapacity;
    const auto &source=objects_[carrierIndex];
    // 551410 checks capacity after creation. A full temple leaves the new holocron on the ground.
    auto *relic=spawnGaiaHolocron(source.x,source.y,source.heightAboveGround,space ? int32_t(templeId) : -1);
    if (!relic) return;
    if (space) {
        Object &temple=*findObject(templeId);
        // 551546 moves admitted passengers to the host without changing the new object's height.
        relic->x=relic->homeX=temple.x;
        relic->y=relic->homeY=temple.y;
        recordStoredHolocron(temple,1);
        temple.criticalGarrisonCleared=false;
    }
    Object &carrier=objects_[carrierIndex];
    stopUnit(carrier);
    changeHolocronUnit(carrier,holocronUnladenUnitId(carrier.unit->id));
}
} // namespace swgb
