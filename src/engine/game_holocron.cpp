// SPDX-License-Identifier: GPL-3.0-or-later
#include "game.h"
#include <cmath>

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
        // The standard pickup row names the holocron (285), but campaigns
        // supply other class-28 artifacts, including the Vor'Na'Tu.
        const bool holocronPickup=pickup && task.unitId==285;
        if (!generalReturn && ((!holocronPickup && task.unitId>=0 && task.unitId!=target.unit->id) ||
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
void Game::revealStockedTemples() {
    std::vector<std::array<float,3>> positions;
    for (uint32_t owner=1;owner<=worldPlayerCount_;++owner) {
        const auto &list=objectUpdateList(int(owner),0);
        for (size_t slot=0;slot<list.size();++slot) {
            const size_t entry=list[slot];
            if (entry&projectileEntry) continue;
            const auto &temple=objects_[entry];
            if (temple.active && temple.unit->id==104 && temple.storedHolocrons>0)
                positions.push_back({temple.x,temple.y,temple.heightAboveGround});
        }
    }
    // 5ead93 creates a show-jewel object for each owner at every stocked Temple.
    for (const auto &pose:positions) {
        for (uint32_t owner=1;owner<=worldPlayerCount_;++owner) {
            const auto *master=findUnit(civilizationForPlayer(int(owner)),201);
            if (!master) continue;
            auto *marker=addObject(master,int(owner),pose[0],pose[1],0.f,nextSpawnId_++);
            marker->heightAboveGround=pose[2];
        }
    }
}

void Game::retireHolocronMarkers() {
    const auto retire=[&](size_t entry) {
        if (entry&projectileEntry) return;
        auto &marker=objects_[entry];
        if (!marker.active || marker.unit->id!=201) return;
        marker.hitPoints=0.f;
        marker.scenarioKill=true;
        wakeObject(marker);
    };
    // 5eaeef and 5eaf2a retire the primary list forward and the sleeping list backward.
    for (uint32_t owner=1;owner<=worldPlayerCount_;++owner) {
        const auto &active=objectUpdateList(int(owner),0);
        for (size_t slot=0, size=active.size();slot<size;++slot) retire(active[slot]);
        const auto &sleeping=objectUpdateList(int(owner),1);
        for (size_t size=sleeping.size();size>0;--size) retire(sleeping[size-1]);
    }
}

bool Game::sharesVictory(int leader,int other) const {
    if (other<=0 || size_t(other)>players_.size()) return false;
    return leader==other || (players_[leader-1].alliedVictory && players_[other-1].alliedVictory &&
           isFriendlyPlayer(leader,other) && isFriendlyPlayer(other,leader));
}

float Game::standardVictoryDuration() const {
    // The application map-size accessor serves both action 120 and the holocron world timer.
    constexpr std::array<int,6> durations{2000,2000,2000,3000,3500,4000};
    const int size=aiSessionContext_.mapSizeIndex.value_or(0);
    return float(size>=0 && size<int(durations.size()) ? durations[size] : 3000);
}

void Game::showHolocronNotice(int stringId,int days) {
    std::string text=assets_.localizedString(stringId);
    const auto number=text.find("%d");
    if (number!=std::string::npos) text.replace(number,2,std::to_string(days));
    playInterfaceFeedback(stringId==3030 ? 50312 : 50311); // artlost.wav / artheld.wav
    queueInstruction(text,5.f,{});
}

float Game::advanceHolocronTimer(float remaining,float dt,bool localWins) {
    if (remaining<1.f) return remaining;
    remaining=float(double(remaining)-2.0*dt);
    constexpr std::array<float,2> thresholds{1000.f,500.f};
    for (size_t i=0;i<thresholds.size();++i) {
        if (remaining<thresholds[i] && !holocronWarnings_.warned[i]) {
            holocronWarnings_.warned[i]=true;
            if (!localWins) showHolocronNotice(3104,int(thresholds[i])/10);
        }
    }
    if (remaining<1.f) finishMatch(localWins ? 1 : 0);

    // 603837 applies player one's positive time extension once, after testing victory.
    const float extra=resource(1,196);
    if (extra>0.f && !holocronWarnings_.extended) {
        remaining+=extra;
        holocronWarnings_.extended=true;
        for (size_t i=0;i<thresholds.size();++i)
            if (remaining>thresholds[i]) holocronWarnings_.warned[i]=false;
    }
    return remaining;
}

void Game::updateHolocronControl(float dt) {
    if (startingHolocrons_<=0) return;
    const bool standardVictory=!skirmishConquest_ && aiSessionContext_.victory.value_or(0)==0;
    std::array<bool,17> grouped{};
    const int owners=int(worldPlayerCount_);
    bool sightChanged=false;
    for (int leader=1;leader<=owners;++leader) {
        if (grouped[leader]) continue;
        std::array<int,17> members{leader};
        size_t count=1;
        for (int other=leader+1;other<=owners;++other) {
            if (grouped[other] || !sharesVictory(leader,other)) continue;
            grouped[other]=true;
            members[count++]=other;
        }

        double stored=0.;
        for (size_t i=0;i<count;++i) {
            const int owner=members[i];
            if (!resignedPlayers_[owner]) stored+=std::trunc(resource(owner,7));
        }
        const bool held=stored==startingHolocrons_;
        float remaining=holocronControl_[leader].remaining;
        const bool wasHeld=remaining!=-1.f;
        if (!held && !wasHeld) continue;
        const bool localWins=sharesVictory(leader,localPlayer_);
        if (standardVictory && held) {
            if (wasHeld) remaining=advanceHolocronTimer(remaining,dt,localWins);
            else {
                const float extra=resource(1,196);
                remaining=standardVictoryDuration()+std::max(0.f,extra);
                holocronWarnings_={};
                holocronWarnings_.extended=extra>0.f;
                showHolocronNotice(localWins ? 3028 : 3029,int(remaining)/10);
            }
        } else if (standardVictory) {
            remaining=-1.f;
            showHolocronNotice(3030);
        }
        for (size_t i=0;i<count;++i) {
            const int owner=members[i];
            if (held!=wasHeld) resources_[owner][55]=held ? 1.f : 0.f;
            if (standardVictory) holocronControl_[owner].remaining=remaining;
        }
        if (standardVictory && held!=wasHeld) {
            // 114/115 name the first member. The world broadcasts the same
            // change to every normal owner through the 5d2fda RNG wrapper.
            holocronControl_[leader].announced=held;
            for (int recipient=1;recipient<=owners;++recipient)
                legacyRandomState_=genieRandomDraw(legacyRandomState_);
            if (held) revealStockedTemples();
            else retireHolocronMarkers();
            sightChanged=true;
        }
    }
    if (sightChanged) refreshVisibility();
}

bool Game::enemyCapturedHolocrons(int player) const {
    // 57c600 consults the owner's outgoing diplomacy byte and the last broadcast.
    for (int owner=1;owner<=int(worldPlayerCount_);++owner)
        if (owner!=player && holocronControl_[owner].announced && !isFriendlyPlayer(player,owner)) return true;
    return false;
}
} // namespace swgb
