// SPDX-License-Identifier: GPL-3.0-or-later
#include "game.h"
#include "ai_attack_memory.h"
#include "../core/genie_random.h"
#include <algorithm>
#include <cmath>

namespace swgb {
void Game::notifyAiAttackMemory(Object &victim,const Object *attacker) {
    // Gaia has a separate owner/controller path.
    if(!victim.unit || victim.player<=0 ||
       size_t(victim.player)>=aiPlayers_.size())return;
    // Original5d2fda/5d3034 wraps normal-owner notifications even without AI:
    // draw once, run callbacks, then seed with that15-bit draw (not old CRT).
    struct Restore {
        uint32_t &stream;uint32_t seed;
        ~Restore(){stream=seed;}
    } restore{legacyRandomState_,genieRandomDraw(legacyRandomState_)};
    auto &state=aiPlayers_[size_t(victim.player)];
    // shortcut: Native loaded AI is the MainAI-presence adapter. Original
    // queued actor500/527 dispatch and specialized actor emission remain
    // separate from this native post-damage callback; no full timing claim.
    // Sourceless damage sends owner530 with attacker -1 and has no actor500.
    if(!attacker || !attacker->unit || !state.loaded)return;
    updateAiExplorationInformation(victim.player);
    AiAttackMemoryNotification event;
    event.victimId=victim.spawnId;
    event.victimExists=true;event.attackerExists=true;
    event.owner=victim.player;event.attackerOwner=attacker->player;
    event.attackerMasterType=int(attacker->unit->type);
    for(const auto &group:state.militaryGroups)
        if(std::find(group.members.begin(),group.members.end(),int32_t(victim.spawnId))!=group.members.end()) {
            event.groupType=group.type;event.groupState=group.state;break;
        }
    // Verified596d10 profile+2a4 ->597300 SN168 setter is50, notzero.
    const auto sn=state.strategicNumbers.find(168);
    event.sn168=sn==state.strategicNumbers.end()?50:sn->second;
    if(!admitAiAttackMemoryNotification(state.processedAttackMemoryVictims,event))return;
    const float originalX=float(mapSize_)-victim.y;
    // Counter reads only original X endpoints; point wrapper repeats X.
    // Actual map objects fit int32. Reject malformed imported coordinates.
    if(!std::isfinite(originalX) || originalX<double(INT32_MIN) || originalX>double(INT32_MAX))return;
    recordAiAttackMemoryQuarter(state.explorationQuarters,int(mapSize_),int(mapSize_),
                               int32_t(originalX),int32_t(originalX),victim.player,
                               attacker->player,victim.player);
    if(!players_[size_t(victim.player-1)].human && isEnemy(victim,*attacker) &&
        !(isWorker(victim) && attacker->unit->cls==60))
        shelterAiWorkers(victim,*attacker);
}

const Game::Object *Game::aiTownCenter(int player) const {
    const auto home=std::find_if(objects_.begin(),objects_.end(),[&](const Object &o) {
        return o.active && !o.hidden && !o.underConstruction && o.player==player && o.unit && o.unit->id==109;
    });
    return home==objects_.end()?nullptr:&*home;
}

void Game::shelterAiWorkers(const Object &victim,const Object &attacker) {
    auto &ai=aiPlayers_[size_t(victim.player)];
    const auto number=[&](int index,int fallback) {
        const auto it=ai.strategicNumbers.find(index);
        return it==ai.strategicNumbers.end()?fallback:it->second;
    };
    const auto *home=aiTownCenter(victim.player);
    if(!home || objectEdgeDistance(*home,victim)>=number(74,20)+4) return;

    // 5ad260 gives a gathered response group first opportunity, using its destination's integer distance.
    for(const int type:{100,108,102}) {
        if((attacker.unit->trait & 2) && type!=102)continue;
        const AiMilitaryGatherGroup *nearest=nullptr;
        int closest=number(20,25);
        const auto from=originalObjectPosition(attacker);
        for(const auto &group:ai.militaryGroups) {
            if(group.type!=type || !(group.flags&1) || group.members.empty() ||
                int(group.members.size())<group.desiredCount)continue;
            const int dx=int(from[0])-int(float(mapSize_)-group.destination[1]);
            const int dy=int(from[1])-int(group.destination[0]);
            const int distance=int(std::hypot(dx,dy));
            if(distance<closest && aiMilitaryGatherReady(group,number(41,4),[&](int32_t id,const auto &to) {
                return aiGatherMember(victim.player,id,to);
            })) {nearest=&group;closest=distance;}
        }
        if(!nearest)continue;
        const auto *leader=findObject(uint32_t(nearest->members.front()));
        // The native route provider supplies the original leader's path-to-attacker callback.
        if(leader && canReachAttackRange(*leader,attacker)) return;
        break;
    }
    const Object *shelter=&victim;
    if(!townBellShelter(*victim.unit)) {
        // 5b1040 asks for the closest building in each class on the victim's terrain zone.
        std::array<const Object *,4> nearest{};
        std::array<float,4> distance{15.f,15.f,15.f,15.f};
        const auto *zones=aiMilitaryRegions(victim.unit->terrainRestriction);
        auto zone=[&](const Object &o) {
            const auto pt=originalObjectPosition(o);
            const int x=int(pt[0]),y=int(pt[1]);
            return zones && x>=0 && y>=0 && x<mapSize_ && y<mapSize_?int((*zones)[size_t(y)*mapSize_+x]):-1;
        };
        const int from=zone(victim);
        for(const auto &o:objects_) {
            if(!o.active || o.hidden || o.underConstruction || o.player!=victim.player || !o.unit ||
                !townBellShelter(*o.unit) || zone(o)!=from) continue;
            const size_t slot=o.unit->id==109?0:o.unit->id==82?1:o.unit->cls==10?2:3;
            const float d=std::hypot(o.x-victim.x,o.y-victim.y);
            if(d<distance[slot]) { nearest[slot]=&o; distance[slot]=d; }
        }
        shelter=nullptr;
        float cutoff=15.f;
        for(size_t i=0;i<nearest.size();++i) if(nearest[i] && distance[i]<cutoff) {
            shelter=nearest[i];
            // The turret branches compare against the CC/Fortress cutoff without updating it.
            if(i<2)cutoff=distance[i];
        }
    }
    if(!shelter || !shelter->active || shelter->underConstruction ||
        shelter->hitPoints<=shelter->maxHitPoints*.2f ||
        objectEdgeDistance(*shelter,attacker)>modifiedUnitAttribute(*shelter,12,shelter->unit->maxRange)-.5f ||
        !canAttackTarget(*shelter,attacker)) return;

    const int space=std::clamp(int(shelter->unit->garrisonCapacity)-int(garrisonedCount(*shelter,false)),1,20);
    std::vector<uint32_t> selected;
    for(int id:ai.economy.civilianIds) {
        const auto *worker=findObject(uint32_t(id));
        if(!worker || !worker->active || worker->hidden || worker->hitPoints<=0 || !isWorker(*worker) ||
            worker->player!=victim.player || objectEdgeDistance(*worker,*shelter)>8.f) continue;
        // Stock 5b1040 lets a task-600 attacker shelter when command 700 has priority at most 50.
        if(worker->attackTargetId && worker->attackOrderPriority>50)continue;
        selected.push_back(worker->spawnId);
        if(int(selected.size())>=space)break;
    }
    if(selected.empty())return;
    localCommands_.enqueue([this,buildingId=shelter->spawnId,player=victim.player,selected=std::move(selected)] {
        auto *building=findObject(buildingId);
        if(!building || !building->active || building->player!=player)return;
        auto &tracked=aiPlayers_[size_t(player)].raidShelters;
        for(uint32_t id:selected) {
            auto *worker=findObject(id);
            if(!worker || worker->player!=player || worker->garrisonTargetId==buildingId)continue;
            if(issueGarrisonOrder(*worker,*building) &&
                std::find(tracked.begin(),tracked.end(),buildingId)==tracked.end()) tracked.push_back(buildingId);
        }
    });
}

void Game::releaseAiShelteredWorkers(int player) {
    // Tactical phase 19 (59f6e8) uses individual 111/3 ejections once the shelter is safe.
    auto &ai=aiPlayers_[size_t(player)];
    auto &tracked=ai.raidShelters;
    if(tracked.empty())return;
    const auto *home=aiTownCenter(player);
    const auto townSize=ai.strategicNumbers.find(74);
    const int townRadius=townSize==ai.strategicNumbers.end()?20:townSize->second;
    tracked.erase(std::remove_if(tracked.begin(),tracked.end(),[&](uint32_t id) {
        const auto *building=findObject(id);
        if(!building || !building->active || building->player!=player || !garrisonedCount(*building,true)) return true;
        float range=modifiedUnitAttribute(*building,12,building->unit->maxRange);
        if(range<1.f)range=modifiedUnitAttribute(*building,1,building->unit->lineOfSight);
        for(const auto &enemy:objects_) {
            if(!enemy.active || enemy.hidden || enemy.hitPoints<=0 || !isEnemy(*building,enemy))continue;
            if(enemy.attackTargetId==id)return false;
            // 5949a0 keeps structures in a separate list. Phase 19 reads the civilian and other-unit lists.
            const int cls=enemy.unit->cls;
            if((cls>=6 && cls<=10) || cls==18 || !home || objectEdgeDistance(*home,enemy)>townRadius)continue;
            if(combatTargetVisible(*building,enemy) && objectEdgeDistance(*building,enemy)<=range)return false;
        }
        std::vector<const Object *> passengers;
        for(const auto &o:objects_) if(o.active && o.player==player && o.garrisonedInId==int32_t(id) && isWorker(o))
            passengers.push_back(&o);
        std::sort(passengers.begin(),passengers.end(),[](auto a,auto b){return a->garrisonAdmission<b->garrisonAdmission;});
        for(const auto *o:passengers) {
            localCommands_.enqueue([this,id,passenger=o->spawnId,player] {
                auto *owner=findObject(id),*unit=findObject(passenger);
                if(owner && unit && owner->player==player && unit->player==player)ejectGarrisonedUnit(*owner,*unit);
            });
        }
        return false;
    }),tracked.end());
}
} // namespace swgb
