// SPDX-License-Identifier: GPL-3.0-or-later
#include "game.h"
#include <algorithm>
#include <cmath>

namespace swgb {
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
bool Game::updateTacticalMovement(Object &object,int previousGraphic) {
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
            if (!beginTargetApproach(object,*target,action.range)) return false;
        } else if (!unset) issueMove(object,action.destinationX,action.destinationY,nullptr,action.range);
        object.pointMovement.status=GenieMovementStatus::Active;
        prepared=true;
        return true; // Original388 accepts the request before route solving, even for occupied endpoints.
    },[&] {
        // shortcut: Native solving is synchronous; expose its result after request acceptance until original path-service retries are ported.
        if(prepared)return 0;
        if(target) {
            if (objectEdgeDistance(object,*target)<=.01f) return 2;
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
    if(outcome==1 || outcome==3) {
        setTaskReference(action.targetId,0);action.cancel();object.pointMovement.cancel();return true;
    }
    return action.state!=4 || action.localRetryAt>=0.f;
}
} // namespace swgb
