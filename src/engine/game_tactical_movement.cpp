// SPDX-License-Identifier: GPL-3.0-or-later
#include "game.h"
#include "../core/genie_target_selection.h"
#include <algorithm>
#include <cmath>

namespace swgb {
void Game::prepareGroundMovement(Object &object,GenieMovementAction &move,float dt) {
    auto &motion=object.fellingMotion;
    const bool hadMotion=motion.has_value();
    if (!motion) motion.emplace();
    motion->position=originalObjectPosition(object);
    motion->destination=originalMotionWaypoints(object).second;
    const bool turnLimited=motion->turnTowardDestination(dt*object.unit->maxMovingYawPerSecond);
    faceGroundMovement(object,*motion);
    // 4a66d5 can clear an existing velocity while the replacement path turns.
    move.phase=hadMotion && turnLimited ? GenieMovementAction::Phase::TurningInPlace : GenieMovementAction::Phase::Moving;
}

void Game::faceGroundMovement(Object &object,const GenieGroundMotion &motion) {
    constexpr float halfPi=1.5707963705062866f;
    const auto *graphic=assets_.dat().graphic(objectGraphic(object,*object.unit));
    object.facing=motion.spriteAngle(graphic ? graphic->angleCount : 8)-halfPi;
}

void Game::queueActorAttackerEvent(Object &victim,uint32_t attacker,bool released,bool artilleryWarning) {
    if (!victim.active || victim.player<=0 || !attacker || attacker==victim.spawnId) return;
    const bool human=players_[size_t(victim.player-1)].human;
    // The computer worker delegates 500/527 to its owner at 5b344e without setting bit 0.
    if (victim.unit->type!=dat::UT_Building && !genieGenericTroopController(victim.unit->cls) &&
        !(human && isWorker(victim))) return;
    if (released && victim.actorAttackers.empty() && victim.pendingActorAttackEvents.empty()) return;
    victim.pendingActorAttackEvents.push_back({attacker,released,artilleryWarning,victim.pendingTrooperDistanceChecks});
    wakeObject(victim);
    setBuildingFrozen(victim,false);
}

void Game::pruneActorAttackers(Object &victim) {
    auto &attackers=victim.actorAttackers;
    if (attackers.empty()) {
        victim.actorUnderAttack=false;
        return;
    }
    const auto stale=std::find_if(attackers.begin(),attackers.end(),[&](uint32_t id) {
        const auto *attacker=findObject(id);
        return !attacker || !attacker->active || attacker->hitPoints<1.f || attacker->attackTargetId!=victim.spawnId;
    });
    // 419601 removes at most one stale sender before the owner processes new events.
    if (stale!=attackers.end()) attackers.erase(stale);
}

void Game::drainActorAttackerEvents(Object &victim) {
    auto &attackers=victim.actorAttackers;
    unsigned distanceChecks=0;
    const bool troop=victim.player>0 && victim.unit->type>=dat::UT_Combatant &&
        genieGenericTroopController(victim.unit->cls);
    const Object *selectedTarget=nullptr;
    for (const auto &event:victim.pendingActorAttackEvents) {
        // The owner handles its queued 512 messages in arrival order with hits and warnings.
        if (event.earlierDistanceChecks>distanceChecks) {
            if (drainTrooperDistanceChecks(victim,event.earlierDistanceChecks-distanceChecks)) {
                victim.pendingActorAttackEvents.clear();
                return;
            }
            distanceChecks=event.earlierDistanceChecks;
        }
        if (event.artilleryWarning && dodgeArtilleryWarning(victim,event.attackerId)) continue;
        const auto found=std::find(attackers.begin(),attackers.end(),event.attackerId);
        if (event.released) {
            if (found!=attackers.end()) attackers.erase(found);
            continue;
        }
        const bool firstHit=found==attackers.end();
        const bool responds=troop && victim.active && victim.hitPoints>=1.f;
        if (responds) {
            // The forwarded 500/527 and owner 513 each restore a fresh draw (5d2fda).
            legacyRandomState_=genieRandomDraw(legacyRandomState_);
            legacyRandomState_=genieRandomDraw(legacyRandomState_);
        }
        // 41f425 records each 500/527 sender once, then virtual +178 raises object bit 86.0.
        if (firstHit) attackers.push_back(event.attackerId);
        victim.actorUnderAttack=true;
        if (!responds) continue;

        auto *attacker=findObject(event.attackerId);
        if (!attacker || !isEnemy(victim,*attacker,true) || victim.attackTargetId==event.attackerId)
            continue;
        const bool human=players_[size_t(victim.player-1)].human;
        // A newly remembered attacker can prompt the human assistance query (41e820).
        if (human && firstHit && !victim.marchGroupId)
            legacyRandomState_=genieRandomDraw(legacyRandomState_);
        const bool higherOrder=victim.moveGoalActive || victim.pointMovement.independentPlayerOrder ||
            victim.tacticalMovement.present || victim.guardTargetId || victim.followTargetId ||
            victim.patrolActive || victim.exploration || (victim.attackTargetId && !victim.attackAutomatic);
        if (human ? higherOrder : victim.exploration && attacker->player) continue;

        // 41f67d caches a successful 41a150 search until the next owner visit.
        if (!selectedTarget) {
            legacyRandomState_=genieRandomDraw(legacyRandomState_);
            const auto *candidate=chooseCombatTarget(victim,attacker);
            // 5b81af declines an idle passive actor's target. A later message can query again.
            if (victim.attackMode!=AttackMode::Passive || victim.attackTargetId || victim.trooperRetreatTarget)
                selectedTarget=candidate;
        }
        if (selectedTarget!=attacker) continue;
        if (!victim.trooperRetreatTarget) {
            respondToAttackThreat(victim,attacker,false,true);
        } else if (replaceTrooperRetreat(victim,*attacker)) {
            // A successful 500/527 returns 3 and discards the remaining owner messages.
            victim.pendingTrooperDistanceChecks=0;
            victim.pendingActorAttackEvents.clear();
            return;
        }
    }
    victim.pendingActorAttackEvents.clear();
}

void Game::queueTrooperDistanceCheck(uint32_t sourceId) {
    auto *source=findObject(sourceId);
    if (!source || !source->active || source->player<=0 ||
        players_[size_t(source->player-1)].human || !genieGenericTroopController(source->unit->cls))
        return;
    ++source->pendingTrooperDistanceChecks;
    wakeObject(*source);
}

bool Game::drainTrooperDistanceChecks(Object &source,unsigned count) {
    const unsigned pending=std::min(count,source.pendingTrooperDistanceChecks);
    source.pendingTrooperDistanceChecks-=pending;
    if (!pending || !source.active || source.garrisonedInId>=0 ||
        source.player<=0 || players_[size_t(source.player-1)].human)
        return false;

    const float range=modifiedUnitAttribute(source,12,source.unit->maxRange);
    if (range<1.f) return false;
    for (unsigned event=0;event<pending;++event) {
        const auto *target=findObject(source.trooperRetreatTarget ? source.trooperRetreatTarget : source.attackTargetId);
        if (target) {
            switch (target->unit->cls) {
            case 6: case 7: case 8: case 18: case 58: continue;
            }
        }
        // 5b7317 applies the difficulty byte before checking that task 600 is active.
        const int roll=int(genieRandomDraw(legacyRandomState_))*100/32767;
        if (roll<aiPlayers_[size_t(source.player)].distanceMaintenanceSuppression || !target ||
            !target->active || source.trooperRetreatTarget || source.tacticalMovement.present ||
            source.unit->speed<=0.f) continue;
        const float gap=objectEdgeDistance(source,*target);
        if (gap>=.9f*range) continue;

        if (retreatFromTrooperTarget(source,*target,std::max(1.5f,range-gap))) {
            // Event 512 returns 3 on retreat. 419824 discards the rest of the queued messages.
            source.pendingTrooperDistanceChecks=0;
            return true;
        }
    }
    return false;
}

void Game::drainTrooperMinimumRange(Object &source) {
    const auto *target=findObject(source.pendingTrooperMinimumTarget);
    source.pendingTrooperMinimumTarget=0;
    if (!target || !target->active || !source.active || source.hitPoints<1.f ||
        source.garrisonedInId>=0 || source.tacticalMovement.present)
        return;

    // Event 510 bypasses the difficulty roll and uses minimum range in 422570.
    const float gap=objectEdgeDistance(source,*target);
    source.retreatingBelowMinimumRange=retreatFromTrooperTarget(source,*target,std::max(1.5f,minimumRange(source)-gap));
}

bool Game::retreatFromTrooperTarget(Object &source,const Object &target,float distance) {
    // 422570 chooses a retreat point, then task 610 moves to the center of that tile.
    const auto start=originalObjectPosition(source);
    const auto enemy=originalObjectPosition(target);
    float dx=start[0]-enemy[0],dy=start[1]-enemy[1];
    for (auto id:source.actorAttackers) {
        const auto *attacker=findObject(id);
        if (!attacker || !attacker->active || id==source.attackTargetId) continue;
        const auto position=originalObjectPosition(*attacker);
        dx+=start[0]-position[0];
        dy+=start[1]-position[1];
    }
    const double length=std::hypot(double(dx),double(dy));
    if (length==0) return false;
    const float x=float(std::floor(float(start[0]+dx/length*distance)))+.5f;
    const float y=float(std::floor(float(start[1]+dy/length*distance)))+.5f;
    if (x<0 || y<0 || x>=mapSize_ || y>=mapSize_) return false;
    interruptTrooperAttack(source,source.attackTargetId,y,mapSize_-x);
    return true;
}

void Game::interruptTrooperAttack(Object &source,uint32_t target,float x,float y) {
    source.retreatingBelowMinimumRange=false;
    setTaskReference(source.trooperRetreatTarget,target);
    const bool commandActive=source.attackCommandActive;
    setAttackTarget(source,0);
    source.attackCommandActive=commandActive;
    source.attackShotPending=false;
    source.path.clear();
    source.pathIndex=0;
    source.moveGoalActive=false;
    source.state=State::Idle;
    setTaskReference(source.tacticalMovement.targetId,0);
    source.tacticalMovement.cancel();
    installPointMoveAction(source,x,y,0.f,1);
}

bool Game::dodgeArtilleryWarning(Object &victim,uint32_t attackerId) {
    const auto *attacker=findObject(attackerId);
    if (!attacker || !victim.active || victim.hitPoints<1.f || victim.garrisonedInId>=0 ||
        !genieGenericTroopController(victim.unit->cls) || victim.unit->speed<=0.f) return false;
    const int cls=attacker->unit->cls;
    if (cls!=32 && cls!=36 && cls!=49) return false;
    const uint32_t target=victim.trooperRetreatTarget ? victim.trooperRetreatTarget : victim.attackTargetId;
    if (!target) return false;
    // 5b7216 saves the higher order before 5b722c rolls both original map axes.
    const auto position=originalObjectPosition(victim);
    const auto offset=[&](float coordinate) {
        const int step=int(genieRandomDraw(legacyRandomState_)%8)-4;
        return coordinate+(step ? step : coordinate>10.f ? -2 : 2);
    };
    const float x=offset(position[0]);
    const float y=offset(position[1]);
    if (x<0 || y<0 || x>=mapSize_ || y>=mapSize_) return false;
    interruptTrooperAttack(victim,target,y,mapSize_-x);
    return true;
}

void Game::restoreTrooperAttack(Object &source) {
    const bool minimumRangeRetreat=source.retreatingBelowMinimumRange;
    source.retreatingBelowMinimumRange=false;
    auto *target=findObject(source.trooperRetreatTarget);
    setTaskReference(source.trooperRetreatTarget,0);
    if (!target || !target->active || !isEnemy(source,*target,!source.attackAutomatic) ||
        !canAttackTarget(source,*target,!source.attackAutomatic)) {
        source.attackCommandActive=false;
        return;
    }
    if (source.attackMode==AttackMode::StandGround && source.unit->cls==52 && source.unit->projectileUnitId>=0) {
        // 5b6f50 checks the target footprint from the post just recorded by event 506.
        source.homeX=source.x;
        source.homeY=source.y;
        if (!withinTroopPostRange(source,*target,.5f)) {
            source.attackCommandActive=false;
            source.attackAutomatic=false;
            source.idleAcquisition.elapsed=actorOwnerSchedule_.delta(uint32_t(source.player));
            return;
        }
    }
    setAttackTarget(source,target->spawnId);
    const float range=std::max(0.f,modifiedUnitAttribute(source,12,source.unit->maxRange));
    const float gap=objectEdgeDistance(source,*target);
    if (minimumRangeRetreat && gap<minimumRange(source)) {
        // For a stationary stance the restored action fails its range check.
        // Its higher attack order supersedes the next retreat on the same visit.
        if (source.attackMode==AttackMode::Passive || source.attackMode==AttackMode::StandGround)
            source.attackRecovery=Object::AttackRecovery::MinimumRangeRetry;
        else source.attackRecovery=Object::AttackRecovery::Reloading;
        return;
    }
    if (gap>range && (source.attackMode==AttackMode::Passive || source.attackMode==AttackMode::StandGround)) {
        source.attackRecovery=Object::AttackRecovery::RejectedRestore;
        return;
    }
    const bool pursuingStance=source.attackMode==AttackMode::Aggressive || source.attackMode==AttackMode::Defensive;
    const bool restoresRangedPursuit=pursuingStance && (source.unit->cls==47 || source.unit->cls==52) &&
        source.unit->projectileUnitId>=0 && target->unit->speed>0.f;
    if (gap>range || restoresRangedPursuit) {
        startAttackPursuit(source,*target);
    } else if (orientToward(source,target->x,target->y) && source.attackCooldown<=0.f &&
               !(minimumRangeRetreat && source.attackMode==AttackMode::Aggressive)) {
        // A ready weapon can enter state 7 on the visit that restores task 600.
        source.state=State::Attack;
        beginAttackCycle(source);
        return;
    }
    source.attackRecovery=Object::AttackRecovery::Reloading;
}

bool Game::replaceTrooperRetreat(Object &source,Object &attacker) {
    if (!attacker.active || !isEnemy(source,attacker) || !canAttackTarget(source,attacker)) return false;
    // 41f6da checks a route to attack range before replacing the retreat with the selected sender.
    const bool outsideRange=objectEdgeDistance(source,attacker)>attackRange(source,attacker);
    const bool defensive=source.attackMode==AttackMode::Defensive;
    const bool canPursue=source.attackMode==AttackMode::Aggressive ||
        (defensive && withinTroopPostRange(source,attacker,5.f));
    if (outsideRange && (!canPursue || !canReachAttackRange(source,attacker))) return false;
    const int retreatGraphic=objectGraphic(source,*source.unit);
    source.retreatingBelowMinimumRange=false;
    setTaskReference(source.trooperRetreatTarget,0);
    setTaskReference(source.tacticalMovement.targetId,0);
    source.tacticalMovement.cancel();
    issueAttack(source,attacker,std::atan2(source.y-attacker.y,source.x-attacker.x),true);
    orientToward(source,attacker.x,attacker.y);
    // A replacement pursuit installs its movement child even while the trooper is reloading.
    if ((source.unit->cls==47 || source.unit->cls==52 || source.unit->cls==53) && source.unit->projectileUnitId>=0 && canPursue &&
        (source.attackCooldown>0.f || (outsideRange && defensive)) &&
        attacker.unit->speed>0.f &&
        source.attackTargetId==attacker.spawnId && !source.attackChildReference &&
        retreatGraphic!=objectGraphic(source,*source.unit)) {
        startAttackPursuit(source,attacker);
        source.attackPursuit.movingGraphic=retreatGraphic;
    }
    source.attackRecovery=Object::AttackRecovery::Reloading;
    ++retaliationOrders_;
    return true;
}

bool Game::queueTacticalMove(Object &object,float x,float y,float range) {
    if(!std::isfinite(x) || !std::isfinite(y) || !std::isfinite(range) ||
       x<0 || y<0 || x>=mapSize_ || y>=mapSize_ || range<0)return false;
    TacticalCommandQueue::Order order{object.spawnId,object.player,x,y};
    order.command=724;order.z=1;order.range=range;
    return tacticalCommands_.enqueue(order);
}

bool Game::issueTacticalMove(Object &object,const TacticalCommandQueue::Order &order) {
    const bool unset = order.x == -1.f && order.y == -1.f && order.z == -1.f;
    if(!object.active || object.hidden || object.garrisonedInId>=0 || !object.unit ||
       object.unit->speed<=0 || object.unit->cls==36 || order.target!=-1 || order.flagA!=1 || order.flagB!=0 ||
       !std::isfinite(order.x) || !std::isfinite(order.y) || !std::isfinite(order.range) ||
       (!unset && (order.x<0 || order.y<0 || order.x>=mapSize_ || order.y>=mapSize_)) || order.range<0)return false;
    stopUnit(object);
    installPointMoveAction(object,order.x,order.y,order.range,order.flagC);
    return true;
}

void Game::installPointMoveAction(Object &object,float x,float y,float range,uint8_t priority) {
    auto &action=object.tacticalMovement;
    action.present=true;action.taskRetained=true;action.state=3;action.priority=priority;
    action.destinationX=x;action.destinationY=y;action.range=range;
    object.pointMovement.begin(x,y);
    object.moveAnchorX=x;object.moveAnchorY=y;
    object.targetX=x;object.targetY=y;
}

// Returns true when this admitted owner pass must not run the native Walk provider.
bool Game::updateTacticalMovement(Object &object,int previousGraphic,float dt) {
    auto &action=object.tacticalMovement;
    if(!action.present)return false;
    const bool unset = action.destinationX == -1.f && action.destinationY == -1.f;
    const double distance=geniePointFootprintDistance(float(mapSize_)-object.y,object.x,unset ? -1.f : float(mapSize_)-action.destinationY,action.destinationX,
                                                       object.unit->collisionSize[1],object.unit->collisionSize[0]);
    Object *target = action.targetId ? findObject(action.targetId) : nullptr;
    if (action.targetId && (!target || target->resourceDeathState>=7 ||
                            (!target->active && !target->resourceDeathState))) {
        setTaskReference(action.targetId,0);
        action.cancel();
        object.pointMovement.cancel();
        object.moveGoalActive=false;
        object.path.clear();
        object.state=State::Idle;
        return true;
    }
    if (target && action.state==4 && (std::abs(action.destinationX-target->x)>.5f ||
                                      std::abs(action.destinationY-target->y)>.5f)) {
        // 40875b re-snapshots a tracked target on the next action update.
        action.state=3;
        return true;
    }
    bool prepared=false;
    const int outcome=action.update(target ? objectEdgeDistance(object,*target) : distance,[&] {
        object.moveGoalActive=true;
        if (target) {
            action.destinationX=target->x;
            action.destinationY=target->y;
            if (!beginTargetApproach(object,*target,action.range)) {
                // Near a Spaceport the point route can end on the current grid
                // node while the hull is still short of contact. Try the same
                // local object route used after a successful point request.
                if (!object.trade || std::hypot(object.x-target->x,object.y-target->y)>5.f) return false;
                auto route=localObjectMovePath(object,{object.x,object.y},{target->x,target->y},
                                               *target,action.range,{},true,&object.pathSteering);
                if (route.empty()) return false;
                object.path=std::move(route);
                object.pathIndex=0;
                object.pathGoalId=target->spawnId;
                object.pathGoalClearance=action.range;
                object.state=State::Walk;
                object.moveGoalActive=true;
            }
        } else if (!unset) issueMove(object,action.destinationX,action.destinationY,nullptr,action.range);
        object.pointMovement.status=GenieMovementStatus::Active;
        prepared=true;
        return true; // Original388 accepts the request before route solving, even for occupied endpoints.
    },[&] {
        // shortcut: Native solving is synchronous; expose its result after request acceptance until original path-service retries are ported.
        if(prepared)return 0;
        if(target) {
            const float arrival=object.holocronTargetId==target->spawnId && action.range>0.f ? action.range : .01f;
            if (objectEdgeDistance(object,*target)<=arrival) return 2;
            if(object.state==State::Idle && object.pathIndex>=object.path.size()) return 1;
            return 0;
        }
        if (action.localRetryAt>=0.f) {
            if (gameTime_<action.localRetryAt) return 0;
            action.localRetryAt=-1.f;
            --action.localRetriesLeft;
            issueMove(object,action.destinationX,action.destinationY,nullptr,action.range);
            if (action.localRetryAt>=0.f && !action.localRetriesLeft) return 1;
            return 0;
        }
        if(object.pointMovement.status==GenieMovementStatus::Failed)return 1;
        // shortcut: Native terminal point paths stand in for original pathdata/flags.
        // Replace this qualification when4bbf30/4bc1c0 path state is represented.
        const bool terminalPointPath=!object.pathGoalId && !object.path.empty() &&
            object.pathIndex+1>=object.path.size() &&
            object.path.back()[0]==action.destinationX && object.path.back()[1]==action.destinationY;
        // A local bypass still tests the requested spacing while walking toward its first turn.
        const bool hasPointPath=terminalPointPath || action.rangePath || action.bypassPeer;
        if(geniePointPathSpacingArrival(false,hasPointPath,0,0,action.range,distance))return 2;
        // A terminal local path has no parent record to resume (4a4460).
        if (action.rangePath && object.state==State::Idle && object.pathIndex>=object.path.size() &&
            !object.path.empty() && object.path.back()==std::array<float,2>{object.x,object.y})
            return 2;
        if(object.pointMovement.status==GenieMovementStatus::Completed ||
           (object.state==State::Idle && object.pathIndex>=object.path.size()))
            return distance<=action.range?2:1;
        return 0;
    },[&](int notification) {
        if (notification==505 && action.taskRetained) object.pendingMovementFailure=true;
    });
    if(action.state!=4) {
        object.path.clear();object.pathIndex=0;object.moveGoalActive=false;
        object.state=State::Idle;object.moveSpeedLimit=0;
    }
    const int graphic=objectGraphic(object,*object.unit);
    if(graphic!=previousGraphic)resetObjectGraphicAnimation(object,graphic);
    if (prepared && (object.trooperRetreatTarget || object.retreatingBelowMinimumRange) &&
        object.pathIndex<object.path.size()) {
        prepareGroundMovement(object,object.pointMovement,dt);
    }
    if(outcome==1 || outcome==3) {
        setTaskReference(action.targetId,0);action.cancel();object.pointMovement.cancel();return true;
    }
    return action.state!=4 || action.localRetryAt>=0.f;
}
} // namespace swgb
