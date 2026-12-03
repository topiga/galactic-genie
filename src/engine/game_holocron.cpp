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

bool Game::canPickUpHolocron(const Object &source,const Object &target) const {
    if (!source.active || source.hidden || source.garrisonedInId>=0 ||
        !target.active || target.hidden || target.resourceDeathState>=7 || target.unit->cls!=28)
        return false;
    const int id=source.unit->id;
    const int carrier=holocronCarrierUnitId(id);
    if (!findUnit(civilizationForPlayer(source.player),carrier) ||
        size_t(id)>=assets_.dat().unitHeaders.size()) return false;
    const auto &tasks=assets_.dat().unitHeaders[size_t(id)].tasks;
    return std::any_of(tasks.begin(),tasks.end(),[&](const dat::Task &task) {
        return task.actionType==132 && (task.unitId<0 || task.unitId==target.unit->id) &&
               (task.classId<0 || task.classId==target.unit->cls);
    });
}

void Game::beginHolocronApproach(Object &source,const Object &target,float range) {
    source.holocronPhase=Object::HolocronPhase::Approach;
    installPointMoveAction(source,target.x,target.y,range,0);
    source.tacticalMovement.taskRetained=false;
    setTaskReference(source.tacticalMovement.targetId,target.spawnId);
}

bool Game::issueHolocronPickup(Object &source,Object &target) {
    if (!canPickUpHolocron(source,target)) return false;
    stopUnit(source);
    setTaskReference(source.holocronTargetId,target.spawnId);
    // 56ea30 installs the same target-bound move child as 4082c0. Action 132 has zero work range.
    beginHolocronApproach(source,target,0.f);
    return true;
}

void Game::updateHolocronAction(Object &source,float dt,uint8_t childState) {
    Object *target=findObject(source.holocronTargetId);
    if (!target || !canPickUpHolocron(source,*target)) {
        stopUnit(source);
        return;
    }
    using Phase=Object::HolocronPhase;
    switch (source.holocronPhase) {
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
        if (remaining>0.) beginHolocronApproach(source,*target,0.f);
        break;
    }
    case Phase::Ready: {
        stopUnit(source);
        // Original virtual e0 retires it immediately without a death sprite or kill credit.
        target->dyingSoundPlayed=true;
        killObject(*target,false,false);
        changeHolocronUnit(source,holocronCarrierUnitId(source.unit->id));
        break;
    }
    }
}
} // namespace swgb
