// SPDX-License-Identifier: GPL-3.0-or-later
#include "../src/engine/game.h"
#include "../src/engine/classic_hud_layout.h"
#include "../src/render/soft_renderer.h"
#include <algorithm>
#include "ai_budget_trace.h"
#include <cstdio>
#include <fstream>
#include <vector>
#include <iterator>
#include <limits>
#include <map>
#include <tuple>
#include <string_view>
#include <stdexcept>

static void check(bool value, const char *message) {
    if (!value) throw std::runtime_error(message);
}
static void enableAdvancedCommands(swgb::Game &game) {
    if(game.advancedMapEnabled())return;
    swgb::InputState click;
    const swgb::ClassicHudLayout layout(click.screenW,click.screenH);
    const auto control=layout.mapControl(swgb::ClassicHudLayout::Advanced);
    click.pointerX=layout.x(control.x+control.inset+control.diameter/2);
    click.pointerY=layout.y(control.y+control.diameter/2);
    click.selectPressed=true;
    game.updatePaused(0,click);
    check(game.advancedMapEnabled(),"Advanced command toggle");
}
#include "memory_inspection_checks.h"
#include "rubble_checks.h"
#include "healing_checks.h"
#include "garrison_admission_checks.h"
#include "nested_transport_checks.h"
#include "transport_exit_checks.h"
#include "air_transport_interception_checks.h"
#include "conversion_gameplay_checks.h"
#include "tribute_gameplay_checks.h"
#include "classic_score_checks.h"
#include "technology_browser_checks.h"
#include "holocron_gameplay_checks.h"
#include "monument_victory_checks.h"
#include "trade_gameplay_checks.h"
#include "trawler_work_checks.h"
#include "fishing_gameplay_checks.h"
#include "food_producer_checks.h"
#include "worker_role_checks.h"
#include "explosive_droid_checks.h"
#include "holocron_drop_gameplay_checks.h"
#include "conversion_threat_checks.h"
#include "conversion_retaliation_checks.h"
#include "worker_hit_checks.h"
#include "worker_help_checks.h"
#include "worker_raid_flight_checks.h"
#include "conversion_ownership_gameplay_checks.h"
#include "power_gameplay_checks.h"
#include "stealth_gameplay_checks.h"
#include "combat_modifier_checks.h"
#include "temple_income_checks.h"
#include "unit_cost_checks.h"
#include "research_cost_checks.h"
#include "automatic_technology_checks.h"
#include "ai_fog_checks.h"
#include "ai_time_checks.h"
#include "ai_timer_checks.h"
#include "ai_research_checks.h"
#include "ai_commodity_checks.h"
#include "ai_controller_checks.h"
#include "ai_build_escrow_checks.h"
#include "ai_build_admission_gameplay_checks.h"
#include "ai_raid_shelter_gameplay_checks.h"
#include "worker_projectile_warning_checks.h"
#include "ai_build_queue_gameplay_checks.h"
#include "dropsite_fact_gameplay_checks.h"
#include "military_admission_gameplay_checks.h"
#include "military_difficulty_gameplay_checks.h"
#include "ai_resource_knowledge_gameplay_checks.h"
#include "selection_checks.h"
#include "civilization_checks.h"
#include "scenario_import_checks.h"
#include "mobile_death_checks.h"
#include "scenario_ai_checks.h"
#include "actor_ai_timing_checks.h"
#include "explore_action_checks.h"
#include "explore_search_checks.h"
#include "tactical_explore_queue_checks.h"
#include "tactical_movement_checks.h"
#include "military_gameplay_checks.h"
#include "air_shelter_gameplay_checks.h"
#include "air_windup_checks.h"
#include "air_projectile_gameplay_checks.h"
#include "siege_projectile_checks.h"
#include "trooper_attack_checks.h"
#include "group_default_task_gameplay_checks.h"
#include "automatic_formation_checks.h"
#include "explore_spiral_checks.h"
#include "exploration_gameplay_checks.h"
#include "ai_source_checks.h"
#include "ai_context_gameplay_checks.h"
#include "player_military_facts_gameplay_checks.h"
#include "ai_known_category_checks.h"
#include "player_building_fact_gameplay_checks.h"
#include "player_unit_fact_gameplay_checks.h"
#include "economy_gameplay_checks.h"
#include "unit_line_gameplay_checks.h"
#include "ai_counter_identity_checks.h"
#include "ai_prefab_placement_gameplay_checks.h"
#include "ai_dropsite_placement_gameplay_checks.h"
#include "ai_wall_gameplay_checks.h"
#include "ai_build_positions_gameplay_checks.h"
#include "movement_progress_gameplay_checks.h"
#include "dynamic_detour_gameplay_checks.h"
#include "crowd_yield_gameplay_checks.h"
#include "delivery_corridor_gameplay_checks.h"
#include "ai_constructor_metadata_checks.h"
#include "rms_constructor_metadata_gameplay_checks.h"
#include "explore_revisit_checks.h"
#include "explore_revisit_gameplay_checks.h"

#include "civilian_explore_gameplay_checks.h"
#include "conquest_checks.h"
#include "fog_edge_checks.h"
#include "rms_spawn_checks.h"
#include "rms_owned_spawn_checks.h"
#include "rms_worker_spawn_checks.h"
#include "rms_scout_checks.h"
#include "rms_near_nova_checks.h"
#include "rms_holocron_checks.h"
#include "rms_holocron_map_checks.h"
#include "rms_forage_checks.h"
#include "rms_resource_prefix_checks.h"
#include "rms_herd_checks.h"
#include "rms_hunt_checks.h"
#include "rms_predator_checks.h"
#include "rms_explicit_tree_checks.h"
#include "rms_global_prefix_checks.h"
#include "rms_bird_checks.h"
#include "rms_global_predator_checks.h"
#include "rms_forest_hunt_checks.h"
#include "rms_packaged_forest_checks.h"
#include "rms_arid_fresh_checks.h"
#include "rms_packaged_startup_checks.h"
#include "rms_gaia_foundation_checks.h"
#include "rms_general_object_checks.h"
#include "rms_transport_render_checks.h"
#include "rms_cliff_map_checks.h"
#include "rms_coordinate_checks.h"
#include "rms_cliff_import_checks.h"
#include "rms_wave_checks.h"
#include "rms_hunt_profile_checks.h"
#include "rms_forest21_owned_checks.h"
#include "rms_forest21_holocron_checks.h"
#include "rms_forest21_water_resource_checks.h"
#include "rms_forest21_forage12_checks.h"
#include "rms_elevation_import_checks.h"
#include "rms_many_owned_checks.h"
#include "rms_owned_forest_checks.h"
#include "rms_foundation_overlap_checks.h"
#include "rms_forest_worker_checks.h"
#include "rms_worker_tree_collision_checks.h"
#include "rms_stalagmite_worker_checks.h"
#include "rms_near_forest_cc_checks.h"
#include "rms_near_worker_checks.h"
#include "rms_near_stalagmite_checks.h"
#include "rms_clipped_worker_checks.h"
#include "rms_many_owner_worker_checks.h"
#include "rms_many_forest_cleanup_checks.h"
#include "rms_many_forest_worker_checks.h"
#include "rms_many_clipped_worker_checks.h"
#include "rms_packaged_worker_checks.h"
#include "rms_grouped_checks.h"
#include "point_move_checks.h"

static void fogRendering(swgb::Assets &assets,swgb::SoftRenderer &renderer) {
    swgb::Game game(assets);
    std::string error;
    check(game.initSkirmish(0x5A17,&error),error.c_str());
    // Restart must not carry explored terrain from a previous setup choice.
    for(bool explored:{true,false,true,false}) {
        check(game.initSkirmish(0x5A17,&error,explored),error.c_str());
        check(game.tileVisibilityForTesting(60,2)==(explored?1:0),"Reveal-map choice survives initialization and resets prior exploration");
        check(!game.observedForTesting(1,60,2),"Explored terrain does not grant actual observation");
        check(!game.objectVisibleForTesting(game.commandCenterId(2)),"Neither map mode reveals unseen enemy buildings");
    }
    check(game.initSkirmish(0x5A17,&error),error.c_str());
    game.setLocalPlayerForTesting(3);
    game.setClassicHud(true);
    game.lookAt(30.5f,30.5f);
    const auto mobile=game.spawnObjectForTesting(1,83,2,30.5f,30.5f);
    check(mobile!=0,"Hidden mobile render fixture");
    game.render(renderer,960,544);
    const auto hidden=renderer.pixels();
    check(game.moveObjectForTesting(mobile,32.5f,30.5f),"Move unseen mobile");
    game.render(renderer,960,544);
    check(renderer.pixels()==hidden,"Unseen mobile motion leaks no world or minimap pixels");

    const auto building=game.spawnObjectForTesting(1,70,2,30.5f,30.5f);
    const auto scout=game.spawnObjectForTesting(1,83,3,29.5f,30.5f);
    check(building && scout,"Remembered building render fixture");
    game.render(renderer,960,544);
    check(renderer.pixels()!=hidden && game.rememberedForTesting(building),"Sight reveals building and records last known state");
    check(renderer.savePng("fog-visible.png"),"Save visible fog comparison");
    check(game.moveObjectForTesting(scout,4.5f,4.5f),"Leave building sight");
    game.render(renderer,960,544);
    const auto remembered=renderer.pixels();
    check(renderer.savePng("fog-remembered.png"),"Save remembered fog comparison");
    check(game.damageObjectForTesting(building,30),"Damage unseen building");
    game.render(renderer,960,544);
    check(renderer.pixels()==remembered,"Unseen building damage does not update remembered art");
    check(game.damageObjectForTesting(building,100000),"Destroy unseen building");
    game.update(0,{});
    game.render(renderer,960,544);
    check(renderer.pixels()==remembered,"Unseen building destruction and remains do not leak pixels");
    const int terrain=game.terrainAtForTesting(30,30);
    check(game.setTerrainForTesting(30,30,terrain==0?1:0),"Change unseen terrain");
    game.render(renderer,960,544);
    check(renderer.pixels()==remembered,"Unseen terrain changes preserve remembered terrain and minimap");
    check(game.moveObjectForTesting(scout,29.5f,30.5f),"Revisit remembered building");
    game.render(renderer,960,544);
    check(!game.rememberedForTesting(building) && renderer.pixels()!=remembered,"Revisit removes destroyed building memory");
    game.setInitiallyExploredForTesting(false);
    check(game.moveObjectForTesting(scout,4.5f,4.5f),"Unexplored fog fixture");
    game.render(renderer,960,544);
    check(renderer.savePng("fog-unexplored.png"),"Save unexplored fog comparison");
    check(game.moveObjectForTesting(scout,29.5f,30.5f),"Reveal normal-map edge fixture");
    game.render(renderer,960,544);
    check(renderer.savePng("fog-unexplored-edge.png"),"Save original black-edge comparison");
    swgb::Game sharing(assets);
    check(sharing.initSkirmish(0x5A17,&error),error.c_str());
    sharing.setLocalPlayerForTesting(3);sharing.setClassicHud(true);sharing.setInitiallyExploredForTesting(false);
    sharing.setDiplomacyForTesting(3,1,3);sharing.setDiplomacyForTesting(3,2,3);
    check(sharing.researchTechnology(3,61),"Shared memory render research");
    const auto allyBuilding=sharing.spawnObjectForTesting(1,70,2,30.5f,30.5f);
    check(allyBuilding!=0,"Shared memory render building");
    sharing.lookAt(30.5f,30.5f);sharing.render(renderer,960,544);
    const auto unknown=renderer.pixels();
    sharing.setDiplomacyForTesting(3,2,0);sharing.setDiplomacyForTesting(2,3,0);
    sharing.render(renderer,960,544);
    check(sharing.rememberedForTesting(allyBuilding) && renderer.pixels()!=unknown,"Shared building sight creates a memory");
    sharing.setDiplomacyForTesting(3,2,3);sharing.render(renderer,960,544);
    check(renderer.pixels()==unknown,"Alliance break hides shared-only memories from world and minimap");
    std::printf("PASS: fog render hides mobile/minimap activity and preserves remembered building/terrain state\n");
}

static void printSurvivors(const swgb::Game &game) {
    for(uint32_t id : game.activeObjectIdsForTesting()) {
        if(game.objectPlayer(id)<1 || game.objectHitPoints(id)<=0) continue;
        const auto p=game.objectPosition(id);
        std::printf("SURVIVOR id=%u player=%d unit=%d hp=%.0f pos=%.1f,%.1f visible=%d attack=%u\n",
            id,game.objectPlayer(id),game.objectUnitId(id),game.objectHitPoints(id),p[0],p[1],
            game.objectVisibleForTesting(id),game.attackTargetForTesting(id));
    }
}

// Script the player's normal build/train actions; leave the opponent AI running.
static void playerMatch(swgb::Game &game, swgb::Assets &assets, swgb::SoftRenderer &renderer,bool conquest=false) {
    std::string error;
    check(game.initSkirmish(0x5A17, &error,true,1,3,200,conquest), error.c_str());
    game.setKeyboardMouseControls(true);
    const auto enemyCenter=game.objectPosition(game.commandCenterId(2));
    auto pulse = [&](swgb::InputState input) { game.update(0.001f, input); };
    auto menu = [&](uint32_t id, size_t index, bool middleTab=false) {
        swgb::InputState input; input.menuBack = true; pulse(input);
        if (game.matchResult()>=0) return;
        check(game.selectObjectForTesting(id), "Player can select producer/worker");
        input = {}; input.cycleAttackMode = true; pulse(input);
        if (game.matchResult()>=0) return; // Victory closes the menu even during a UI pulse.
        check(game.actionMenuOpenForTesting(), "Player action menu opens");
        if(middleTab) {
            input={};input.pointerX=555;input.pointerY=140;input.selectPressed=true;pulse(input);
        }
        input = {}; input.pointerX = 214 + (index % 5)*52;
        input.pointerY = 190 + (index / 5)*52; input.selectPressed = true; pulse(input);
    };
    const auto buildings = game.buildingOptionIds(6, 2);
    const auto house = std::find(buildings.begin(), buildings.end(), 70);
    check(house != buildings.end(), "Worker can build habitation");
    const float carbon = game.resource(1, 1);
    menu(6, size_t(house - buildings.begin()));
    game.lookAt(12, 24);
    swgb::InputState place; place.pointerX=480; place.pointerY=272; place.cursorVisible=true;
    pulse(place); place.selectPressed=true; pulse(place);
    bool assigned=false;
    for(auto id:game.underConstructionObjectIds()) assigned |= game.constructionBuilderId(id)==6;
    check(game.resource(1,1) < carbon && assigned, "House placement charges carbon and assigns worker");
    bool gathered = false, recruited = false, houseFinished = false;
    std::vector<uint32_t> defenders{11,12,13,14};
    bool attackLaunched=false;
    // Unmodified technology prerequisites: processing centers unlock TL2, the
    // Trading Center and War Center unlock TL3, and the factory trains Pummels.
    struct Build { int type,x,y; };
    const Build infrastructure[]={{68,16,30},{562,21,30},{84,13,15},{103,23,14},{49,27,24},{70,17,11}};
    size_t nextBuild=0;
    uint32_t pendingInfrastructure=0, factory=0;
    int nextAge=1;
    for(auto id:defenders)
        check(game.garrisonForTesting(id,game.commandCenterId(1)),"Starting troopers can defend from Command Center");
    const auto options = game.productionOptionIds(4);
    check(!options.empty(), "Starting Troop Center has recruits");
    size_t troopIndex = options.size();
    for (size_t i=0;i<options.size();++i)
        if (assets.dat().civs[1].units[options[i]].cls == 52) { troopIndex=i; break; }
    check(troopIndex < options.size(), "Trooper is trainable at start");
    // IDs 7..10 are starting workers. Select the nearest starting food/carbon node.
    for (uint32_t worker=7;worker<=10;++worker) {
        uint32_t node=0; float nearest=1e9f;
        const auto position=game.objectPosition(worker);
        for (uint32_t id : game.activeObjectIdsForTesting()) {
            if (game.objectPlayer(id)!=0) continue;
            const int unitId=game.objectUnitId(id);
            const auto &unit=assets.dat().civs[0].units[unitId];
            if (unit.name.find(worker<9 ? "OBJ-VEGETABLE" : "OBJ-TIMBERA") != 0) continue;
            const auto p=game.objectPosition(id);
            float distance=(p[0]-position[0])*(p[0]-position[0])+(p[1]-position[1])*(p[1]-position[1]);
            if(distance<nearest) {nearest=distance;node=id;}
        }
        check(node && game.issueGatherForTesting(worker,node), "Player worker receives gather order");
    }
    constexpr size_t startingWorkers=5;
    uint32_t builder=6;
    bool recoveringEconomy=false;
    const auto gatherNearHome=[&](uint32_t worker,bool timber) {
        uint32_t node=0;
        float closest=std::numeric_limits<float>::max();
        const auto home=game.objectPosition(game.commandCenterId(1));
        for (auto id:game.activeObjectIdsForTesting()) {
            if (game.objectPlayer(id)!=0 || !game.objectVisibleForTesting(id) || game.objectResourceAmount(id)<=0.f) continue;
            const auto &unit=assets.dat().civs[0].units[game.objectUnitId(id)];
            if (unit.name.find(timber?"OBJ-TIMBER":"OBJ-VEGETABLE")!=0) continue;
            const auto position=game.objectPosition(id);
            const float dx=position[0]-home[0],dy=position[1]-home[1];
            const float distance=dx*dx+dy*dy;
            if (distance<closest) {closest=distance;node=id;}
        }
        return node && game.issueGatherForTesting(worker,node);
    };
    for(int frame=0;frame<30*(conquest?2700:1200) && game.matchResult()<0;++frame) {
        if(frame%90==0) {
            std::vector<uint32_t> workers;
            for (auto id:game.activeObjectIdsForTesting()) {
                if (game.objectPlayer(id)==1 && game.objectHitPoints(id)>0.f &&
                    assets.dat().civs[1].units[game.objectUnitId(id)].cls==58) workers.push_back(id);
            }
            recoveringEconomy |= workers.size()<startingWorkers;
            if (std::find(workers.begin(),workers.end(),builder)==workers.end())
                builder=workers.empty()?0:workers.front();
            const auto open=game.underConstructionObjectIds();
            const bool busy=std::any_of(open.begin(),open.end(),[&](uint32_t id){return builder && game.objectBuildingTarget(builder,id);});
            if (pendingInfrastructure) {
                if (!game.objectActive(pendingInfrastructure) || game.objectHitPoints(pendingInfrastructure)<=0) {
                    if (pendingInfrastructure==factory) factory=0;
                    pendingInfrastructure=0;
                } else if (std::find(open.begin(),open.end(),pendingInfrastructure)==open.end()) {
                    pendingInfrastructure=0;
                    ++nextBuild;
                } else if (!busy && builder && !game.attackTargetForTesting(builder) &&
                           game.pointMovementStatusForTesting(builder)<0) {
                    check(game.selectObjectForTesting(builder),"Player selects the builder to resume construction");
                    game.lookAtObject(pendingInfrastructure);
                    swgb::InputState order;
                    order.pointerX=480;order.pointerY=272;order.cursorVisible=true;order.commandPressed=true;
                    pulse(order);
                }
            }
            if (!pendingInfrastructure && !busy && nextBuild<std::size(infrastructure) && builder) {
                const auto plan=infrastructure[nextBuild];
                const bool military=plan.type==49;
                const auto options=game.buildingOptionIds(builder,military?10:2);
                const auto choice=std::find(options.begin(),options.end(),plan.type);
                if(choice!=options.end() && game.placementValidForTesting(1,plan.type,plan.x,plan.y)) {
                    menu(builder,size_t(choice-options.begin()),military);
                    game.lookAt(plan.x,plan.y);
                    swgb::InputState click;click.pointerX=480;click.pointerY=272;click.cursorVisible=true;
                    pulse(click);click.selectPressed=true;pulse(click);
                    for(auto id:game.underConstructionObjectIds()) if(game.objectBuildingTarget(builder,id) && game.objectUnitId(id)==plan.type) {
                        if (military) factory=id;
                        pendingInfrastructure=id;
                        break;
                    }
                }
            }
            const auto center=game.commandCenterId(1);
            if(nextAge<=2 && game.productionQueueSizeForTesting(center)==0 &&
               game.technologyRequirementsMetForTesting(1,nextAge)) {
                const auto technologies=game.researchOptionIds(center);
                const auto choice=std::find(technologies.begin(),technologies.end(),nextAge);
                if(choice!=technologies.end()) {
                    menu(center,size_t(choice-technologies.begin()),true);
                    if(game.productionQueueSizeForTesting(center)>0)++nextAge;
                    swgb::InputState back;back.menuBack=true;pulse(back);
                }
            }
            if (workers.size()<startingWorkers && !game.productionQueueSizeForTesting(center) && game.resource(1,0)>=50 &&
                game.populationUsedForTesting(1)<game.populationCapacityForTesting(1)) {
                const auto options=game.productionOptionIds(center);
                const auto worker=std::find_if(options.begin(),options.end(),[&](int unit) {
                    return assets.dat().civs[1].units[unit].cls==58;
                });
                if (worker!=options.end()) {
                    menu(center,size_t(worker-options.begin()));
                    swgb::InputState back;back.menuBack=true;pulse(back);
                }
            }
            if (recoveringEconomy) {
                const auto harvestingFood=[&](uint32_t worker) {
                    const uint32_t target=game.aiGatherTargetForTesting(worker);
                    return target && game.objectResourceAmount(target)>0.f &&
                        assets.dat().civs[0].units[game.objectUnitId(target)].name.find("OBJ-VEGETABLE")==0;
                };
                size_t foodWorkers=std::count_if(workers.begin(),workers.end(),harvestingFood);
                // Rebuild the food income needed to pay for Tech Level 3 after hiring replacements.
                const size_t desiredFoodWorkers=nextAge<=2?4:2;
                for (auto worker:workers) {
                    if ((worker==builder && pendingInfrastructure) || game.garrisonContainerForTesting(worker)>=0 ||
                        game.attackTargetForTesting(worker) || game.pointMovementStatusForTesting(worker)>=0 ||
                        game.objectResourceAmount(game.aiGatherTargetForTesting(worker))>0.f) continue;
                    if (foodWorkers<desiredFoodWorkers && gatherNearHome(worker,false)) ++foodWorkers;
                    else gatherNearHome(worker,true);
                }
            }
            if(factory && game.objectActive(factory) && game.productionQueueSizeForTesting(factory)<2) {
                const auto options=game.productionOptionIds(factory);
                const auto pummel=std::find(options.begin(),options.end(),713);
                if(pummel!=options.end()) {
                    menu(factory,size_t(pummel-options.begin()));
                    swgb::InputState back;back.menuBack=true;pulse(back);
                }
            }
            if(game.objectActive(4) && game.productionQueueSizeForTesting(4)<2 &&
               (!recruited || (factory && game.resource(1,1)>350)) &&
               game.populationUsedForTesting(1)<game.populationCapacityForTesting(1)) {
                const auto before=game.productionQueueSizeForTesting(4);
                menu(4,troopIndex);
                recruited |= game.productionQueueSizeForTesting(4)>before;
                swgb::InputState back;back.menuBack=true;pulse(back);
            }
            std::vector<swgb::MovingObjectInfo> mobile;
            const auto activeIds=game.activeObjectIdsForTesting();
            for(uint32_t id : activeIds) {
                if(game.objectPlayer(id)<1) continue;
                const int unitId=game.objectUnitId(id);
                if(assets.dat().civs[1].units[unitId].speed<=0) continue;
                const auto p=game.objectPosition(id);
                swgb::MovingObjectInfo info;
                info.spawnId=id;info.unitId=unitId;info.player=game.objectPlayer(id);info.x=p[0];info.y=p[1];
                mobile.push_back(info);
            }
            if(!attackLaunched && std::any_of(mobile.begin(),mobile.end(),[](const auto &u) {
                return u.player==1 && u.unitId==713;
            })) {
                for(auto id:defenders)game.ejectGarrisonedUnitForTesting(center,id);
                attackLaunched=true;
            }
            for(const auto &unit:mobile) {
                if(unit.player!=1) continue;
                const auto &data=assets.dat().civs[1].units[unit.unitId];
                if(data.cls==58) {gathered |= game.objectCarriedAmount(unit.spawnId)>0;continue;}
                if(!attackLaunched) {
                    if(std::find(defenders.begin(),defenders.end(),unit.spawnId)==defenders.end() &&
                       game.garrisonForTesting(unit.spawnId,game.commandCenterId(1))) defenders.push_back(unit.spawnId);
                    continue;
                }
                uint32_t target=game.commandCenterId(2);
                float nearest=100;
                for(const auto &enemy:mobile) {
                    if(data.trainLocationId==49)break; // Pummels focus the fortified Command Center.
                    if(enemy.player!=2 || !game.objectVisibleForTesting(enemy.spawnId) || !game.canAttackTargetForTesting(unit.spawnId,enemy.spawnId)) continue;
                    float distance=(unit.x-enemy.x)*(unit.x-enemy.x)+(unit.y-enemy.y)*(unit.y-enemy.y);
                    if(distance<nearest) {nearest=distance;target=enemy.spawnId;}
                }
                if(conquest && game.objectHitPoints(game.commandCenterId(2))<=0) {
                    target=0;nearest=1e9f;
                    for(uint32_t id : activeIds) {
                        if(game.objectHitPoints(id)<=0 || game.objectPlayer(id)!=2 || !game.objectVisibleForTesting(id) ||
                           !game.canAttackTargetForTesting(unit.spawnId,id)) continue;
                        const auto p=game.objectPosition(id);
                        const float distance=(unit.x-p[0])*(unit.x-p[0])+(unit.y-p[1])*(unit.y-p[1]);
                        if(distance<nearest) {nearest=distance;target=id;}
                    }
                }
                if(target && game.attackTargetForTesting(unit.spawnId)!=target)
                    game.issueAttackForTesting(unit.spawnId,target);
                else if(conquest && !target && frame%(30*30)==0) {
                    // Conquest includes roaming survivors outside the enemy base.
                    // Sweep the fixture's 64-tile map in separate lanes without reading hidden positions.
                    const int row=(frame/(30*30))%14;
                    const float x=4.f+8.f*float(unit.spawnId%8);
                    const float y=4.f+8.f*float(row<=7?row:14-row);
                    game.groupMoveForTesting({unit.spawnId},x,y);
                }
            }
        }
        game.update(1.f/30,{});
        houseFinished |= game.populationCapacityForTesting(1)>15;
        if(frame%1800==0) {
            std::printf("player test time=%.1f CC=%.0f/%.0f population=%.0f/%.0f food=%.0f carbon=%.0f\n",
                game.matchTime(),game.objectHitPoints(game.commandCenterId(1)),game.objectHitPoints(game.commandCenterId(2)),
                game.populationUsedForTesting(1),game.populationCapacityForTesting(1),game.resource(1,0),game.resource(1,1));
            std::fflush(stdout);
        }
    }
    game.clearSelectionForTesting();game.lookAt(enemyCenter[0],enemyCenter[1]);game.render(renderer,960,544);
    check(renderer.savePng(conquest?"player-conquest-result.png":"player-match-result.png"),"Save match result evidence");
    check(gathered && recruited,"Player gathers and recruits through normal costs and queues");
    check(houseFinished,"Player house finishes");
    check(game.technologyResearched(1,2) && attackLaunched,"Paid Tech Level 3 and a trained Pummel lead the assault");
    if(game.matchResult()!=1) printSurvivors(game);
    check(game.matchResult()==1,"Player wins through combat against active AI");
    std::printf("PASS: scripted player victory at %.1fs, no resource/unit/damage cheats\n",game.matchTime());
}

[[gnu::noinline]] static void originalAiMatches(swgb::Assets &assets,bool duel,uint32_t duelSeed,AiBudgetTrace *clock=nullptr) {
    bool allPassed=true;
    for(uint32_t run=1;run<=((duel || clock)?1u:4u);++run) {
        const uint32_t seed=(duel || clock)?duelSeed:run;
        swgb::Game game(assets);std::string error;
        if(clock) game.setAiBudgetClockForTesting([clock]{return clock->read();});
        game.setLogger([seed](const std::string &message) {
            if(message.find("AI fact not implemented:")==0 || message.find("AI action not implemented:")==0)
                std::printf("original AI seed=%u %s\n",seed,message.c_str());
        });
        check(game.initAridSkirmish(seed,&error,false,75,true),error.c_str());
        check(game.aiRuleCountForTesting(2)>0,"Normal Arid Conquest entry loads the packaged original personality");
        if(duel)check(game.loadAiScript(1,"RandomGame.per",{},&error),error.c_str());
        const int seconds=duel?36000:12000;
        for(int frame=0;frame<30*seconds && game.matchResult()<0;++frame) {
            game.update(1.f/30,{});
            if(frame%(30*600)==0) {
                std::printf("original AI seed=%u time=%.1f population=%.0f food=%.0f carbon=%.0f ore=%.0f nova=%.0f\n",
                    seed,game.matchTime(),game.populationUsedForTesting(2),game.resource(2,0),
                    game.resource(2,1),game.resource(2,2),game.resource(2,3));
                std::fflush(stdout);
            }
        }
        if(clock) clock->finish();
        const int result=game.matchResult();
        const bool passed=game.combatStats().attacksLanded>0 && (result==0 || (duel && result==1));
        if(!passed) printSurvivors(game);
        allPassed=allPassed && passed;
        std::printf("%s: original RandomGame Arid Conquest seed%u at %.3fs result%d attacks%u\n",
            passed?"PASS":"FAIL",seed,game.matchTime(),game.matchResult(),unsigned(game.combatStats().attacksLanded));
        std::fflush(stdout);
    }
    check(allPassed,"Every original-personality seed must win through normal combat");
}

// The original scenario lobby reserves slot 1 for the observing human.
[[gnu::noinline]] static void scenarioDuel(swgb::Assets &assets,const char *path,uint32_t seed,const char *clockPath,uint8_t lobbyMapId) {
    std::ifstream input(path,std::ios::binary);
    check(input.is_open(),"Could not open scenario");
    const std::vector<uint8_t> data{std::istreambuf_iterator<char>(input),{}};
    swgb::Scenario scenario;
    std::string error;
    if(!scenario.load(data,&error)) throw std::runtime_error(error);
    swgb::Game game(assets);
    if(!game.initScenario(scenario,&error,2,seed,lobbyMapId)) throw std::runtime_error(error);
    game.setInitiallyExploredForTesting(false); // Normal reveal in the Windows comparison lobby.
    check(scenario.players[0].human && !game.aiRuleCountForTesting(1) &&
          game.aiRuleCountForTesting(2) && game.aiRuleCountForTesting(3),
          "Expected a human observer and two computer players in slots 2 and 3");
    std::ifstream clock;
    uint32_t hostMs=1;
    if(clockPath) {
        clock.open(clockPath);
        check(clock.is_open(),"Could not open Windows clock trace");
        game.primeRecordedLocalClock(hostMs); // The trace supplies its first admitted world step.
    }
    uint32_t timeMs=0,nextReport=0;
    for(uint32_t frame=1;;++frame) {
        const bool clockEnded=clockPath && clock.peek()==std::char_traits<char>::eof();
        if(timeMs>=nextReport || game.matchResult()>=0 || clockEnded) {
            std::printf("scenario seed=%u time=%.3f population=%.0f/%.0f observer_result=%d attacks=%u centers=%d/%d workers=%d/%d food=%.1f/%.1f carbon=%.1f/%.1f tl2=%d/%d\n",
                seed,timeMs/1000.0,game.populationUsedForTesting(2),game.populationUsedForTesting(3),
                game.matchResult(),unsigned(game.combatStats().attacksLanded),
                game.aiObjectCountForTesting(2,"109",false),game.aiObjectCountForTesting(3,"109",false),
                game.aiObjectCountForTesting(2,"83",false),game.aiObjectCountForTesting(3,"83",false),
                game.resource(2,0),game.resource(3,0),game.resource(2,1),game.resource(3,1),
                int(game.technologyResearched(2,1)),int(game.technologyResearched(3,1)));
            std::fflush(stdout);
            nextReport+=60000;
        }
        if(game.matchResult()>=0) return;
        check(timeMs<36000000,"Scenario still running after 36000 simulated seconds");
        if(clockPath) {
            std::string line;
            check(bool(std::getline(clock,line)),"Windows clock trace ended before the native scenario result");
            if(!line.empty() && line.back()=='\r') line.pop_back();
            const std::string_view row(line);
            const auto comma=row.find(',');
            uint32_t endMs=0,stepMs=0;
            check(comma!=row.npos && parseUint32(row.substr(0,comma),endMs) &&
                  parseUint32(row.substr(comma+1),stepMs) && stepMs>=75 && stepMs<=150 &&
                  endMs==timeMs+stepMs,"Invalid or discontinuous normal-speed Windows clock trace");
            // Invert the normal-speed integer clock used by the desktop client.
            const uint32_t hostStep=(2*stepMs+2)/3;
            check(hostStep*3/2==stepMs,"Step cannot occur at normal Windows game speed");
            hostMs+=hostStep;
            game.updateLocal(hostMs,hostStep/1000.f,{});
            timeMs=endMs;
        } else {
            game.update(1.f/30,{});
            timeMs=(frame*1000+15)/30;
        }
    }
}

// Keep independent fixture batches out of one oversized sanitizer stack frame.
[[gnu::noinline]] static void aiAndMovementChecks(swgb::Assets &assets) {
    mobileDeathChecks(assets);
    scenarioImportChecks(assets);
    aiSourceChecks(assets);
    aiContextGameplayChecks(assets);
    playerMilitaryFactsGameplayChecks(assets);aiKnownCategoryChecks();playerBuildingFactGameplayChecks(assets);playerUnitFactGameplayChecks(assets);
    deliveryCorridorGameplayChecks(assets);
    aiConstructorMetadataChecks();rmsConstructorMetadataGameplayChecks(assets);exploreRevisitChecks();exploreRevisitGameplayChecks(assets);movementProgressGameplayChecks(assets);dynamicDetourGameplayChecks(assets);crowdedDepotDeliveryChecks(assets);crowdYieldGameplayChecks(assets);economyGameplayChecks(assets);unitLineGameplayChecks(assets);aiCounterIdentityChecks();aiCounterIdentityGameplayChecks(assets);aiPrefabPlacementGameplayChecks(assets);aiDropsitePlacementGameplayChecks(assets);aiWallGameplayChecks(assets);aiBuildPositionsGameplayChecks(assets);aiResourceGridGameplayChecks(assets);
    civilianExploreGameplayChecks(assets);
    scenarioAiChecks(assets);
    actorAiTimingChecks(assets);
    exploreActionChecks();exploreSearchChecks();tacticalExploreQueueChecks();exploreSpiralChecks();
    airShelterGameplayChecks(assets);
    airWindupChecks(assets);
    airAttackApproachChecks(assets);
    airDestroyedTargetChecks(assets);
    airProjectileGameplayChecks(assets);
    airTransportInterceptionChecks(assets);
    siegeProjectileChecks(assets);
    siegeWindupChecks(assets);
    trooperWindupChecks(assets);
    rangedVolleyBearingChecks(assets);
    mountedRangedApproachChecks(assets);
    trooperDistanceMaintenanceChecks(assets);
    trooperMinimumRangeChecks(assets);
    restoredTrooperPursuitCheck(assets);
    activeRangedSecondaryCheck(assets,8,1560,3);
    activeRangedSecondaryCheck(assets,1,550,2);
    activeRangedSecondaryCheck(assets,1,485,3,3.f);
    rangedFiringCycleCheck(assets,1,550,2.f);
    rangedFiringCycleCheck(assets,3,495,3.f);
    mountedReloadPursuitCheck(assets);
    strikeMechRetreatReloadCheck(assets);
    idleFootTimerOrderCheck(assets);
    for (bool human:{false,true}) for (int nearby:{0,3,4}) activeMobileTargetScanCheck(assets,human,nearby);
    computerFiringPursuitCheck(assets);
    for (int stance:{0,1}) {
        reachableRetreatThreatCheck(assets,stance);
        retreatReloadGraphicCheck(assets,stance);
        readyRetreatAttackCheck(assets,stance);
    }
    passiveRejectedRestoreCheck(assets);
    standGroundRestoreCheck(assets,2.f,false);
    standGroundRestoreCheck(assets,1.65f,true);
    retreatEventSequenceCheck(assets);
    trooperRetreatRetargetChecks(assets);
    trooperTargetTrackingChecks(assets);
    trooperOccupiedStructureSelectionChecks(assets);
    trooperArtilleryWarningChecks(assets);
    trooperShelterChecks(assets);
    shelteredArmyChecks(assets);
    militaryGameplayChecks(assets);groupDefaultTaskGameplayChecks(assets);automaticFormationChecks(assets);militaryAdmissionGameplayChecks(assets);militaryDifficultyGameplayChecks(assets);
    tacticalMovementChecks();tacticalMovementGameplayChecks(assets);
    explorationGameplayChecks(assets);
}

[[gnu::noinline]] static void rmsPipelineChecks(swgb::Assets &assets,swgb::SoftRenderer &renderer,const char *dataPath) {
    fogEdgeChecks(dataPath);
    rmsSpawnChecks(assets);
    rmsElevationImportChecks(assets);
    rmsCoordinateChecks(assets);
    ownedRmsSpawnChecks(assets,renderer);
    rmsWorkerSpawnChecks(assets);
    rmsScoutChecks(assets);
    rmsNearNovaChecks(assets);
    rmsHolocronChecks(assets.dat());
    rmsHolocronMapChecks(assets.dat());
    rmsForageChecks(assets.dat());
    rmsResourcePrefixChecks(assets);
    rmsHerdChecks(assets);
    rmsHuntChecks(assets);
    rmsPredatorChecks(assets);
    rmsExplicitTreeChecks(assets.dat());
    rmsGlobalPrefixChecks(assets);
    rmsBirdChecks(assets.dat());
    rmsGlobalPredatorChecks(assets.dat());
    rmsForestHuntChecks(assets.dat());
    checkRmsCliffMap(assets.dat());
    checkRmsCliffImport(assets);
    rmsPackagedForestChecks(assets,dataPath);
    rmsAridFreshChecks(assets);
    rmsPackagedStartupChecks(assets,dataPath);
    rmsGaiaFoundationChecks(assets,renderer,dataPath);
    rmsGeneralObjectChecks(assets);
    rmsTransportRenderChecks(dataPath);
    rmsHuntProfileChecks(assets,dataPath);
    rmsWaveChecks(assets.dat());
}

[[gnu::noinline]] static void rmsWorkerChecks(swgb::Assets &assets,swgb::SoftRenderer &renderer) {
    checkRmsForest21Owned(assets);
    checkRmsForest21Holocrons(assets.dat());
    checkRmsForest21WaterResources(assets.dat());
    checkRmsForest21Forage12(assets.dat());
    checkRmsForest21Forage12(assets.dat(),true);
    manyOwnedRmsMapChecks(assets.dat());
    ownedForestSpawnChecks(assets);
    overlappingRmsFoundationChecks(assets,renderer);
    forestWorkerSpawnChecks(assets);
    rmsWorkerTreeCollisionChecks(assets);
    stalagmiteWorkerSpawnChecks(assets);
    nearForestCommandCenterChecks(assets);
    rmsNearWorkerChecks(assets);
    nearStalagmiteCleanupChecks(assets);
    rmsClippedWorkerChecks(assets);
    manyOwnerWorkerChecks(assets);
    manyForestCleanupChecks(assets);
    manyForestWorkerChecks(assets);
    manyClippedWorkerChecks(assets);
    packagedWorkerChecks(assets);
    packagedWorkerBoundaryChecks(assets);
    rmsGroupedChecks(assets);
}

static void unitSoundChoiceChecks(swgb::Assets &assets) {
    swgb::Game game(assets);
    std::vector<uint8_t> bytes;
    const auto sample=[&](int sound,int civ,uint32_t checkpoint) {
        game.seedLegacyRandomForTesting(checkpoint);
        game.setAmbientRandomForTesting(12345);
        int resource=-1;
        std::string name,viewName;
        const bool played=assets.readSound(sound,civ,game.unitSoundChoice(),bytes,&resource,&name);
        int viewResource=-1;
        const auto *view=assets.soundBytes(sound,civ,game.unitSoundChoice(),&viewResource,&viewName);
        check(bool(view)==played && resource==viewResource && name==viewName &&
              (!view || (*view==bytes && view->data()!=bytes.data())),
              "Borrowed battle cues preserve silence, variant, name and independent caller storage");
        check(game.legacyRandomForTesting()==12345 && game.unitSoundChoice()==checkpoint,
              "Reading a sound leaves the simulation stream and world checkpoint unchanged");
        check(played==(resource>=0) && (!played || !bytes.empty()),"Read the selected sound resource");
        return resource;
    };
    // 544400 visits the ten equal entries of stock group 17 from last to first.
    check(sample(17,1,0)==6360 && sample(17,1,3604)==6360 &&
          sample(17,1,3605)==6359 && sample(17,1,32767)==6351,
          "Sound selection uses inclusive original weight boundaries");
    check(sample(402,3,16711)==5224 && sample(402,3,16712)==-1 && sample(402,2,16712)==6459,
          "A half-weight civilization variant leaves the upper part of its range silent");
    std::puts("PASS: original unit sound weights, civilization filtering and shared world checkpoint");
}

[[gnu::noinline]] static void gameplayIntegrationChecks(swgb::Assets &assets,swgb::SoftRenderer &renderer) {
    unitSoundChoiceChecks(assets);
    pointMoveChecks(assets);
    fogRendering(assets,renderer);
    memoryInspectionChecks(assets,renderer);
    powerGameplayChecks(assets);
    stealthGameplayChecks(assets,renderer);
    healingChecks(assets,renderer);
    garrisonAdmissionChecks(assets);
    nestedTransportChecks(assets);
    transportExitChecks(assets);
    conversionGameplayChecks(assets,renderer);
    classicScoreChecks(assets);
    tributeGameplayChecks(assets);
    technologyBrowserChecks(assets);
    conversionThreatChecks(assets);
    conversionRetaliationChecks(assets);
    trawlerWorkChecks(assets);
    workerHitChecks(assets);
    workerHelpChecks(assets);
    workerRaidFlightChecks(assets);
    conversionOwnershipGameplayChecks(assets);
    convertedWorkerVisualIdentityChecks(assets);
    combatModifierChecks(assets);
    unitCostChecks(assets);
    researchCostChecks(assets);
    automaticTechnologyChecks(assets);
    rubbleChecks(assets,renderer);
    aiFogChecks(assets);
    aiTimeChecks(assets);
    aiTimerChecks(assets);
    aiResearchChecks(assets);
    aiCommodityChecks(assets);
    aiControllerChecks(assets);aiBuildEscrowChecks(assets);aiBuildAdmissionGameplayChecks(assets);aiBuildQueueGameplayChecks(assets);dropsiteFactGameplayChecks(assets);
    aiResourceKnowledgeGameplayChecks(assets);
    additiveSelectionChecks(assets,renderer);
    civilizationChecks(assets,renderer);
    templeIncomeChecks(assets);
    conquestChecks(assets);
}

// Keep rows ordered by spawn ID and floats exact for cross-run diffs.
static void sampleObjects(const swgb::Game &game,uint32_t frame) {
    for(uint32_t id:game.activeObjectIdsForTesting()) {
        // Active entries without a spawn ID cannot be queried through findObject.
        if(!id) continue;
        check(game.objectRegisteredForTesting(id),"Active object missing from lookup table");
        const auto xy=game.physicalPositionForTesting(id);
        std::printf("object frame=%u id=%u owner=%d unit=%d x=%a y=%a hp=%a shield=%a "
                    "cargo=%a supply=%a gather=%u attack=%u refs=%d\n",
            frame,id,game.objectPlayer(id),game.objectUnitId(id),xy[0],xy[1],
            game.objectHitPoints(id),game.objectShieldPoints(id),game.objectCarriedAmount(id),
            game.objectResourceAmount(id),game.aiGatherTargetForTesting(id),
            game.attackTargetForTesting(id),game.objectTaskReferencesForTesting(id));
    }
}

// A worker can retarget during simulation without a queued AI command.
class FarmTrace {
    using Target=std::tuple<uint32_t,int,uint32_t>;
    std::map<uint32_t,Target> previous;
public:
    void sample(const swgb::Game &game,uint32_t frame) {
        std::map<uint32_t,Target> current;
        game.visitFarmTargetsForTesting([&](uint32_t worker,uint32_t farm,int phase,uint32_t depot) {
            current.emplace(worker,Target{farm,phase,depot});
        });
        for(const auto &[worker,target]:previous)
            if(!current.count(worker))
                std::printf("farm frame=%u worker=%u target=0 phase=-1 depot=0\n",frame,worker);
        for(const auto &[worker,target]:current) {
            const auto it=previous.find(worker);
            if(it==previous.end() || it->second!=target) {
                const auto &[farm,phase,depot]=target;
                std::printf("farm frame=%u worker=%u target=%u phase=%d depot=%u\n",
                            frame,worker,farm,phase,depot);
            }
        }
        previous.swap(current);
    }
};

// A bounded observation is a diagnostic sample, never a victory assertion.
static bool readHostSteps(const char *path,std::vector<uint32_t> &steps,uint32_t &seconds) {
    std::ifstream input(path);
    uint32_t total=0;
    std::string token;
    while(input>>token) {
        uint32_t dt=0;
        if(!parseUint32(token,dt) || dt<50 || dt>100) return false;
        total+=dt*3/2;
        if(total>12000000) return false;
        steps.push_back(dt);
    }
    seconds=(total+999)/1000;
    return input.eof() && !input.bad() && !steps.empty();
}

static void sampleAiClock(swgb::Assets &assets,uint32_t seed,uint32_t rate,uint32_t seconds,bool gather,bool objects,bool farms,bool localClock,bool worldTrace,bool buildTrace,
                          std::optional<uint32_t> sessionSeed,uint32_t phase,const std::vector<uint32_t> &steps) {
    FixedAiBudgetClock clock(rate,phase);
    uint32_t frame=0;
    swgb::Game game(assets);
    if(worldTrace) game.setRmsPrepassObserverForTesting([](uint32_t pass,uint32_t owner,uint32_t before,uint32_t objects,uint32_t after) {
        std::fprintf(stderr,"prepass pass=%u owner=%u before=%u objects=%u after=%u\n",
                     pass,owner,before,objects,after);
    });
    if(buildTrace) game.setAiBuildObserverForTesting([&](const swgb::Game::BuildTraceEvent &e) {
        std::fprintf(stderr,"build event=%s frame=%u player=%d sequence=%d prototype=%d phase=%d "
                     "stage=%d next_x=%d reads=%llu rng=%u worker=%u x=%.1f y=%.1f\n",
                     e.event,frame,e.player,e.sequence,e.prototype,e.phase,e.stage,e.nextX,
                     static_cast<unsigned long long>(clock.reads()),e.rng,e.worker,e.x,e.y);
    });
    if(gather) game.setAiGatherObserverForTesting([&](const char *event,uint32_t worker,uint32_t target) {
        std::printf("gather frame=%u event=%s worker=%u target=%u unit=%d refs=%d\n",
            frame,event,worker,target,game.objectUnitId(target),game.objectTaskReferencesForTesting(target));
    });
    game.setAiBudgetClockForTesting([&clock]{return clock.read();});
    std::string error;
    check(game.initAridSkirmish(seed,&error,false,75,true,1,1,sessionSeed),error.c_str());
    check(game.aiRuleCountForTesting(2)>0,"Expected an active AI");
    std::printf("sample seed=%u reads_per_ms=%u seconds=%u",seed,rate,seconds);
    if(sessionSeed) std::printf(" session_seed=%u",*sessionSeed);
    if(phase) std::printf(" clock_phase=%u",phase);
    if(farms) std::printf(" farm_trace=1");
    if(!steps.empty()) {
        std::printf(" host_steps=");
        for(size_t i=0;i<steps.size();++i) std::printf("%s%u",i?",":"",steps[i]);
    } else if(localClock) std::printf(" step_ms=75");
    std::putchar('\n');
    // Match the desktop clock's first admitted zero step, then advance
    // use recorded host intervals or the default 50 ms at normal speed.
    constexpr uint32_t hostStart=1000, hostStep=50, worldStep=75;
    const uint32_t framesPerMinute=localClock ? 60000/worldStep : 1800;
    const uint32_t end=!steps.empty() ? uint32_t(steps.size()) : localClock ? (1000*seconds+worldStep-1)/worldStep : 30*seconds;
    // Keep diagnostics separate from stdout so object and farm logs remain comparable.
    const auto traceWorld=[&](const char *stage) {
        const auto checkpoint=game.worldCheckpointForTesting();
        check(checkpoint.has_value(),"Missing world checkpoint");
        std::fprintf(stderr,"world stage=%s frame=%u next_owner=%u checkpoint=%u rng=%u reads=%llu\n",
            stage,frame,game.selectedActorOwnerForTesting(),*checkpoint,game.legacyRandomForTesting(),
            static_cast<unsigned long long>(clock.reads()));
    };
    if(worldTrace) traceWorld("init");
    if(localClock) {
        game.updateLocal(hostStart,0.f,{});
        if(worldTrace) traceWorld("zero");
    }
    uint32_t host=hostStart,elapsed=0,nextReport=60000;
    FarmTrace farmTrace;
    for(frame=1;frame<=end;++frame) {
        if(localClock) {
            const uint32_t dt=steps.empty()?hostStep:steps[frame-1];
            host+=dt;
            elapsed+=dt*3/2;
            game.updateLocal(host,dt/1000.f,{});
        } else game.update(1.f/30,{});
        if(worldTrace) traceWorld("step");
        if(farms) farmTrace.sample(game,frame);
        const bool report=localClock ? elapsed>=nextReport : frame%framesPerMinute==0;
        if(!report && frame!=end && game.matchResult()<0) continue;
        nextReport+=60000;
        if(objects) sampleObjects(game,frame);
        std::printf("frame=%u reads=%llu population=%.0f food=%.3f carbon=%.3f ore=%.3f nova=%.3f result=%d\n",
            frame,static_cast<unsigned long long>(clock.reads()),game.populationUsedForTesting(2),
            game.resource(2,0),game.resource(2,1),game.resource(2,2),game.resource(2,3),game.matchResult());
        std::fflush(stdout);
        if(game.matchResult()>=0) break;
    }
}

#include "mobile_roster_checks.h"
#include "stationary_roster_checks.h"
#include "transport_roster_checks.h"
#include "support_roster_checks.h"

int main(int argc, char **argv) {
    const bool sample=argc>=3 && std::string_view(argv[2])=="--ai-sample-clock";
    uint32_t sampleSeed=0,rate=0,seconds=0;
    bool gather=false,objects=false,farms=false,localClock=false,worldTrace=false,buildTrace=false;
    std::optional<uint32_t> sessionSeed,phase;
    const bool recorded=sample && argc>=6 && std::string_view(argv[5])=="--host-steps";
    std::vector<uint32_t> steps;
    if(recorded && (argc<7 || !readHostSteps(argv[6],steps,seconds))) {
        std::fprintf(stderr,"Expected a file of host intervals (50..100 ms, up to 12000 simulated seconds).\n");
        return 2;
    }
    for(int i=recorded?7:6;sample && i<argc;++i) {
        const std::string_view option(argv[i]);
        if(option=="--gather-orders" && !gather) gather=true;
        else if(option=="--world-trace" && !worldTrace) worldTrace=true;
        else if(option=="--build-trace" && !buildTrace) buildTrace=true;
        else if(option=="--farm-trace" && !farms) farms=true;
        else if(option=="--local-clock" && !localClock) localClock=true;
        else if(option=="--object-samples" && !objects) objects=true;
        else if(option=="--clock-phase" && !phase) {
            uint32_t value=0;
            if(++i>=argc || !parseUint32(argv[i],value)) {
                std::fprintf(stderr,"Expected a nonnegative clock phase in reads.\n");
                return 2;
            }
            phase=value;
        }
        else if(option=="--session-seed" && !sessionSeed) {
            uint32_t value=0;
            if(++i>=argc || !parseUint32(argv[i],value) || value==UINT32_MAX) {
                std::fprintf(stderr,"Expected a session seed between 0 and 4294967294.\n");
                return 2;
            }
            sessionSeed=value;
        }
        else {
            std::fprintf(stderr,"Unknown or repeated sampling option: %s\n",argv[i]);
            return 2;
        }
    }
    if(sample && (argc<6 || !parseUint32(argv[3],sampleSeed) ||
                  !parseUint32(argv[4],rate) || !rate || rate>4096 ||
                  (!recorded && !parseUint32(argv[5],seconds)) || !seconds || seconds>12000)) {
        std::fprintf(stderr,"Expected SEED READS_PER_MS (1..4096) (SECONDS (1..12000) | --host-steps FILE) [--gather-orders] [--farm-trace] [--build-trace] [--world-trace] [--local-clock] [--object-samples] [--session-seed N] [--clock-phase N].\n");
        return 2;
    }
    if(phase && *phase>=rate) {
        std::fprintf(stderr,"Clock phase must be less than READS_PER_MS.\n");
        return 2;
    }
    const bool originalAi=argc==3 && std::string(argv[2])=="--original-ai";
    const bool recordClock=argc==5 && std::string_view(argv[2])=="--ai-record-clock";
    const bool replayClock=argc==5 && std::string_view(argv[2])=="--ai-replay-clock";
    const bool traceClock=recordClock || replayClock;
    const bool duel=(argc==3 || argc==4) && std::string(argv[2])=="--ai-duel";
    uint32_t lobbyMapId=2; // Clone Campaigns initializes its lobby map field to 2.
    int replayArgs=argc;
    if(argc>=7 && std::string_view(argv[2])=="--scenario-duel" && std::string_view(argv[argc-2])=="--map-id") {
        if(!parseUint32(argv[argc-1],lobbyMapId) || lobbyMapId>255) {
            std::fprintf(stderr,"Expected a lobby map ID between 0 and 255.\n");
            return 2;
        }
        replayArgs-=2;
    }
    const bool scenarioReplay=(replayArgs==5 || replayArgs==6) && std::string_view(argv[2])=="--scenario-duel";
    uint32_t duelSeed=1;
    if((duel && argc==4) || scenarioReplay || traceClock) {
        if(!parseUint32(argv[scenarioReplay?4:3],duelSeed)) {
            std::fprintf(stderr,"Expected an unsigned 32-bit seed.\n");
            return 2;
        }
    }
    const bool supportRoster=argc==3 && std::string_view(argv[2])=="--support-roster";
    const bool transportRoster=argc==3 && std::string_view(argv[2])=="--transport-roster";
    const bool stationaryRoster=argc==3 && std::string_view(argv[2])=="--stationary-roster";
    const bool mobileRoster=argc==3 && std::string_view(argv[2])=="--mobile-roster";
    const bool allCivilizations=argc==3 && std::string(argv[2])=="--civilizations";
    const bool conquestMatch=argc==3 && std::string(argv[2])=="--conquest";
    const bool playerConquest=argc==3 && std::string(argv[2])=="--player-conquest";
    if (argc != 2 && !supportRoster && !transportRoster && !stationaryRoster && !mobileRoster && !allCivilizations && !conquestMatch && !playerConquest && !originalAi && !duel && !scenarioReplay && !traceClock && !sample) return 2;
    try {
        swgb::SoftRenderer renderer;
        swgb::Assets assets(&renderer); std::string error;
        check(assets.init(argv[1], &error), error.c_str());
        if(supportRoster) {
            supportRosterChecks(assets);
            conversionRosterChecks(assets);
            return 0;
        }
        if(transportRoster) {transportRosterChecks(assets);return 0;}
        if(stationaryRoster) {stationaryRosterChecks(assets);return 0;}
        if(mobileRoster) {mobileRosterChecks(assets);return 0;}
        if(sample) {sampleAiClock(assets,sampleSeed,rate,seconds,gather,objects,farms,localClock || recorded,worldTrace,buildTrace,sessionSeed,phase.value_or(0),steps);return 0;}
        if(scenarioReplay) {scenarioDuel(assets,argv[3],duelSeed,replayArgs==6?argv[5]:nullptr,uint8_t(lobbyMapId));return 0;}
        if(traceClock) {
            AiBudgetTrace clock(argv[4],duelSeed,recordClock);
            originalAiMatches(assets,false,duelSeed,&clock);
            return 0;
        }
        if(originalAi || duel) {originalAiMatches(assets,duel,duelSeed);return 0;}
        if(allCivilizations || conquestMatch) {civilizationMatches(assets,conquestMatch);return 0;}
        if(playerConquest) {swgb::Game game(assets);playerMatch(game,assets,renderer,true);return 0;}
        holocronPickupGameplayChecks(assets);
        monumentVictoryChecks(assets);
        tradeGameplayChecks(assets);
        fishingGameplayChecks(assets);
        foodProducerChecks(assets);
        fieldWorkChecks(assets);
        contestedFieldChecks(assets);
        capturedFieldChecks(assets);
        workerRoleChecks(assets);
        explosiveDroidChecks(assets);
        holocronDropGameplayChecks(assets,renderer);
        aiAndMovementChecks(assets);
        rmsPipelineChecks(assets,renderer,argv[1]);
        rmsWorkerChecks(assets,renderer);
        gameplayIntegrationChecks(assets,renderer);
        aiRaidShelterChecks(assets);
        workerProjectileWarningChecks(assets);
        swgb::Game game(assets);
        check(game.initSkirmish(0x5A17, &error), error.c_str());
        check(game.commandCenterId(1) && game.commandCenterId(2), "Both objectives must exist");
        game.setClassicHud(true);
        game.setKeyboardMouseControls(true);
        auto hudClick=[&](float x,float y) {
            swgb::InputState in; in.pointerX=in.boxStartX=x*1.2f; in.pointerY=in.boxStartY=340+y*1.2f;
            in.pointerPressed=true; in.pointerHeld=true; game.update(0,in);
            in.pointerPressed=false; in.pointerHeld=false; in.selectPressed=true; game.update(0,in);
        };
        using Shortcut=swgb::Game::HudShortcut;
        const auto shortcutClick=[&](Shortcut action) {
            swgb::InputState click;
            check(game.collectHudShortcut(action,click),"Resolve visible HUD shortcut");
            return click;
        };
        const auto center=game.commandCenterId(1);
        check(game.selectObjectForTesting(center),"HUD command center selection");
        const auto recruits=game.productionOptionIds(center);
        check(!recruits.empty(),"HUD recruit exists");
        const int slot=assets.dat().civs[1].units[recruits.front()].buttonId-1;
        check(slot>=0 && slot<12,"HUD recruit has a visible DAT slot");
        const float foodBefore=game.resource(1,0);
        swgb::InputState absent;
        check(!game.collectHudShortcut(Shortcut::DeleteUnit,absent),"Unit Delete cannot replace the alarm button");
        game.update(0,shortcutClick(Shortcut::TrainWorker));
        check(game.productionQueueSizeForTesting(center)==1 && game.resource(1,0)<foodBefore,"HUD trains through the paid production handler");
        hudClick(200,125);
        check(game.productionQueueSizeForTesting(center)==0 && game.resource(1,0)==foodBefore,"HUD queue click cancels and refunds");
        const auto &cancelLabel=assets.localizedString(19240);
        const auto &workerLabel=assets.localizedString(19054);
        check(cancelLabel.empty() || workerLabel.empty() ||
              game.statusMessageForTesting()==cancelLabel+" - "+workerLabel,
              "Queue cancellation identifies the refunded worker in the installed language");
        const int trainingSlot=assets.dat().techs[33].buttonId-1;
        const auto &novaName=assets.localizedString(4304);
        check(game.classicHudLabelForTesting(trainingSlot).find((novaName.empty()?"Nova":novaName)+": 50")!=std::string::npos,
              "Basic Training shows the localized nova charge before dispatch");
        const float novaBefore=game.resource(1,3);
        hudClick(20+(trainingSlot%4)*42,20+(trainingSlot/4)*42);
        check(game.productionQueueSizeForTesting(center)==1 && game.resource(1,3)==novaBefore-50,
              "The Basic Training button pays the original nova cost at dispatch");
        hudClick(200,125);
        check(game.productionQueueSizeForTesting(center)==0 && game.resource(1,3)==novaBefore,
              "Canceling Basic Training returns its nova payment");
        const auto &trainingLabel=assets.localizedString(assets.dat().techs[33].languageDllName);
        check(cancelLabel.empty() || trainingLabel.empty() ||
              game.statusMessageForTesting()==cancelLabel+" - "+trainingLabel,
              "Queue cancellation identifies the refunded technology in the installed language");
        hudClick(440,155);
        check(game.objectSelected(center),"Empty HUD does not select world behind it");
        hudClick(770,45); check(game.takeHudMenuRequest() && !game.takeHudMenuRequest(),"HUD menu request consumed once");
        check(game.selectObjectForTesting(6),"HUD worker selection");
        check(game.classicHudIconForTesting(14)==-1,"Basic worker commands hide Delete");
        hudClick(104,146);
        check(game.selectedObjectIds()==std::vector<uint32_t>({6}) && game.objectHitPoints(6)>0,
              "Clicking the empty worker cell leaves the worker alive");
        check(shortcutClick(Shortcut::DeleteUnit).hudShortcutClick,"Worker Delete remains keyboard accessible");
        enableAdvancedCommands(game);
        check(game.classicHudIconForTesting(14)==59,"Advanced worker commands show Delete");
        hudClick(664,51);
        check(!game.advancedMapEnabled() && game.classicHudIconForTesting(14)<0,"Basic worker commands hide Delete again");
        check(game.classicHudIconForTesting(0)==30 && game.classicHudIconForTesting(1)==31 && game.classicHudIconForTesting(2)==29 && game.classicHudIconForTesting(7)==28,"Original worker category and repair icons");
        hudClick(20,20); check(game.classicHudSubmenuOpen(),"HUD economic building submenu opens");
        check(game.classicHudIconForTesting(13)==32 && game.classicHudIconForTesting(14)==0 && game.classicHudIconForTesting(15)==-1,"Original next-category/cancel slots and unused final cell");
        swgb::InputState back; back.menuBack=true; game.update(0,back);
        check(!game.classicHudSubmenuOpen(),"Escape closes HUD submenu");
        check(game.selectObjectsForTesting({6,7}),"HUD group selection");
        hudClick(235,95);
        check(game.selectedObjectIds()==std::vector<uint32_t>({7}),"HUD portrait selects one member");
        check(game.selectObjectForTesting(6),"HUD building placement worker");
        hudClick(20,20);
        const int houseSlot=assets.dat().civs[1].units[70].buttonId-1;
        check(houseSlot>=0 && houseSlot<12,"House has an available HUD slot");
        const float carbonBefore=game.resource(1,1);
        const auto foundationsBefore=game.underConstructionObjectIds();
        hudClick(20+(houseSlot%4)*42,20+(houseSlot/4)*42);
        hudClick(440,155);
        check(game.underConstructionObjectIds()==foundationsBefore && game.resource(1,1)==carbonBefore,"HUD does not place buildings beneath itself");
        game.lookAt(12,24);
        swgb::InputState place; place.pointerX=480; place.pointerY=170; place.cursorVisible=true;
        game.update(0,place); place.selectPressed=true; game.update(0,place);
        bool assignedBuilder=false;
        for(auto id:game.underConstructionObjectIds()) assignedBuilder |= game.constructionBuilderId(id)==6;
        check(assignedBuilder && game.resource(1,1)<carbonBefore,"HUD house action reaches paid world placement");
        check(game.initSkirmish(0x5A17,&error),error.c_str());
        check(game.selectObjectForTesting(11),"Basic military selection");
        for(int slot:{0,1,2,4,5,6,7,14})check(game.classicHudIconForTesting(slot)<0,"Basic military grid hides advanced controls");
        check(game.classicHudIconForTesting(12)==1,"Basic military grid retains Garrison");
        check(shortcutClick(Shortcut::Patrol).hudShortcutClick,"Basic mode retains Patrol shortcut");
        check(game.selectObjectsForTesting({11,12,13,14}),"HUD military formation group");
        for(int slot:{8,9,10,11,14})check(game.classicHudIconForTesting(slot)<0,"Basic group hides formations and Delete");
        const int initialFormation=game.formationForTesting();
        hudClick(67,105);
        check(game.formationForTesting()==initialFormation,"Blank formation cell ignores clicks");
        check(shortcutClick(Shortcut::BoxFormation).hudShortcutClick,"Basic group retains formation shortcut");
        enableAdvancedCommands(game);
        check(game.classicHudIconForTesting(0)==6 && game.classicHudIconForTesting(1)==7 && game.classicHudIconForTesting(2)==8 && game.classicHudIconForTesting(3)==3,"Original order slots: patrol, guard, follow, stop");
        check(game.classicHudIconForTesting(12)==1 && game.classicHudIconForTesting(14)==59,"Original garrison and delete slots");
        check(assets.localizedString(40068).empty() || game.classicHudLabelForTesting(12)==assets.localizedString(40068),
              "Garrison control uses the installed language");
        const int activeFormation[]={65,66,68,67};
        for(int i=0;i<4;++i) {
            hudClick(26+i*41,105);
            check(game.formationForTesting()==i && game.classicHudIconForTesting(8+i)==activeFormation[i],"Formation click changes the shared formation and original active icon");
        }
        check(game.garrisonForTesting(11,center) && game.garrisonForTesting(12,center),"Garrison HUD fixture");
        for(int i=0;i<1800 && game.garrisonedCount(center)<2;++i) game.update(1.f/30,{});
        check(game.garrisonedCount(center)==2,"Troopers physically enter the garrison");
        check(game.selectObjectForTesting(center),"Inspect occupied command center");
        check(game.classicHudIconForTesting(12)==2,"Original eject-all slot and asset");
        check(assets.localizedString(40014).empty() || game.classicHudLabelForTesting(12)==assets.localizedString(40014),
              "Garrison control uses the installed language");
        check(game.selectObjectsForTesting({center,4}),"Mixed selection garrison input fixture");
        hudClick(333,62);
        check(game.garrisonedCount(center)==2,"Invisible garrison portraits cannot eject during multi-selection");
        game.selectObjectForTesting(center);

        swgb::InputState releaseOnly; releaseOnly.pointerX=333*1.2f; releaseOnly.pointerY=340+62*1.2f; releaseOnly.selectPressed=true;
        game.update(0,releaseOnly);
        check(game.garrisonedCount(center)==2,"Garrison release without a press cannot eject");
        swgb::InputState dragOut=releaseOnly; dragOut.selectPressed=false; dragOut.pointerPressed=true; dragOut.pointerHeld=true;
        dragOut.boxStartX=dragOut.pointerX; dragOut.boxStartY=dragOut.pointerY; game.update(0,dragOut);
        dragOut.pointerPressed=false; dragOut.pointerHeld=false; dragOut.selectPressed=true; dragOut.pointerX=440*1.2f; game.update(0,dragOut);
        check(game.garrisonedCount(center)==2,"Garrison drag-out cancels the press");
        swgb::InputState pausedEject; pausedEject.pointerX=333*1.2f; pausedEject.pointerY=340+62*1.2f; pausedEject.selectPressed=true;
        pausedEject.boxStartX=pausedEject.pointerX; pausedEject.boxStartY=pausedEject.pointerY;
        pausedEject.pointerPressed=true; pausedEject.pointerHeld=true; pausedEject.selectPressed=false; game.updatePaused(.1f,pausedEject);
        pausedEject.pointerPressed=false; pausedEject.pointerHeld=false; pausedEject.selectPressed=true; game.updatePaused(.1f,pausedEject);
        pausedEject.pointerX=26*1.2f; pausedEject.pointerY=340+146*1.2f;
        game.updatePaused(.1f,pausedEject);
        check(game.garrisonedCount(center)==2,"Pause blocks individual and all-passenger ejection");
        hudClick(333,62);
        check(game.garrisonedCount(center)==1 && game.objectSelected(center),"Garrison portrait ejects one unit and preserves container selection");
        const auto &ejectLabel=assets.localizedString(19278);
        check(ejectLabel.empty() || (game.statusMessageForTesting().find(ejectLabel+" - ")==0 &&
              game.statusMessageForTesting().size()>ejectLabel.size()+3),"Portrait ejection names the unit in the installed language");
        hudClick(26,146);
        check(game.garrisonedCount(center)==0 && game.classicHudIconForTesting(12)==-1,"Eject-all empties garrison and disappears");
        check(assets.localizedString(40014).empty() ||
              game.statusMessageForTesting()==assets.localizedString(40014)+" (1)","Eject-all feedback uses the command label and count");
        check(game.initSkirmish(0x5A17,&error),error.c_str());
        game.selectObjectForTesting(center);
        check(game.setGatherPointForTesting(center,20,20),"Rally fixture");
        hudClick(67,146);
        check(game.gatherPointCursorActiveForTesting() && game.classicHudIconForTesting(0)==46 && game.classicHudIconForTesting(14)==0,"Original rally targeting remove/cancel grid");
        hudClick(108,146);
        check(!game.gatherPointCursorActiveForTesting() && game.gatherPointActiveForTesting(center),"Cancel targeting preserves existing rally");
        hudClick(67,146); hudClick(26,23);
        check(!game.gatherPointCursorActiveForTesting() && !game.gatherPointActiveForTesting(center),"Remove rally clears destination and targeting mode");
        check(assets.localizedString(4149).empty() || game.statusMessageForTesting()==assets.localizedString(4149),
              "Clearing a rally point uses the local command label");
        hudClick(26,23);
        check(game.productionQueueSizeForTesting(center)==1,"Paused inspection production fixture");
        const float pausedTime=game.matchTime(),pausedQueue=game.productionRemainingForTesting(center);
        const auto pausedWorker=game.objectPosition(6);
        const auto pausedCount=game.activeObjectCount();
        const float pausedFood=game.resource(1,0);
        const auto cameraBefore=game.cameraForTesting();
        swgb::InputState inspect; inspect.scrollX=1;
        for(int i=0;i<100;++i) game.updatePaused(.05f,inspect);
        check(game.cameraForTesting()!=cameraBefore,"Paused arrow keys move the camera");
        auto pausedClick=[&](float x,float y,bool right=false) {
            swgb::InputState in; in.pointerX=x*1.2f; in.pointerY=340+y*1.2f;
            in.selectPressed=!right; in.commandPressed=right; game.updatePaused(.05f,in);
        };
        pausedClick(26,23); pausedClick(200,135);
        check(game.productionQueueSizeForTesting(center)==1 && game.productionRemainingForTesting(center)==pausedQueue && game.resource(1,0)==pausedFood,"Pause blocks training and queue refunds without changing production time");
        const auto beforeMap=game.cameraForTesting(); pausedClick(586,98);
        check(game.cameraForTesting()!=beforeMap,"Paused minimap moves the camera");
        game.lookAt(pausedWorker[0],pausedWorker[1]); game.clearSelectionForTesting();
        inspect={}; inspect.pointerX=480; inspect.pointerY=158; inspect.selectPressed=true;
        game.updatePaused(.05f,inspect);
        check(game.objectSelected(6),"World unit can be inspected while paused");
        const auto ordersBefore=game.movingObjects();
        pausedClick(610,105,true);
        inspect={}; inspect.pointerX=700; inspect.pointerY=250; inspect.commandPressed=true;
        game.updatePaused(.05f,inspect);
        const auto ordersAfter=game.movingObjects();
        check(ordersAfter.size()==ordersBefore.size(),"Paused right clicks create no movement orders");
        for(size_t i=0;i<ordersBefore.size();++i) check(ordersBefore[i].spawnId==ordersAfter[i].spawnId && ordersBefore[i].targetX==ordersAfter[i].targetX && ordersBefore[i].targetY==ordersAfter[i].targetY,"Paused map/world clicks preserve existing destinations");
        check(game.matchTime()==pausedTime && game.objectPosition(6)==pausedWorker && game.activeObjectCount()==pausedCount,"Pause freezes simulation, objects and activities");
        game.update(.1f,{}); check(game.matchTime()>pausedTime,"Simulation resumes normally");
        {
            check(game.initSkirmish(0x5A17,&error),error.c_str());
            const auto worker=game.objectPosition(6);
            game.lookAt(worker[0],worker[1]);
            game.clearSelectionForTesting();
            swgb::InputState click;
            click.oneButtonMouse=click.selectPressed=true;
            click.pointerX=480;click.pointerY=158;
            game.update(.075f,click);
            check(game.objectSelected(6),"One-button first click selects a worker");
            click.pointerX=720;click.pointerY=105;
            game.updatePaused(.075f,click);
            check(game.objectPosition(6)==worker,"Paused one-button inspection cannot move a worker");
            check(game.selectObjectForTesting(6),"Reselect one-button worker");
            game.update(.075f,click);
            for(int i=0;i<12;++i)game.update(.075f,{});
            check(game.objectSelected(6) && game.objectPosition(6)!=worker,
                  "One-button ground click orders movement without clearing the selection");
        }
        {
            check(game.initSkirmish(0x5A17,&error),error.c_str());
            check(game.selectObjectForTesting(center),"Select the Command Center for rally targeting");
            swgb::InputState key;
            check(!game.collectHudShortcut(swgb::Game::HudShortcut::Stop,key) &&
                  game.collectHudShortcut(swgb::Game::HudShortcut::Rally,key),"Offer only the building's visible commands");
            game.updatePaused(0,key);
            check(!game.hudTargeting(),"Paused rally shortcut cannot start targeting");
            game.update(0,key);
            check(game.hudTargeting(),"Rally shortcut starts targeting");
            check(game.initSkirmish(0x5A17,&error) && !game.hudTargeting(),
                  "A new skirmish must not inherit a rally cursor for the reused center ID");
            check(game.selectObjectForTesting(center),"Reselect the new center");
            game.update(0,key);
            check(game.hudTargeting(),"Reopen rally targeting before scenario import");
            swgb::Scenario scene;
            scene.map.width=scene.map.height=40;
            scene.map.tiles.resize(1600);
            scene.playerSlotCount=scene.enabledPlayerCount=2;
            for(int i=0;i<2;++i) {
                scene.players[i].active=scene.players[i].human=true;
                scene.civilizations[i]=scene.players[i].civilization=i+1;
            }
            check(game.initScenario(scene,&error) && !game.hudTargeting(),
                  "Scenario imports must not inherit targeting from a skirmish");
        }
        for(bool primary:{false,true}) for(bool enabled:{false,true}) {
            check(game.initSkirmish(0x5A17,&error),error.c_str());
            const auto home=game.objectPosition(center);
            game.lookAt(home[0],home[1]);
            check(game.selectObjectsForTesting({6,11}),"Worker and trooper shelter selection");
            swgb::InputState order;
            order.commandPressed=!primary;
            order.selectPressed=order.oneButtonMouse=primary;
            order.buildingGarrison=enabled;
            order.pointerX=480;order.pointerY=160;
            game.updatePaused(.05f,order);
            for(int i=0;i<5;++i) game.update(.075f,{});
            check(!game.garrisonedCount(center),"Paused shelter clicks must not queue");
            if(primary) check(game.selectObjectsForTesting({6,11}),"Reselect after paused inspection");
            game.update(.075f,order);
            game.selectObjectForTesting(center);
            for(int i=0;i<320 && game.garrisonedCount(center)<2;++i)game.update(.075f,{});
            check(game.garrisonedCount(center)==(enabled?2:0),
                  "Building right-click shelters the selected worker and trooper only when enabled");
        }
        check(game.initSkirmish(0x5A17,&error),error.c_str());
        std::vector<int> alarmSounds;
        game.setInterfaceSoundPlayer([&](int id) {alarmSounds.push_back(id);});
        uint32_t resourceNode=0;
        for(uint32_t id=1;id<256;++id) if(game.objectActive(id) && game.objectPlayer(id)==0) {
            const auto &u=assets.dat().civs[0].units[game.objectUnitId(id)];
            if(u.name.find("OBJ-TIMBERA")==0) {resourceNode=id;break;}
        }
        check(resourceNode && game.issueGatherForTesting(6,resourceNode),"Alarm gatherer fixture");
        const auto foundation=game.spawnFoundationForTesting(1,70,1,30,16,{7});
        check(foundation && game.objectBuildingTarget(7,foundation),"Alarm builder fixture");
        check(game.damageObjectForTesting(4,300) && game.issueRepairForTesting(8,4),"Alarm repairer fixture");
        game.selectObjectForTesting(center);
        check(game.classicHudIconForTesting(14)==49,"Original inactive alarm icon and slot");
        game.update(0,shortcutClick(Shortcut::Alarm));
        check(game.alarmActiveForTesting(center) && game.classicHudIconForTesting(14)==61,"Alarm becomes active with original icon");
        check(game.garrisonForTesting(6,center),"Redirect incoming sheltered worker without replacing saved job");
        hudClick(108,146);
        check(!game.alarmActiveForTesting(center) && game.objectGatheringTarget(6,resourceNode) && game.objectBuildingTarget(7,foundation) && game.repairTargetForTesting(8)==4,"Alarm cancellation before boarding restores gather/build/repair orders");
        hudClick(108,146);
        for(int i=0;i<1800 && game.garrisonedCount(center)<5;++i) game.update(1.f/30,{});
        check(game.garrisonedCount(center)==5,"Alarm shelters all five nearby workers");
        check(game.classicHudIconForTesting(11)==64,"Original return-to-work slot and icon");
        const auto pausedReturn=shortcutClick(Shortcut::ReturnToWork);
        game.updatePaused(.1f,pausedReturn);
        check(game.garrisonedCount(center)==5,"Pause rejects return-to-work");
        const auto shelterPosition=game.objectPosition(center);
        check(game.moveObjectForTesting(center,-20,-20),"Move fixture shelter beyond all available map tiles");
        hudClick(149,105);
        check(game.garrisonedCount(center)==5,"Blocked shelter exits retain workers and saved jobs");
        check(game.moveObjectForTesting(center,shelterPosition[0],shelterPosition[1]),"Restore reachable shelter");
        hudClick(149,105);
        check(game.garrisonedCount(center)==0 && game.objectGatheringTarget(6,resourceNode) && game.objectBuildingTarget(7,foundation) && game.repairTargetForTesting(8)==4,"Return-to-work restores gather/build/repair after ejection");
        check(game.classicHudIconForTesting(11)!=64,"Empty building removes return-to-work control");
        check(game.alarmActiveForTesting(center),"Return-to-work leaves alarm on as in original");
        hudClick(108,146);
        check(game.garrisonForTesting(6,center),"Manual worker garrison remembers work too");
        for(int i=0;i<1200 && game.garrisonContainerForTesting(6)<0;++i) game.update(1.f/30,{});
        check(game.garrisonContainerForTesting(6)==int32_t(center),"Manual worker enters shelter");
        game.setObjectResourceForTesting(resourceNode,0);
        hudClick(149,105);
        check(game.garrisonContainerForTesting(6)<0 && !game.objectGatheringTarget(6,resourceNode),"Exhausted job target falls back safely on return");
        check(game.initSkirmish(0x5A17,&error),error.c_str());
        check(game.moveObjectForTesting(center,30,30) && game.setGatherPointForTesting(center,30,25),
              "Set the shelter rally opposite the workers' saved jobs");
        for(int y=26;y<=34;++y) for(int x=26;x<=34;++x) game.setTerrainForTesting(x,y,0);
        const auto shelter=game.objectPosition(center);
        game.lookAt(shelter[0],shelter[1]);
        game.selectObjectForTesting(center);
        for(uint32_t worker:{6u,7u}) {
            check(game.moveObjectForTesting(worker,30,34) && game.garrisonForTesting(worker,center),
                  "Return order fixture accepts worker from the same side");
            for(int i=0;i<1200 && game.garrisonContainerForTesting(worker)<0;++i) game.update(1.f/30,{});
            check(game.garrisonContainerForTesting(worker)==int32_t(center),"Return order fixture boards each worker separately");
        }
        bool lastBoardedLeftFirst=false;
        std::array<float,2> firstExit{};
        game.setUnitSoundPlayer([&](int sound,int) {
            if(sound==assets.dat().ungarrisonSound && game.garrisonedCount(center)==1) {
                lastBoardedLeftFirst=game.garrisonContainerForTesting(7)<0 && game.garrisonContainerForTesting(6)==int32_t(center);
                firstExit=game.objectPosition(7);
            }
        });
        hudClick(149,105);
        game.setUnitSoundPlayer({});
        check(lastBoardedLeftFirst && game.garrisonedCount(center)==0,"Return to work releases the last boarded worker first");
        check(firstExit==std::array<float,2>{30.f,32.5f},
              "Return to work uses the saved destination side of the shelter even with an opposite rally");
        check(game.issueGatherForTesting(6,resourceNode) && game.garrisonForTesting(6,center),
              "Manual shelter saves gather order for bell recall");
        for(int i=0;i<1200 && game.garrisonContainerForTesting(6)<0;++i) game.update(1.f/30,{});
        check(game.garrisonContainerForTesting(6)==int32_t(center),"Manual worker has boarded before bell rings");
        hudClick(108,146);
        hudClick(108,146);
        check(game.garrisonContainerForTesting(6)<0 && game.objectGatheringTarget(6,resourceNode),
              "Recalling the bell returns manually sheltered workers to their jobs");
        check(game.initSkirmish(0x5A17,&error),error.c_str());
        check(game.issueGatherForTesting(6,resourceNode),"Capacity fixture gatherer");
        const auto centerPosition=game.objectPosition(center);
        std::vector<uint32_t> shelteredTroops;
        for(int i=0;i<15;++i) {
            const auto troop=game.spawnObjectForTesting(1,game.objectUnitId(11),1,centerPosition[0]+3,centerPosition[1]+3);
            shelteredTroops.push_back(troop);
            check(game.garrisonForTesting(troop,center),"Send one trooper for each shelter space");
        }
        std::vector<uint32_t> admitted;
        game.setUnitSoundPlayer([&](int sound,int) {
            if (sound!=assets.dat().garrisonSound) return;
            for (auto id:shelteredTroops) if (game.garrisonContainerForTesting(id)==int32_t(center) &&
                std::find(admitted.begin(),admitted.end(),id)==admitted.end()) admitted.push_back(id);
        });
        for(int i=0;i<2400 && game.garrisonedCount(center)<15;++i) game.update(1.f/30,{});
        game.setUnitSoundPlayer({});
        check(game.garrisonedCount(center)==15 && admitted.size()==15,"Observe every actual arrival in the full original garrison layout");
        game.selectObjectForTesting(center); hudClick(108,146);
        check(game.objectGatheringTarget(6,resourceNode),"Full shelter does not discard worker job");
        hudClick(404,144);
        check(game.garrisonContainerForTesting(admitted.front())<0 && game.garrisonedCount(center)==14,"Compressed three-row grid maps oldest roster entry to bottom-right");
        hudClick(310,62);
        check(game.garrisonContainerForTesting(admitted[13])<0 && game.garrisonedCount(center)==13,"Overlapping portrait click selects last-painted top-left entry");
        hudClick(26,23);
        check(game.productionQueueSizeForTesting(center)==1,"Busy garrison layout fixture");
        hudClick(280,62);
        check(game.garrisonContainerForTesting(admitted[12])<0 && game.garrisonedCount(center)==12 && game.productionQueueSizeForTesting(center)==1,"Busy single-row portraits preserve production queue while ejecting correct member");

        check(game.initSkirmish(0x5A17,&error),error.c_str());
        check(game.moveObjectForTesting(6,61,2) && game.issueGatherForTesting(6,resourceNode),"Distant worker fixture");
        game.selectObjectForTesting(center); hudClick(108,146);
        check(game.objectGatheringTarget(6,resourceNode),"Alarm excludes workers outside original search area");
        check(std::find(alarmSounds.begin(),alarmSounds.end(),50357)!=alarmSounds.end() && std::find(alarmSounds.begin(),alarmSounds.end(),50358)!=alarmSounds.end(),"Original bell and recall audio resources dispatched");
        game.setInterfaceSoundPlayer({});
        game.lookAt(20.5f,20.5f);
        check(game.worldSoundMixForTesting(20.5f,20.5f)==std::array<int,2>{0,0},"Centered original spatial mix");
        check(game.worldSoundMixForTesting(28.5f,12.5f)==std::array<int,2>{1000,-3600} && game.worldSoundMixForTesting(12.5f,28.5f)==std::array<int,2>{-1000,-3600},"Original pan clamp and outside-width attenuation");
        const auto verticalMix=game.worldSoundMixForTesting(28.5f,28.5f);
        check(verticalMix[0]==0 && std::abs(verticalMix[1]+1950)<=3,"Original vertical curve includes fractional-position offset");
        check(game.initSkirmish(0x5A17,&error),error.c_str());
        const auto nearCenter=game.objectPosition(center);
        const auto turret=game.spawnObjectForTesting(1,79,1,nearCenter[0]+5,nearCenter[1]-5);
        check(turret!=0,"Spatial alarm second-shelter fixture");
        std::vector<std::array<int,3>> positioned;
        game.setSpatialInterfaceSoundPlayer([&](int id,int pan,int volume) {positioned.push_back({id,pan,volume});});
        game.lookAt(nearCenter[0],nearCenter[1]); game.selectObjectForTesting(center); hudClick(108,146);
        check(positioned.size()==2 && positioned[0][0]==50357 && positioned[0][1]==0 && positioned[1][1]>0,"Alarm emits original spatial event for each audible shelter");
        positioned.clear(); game.lookAt(60,60); hudClick(108,146);
        check(positioned.empty(),"Distant alarm uses original minus30dB cutoff");
        check(game.initSkirmish(0x5A17,&error) && game.moveObjectForTesting(center,30,30),"Initialize alarm boundary fixture");
        const auto inside=game.spawnObjectForTesting(1,79,1,30,4.75f);
        const auto outside=game.spawnObjectForTesting(1,79,1,30,55.25f);
        game.selectObjectForTesting(center); hudClick(108,146);
        check(inside && outside && game.alarmActiveForTesting(inside) && !game.alarmActiveForTesting(outside),
              "Alarm truncates original coordinates at the two opposite 25-tile edges");
        game.setSpatialInterfaceSoundPlayer({});

        swgb::Scenario sightScenario;
        sightScenario.map.width=sightScenario.map.height=64;
        sightScenario.map.tiles.resize(64*64);
        sightScenario.nextUnitId=1;sightScenario.playerSlotCount=3;sightScenario.civilizations.fill(1);
        for(int player=0;player<3;++player) {
            auto &slot=sightScenario.players[size_t(player)];
            slot.active=true;slot.human=true;slot.civilization=1;
            slot.diplomacy.fill(3);slot.diplomacy[size_t(player+1)]=0;
        }
        {
            swgb::Game sight(assets);
            check(sight.initScenario(sightScenario,&error),error.c_str());
            sight.setLocalPlayerForTesting(3);
            check(!sight.worldSoundVisibleForTesting(20.5f,20.5f),"Enemy ownership does not grant audio sight");
            const auto scout=sight.spawnObjectForTesting(1,83,3,20.5f,20.5f);
            check(scout!=0 && sight.worldSoundVisibleForTesting(20.5f,20.5f),"Own worker grants current audio sight");
            const int radius=int(assets.dat().civs[1].units[83].lineOfSight);
            check(sight.worldSoundVisibleForTesting(20.5f+radius,20.5f) &&
                  !sight.worldSoundVisibleForTesting(21.5f+radius,20.5f),"Original sight cardinal edge is inclusive");
            int heard=0;
            sight.setSpatialUnitSoundPlayer([&](int,int,int,int){++heard;});
            sight.lookAt(20.5f,20.5f);
            sight.worldSoundForTesting(1,2,20.5f,20.5f);
            check(heard==1,"Visible foreign activity is audible");
            check(sight.moveObjectForTesting(scout,50.5f,50.5f),"Move sight source");
            sight.worldSoundForTesting(1,2,20.5f,20.5f);
            check(heard==1 && !sight.worldSoundVisibleForTesting(20.5f,20.5f),"Known terrain without current sight is silent, even at camera center");
            check(!sight.worldSoundVisibleForTesting(-1,10) && !sight.worldSoundVisibleForTesting(1000,1000),"Out-of-map audio is rejected");
            const auto foundation=sight.spawnFoundationForTesting(1,109,3,30,30,{});
            check(foundation && sight.worldSoundVisibleForTesting(30.5f,30.5f) &&
                  !sight.worldSoundVisibleForTesting(34.5f,30.5f),"Foundation reveals footprint only");
            check(sight.completeFoundationForTesting(foundation),"Complete sight foundation");
            sight.update(0.01f,{});
            check(sight.worldSoundVisibleForTesting(34.5f,30.5f),"Completed command center grants full sight");
            const auto overlap=sight.spawnObjectForTesting(1,83,3,50.5f,50.5f);
            check(sight.damageObjectForTesting(scout,100000) && sight.worldSoundVisibleForTesting(50.5f,50.5f),"Overlapping source keeps sight after a death");
            check(sight.damageObjectForTesting(overlap,100000) && !sight.worldSoundVisibleForTesting(50.5f,50.5f),"Last source death removes current sight");
            // A single raised corner must form two planes, not a bilinear bump.
            for(int yy=10;yy<=11;++yy) for(int xx=10;xx<=11;++xx)
                check(sight.setCornerElevationForTesting(xx,yy,(xx==10 && yy==10)?1:0),"Slope fixture");
            check(std::abs(sight.elevationForTesting(10.25f,10.25f)-0.75f)<0.001f &&
                  std::abs(sight.elevationForTesting(10.75f,10.25f)-0.25f)<0.001f,"Original triangular corner slope height");
            sight.setClassicHud(false); sight.lookAt(20.5f,20.5f);
            // Slope 15 uses the raised sound offset on both sides of the diagonal.
            check(sight.setCornerElevationForTesting(11,10,1) &&
                  sight.setCornerElevationForTesting(11,11,1),"Raised sound slope fixture");
            check(sight.worldSoundMixForTesting(10.75f,10.5f)==std::array<int,2>{25,-2700} &&
                  sight.worldSoundMixForTesting(10.25f,10.5f)==std::array<int,2>{-25,-2886},
                  "Three raised corners retain the sound offset across the ridge");
            const auto full=sight.cameraForTesting();
            sight.setClassicHud(true); sight.lookAt(20.5f,20.5f);
            const auto hud=sight.cameraForTesting();
            check(std::abs(hud[0]-full[0])<0.01f && std::abs(hud[1]-full[1]-102)<0.01f,"Classic camera centers above 204px HUD");
            swgb::InputState zoomInput; zoomInput.zoomStep=-1;
            sight.updatePaused(0.01f,zoomInput);
            check(std::abs(sight.cameraForTesting()[1]-full[1]-127.5f)<0.01f &&
                  sight.worldSoundMixForTesting(20.5f,20.5f)==std::array<int,2>{0,0},"Zoom preserves gameplay center and sound listener while paused");
        }
        {
            swgb::Game fog(assets);
            check(fog.initScenario(sightScenario,&error),error.c_str());
            fog.setLocalPlayerForTesting(3);fog.setInitiallyExploredForTesting(false);
            const auto scout=fog.spawnObjectForTesting(1,83,3,20.5f,20.5f);
            const auto building=fog.spawnObjectForTesting(1,109,2,21.5f,20.5f);
            check(fog.tileVisibilityForTesting(20,20)==2 && fog.tileVisibilityForTesting(60,2)==0,"Normal map distinguishes visible and unexplored tiles");
            check(fog.rememberedForTesting(building),"Observed static object is remembered");
            const float rememberedHP=fog.rememberedHitPointsForTesting(building);
            check(fog.moveObjectForTesting(scout,50.5f,50.5f),"Scout leaves observed building");
            check(fog.tileVisibilityForTesting(20,20)==1 && !fog.objectVisibleForTesting(building),"Exploration persists after current sight leaves");
            check(fog.damageObjectForTesting(building,10) && fog.rememberedHitPointsForTesting(building)==rememberedHP,"Unseen building damage does not update memory");
            check(fog.damageObjectForTesting(building,100000) && fog.rememberedForTesting(building),"Unseen destruction keeps last-seen building");
            fog.update(0,{});
            check(!fog.objectActive(building) && fog.rememberedForTesting(building),"Hidden owner-turn death keeps the last observation");
            check(fog.moveObjectForTesting(scout,20.5f,20.5f) && !fog.rememberedForTesting(building),"Revisit removes destroyed building memory");
            check(fog.initSkirmish(0x5A17,&error),error.c_str());
            check(!fog.rememberedForTesting(building),"New match clears remembered objects");
        }
        {
            swgb::Game allied(assets);
            check(allied.initScenario(sightScenario,&error),error.c_str());
            allied.setLocalPlayerForTesting(3);allied.setInitiallyExploredForTesting(false);
            const auto allyScout=allied.spawnObjectForTesting(1,83,2,30.5f,30.5f);
            check(allyScout!=0,"Allied sight fixture");
            allied.setDiplomacyForTesting(3,2,0);allied.setDiplomacyForTesting(2,3,0);
            check(!allied.worldSoundVisibleForTesting(30.5f,30.5f) && allied.tileVisibilityForTesting(30,30)==0,"Mutual alliance alone does not grant shared sight");
            check(allied.researchTechnology(3,61),"Research original REVEAL-ALLY effect");
            check(allied.worldSoundVisibleForTesting(30.5f,30.5f) && allied.tileVisibilityForTesting(30,30)==2,"Viewer research shares mutual ally sight and audio");
            int heard=0; allied.lookAt(30.5f,30.5f);
            allied.setSpatialUnitSoundPlayer([&](int,int,int,int){++heard;});
            allied.worldSoundForTesting(1,2,30.5f,30.5f);
            check(heard==1,"Shared sight admits positioned ally activity");
            allied.setDiplomacyForTesting(2,3,3);
            check(!allied.worldSoundVisibleForTesting(30.5f,30.5f) && allied.tileVisibilityForTesting(30,30)==0,"One-way alliance does not retain shared sight or exploration");
            allied.worldSoundForTesting(1,2,30.5f,30.5f);
            check(heard==1,"Alliance break silences activity outside own sight");
            allied.setDiplomacyForTesting(2,3,0);
            check(allied.moveObjectForTesting(allyScout,50.5f,50.5f),"Ally scout moves");
            check(allied.tileVisibilityForTesting(30,30)==1 && !allied.worldSoundVisibleForTesting(30.5f,30.5f),"Shared exploration survives ally movement but not current sight/audio");
        }
        std::printf("PASS: original researched mutual-ally sight gate\n");
        std::printf("PASS: visual fog exploration and stale-building lifecycle\n");
        std::printf("PASS: original sight audio, slope interpolation and viewport camera\n");
        std::printf("PASS: original alarm/return-to-work UI, saved jobs, cancellation, capacity and range\n");
        {
            swgb::Game transport(assets);
            check(transport.init(7,96,&error),error.c_str());
            transport.setLocalPlayerForTesting(1); transport.setClassicHud(true);
            transport.setKeyboardMouseControls(true);
            const auto mech=transport.spawnObjectForTesting(3,249,1,44,20);
            const auto passenger=transport.spawnObjectForTesting(3,460,1,44,23);
            transport.update(1.f/30,{});
            check(transport.garrisonForTesting(passenger,mech),"Transport boarding order");
            for(int i=0;i<900 && transport.garrisonedCount(mech)==0;++i) transport.update(1.f/30,{});
            check(transport.garrisonedCount(mech)==1,"Transport passenger boarded");
            transport.selectObjectForTesting(mech);
            check(transport.classicHudIconForTesting(13)==17,"Original targeted unload icon in slot 13");
            check(transport.issueUnloadForTesting(mech,52,20),"Transport accepts unload destination");
            const auto position=transport.objectPosition(mech);
            for(int i=0;i<30;++i) transport.updatePaused(.1f,{});
            check(transport.objectPosition(mech)==position && transport.garrisonedCount(mech)==1,"Paused transport retains passengers and destination");
            swgb::InputState stop; stop.pointerX=149*1.2f; stop.pointerY=340+23*1.2f; stop.selectPressed=true;
            transport.update(0,stop);
            check(!transport.unloadActiveForTesting(mech) && transport.garrisonedCount(mech)==1,"Stop cancels unload without losing passenger");
            check(transport.issueUnloadForTesting(mech,52,20),"Unload reissued");
            for(int i=0;i<1800 && transport.garrisonedCount(mech)>0;++i) transport.update(1.f/30,{});
            check(transport.garrisonedCount(mech)==0 && transport.objectPosition(mech)[0]>48 && transport.objectActive(passenger),"Transport travels before safely unloading");
            check(transport.classicHudIconForTesting(13)==-1,"Empty transport hides unload");
            check(!transport.issueUnloadForTesting(mech,52,20),"Empty transport rejects unload");
        }
        game.setClassicHud(false);
        check(game.initSkirmish(0x5A17,&error),error.c_str());
        std::printf("PASS: classic HUD slots, formations, individual/all garrison ejection, rally controls, paused inspection, training, refund and placement\n");
        auto groupKey=[&](int slot,bool store) { swgb::InputState in; in.controlGroup=slot; in.storeControlGroup=store; game.update(0,in); };
        check(game.selectObjectsForTesting({6,7}),"Control-group fixture selection");
        groupKey(1,true); game.clearSelectionForTesting(); groupKey(1,false);
        check(game.selectedObjectIds()==std::vector<uint32_t>({6,7}),"Control group restores selection order");
        groupKey(8,false);
        check(game.selectedObjectIds()==std::vector<uint32_t>({6,7}),"Empty group preserves selection");
        check(game.damageObjectForTesting(6,1000000),"Remove a grouped unit");
        game.clearSelectionForTesting(); groupKey(1,false);
        check(game.selectedObjectIds()==std::vector<uint32_t>({7}),"Control group excludes dead members");
        check(game.selectObjectForTesting(game.commandCenterId(1)),"Select a groupable building");
        groupKey(0,true); game.clearSelectionForTesting(); groupKey(0,false);
        check(game.objectSelected(game.commandCenterId(1)),"Building control group recalls");
        check(game.selectObjectForTesting(game.commandCenterId(2)),"Enemy inspection fixture");
        groupKey(2,true); game.clearSelectionForTesting(); groupKey(2,false);
        check(game.selectedObjectCount()==0,"Control group cannot acquire enemies");
        check(game.initSkirmish(0x5A17,&error),error.c_str()); groupKey(1,false); groupKey(0,false);
        check(game.selectedObjectCount()==0,"Restart clears groups before spawn IDs are reused");
        std::printf("PASS: control-group storage, recall, ownership, dead members and restart\n");
        for(bool explored:{true,false}) {
        check(game.initSkirmish(0x5A17,&error,explored),error.c_str());
        for (int frame = 0; frame < 30*900 && game.matchResult() < 0; ++frame) {
            game.update(1.f/30, {});
            if (frame % (30*60) == 0) {
                const auto combat = game.combatStats();
                std::printf("time=%.1f objects=%zu CC=%.0f/%.0f attacks=%zu hits=%zu kills=%zu workers=%d gatherers=%zu\n",
                    game.matchTime(), game.activeObjectCount(), game.objectHitPoints(game.commandCenterId(1)),
                    game.objectHitPoints(game.commandCenterId(2)), combat.ordersIssued, combat.attacksLanded,
                    combat.unitsKilled, game.aiObjectCountForTesting(2,"UNIT-WORKER"),
                    game.aiGathererCountForTesting(2,0)+game.aiGathererCountForTesting(2,1)+game.aiGathererCountForTesting(2,3));
                std::fflush(stdout);
            }
        }
        check(game.combatStats().attacksLanded > 0, "Combat must actually happen");
        check(game.matchResult() == 0, "AI must defeat an idle player within 15 simulated minutes");
        check(game.aiObjectCountForTesting(2,"UNIT-WORKER") <= 10,"Worker cap includes queued recruits");
        std::printf("AI won at %.1f simulated seconds (%s map)\n", game.matchTime(),explored?"explored":"standard");
        float finishedAt=game.matchTime(); size_t objects=game.activeObjectCount();
        for (int i=0;i<90;i++) game.update(1.f/30,{});
        check(game.matchTime()==finishedAt && game.activeObjectCount()==objects,"Finished match must freeze");
        }
        for (int outcome=0;outcome<3;++outcome) {
            check(game.initSkirmish(0x5A17,&error),error.c_str());
            check(game.matchResult()==-1 && game.matchTime()==0,"Restart resets result and clock");
            if(outcome!=1) check(game.damageObjectForTesting(game.commandCenterId(1),1000000),"Damage human objective");
            if(outcome!=0) check(game.damageObjectForTesting(game.commandCenterId(2),1000000),"Damage AI objective");
            game.update(1.f/30,{});
            check(game.matchResult()==-1 && (outcome==1 || !game.objectActive(game.commandCenterId(1))) &&
                  (outcome==0 || !game.objectActive(game.commandCenterId(2))),"The last objective completes its death turn before the simulation freezes");
            game.update(1.f/30,{});
            check(game.matchResult()==outcome,"Victory/defeat/simultaneous loss result");
        }
        check(game.initSkirmish(0x5A17,&error),error.c_str());
        const auto &history=game.matchHistory();
        check(history.samples.size()==1 && history.samples.front().time==0 &&
              history.samples.front().population[0]==int(game.populationUsedForTesting(1)) &&
              history.samples.front().population[1]==int(game.populationUsedForTesting(2)) &&
              history.workerHigh[0]>0 && history.levels[0][0]<0,"New match resets results history");
        for(int i=0;i<40;++i)game.update(1.f/30,{});
        check(history.samples.size()==2 && int(history.samples.back().time)==1,"Sample by game second");
        game.resignSkirmish();check(game.matchResult()==0,"Resign ends match");
        check(history.samples.size()==3 && history.samples.back().time==game.matchTime(),"Record final partial second");
        game.update(1.f/30,{});
        check(history.samples.size()==3,"End screen freezes history");
        if(assets.hasElevationMaps()) {
            using swgb::TerrainDetail;
            const auto slp=assets.dat().terrainBlock.terrains.at(0).slp;
            for(int slope=1;slope<int(swgb::kSlopeCount);++slope) {
                const auto high=assets.terrainSlopeFrame(slp,slope,0,{});
                const auto normal=assets.terrainSlopeFrame(slp,slope,0,{},TerrainDetail::Normal);
                const auto low=assets.terrainSlopeFrame(slp,slope,0,{},TerrainDetail::Low);
                check(high && normal && low && high!=normal && normal!=low && high!=low,
                      "Each terrain detail has an independent slope cache entry");
                check(high->w==normal->w && high->w==low->w && high->h==normal->h && high->h==low->h &&
                      high==assets.terrainSlopeFrame(slp,slope,0,{},TerrainDetail::High),
                      "Changing detail preserves tile geometry and restores the original texture");
            }
            std::printf("PASS: terrain detail switching across all 16 non-flat slopes\n");
        }
        playerMatch(game,assets,renderer);
        check(game.initCompactTestMap(0x5A17,64,&error),error.c_str());
        check(!game.skirmishActive() && game.matchResult()==-1,"Sandbox must not inherit skirmish state");
        std::puts("PASS: AI completes combat match; outcomes, freeze, restart, resign and sandbox isolation");
        return 0;
    } catch(const std::exception &e) {std::fprintf(stderr,"FAIL: %s\n",e.what());return 1;}
}
