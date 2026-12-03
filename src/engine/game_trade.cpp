// SPDX-License-Identifier: GPL-3.0-or-later
#include "game.h"
#include <algorithm>
#include <cmath>

namespace swgb {

const dat::Task *Game::tradeTask(const Object &ship,const Object &port) const {
    if (!ship.active || ship.hidden || ship.unit->cls!=45 || !port.active || port.hidden ||
        (port.underConstruction && ship.player==port.player) || port.unit->type!=dat::UT_Building) return nullptr;
    const auto &headers=assets_.dat().unitHeaders;
    if (size_t(ship.unit->id)>=headers.size()) return nullptr;
    for (const auto &task:headers[ship.unit->id].tasks)
        if (task.actionType==111 && task.unitId==port.unit->id) return &task;
    return nullptr;
}

bool Game::issueTradeOrder(Object &ship,Object &port) {
    const auto *task=tradeTask(ship,port);
    if (!task) return false;
    stopUnit(ship);
    // 572a18 binds only a completed target, even when the foreign foundation offered task 111.
    if (port.underConstruction || port.resourceDeathState) return true;
    auto &route=ship.trade.emplace();
    route.task=task;
    const bool own=ship.player==port.player;
    setTaskReference(own ? route.home : route.partner,port.spawnId);
    startTradeLeg(ship,own);
    return true;
}

float Game::tradeValue(const Object &ship,const Object &home,bool quote) const {
    // 558730 quotes with one tile of clearance. 57334d pays using the freighter's diameter.
    const auto &p=ship.trade->origin;
    const auto dest=originalObjectPosition(home);
    const auto &site=home.unit->collisionSize;
    const auto &hull=ship.unit->collisionSize;
    const int ax=assets_.dat().footprintAxesSwapped ? 1 : 0;
    const float dx=std::max(0.f,std::abs(p[0]-dest[0])-2.f*site[ax]-(quote ? 1.f : 2.f*hull[ax]));
    const double dy=std::max(0.,std::abs(double(p[1])-dest[1])-2.*site[1-ax]-(quote ? 1. : 2.*hull[1-ax]));
    const double distance=std::max(double(.1f),std::hypot(double(dx),dy));
    const auto speed=modifiedUnitAttribute(ship,5,ship.unit->speed);
    const auto work=modifiedUnitAttribute(ship,13,ship.unit->workRate);
    return speed>0 ? float(2.*distance*(distance/mapSize_+.3f)*work/speed) : 0.f;
}

void Game::startTradeLeg(Object &ship,bool returning) {
    auto &route=*ship.trade;
    auto *port=findObject(returning ? route.home : route.partner);
    if (returning && (!port || port->player!=ship.player || !tradeTask(ship,*port) ||
                      port->unit->id!=ship.unit->dropSites[0])) {
        // 4af3e0 skips the path-reachability filter for class 45.
        port=nullptr;
        float best=std::numeric_limits<float>::max();
        for (auto &candidate:objects_) {
            if (candidate.player!=ship.player || !candidate.active || candidate.hidden || candidate.resourceDeathState ||
                candidate.underConstruction || (candidate.unit->id!=ship.unit->dropSites[0] &&
                    candidate.unit->id!=ship.unit->dropSites[1])) continue;
            const float dx=candidate.x-ship.x,dy=candidate.y-ship.y,distance=dx*dx+dy*dy;
            if (distance<best) {port=&candidate;best=distance;}
        }
        setTaskReference(route.home,port ? port->spawnId : 0);
    }
    if (!port || !tradeTask(ship,*port) || port->resourceDeathState>=7 || (!returning && port->player==ship.player)) {
        stopUnit(ship);
        return;
    }
    route.leg=returning ? Object::TradeRoute::Leg::Returning : Object::TradeRoute::Leg::Outbound;
    if (returning && ship.carriedAmount>0.f) ship.carriedAmount=tradeValue(ship,*port,true);
    installPointMoveAction(ship,port->x,port->y,0.f,0);
    ship.tacticalMovement.taskRetained=false;
    setTaskReference(ship.tacticalMovement.targetId,port->spawnId);
}

void Game::updateTrade(Object &ship,float dt,int childState) {
    using Leg=Object::TradeRoute::Leg;
    auto &route=*ship.trade;
    auto *partner=findObject(route.partner);
    if (partner && partner->player==ship.player) {stopUnit(ship);return;}
    if (route.leg==Leg::Outbound && (!partner || !partner->active || partner->resourceDeathState>=7)) {
        setTaskReference(route.partner,0);
        setTaskReference(ship.tacticalMovement.targetId,0);
        startTradeLeg(ship,true);
        return;
    }
    if (ship.tacticalMovement.present) return;
    const bool returning=route.leg==Leg::Returning;
    if (route.leg==Leg::Outbound || returning) {
        if (childState==1) {
            route.leg=returning ? Leg::Delivered : Leg::Pickup;
        } else {
            if (childState>=0) route.retry=-.5f;
            else if ((route.retry+=dt)>0.f) startTradeLeg(ship,returning);
        }
        return;
    }
    if (route.leg==Leg::Pickup) {
        if (!partner || !tradeTask(ship,*partner)) {stopUnit(ship);return;}
        if (!orientToward(ship,partner->x,partner->y)) return;
        route.origin=originalObjectPosition(*partner);
        ship.carriedAmount=1.f;
        ship.carriedResourceType=3;
        startTradeLeg(ship,true);
        return;
    }
    auto *home=findObject(route.home);
    if (!home || home->player!=ship.player || !tradeTask(ship,*home)) {startTradeLeg(ship,true);return;}
    if (ship.carriedAmount>0.f) {
        const auto amount=tradeValue(ship,*home,false);
        addResource(ship.player,3,amount);
        addResource(ship.player,101,amount);
    }
    ship.carriedAmount=0.f;
    ship.carriedResourceType=-1;
    startTradeLeg(ship,false);
}

}
