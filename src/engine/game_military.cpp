// SPDX-License-Identifier: GPL-3.0-or-later
#include "game.h"
#include "ai_military.h"
#include "../core/genie_target_selection.h"
#include "ai_military_admission.h"
#include "ai_conversion_eligibility.h"
#include "rms_zones.h"
#include "../core/genie_tactical_movement.h"
#include "../core/genie_random.h"
#include "../core/genie_explore_records.h"
#include <chrono>
#include <limits>

namespace swgb {
void Game::refreshAiMilitaryMembers(int player) {
    auto &state=aiPlayers_[size_t(player)];
    // shortcut: Native active-object lifecycle supplies admission/removal, not original controller notifications.
    state.militaryHomes.erase(std::remove_if(state.militaryHomes.begin(),state.militaryHomes.end(),[&](int32_t id) {
        const auto *object=findObject(uint32_t(id));
        return !object || !object->active || object->player!=player || object->unit->id!=109;
    }),state.militaryHomes.end());
    for(auto &group:state.militaryGroups)if(group.type>=108 && group.type<=110) {
        group.members.erase(std::remove_if(group.members.begin(),group.members.end(),[&](int32_t id) {
            const auto *actor=findObject(id);
            return !actor || !actor->active || actor->player!=player;
        }),group.members.end());
    }
    for(auto it=state.militarySoldiers.begin();it!=state.militarySoldiers.end();) {
        const auto *object=findObject(uint32_t(*it));
        if(!object || !object->active || object->player!=player || !object->unit ||
           !aiMilitarySoldierClass(object->unit->cls)) {
            removeAiMilitaryMember(state.militaryGroups,*it);
            it=state.militarySoldiers.erase(it);
        } else ++it;
    }
    for(const auto &object:objects_) {
        if(object.active && object.player==player && object.unit && object.unit->id==109 && object.spawnId<=uint32_t(INT32_MAX) &&
           std::find(state.militaryHomes.begin(),state.militaryHomes.end(),int32_t(object.spawnId))==state.militaryHomes.end())
            state.militaryHomes.push_back(int32_t(object.spawnId));
        if(!object.active || object.player!=player || !object.unit ||
           !aiMilitarySoldierClass(object.unit->cls) || object.spawnId>uint32_t(INT32_MAX))continue;
        const auto id=int32_t(object.spawnId);
        if(std::find(state.militarySoldiers.begin(),state.militarySoldiers.end(),id)==state.militarySoldiers.end())
            state.militarySoldiers.push_back(id);
    }
}

void Game::queueAiMilitaryStop(int player,int32_t id) {
    const auto *object=findObject(uint32_t(id));
    if(!object || !object->active || object->player!=player)return;
    localCommands_.enqueue([this,player,id] {
        auto *actor=findObject(uint32_t(id));
        if(actor && actor->active && actor->player==player && !actor->hidden && actor->garrisonedInId<0)
            stopUnit(*actor);
    });
}

const std::vector<uint8_t> *Game::aiMilitaryRegions(int restriction) const {
    const auto &restrictions=assets_.dat().terrainRestrictions;
    if (mapSize_<=0 || restriction<0 || size_t(restriction)>=restrictions.size()) return nullptr;
    return aiRegions_.lookup(uint32_t(mapSize_),terrain_,restrictions[size_t(restriction)].passableBuildableDmgMultiplier);
}

bool Game::buildAiMilitaryRegions(int restriction,std::vector<uint8_t> &tiles) const {
    const auto *regions=aiMilitaryRegions(restriction);
    if (!regions) return false;
    tiles=*regions;
    return true;
}

std::optional<AiMilitaryGroups> Game::availableAiMilitaryGroups(int player,std::optional<int> requested,bool exploring,bool air) {
    if(player<=0 || size_t(player)>=aiPlayers_.size() || mapSize_<=0)return std::nullopt;
    auto &state=aiPlayers_[size_t(player)];
    const int percentage=air?223:227;
    if(!state.strategicNumbers.count(230) || (!requested && !state.strategicNumbers.count(percentage)))return std::nullopt;
    std::vector<const Object*> available;
    const auto consider=[&](const Object &actor) {
        if(actor.hidden || actor.garrisonedInId>=0)return;
        for(const auto &group:state.militaryGroups)
            if(std::find(group.members.begin(),group.members.end(),int32_t(actor.spawnId))!=group.members.end())return;
        available.push_back(&actor);
    };
    if(air) {
        // 59fd6d registers non-boat aircraft; 5abf80 omits transports (class 59).
        for(const auto &actor:objects_) {
            if(!actor.active || actor.player!=player || !actor.unit || (actor.unit->trait&2))continue;
            const int cls=actor.unit->cls;
            if(cls==43 || cls==48 || cls==62 || cls==63 || cls==64)consider(actor);
        }
    } else for(int32_t id:state.militarySoldiers) {
        const auto *actor=findObject(id);
        if(actor && actor->unit->cls!=51 && (actor->unit->cls!=50 || difficulty_<=2))consider(*actor);
    }
    if(available.empty())return AiMilitaryGroups{};
    std::map<int,std::vector<uint8_t>> zones;
    const auto region=[&](const Object &center,const Object &sample)->std::optional<uint8_t> {
        const int restriction=center.unit->terrainRestriction;
        if(!std::isfinite(sample.x) ||
           !std::isfinite(sample.y) || sample.x<0 || sample.y<0 || sample.x>=mapSize_ || sample.y>=mapSize_)return std::nullopt;
        auto it=zones.find(restriction);
        if(it==zones.end()) {
            std::vector<uint8_t> tiles;
            if(!buildAiMilitaryRegions(restriction,tiles))return std::nullopt;
            it=zones.emplace(restriction,std::move(tiles)).first;
        }
        const int originalX=int(float(mapSize_)-sample.y),originalY=int(sample.x);
        if(originalX<0 || originalX>=mapSize_ || originalY<0 || originalY>=mapSize_)return std::nullopt;
        return it->second[size_t(originalY)*mapSize_+originalX];
    };
    std::vector<AiMilitaryCandidate> candidates;
    for(const auto *object:available) {
        const auto own=region(*object,*object);if(!own)return std::nullopt;
        bool eligible=true;
        if(exploring) {
            double speed=modifiedUnitAttribute(*object,5,object->unit->speed);
            const auto *graphic=assets_.dat().graphic(objectGraphic(*object,*object->unit));
            if(graphic && graphic->speedMultiplier>0)speed*=graphic->speedMultiplier;
            // shortcut: Native production has no original action104 hold-refcount; defer these candidates.
            eligible=object->productionQueue.empty() && aiExploreCandidateEligible(object->unit->heroMode,speed);
        }
        candidates.push_back({int(object->spawnId),float(mapSize_)-object->y,object->x,*own,eligible});
    }
    const size_t n=std::min<size_t>(available.size(),40);
    std::vector<uint8_t> projected(n*n);
    for(size_t i=0;i<n;++i)for(size_t j=0;j<n;++j) {
        const auto value=region(*available[i],*available[j]);if(!value)return std::nullopt;
        projected[i*n+j]=*value;
    }
    return selectAiMilitaryGroups(candidates,projected,
        requested?*requested:aiMilitaryAttackCount(candidates.size(),state.strategicNumbers.at(percentage)),
        float(state.strategicNumbers.at(230)));
}

void Game::reconcileAiMilitaryGroups(int player,bool air) {
    auto &state=aiPlayers_[size_t(player)];
    const int minimum=air?17:16,maximum=air?27:26,groups=air?40:36;
    for(int key:{minimum,maximum,groups,42,43,98})if(!state.strategicNumbers.count(key))return;
    refreshAiMilitaryMembers(player);
    if(state.militarySoldiers.size()>size_t(INT32_MAX))return;
    std::vector<AiMilitaryAdmissionGroup> existing;
    for(const auto &group:state.militaryGroups)
        existing.push_back({group.id,group.type,group.state,int(group.members.size()),group.flags});
    AiMilitaryAdmissionSettings settings{int(state.militarySoldiers.size()),
        state.strategicNumbers.at(43),state.strategicNumbers.at(42),
        state.strategicNumbers.at(minimum),state.strategicNumbers.at(maximum),
        state.strategicNumbers.at(groups),state.strategicNumbers.at(98)};
    std::vector<int32_t> freeTransports;
    if(air) {
        settings.air=true;settings.soldiers=0;
        // 59fa80 keeps bombers separate from aircraft available for exploration.
        for(const auto &actor:objects_) {
            if(!actor.active || actor.player!=player || !actor.unit || (actor.unit->trait&2))continue;
            const int cls=actor.unit->cls;
            if(cls==59) {
                const int32_t id=int32_t(actor.spawnId);
                const bool assigned=std::any_of(state.militaryGroups.begin(),state.militaryGroups.end(),[&](const auto &group) {
                    return std::find(group.members.begin(),group.members.end(),id)!=group.members.end();
                });
                if(!assigned)freeTransports.push_back(id);
            } else if(cls==43)++settings.bombers;
            else if(cls==48 || cls==62 || cls==63 || cls==64)++settings.soldiers;
        }
    }
    // The separate original type112 source registry is still unrepresented.
    const auto plan=planAiMilitaryAdmission(std::move(existing),settings,state.nextMilitaryGroup,legacyRandomState_,
        freeTransports,air?state.strategicNumbers.at(66):0);
    if(!plan)return;
    for(const auto &operation:plan->operations) {
        if(operation.create) {
            AiMilitaryGatherGroup group{operation.id,1,operation.desired,{}};
            group.type=operation.type;
            if(operation.firstMember>=0) {
                const auto *actor=findObject(uint32_t(operation.firstMember));
                group.members.push_back(operation.firstMember);
                group.state=0;group.destination={actor->x,actor->y,actor->heightAboveGround};
                group.lastMemberAdded=uint32_t(std::llround(gameTime_*1000.0));
            }
            state.militaryGroups.push_back(std::move(group));
        } else {
            // Original5acee0 releases the registry entry without stopping members.
            state.militaryGroups.erase(std::remove_if(state.militaryGroups.begin(),state.militaryGroups.end(),
                [&](const auto &group){return group.id==operation.id;}),state.militaryGroups.end());
        }
    }
    state.nextMilitaryGroup=plan->nextId;legacyRandomState_=plan->randomState;
}

bool Game::queueAiExploreDestination(Object &object) {
    auto &state=aiPlayers_[size_t(object.player)];
    const Object *home=nullptr;
    for(int32_t id:state.militaryHomes)if((home=findObject(uint32_t(id))))break;
    if(mapSize_<=0)return false;
    std::vector<uint8_t> zones;
    if(!buildAiMilitaryRegions(object.unit->terrainRestriction,zones))return false;
    const int ox=int(float(mapSize_)-object.y),oy=int(object.x);
    if(ox<0 || oy<0 || ox>=mapSize_ || oy>=mapSize_)return false;
    const uint8_t zone=zones[size_t(oy)*mapSize_+ox];
    updateAiExplorationInformation(object.player);
    auto &information=state.explorationInformation;
    const int hx=home?int(float(mapSize_)-home->y):0,hy=home?int(home->x):0;
    constexpr int offsets[8][2]={{-1,-1},{0,-1},{1,-1},{1,0},{1,1},{0,1},{-1,1},{-1,0}};
    float best=-1;int bx=-1,by=-1;
    if(home)for(int radius:{10,15,20})for(const auto &offset:offsets) {
        const int x=hx+radius*offset[0],y=hy+radius*offset[1];
        if(x<0 || y<0 || x>=mapSize_ || y>=mapSize_)continue;
        const size_t index=size_t(y)*mapSize_+x;
        if(information[index]!=255 || zones[index]!=zone)continue;
        const double distance=geniePointFootprintDistance(float(mapSize_)-object.y,object.x,float(x),float(y),
            object.unit->collisionSize[1],object.unit->collisionSize[0]);
        if(best<0 || distance<best) {best=float(distance);bx=x;by=y;}
    }
    if(bx<0) {
        const auto destination=genieExploreRememberedDestination(int(object.spawnId),object.player,mapSize_,mapSize_,
            state.militaryKnownObjects,
            [&](int x,int y){return information[size_t(y)*mapSize_+x];},
            [&](int x,int y){return x<mapSize_ && y<mapSize_ && zones[size_t(y)*mapSize_+x]==zone;},
            [&](int x,int y,int){return geniePointFootprintDistance(float(mapSize_)-object.y,object.x,float(x),float(y),
                object.unit->collisionSize[1],object.unit->collisionSize[0]);},
            [&](int x,int y){return explorePathAvailable(object,x,y);},
            [&](int x,int y,uint8_t value){if(x<mapSize_ && y<mapSize_)information[size_t(y)*mapSize_+x]=value;});
        if(!destination)return false;
        bx=(*destination)[0];by=(*destination)[1];
    }
    information[size_t(by)*mapSize_+bx]=0;
    return queueExplore(object,float(by),float(mapSize_-bx));
}

bool Game::formAiMilitaryGroups(int player) {
    if(player<=0 || size_t(player)>=aiPlayers_.size() || mapSize_<=0)return false;
    auto &state=aiPlayers_[size_t(player)];refreshAiMilitaryMembers(player);
    for(int key:{34,41,227,230})if(!state.strategicNumbers.count(key))return false;
    for(bool air:{false,true}) {
        if(air && (!state.strategicNumbers.count(223) || state.strategicNumbers.at(223)<=0))continue;
        const auto groups=availableAiMilitaryGroups(player,std::nullopt,false,air);
        if(!groups)return false;
        for(const auto &members:*groups) {
            if(state.nextMilitaryGroup==INT32_MAX)return false;
            AiMilitaryGatherGroup group{state.nextMilitaryGroup++,1,0,{}};
            group.type=air?108:100;
            group.members.assign(members.begin(),members.end());group.desiredCount=int(members.size());
            group.flags|=8u; // Original5ae70a marks attack-now groups to shrink requested strength after losses.
            if(!members.empty())group.lastMemberAdded=uint32_t(std::llround(gameTime_*1000.0));
            for(int32_t id:group.members)queueAiMilitaryStop(player,id);
            state.militaryGroups.push_back(std::move(group));
        }
    }
    return true;
}

bool Game::aiMilitaryCanUseNativePolicy(int player,uint32_t id) const {
    if(player<=0 || size_t(player)>=aiPlayers_.size())return false;
    const auto &state=aiPlayers_[size_t(player)];
    if (state.scripted) return false;
    const auto &groups=state.militaryGroups;
    for(const auto &group:groups)if(std::find(group.members.begin(),group.members.end(),int32_t(id))!=group.members.end())
        return false; // Original group planning/search now owns grouped actors, including suspended searches.
    const auto *object=findObject(id);
    const bool unsupported=object && (!aiMilitarySoldierClass(object->unit->cls) || object->unit->cls==51);
    // Slow recruits can help the short-match AI search while its explorer slot awaits an eligible unit.
    const bool vacantScout=skirmish_ && std::any_of(groups.begin(),groups.end(),[](const auto &group) {
        return group.type==101 && group.desiredCount>0 && group.members.empty();
    });
    return groups.empty() || unsupported || vacantScout;
}

void Game::queueAiMilitaryAttack(int player,const AiMilitaryGatherGroup &group,const Object &target) {
    const auto members=group.members;const auto targetId=target.spawnId;
    // Original44d720 emits one local opcode2 packet. Formation placement remains the shared native provider.
    localCommands_.enqueue([this,player,members,targetId] {
        auto *enemy=findObject(targetId);
        if(!enemy || !enemy->active || enemy->hidden)return;
        std::vector<Object*> actors;
        for(int32_t id:members) {
            auto *actor=id>=0?findObject(uint32_t(id)):nullptr;
            if(actor && actor->active && !actor->hidden && actor->garrisonedInId<0 && actor->player==player)
                actors.push_back(actor);
        }
        issueGroupAttack(actors,*enemy);
    });
}

void Game::rememberAiMilitaryObject(int player,const Object &object) {
    auto &state=aiPlayers_[size_t(player)];
    const int32_t id=int32_t(object.spawnId);
    auto [slot,inserted]=state.militaryKnownSlots.emplace(id,state.militaryKnownObjects.size());
    if(inserted)state.militaryKnownObjects.push_back({});
    // 58861f truncates coordinates and 587f2e writes their low bytes.
    state.militaryKnownObjects[slot->second]={id,object.player,
        {uint8_t(int(float(mapSize_)-object.y)),uint8_t(int(object.x)),uint8_t(int(object.heightAboveGround))}};
}

void Game::updateAiKnownObjects(int player) {
    auto &state=aiPlayers_[size_t(player)];
    const auto visible=[&](const Object &object) {
        return visibleTargets_.slot(size_t(player-1),object.spawnId)!=size_t(-1);
    };
    // shortcut: Observed native objects supply append/update order until original AI knowledge callbacks are ported.
    for(const auto &object:objects_)if(object.active && object.unit && object.spawnId<=uint32_t(INT32_MAX) && visible(object)) {
        const int32_t id=int32_t(object.spawnId);
        state.knownCategoryMemory.observe(player,id,object.player,object.unit->id,
                                         object.unit->cls,uint32_t(gameTime_*1000.0));
        rememberAiMilitaryObject(player,object);
    }
    // Original591eb0 periodically rebuilds from known IDs, not from the world.
    // Its lookup deliberately sees current type/owner outside sight and retains
    // dying actors until the world actually removes their IDs.
    state.knownCategoryMemory.refreshIfDue(player,uint32_t(gameTime_*1000.0),
        [&](int id)->std::optional<AiKnownCategorySnapshot> {
            const auto *object=findObject(uint32_t(id));
            if(!object || !object->unit)return std::nullopt;
            return AiKnownCategorySnapshot{object->unit->id,object->unit->cls,object->player};
        });
}

// 4a1ff0 tries a tile path after the direct military route fails. If the origin
// is enclosed, 4bd6a0 runs out of neighbours on its first expansion.
AiGroupTargetAdmission Game::militaryTileStart(const Object &mover,const Object &target,float range) const {
    if (isAirUnit(mover)) return AiGroupTargetAdmission::Unsupported;
    const auto start=originalObjectPosition(mover);
    const auto goal=originalObjectPosition(target);
    const int x=int(start[0]),y=int(start[1]);
    if (x<0 || y<0 || x>=mapSize_ || y>=mapSize_) return AiGroupTargetAdmission::Unsupported;
    const auto &sourceHalf=mover.unit->collisionSize;
    const auto &targetHalf=target.unit->collisionSize;
    if (double(genieTargetDistance(start[0],start[1],sourceHalf[1],sourceHalf[0],
                                   goal[0],goal[1],targetHalf[1],targetHalf[0]))-range < 1e-7f)
        return AiGroupTargetAdmission::Accepted;
    // 4bd781 accepts the target's occupied footprint. Leave adjacent targets
    // to that check before concluding that the origin has no departures.
    const int left=int(double(goal[0])-targetHalf[1]),top=int(double(goal[1])-targetHalf[0]);
    const int right=std::max(int(goal[0]),int(double(goal[0])+targetHalf[1]-.01f));
    const int bottom=std::max(int(goal[1]),int(double(goal[1])+targetHalf[0]-.01f));
    if (x>=left && x<=right && y>=top && y<=bottom) return AiGroupTargetAdmission::Accepted;
    if (x+1>=left && x-1<=right && y+1>=top && y-1<=bottom) return AiGroupTargetAdmission::Unsupported;
    // On each blocked neighbour 4be478 scans its 3x3 neighbourhood. The mover's
    // own registration prevents the wall-only exception unless the target owner's
    // wall is also registered on that very tile (623c70).
    const auto &origin=staticObstructionCells_[size_t(mapSize_-1-x)*mapSize_+y];
    for (uint32_t index:origin) {
        const auto &wall=objects_[index];
        if (wall.active && !wall.hidden && wall.player==target.player && wall.unit->cls==6 &&
            int(mapSize_-wall.y)==x && int(wall.x)==y) return AiGroupTargetAdmission::Unsupported;
    }
    std::vector<std::array<float,4>> footprints;
    localObstacleBounds(mover,{std::max(0,x-1),std::max(0,y-1),std::min(mapSize_-1,x+1),std::min(mapSize_-1,y+1)},
                        false,0.f,nullptr,&footprints);
    // Diagonal departures also require both orthogonal flanks at 4be251.
    for (const auto offset:std::array<std::array<int,2>,4>{{{-1,0},{1,0},{0,-1},{0,1}}}) {
        const float col=x+offset[0]+.5f,row=y+offset[1]+.5f;
        if (terrainPassable(mover,row,mapSize_-col) &&
            std::none_of(footprints.begin(),footprints.end(),[&](const auto &box) {
                return col>=box[0] && col<box[2] && row>=box[1] && row<box[3];
            })) return AiGroupTargetAdmission::Unsupported;
    }
    return AiGroupTargetAdmission::Rejected;
}

// 4a1ff0 calls the same tile search for the full target footprint. Unlike the
// direct query, 4be478 can enter a blocked footprint tile that has no nearby
// registered objects, or whose registered objects share a tile with an enemy wall.
AiGroupTargetAdmission Game::militaryTileFallback(const Object &mover,const Object &target,std::vector<int32_t> &blockers) {
    if (mapSize_<3 || isAirUnit(mover)) return AiGroupTargetAdmission::Unsupported;
    const auto source=originalObjectPosition(mover);
    const auto goal=originalObjectPosition(target);
    const std::array<int,2> start{int(source[0]),int(source[1])};
    const int tx=int(goal[0]),ty=int(goal[1]);
    const auto &grid=coarsePathGrid(mover);
    // Tile queries use dense map indices. Keep registration and occupancy
    // separate: the mover and the target still register in the wall test.
    struct Tile { bool registered=false, occupied=false; };
    std::vector<Tile> tiles(size_t(mapSize_)*mapSize_);
    std::unordered_map<int,int32_t> walls;
    for (const auto &object:objects_) {
        if (!object.active || object.hidden || object.garrisonedInId>=0 || !object.unit) continue;
        const auto pos=originalObjectPosition(object);
        const int key=int(pos[0])*mapSize_+int(pos[1]);
        if (size_t(key)<tiles.size()) tiles[key].registered=true;
        // Match occupiedPathTiles, which uses projected rather than physical coordinates.
        if (&object!=&target && object.spawnId!=mover.spawnId && object.unit->collisionSize[2]>0 &&
            object.unit->flyMode==mover.unit->flyMode) {
            const int projected=int(mapSize_-object.y)*mapSize_+int(object.x);
            if (size_t(projected)<tiles.size()) tiles[projected].occupied=true;
        }
        if (object.player==target.player && object.unit->cls==6) walls.emplace(key,int32_t(object.spawnId));
    }
    const auto canCross=[&](int x,int y) {
        const int key=x*mapSize_+y;
        if (grid.at(x,y,0).edges && !tiles[key].occupied) return true;
        if (!terrainPassable(mover,y+.5f,mapSize_-x-.5f)) return false;
        for (int xx=std::max(0,x-1);xx<=std::min(mapSize_-1,x+1);++xx)
            for (int yy=std::max(0,y-1);yy<=std::min(mapSize_-1,y+1);++yy) {
                const int neighbor=xx*mapSize_+yy;
                if (tiles[neighbor].registered && !walls.count(neighbor)) return false;
            }
        return true;
    };
    const int budget=std::min(20001,25*int(std::hypot(tx-start[0],ty-start[1]))+1);
    const auto route=tileTargetRoute(mapSize_,start[0],start[1],tx,ty,goal[0],goal[1],
        target.unit->collisionSize[1],target.unit->collisionSize[0],canCross,
        [&](int x,int y) { return !tiles[x*mapSize_+y].occupied && staticPassableAt(mover,y+.5f,mapSize_-x-.5f,&target); },budget);
    if (route.empty()) return AiGroupTargetAdmission::Rejected;
    if (walls.empty()) return AiGroupTargetAdmission::Accepted;
    // 4be980 scans each reconstructed tile, except the approach's start tile.
    // 593f3f consults an additional target list when the route encounters walls.
    size_t count=0;
    auto tile=route.back();
    for (size_t i=route.size(); i-->0;) {
        const auto previous=i?route[i-1]:start;
        while (tile!=previous) {
            const int left=std::clamp(tile[0]-1,0,mapSize_-3),top=std::clamp(tile[1]-1,0,mapSize_-3);
            for (int x=left;x<left+3;++x) for (int y=top;y<top+3;++y)
                if (const auto wall=walls.find(x*mapSize_+y);wall!=walls.end() && count<militaryWallScratch_.size())
                    militaryWallScratch_[count++]=wall->second;
            for (int axis=0;axis<2;++axis)
                tile[axis]+=(previous[axis]>tile[axis])-(previous[axis]<tile[axis]);
        }
    }
    // 4bec70 starts one past the last registration. The search resets its count
    // but reuses this buffer, so a shorter search can return a previous wall.
    // The following word at the 128-entry limit is the default terrain override (-1).
    if (count) for (size_t i=std::min(count+1,militaryWallScratch_.size());i-->0;) {
        const auto raw=militaryWallScratch_[i];
        const auto id=raw?raw:int32_t(scenarioZeroAlias_);
        const auto *object=findObject(uint32_t(id));
        if (object && object->active && std::find(blockers.begin(),blockers.end(),id)==blockers.end())
            blockers.push_back(id);
    }
    return AiGroupTargetAdmission::Accepted;
}

bool Game::updateAiMilitaryTargets(int player,uint32_t started,uint32_t budget,bool air) {
    updateAiKnownObjects(player);
    auto &state=aiPlayers_[size_t(player)];
    const auto visible=[&](const Object &object) {
        return visibleTargets_.slot(size_t(player-1),object.spawnId)!=size_t(-1);
    };
    std::map<int,std::vector<uint8_t>> zones;
    const auto region=[&](const Object &member,const Object &sample)->std::optional<uint8_t> {
        const int restriction=member.unit->terrainRestriction;
        auto found=zones.find(restriction);
        if(found==zones.end()) {
            std::vector<uint8_t> tiles;
            if(!buildAiMilitaryRegions(restriction,tiles))return std::nullopt;
            found=zones.emplace(restriction,std::move(tiles)).first;
        }
        const float x=float(mapSize_)-sample.y,y=sample.x;
        if(!std::isfinite(x) || !std::isfinite(y) || x<0 || y<0 || x>=mapSize_ || y>=mapSize_)return std::nullopt;
        return found->second[size_t(int(y))*mapSize_+int(x)];
    };
    const auto allied=[&](int owner) {
        return owner==player || (owner>=0 && size_t(owner)<players_[size_t(player-1)].diplomacy.size() &&
                                players_[size_t(player-1)].diplomacy[size_t(owner)]==0);
    };
    const auto distance=[&](const Object &object,float originalX,float originalY) {
        return float(geniePointFootprintDistance(float(mapSize_)-object.y,object.x,originalX,originalY,
                                                object.unit->collisionSize[1],object.unit->collisionSize[0]));
    };
    const auto range=[&](const Object &object) {return modifiedUnitAttribute(object,12,object.unit->maxRange);};
    const auto conversionCandidate=[&](const Object &source,const Object &target) {
        return conversionEligible(source,target,true);
    };
    const auto damage=[&](const Object &source,const Object &target) {
        return AiGroupDamageInput{float(canAttackTarget(source,target)?attackDamage(source,target):0),
            modifiedUnitAttribute(source,10,source.unit->reloadTime),
            source.unit->cls==50 && canConvert(source,target)};
    };
    const auto clock=std::cref(aiBudgetClock_);
    const uint32_t simulationTime=uint32_t(std::llround(gameTime_*1000.0));
    auto &pass=air ? state.airPlanning : state.landPlanning;
    return pass.advance(state.militaryGroups,air,started,budget,clock,[&](AiMilitaryGatherGroup &group) {
        if(group.type==101 || group.type==109) {
            const bool retry=group.initialized && state.strategicNumbers.count(76) &&
                aiExploreGroupRetry(group.flags,group.search.lastBusyTime,simulationTime,state.strategicNumbers.at(76));
            if(group.state==6 && (!group.initialized || retry)) {
                group.targetId=-1;group.initialized=true;
                for(int32_t id:group.members) {
                    auto *object=id>=0?findObject(uint32_t(id)):nullptr;
                    if(object && object->active && object->player==player)queueAiInitialExplore(*object,false);
                }
                if(retry)group.search.lastBusyTime=simulationTime;
            }
            return;
        }
        if(group.state==18) {
            advanceAiGroupSearch(group.search,group.flags,group.state,simulationTime,[&] {
                for(int32_t id:group.members)queueAiMilitaryStop(player,id);
            });
            return;
        }
        if(group.state!=2)return;
        auto *first=group.members.empty()?nullptr:findObject(uint32_t(group.members.front()));
        if(group.targetId>=0) {
            const auto *target=findObject(uint32_t(group.targetId));
            AiGroupRetainedTarget retained;
            retained.resolved=target && target->active;
            retained.memberResolved=first && first->active;
            if(target) {
                retained.hp=target->hitPoints;retained.allied=allied(target->player);
                retained.visibility=visible(*target)?1:0;retained.unitType=target->unit->type;
            }
            retained.groupFlags=group.flags;
            auto decision=retainAiGroupTarget(retained);
            if(decision==AiGroupTargetRetention::NeedsPath) {
                // 5a3372 rechecks the first member's route to the footprint with zero weapon clearance.
                std::vector<std::array<float,2>> path;
                const auto own=region(*first,*first),other=region(*first,*target);
                if(own && other && *own!=*other)retained.pathResult=0;
                else retained.pathResult=findPath(*first,target->x,target->y,path,target,0,true);
                decision=retainAiGroupTarget(retained);
            }
            if(decision==AiGroupTargetRetention::Redispatch) {
                // Original59b160 opcode2 force1 reaches the same local group command;
                // issueGroupAttack replaces eligible actors' actions, retaining native formation placement.
                queueAiMilitaryAttack(player,group,*target);
                return;
            }
            if(decision==AiGroupTargetRetention::Retain || decision==AiGroupTargetRetention::NeedsPath)return;
            if(decision==AiGroupTargetRetention::ResetAndStop)
                for(int32_t id:group.members)queueAiMilitaryStop(player,id);
            // On a dead or allied fallback target, 5a33e6 stops the members
            // and returns directly to target selection on the next visit.
            const bool retry=!group.fallbackTargets.empty() && decision==AiGroupTargetRetention::ResetAndStop;
            group.fallbackTargets.clear();
            group.targetId=-1;group.state=retry?2:1;group.initialized=false;group.targetCandidates.clear();group.targetRanking={};group.targetContinuation={};
            return;
        }
        if(!first || !first->active)return;
        if(!group.targetContinuation.active) {
            std::vector<AiGroupMemberInput> members;
            bool supported=true;
            for(int32_t id:group.members) {
                const auto *object=findObject(uint32_t(id));
                if(!object || !object->active){supported=false;break;}
                const auto own=region(*object,*object);
                if(!own){supported=false;break;}
                members.push_back({id,true,*own,object->unit->trait,object->unit->cls,
                    {float(mapSize_)-object->y,object->heightAboveGround,object->x},object->hitPoints,range(*object)});
            }
            const auto aggregate=supported?aggregateAiTargetGroup(members):std::nullopt;
            if(!aggregate || !aggregate->landMode)return;
            group.targetCandidates.clear();group.targetRanking={};group.targetRange=aggregate->minRange;
            group.targetSearchUnsupported=false;
            // The same known enemies defend each candidate. Resolve their current
            // ranges once per ranking, preserving the order and any repeated records.
            struct Defender { const Object *object; float range; };
            std::optional<std::vector<Defender>> defenders;
            std::vector<AiTargetCandidate> metrics;
            for(const auto &record:state.militaryKnownObjects) {
                const auto *target=findObject(uint32_t(record.id));
                if(!target || !target->active)continue;
                AiGroupTargetPriorityInputs priorities;
                // shortcut: Current match modes have no Terminate/victory-event controller; connect events109..115 before adding those modes.
                priorities.terminateMode=false;priorities.ownerFlag114=false;priorities.ownerFlag109=false;
                priorities.sn106=state.strategicNumbers.at(106);priorities.sn107=state.strategicNumbers.at(107);
                priorities.sn108=state.strategicNumbers.at(108);
                const auto priority=resolveAiGroupTargetPriority(target->unit->id,target->unit->cls,priorities);
                if(!priority){group.targetSearchUnsupported=true;continue;}
                const auto targetRegion=region(*first,*target);if(!targetRegion){group.targetSearchUnsupported=true;continue;}
                AiGroupTargetFilter filter;
                filter.recordId=record.id;filter.recordOwner=record.owner;filter.allied=allied(target->player);
                filter.hp=target->hitPoints;filter.unitType=target->unit->type;filter.prototypeId=target->unit->id;
                filter.unitClass=target->unit->cls;filter.trait=target->unit->trait;filter.visibility=visible(*target)?1:0;
                filter.region=*targetRegion;
                // 593503 rejects retired owners. 593586 skips moving units on
                // acquisition; an existing attack uses the separate retention checks.
                filter.ownerState=resignedPlayers_[target->player]?2:0;
                filter.excludedByVirtual300=target->movingObstruction || target->hidden || target->garrisonedInId>=0;
                if(aggregate->allClass50)filter.conversionEligible=conversionCandidate(*first,*target);
                const auto admission=filterAiGroupTarget(*aggregate,filter);
                if(admission==AiGroupTargetAdmission::Unsupported)group.targetSearchUnsupported=true;
                if(admission!=AiGroupTargetAdmission::Accepted)continue;
                if (!defenders) {
                    defenders.emplace();
                    const auto &diplomacy=players_[size_t(player-1)].diplomacy;
                    for (const auto &known:state.militaryKnownObjects) {
                        if (known.owner<=0 || size_t(known.owner)>=diplomacy.size() || diplomacy[size_t(known.owner)]!=3)
                            continue;
                        const auto *threat=findObject(uint32_t(known.id));
                        if (threat && threat->unit && threat->active)
                            defenders->push_back({threat,range(*threat)});
                    }
                }
                std::vector<const Object*> threats;
                for (const auto &[threat,reach]:*defenders) {
                    if (aiGroupThreatInRange(true,true,2,threat->hitPoints,
                        distance(*threat,float(mapSize_)-target->y,target->x),reach)) threats.push_back(threat);
                }
                std::vector<AiGroupCombatMember> combat;
                for(int32_t id:group.members) {
                    const auto *object=findObject(uint32_t(id));
                    AiGroupCombatMember member;member.hp=object->hitPoints;member.attack=damage(*object,*target);
                    for(const auto *threat:threats)member.threats.push_back(damage(*threat,*object));
                    combat.push_back(std::move(member));
                }
                const auto metric=buildAiGroupTargetMetric(combat,threats.empty(),target->hitPoints,
                    distance(*target,aggregate->centroid[0],aggregate->centroid[2]),*targetRegion==aggregate->region,
                    target->unit->id,target->unit->cls,*priority);
                if(!metric){group.targetSearchUnsupported=true;continue;}
                group.targetCandidates.push_back(record.id);metrics.push_back(*metric);
                if(metrics.size()==1024)break;
            }
            const auto ranking=rankAiTargets(metrics);
            if(!ranking){group.targetCandidates.clear();return;}
            group.targetRanking=*ranking;
        }
        bool usedTileFallback=false;
        std::vector<int32_t> wallBlockers;
        const auto selected=selectAiGroupTarget(group.targetRanking,group.targetContinuation,started,budget,clock,[&](size_t index) {
            const auto *target=findObject(uint32_t(group.targetCandidates[index]));
            if(!target || !target->active)return AiGroupTargetAdmission::Rejected;
            std::vector<std::array<float,2>> path;
            // 593ad1 admits only a completed direct route. A partial advance to the near side of a wall uses the fallback.
            if(findPath(*first,target->x,target->y,path,target,group.targetRange,true))return AiGroupTargetAdmission::Accepted;
            const auto own=region(*first,*first),other=region(*first,*target);
            if (!own || !other) return AiGroupTargetAdmission::Unsupported;
            if (*own!=*other) return AiGroupTargetAdmission::Rejected;
            const auto start=militaryTileStart(*first,*target,group.targetRange);
            const auto fallback=start==AiGroupTargetAdmission::Unsupported?militaryTileFallback(*first,*target,wallBlockers):start;
            usedTileFallback=fallback==AiGroupTargetAdmission::Accepted;
            return fallback;
        });
        // The original holds the entire owner phase only when a timed search actually yielded.
        if(selected.status==AiGroupTargetSelectionStatus::Budget) group.flags|=64u;
        else group.flags&=~64u;
        // 593f3f records wall IDs and the primary target (19 slots) and 594083
        // looks up only the first entry. An existing scenery object can have no
        // military record, in which case the caller follows its targetless path.
        const int32_t firstBlocker=wallBlockers.empty()?-1:wallBlockers.front();
        bool hasTarget=selected.status==AiGroupTargetSelectionStatus::Selected;
        if (hasTarget && firstBlocker>=0) {
            for (int32_t id:wallBlockers) {
                const auto *object=findObject(uint32_t(id));
                const int cls=object->unit->cls;
                const bool admitted=(cls>=5 && cls<=18) || (cls>=32 && cls<=40) ||
                                    (cls>=43 && cls<=59) || (cls>=62 && cls<=64);
                if (id==firstBlocker) hasTarget=admitted;
                if (!admitted) continue;
                auto slot=state.militaryKnownSlots.emplace(id,state.militaryKnownObjects.size());
                if (slot.second) state.militaryKnownObjects.push_back({});
                const auto position=originalObjectPosition(*object);
                state.militaryKnownObjects[slot.first->second]={id,object->player,
                    {uint8_t(int(position[0])),uint8_t(int(position[1])),uint8_t(int(object->heightAboveGround))}};
            }
        }
        if (selected.status==AiGroupTargetSelectionStatus::Selected) {
            group.fallbackTargets.clear();
            if (usedTileFallback) {
                group.fallbackTargets.assign(wallBlockers.begin(),wallBlockers.begin()+std::min<size_t>(19,wallBlockers.size()));
                if (group.fallbackTargets.size()<19) group.fallbackTargets.push_back(group.targetCandidates[selected.index]);
            }
        }
        if(hasTarget) {
            group.targetId=firstBlocker>=0?firstBlocker:group.targetCandidates[selected.index];group.flags|=32u;group.initialized=true;
            if(const auto *target=findObject(uint32_t(group.targetId)))queueAiMilitaryAttack(player,group,*target);
            group.targetCandidates.clear();group.targetRanking={};
        } else if((selected.status==AiGroupTargetSelectionStatus::Exhausted && !group.targetSearchUnsupported) ||
                  (selected.status==AiGroupTargetSelectionStatus::Selected && !hasTarget)) {
            beginAiGroupSearch(group.search,group.flags,group.state,group.initialized,simulationTime,[&] {
                const auto point=aiGroupSearchPoint(group.search,mapSize_,mapSize_,[&] {
                    return genieRandomDraw(legacyRandomState_);
                });
                if(!point)return;
                const auto members=group.members;
                const float x=float((*point)[1]),y=float(mapSize_)-float((*point)[0]);
                // shortcut: Original targetless opcode2 uses native group movement/path placement;
                // original formation attack-move ownership and movement-group callbacks remain unported.
                localCommands_.enqueue([this,player,members,x,y] {
                    std::vector<Object*> actors;
                    for(int32_t id:members) {
                        auto *actor=id>=0?findObject(uint32_t(id)):nullptr;
                        if(actor && actor->active && actor->player==player && !actor->hidden && actor->garrisonedInId<0) {
                            clearUnitCommandOrder(*actor);
                            actors.push_back(actor);
                        }
                    }
                    issueGroupMove(std::move(actors),x,y);
                });
            });
            group.targetId=-1;
        }
    });
}

std::optional<AiMilitaryGatherMember> Game::aiGatherMember(int player,int32_t id,const std::array<float,3> &destination) const {
    const auto *object=findObject(uint32_t(id));
    if(!object || !object->active || object->player!=player || object->hidden || object->garrisonedInId>=0)return std::nullopt;
    // shortcut: Native head-state mapping replaces original controller task/command metadata.
    const int task=object->tacticalMovement.present || object->pointMovement.present?610:
        object->exploration?605:object->conversionTargetId?604:object->attackTargetId?600:object->state==State::Idle?-1:0;
    const double distance=geniePointFootprintDistance(float(mapSize_)-object->y,object->x,
        destination[1] == -1.f ? -1.f : float(mapSize_)-destination[1],destination[0],object->unit->collisionSize[1],object->unit->collisionSize[0]);
    return AiMilitaryGatherMember{distance,task,task==-1?-1:0};
}

bool Game::runAiMilitaryPhase(int player,int phase,uint32_t started,uint32_t budget) {
    auto &state=aiPlayers_[size_t(player)];
    if (phase==0 || phase==1) {
        reconcileAiMilitaryGroups(player,phase==1);
        return true;
    }
    if (state.militaryGroups.empty() || !state.strategicNumbers.count(34) ||
        !state.strategicNumbers.count(41)) return true;
    if ((phase>=10 && phase<=12) && std::none_of(state.militaryGroups.begin(),state.militaryGroups.end(),
            [](const auto &group){return group.type>=108 && group.type<=110;})) return true;
    if (phase==9 || phase==12) {
        return updateAiMilitaryTargets(player,started,budget,phase==12);
    }
    const auto number=[&](int key) {return state.strategicNumbers.at(key);};
    const auto lookup=[&](int32_t id,const std::array<float,3> &destination){return aiGatherMember(player,id,destination);};
    std::map<int,std::vector<uint8_t>> zones;
    const auto deficitRegions=[&](const AiMilitaryGatherGroup &group)->std::optional<bool> {
        const auto member=std::find_if(group.members.begin(),group.members.end(),[](int32_t id){return id>=0;});
        const auto *first=member==group.members.end()?nullptr:findObject(uint32_t(*member));
        const Object *home=nullptr;
        for(int32_t id:state.militaryHomes) {
            const auto *candidate=findObject(uint32_t(id));
            if(candidate && candidate->unit->id==109){home=candidate;break;}
        }
        if(!first || !home)return false;
        const int restriction=first->unit->terrainRestriction;
        auto found=zones.find(restriction);
        if(found==zones.end()) {
            std::vector<uint8_t> tiles;
            if(!buildAiMilitaryRegions(restriction,tiles))return std::nullopt;
            found=zones.emplace(restriction,std::move(tiles)).first;
        }
        const auto sample=[&](const Object &object)->std::optional<uint8_t> {
            const float x=float(mapSize_)-object.y,y=object.x;
            if(!std::isfinite(x) || !std::isfinite(y) || x<0 || y<0 || x>=mapSize_ || y>=mapSize_)return std::nullopt;
            return found->second[size_t(int(y))*mapSize_+int(x)];
        };
        const auto own=sample(*first),atHome=sample(*home);
        if(!own || !atHome)return std::nullopt;
        return *own!=*atHome;
    };
    const auto clock=std::cref(aiBudgetClock_);
    const auto advanceReadiness=[&](AiMilitaryReadinessPass &pass,uint32_t start,uint32_t remaining,bool air) {
        const auto stop=[&](int32_t id){queueAiMilitaryStop(player,id);};
        return pass.advance(state.militaryGroups,start,remaining,clock,
            [&](const auto &group){return aiMilitaryGatherReady(group,number(41),lookup);},
            [&](auto &group){dispatchAiMilitaryGather(group,player,7,number(41),number(34),false,lookup,stop,
                [&](const auto &order){if(order.range>=0)tacticalCommands_.enqueue(order);});},
            stop,[] {},deficitRegions,air);
    };
    if (phase==7 || phase==10) {
        const bool air=phase==10;
        const int exploreType=air?109:101,attackType=air?108:100;
        refreshAiGatherDestinations(state.militaryGroups,[&](int32_t id)->std::optional<std::array<float,3>> {
            const auto *object=findObject(uint32_t(id));if(!object)return std::nullopt;
            return std::array<float,3>{object->x,object->y,object->heightAboveGround};
        },air);
        // Original phase7/10 replenishes exploration groups before attack groups.
        for(auto &group:state.militaryGroups)if(group.type==exploreType &&
            int64_t(group.members.size())<group.desiredCount) {
            if(group.flags&8u) {group.desiredCount=int(group.members.size());continue;}
            if(group.initialized)continue;
            std::optional<int32_t> selected;
            if(group.desiredCount==1) {
                const auto consider=[&](const Object *object) {
                    if(!object || !object->active || object->player!=player || object->hidden ||
                       object->garrisonedInId>=0 || !aiPreferredExplorerClass(object->unit->cls) ||
                       (air && ((object->unit->trait&2) || object->unit->cls==47)))return;
                    const int32_t id=int32_t(object->spawnId);
                    const bool assigned=std::any_of(state.militaryGroups.begin(),state.militaryGroups.end(),[&](const auto &g) {
                        return std::find(g.members.begin(),g.members.end(),id)!=g.members.end();});
                    if(!assigned)selected=id;
                };
                if(air) {
                    for(const auto &object:objects_) {consider(&object);if(selected)break;}
                } else for(int32_t id:state.militarySoldiers) {consider(findObject(id));if(selected)break;}
            }
            if(selected) {
                group.members.push_back(*selected);group.lastMemberAdded=uint32_t(std::llround(gameTime_*1000.0));
                if(air) {
                    const auto *actor=findObject(uint32_t(*selected));
                    group.destination={actor->x,actor->y,actor->heightAboveGround};
                }
            }
            else refillAiMilitaryGroup(group,0,group.flags,uint32_t(std::llround(gameTime_*1000.0)),
                [&](int requested)->std::optional<std::vector<int32_t>> {
                    const auto groups=availableAiMilitaryGroups(player,requested,true,air);
                    if(!groups)return std::nullopt;
                    return groups->empty()?std::vector<int32_t>{}:groups->front();
                });
        }
        for(auto &group:state.militaryGroups) {
            if(group.type!=attackType && group.type!=exploreType)continue;
            std::vector<AiGroupSearchMember> searchMembers;
            for(int32_t id:group.members) {
                const auto *object=id>=0?findObject(uint32_t(id)):nullptr;
                if(!object || !object->active || object->player!=player || object->hitPoints<=0)continue;
                // shortcut: Native action slots supply task/state; no original movement-group registry yet.
                const int task=object->tacticalMovement.present || object->pointMovement.present?610:
                    object->exploration?605:object->conversionTargetId?604:object->attackTargetId?600:object->state==State::Idle?-1:0;
                const int actionState=object->tacticalMovement.present?object->tacticalMovement.state:
                    object->pointMovement.present?(object->pointMovement.status==GenieMovementStatus::Active?4:1):2;
                searchMembers.push_back({{float(mapSize_)-object->y,object->heightAboveGround,object->x},
                    true,aiGroupSearchIdle(actionState,task,-1,false,true)});
            }
            refreshAiGroupSearch(group.search,group.flags,searchMembers,uint32_t(std::llround(gameTime_*1000.0)));
            if(group.type==exploreType)continue;
            // Native groups currently originate from attack-now (flag8). Other origins/initialization remain unported.
            const int initialized=group.initialized?1:0;
            refillAiMilitaryGroup(group,initialized,group.flags,uint32_t(std::llround(gameTime_*1000.0)),
                [&](int requested)->std::optional<std::vector<int32_t>> {
                    const auto selected=availableAiMilitaryGroups(player,requested,false,air);
                    if(!selected)return std::nullopt;
                    return selected->empty()?std::vector<int32_t>{}:selected->front();
                });
        }
        return true;
    }
    if (phase==8 || phase==11) {
        auto &pass=phase==8 ? state.militaryReadiness : state.airReadiness;
        const auto result=advanceReadiness(pass,started,budget,phase==11);
        if(result==AiMilitaryReadinessResult::Unsupported) {
            // Invalid native region input stays unsupported; skip it without releasing the group.
            const auto it=std::find_if(state.militaryGroups.begin(),state.militaryGroups.end(),[&](const auto &group) {return group.id==pass.nextGroupId;});
            pass.nextGroupId=it!=state.militaryGroups.end() && it+1!=state.militaryGroups.end()?(it+1)->id:-1;
            return pass.nextGroupId==-1;
        }
        return result==AiMilitaryReadinessResult::Complete;
    }
    return true;
}

void Game::updateAiMilitary(int player,uint32_t budget) {
    if(player<=0 || size_t(player)>=aiPlayers_.size())return;
    auto &state=aiPlayers_[size_t(player)];
    if(state.militaryCycle.phase==AiMilitaryPhase::Refresh)reconcileAiMilitaryGroups(player);
    if(state.militaryGroups.empty() || !state.strategicNumbers.count(34) || !state.strategicNumbers.count(41))return;
    const auto now=std::cref(aiBudgetClock_);
    state.militaryCycle.advance(budget,now,
        [&] {runAiMilitaryPhase(player,7,now(),budget);},
        [&](uint32_t start,uint32_t allowance) {return runAiMilitaryPhase(player,8,start,allowance);},
        [&] {
            runAiMilitaryPhase(player,9,now(),budget);
            if(std::any_of(state.militaryGroups.begin(),state.militaryGroups.end(),[](const auto &g){return g.type>=108 && g.type<=110;})) {
                runAiMilitaryPhase(player,10,now(),budget);
                if(runAiMilitaryPhase(player,11,now(),budget))runAiMilitaryPhase(player,12,now(),budget);
            }
            updateSkirmishArmy(player);
        });
}

} // namespace swgb
