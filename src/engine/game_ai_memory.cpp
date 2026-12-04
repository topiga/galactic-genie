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
    // Native loaded AI stands in for MainAI presence. Worker warnings reach
    // this callback on their actor turn; physical hits use post-damage dispatch.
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
    if(!admitAiAttackNotification(state.processedAttackMemoryVictims,state.townAttack,event))return;
    if(attacker->player!=0) {
        const float originalX=float(mapSize_)-victim.y;
        if(!std::isfinite(originalX) || originalX<double(INT32_MIN) || originalX>double(INT32_MAX))return;
        // The quarter counter uses original X for both endpoints.
        recordAiAttackMemoryQuarter(state.explorationQuarters,int(mapSize_),int(mapSize_),
                                   int32_t(originalX),int32_t(originalX),victim.player,
                                   attacker->player,victim.player);
    }
    if(!(isWorker(victim) && attacker->unit->cls==60)) respondToAiTownAttack(victim,*attacker);
}

void Game::unregisterAiTownCenter(const Object &object) {
    if (!object.unit || object.unit->id!=109 || object.player<=0 ||
        size_t(object.player)>=aiTownCenters_.size()) return;
    auto &registry=aiTownCenters_[size_t(object.player)];
    const auto entry=std::find(registry.begin(),registry.end(),object.spawnId);
    if (entry!=registry.end()) registry.erase(entry);
}

const Game::Object *Game::aiTownCenter(int player) const {
    // 413870 takes the first admitted master 109 with an ActorAI, regardless of state.
    for (uint32_t id:aiTownCenters_[size_t(player)])
        if (const auto *home=findObject(id); home && home->unit->id==109) return home;
    return nullptr;
}

void Game::refreshAiTownAttack(int player) {
    auto &ai=aiPlayers_[size_t(player)];
    auto &town=ai.townAttack;
    const uint32_t now=uint32_t(std::llround(gameTime_*1000.0));
    if(now-town.lastRefresh<=10000u) return;
    town.lastRefresh=now;
    town.underAttack=false;
    const auto *home=aiTownCenter(player);
    const auto radius=ai.strategicNumbers.find(74);
    const float limit=float(radius==ai.strategicNumbers.end()?20:radius->second)+4.f;
    town.victims.erase(std::remove_if(town.victims.begin(),town.victims.end(),[&](uint32_t id) {
        const auto *victim=findObject(id);
        if(!victim || !victim->active || !victim->actorUnderAttack) return true;
        if(home && objectEdgeDistance(*home,*victim)<limit) town.underAttack=true;
        return false;
    }),town.victims.end());
}

void Game::respondToAiTownAttack(const Object &victim,const Object &attacker) {
    auto &ai=aiPlayers_[size_t(victim.player)];
    const auto number=[&](int index,int fallback) {
        const auto it=ai.strategicNumbers.find(index);
        return it==ai.strategicNumbers.end()?fallback:it->second;
    };
    // 5ad260 gives a gathered response group first opportunity, using its destination's integer distance.
    for(const int type:{100,108,102}) {
        if((attacker.unit->trait & 2) && type!=102)continue;
        AiMilitaryGatherGroup *nearest=nullptr;
        int closest=number(20,25);
        const auto from=originalObjectPosition(attacker);
        for(auto &group:ai.militaryGroups) {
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
        if(leader && canReachAttackRange(*leader,attacker)) {
            nearest->targetId=int32_t(attacker.spawnId);
            nearest->state=2;
            queueAiMilitaryAttack(victim.player,*nearest,attacker);
            return;
        }
        break;
    }
    const auto *home=aiTownCenter(victim.player);
    if(!home || objectEdgeDistance(*home,victim)>=float(number(74,20))+4.f) return;
    ai.townAttack.underAttack=true;
    if(players_[size_t(victim.player-1)].human || !isEnemy(victim,attacker)) return;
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

    const int space=std::clamp(int(shelter->unit->garrisonCapacity)-int(garrisonedCount(*shelter)),1,20);
    std::vector<uint32_t> selected;
    // Stock 5b1040 counts already-boarded workers toward the roster limit.
    for(int id:ai.economy.civilianIds) {
        const auto *worker=findObject(uint32_t(id));
        if(!worker || !worker->active || worker->hitPoints<=0 || !isWorker(*worker) ||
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
        for(uint32_t id:selected) {
            auto *worker=findObject(id);
            if(!worker || worker->player!=player || worker->garrisonTargetId==buildingId)continue;
            issueGarrisonOrder(*worker,*building);
        }
    });
}

void Game::warnOfProjectile(const Object &source,const Object *target,float x,float y) {
    if(modifiedUnitAttribute(source,12,source.unit->maxRange)<=1.f)return;
    const auto warn=[&](Object &victim) {
        if (victim.player<=0 || players_[size_t(victim.player-1)].human) return;
        if (victim.active && victim.hitPoints>=1 && isWorker(victim)) {
            victim.pendingWorkerProjectileWarnings.push_back(source.spawnId);
            wakeObject(victim);
        }
        // Artillery warnings run the separate dodge handler at 5b71ea first.
        if (source.unit->cls!=32 && source.unit->cls!=36 && source.unit->cls!=49)
            queueTrooperRetreatThreat(victim,source.spawnId);
        if (victim.unit->type==dat::UT_Building ||
            (source.unit->cls!=32 && source.unit->cls!=36 && source.unit->cls!=49))
            queueActorAttackerEvent(victim,source.spawnId,false);
    };
    if(target) {
        // Targeted projectile creation at 44436a sends 527 to its computer-owned victim.
        if(auto *victim=findObject(target->spawnId))warn(*victim);
        return;
    }
    // Ground fire at 44454c scans an exclusive tile rectangle padded by two units.
    const float width=source.unit->blastWidth;
    if(width<=0.f)return;
    const float ox=float(mapSize_)-y,oy=x;
    const int minX=std::max(0,int(ox-width)-2),maxX=std::min(mapSize_,int(ox+width)+2);
    const int minY=std::max(0,int(oy-width)-2),maxY=std::min(mapSize_,int(oy+width)+2);
    for(int row=minY;row<maxY;++row)for(int col=minX;col<maxX;++col) {
        const auto &tile=tileObjects_[size_t(row)*mapSize_+col];
        for(size_t i=0;i<tile.size();++i) {
            auto &o=objects_[tile[i]];
            if(&o!=&source && source.unit->blastAttackLevel<=o.unit->blastDefenseLevel)
                warn(o);
        }
    }
}

void Game::releaseSafeAiGarrisons(int player) {
    // Tactical phase 19 (59f6e8) uses individual 111/3 ejections once the shelter is safe.
    auto &ai=aiPlayers_[size_t(player)];
    if (garrisonContents_.empty()) return;
    const auto *home=aiTownCenter(player);
    const auto townSize=ai.strategicNumbers.find(74);
    const int townRadius=townSize==ai.strategicNumbers.end()?20:townSize->second;
    // Stock MainAI+1a24 is the InfoAI owned-building registry (InfoAI+3c8).
    for(int32_t id:ai.economy.depotIds) {
        const auto &slots=garrisonSlots(uint32_t(id));
        if(slots.empty())continue;
        const auto *building=findObject(uint32_t(id));
        if(!building || !building->active || building->player!=player || building->actorUnderAttack)continue;
        float range=modifiedUnitAttribute(*building,12,building->unit->maxRange);
        if(range<1.f)range=modifiedUnitAttribute(*building,1,building->unit->lineOfSight);
        const bool danger=std::any_of(objects_.begin(),objects_.end(),[&](const Object &enemy) {
            if(!enemy.active || enemy.hidden || enemy.hitPoints<=0 || !isEnemy(*building,enemy))return false;
            // 5949a0 stores structures separately from the two registries scanned by this phase.
            const int cls=enemy.unit->cls;
            if((cls>=6 && cls<=10) || cls==18 || !home || objectEdgeDistance(*home,enemy)>townRadius)return false;
            return combatTargetVisible(*building,enemy) && objectEdgeDistance(*building,enemy)<=range;
        });
        if(danger)continue;
        for (size_t slot:slots) {
            const auto &unit=objects_[slot];
            if (unit.player!=player || unit.unit->cls==1 || unit.unit->cls==46 || unit.unit->heroMode) continue;
            localCommands_.enqueue([this,id,passenger=unit.spawnId,player] {
                auto *owner=findObject(id),*unit=findObject(passenger);
                if(owner && unit && owner->player==player && unit->player==player)ejectGarrisonedUnit(*owner,*unit);
            });
        }
    }
}
} // namespace swgb
