// SPDX-License-Identifier: GPL-3.0-or-later
// Genie-style simulation using the original SWGB data and presentation.
#pragma once
#include <utility>
#include "classic_score.h"
#include "../core/camera_scroll.h"
#include "../core/genie_tactical_movement.h"
#include "ai_military_scheduler.h"
#include "ai_build_placement.h"
#include "ai_military.h"
#include "ai_attack_memory.h"
#include "ai_resource_knowledge.h"
#include "ai_session_context.h"
#include "ai_economy.h"
#include "ai_known_categories.h"
#include "ai_build_admission.h"
#include "ai_build_request_queue.h"
#include "ai_build_positions.h"
#include "rms_walls.h"
#include "rms_zones.h"
#include "../core/genie_explore_search.h"

#include "local_simulation_clock.h"
#include "scenario_instructions.h"
#include "projectile_contact_grid.h"
#include "local_command_queue.h"
#include "tactical_command_queue.h"
#include "assets.h"
#include "ai_script.h"
#include "pathfinding.h"
#include "../core/scenario.h"
#include "../core/genie_work_attack.h"
#include "../core/genie_gather.h"
#include "../core/genie_movement_action.h"
#include "../core/genie_explore_action.h"
#include "../core/genie_ai_timing.h"
#include "../core/genie_visible_targets.h"
#include "../core/genie_auto_gather.h"
#include "../core/genie_update_list.h"
#include "../core/genie_conversion_action.h"
#include "../core/genie_orientation.h"
#include "../core/genie_ground_motion.h"

#include <algorithm>
#include <array>
#include <bitset>
#include <cmath>
#include <cstdint>
#include <deque>
#include <functional>
#include <map>
#include <memory>
#include <optional>
#include <random>
#include <set>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <variant>
#include <vector>

namespace swgb {
struct AiPlayerFactPlayer;
struct LocalPocketSearch;
enum class LocalApproachStart;

class RmsScript;

struct InputState {
    float scrollX = 0, scrollY = 0; // -1..1, from stick / d-pad
    float dragX = 0, dragY = 0;     // screen pixels moved by touch this frame
    float pointerX = 0, pointerY = 0;
    float boxStartX = 0, boxStartY = 0, boxEndX = 0, boxEndY = 0;
    int screenW = 960, screenH = 544;
    int controlGroup = -1;         // 0..9; -1 means no group input
    bool storeControlGroup = false;
    bool nextIdleWorker=false, nextIdleMilitary=false, centerSelection=false;
    int zoomStep = 0;               // -1 zoom out, +1 zoom in (edge-triggered)
    bool toggleDebug = false;
    bool cursorVisible = false;
    bool pointerPressed = false, pointerHeld = false;
    bool selectPressed = false;
    bool addToSelection = false;
    bool commandPressed = false;
    bool healPressed = false;
    bool cycleAttackMode = false;
    bool pointerTap = false;
    bool boxSelectActive = false;
    bool boxSelectCommit = false;
    bool toggleCheatMenu = false;
    bool menuUp = false;
    bool menuDown = false;
    bool menuLeft = false;
    bool menuRight = false;
    bool menuActivate = false;
    bool menuBack = false;
    bool actionTabLeft = false;
    bool actionTabRight = false;
    int scrollDelay = CameraScroll::normal;
    bool buildingGarrison = false;
    bool oneButtonMouse = false;
    bool diplomacyPanel = false;
    bool hudShortcutClick = false;
    bool legacyWorkerCell = false; // Replay of a pointer click before advanced worker Delete.
    bool legacyMapClick = false; // Replay of continuous minimap camera jumps.
};

struct FrameStats {
    int sprites = 0;
    int tiles = 0;
};

struct MovementStats {
    size_t pathingObjects = 0;
    size_t pendingMoveGoals = 0;
    size_t selectedPendingMoveGoals = 0;
    size_t overlappingPairs = 0;
    uint32_t firstOverlapObject = 0;
    uint32_t secondOverlapObject = 0;
    int firstOverlapUnit = -1;
    int secondOverlapUnit = -1;
    bool firstOverlapSelected = false;
    bool secondOverlapSelected = false;
    size_t terrainViolations = 0;
    size_t staticObstructionViolations = 0;
};

struct CombatStats {
    size_t activeOrders = 0;
    size_t ordersIssued = 0;
    size_t attacksLanded = 0;
    size_t unitsKilled = 0;
    size_t projectilesLaunched = 0;
    size_t activeProjectiles = 0;
    size_t activeRemains = 0;
    size_t attackPathsComputed = 0;
    size_t attackApproachRetries = 0;
    size_t automaticTargetsAcquired = 0;
    size_t retaliationOrders = 0;
    size_t armedBuildingsEngaged = 0;
    size_t attackModeChanges = 0;
};

struct MovingObjectInfo {
    uint32_t spawnId = 0;
    int unitId = -1;
    int player = 0;
    float x = 0, y = 0;
    float targetX = 0, targetY = 0;
    float waypointX = 0, waypointY = 0;
    float blockedTime = 0;
    bool moveGoalActive = false;
    bool selected = false;
};

struct RmsSessionOptions {
    // Separate original session override: fresh 2–8 CC players, human1/computers2..N.
    std::optional<uint32_t> sessionSeed;
    uint32_t resourceTier = 0;
    uint32_t startingAge = 2; // Original setup value: 2 is the base age.
    uint32_t mapId = 0;
    uint32_t populationLimit = 200;
    int difficulty = 2;
    std::optional<int> mapSizeIndex, victory;
    // One entry per player; empty means no script. Player one is human.
    std::vector<std::string> aiScripts;
    std::unordered_set<std::string> aiDefines;
};

class Game {
public:
    explicit Game(Assets &assets) : assets_(assets) {}

    bool init(uint32_t seed, int mapSize, std::string *err, int humanCiv = 1, int aiCiv = 3);
    bool initSkirmish(uint32_t seed, std::string *err, bool initiallyExplored = true, int humanCiv = 1, int aiCiv = 3, int populationLimit = 200, bool conquest = false);
    // Packaged Arid, Tiny (120 tiles), two players.
    bool initAridSkirmish(uint32_t seed, std::string *err, bool initiallyExplored = false, int populationLimit = 75, bool conquest = true,
                         int humanCiv = 1, int aiCiv = 1, std::optional<uint32_t> sessionSeed = std::nullopt,
                         uint32_t resourceTier = 0, uint32_t startingAge = 2, int difficulty = 2);
    bool worldCursorVisible() const { return cursorVisible_; }
    void clearWorldCursor() { cursorVisible_=false; hudHoverId_=0; }
    void setOneButtonHints(bool enabled) { oneButtonHints_=enabled; }
    void setKeyboardMouseControls(bool enabled) { keyboardMouseControls_ = enabled; }
    void setLegacyHudReplay(bool legacy,bool oldTributeSlot=false,bool oldTributeInput=false) {
        legacyHudReplay_=legacy;
        legacyTributeSlot_=oldTributeSlot;
        legacyTributeInput_=oldTributeInput;
    }
    void setTerrainDetail(TerrainDetail detail) { terrainDetail_=detail; }
    void setFriendOrEnemyColors(bool enabled) { friendOrEnemyColors_=enabled; }
    enum class HudShortcut { None, AttackGround, Convert, Deploy, Garrison, Repair, Rally, Stop, Pack, Unload,
                             DefensePage, MilitaryPage, DeleteUnit, Alarm, ReturnToWork,
                             TrainWorker, TrainMedic, TrainProbot,
                             PlaceNursery,PlaceCarbon,PlaceCenter,PlaceFarm,
                             PlaceFood,PlaceMonument,PlaceNova,PlaceOre,
                             PlacePower,PlacePrefab,PlaceResearch,PlaceSpaceport,
                             PlaceWarCenter,PlaceAirbase,PlaceFortress,PlaceHeavy,
                             PlaceTemple,PlaceMech,PlaceShipyard,PlaceTroops,
                             PlaceAntiAir,PlaceGate,PlaceLightWall,PlaceSentry,
                             PlaceShield,PlaceTurret,PlaceWall,
                             TrainAirDestroyer,TrainCruiser,TrainDestroyer,TrainFrigate,
                             TrainTransport,TrainTrawler,TrainAirTransport,TrainAWing,
                             TrainBomber,TrainFighter,TrainAirTrooper,TrainGrenadier,
                             TrainMounted,TrainTrooper,TrainAssaultMech,TrainMechDestroyer,
                             TrainScout,TrainStrikeMech,TrainAntiAir,TrainArtillery,
                             TrainPummel, PlaceAqua, MoreBuildings,
                             TrainPadawan, TrainMaster, TrainFreighter,
                             BoxFormation,LineFormation,StaggeredFormation,FlankFormation,Patrol,Guard,Follow,
                             Aggressive,Defensive,StandGround,Passive,
                             TrainCannon,TrainUnique,TrainBountyHunter,TrainAirCruiser,
                             QueueFarm,TrainPowerDroid,TrainNexu,TrainReek,TrainAcklay };
    bool collectHudShortcut(HudShortcut shortcut,InputState &input) {
        return collectHudShortcuts(&shortcut,1,input);
    }
    bool collectHudShortcuts(const HudShortcut *choices,size_t count,InputState &input);
    // Keep the playable center and spatial listener fixed when the HUD
    // changes height. Legacy replays still update width inside each frame.
    bool resizeHud(int width) {
        if(width<=0 || width==soundViewWidth_)return false;
        const float oldOffset=viewOffsetY();
        soundViewWidth_=width;
        camY_+=viewOffsetY()-oldOffset;
        return true;
    }
    void setClassicHud(bool enabled) { classicHud_=enabled; if (!enabled) tribute_={}; }
    bool classicHudSubmenuOpen() const { return classicHud_ && !classicHudRoot_; }
    bool mapStatisticsVisible() const { return mapStatistics_; }
    // Unlike a prototype hotkey, this command cycles all four processing centers.
    static constexpr int resourceBuildingCommand=19022;
    bool selectNextBuilding(int hotKeyId);
    void toggleMapStatistics() { mapStatistics_=!mapStatistics_; }
    // Resolve the desktop gesture before recording the ordinary camera deltas.
    using MinimapGrab=std::optional<std::array<float,2>>;
    void prepareMinimapDrag(InputState &input,MinimapGrab &grab) const;
    bool advancedMapEnabled() const { return advancedMap_; }
    bool mapTerrainVisible() const { return mapTerrain_; }
    int mapFilter() const { return mapFilter_; }
    bool popupHelpEnabled() const { return popupHelp_; }
    bool hudTargeting() const {
        return mapFlare_.targeting || unitCommandCursorActive_ || attackGroundCursorActive_ ||
               garrisonCursorActive_ || repairCursorActive_ || gatherPointBuildingId_ || placementUnit_;
    }
    bool tributeOpen() const { return tribute_.open; }
    float tributeFee() const { return playerAttribute(localPlayer_,46); }
    float pendingTribute(int player,int type) const { return tribute_.amounts.at(player).at(type); }
    bool handlesEscape() const {
        return tribute_.open || actionMenuOpen_ || classicHudSubmenuOpen() || (classicHud_ && hudTargeting());
    }
    struct PopulationSample {
        float time;
        std::array<int,2> population,army;
    };
    struct MatchHistory {
        std::vector<PopulationSample> samples;
        std::array<int,2> workerHigh{},armyHigh{},fortresses{},monuments{};
        struct MonumentEvent { float time; int owner; bool destroyed; };
        std::vector<MonumentEvent> events;
        // Zero means the game began at this level. Negative means unreached.
        std::array<std::array<int,3>,2> levels{{{{-1,-1,-1}},{{-1,-1,-1}}}};
    };
    const MatchHistory &matchHistory() const { return matchHistory_; }
    struct ScoreRow {
        int id;
        std::string name;
        Rgba color;
        ClassicScore points;
        bool resigned;
    };
    std::vector<ScoreRow> matchScores() const;
    int researchCapacity(int player) const;
    struct DiplomacyRow {
        std::string name,civilization;
        int level;
        Rgba color;
        bool self,alliedVictory;
        uint32_t theirs,ours;
        int playerId=0;
    };
    std::vector<DiplomacyRow> diplomacyRows() const;
    std::string playerCivilizationName(int player) const;
    struct TreeCard {
        int id,sheet,icon;
        std::string name,cost;
        bool research,disabled,completed;
        int group=-1;
        size_t column=0;
        bool linkedAbove=false;
    };
    struct TreeBranch {
        TreeCard building;
        std::array<std::vector<TreeCard>,4> levels;
    };
    struct TreeView {
        int civilizationId=0,level=1;
        std::string civilization;
        std::vector<TreeBranch> branches;
    };
    TreeView technologyTreeView(int previewCivilization=0) const;
    std::vector<TreeView> matchTechnologyTrees() const;
    bool takeHudChatRequest() { return std::exchange(classicHudChatRequested_,false); }
    bool takeHudTreeRequest() { return std::exchange(classicHudTreeRequested_,false); }
    bool takeHudDiplomacyRequest() { return std::exchange(classicHudDiplomacyRequested_,false); }
    bool takeHudObjectivesRequest() { return std::exchange(classicHudObjectivesRequested_,false); }
    bool takeHudMenuRequest() { const bool requested=classicHudMenuRequested_; classicHudMenuRequested_=false; return requested; }
    bool skirmishActive() const { return skirmish_; }
    int matchResult() const { return victoryState_; }
    int elapsedGameSeconds() const { return int(gameTime_); }
    int matchDifficulty() const { return difficulty_; }
    float matchTime() const { return matchTime_; }
    // All cues on a visit sample the same checkpoint without advancing the simulation.
    uint32_t unitSoundChoice() const { return worldRandomCheckpoint_.value_or(0); }
    void seedLegacyRandomForTesting(uint32_t state) { legacyRandomState_ = state; worldRandomCheckpoint_=state; }
    void setAmbientRandomForTesting(uint32_t state) { legacyRandomState_=state; }
    uint32_t legacyRandomForTesting() const {return legacyRandomState_;}
    std::optional<uint32_t> worldCheckpointForTesting() const {return worldRandomCheckpoint_;}
    void focusRmsStartForTesting() {focusRmsStart();}
    bool startEmptyRmsOwnerForTesting(int owner,std::string *err) {return startEmptyOwner(owner,err);}
    bool rmsStartPlacementValidForTesting(int owner,int id,float x,float y) const {return rmsStartPlacementValid(owner,id,x,y);}
    std::array<uint32_t,3> idleRandomFieldsForTesting(uint32_t id) const {
        const auto *o=findObject(id);
        return o?std::array<uint32_t,3>{o->idleAcquisition.initialOffset,o->idleAcquisition.secondaryThreshold,
                                      o->idleAcquisition.threshold}:std::array<uint32_t,3>{};
    }
    uint32_t selectedActorOwnerForTesting() const { return actorOwnerSchedule_.selected; }
    std::array<uint32_t,2> idleClockForTesting(uint32_t id) const {
        const auto *object=findObject(id);
        return object ? std::array<uint32_t,2>{object->idleAcquisition.elapsed,object->idleAcquisition.threshold}
                      : std::array<uint32_t,2>{};
    }
    uint32_t commandCenterId(int player) const {
        return player >= 1 && player <= 2 ? skirmishCenters_[(size_t)player] : 0;
    }
    void resignSkirmish();
    void resignMatch();
    bool initCompactTestMap(
        uint32_t seed, int mapSize,
        std::string *err);
    // Resolved startup CRT seed; the default remains deterministic, without host-time selection.
    bool initScenario(const Scenario &scenario, std::string *err, int difficulty = 2, uint32_t initialRandomState = 1,
                      uint8_t lobbyMapId = 2);
    // Original default ungrouped timber row; requires an empty, flat initialized map.
    bool populateRmsTimber(uint32_t count, uint32_t &randomState, std::string *err = nullptr);
    // Diagnostic RMS world; explicit civilization context is required for supported owned starts.
    bool initRms(const RmsScript &script, const std::unordered_set<std::string> &defines,
                 int mapSize, uint32_t &randomState, std::string *err = nullptr, uint32_t playerCount = 2,
                 const std::vector<uint16_t> &playerCivilizations = {},
                 const std::vector<std::vector<uint8_t>> &diplomacy = {});
    // Normal-mode startup; returns the shared RNG after starting-age research.
    bool initRmsSession(const RmsScript &script, const std::unordered_set<std::string> &defines,
                        int mapSize, uint32_t &randomState,
                        const std::vector<uint16_t> &civilizations, const RmsSessionOptions &options,
                        std::string *err = nullptr,
                        const std::vector<std::vector<uint8_t>> &diplomacy = {});
    bool loadAiScript(
        int player, const std::string &path,
        const std::unordered_set<std::string> &defines,
        std::string *err = nullptr);
    bool loadAiSourceForTesting(
        int player, const std::string &name,
        const std::string &source,
        const std::unordered_set<std::string> &defines,
        std::string *err = nullptr);
    size_t aiRuleCountForTesting(
        int player) const;
    int aiGoalForTesting(
        int player, int goal) const;
    int aiStrategicNumberForTesting(
        int player,
        const std::string &name) const;
    int aiObjectCountForTesting(
        int player,
        const std::string &symbol,
        bool includeFoundations = true) const;
    size_t aiQueuedUnitCountForTesting(
        int player, int unitId) const;
    size_t aiGathererCountForTesting(
        int player, int resourceType) const;
    // Explicit admitted simulation step; host-driven play uses updateLocal.
    void update(float dt, const InputState &in);
    void updateLocal(uint32_t hostMilliseconds,float uiDt,const InputState &in,float speed=1.5f);
    void primeRecordedLocalClock(uint32_t hostMilliseconds) {localClock_.advance(hostMilliseconds);}
    void suspendLocalSimulation() {localClock_.suspend();}
    void updatePaused(float uiDt, const InputState &in);
    std::array<float,2> cameraForTesting() const { return {camX_,camY_}; }
    void render(Renderer &r, int screenW, int screenH, bool drawTribute=true, uint16_t mutedChatPlayers=0,
                const std::string *chatReview=nullptr);

    // Centre the camera on a tile (used by tools and at startup).
    void lookAt(float tx, float ty);
    bool lookAtObject(uint32_t spawnId);
    bool goToLastNotification();
    bool jumpToGatherPoint();
    bool goToPreviousView();
    bool selectObjectForTesting(uint32_t spawnId);
    bool selectObjectsForTesting(
        const std::vector<uint32_t> &spawnIds);
    // Group move of the given units, as a right-click with them selected.
    std::string describeObjectForTesting(uint32_t spawnId) const;
    // Places a gate at world (x, y) the way the cursor would; returns the
    // chosen variant id, or -(id + 2) if it could not be placed.
    int placeGateForTesting(uint32_t workerId, int civilization, float x, float y);
    bool garrisonForTesting(uint32_t unitId, uint32_t buildingId) {
        Object *u = findObject(unitId), *b = findObject(buildingId);
        return u && b && issueGarrisonOrder(*u,*b);
    }
    int garrisonVolleyForTesting(uint32_t buildingId) const {
        const Object *b = findObject(buildingId);
        return b ? garrisonVolleySize(*b) : 0;
    }
    bool releaseBuildingVolleyForTesting(uint32_t sourceId, uint32_t targetId) {
        auto *source = findObject(sourceId);
        auto *target = findObject(targetId);
        if (!source || !target) return false;
        releaseVolley(*source,target,target->x,target->y);
        const bool pending=source->volleyFired>0;
        flushCombatBirths();
        return pending;
    }
    size_t projectilesLaunchedForTesting() const { return projectilesLaunched_; }
    // Mean distance of marching members from their moving slots (-1 if no
    // group is marching).
    uint32_t marchGroupForTesting(uint32_t id) const {
        const auto *actor=findObject(id);return actor?actor->marchGroupId:0;
    }
    float marchShapeErrorForTesting() const;
    // Drags a wall of unitId from tile (x1,y1) to (x2,y2) for the worker;
    // returns the new foundation ids.
    std::vector<uint32_t> placeWallForTesting(uint32_t workerId, int civilization, int unitId,
                                              int x1, int y1, int x2, int y2);
    float objectFacing(uint32_t spawnId) const {
        const Object *o = findObject(spawnId);
        return o ? o->facing : 0.0f;
    }
    int activeJobForTesting(uint32_t id) const {
        const auto *worker=findObject(id);
        return worker && worker->unit ? (worker->jobUnit ? worker->jobUnit : worker->unit)->id : -1;
    }
    int objectGraphicForTesting(uint32_t id) const {
        const Object *o = findObject(id);
        return o && o->unit ? objectGraphic(*o, *o->unit) : -1;
    }
    int objectInitialFrameForTesting(uint32_t id) const {
        const auto *object=findObject(id);
        return object ? object->initialFrame : -1;
    }
    std::array<float,2> objectAnimationForTesting(uint32_t id) const {
        const Object *o=findObject(id);
        return o?std::array<float,2>{o->animTime,o->initialIdleDelay}:std::array<float,2>{};
    }
    bool setPendingFoundationForTesting(uint32_t id,uint8_t terrain) {
        Object *o=findObject(id);
        if (!o || !o->unit || o->unit->id!=109) return false;
        o->pendingFoundation=terrain;return true;
    }
    int pendingFoundationForTesting(uint32_t id) const {
        const Object *o=findObject(id);return o?o->pendingFoundation:-1;
    }
    void groupMoveForTesting(const std::vector<uint32_t> &spawnIds, float x,
                             float y, int formation = -1);
    const FrameStats &stats() const { return stats_; }
    void setLogger(std::function<void(const std::string &)> fn) { log_ = std::move(fn); }
    void setSoundPlayer(std::function<float(const std::string &)> fn) {
        playSound_ = std::move(fn);
        scenarioInstructions_.audio(playSound_,{},{});
    }
    void setScenarioInstructionClock(std::function<double()> read) {scenarioInstructions_.clock(std::move(read));}
    void setScenarioInstructionAudio(std::function<float(const std::string&)> play,
                                     std::function<std::optional<bool>()> playing,std::function<void()> stop) {
        scenarioInstructions_.audio(std::move(play),std::move(playing),std::move(stop));
    }
    const ScenarioInstructions &scenarioInstructions() const { return scenarioInstructions_; }
    void setHudShortcutLabel(std::function<std::string(int,HudShortcut)> label) {
        hudShortcutLabel_=std::move(label);
    }
    // Plays an interface sound by sounds-DRS resource id.
    void setInterfaceSoundPlayer(std::function<void(int)> fn) {
        playInterfaceSound_ = std::move(fn);
    }
    void setSpatialInterfaceSoundPlayer(std::function<void(int,int,int)> fn) {
        playSpatialInterfaceSound_=std::move(fn);
    }
    enum class SoundReplay { Restart, KeepPlaying };
    void setWorldSoundPlayer(std::function<void(int,int,int,int,SoundReplay)> fn) {
        playSpatialUnitSound_=std::move(fn);
    }
    void setSpatialUnitSoundPlayer(std::function<void(int,int,int,int)> fn) {
        if (!fn) { playSpatialUnitSound_={}; return; }
        setWorldSoundPlayer([fn=std::move(fn)](int id,int civ,int pan,int volume,SoundReplay) {
            fn(id,civ,pan,volume);
        });
    }
    void setUnitSoundPlayer(std::function<void(int, int)> fn) {
        playUnitSound_ = std::move(fn);
    }
    void setAmbientSoundPlayer(
        std::function<float(const std::string &)> fn) {
        playAmbientSound_ = std::move(fn);
    }

    // Debug helper: draws one graphic immediately at a screen position.
    void drawGraphicNow(Renderer &r, int graphicId, float sx, float sy, float facing, float t, int player);
    float zoom() const { return zoom_; }
    void setZoom(float z) { zoom_ = z; }
    bool debug() const { return debug_; }
    bool triggerEnabled(size_t id) const;
    void acknowledgeObjectives() { objectivesChanged_=false; }
    bool objectivesChanged() const { return objectivesChanged_; }
    bool triggerFired(size_t id) const;
    std::vector<std::pair<std::string,bool>> missionObjectives() const;
    bool gateLocked(uint32_t spawnId) const;
    size_t gateCount() const;
    void setLocalPlayerForTesting(int player) { localPlayer_ = player; }
    size_t garrisonedCount(uint32_t spawnId) const;
    float animalNurseryFoodRateForTesting(
        uint32_t spawnId) const {
        const Object *nursery = findObject(spawnId);
        return nursery
                   ? animalNurseryFoodRate(*nursery)
                   : 0.0f;
    }
    bool garrisonCursorActive() const {
        return garrisonCursorActive_;
    }
    bool objectActive(uint32_t spawnId) const;
    bool objectRegisteredForTesting(uint32_t id) const { return findObject(id) != nullptr; }
    bool setGatherReferenceForTesting(uint32_t actor, uint32_t target, int slot) {
        Object *o=findObject(actor);
        if (!o || (target && !findObject(target)) || slot<0 || slot>2) return false;
        setTaskReference(slot==0 ? o->gatherPrimaryReference :
                         slot==1 ? o->gatherSecondaryReference : o->gatherChildReference,target);
        return true;
    }
    int objectTaskReferencesForTesting(uint32_t id) const {
        const Object *o=findObject(id); return o ? o->taskReferences : -1;
    }
    int objectUpdateListForTesting(uint32_t id) const {
        const Object *o=findObject(id); return o ? o->updateList : -1;
    }
    bool setBuildingFrozenForTesting(uint32_t id, bool frozen) {
        Object *o=findObject(id);
        if (!o || o->unit->type!=dat::UT_Building) return false;
        setBuildingFrozen(*o,frozen);return true;
    }
    bool actorUnderAttackForTesting(uint32_t id) const {
        const auto *o=findObject(id);return o && o->actorUnderAttack;
    }
    size_t actorAttackerCountForTesting(uint32_t id) const {
        const auto *o=findObject(id);return o ? o->actorAttackers.size() : 0;
    }
    bool objectFrozenForTesting(uint32_t id) const {
        const Object *o=findObject(id);return o && o->buildingFrozen;
    }
    bool objectPendingSleepForTesting(uint32_t id) const {
        const Object *o=findObject(id); return o && o->pendingSleep;
    }
    bool transferObjectForTesting(uint32_t id, int player) {
        Object *object=findObject(id);
        if (!object || player<0 || uint32_t(player)>worldPlayerCount_) return false;
        setObjectOwner(*object,player);return true;
    }
    bool privateMasterForTesting(uint32_t id) const {
        const auto *object=findObject(id);return object && bool(object->privatePrototype);
    }
    std::string objectDisplayNameForTesting(uint32_t id) const {
        const auto *object=findObject(id);
        return object && object->unit ? objectDisplayName(*object) : std::string{};
    }
    float workerCargoForTesting(uint32_t id) const {
        const auto *object=findObject(id);return object?object->carriedAmount:0;
    }
    bool convertObjectForTesting(uint32_t id,int player) {
        auto *object=findObject(id);return object && transferConvertedObject(*object,player);
    }
    float resource(int player, int resourceId) const;
    bool researchTechnology(int player, int technologyId);
    const std::string &currentInstruction() const { return currentInstruction_.empty() ? scenarioInstructions_.text(0) : currentInstruction_; }
    int currentInstructionPlayerForTesting() const {
        return currentInstructionPlayer_;
    }
    void queueInstructionForTesting(
        const std::string &text, int player = -1) {
        queueInstruction(text, 3.0f, std::string(), player);
    }
    float populationUsedForTesting(int player) const {
        return populationUsed(player);
    }
    float populationCapacityForTesting(int player) const {
        return populationCapacity(player);
    }
    float buildingPopulationCapacityForTesting(int player) const {
        return buildingPopulationCapacity(player);
    }
    bool unitAvailableForTesting(int player,int unitId) const {
        return unitAvailable(player,unitId);
    }
    size_t activeObjectCount() const;
    std::vector<uint32_t> activeObjectIdsForTesting() const {
        std::vector<uint32_t> ids;
        for (const Object &object : objects_)
            if (object.active) ids.push_back(object.spawnId);
        std::sort(ids.begin(), ids.end());
        return ids;
    }
    size_t underConstructionObjectCount() const;
    size_t selectedObjectCount() const;
    size_t selectedMovingObjectCount() const;
    MovementStats movementStats() const;
    CombatStats combatStats() const;
    float objectHitPoints(uint32_t spawnId) const;
    void resolveContactForTesting(uint32_t attackerId,uint32_t targetId,float x,float y) {
        if (const auto *source=findObject(attackerId))
            applyContactDamage(*source,attackerId,findObject(targetId),x,y,1.f);
    }
    float objectMaxHitPoints(uint32_t spawnId) const;
    float objectShieldPoints(uint32_t spawnId) const;
    float objectMaxShieldPoints(uint32_t spawnId) const;
    bool objectShielded(uint32_t spawnId) const;
    uint32_t spawnObjectForTesting(int civilization, int unitId, int player,
                                   float x, float y);
    uint32_t spawnFoundationForTesting(
        int civilization, int unitId, int player,
        float x, float y,
        const std::vector<uint32_t> &builderIds);
    float constructionDurationForTesting(uint32_t id) const {
        const auto *object=findObject(id);
        return object?object->constructionTotal:0;
    }
    bool completeFoundationForTesting(uint32_t spawnId);
    const AiBuildPositions &aiBuildPositionsForTesting(int player) const {return aiPlayers_.at(size_t(player)).buildPositions;}
    void setAiBuildPositionForTesting(int player,int prototype,int x,int y,int status) {
        aiPlayers_.at(size_t(player)).buildPositions.upsert(prototype,x,y,status);
    }
    void failAiBuildRequestForTesting(int player,int sequence,int code,float x,float y) {
        failAiBuildRequest(player,sequence,code,x,y);
    }
    bool admitAiBuildForTesting(int p,const dat::Unit &u) {return aiBuild(p,u);}
    int aiPendingBuildsForTesting(int p,int id) const {return aiPlayers_.at(p).buildRequests.pending(id);}
    void setAiWallSegmentForTesting(int player,int plan,const RmsWallSegment &s) {
        auto &owners=aiWallPlans_.at(size_t(plan-1));owners.resize(aiPlayers_.size());
        owners.at(size_t(player))={{s,-1,s.length,0,false}};
    }
    void updateAiBuildRequestsForTesting(int p) {updateAiBuildRequests(p);}
    bool aiBuildRequestInProgressForTesting(int p) const {
        for(const auto &r:aiPlayers_.at(p).buildRequests.requests())if(r.inProgress)return true;
        return false;
    }
    bool setConstructionProgressForTesting(
        uint32_t spawnId, float progress);
    bool damageObjectForTesting(
        uint32_t spawnId, float damage,
        uint32_t attackerId = 0);
    bool issuePointMoveForTesting(uint32_t id,float x,float y) {
        auto *o=findObject(id);if(!o || !o->active || x<0 || y<0 || x>=mapSize_ || y>=mapSize_)return false;
        if (o->cannonTransformWork<0.f) clearUnitCommandOrder(*o);
        issueGroupMove({o},x,y,selectedFormation_,MoveOrder::PlayerPoint);
        return true;
    }
    bool restoreMovementRouteForTesting(uint32_t id,float x,float y,
                                        const std::vector<std::array<float,2>> &route,
                                        uint32_t goalId=0,float clearance=.25f,
                                        const std::vector<std::array<float,2>> &regionGoals={}) {
        auto *o=findObject(id);const auto *goal=findObject(goalId);
        if(!o || !o->active || (goalId && !goal) || route.empty() ||
           !issueMove(*o,x,y,goal,clearance))return false;
        o->path=route;o->pathIndex=0;o->moveGoalActive=goalId==0;
        o->retainedRegionGoals=regionGoals;
        return true;
    }
    int pointMovementStatusForTesting(uint32_t id) const {
        const auto *o=findObject(id);return o && o->pointMovement.present?int(o->pointMovement.status):-1;
    }
    std::array<float,2> pointMovementDestinationForTesting(uint32_t id) const {
        const auto *o=findObject(id);return o?std::array<float,2>{o->pointMovement.destinationX,o->pointMovement.destinationY}:std::array<float,2>{-1,-1};
    }
    bool formAiMilitaryGroupsForTesting(int player) {return formAiMilitaryGroups(player);}
    std::optional<int> aiMatchedPlayerForTesting(int player,int selector) const {
        const auto &cache=aiPlayers_.at(size_t(player)).matchedPlayers;
        const auto found=cache.find(selector);
        return found==cache.end()?std::nullopt:std::optional<int>(found->second.owner);
    }
    AiMilitaryPhase militaryPhaseForTesting(int player) const {return aiPlayers_.at(size_t(player)).militaryCycle.phase;}
    AiAttackMemoryQuarter attackMemoryQuarterForTesting(int player,size_t quarter) const {return aiPlayers_.at(player).explorationQuarters.at(quarter);}
    uint32_t aiTownCenterForTesting(int player) const {
        const auto *home=aiTownCenter(player);
        return home ? home->spawnId : 0;
    }
    size_t attackMemoryVictimCountForTesting(int player) const {return aiPlayers_.at(player).processedAttackMemoryVictims.size();}
    using RmsPrepassObserver=std::function<void(uint32_t pass,uint32_t owner,uint32_t before,uint32_t objects,uint32_t after)>;
    void setRmsPrepassObserverForTesting(RmsPrepassObserver observer) { prepassObserver_=std::move(observer); }
    struct BuildTraceEvent {
        const char *event;
        int player,sequence,prototype,phase,stage,nextX;
        uint32_t rng,worker;
        float x,y;
    };
    using BuildObserver=std::function<void(const BuildTraceEvent&)>;
    void setAiBuildObserverForTesting(BuildObserver observer) { buildObserver_=std::move(observer); }
    using GatherObserver=std::function<void(const char *event,uint32_t worker,uint32_t target)>;
    void setAiGatherObserverForTesting(GatherObserver observer) { gatherObserver_=std::move(observer); }
    void setAiBudgetClockForTesting(std::function<uint32_t()> read) { aiBudgetClock_ = std::move(read); }
    void setGameTimeForTesting(float seconds) { gameTime_=seconds; }
    void runAiMilitaryPhaseForTesting(int player,int phase) {
        runAiMilitaryPhase(player,phase,aiBudgetClock_(),UINT32_MAX);
    }
    void updateAiMilitaryForTesting(int player,uint32_t budget=2) {refreshVisibility();refreshAiMilitaryMembers(player);updateAiMilitary(player,budget);}
    const std::vector<AiMilitaryGatherGroup>& militaryGroupsForTesting(int player) const {return aiPlayers_.at(size_t(player)).militaryGroups;}
    bool queueTacticalMoveForTesting(uint32_t id,float x,float y,float range) {
        auto *object=findObject(id);return object && queueTacticalMove(*object,x,y,range);
    }
    int tacticalMovementStateForTesting(uint32_t id) const {
        const auto *object=findObject(id);return object && object->tacticalMovement.present?object->tacticalMovement.state:-1;
    }
    bool reissueExploreForTesting(uint32_t id) {
        auto *o=findObject(id);return o && reissueAiExploreDestination(*o);
    }
    std::vector<std::array<float,2>> objectRegionLegForTesting(uint32_t moverId,uint32_t targetId,
                                                               float x,float y,float range) {
        auto *mover=findObject(moverId), *target=findObject(targetId);
        if (!mover || !target) return {};
        return targetRegionLeg(*mover,{mover->x,mover->y},{x,y},*target,range);
    }
    std::vector<std::array<float,2>> localDetourForTesting(uint32_t id,float x,float y) {
        auto *object=findObject(id);
        return object && detourAround(*object,x,y)?object->path:std::vector<std::array<float,2>>{};
    }
    std::array<float,3> movementProgressForTesting(uint32_t id) const {
        const auto *o=findObject(id);
        return o?std::array<float,3>{o->moveBestDistance,o->moveStallTime,o->detourTime}:std::array<float,3>{};
    }
    int chooseAiPrefabPositionForTesting(int player,const dat::Unit &unit,float &x,float &y,std::string *reason=nullptr,
                                         AiBuildSearch *search=nullptr,uint32_t budget=0) {
        return chooseAiOriginalBuildPosition(player,unit,x,y,reason,search,aiBudgetClock_(),budget);
    }
    std::optional<uint32_t> explorationRevisitTimeForTesting(int player) const { return aiPlayers_[size_t(player)].explorationRevisitTime; }
    std::optional<uint32_t> aiKnownRefreshTimeForTesting(int player) const { return aiPlayers_.at(size_t(player)).knownCategoryMemory.lastRefreshTime; }
    const AiEconomyState &economyForTesting(int player) const {return aiPlayers_.at(size_t(player)).economy;}
    void updateAiGatherersForTesting(int player) {
        refreshVisibility();
        auto &state=aiPlayers_.at(size_t(player));
        if (!state.scripted) { updateAiGatherersFallback(player,state); return; }
        refreshAiEconomyKnowledge(player);
        updateAiGatherQuota(player,state);
        updateAiGatherers(player,state,aiBudgetClock_(),UINT32_MAX);
    }
    template<class Visitor>
    void visitFarmTargetsForTesting(Visitor visit) const {
        for(const auto &worker:objects_) {
            // Sample live claims, including the trip to a depot for a productive field.
            if(!worker.active || !worker.gatherPrimaryReference) continue;
            const auto *target=findObject(worker.gatherPrimaryReference);
            if(target && target->active && target->unit && target->unit->id==50)
                visit(worker.spawnId,target->spawnId,worker.resourcePreparationState,worker.dropOffTargetId);
        }
    }
    uint32_t aiGatherTargetForTesting(uint32_t id) const {const auto *o=findObject(id);return o?o->gatherTargetId:0;}
    bool queueAiGatherForTesting(uint32_t workerId,uint32_t targetId) {
        auto *worker=findObject(workerId),*target=findObject(targetId);
        return worker && target && queueAiGatherCommand(*worker,*target);
    }
    bool queueCivilianExploreForTesting(uint32_t id) {auto *o=findObject(id);return o && queueAiCivilianExplore(*o);}
    bool queueExploreForTesting(uint32_t id,float x,float y) {
        auto *o=findObject(id);return o && queueExplore(*o,x,y);
    }
    bool queueAttackForTesting(uint32_t actorId,uint32_t targetId) {
        auto *actor=findObject(actorId);auto *target=findObject(targetId);
        return actor && target && queueTacticalAttack(*actor,*target);
    }
    size_t stagedTacticalCountForTesting() const {return tacticalCommands_.size();}
    bool issueExploreForTesting(uint32_t id,float x,float y,bool force=false) {
        auto *o=findObject(id);return o && issueExplore(*o,x,y,force);
    }
    int explorationStateForTesting(uint32_t id) const {
        const auto *o=findObject(id);return o && o->exploration?o->exploration->state:-1;
    }
    int explorationChildStatusForTesting(uint32_t id) const {
        const auto *o=findObject(id);return o && o->explorationChild.present?int(o->explorationChild.status):-1;
    }
    std::array<float,2> explorationDestinationForTesting(uint32_t id) const {
        const auto *o=findObject(id);return o && o->exploration
            ?std::array<float,2>{o->exploration->destinationX,o->exploration->destinationY}
            :std::array<float,2>{-1,-1};
    }
    bool moveObjectForTesting(uint32_t spawnId, float x, float y);
    int objectPlayer(uint32_t spawnId) const;
    bool setGateLockedForTesting(
        uint32_t spawnId, bool locked);
    bool explorePathAvailableForTesting(uint32_t id,int originalX,int originalY) {
        const auto *object=findObject(id);
        return object && explorePathAvailable(*object,originalX,originalY);
    }
    bool pathReachesForTesting(uint32_t id,float x,float y) const {
        const Object *object=findObject(id);
        std::vector<std::array<float,2>> path;
        return object && findPath(*object,x,y,path,nullptr,0,true);
    }
    size_t pathGridCountForTesting() const {return pathGridCache_.size();}
    bool positionPassableForTesting(
        uint32_t spawnId, float x, float y) const;
    bool segmentClearForTesting(uint32_t id,float ax,float ay,float bx,float by,bool local=false) const {
        const auto *object=findObject(id);
        return object && segmentClear(*object,ax,ay,bx,by,nullptr,nullptr,local ? SegmentBounds::Local : SegmentBounds::Movement);
    }
    bool issueHealForTesting(uint32_t source, uint32_t target) {
        auto *a=findObject(source), *b=findObject(target);
        return a && b && issueHealCommand(*a,*b);
    }
    bool issueConversionForTesting(uint32_t source,uint32_t target) {
        auto *a=findObject(source),*b=findObject(target);return a && b && issueConversionCommand(*a,*b,true);
    }
    float conversionChargeForTesting(uint32_t id) const {
        const auto *o=findObject(id);return o?o->conversionCharge:0;
    }
    uint32_t conversionTargetForTesting(uint32_t id) const {
        const auto *o=findObject(id);return o?o->conversionTargetId:0;
    }
    size_t pendingConversionThreatsForTesting(uint32_t id) const {
        const auto *o=findObject(id);return o?o->pendingConversionThreats.size():0;
    }
    bool issueRepairForTesting(
        uint32_t workerId, uint32_t targetId);
    bool issueGatherForTesting(
        uint32_t workerId, uint32_t targetId);
    bool issueDropOffForTesting(
        uint32_t workerId, uint32_t buildingId);
    bool yieldMovingPeerForTesting(uint32_t workerId,uint32_t peerId) {
        auto *worker=findObject(workerId);
        if (!worker || worker->state!=State::Walk || !findObject(peerId)) return false;
        yieldMovingPeer(*worker,peerId);
        return true;
    }
    bool setWorkerCargoForTesting(uint32_t id,int type,float amount) {
        auto *worker=findObject(id);
        if(!worker || !isWorker(*worker) || type<0 || type>3 || !std::isfinite(amount) || amount<0)return false;
        worker->carriedAmount=amount;worker->carriedResourceType=type;worker->lastGatherType=type;
        return true;
    }
    int shieldFieldGraphicForTesting(uint32_t id) const {
        const auto *object=findObject(id);
        return object ? object->shieldFieldGraphic : -1;
    }
    int powerOverlayForTesting(uint32_t spawnId) const {
        const auto *object=findObject(spawnId);
        return object ? object->powerOverlay : -1;
    }
    bool objectPoweredForTesting(uint32_t spawnId, bool includeAllies = false) const {
        const auto *object = findObject(spawnId);
        return object && isPowered(*object, includeAllies);
    }
    bool destroyLastSelectedForTesting();
    bool ejectGarrisonedUnitForTesting(
        uint32_t buildingId, uint32_t unitId);
    float aiEscrowForTesting(int player,int type) const { return aiEscrow_.at(player).at(type); }
    void addResourceForTesting(int player,int type,float amount) { addResource(player,type,amount); }
    void setResourceForTesting(
        int player, int resourceType,
        float amount);
    void setDiplomacyForTesting(
        int sourcePlayer, int targetPlayer,
        uint32_t stance);
    std::string classicHudLabelForTesting(size_t slot) { return classicHudButtons().at(slot).label; }
    int classicHudIconForTesting(size_t slot) { const auto buttons=classicHudButtons(); return slot<buttons.size()?buttons[slot].icon:-1; }
    int formationForTesting() const { return int(selectedFormation_); }
    bool healingCursorActive() const { return unitCommandCursorActive_ && pendingUnitCommand_ == UnitCommand::Heal; }
    bool conversionCursorActive() const { return unitCommandCursorActive_ && pendingUnitCommand_ == UnitCommand::Convert; }
    bool actionMenuOpenForTesting() const {
        return actionMenuOpen_;
    }
    size_t productionQueueSizeForTesting(uint32_t spawnId) const {
        const Object *object = findObject(spawnId);
        return object ? object->productionQueue.size() : 0;
    }
    float productionRemainingForTesting(uint32_t spawnId) const {
        const Object *object = findObject(spawnId);
        return object ? object->productionRemaining : 0.0f;
    }
    int objectUnitId(uint32_t spawnId) const;
    size_t objectCountForTesting(
        int player, int unitId) const;
    float objectAttackDamage(uint32_t sourceId,
                           uint32_t targetId) const;
    bool objectSelected(uint32_t spawnId) const;
    std::vector<uint32_t> selectedObjectIds() const;
    std::vector<int> productionOptionIds(
        uint32_t spawnId) const;
    std::vector<int> researchOptionIds(
        uint32_t spawnId) const;
    std::vector<int> buildingOptionIds(
        uint32_t spawnId) const;
    std::vector<int> buildingOptionIds(
        uint32_t spawnId, int interfaceKind) const;
    std::vector<uint32_t> underConstructionObjectIds() const;
    uint32_t constructionBuilderId(
        uint32_t spawnId) const;
    bool objectIsBuilder(uint32_t spawnId) const;
    bool objectGatheringTarget(
        uint32_t spawnId, uint32_t targetId) const;
    bool objectBuildingTarget(
        uint32_t spawnId, uint32_t targetId) const;
    float objectCarriedAmount(uint32_t spawnId) const;
    float objectResourceAmount(uint32_t spawnId) const;
    float objectStashForTesting(uint32_t spawnId, int type) const {
        const Object *o = findObject(spawnId);
        return o && type >= 0 && type < 4 ? o->stash[(size_t)type] : 0.0f;
    }
    void setTextureBudget(size_t bytes) { textureBudget_ = bytes; }
    int reseedQueueForTesting(int player) const { return reseedQueue_[(size_t)player]; }
    bool issueAttackForTesting(uint32_t sourceId, uint32_t targetId, bool automatic = false) {
        Object *a = findObject(sourceId);
        Object *b = findObject(targetId);
        if (!a || !b || !isEnemy(*a, *b) ||
            !canAttackTarget(*a, *b))
            return false;
        issueAttack(*a, *b, std::atan2(a->y - b->y, a->x - b->x),automatic);
        return true;
    }
    bool issueGroupAttackForTesting(const std::vector<uint32_t> &sourceIds, uint32_t targetId) {
        Object *target=findObject(targetId);if(!target)return false;
        std::vector<Object *> sources;
        for(uint32_t id:sourceIds) {
            Object *source=findObject(id);
            if(!source || !source->active)return false;
            sources.push_back(source);
        }
        return issueGroupAttack(sources,*target)!=nullptr;
    }
    bool retryAttackForTesting(uint32_t id) {
        Object *o=findObject(id);if(!o || !o->attackTargetId)return false;
        retryAttackApproach(*o);return true;
    }
    bool canAttackTargetForTesting(
        uint32_t sourceId, uint32_t targetId) const {
        const Object *source = findObject(sourceId);
        const Object *target = findObject(targetId);
        return source && target &&
               canAttackTarget(*source, *target);
    }
    int attackModeForTesting(uint32_t spawnId) const {
        const Object *object = findObject(spawnId);
        return object ? int(object->attackMode) : -1;
    }
    void setAttackModeForTesting(uint32_t spawnId, int mode) {
        if (Object *o = findObject(spawnId)) o->attackMode = (AttackMode)mode;
    }
    size_t projectileCountForTesting() const { return flyingProjectiles_; }
    size_t registeredProjectilesForTesting() const { return projectiles_.size()-freeProjectileSlots_.size(); }
    int firstProjectileUnitForTesting() const { return projectileUnitForTesting(0); }
    int projectileUnitForTesting(size_t index) const {
        for (const auto &shot:projectiles_)
            if (shot.unit && shot.life==Projectile::Life::Flying && index--==0) return shot.unit->id;
        return -1;
    }
    bool attackShotPendingForTesting(
        uint32_t spawnId) const {
        const Object *object =
            findObject(spawnId);
        return object &&
               object->attackShotPending;
    }
    std::array<float,2> moveAnchorForTesting(uint32_t id) const {const auto *o=findObject(id);return o?std::array<float,2>{o->moveAnchorX,o->moveAnchorY}:std::array<float,2>{};}
    void updateSkirmishArmyForTesting(int player) {refreshVisibility();updateSkirmishArmy(player);}
    bool observedForTesting(int player,int x,int y) {refreshVisibility();return x>=0 && y>=0 && x<mapSize_ && y<mapSize_ && (observedTiles_[size_t(y)*mapSize_+x]&sharedSightMask(player));}
    uint32_t attackTargetForTesting(
        uint32_t spawnId) const {
        const Object *object =
            findObject(spawnId);
        return object
                   ? object->attackTargetId
                   : 0;
    }
    bool canAttackGroundForTesting(
        uint32_t spawnId) const {
        const Object *object =
            findObject(spawnId);
        return object &&
               canAttackGround(*object);
    }
    bool issueAttackGroundForTesting(
        uint32_t spawnId, float x, float y) {
        Object *object = findObject(spawnId);
        return object &&
               issueAttackGround(
                   *object, x, y);
    }
    int attackPursuitStateForTesting(uint32_t id) const {
        const auto *object=findObject(id);
        return object ? int(object->attackPursuit.phase) : 0;
    }
    std::array<float,2> attackPursuitGoalForTesting(uint32_t id) const {
        const auto *object=findObject(id);
        return object ? object->attackPursuit.goal : std::array<float,2>{};
    }
    bool attackGroundActiveForTesting(
        uint32_t spawnId) const {
        const Object *object =
            findObject(spawnId);
        return object &&
               object->attackGroundActive;
    }
    bool attackGroundCursorActiveForTesting() const {
        return attackGroundCursorActive_;
    }
    std::array<int,2> worldSoundMixForTesting(float x,float y) const {return worldSoundMix(x,y);}
    bool alarmActiveForTesting(uint32_t id) const { const auto *o=findObject(id); return o && o->alarmActive; }
    uint32_t repairTargetForTesting(uint32_t id) const { const auto *o=findObject(id); return o?o->repairTargetId:0; }
    int32_t garrisonContainerForTesting(uint32_t id) const { const auto *o=findObject(id); return o?o->garrisonedInId:-1; }
    bool issueUnloadForTesting(uint32_t id, float x, float y) {
        Object *unit = findObject(id);
        return unit && issueUnloadOrder(*unit, x, y);
    }
    const std::string &statusMessageForTesting() const { return statusMessage_; }
    bool unloadActiveForTesting(uint32_t id) const {
        const Object *unit = findObject(id);
        return unit && unit->unloadActive;
    }
    bool issuePatrolForTesting(
        uint32_t spawnId, float x, float y);
    bool issueGuardForTesting(
        uint32_t spawnId,
        uint32_t targetId);
    bool issueFollowForTesting(
        uint32_t spawnId,
        uint32_t targetId);
    bool stopUnitForTesting(uint32_t spawnId);
    bool patrolActiveForTesting(
        uint32_t spawnId) const {
        const Object *object =
            findObject(spawnId);
        return object &&
               object->patrolActive;
    }
    uint32_t guardTargetForTesting(
        uint32_t spawnId) const {
        const Object *object =
            findObject(spawnId);
        return object
                   ? object->guardTargetId
                   : 0;
    }
    uint32_t followTargetForTesting(
        uint32_t spawnId) const {
        const Object *object =
            findObject(spawnId);
        return object
                   ? object->followTargetId
                   : 0;
    }
    bool selectedCanAttackGroundForTesting() const {
        return selectedCanAttackGround();
    }
    int tileVisibilityForTesting(int x,int y) {refreshVisibility();return tileVisibility(x,y);}
    std::vector<uint32_t> visibleTargetsForTesting(int player,int cls) {refreshVisibility();return visibleTargets_.bucket(size_t(player-1),cls); }
    bool linkAnnexForTesting(uint32_t child, uint32_t parent) {
        Object *c=findObject(child), *p=findObject(parent);
        if (!c || !p || c==p || c->unit->type!=dat::UT_Building || p->unit->type!=dat::UT_Building) return false;
        bindBuildingAnnex(*c,parent);return true;
    }
    bool targetVisibleForTesting(int viewer, uint32_t id) const {
        const Object *o=findObject(id);return o && playerSeesTarget(viewer,*o);
    }
    bool objectVisibleForTesting(uint32_t id) const {const auto *o=findObject(id);return o && objectVisible(*o);}
    bool renderObjectVisibleForTesting(uint32_t id) const {const auto *o=findObject(id);return o && renderObjectVisible(*o);}
    bool renderPointVisibleForTesting(float x,float y) const {return renderPointVisible(x,y);}
    uint32_t rememberedAttackForTesting(uint32_t id) const {const auto *o=findObject(id);return o?o->rememberedAttackId:0;}
    bool rememberedForTesting(uint32_t id) {refreshVisibility();return rememberedObjects_.count(id)!=0;}
    float rememberedHitPointsForTesting(uint32_t id) {refreshVisibility();const auto it=rememberedObjects_.find(id);return it==rememberedObjects_.end()?-1:it->second.hitPoints;}
    void setInitiallyExploredForTesting(bool explored) {initiallyExplored_=explored;autoGather_={};visibleTiles_.clear();exploredTiles_.clear();observedTiles_.clear();rememberedObjects_.clear();rememberedPlayer_=0;}
    bool worldSoundVisibleForTesting(float x,float y) const {return worldSoundVisible(x,y);}
    void worldSoundForTesting(int sound,int player,float x,float y) {playWorldSound(sound,player,x,y);}
    float elevationForTesting(float x,float y) const {return elevationAt(x,y);}
    float minimumRangeForTesting(uint32_t id) const { const Object *o = findObject(id); return o ? minimumRange(*o) : -1.0f; }
    void clearSelectionForTesting() { clearSelection(); }
    int terrainAtForTesting(int x, int y) const { return terrainAt(x, y); }
    bool setTerrainForTesting(int x, int y, int terrain) {
        if (x < 0 || y < 0 || x >= mapSize_ ||
            y >= mapSize_ || terrain < 0 ||
            terrain > 255)
            return false;
        terrain_[(size_t)y * mapSize_ + x] =
            (uint8_t)terrain;
        coarsePathGrids_.clear();
        return true;
    }
    bool setCornerElevationForTesting(
        int x, int y, int elevation) {
        if (x < 0 || y < 0 || x > mapSize_ ||
            y > mapSize_ || elevation < 0 ||
            elevation > 255)
            return false;
        cornerElevation_[
            (size_t)y * (mapSize_ + 1) + x] =
            (uint8_t)elevation;
        buildTileElevation();
        return true;
    }
    std::array<float, 2>
    snappedBuildingPositionForTesting(
        int civilization, int unitId,
        float x, float y) const;
    bool placementValidForTesting(
        int civilization, int unitId,
        float x, float y);
    int placementFailureForTesting() const {
        return placementFailureCode_;
    }
    void setObjectResourceForTesting(uint32_t spawnId, float amount) {
        if (Object *o = findObject(spawnId)) o->resourceAmount = amount;
    }
    float foodReserveForTesting(uint32_t id) const {
        const auto *object=findObject(id);
        return object ? object->foodProducer.reserve : 0.f;
    }
    void setFoodReserveForTesting(uint32_t id,float reserve) {
        if(auto *object=findObject(id)) object->foodProducer.reserve=reserve;
    }
    int resourceDeathStateForTesting(uint32_t id) const {
        const auto *object=findObject(id);
        return object ? object->resourceDeathState : -1;
    }
    bool objectFelled(uint32_t spawnId) const {
        const Object *o = findObject(spawnId);
        return o && o->felled;
    }
    float objectHeightForTesting(uint32_t spawnId) const {
        const auto *object=findObject(spawnId);return object?object->heightAboveGround:0;
    }
    std::array<float,2> physicalPositionForTesting(uint32_t id) const {
        const auto *object=findObject(id);
        return object ? originalObjectPosition(*object) : std::array<float,2>{};
    }
    std::array<float, 2> objectPosition(
        uint32_t spawnId) const;
    bool technologyResearched(int player, int technologyId) const {
        return player >= 0 &&
               (size_t)player < researchedTechs_.size() &&
               researchedTechs_[(size_t)player].count(technologyId);
    }
    bool cancelProductionForTesting(uint32_t id) {
        auto *object=findObject(id);
        return object && cancelProductionItem(*object,0);
    }
    struct ResearchCost { int type,amount,flag; };
    std::array<ResearchCost,3> researchCostsForTesting(int player,const dat::Tech &tech) const {
        return researchCosts(player,tech);
    }
    float researchDurationForTesting(int player,const dat::Tech &tech) const {
        return researchDuration(player,tech);
    }
    std::array<dat::ResourceCost,3> unitCostsForTesting(int player,const dat::Unit &unit) const {
        return unitCosts(player,unit);
    }
    float unitTrainingTimeForTesting(int player,const dat::Unit &unit) const {
        return unitTrainingTime(player,unit);
    }
    void initializeCivilizationBonusesForTesting() {
        initializeCivilizationBonuses();
        refreshAllAutomaticTechnologies();
    }
    void invalidateUnitPrototypesForTesting() {
        for(size_t player=0;player<unitPrototypesReady_.size();++player) {
            const bool materialized=!unitPrototypes_[player].empty();
            unitPrototypesReady_[player]=false;
            if(materialized)ensureUnitPrototypes(int(player));
        }
    }
    const std::vector<int> &civilizationEffectsForTesting(int player) const {
        return civilizationEffects_.at(player);
    }
    const dat::Unit *unitPrototypeForTesting(int player,int id) const {
        return effectiveUnitForPlayer(player,findUnit(civilizationForPlayer(player),id));
    }
    int unitAttackForTesting(uint32_t id,int attackClass) const {
        const auto *object=findObject(id);
        if(!object)return 0;
        ensureUnitPrototypes(object->player);
        for(const auto &attack:object->unit->attacks)
            if(attack.cls==attackClass)return combatRowAmount(*object,attack,9);
        return 0;
    }
    int unitArmourForTesting(uint32_t id,int armourClass) const {
        const auto *object=findObject(id);bool present=false;
        return object?modifiedArmourAmount(*object,armourClass,present):0;
    }
    float playerAttributeForTesting(int player,int attribute) const {
        return playerAttribute(player,attribute);
    }
    std::vector<int> technologyOrderForTesting(int player) const {
        return player>0 && size_t(player)<researchedTechOrder_.size()
            ?researchedTechOrder_[size_t(player)]:std::vector<int>{};
    }
    float unitAttributeForTesting(uint32_t id,int attribute,float base) const {
        const auto *object=findObject(id);
        return object?modifiedUnitAttribute(*object,attribute,base):base;
    }
    float unitAttributeForTesting(int player,const dat::Unit &unit,int attribute,float base) const {
        Object candidate;candidate.unit=&unit;candidate.player=player;
        return modifiedUnitAttribute(candidate,attribute,base);
    }
    float unitSearchRadiusForTesting(int player,const dat::Unit &unit) const {
        return unitSearchRadius(player,unit);
    }
    bool researchTechnologyForTesting(
        int player, int technologyId) {
        return researchTechnology(
            player, technologyId);
    }
    bool technologyRequirementsMetForTesting(
        int player, int technologyId) const {
        if (technologyId < 0 ||
            (size_t)technologyId >=
                assets_.dat().techs.size())
            return false;
        return technologyRequirementsMet(
            player,
            assets_.dat().techs[
                (size_t)technologyId]);
    }
    bool fullTechTreeUnlocked() const {
        return fullTechTreeCheat_;
    }
    bool objectScreenPosition(uint32_t spawnId, int screenW, int screenH,
                              float &screenX, float &screenY) const;
    std::vector<MovingObjectInfo> movingObjects() const;

    static constexpr int kTileHalfW = 48;
    static constexpr int kTileHalfH = 24;

private:
    bool initGeneratedMap(uint32_t seed, int mapSize, std::string *err, int humanCiv, int aiCiv, bool quietSandbox);
    bool initScenario(const Scenario &scenario, std::string *err, bool rmsCompletionOrder,
                      const uint32_t *postRmsRandomState = nullptr, uint32_t initialRandomState = 1);
    bool initializeStartingAge(int player,int rawAge);
    enum class State : uint8_t {
        Idle,
        Walk,
        Attack,
        Build,
        Gather,
        Repair,
        Heal,
        Convert,
    };
    enum class CursorMode : uint8_t {
        Normal,
        Attack,
        Garrison,
        ContextWork,
        ContextGather,
        ContextDeposit,
        ContextBuild,
        ContextRepair,
        RepairCommand,
        Heal,
        Convert,
        Guard,
        Follow,
        AttackGround,
        Placement,
        GatherPoint,
    };
    enum class ActionMenuTab : uint8_t {
        Units,
        Research,
        Commands,
        Stances,
        Economy,
        Military,
        Defense,
    };
    enum class FormationType : uint8_t { Line, Box, Staggered, Flank };
    enum class AttackMode : uint8_t {
        Aggressive,
        Defensive,
        StandGround,
        Passive,
    };
    enum class UnitCommand : uint8_t {
        Stop,
        Heal,
        Convert,
        Patrol,
        Guard,
        Follow,
        AttackGround,
        Unload,
        DropHolocron,
    };

    struct ProductionItem {
        const dat::Unit *unit = nullptr;
        int technologyId = -1;
        float duration = 0;
        float reservedPopulation = -1.f;
        bool researchStarted = false;
    };

    struct UnitPrototype;
    static constexpr uint32_t kPatrolScanIntervalMs = 2000;

    enum class DeathMode { Normal, WithoutRemains, Remove };
    struct MonumentAction {
        enum class Stage { Foundation, Construction, Countdown };
        Stage stage=Stage::Foundation;
        float remaining=0.f;
        bool warned100=false, warned50=false, extended=false;
        bool receivedConstructionWork=false;
    };
    struct Object {
        std::optional<MonumentAction> monument;
        const dat::Unit *unit = nullptr;
        std::shared_ptr<const UnitPrototype> privatePrototype; // Original converted actor-owned master.
        std::shared_ptr<const UnitPrototype> privateJobPrototype; // Native split worker-role adapter.
        const dat::Unit *gateClosedUnit = nullptr;
        const dat::Unit *gateOpenUnit = nullptr;
        const dat::Unit *gateEndUnit = nullptr;
        std::deque<ProductionItem> productionQueue;
        int player = 0; // 0 = gaia
        uint8_t visualCivilization = 0;
        float x = 0, y = 0;
        float heightAboveGround = 0;
        float facing = 0; // radians, 0 = +x world axis
        State state = State::Idle;
        float animTime = 0;
        float cannonTransformWork = -1.f;
        bool cannonAwaitingDeployment = false;
        uint32_t cannonTarget = 0;
        float initialIdleDelay = 0;
        float stateTime = 0;
        float targetX = 0, targetY = 0;
        float hitPoints = 1, maxHitPoints = 1;
        float recoveryTime = 0;
        float shieldPoints = 0, maxShieldPoints = 0, shieldUpdateTime = 0;
        bool isAttackMarker() const { return unit && unit->id==112 && unit->type==dat::UT_EyeCandy; }
        bool dyingMonument() const {
            return !active && unit && unit->id==276 && (dyingTime>0.f || resourceDeathState==5);
        }
        bool revealsMonumentSite() const {
            return monument && monument->stage!=MonumentAction::Stage::Foundation;
        }
        bool providesSight() const {
            return (active && !hidden && garrisonedInId<0 && unit && (hitPoints>0 || isAttackMarker())) || dyingMonument();
        }
        float resourceAmount = 0;
        struct FoodProducer {
            const dat::Task *task = nullptr;
            float reserve = 0;
            enum State { Pending, Restarting, Finite, Unlimited, Exhausted } state = Pending;
        } foodProducer;
        float remainingFood() const { return resourceAmount + foodProducer.reserve; }
        float carriedAmount = 0;
        // Resources of other types kept when a worker switches jobs; a drop
        // site that accepts them takes them along with the carried load.
        std::array<float, 4> stash{};
        int resourceType = -1;
        int carriedResourceType = -1;
        std::vector<std::array<float, 2>> path;
        size_t pathIndex = 0;
        double registeredAt = 0, pathCreatedAt = 0, lastWaypointMoveAt = 0;
        double waypointYieldAt = -1, waypointResumeAt = -1;
        size_t explorationContactEnd=0;
        uint32_t waypointYieldTo = 0, waypointBypassPeer = 0;
        enum class YieldStage { Waiting, IntegratePrediction, HoldThroughResume, Refreshed, Resumed };
        YieldStage waypointYieldStage=YieldStage::Waiting;
        float blockedTime = 0;
        float moveRetryTime = 0;
        float moveStallTime = 0;
        float moveBestDistance = 0;
        float moveSpeedLimit = 0;
        float attackCooldown = 0;
        std::vector<std::pair<uint32_t,double>> targetExclusions;
        float attackRepathTime = 0;
        float attackApproachAngle = 0;
        float attackApproachDistance = 0;
        float attackStallTime = 0;
        float attackBestDistance = 0;
        float autoAcquireTime = 0;
        GenieTroopIdleClock idleAcquisition;
        uint32_t attackTargetId = 0;
        uint32_t rememberedAttackId=0;
        float attackLastSeenX=0,attackLastSeenY=0;
        std::optional<std::array<float,2>> attackOrderPoint;
        std::array<float,3> attackRangeCheckPoint{};
        uint32_t moveGroupId = 0;
        uint8_t attackSlotRetries = 0;
        uint8_t moveSpreadRetries = 0;
        struct AttackPursuit {
            enum class Phase : uint8_t { None, Arrived=1, Planning=3, Following=4, Failed=13 };
            Phase phase = Phase::None;
            std::array<float,2> goal{};
            int movingGraphic = -1;
        } attackPursuit;
        bool attackChildRefresh = false;
        enum class AirAttackStep : uint8_t {
            Move, Turn, Wait, PointPlan, PointSearch, PointMove
        };
        AirAttackStep airAttackStep = AirAttackStep::Move;
        int airPathWaitVisits = 0;
        float homeX = 0, homeY = 0;
        float moveAnchorX = 0, moveAnchorY = 0;
        AttackMode attackMode = AttackMode::Aggressive;
        bool holdsArtilleryPosition() const {
            return attackMode == AttackMode::StandGround && unit->cls == 32;
        }
        bool attackAutomatic = false;
        uint8_t attackOrderPriority = 100;
        unsigned pendingTrooperDistanceChecks = 0;
        uint32_t trooperRetreatTarget = 0;
        uint32_t pendingTrooperMinimumTarget = 0;
        bool retreatingBelowMinimumRange = false;
        struct AttackerEvent { uint32_t attackerId; bool released; bool artilleryWarning; unsigned earlierDistanceChecks; };
        std::vector<uint32_t> actorAttackers;
        std::vector<AttackerEvent> pendingActorAttackEvents;
        bool actorUnderAttack = false;
        bool attackCommandActive = false;
        bool attackShotPending = false;
        enum class AttackRecovery : uint8_t { None, Starting, StartingNewSprite, Firing, Reloading, RejectedRestore, MinimumRangeRetry };
        AttackRecovery attackRecovery=AttackRecovery::None;
        bool attackGroundActive = false;
        float attackGroundX = 0;
        float attackGroundY = 0;
        struct ShelteredWork {
            uint32_t gather=0, build=0, repair=0, dropOff=0;
            float x=0, y=0;
            bool valid=false, manualDropOff=false, bellRecall=false;
            uint32_t shelter=0;
            bool pointMove=false;
        } shelteredWork;
        ShelteredWork interruptedWorkOrder() const {
            if (garrisonTargetId) {
                auto work=shelteredWork;
                work.shelter=garrisonTargetId;
                return work;
            }
            if (pointMovement.independentPlayerOrder) {
                ShelteredWork work;
                work.x=pointMovement.destinationX;
                work.y=pointMovement.destinationY;
                work.valid=true;
                work.pointMove=true;
                return work;
            }
            return {gatherTargetId, constructionTargetId, 0, dropOffTargetId, x, y,
                    bool(gatherTargetId || constructionTargetId || dropOffTargetId), manualDropOff};
        }
        bool alarmActive = false;
        bool pendingBuildingDestruction = false;
        bool countDroidDeath = true;
        bool criticalGarrisonCleared = false;
        bool unloadActive = false;
        std::array<float,2> unloadTerrainTarget{};
        bool patrolActive = false;
        uint32_t patrolScanRemainingMs = kPatrolScanIntervalMs;
        bool patrolTowardEnd = true;
        float patrolStartX = 0;
        float patrolStartY = 0;
        float patrolEndX = 0;
        float patrolEndY = 0;
        uint32_t healTargetId = 0; // owned action target; change through setHealTarget
        bool healApproachRefresh = false;
        uint32_t conversionTargetId = 0;
        struct TradeRoute {
            const dat::Task *task=nullptr;
            uint32_t partner=0, home=0;
            enum class Leg { Outbound, Pickup, Returning, Delivered } leg=Leg::Outbound;
            std::array<float,2> origin{};
            float retry=0.f;
        };
        std::optional<TradeRoute> trade;
        uint32_t holocronTargetId = 0;
        enum class HolocronPhase { Approach, Ready, Retry, Rejected };
        HolocronPhase holocronPhase = HolocronPhase::Approach;
        float holocronRetry = 0.f;
        std::vector<uint32_t> pendingConversionThreats;
        std::vector<uint32_t> escapeThreats;
        std::vector<uint32_t> pendingWorkerHelp, reportedWorkerAttackers;
        std::vector<uint32_t> pendingWorkerProjectileWarnings;
        uint32_t workerCounterTarget = 0;
        bool workInterruptedByThreat = false;
        bool workerHadMotion = false;
        float conversionCharge = 100;
        float conversionRange = 0;
        float conversionLastSeenX = 0, conversionLastSeenY = 0;
        GenieConversionClock conversionClock;
        GenieOrientation orientation;
        enum class ConversionPhase : uint8_t { None, Approach, Orient, Pulse, BeginApproach };
        ConversionPhase conversionPhase = ConversionPhase::None;
        uint32_t guardTargetId = 0;
        uint32_t followTargetId = 0;
        float followRange = 0;
        std::array<float,2> followPosition{};
        bool moveGoalActive = false;
        enum class HerdMove : uint8_t { None, Install, Choose, Prepare, LocalPath, RegionPath, Following, AtDepot, RetryDepot, DepotPrediction };
        HerdMove herdMove = HerdMove::None;
        using SteeringWaypoint = GenieSteeringWaypoint;
        std::vector<SteeringWaypoint> pathSteering;
        std::optional<std::array<float,2>> herdRegionEndpoint;
        std::optional<GenieGroundMotion> herdDepotMotion;
        bool herdHeadingPrepared = false;
        std::optional<std::array<float,2>> resumedGatherHeading;
        std::vector<std::array<float,2>> retainedRegionGoals;
        bool gatherRouteClipped = false;
        bool partialGatherReturn = false;
        bool regionStepAdmitted = false;
        float regionRetryAt = -1.f;
        int regionRetriesLeft = 0;
        bool movingObstruction = false;
        std::array<float,2> herdDepotDirection{};
        float herdCheckRemaining = 0.f;
        bool herdActionInstalled = false;
        bool pendingHerdOwnerReset = false;
        bool wander = false;
        bool drawShadows = true;
        bool active = true;
        bool hidden = false;
        bool draw = true;
        bool locked = false;
        bool gate = false;
        bool underConstruction = false;
        int aiBuildRequestSequence=-1;
        bool manualDropOff = false;
        bool selected = false;
        bool triggerAddressable = true;
        std::optional<uint16_t> rescueSight; // Previous direct viewers until first rescue.
        float flashTime = 0;
        float gateOpenAmount = 0;
        float gateCloseTimer = 0;
        enum class PredatorSnapshot : uint8_t { Current, Refresh, AwaitOwner };
        PredatorSnapshot predatorSnapshot = PredatorSnapshot::Current;
        bool predatorAttackCompleted = false;
        std::vector<uint32_t> huntingAttackers;
        struct HuntEvent {
            uint32_t attackerId;
            bool released;
        };
        std::vector<HuntEvent> pendingHuntEvents;
        uint32_t attackChildReference = 0;
        bool localAttackRoute = false;
        uint32_t gatherPrimaryReference = 0;
        uint32_t gatherSecondaryReference = 0;
        uint32_t gatherChildReference = 0;
        uint32_t gatherPursuitReference = 0;
        uint8_t taskReferences = 0;
        uint8_t healingAssignments = 0;
        uint8_t updateList = 0; // actual membership: primary, sleep, auxiliary
        bool buildingFrozen = false;
        bool sleepRequested = false;
        bool pendingSleep = false;
        bool auxiliaryUpdate = false;
        int updateOwner = -1;
        size_t updateSlot = GenieUpdateList::npos;
        size_t mapTile = GenieUpdateList::npos, tileMemberSlot = GenieUpdateList::npos;
        uint8_t resourceDeathState = 0;
        int16_t resourceDeathFrame = -1; // Per-frame sprite clock for a dying resource.
        bool fellingPending = false;
        bool dyingSoundPlayed = false;
        bool felled = false; // carbon tree cut down, still holding resources
        // Hunted/slaughtered animals leave a carcass object holding their food,
        // which decays at the animal's resource decay rate (per second).
        // A worker keeps the look and title of its last job (builder, ore
        // miner, ...) until given a different one, like the original's
        // variant units.
        const dat::Unit *jobUnit = nullptr;
        int jobKind = 0; // 0 none, 1 builder, 2 repairer, 10 + resource type
        std::array<size_t,2> gateRangeParts{GenieUpdateList::npos,GenieUpdateList::npos};
        uint32_t annexParentId = 0; // gate posts: the gate they belong to
        uint32_t carcassId = 0;   // on the dead animal: its carcass
        int carcassClass = -1;    // on a carcass: the animal's class
        float carcassDecay = 0.0f;
        float carcassHidden = 0.0f; // not drawn while the dying animation plays
        float huntTimer = 0.0f;
        std::optional<std::array<float,2>> herdWaitPosition;
        uint32_t resourceWorkTargetId = 0;
        float resourceWorkTime = 0.0f;
        uint8_t resourcePreparationState = 0;
        double gatherOrderIssuedAt = -1;
        static constexpr uint8_t gatherOrderReleasePending=19;
        enum LostGatherPhase : uint8_t {
            LostTargetPending=24, LostTargetMove, LostTargetArrived, LostTargetSearch,
            InterruptedHuntPending=30, InterruptedHuntMove, InterruptedHuntWait
        };
        bool movingToFieldPosition() const {
            return resourcePreparationState==4 && fieldWork.interval>=0.f && !pathGoalId &&
                   gatherTargetId && gatherTargetId==resourceWorkTargetId;
        }
        bool movingToLostGatherPoint() const {
            return resourcePreparationState==LostTargetMove || resourcePreparationState==InterruptedHuntMove;
        }
        bool interruptedHunt() const {
            return resourcePreparationState>=InterruptedHuntPending && resourcePreparationState<=InterruptedHuntWait;
        }
        bool followingLostGatherTarget() const {
            return (resourcePreparationState>=LostTargetPending && resourcePreparationState<=LostTargetSearch) || interruptedHunt();
        }
        bool hasEconomicGatherTask() const {
            return gatherTargetId || dropOffTargetId || resourcePreparationState==gatherOrderReleasePending || followingLostGatherTarget();
        }
        int16_t retainedGatherGraphic = -1;
        std::optional<GenieGroundMotion> fellingMotion;
        GenieWorkAttackState workAttack;
        int meleeCycleGraphic = -1;
        float damageSoundTime = 0.0f; // next fire/damage graphic sound
        uint8_t pendingFoundation = 255; // Deferred original RMS building terrain.
        int farmStage = -1; // farm terrain applied: 0 build, 1 grown, 2 dead
        std::vector<uint8_t> farmUnderlay; // terrain under a farm foundation
        GenieFieldWork fieldWork;
        GenieMovementAction pointMovement;
        GenieTacticalMovementAction tacticalMovement;
        std::optional<GenieExploreAction> exploration;
        GenieExploreHistory explorationHistory;
        GenieMovementAction explorationChild;
        bool explorationPathPending = false;
        bool explorationPeerRetry = false;
        int explorationRetriesLeft = -1; // A clipped coarse route owns a retry budget.
        float explorationRetryWait = 0.f;
        bool explorationWaypointSnap = false;
        uint32_t pathGoalId = 0;      // object approached (region goal), 0 = point
        float pathGoalClearance = 0;
        uint8_t repathCount = 0;
        float detourTime = 0;
        float approachRetry = 0;
        // Gather (rally) point, command 0x78: building +0x214..0x228.
        bool rallyActive = false;
        float rallyX = 0, rallyY = 0;
        uint32_t rallyTargetId = 0;
        // Slots already discharged in the current garrison volley (0x55be20).
        bool pendingMovementFailure=false;
        enum class VolleyExit { None, AttackFailed, RetryMove };
        VolleyExit volleyExit = VolleyExit::None;
        std::optional<float> occupiedVolley; // Original instance +1b0 while occupied.
        int volleyFired = 0;
        // Marching formation (group update 0x47e780): the group this unit
        // marches with, its steering speed and re-path throttle.
        // Last resource worked, so the worker can move on to the same kind
        // nearby when it runs out.
        int lastGatherClass = -1, lastGatherType = -1;
        float lastGatherX = 0, lastGatherY = 0;
        uint32_t marchGroupId = 0;
        float marchSpeed = 0;
        float marchRepath = 0;
        uint32_t blockerId = 0;     // unit that blocked the last step
        float productionRemaining = 0;
        int8_t productionBlockResource = -1;
        float constructionRemaining = 0;
        bool awaitingResourceRemoval() const {
            return resourceDeathState==7 || resourceDeathState==8;
        }
        bool retainsStaticObstruction() const {
            return awaitingResourceRemoval() && unit->speed==0.f && unit->obstructionType!=0;
        }
        bool awaitingConstructionWork() const {
            return underConstruction && constructionRemaining==constructionTotal;
        }
        float constructionTotal = 0;
        uint32_t constructionBuilderId = 0;
        bool builderPathPending = false;
        float foundationClearRetry = 0.f;
        int pendingBuildGraphic = -1;
        unsigned pendingBuildCompletions = 0;
        uint32_t constructionTargetId = 0; // owned action target
        uint32_t gatherTargetId = 0;
        uint32_t dropOffTargetId = 0;
        uint32_t repairTargetId = 0; // owned action target
        std::array<float,2> repairWorkPoint{};
        uint32_t garrisonTargetId = 0;
        // 403668 retries immediately once, then waits one second after each failed approach.
        std::optional<float> garrisonRetryDelay;
        enum class NavalPickupApproach { None, Planning, Moving, Arrived, Waiting };
        NavalPickupApproach navalPickupApproach = NavalPickupApproach::None;
        GenieMovementAction navalPickupMove;
        uint32_t spawnId = 0;
        int32_t garrisonedInId = -1;
        std::optional<DeathMode> containerDeath;
        bool scenarioKill = false;
        float dyingTime = 0.f;
        int storedHolocrons = 0;
        uint32_t lastGarrisonUpdateMs = 0;
        int powerOverlay = -1,shieldFieldGraphic = -1;
        float powerOverlayTime = 0;
        float powerOverlayDelay = 0;
        uint16_t powerOverlayFrame = 0;
        uint16_t initialFrame = 0;
    };

    enum class AiTruth : uint8_t {
        False,
        True,
        Unknown,
    };

    struct AiPlayerState {
        struct KnownMilitaryObject {
            int32_t id=-1;
            int owner=0;
            std::array<uint8_t,3> position{};
        };
        AiProgram program;
        AiResourceKnowledge resourceKnowledge;
        AiEconomyState economy;
        AiKnownCategoryMemory knownCategoryMemory;
        AiBuildAttemptLatch buildAttempt;
        AiBuildRequestQueue buildRequests;
        AiBuildSearch buildSearch;
        bool militaryUpdateDue=false;
        int tacticalPhase=0;
        int nextBuildRequestSequence=0;
        size_t wallSurveyIndex=0;
        std::array<std::optional<uint32_t>,10> lastTrainingProducer{};
        AiBuildPositions buildPositions;
        struct MatchedPlayer {int owner,rule;};
        int evaluatingRule=-1;
        std::unordered_map<int,MatchedPlayer> matchedPlayers;
        std::vector<KnownMilitaryObject> militaryKnownObjects;
        std::vector<uint8_t> explorationInformation, explorationObserved;
        std::optional<uint32_t> explorationRevisitTime;
        std::array<AiAttackMemoryQuarter,16> explorationQuarters{};
        std::vector<uint32_t> processedAttackMemoryVictims;
        AiTownAttackMemory townAttack;
        uint8_t missileDodgeSuppression = 100;
        uint8_t distanceMaintenanceSuppression = 100;
        std::unordered_map<int32_t,size_t> militaryKnownSlots;
        std::vector<int32_t> militarySoldiers;
        std::vector<int32_t> militaryHomes;
        std::vector<AiMilitaryGatherGroup> militaryGroups;
        AiMilitaryReadinessPass militaryReadiness,airReadiness;
        AiMilitaryPlanningPass landPlanning,airPlanning;
        AiMilitaryPhaseCycle militaryCycle;
        int32_t nextMilitaryGroup=1;
        std::unordered_map<int, int> goals;
        int goalValue(int id) const {
            const auto found = goals.find(id);
            if (found != goals.end()) return found->second;
            // 58368a initializes the original 75 slots. Extended native slots default to zero.
            return id >= 1 && id <= 75 ? -1 : 0;
        }
        std::map<int, double> timers;
        // Verified fresh profile events run before the original's first PER evaluation.
        std::unordered_map<int, int> strategicNumbers = {
            {0,34}, {2,66}, {4,2}, {16,4}, {17,4}, {26,10}, {27,10}, {34,50}, {36,0}, {40,0}, {41,4}, {227,75}, {230,20}, {42,0}, {43,1}, {66,0}, {74,20}, {76,15}, {86,25}, {87,100}, {98,1}, {106,-1}, {107,-1}, {108,-1}, {118,0}, {120,0}, {143,1}, {162,2}, {167,2}, {168,50}, {226,0}
        };
        std::unordered_set<std::string>
            warnedFacts;
        std::unordered_set<std::string>
            warnedActions;
        uint32_t updateCount = 0;
        bool firstEvaluation = true;
        float economyTime = 0.0f;
        float ageTime = 0.0f;
        int age = 1;
        int scoutGoal=-1;
        bool scoutRevisit=false, assaultStarted=false;
        float scoutGoalTime=0;
        std::map<int,float> scoutRetryAfter;
        bool loaded = false;
        bool scripted = false;
    };

    struct Projectile {
        enum class Life { Flying, Impact, Dying, Expired, Removing, Removed };
        Life life=Life::Flying;
        size_t ownerSlot=GenieUpdateList::npos;
        const dat::Unit *unit = nullptr;
        int player = 0;
        float x = 0, y = 0, z = 0;
        std::array<float,3> launchDirection{};
        float distanceLeft=0,maximumTravel=0,travelled=0;
        float arcVelocity=0,arcAcceleration=0;
        uint8_t hitMode=0;
        float targetZ = 0;
        float facing = 0;
        float animTime = 0;
        uint32_t targetId = 0;
        uint32_t sourceId = 0;
        // 55c0c0 keeps the shooter ID for attribution but a secondary master
        // supplies its own attack and accuracy to action 8.
        bool usesProjectileAttack = false;
        std::shared_ptr<const UnitPrototype> orphanedWeapon;
    };

    struct Remains {
        uint32_t farmId = 0;
        size_t farmSlot = 0;
        const dat::Unit *deadUnit = nullptr;
        int dyingGraphic = -1;
        int player = 0;
        float x = 0, y = 0;
        float facing = 0;
        float age = 0;
        float dyingDuration = 0;
        float remainsDuration = 0;
        bool drawShadows = true;
    };

    struct TriggerRuntime {
        enum State { Inactive, Active, Completed, Invalid } state = Inactive;
        bool fired = false;
        int64_t elapsed = 0;
    };

    struct PathGridCache {
        int terrainRestriction = -1;
        bool air = false;
        float radius = 0;
        uint32_t ignoredObstacle = UINT32_MAX;
        int player = -1;
        TilePathfinder finder;
    };

    struct Instruction {
        std::string text;
        std::string sound;
        float duration = 0;
        int player = -1;
    };

    void generateTerrain(int size);
    void buildTileElevation();
    void spawnBase(int player, int civ, char civLetter, float cx, float cy);
    const dat::Unit *findUnit(int civ, const std::string &name) const;
    const dat::Unit *findUnit(int civ, int id) const;
    Object *spawn(int civ, const std::string &name, int player, float x, float y, float facing);
    void registerObjectUpdate(size_t index);
    void unregisterObjectUpdate(Object &object);
    void setObjectOwner(Object &object, int player);
    bool canTransferConvertedObject(const Object &object,int player) const;
    void transferObjectPrototype(Object &object, int player);
    bool transferConvertedObject(Object &object,int player);
    bool prepareConvertedWorkerRole(Object &worker,const dat::Unit *role);
    GenieUpdateList &objectUpdateList(int owner, uint8_t list);
    void wakeObject(Object &object);
    void setBuildingFrozen(Object &object, bool frozen);
    void setTaskReference(uint32_t &slot, uint32_t target);
    bool beginCannonTransform(Object &cannon, Object *target = nullptr);
    bool updateCannonTransform(Object &cannon, float dt);
    void activateDeployedCannonAttack(Object &cannon);
    void queueHuntAttackerRelease(Object &prey, uint32_t attackerId);
    void setAttackTarget(Object &source, uint32_t target);
    void setAttackChildTarget(Object &source,uint32_t target);
    std::array<float,3> attackRangeCheckPosition(const Object &target) const;
    void setGatherChildTarget(Object &worker, uint32_t target);
    void setGatherTarget(Object &worker, uint32_t target);
    void setDropOffTarget(Object &worker, uint32_t target);
    Object *addObject(const dat::Unit *unit, int player, float x, float y, float facing,
                      uint32_t spawnId, uint16_t initialFrame = 0, bool hidden = false,
                      int32_t garrisonedInId = -1, bool triggerAddressable = true,
                      size_t reusableSlot = GenieUpdateList::npos);
    void bindBuildingAnnex(Object &part,uint32_t parentId,size_t slot=GenieUpdateList::npos);
    Object *findObject(uint32_t spawnId);
    bool isFlatFootprint(const Object &object) const;
    const dat::Unit *workerTaskUnit(const Object &worker,int action,int targetClass=-1,int targetId=-1) const;
    const dat::Unit *repairerUnit(const Object &worker) const;
    enum class PickMode { Inspect, Gather, Follow };
    Object *objectAtScreenRaw(float screenX, float screenY, int screenW, int screenH, PickMode mode);
    void applyBlast(const Object &source,uint32_t attackerId,float x,float y,
                    const Object *intendedTarget,const Object *excludedTarget);
    void applyContactDamage(const Object &source,uint32_t attackerId,Object *target,
                            float x,float y,float strength);
    float minimumRange(const Object &source) const;
    bool isLiveAnimal(const Object &object) const;
    int gatherClass(const Object &target) const {
        return target.carcassClass >= 0 ? target.carcassClass : (target.unit ? target.unit->cls : -1);
    }
    bool hasAnyGarrisonTask(const Object &unit) const;
    const dat::Task *garrisonTask(const Object &unit, const Object &container) const;
    std::optional<std::array<float,2>> boardingBeach(const Object &passenger,const Object &ship) const;
    std::optional<std::array<float,2>> orderCarrierPickup(const Object &passenger,Object &carrier);
    bool isTransport(const Object &object) const;
    bool isFoodProcessingCenter(const Object &building) const;
    bool queueFarmReseed(const Object &building, const dat::Unit &farm);
    void playInterfaceFeedback(int soundId);
    void showCannotDo(int languageId, const std::string &fallback);
    void showResourceShortage(int resourceType);
    int carryTypeForSite(const Object &worker) const;
    bool siteAcceptsType(const Object &worker, const Object &building, int type) const;
    bool hasCarry(const Object &worker) const;
    void creditCarriedLoad(Object &worker);
    bool depositAt(Object &worker, const Object &building);

    bool retainCurrentTargetOnHit(const Object &object) const;
    bool footprintContainsScreen(const Object &object, float screenX, float screenY,
                                 int screenW, int screenH) const;
    void updateFoodProduction(Object &building,float dt);
    void syncFarmTerrain(Object &farm, bool dying = false);
    float playerAttribute(int player, int attribute) const;
    const Object *findObject(uint32_t spawnId) const;
    int civilizationForPlayer(int player) const;
    void rebuildAdjacency();
    void classifyObject(size_t index);
    void rebuildObjectClassification();
    bool configureGate(Object &object);
    bool gateBlocks(const Object &gate, const Object &mover) const;
    void rebuildMobileOccupancy();
    bool pollHolocron(Object &relic);
    int livestockCaptor(const Object &livestock) const;
    std::optional<std::array<float,2>> originalHerdApproachBend(const Object &source, const Object &goal,
                                                         float &endX, float &endY) const;
    std::pair<const Object *,float> livestockHome(const Object &animal) const;
    void updateWildlifeWander(Object &animal);
    bool fleeFromThreats(Object &actor,const std::vector<uint32_t> &attackers);
    void issueEscapeMove(Object &actor, std::array<float,2> toward, float distance);
    void requestWorkerHelp(Object &worker,Object &attacker);
    bool advanceHerdMovement(Object &animal, float dt);
    static float objectEdgeDistance(const Object &a,const Object &b);
    std::vector<std::array<float,2>> localObjectMovePath(const Object &worker,
        std::array<float,2> from, std::array<float,2> to, const Object &target,float range,const std::vector<uint32_t> &contacts={},bool clipped=false,
        std::vector<Object::SteeringWaypoint> *steering=nullptr) const;
    void tryLocalAttackRoute(Object &source,const Object &target,float range);
    bool beginTargetApproach(Object &mover,const Object &target,float range);
    bool beginLivestockApproach(Object &worker,const Object &animal,float range);
    std::vector<std::array<float,2>> objectRegionWaypoints(const Object &mover,const Object &target,float range,bool keepClipped=false);
    std::array<float,2> originalObjectPosition(const Object &object,std::array<float,2> from) const;
    std::array<float,2> originalObjectPosition(const Object &object) const {
        return originalObjectPosition(object,{object.x,object.y});
    }
    std::array<float,2> projectPathWaypoint(std::array<float,2> original,
                                             std::vector<Object::SteeringWaypoint> *steering) const;
    std::vector<std::array<float,2>> shortObjectApproachPath(const Object &worker,const Object &target,
        std::vector<Object::SteeringWaypoint> *steering=nullptr) const;
    std::vector<std::array<float,2>> targetRegionLeg(const Object &mover,std::array<float,2> from,
        std::array<float,2> goal,const Object &target,float range,const std::vector<uint32_t> &contacts={},
        std::vector<Object::SteeringWaypoint> *steering=nullptr);
    bool refineTargetRegionLeg(Object &mover,const Object &target,std::array<float,2> from,const std::vector<uint32_t> &contacts={},bool requireProgress=false);
    void setMovementPosition(Object &mover,float x,float y);
    bool integrateYieldedGatherStep(Object &worker,float dt);
    bool resumeGatherMovement(Object &worker,const Object *peer,float dt);
    bool gatherPointOccupied(const Object &worker, const Object &peer) const;
    bool canReachLocalForage(const Object &worker,const Object &resource) const;
    bool beginGatherContactApproach(Object &worker,const Object &target,uint8_t phase,float range,bool tryFast=true,const Object *admittedPeer=nullptr);
    bool beginCarcassRegionApproach(Object &worker,const Object &carcass,float range);
    bool installCarcassRegionLeg(Object &worker,const Object &carcass,
                                std::vector<std::array<float,2>> goals,float range);
    const CoarsePathGrid &coarsePathGrid(const Object &mover);
    std::optional<std::array<float,2>> localStaticBypass(const Object &mover,
        std::array<float,2> from, std::array<float,2> to) const;
    void pruneCoarsePath(const Object &mover,std::vector<std::array<float,2>> &path) const;
    std::optional<std::array<float,2>> localExploreContact(const Object &scout, std::array<float,2> from,
                                                            std::array<float,2> goal, const Object &target) const;
    std::array<float,2> localExploreCorner(const Object &scout,std::array<float,2> from,
                                           std::array<float,2> turn,std::array<float,2> to) const;
    bool findLocalExplorePath(const Object &scout,float targetX,float targetY,
                              std::vector<std::array<float,2>> &path) const;
    const Object *staticObjectAtPoint(const Object &object,float x,float y) const;
    std::vector<std::array<float,2>> wildlifeRegionPath(const Object &object,std::array<float,2> start,
                                                       std::array<float,2> goal);
    bool refineWildlifePointPath(Object &object,std::array<float,2> to,const Object *occupied);
    bool refineMobileContactLeg(Object &mover,std::array<float,2> from,const Object &peer);
    void refineExploreWaypoint(Object &scout,bool requestPath);
    std::vector<std::array<float,2>> pointTileWaypoints(const Object &mover,std::array<float,2> from,std::array<float,2> to);
    std::vector<std::array<float,2>> exploreTileLeg(Object &scout,std::array<float,2> from,std::array<float,2> to);
    bool installExplorePath(Object &scout,float targetX,float targetY,bool blockedGoal);
    std::vector<std::array<float,4>> localObstacleBounds(const Object &mover,
        std::array<int,4> tiles, bool includeMobile, float margin=0.f,
        const Object *excluded=nullptr, std::vector<std::array<float,4>> *tileBlocks=nullptr,
        const std::vector<uint32_t> &contacts={},std::vector<std::array<float,4>> *expanded=nullptr) const;
    LocalPocketSearch localContactPath(const Object &mover,
        std::array<float,2> from,std::array<float,2> goal,const Object *target,float range,
        const std::vector<uint32_t> &contacts,const Object *excluded,
        std::vector<Object::SteeringWaypoint> *steering=nullptr,bool blockedWaypoint=false,
        std::optional<LocalApproachStart> terrainFaces={}) const;
    std::vector<std::array<float,2>> localObjectContactPath(const Object &mover,
        std::array<float,2> from, std::array<float,2> goal, const Object &target, float range,
        const std::vector<uint32_t> &contacts={},
        std::vector<Object::SteeringWaypoint> *steering=nullptr) const;
    std::vector<std::array<float,2>> objectTileTurns(const Object &mover,const Object &target,
        std::array<float,2> start,std::array<int,2> terminal);
    void yieldMovingPeer(Object &peer,uint32_t mover);
    bool hasOtherStaticContact(const Object &mover, const std::array<float,2> &from,
                               const std::array<float,2> &to, const Object &target) const;
    bool hasOtherMobileContact(const Object &mover,float x,float y,const Object *target=nullptr) const;
    bool skipContactedHerdWaypoints(Object &animal,const Object &depot,float step);
    bool admitSharedDepotStep(Object &animal,std::array<float,2> direction,float step,
                              const GenieGroundMotion *prediction=nullptr);
    void integrateSharedDepotStep(Object &animal,float dt);
    bool refineFoundationRegionLeg(Object &worker);
    enum class RegionReplan { Contact, Retry, ResumeGather };
    bool replanRegionLeg(Object &mover,float x,float y,float aheadX,float aheadY,
                         RegionReplan reason=RegionReplan::Contact,bool pursuingLivestock=false);
    std::pair<std::array<float,2>,std::array<float,2>> originalMotionWaypoints(const Object &animal) const;
    bool installHerdRegionPath(Object &animal,const Object &home);
    void captureLivestockHerd(Object &first, int player);
    void updateTriggers(float dt);
    bool conditionMet(const ScenarioCondition &condition, size_t triggerId);
    void executeEffect(const ScenarioEffect &effect);
    void taskScenarioObject(Object &actor, Object &target, std::optional<std::array<float,2>> orderPoint);
    void approachTaskObject(Object &actor, Object &target);
    void setTriggerState(size_t id, TriggerRuntime::State state);
    void setTriggerEnabled(int id, bool enabled);
    static void enableScenarioRescue(Object &actor);
    void updateScenarioRescue(Object &actor);
    std::vector<Object *> effectTargets(const ScenarioEffect &effect);
    bool objectMatches(const Object &object, int unitId, int player, int group, int type) const;
    bool inSourceArea(const Object &object, int x1, int y1, int x2, int y2) const;
    bool inScenarioScanArea(const Object &object, int x1, int y1, int x2, int y2) const;
    void prepareMove(Object &object,float x,float y,const Object *goal,float clearance);
    bool issueMove(Object &object, float targetX, float targetY,
                   const Object *goalObject = nullptr, float clearance = 0.0f);
    bool issueExplore(Object &object,float x,float y,bool force);
    void beginExploreMovement(Object &object, float x, float y);
    std::array<float,2> passableMovementEndpoint(Object &object,float x,float y,bool checkReachability=false);
    std::vector<std::array<float,2>> expandedExplorePocket(const Object &object,float x,float y,bool cappedOnly=false) const;
    LocalPocketSearch searchExplorePocket(const Object &object,float x,float y,bool exteriorApproach = false) const;
    std::unordered_set<int> occupiedPathTiles(const Object &mover, const Object *target=nullptr) const;
    bool finishBlockedExploreApproach(Object &object);
    void waitForOccupiedExploreGoal(Object &scout,uint32_t peer);
    void waitForExploreRetry(Object &object);
    bool chooseLocalExploreDestination(Object &object,float commandX,float commandY);
    bool queueAiCivilianExplore(Object &object);
    bool queueAiInitialExplore(Object &object,bool civilian);
    bool queueExplore(Object &object,float x,float y);
    void focusRmsStart();
    void applyPendingFoundation(Object &object);
    bool startEmptyOwner(int owner,std::string *err);
    bool rmsStartPlacementValid(int owner,int id,float x,float y) const;
    void recordStartupResources(const dat::Unit &unit,uint16_t owner);
    bool queueTacticalAttack(Object &actor,const Object &target);
    bool queueTacticalMove(Object &object,float x,float y,float range);
    void installPointMoveAction(Object &object,float x,float y,float range,uint8_t priority);
    bool issueTacticalMove(Object &object,const TacticalCommandQueue::Order &order);
    bool updateTacticalMovement(Object &object,int previousGraphic,float dt);
    void prepareGroundMovement(Object &object,GenieMovementAction &move,float dt);
    void faceGroundMovement(Object &object,const GenieGroundMotion &motion);
    void queueTrooperDistanceCheck(uint32_t sourceId);
    bool drainTrooperDistanceChecks(Object &source,unsigned count);
    void drainTrooperMinimumRange(Object &source);
    bool retreatFromTrooperTarget(Object &source,const Object &target,float distance);
    bool replaceTrooperRetreat(Object &source,Object &attacker);
    void restoreTrooperAttack(Object &source);
    void applyTacticalCommands(const std::vector<TacticalCommandQueue::Order> &orders);
    enum class MoveOrder { Internal, PlayerPoint, Reform };
    void issueGroupMove(std::vector<Object *> targets, float targetX, float targetY,
                        FormationType formation = FormationType::Line, MoveOrder order = MoveOrder::Internal);
    struct MovementOrderParts {
        std::vector<std::vector<Object *>> groups;
        std::vector<Object *> individuals;
    };
    MovementOrderParts partitionMovementOrder(const std::vector<Object *> &selection,
        float targetX, float targetY, const Object *target, bool reform) const;
    static int formationRank(const Object &object);
    bool beginBuildingAttackMarch(const std::vector<Object *> &members,Object &target,FormationType formation);
    void moveInFormation(const std::vector<Object *> &members, float targetX, float targetY,
                         FormationType formation, bool marchAutomatically = false);
    bool findPath(const Object &object, float targetX, float targetY,
                  std::vector<std::array<float, 2>> &path,
                  const Object *goalObject = nullptr, float clearance = 0.0f,
                  bool requireComplete = false, const TileBounds *bounds = nullptr) const;
    enum class SegmentBounds { Movement, Local, Coarse };
    bool segmentClear(const Object &object, float ax, float ay, float bx, float by,
                      const Object **blocker = nullptr, const Object *ignore = nullptr,
                      SegmentBounds bounds = SegmentBounds::Movement) const;
    bool staticPassableAt(const Object &object, float x, float y, const Object *ignore = nullptr) const;
    const Object *unitBlockerAt(const Object &object, float x, float y, const Object *ignore=nullptr) const;
    bool detourAround(Object &object, float goalX, float goalY);
    bool approach(Object &object, const Object &target, float clearance);
    bool positionPassable(
        const Object &object, float x, float y,
        bool dynamic, int *failure = nullptr) const;
    bool terrainPassable(const Object &object, float x, float y) const;
    bool isAirUnit(const Object &object) const;
    bool isPassiveAnimal(const Object &object) const;
    bool isHostileGaiaAnimal(
        const Object &object) const;
    bool isEnemy(const Object &source, const Object &target, bool includeNeutral=false) const;
    bool hasFriendlyAttackTask(const Object &actor,const Object &target) const;
    bool canAttack(const Object &object) const;
    bool drawableForViewer(const Object &object) const;
    bool concealedFrom(int viewer,const Object &target) const;
    bool canAimAtTarget(const Object &source,const Object &target) const;
    bool canAttackTarget(const Object &source, const Object &target, bool explicitOrder=false) const;
    bool canAttackGround(
        const Object &source) const;
    bool selectedCanAttackGround() const;
    bool issueAttackGround(
        Object &source, float x, float y);
    void attackApproachPoint(
        const Object &source, const Object &target,
        float angle, float centerDistance,
        float &x, float &y) const;
    float attackRange(const Object &source, const Object &target) const;
    float attackDamage(const Object &source, const Object &target,float strength=1.f) const;
    float combatElevationMultiplier(const Object &source,const Object &target) const;
    bool directDamageRoll(const Object &source);
    bool directMeleeConnects(const Object &source);
    int primaryAttackAmount(const Object &source) const;
    int combatRowAmount(const Object &object,const dat::AttackOrArmor &row,int attribute) const;
    int modifiedArmourAmount(const Object &target, int armourClass,
                             bool &present) const;
    void recordResearchStatistics(int player,const dat::Tech &technology);
    std::array<ResearchCost,3> researchCosts(int player,const dat::Tech &technology) const;
    int16_t researchTimeDelta(int player,const dat::Tech &technology) const;
    float researchDuration(int player,const dat::Tech &technology) const;
    std::array<dat::ResourceCost,3> unitCosts(int player,const dat::Unit &unit) const;
    std::array<dat::ResourceCost,3> unitCosts(const Object &object) const;
    float unitTrainingTime(int player,const dat::Unit &unit) const;
    float unitSearchRadius(int player,const dat::Unit &unit) const;
    float unitSearchRadius(const Object &object) const;
    float modifiedUnitAttribute(const Object &object,
                                int attribute,
                                float baseValue) const;
    const UnitPrototype &workerRolePrototype(const Object &worker, const dat::Unit &role) const;
    float workerCapacity(const UnitPrototype &role) const;
    int graphicSound(int graphicId) const;
    float collisionRadius(const Object &object) const;
    bool workingOn(const Object &unit, uint32_t targetId) const;
    bool availableAutomaticGatherTarget(const Object &worker,const Object &candidate) const;
    Object *nextResourceLike(const Object &worker, const dat::Unit &currentGatherer, bool failedApproach = false);
    // Job acknowledgement: the original plays the attack sound (master
    // +0x120) of the worker's task variant (forager, lumberjack, miner...).
    void playJobAcknowledgement(const Object &worker, bool build,
                                bool repair);
    // Original rollover help (FUN_004d1520): creation/description string
    // + 20000 with <cost>/<hp>/<attack>/... tags expanded. Returns the body
    // (the part after the "Create <b>Name<b> (<cost>)" first line).
    std::string originalHelpText(int stringId, const dat::Unit *unit,
                                 const dat::Tech *technology) const;
    void unmetVisibleRequirements(int player, int technologyId, std::vector<int> &out,
                                  int depth = 0) const;
    double garrisonFirePower(const Object &object,const std::map<int,UnitPrototype> &masters,bool requireReload=false) const;
    void adjustGarrisonVolley(Object &host,const Object &passenger,bool remove,
                              const std::map<int,UnitPrototype> *ownerMasters=nullptr);
    void refreshGarrisonVolleys(int player,const std::map<int,UnitPrototype> &masters,bool remove);
    float buildingProjectileTotal(const Object &building) const;
    int garrisonVolleySize(const Object &building) const;
    void releaseVolley(Object &source,const Object *target,float x,float y);
    void launchVolleyBolt(Object &source,const Object *target,float x,float y);
    enum class BuildingCommand : uint8_t { Eject, ToggleGate, SetGatherPoint, RemoveGatherPoint, Alarm, ReturnToWork, Pack, Deploy, CannonGround, CancelTransform };
    std::vector<BuildingCommand> buildingCommands(const Object &building) const;
    std::vector<UnitCommand> unitCommands(const Object &unit) const;
    int unitCommandIcon(UnitCommand command) const;
    std::string unitCommandTitle(UnitCommand command) const;
    std::string unitCommandHelp(UnitCommand command) const;
    void executeUnitCommand(UnitCommand command);
    void enqueueSelectedCommand(bool mobileOnly, std::function<void(const std::vector<Object *> &)> command);
    bool issueUnloadOrder(Object &unit, float x, float y);
    static bool admitsPatrolWaypoint(const Object &unit, float x, float y);
    void preparePatrol(Object &unit, float x, float y);
    bool issuePatrolOrder(Object &unit, float x, float y);
    void clearUnitCommandOrder(Object &unit, bool preserveGather = false);
    void stopUnit(Object &unit);
    void approachEscortTarget(Object &unit,const Object &target,float range,float margin=0.f);
    bool canIssueEscortOrder(const Object &unit,const Object &target,UnitCommand command) const;
    bool issueEscortOrder(Object &unit,const Object &target,UnitCommand command);
    void updateUnitCommandOrder(Object &unit, float dt);
    void setHealTarget(Object &healer, uint32_t targetId);
    const dat::Task *healingTask(const Object &unit) const;
    bool canHeal(const Object &source, const Object &target) const;
    bool issueHealCommand(Object &source, Object &target);
    void seekHealingPatient(Object &source);
    void updateHealing(Object &source, float dt);
    const dat::Task *conversionTask(const Object &source) const;
    bool conversionEligible(const Object &source,const Object &target,bool ignoreCharge) const;
    bool canConvert(const Object &source,const Object &target,bool explicitOrder=false) const;
    Object *chooseConversionTarget(const Object &source);
    bool issueConversionCommand(Object &source,Object &target,bool explicitOrder=false);
    void updateConversion(Object &source,float dt);
    void queueConversionThreat(Object &target,const Object &source);
    void drainConversionThreats(Object &target);
    void clearConversion(Object &source);
    static int holocronCarrierUnitId(int prototype);
    static int holocronUnladenUnitId(int prototype);
    Object *spawnGaiaHolocron(float x,float y,float height,int32_t garrison=-1);
    void flushHolocronDeathDrops();
    void dropCarriedHolocron(Object &source);
    bool changeHolocronUnit(Object &source,int unitId);
    const dat::Task *holocronTask(const Object &source,const Object &target) const;
    const dat::Task *holocronOrderTask(const Object &source,const Object &target) const;
    void beginHolocronApproach(Object &source,const Object &target,float range);
    const dat::Task *tradeTask(const Object &ship,const Object &port) const;
    bool issueTradeOrder(Object &ship,Object &port);
    void startTradeLeg(Object &ship,bool returning);
    void updateTrade(Object &ship,float dt,int childState);
    float tradeValue(const Object &ship,const Object &home,bool quote) const;
    bool issueHolocronOrder(Object &source,Object &target);
    void finishHolocronReturn(size_t carrierIndex);
    bool updateHolocronAction(Object &source,float dt,uint8_t childState);
    int buildingCommandIcon(const Object &building, BuildingCommand command) const;
    std::string buildingCommandTitle(const Object &building, BuildingCommand command) const;
    std::string buildingCommandHelp(const Object &building, BuildingCommand command) const;
    void executeBuildingCommand(Object &building, BuildingCommand command);
    bool canSetGatherPoint(const Object &building) const;
    void setGatherPoint(Object &building, float screenX, float screenY, int screenW, int screenH);
    void sendToGatherPoint(Object &building, Object &unit);
    struct WallTile {
        int x, y, frame;
    };
    std::vector<WallTile> wallLine(int x1, int y1, int x2, int y2) const;
    Object *createFoundation(const dat::Unit &unit, int player, float x, float y);
    bool placeWallLine(int x1, int y1, int x2, int y2);
    bool placeBuildingWorld(float worldX, float worldY);
    bool isWallPlacement() const;
    // Gate placement (0x60c100): picks the A/B/C/D gate from the walls
    // around the cursor tile; returns the unit id or -1 to keep the current.
    int gateVariantAt(int tileX, int tileY) const;
    bool isGateFoundation(const dat::Unit &unit) const {
        // 487/490/665/673 and their upgraded variants (all class 8).
        return unit.id == 487 || unit.id == 490 || unit.id == 665 || unit.id == 673 ||
               (unit.cls == 8 && unit.type == dat::UT_Building);
    }
    // Placement check that lets a gate replace the player's own wall pieces.
    std::vector<Object *> gateWalls(const dat::Unit &unit, int owner, float x, float y);
    bool placementValid(const dat::Unit &unit, float x, float y,
                        std::vector<Object *> *replacedWalls = nullptr);
    bool hasResearchTab(const Object &building) const;
    bool overlapsWorkingUnit(const Object &object, uint32_t targetId) const;
    // Closest spot around the target's footprint that no other unit is
    // standing on (the original treats the whole perimeter as the goal).
    bool freeInteractionPoint(const Object &source, const Object &target,
                              float clearance, float &x, float &y,bool requireClearSegment=false) const;
    void interactionPoint(const Object &source, const Object &target,
                          float clearance, float &x, float &y) const;
    bool withinInteractionRange(const Object &source, const Object &target,
                                float clearance, float margin = 0.04f) const;
    bool isInspectable(const Object &object) const;
    bool isSelectable(const Object &object) const;
    bool canReceiveContextCommand(const Object &object) const;
    std::vector<Object *> selectedContextActors();
    bool hasSelectedUnit() const;
    void clearSelection();
    void selectObject(Object &object, bool first = false);
    void syncSelectionOrder();
    std::vector<Object *> selectedObjectsInOrder(bool selectableOnly);
    Object *objectAtScreen(float screenX, float screenY, int screenW,
                           int screenH, PickMode mode = PickMode::Inspect);
    Object *gatherableAtScreen(float screenX, float screenY,
                               int screenW, int screenH);
    Object *enemyAtScreen(float screenX, float screenY, int screenW, int screenH);
    void selectAtScreen(float screenX, float screenY, int screenW, int screenH, bool additive = false);
    void selectBox(float startX, float startY, float endX, float endY,
                   int screenW, int screenH, bool additive = false);
    bool handleSelectionPanelClick(float screenX, float screenY,
                                   int screenW, int screenH);
    bool handleActionMenuClick(float screenX, float screenY,
                               int screenW, int screenH);
    bool cancelProductionItem(Object &building, size_t index,bool feedback=true);
    void enqueueProductionCancellation(Object &building, size_t index);
    void enqueueGarrisonEjection(Object &building, Object &unit, bool feedback);
    bool openSelectedActionMenu();
    std::vector<const dat::Unit *> productionOptions(
        const Object &building, bool includeDuringResearch = false) const;
    bool buildingMatchesLocation(
        const Object &building, int locationId) const;
    const std::vector<int> &researchOptions(
        const Object &building) const;
    std::string technologyDisplayName(
        int technologyId) const;
    std::vector<std::string> technologyRequirementLines(
        int player, int technologyId) const;
    std::vector<std::string> technologyEffectLines(
        int technologyId) const;
    std::vector<const dat::Unit *> buildingOptions(
        const Object &worker,
        ActionMenuTab category) const;
    std::optional<bool> scenarioUnitAvailability(int player,int unitId) const;
    bool unitAvailable(int player, int unitId) const;
    struct UnitPrototype {
        dat::Unit unit;
        std::vector<dat::EffectCommand> commands;
        std::string scenarioName{}; // Actor label, separate from DAT keys used for gameplay.
    };
    std::map<int,UnitPrototype> initialUnitPrototypes(int player) const;
    std::vector<int> applyPrototypeCommand(int player,const dat::EffectCommand &command,
                                         std::map<int,UnitPrototype> &prototypes) const;
    void ensureUnitPrototypes(int player) const;
    const std::vector<dat::EffectCommand> &unitCommands(int player,int unitId) const;
    const std::vector<dat::EffectCommand> &objectUnitCommands(const Object &object) const;
    const dat::Unit *effectiveUnitForPlayer(
        int player, const dat::Unit *unit) const;
    int objectGraphic(const Object &object,const dat::Unit &unit) const;
    void rememberFelledTree(const Object &tree);
    void resetObjectGraphicAnimation(Object &object,int graphicId);
    void resetGraphicPhase(int graphicId,float &time,float &idleDelay,uint16_t &initialFrame);
    void refreshUpgradeGraphic(Object &object,const dat::Unit &before,const dat::Unit &after);
    void applyUnitUpgrades(int player,const std::vector<int> &previousEffects);
    bool technologyRequirementsMet(int player,
                                  const dat::Tech &technology) const;
    void initializeCivilizationBonuses();
    void applyTechnologyRestrictions(int player,int effectId);
    void initializeCivilizationRestrictions();
    void refreshAutomaticTechnologies(int player);
    bool technologyVisible(int player, const dat::Tech &technology) const;
    void refreshAllAutomaticTechnologies();
    std::string objectDisplayName(const Object &object) const;
    std::string unitDisplayName(const dat::Unit &unit) const;
    std::string playerDisplayName(int player) const;
    uint32_t localStanceToward(int player) const;
    std::string ownershipLabel(int player) const;
    std::string factionName(int civilization) const;
    char factionAbbreviation(int civilization) const;
    int taskCivilizationGraphic(int graphicId,int civilization) const;
    int civilizationGraphicForCiv(int graphicId,int civilization) const;
    int workerVisualCivilization(const Object &worker) const;
    const dat::Unit &workerVisualMaster(const Object &worker,const dat::Unit &master) const;
    int civilizationGraphic(int graphicId, int player) const;
    bool isWorker(const Object &object) const;
    bool isWorkboat(const Object &object) const;
    bool isBuilder(const Object &object) const { return isWorker(object) || isWorkboat(object); }
    bool isPowerCore(const Object &object) const;
    bool isPowerSource(const Object &object) const;
    bool isShieldGenerator(const Object &object) const;
    void refreshPowerFields();
    bool requiresPower(const Object &building) const;
    bool isPowered(const Object &building,bool includeAllies=false) const;
    size_t fieldTile(const Object &object) const;
    bool isShielded(const Object &object) const;
    void updateShield(Object &object,float dt);
    const dat::Unit *builderUnit(
        const Object &worker) const;
    int builderWorkingGraphic(
        const Object &worker) const;
    int repairWorkingGraphic(
        const Object &worker) const;
    bool isGatherable(const Object &object) const;
    const dat::Unit *gathererUnit(
        const Object &worker) const;
    const dat::Task *gatherTask(
        const Object &worker,
        const dat::Unit &gatherer, const Object *target=nullptr) const;
    bool canGatherFrom(const Object &worker,const Object &resource,bool allowForeignField=false) const;
    bool executeGatherOrder(Object &worker,Object &resource);
    bool queueAiGatherCommand(Object &worker,Object &resource);
    bool issueGatherCommand(
        Object &worker, Object &resource);
    bool issueDropOffCommand(
        Object &worker, Object &building);
    Object *nearestDropSite(
        const Object &worker,
        const dat::Unit &gatherer);
    bool buildingAcceptsResource(
        const Object &building,
        const dat::Unit &gatherer) const;
    bool assignAutomaticWorkerTask(
        Object &worker,
        const Object &completedBuilding);
    void continueFelledTreeApproach(Object &worker, const Object &tree, float dt);
    void enterHuntFiringState(Object &worker,const dat::Unit &hunter,const Object &prey);
    void updateRangedHunt(Object &worker,const UnitPrototype &role,Object &animal);
    void updateGathering(Object &worker, float dt);
    bool isFriendlyPlayer(int sourcePlayer,
                          int targetPlayer) const;
    bool isBiological(const Object &object) const;
    bool isRepairableBy(const Object &worker, const Object &target) const;
    bool issueRepairCommand(
        Object &worker, Object &target);
    void updateRepairing(float dt,int player);
    static bool townBellShelter(const dat::Unit &unit);
    bool canGarrison(const Object &unit,
                     const Object &building) const;
    bool findBuildingExit(
        const Object &building, const dat::Unit &unit,
        float &x, float &y, std::optional<std::array<float,2>> destination=std::nullopt) const;
    bool usesContextGarrison(const Object &unit, const Object &container) const;
    bool canContextGarrison(const Object &unit, const Object &container) const;
    uint8_t garrisonCategory(const Object &unit) const;
    const std::vector<size_t> &garrisonSlots(uint32_t containerId) const;
    size_t garrisonedCount(const Object &building) const;
    size_t occupiedGarrisonSlots(const Object &container) const;
    bool hasGarrisonSpace(const Object &unit, const Object &container) const;
    float animalNurseryFoodRate(
        const Object &nursery) const;
    bool issueGarrisonCommand(Object &building);
    bool issueGarrisonCommand(Object &building, const std::vector<Object *> &selected);
    bool issueGarrisonOrder(
        Object &unit, Object &container);
    void boardPassenger(Object &unit,Object &building);
    void updateGarrisoning(int player,float dt);
    void updateGarrisonClock(Object &host);
    void healGarrisonPassenger(Object &passenger,float amount);
    bool payRepairFraction(int player,const std::array<dat::ResourceCost,3> &costs,float fraction);
    void recordStoredHolocron(Object &host,int delta);
    float standardVictoryDuration() const;
    void updateMonument(Object &building,float dt);
    void showMonumentNotice(int id,int owner,int days=0);
    void updateHolocronControl(float dt);
    bool sharesVictory(int leader,int other) const;
    void showHolocronNotice(int stringId,int days=0);
    float advanceHolocronTimer(float remaining,float dt,bool localWins);
    void revealStockedTemples();
    void retireHolocronMarkers();
    bool enemyCapturedHolocrons(int player) const;
    void detachFromGarrison(Object &passenger);
    void syncGarrisonedTransports();
    bool ejectGarrisonedUnit(
        Object &building, Object &unit,
        size_t placementOffset = 0, std::optional<std::array<float,2>> destination=std::nullopt);
    void finishGarrisonEjection(Object &container,Object &unit,
        std::optional<std::array<float,2>> destination);
    std::optional<std::array<float,2>> findTransportExit(const Object &unit,
        std::array<float,2> anchor,std::array<float,2> halfSize,
        const RmsZoneCache::Entry *regions=nullptr,int requestedZone=-1);
    bool transportNearUnloadZone(const Object &transport,std::array<float,2> destination) const;
    void unloadTransport(Object &transport);
    void bailOutAssaultMech(Object &mech);
    size_t ejectGarrisoned(Object &building);
    static bool tooDamagedToBoard(const Object &building);
    void evacuateGarrison(Object &container, bool preserveRecall);
    void resumeInterruptedWork(Object &worker);
    bool returnWorkerToWork(Object &worker);
    size_t returnGarrisonedWorkers(Object &building,bool alarmOnly=false);
    void toggleAlarm(Object &building, bool enable);
    bool destroyLastSelected();
    void setGateLocked(Object &gate, bool locked);
    bool beginBuildingPlacement(Object &worker,
                               const dat::Unit &building);
    void clearConstructionAssignment(Object &worker);
    bool approachFoundation(Object &worker, const Object &building, float range);
    enum class BuilderOrder { ExistingSite, Placement };
    bool assignBuilder(Object &worker, Object &building, BuilderOrder order=BuilderOrder::ExistingSite);
    bool placeBuilding(float screenX, float screenY,
                       int screenW, int screenH);
    struct FoundationCompletion {
        enum Phase { FinishBuilding, ReleaseWorker };
        uint32_t workerId, buildingId;
        Phase phase;
    };
    using FoundationCompletions = std::vector<FoundationCompletion>;
    bool clearFoundationSite(Object &building,Object &builder);
    std::optional<std::array<float,2>> foundationExit(const Object &occupant,const Object &building) const;
    void finishFoundationAppearance(Object &building);
    void announceCompletion(const Object &site, int label, const char *fallback, const std::string &name);
    void searchInterruptedHunt(Object &worker);
    void finishComputerBuilderTask(Object &worker);
    FoundationCompletions updateConstruction(float dt,int player);
    struct ContextCommand {
        std::vector<uint32_t> actors;
        uint32_t resource=0, friendly=0, enemy=0, memory=0;
        bool buildingGarrison=false;
        float x=0, y=0;
        int player=0;
        FormationType formation=FormationType::Line;
    };
    Object *issueGroupAttack(const std::vector<Object *> &selected,Object &target,FormationType formation=FormationType::Line);
    Object *issueAttackPacket(const std::vector<Object *> &selected,Object &target);
    void executeContextCommand(const ContextCommand &command);
    struct ContextCursor {
        CursorMode mode;
        const Object *target;
        bool altGarrison=false;
    };
    ContextCursor contextCursorAt(const InputState &in,float x,float y);
    void updateWorldHover(const InputState &in,bool paused);
    void commandAtScreen(float screenX, float screenY, int screenW, int screenH, bool buildingGarrison=false);
    bool applyAttackMode(Object &unit, AttackMode mode);
    void cycleSelectedAttackMode();
    void setSelectedAttackMode(AttackMode mode);
    void issueAttack(Object &source, Object &target, float approachAngle,
                     bool automatic = false,
                     float approachDistance = 0, uint8_t priority = 100);
    void acquireAutomaticTarget(Object &source,bool predatorSearch=false);
    bool pollPredatorPrey(Object &source, uint32_t ownerMs, bool idle);
    bool finishPredatorAttackOnCasualty(Object &source);
    bool withinTroopPostRange(const Object &source,const Object &target,float allowance) const;
    Object *chooseCombatTarget(Object &source,const Object *hitAttacker=nullptr,int unitClass=-1,bool activeAttackScan=false);
    bool scansDuringAttack(const Object &source) const;
    void scanDuringAttack(Object &source);
    bool combatTargetVisible(const Object &source,const Object &target) const;
    void finishAttack(Object &source, bool returnToPost);
    bool canReachAttackRange(const Object &source, const Object &target) const;
    void retryAttackApproach(Object &source);
    float automaticAcquisitionRadius(const Object &source) const;
    float automaticPursuitLeash(const Object &source) const;
    void approachLastAttackPoint(Object &source, const std::array<float,2> &goal);
    bool updateShelteredAttackTarget(Object &source, const Object &target, bool visible);
    bool admitMovementPath(int player,int &waitVisits);
    void updateAttack(Object &source, float dt, std::optional<bool> scheduledScan);
    void updateAttackGround(
        Object &source, float dt);
    bool orientToward(Object &source, float x, float y);
    bool usesStandingAttackSprite(const Object &source) const;
    bool usesOneShotBuildingAttack(const Object &source) const;
    void beginAttackCycle(Object &source);
    bool attackReleaseReady(Object &source,float dt,bool facingReady=true);
    void startAttackPursuit(Object &source,const Object &target);
    bool updateAttackPursuit(Object &source,const Object &target,float range,float edgeGap);
    int attackActionGraphic(const Object &source) const;
    GenieWorkAttackConfig attackAnimationConfig(const Object &source,int sprite) const;
    bool attackAnimationPlaying(
        const Object &source) const;
    const dat::Unit *projectileUnitForTarget(
        const Object &source, const Object *target) const;
    void launchProjectile(const Object &source,const Object *target,float x,float y);
    std::array<float,2> aimProjectile(Projectile &shot,const Object *source,const Object *target,
                                      float aimX,float aimY);
    void prepareProjectileFlight(Projectile &shot,const Object *source,const Object *target,float aimX,float aimY);
    enum class ProjectileStep { Flying, Expired, GroundContact, ObjectContact };
    ProjectileStep advanceProjectile(Projectile &shot,const Object *source,Object *&target,float dt,float &strength);
    float groundShotHeight(float x,float y) const;
    void registerProjectile(Projectile shot);
    bool updateProjectile(size_t index,float dt);
    void releaseProjectile(size_t index);
    void removeOwnerSlot(int owner,uint8_t list,size_t slot);

    void updateRemains(float dt);
    const Object &damageReceiver(const Object &hit) const;
    void damageObject(Object &object, float damage, uint32_t attackerId, bool attackPacket = false, int damageOwner = -1);
    bool respondToHuntHit(Object &animal, uint32_t attackerId);
    void respondToAttackThreat(Object &object,Object *attacker,bool conversionThreat,bool rankedAttacker=false);
    void destroyByOrder(Object &object,bool countKill);
    void killObject(Object &object, bool countKill = true, DeathMode mode = DeathMode::Normal);
    void objectScreenPosition(const Object &object, int screenW, int screenH,
                              float &screenX, float &screenY) const;
    void screenToWorld(float screenX, float screenY, int screenW, int screenH,
                       float &worldX, float &worldY) const;
    void playUnitAcknowledgement(const Object &object, bool attack);
    void playWorldUnitSound(const Object &object, int soundId, SoundReplay replay=SoundReplay::Restart);
    bool worldSoundVisible(float x,float y) const;
    uint16_t sharedSightMask(int viewer) const;
    bool playerSees(int viewer,float x,float y) const;
    bool playerSeesTarget(int viewer, const Object &target) const;
    void stampSight(const Object &source,int radius,int recipient,bool footprint,std::vector<uint16_t> &tiles,
                    std::vector<size_t> *newTiles=nullptr,const std::vector<uint16_t> *known=nullptr) const;
    void observeMovementSight(const Object &source,int radius);
    bool sourceSeesTile(const Object &source,int originalX,int originalY,int radius,bool footprint=false) const;
    bool objectVisible(const Object &object) const;
    bool renderPointVisible(float x,float y) const;
    bool renderObjectVisible(const Object &object) const;
    int tileVisibility(int x,int y) const;
    int rememberedTerrainAt(int x,int y) const;
    std::vector<uint8_t> rememberedTerrain_;
    std::vector<std::array<int,2>> targetSightCells(const Object &target) const;
    std::optional<GenieVisibleRecord> visibleTargetRecord(const Object &object) const;
    void refreshVisibility();
    GenieVisibleTargets visibleTargets_;
    std::vector<uint32_t> gaiaSightHostiles_;
    uint64_t gaiaSightQueryVersion_=0;
    GenieAutoGather autoGather_;
    void observeAutoGatherTile(size_t tile,uint16_t viewers);
    Object *replacementGatherTarget(const Object &worker,const Object &depot);
    std::vector<uint16_t> visibleTiles_,exploredTiles_,observedTiles_;
    std::unordered_map<uint32_t,Object> rememberedObjects_;
    int rememberedPlayer_=0;
    Object *rememberedBuildingAtScreen(float x,float y,int width,int height);
    uint16_t viewSightMask_=0;
    bool initiallyExplored_=true;
    void playWorldSound(int soundId,int player,float x,float y,SoundReplay replay=SoundReplay::Restart);
    std::array<int,2> worldSoundMix(float x,float y) const;
    void updateAmbience(float dt, int screenW, int screenH);
    void updateFrame(float dt,float uiDt,const InputState &in,bool advanceWorld,double worldTime);
    void updateBuildingProduction(Object &building, float dt);
    FoundationCompletions updateConstructionAndDecay(float dt,int player);
    void updateAi(int player,float dt);
    void refreshAiMilitaryMembers(int player);
    const std::vector<uint8_t> *aiMilitaryRegions(int restriction) const;
    bool buildAiMilitaryRegions(int restriction,std::vector<uint8_t> &tiles) const;
    void queueAiMilitaryStop(int player,int32_t id);
    bool formAiMilitaryGroups(int player);
    void reconcileAiMilitaryGroups(int player,bool air=false);
    bool queueAiExploreDestination(Object &object);
    void updateAiExplorationInformation(int player);
    void updateAiExplorationRevisit(int player);
    void notifyAiAttackMemory(Object &victim,const Object *attacker);
    void warnOfProjectile(const Object &source,const Object *target,float x,float y);
    void queueActorAttackerEvent(Object &victim,uint32_t attacker,bool released,bool artilleryWarning=false);
    bool dodgeArtilleryWarning(Object &victim,uint32_t attacker);
    void interruptTrooperAttack(Object &source,uint32_t target,float x,float y);
    void pruneActorAttackers(Object &victim);
    void drainActorAttackerEvents(Object &victim);
    void respondToAiTownAttack(const Object &victim,const Object &attacker);
    void refreshAiTownAttack(int player);
    const Object *aiTownCenter(int player) const;
    std::optional<AiMilitaryGatherMember> aiGatherMember(int player,int32_t id,const std::array<float,3> &destination) const;
    void releaseSafeAiGarrisons(int player);
    bool reissueAiExploreDestination(Object &object);
    bool movementPointAdmitted(const Object &object,float originalX,float originalY) const;
    bool exploreLocalPathAvailable(const Object &object,int x,int y) const;
    bool explorePathAvailable(const Object &object,int x,int y);
    std::optional<AiMilitaryGroups> availableAiMilitaryGroups(int player,std::optional<int> requested,bool exploring=false,bool air=false);
    bool aiMilitaryCanUseNativePolicy(int player,uint32_t id) const;
    bool runAiMilitaryPhase(int player,int phase,uint32_t started,uint32_t budget);
    void updateAiMilitary(int player,uint32_t budget=2);
    bool updateAiMilitaryTargets(int player,uint32_t started,uint32_t budget,bool air);
    AiGroupTargetAdmission militaryTileFallback(const Object &mover,const Object &target,std::vector<int32_t> &blockers);
    std::array<int32_t,128> militaryWallScratch_{};
    std::unordered_map<int,std::vector<std::pair<uint32_t,int>>> cliffsByTile_;
    uint32_t scenarioZeroAlias_=0;
    AiGroupTargetAdmission militaryTileStart(const Object &mover,const Object &target,float range) const;
    void queueAiMilitaryAttack(int player,const AiMilitaryGatherGroup &group,const Object &target);
    void updatePlayerObjects(float dt,int player, bool auxiliary = false, FoundationCompletions completions = {});
    AiSessionContext aiScriptContext(int player, const std::unordered_set<std::string> &defines) const;
    AiSessionContext aiScriptContext(AiSessionContextSettings settings, const std::unordered_set<std::string> &defines) const;
    bool advanceAiBuildGrid(AiBuildSearch&,int player,const dat::Unit&,bool timed,uint32_t start,uint32_t budget);
    int prepareAiBuildSearch(AiBuildSearch&,int player,const dat::Unit&,float &x,float &y,std::string *reason);
    int chooseAiOriginalBuildPosition(int player,const dat::Unit &unit,float &x,float &y,std::string *reason=nullptr,
                                      AiBuildSearch *search=nullptr,uint32_t start=0,uint32_t budget=0);
    std::optional<AiResourceDepotMetric> aiResourceObservationMetric(const Object &resource,
        const AiEconomyState &economy,std::map<int,std::vector<uint8_t>> &regions) const;
    void reportSightedAiResources(const Object &source);
    void registerAiResource(const Object &resource,AiEconomyState &economy,const AiResourceDepotMetric &metric);
    void refreshAiEconomyKnowledge(int player);
    bool refreshAiEconomyMetrics(AiEconomyState &economy,int bucket,std::map<int,std::vector<uint8_t>> &regions);
    void updateAiFoodMetrics(int player);
    void rememberAiMilitaryObject(int player,const Object &object);
    void updateAiKnownObjects(int player);
    void removeAiEconomicWorker(int player,int32_t id);
    bool aiEconomicWorkerIdle(const Object &object) const;
    void updateAiGatherersFallback(int player,AiPlayerState &state);
    void updateAiResourceKnowledge(int player);
    void reevaluateAiResourceFound(int player);
    void updateAiPlayer(
        int player, AiPlayerState &state);
    void updateAiGatherQuota(int player,AiPlayerState &state);
    bool aiOwnedObjectAlive(int player,int32_t id) const;
    void pruneAiCivilianRoster(int player,AiEconomyState &economy);
    void updateAiGatherAllocation(AiPlayerState &state);
    void reconcileAiGatherers(int player,AiEconomyState &economy);
    bool updateAiGatherers(int player,AiPlayerState &state,uint32_t start,uint32_t budget);
    AiTruth evaluateAiCondition(
        int player, AiPlayerState &state,
        const AiNode &condition);
    bool evaluateAiFactValue(
        int player, AiPlayerState &state,
        const AiNode &condition,
        size_t argumentEnd, int &value);
    int resolveAiValue(
        int player, const AiPlayerState &state,
        const std::string &value,
        bool &known) const;
    bool executeAiAction(
        int player, AiPlayerState &state,
        AiRule &rule, const AiNode &action);
    const dat::Unit *aiUnit(
        int player,
        const std::string &symbol) const;
    const dat::UnitLine *aiUnitLine(int player,const std::string &symbol) const;
    bool aiBaseUnitEnabled(int player,int unitId) const;
    int aiOperandCount(int player,const std::string &symbol,bool total) const;
    int aiPrototypeCount(int player,int prototype,bool total,bool workerAggregate=false,
                         bool includeQueued=true) const;
    int aiTechnology(int player,
        const std::string &symbol) const;
    int aiTechLevel(int player) const;
    int aiObjectCount(
        int player, const dat::Unit &unit,
        bool includeFoundations) const;
    int aiPopulationCount(int player,bool military) const;
    float aiSpendableResource(int player,int type,bool withEscrow=false) const;
    bool tradeCommodity(int player,int type,bool buy);
    int commodityPrice(int player,int type,bool buy) const;
    bool canTradeCommodity(int player,int type,bool buy,bool withEscrow) const;
    void addResource(int player,int type,float amount);
    bool aiResearchAvailable(int player,int id) const;
    Object *aiProducer(int player,int location);
    bool aiCanAfford(
        int player,
        const dat::Unit &unit,bool withEscrow=false,int quantity=1) const;
    bool aiCanAfford(
        int player,
        const dat::Tech &technology,bool withEscrow=false) const;
    bool aiBuild(
        int player, const dat::Unit &unit);
    bool aiBuildPositionRejected(int player,int prototype,float x,float y) const;
    void registerAiOwnedObject(const Object &object);
    void unregisterAiTownCenter(const Object &object);
    bool chooseAiBuildPosition(int player,const dat::Unit&,float &x,float &y,AiBuildSearch *search,uint32_t start,uint32_t budget);
    uint32_t nearestAiBuilder(int player,float x,float y);
    void resumeAiConstruction(int player);
    uint32_t chooseAiBuildWorker(int player,const dat::Unit&,float x,float y);
    bool aiConstructionExplored(int player) const;
    void updateAiBuildRequests(int player,bool timed=false,uint32_t start=0,uint32_t budget=0);
    void failAiBuildRequest(int player,int sequence,int code,float x,float y);
    void executeAiBuildCommand(int player,int prototype,int sequence,uint32_t worker,float x,float y);
    void completeAiBuildRequest(Object &building);
    void cancelAiBuildRequest(Object &building);
    void snapBuildPositionForAi(const dat::Unit&,float &x,float &y) const;
    bool aiTrain(
        int player, const dat::Unit &unit,const dat::Unit *queuedUnit=nullptr);
    bool aiResearch(
        int player, int technologyId);
    void activateCheat(size_t index, int screenW, int screenH);
    bool spawnCheatUnit(int unitId, bool requireWater,
                        int screenW, int screenH);
    void defeatCheatPlayer(int player);
    void startInstruction(Instruction instruction);
    void queueInstruction(const std::string &text, float duration,
                          const std::string &sound = std::string(),
                          int player = -1);
    int instructionPlayer(
        const std::string &text, int fallbackPlayer) const;
    float populationUse(const dat::Unit &unit) const;
    float populationUsed(int player) const;
    float buildingPopulationCapacity(int player) const;
    float housingCapacity(int player) const;
    float populationCapacity(int player) const;
    void log(const std::string &message) const;
    size_t playerColorIndex(int player) const;
    int playerColorBase(int player) const;
    int terrainAt(int x, int y) const { return terrain_[(size_t)y * mapSize_ + x]; }
    float elevationAt(float x, float y) const;

    void drawGraphic(Renderer &r, int graphicId, float sx, float sy, float facing, float animTime, int player,
                     int initialFrame, int depth, bool drawShadows, float viewW, float viewH,
                     int sortLayerOverride = -1, int sortBias = 0,
                     float sortYOverride = -1000000000.0f,
                     uint32_t ownerId = 0,
                     bool outlineCandidate = false,
                     int frameOverride = -1, float shadowDrop = 0);
    int graphicSortLayer(int graphicId, int depth = 0) const;

    Assets &assets_;
    std::mt19937 rng_;
    // shortcut: Shared RMS/upgrade/AI stream; other world consumers still need original call ordering.
    uint32_t legacyRandomState_=1;
    std::optional<uint32_t> worldRandomCheckpoint_;
    std::array<int32_t,17> aiRandomNumbers_{};
    int mapSize_ = 0;
    std::vector<uint8_t> terrain_;
    std::vector<int16_t> bridgeTerrain_; // Movement only. Empty on maps without decks.
    mutable AiTerrainRegions aiRegions_;
    std::vector<uint8_t> cornerElevation_;
    std::vector<uint8_t> tileElevation_;
    std::vector<uint8_t> tileSlope_;
    bool rmsTileElevation_=false;
    bool rmsPrepassActive_=false;
    std::vector<Object> objects_;
    std::array<GenieUpdateList,17> ownerUpdateLists_, ownerSleepLists_, ownerAuxiliaryLists_;
    std::unordered_map<uint32_t, size_t> objectIndices_;
    std::vector<GenieUpdateList> tileObjects_;
    void updateTileMembership(size_t index);
    ProjectileContactGrid projectileContacts_;
    void updateProjectileContactBody(size_t index);
    // List payloads below this bit index objects_; payloads carrying it index the projectile pool.
    static constexpr size_t projectileEntry=size_t(1)<<(std::numeric_limits<size_t>::digits-1);
    struct AttackMarker {
        const dat::Unit *unit;
        int player;
        float x, y, height, lifetimeScale;
        uint32_t spawnId;
    };
    void queueAttackMarker(const Object &source, const Object &target);
    void flushCombatBirths();
    std::vector<std::variant<AttackMarker, Projectile>> pendingCombatBirths_;
    std::vector<size_t> freeAttackMarkerSlots_;
    std::vector<Projectile> projectiles_;
    std::vector<size_t> freeProjectileSlots_;
    size_t flyingProjectiles_=0;
    std::vector<Remains> remains_;
    std::vector<uint32_t> mobileObjectIndices_;
    std::vector<std::vector<uint32_t>> mobileObjectCells_;
    std::vector<uint32_t> combatObjectIndices_;
    std::vector<std::vector<uint32_t>> combatObjectCells_;
    int mobileObjectGridWidth_ = 0;
    float maxMobileCollisionRadius_ = 0;
    float maxCombatCollisionRadius_ = 0;
    std::vector<uint32_t> staticObstructionIndices_;
    std::vector<std::vector<uint32_t>> staticObstructionCells_;
    mutable std::vector<PathGridCache> pathGridCache_;
    std::map<int,CoarsePathGrid> coarsePathGrids_;
    mutable bool pathGridHasGates_ = false;
    mutable uint32_t pathSearches_ = 0;
    mutable std::map<std::pair<int, int>, int>
        civilizationGraphicCache_;
    std::array<ScenarioPlayer, 16> players_{};
    std::array<uint8_t, 17> pathAttemptsLeft_{};
    uint32_t worldPlayerCount_ = 0;
    std::array<std::map<int, float>, 17> resources_{};
    std::array<std::set<int>, 17> researchedTechs_{};
    std::array<std::vector<int>, 17> researchedTechOrder_{};
    std::array<size_t, 17> civilizationEffectStart_{};
    std::array<float, 17> startupPopulationAdjustment_{};
    std::array<std::vector<int>, 17> civilizationEffects_{}, playerEffects_{};
    std::array<AiPlayerState, 17> aiPlayers_{};
    std::array<std::vector<uint32_t>, 17> aiTownCenters_{};
    struct AiWallSegment : RmsWallSegment {
        int wallMaster=-1, unexplored=0, buildable=0;
        bool gateReserved=false;
    };
    std::array<std::vector<std::vector<AiWallSegment>>,2> aiWallPlans_;
    std::vector<AiWallSegment> *aiWallSegments(int player,int plan);
    void surveyAiWallSegment(int player);
    const dat::Unit *aiWallUnit(int player,const std::string &symbol) const;
    enum class AiWallRequest { Segment, CompletePlan, Gate };
    bool aiWallRequest(int player,int plan,const dat::Unit *unit,AiWallRequest request,bool escrow,bool execute);
    void executeAiWall(int player,const AiWallSegment &segment,int prototype,bool gate);

    std::array<std::array<bool,2>,17> aiWallPlanEnabled_{};
    void initializeAiWallPlans(const Scenario &scenario);
    std::optional<uint32_t> aiMapId_;
    AiSessionContextSettings aiSessionContext_;
    std::vector<uint16_t> powerTiles_;
    std::vector<uint8_t> detectorTiles_,shieldTiles_;
    std::array<uint8_t,9> fieldAllies_{};
    std::array<float,3> commodityRates_{1.f,1.f,1.3f};
    std::array<int,3> commodityDemand_{};
    std::array<std::unordered_map<uint32_t,std::array<float,4>>,17> pendingProduction_;
    std::array<std::array<float,4>,17> aiEscrow_{},aiEscrowPercent_{};
    std::array<std::set<int>, 17> disabledTechs_{};
    std::array<std::set<int>, 17> disabledUnits_{};
    // A scenario-unlocked master can subsequently be enabled or disabled by research.
    std::array<std::unordered_map<int,bool>,17> scenarioUnitAvailability_{};
    std::vector<ScenarioTrigger> triggers_;
    float triggerClock_ = 0.f;
    std::vector<TriggerRuntime> triggerRuntime_;
    ScenarioInstructions scenarioInstructions_;
    struct IdleCycle {
        uint32_t last=0;
        std::deque<uint32_t> visitedHosts;
    };
    std::array<IdleCycle,2> idleCycles_;
    bool idleButtonActive_=false, idleButtonBright_=false;
    double idleButtonLastBlink_=0;
    bool objectivesChanged_=false;
    double objectiveNoticeStart_=1.;
    std::deque<Instruction> instructions_;
    std::string currentInstruction_;
    int currentInstructionPlayer_ = -1;
    float instructionTime_ = 0;
    float attackAlertCooldown_ = 0;
    std::string priorityNotice_;
    std::optional<std::array<float,2>> lastNotification_;
    enum class NoticeKind : uint8_t { Attack, Wildlife, TechLevel };
    NoticeKind noticeKind_ = NoticeKind::Attack;
    uint32_t nextSpawnId_ = 1;
    std::unordered_map<uint32_t,std::vector<size_t>> garrisonContents_;
    uint32_t nextMoveGroupId_ = 1;
    int difficulty_ = 2;
    double gameTime_ = 0;
    LocalSimulationClock localClock_;
    GenieOwnerSchedule actorOwnerSchedule_;
    RmsPrepassObserver prepassObserver_;
    BuildObserver buildObserver_;
    void traceAiBuild(const char *event,int player,int sequence,int prototype,
                      uint32_t worker=0,float x=0,float y=0) const;
    GatherObserver gatherObserver_;
    std::function<uint32_t()> aiBudgetClock_ = aiHostMilliseconds;
    AiTacticalTurns tacticalTurns_;
    LocalCommandQueue localCommands_;
    TacticalCommandQueue tacticalCommands_;
    std::array<bool,17> resignedPlayers_{};
    int victoryState_ = -1;
    struct HolocronControl {
        float remaining = -1.f;
        bool announced = false;
    };
    std::array<HolocronControl,17> holocronControl_{};
    struct {
        bool extended=false;
        std::array<bool,2> warned{};
    } holocronWarnings_;
    int startingHolocrons_ = 0;
    bool keyboardMouseControls_ = false;
    bool classicHudDiplomacyRequested_=false,classicHudTreeRequested_=false,classicHudChatRequested_=false;
    TerrainDetail terrainDetail_=TerrainDetail::High;
    bool friendOrEnemyColors_=false;
    bool classicHud_=false, classicHudRoot_=true, classicHudMenuRequested_=false, classicHudObjectivesRequested_=false;
    uint32_t classicGarrisonPressed_=0;
    uint32_t classicHudSubject_=0;
    ActionMenuTab classicHudTab_=ActionMenuTab::Units;
    static ActionMenuTab cycleBuildingTab(ActionMenuTab tab,bool forward) {
        using Tab=ActionMenuTab;
        if(tab==Tab::Economy) return forward?Tab::Military:Tab::Defense;
        if(tab==Tab::Military) return forward?Tab::Defense:Tab::Economy;
        return forward?Tab::Economy:Tab::Military;
    }
    struct HudButton {
        enum Kind { Empty, Action, Tab, Root, Garrison, Repair, Destroy, Formation, CancelTarget, RemoveRally, Buy, Sell } kind=Empty;
        ActionMenuTab tab=ActionMenuTab::Units;
        size_t option=0;
        int slp=50721, icon=-1, preferred=0, helpId=0;
        HudShortcut shortcut=HudShortcut::None;
        bool shortOnResources=false;
        std::string label;
    };
    std::vector<Object *> classicGarrisonMembers();
    void applyFormation(FormationType formation);
    void syncClassicHud();
    void cancelHudTarget();
    std::array<HudButton,16> classicHudButtons(bool includeKeyboardOnly=false);
    void handleClassicHudInput(InputState &input, bool allowOrders=true);
    void updateCamera(float dt,const InputState &input,bool blocked);
    void handleSelectionShortcuts(const InputState &input);
    static bool idleSelectionCandidate(const Object &object,bool military);
    void selectNextIdle(bool military);
    struct StatRow {
        int icon;
        std::string text;
        int help = -1; // original rollover (42xxx short, +1000 long)
    };
    std::vector<StatRow> selectionStats(const Object *panelObject);
    void renderClassicHud(Renderer &renderer,int width,int height);
    bool activateActionMenuOption(size_t optionIndex);
    void executeResearchCommand(uint32_t buildingId,int owner,int technologyId,bool computer);
    template<class Costs> bool payProductionCosts(int owner,const Costs &costs,bool feedback);
    void executeTrainingCommand(uint32_t buildingId,int owner,int unitId,bool computer=false);

    bool skirmish_ = false, skirmishConquest_ = false;
    MatchHistory matchHistory_;
    void sampleMatchHistory(bool force);
    float matchTime_ = 0, skirmishAiTime_ = 0;
    std::array<uint32_t, 3> skirmishCenters_{};
    static bool sustainsArmy(const Object &object);
    void updateScenarioDefeats();
    std::bitset<17> scenarioArmies_, scenarioDefeated_;
    void updateSkirmish(float dt);
    bool activateTwoPlayerMatch(bool initiallyExplored,int populationLimit,bool conquest,bool fallbackAi,std::string *err);
    void updateSkirmishArmy(int player);
    void finishMatch(int result);
    std::vector<AiPlayerFactPlayer> aiPlayerSlots() const;
    struct TributeDialog {
        bool open=false;
        std::vector<int> recipients;
        std::array<std::array<float,4>,9> amounts{};
    } tribute_;
    bool hasTributeSpaceport(int player) const;
    bool tributeRecipient(int player) const;
    void handleTributeInput(InputState &in,bool allowOrders);
    void renderTribute(Renderer &renderer,int width,int height);
    bool queueTribute(int from,int to,int type,float amount);
    bool aiDeleteObject(int player,const std::string &symbol,bool genericWorker);
    void applyPlayerResignation(int player);
    std::bitset<256> aiTriggerEvents_, aiScenarioSignals_;
    std::set<int> warnedEffects_;
    std::set<int> warnedConditions_;
    int localPlayer_ = 0;
    bool legacyHudReplay_=false,legacyTributeSlot_=false,legacyTributeInput_=false;
    int soundViewWidth_=960;
    std::optional<std::array<float,2>> previousView_;
    float viewOffsetY() const;
    void jumpCamera(float x,float y);
    float camX_ = 0, camY_ = 0; // world-pixel position of the screen centre
    float zoom_ = 1.0f;
    float cursorX_ = 0, cursorY_ = 0;
    float boxStartX_ = 0, boxStartY_ = 0, boxEndX_ = 0, boxEndY_ = 0;
    float commandMarkerX_ = 0, commandMarkerY_ = 0, commandMarkerTime_ = 0;
    uint32_t commandTargetId_ = 0;   // object an order was issued on
    float commandTargetTime_ = 0.0f; // its green acknowledgement blink
    void flashCommandTarget(const Object &target) {
        commandTargetId_ = target.spawnId;
        commandTargetTime_ = 1.0f;
        commandMarkerTime_ = 0.0f; // object orders show no ground marker
    }
    float selectionClickAge_ = 1000.0f;
    float animClock_ = 0.0f;
    size_t textureBudget_ = 64u * 1024u * 1024u;
    static constexpr int kReseedQueueMax = 40;
    std::array<int, 17> reseedQueue_{}; // prepaid farm reseeds per player
    struct PendingCarcass {
        const dat::Unit *deadUnit = nullptr;
        float amount = 0, decay = 0, x = 0, y = 0, facing = 0, dying = 0;
        int animalClass = -1, owner = 0;
        uint32_t animalId = 0;
    };
    std::vector<PendingCarcass> pendingCarcasses_;
    std::vector<std::array<float,3>> holocronDeathDrops_;
    float lastSelectionX_ = 0, lastSelectionY_ = 0;
    int lastSelectionUnitId_ = -1;
    std::vector<uint32_t> selectionOrder_;
    std::array<std::vector<uint32_t>,10> controlGroups_;
    bool cursorVisible_ = false, hudPointerVisible_ = false, popupHelp_ = false;
    bool oneButtonHints_=false;
    uint32_t hudHoverId_ = 0;
    bool hudAltGarrison_ = false;
    struct MapFlare {
        struct Mark { float x=0,y=0; double start=-100; };
        bool targeting=false, gold=false;
        double lastSwitch=0;
        std::array<Mark,5> rings{};
        size_t nextRing=0;
        std::vector<Mark> crosses;

        void place(float x,float y,double now) {
            targeting=false;
            if(!crosses.empty() && now<crosses.back().start) {crosses.clear();rings={};nextRing=0;}
            crosses.erase(std::remove_if(crosses.begin(),crosses.end(),[now](const Mark &m) {
                return now-m.start>=13.6;
            }),crosses.end());
            crosses.push_back({x,y,now});
            rings[nextRing]=crosses.back();
            nextRing=(nextRing+1)%rings.size();
        }
        void advance(double now) {
            // The minimap toggles once on a late redraw, even after a long gap.
            if(now<lastSwitch) {lastSwitch=now;gold=false;}
            if(now-lastSwitch>=.333-1e-9) {lastSwitch=now;gold=!gold;}
        }
    } mapFlare_;
    bool mapStatistics_=false, advancedMap_=false, mapTerrain_=true;
    int mapFilter_=1; // ClassicHudLayout::Normal
    CursorMode cursorMode_ = CursorMode::Normal;
    FormationType selectedFormation_ = FormationType::Line;
    // Destination of each active group move, so a formation change can
    // re-form the group on the way there instead of stopping it.
    std::unordered_map<uint32_t, std::array<float, 2>> moveGroupDestinations_;
    // A formation on the march: an invisible leader follows the group path
    // at the slowest member's speed and leaves a trail; each row's anchor
    // is its depth back along that trail, and members steer to their slot.
    struct MarchGroup {
        uint32_t attackTargetId = 0;
        uint32_t id = 0;
        std::vector<uint32_t> members;
        std::vector<std::array<float, 2>> offsets; // lateral, forward (<= 0)
        std::vector<std::array<float, 2>> columnOffsets;
        std::vector<std::array<float, 2>> path;
        size_t pathIndex = 0;
        float x = 0, y = 0, dirX = 1, dirY = 0;
        std::vector<std::array<float, 2>> trail; // newest first
        float spacing = 0.5f;
        bool straggling = false;
    };
    std::vector<MarchGroup> marchGroups_;
    bool releaseFormationAttackRanks(const std::vector<Object *> &members,Object &target);
    void updateMarchGroups(float dt);
    const std::vector<std::array<float, 2>> &marchOffsets(const MarchGroup &group) const;
    std::array<float, 2> marchTrailPoint(const MarchGroup &group, float depth) const;
    bool actionMenuOpen_ = false;
    uint32_t actionMenuObjectId_ = 0;
    ActionMenuTab actionMenuTab_ = ActionMenuTab::Units;
    size_t actionMenuSelection_ = 0;
    size_t actionMenuScroll_ = 0;
    const dat::Unit *placementUnit_ = nullptr;
    int placementFailureCode_ = 0;
    uint32_t placementBuilderId_ = 0;
    // Set when placement starts from the build menu, so the same press
    // that picked the item cannot also place it.
    bool placementJustBegun_ = false;
    const std::vector<Object *> *placementIgnore_ = nullptr; // walls a gate replaces
    const Object *visibleGatherPointOwner() const;
    uint32_t gatherPointBuildingId_ = 0; // "click an area to set gather point" mode
    bool gatherPointJustBegun_ = false;
public:
    bool gatherPointActiveForTesting(uint32_t id) const {
        const Object *unit = findObject(id);
        return unit && unit->rallyActive;
    }
    bool gatherPointCursorActiveForTesting() const {
        return gatherPointBuildingId_ != 0;
    }
    bool setGatherPointForTesting(uint32_t buildingId, float x, float y, uint32_t targetId = 0) {
        Object *b = findObject(buildingId);
        if (!b || !canSetGatherPoint(*b)) return false;
        b->rallyActive = true;
        b->rallyX = x;
        b->rallyY = y;
        b->rallyTargetId = targetId;
        return true;
    }
    bool queueUnitForTesting(uint32_t buildingId, int unitId);
    bool queueTechnologyForTesting(
        uint32_t buildingId, int technologyId);
private:
    // Wall placement (mouse mode 0x15 in the original): first press sets
    // the start tile, the preview follows the cursor, the next press
    // commits the L-shaped line of foundations.
    bool wallDragActive_ = false;
    int wallStartTileX_ = 0, wallStartTileY_ = 0;
    bool cheatMenuOpen_ = false;
    size_t cheatMenuSelection_ = 0;
    bool forceBuildCheat_ = false;
    bool fullTechTreeCheat_ = false;
    // Researched-tech derived caches (see unitAvailable/effectiveUnitForPlayer).
    uint64_t techGeneration_ = 1;
    mutable std::array<std::vector<int8_t>, 17> availableCache_{};
    mutable std::array<uint64_t, 17> availableCacheGeneration_{};
    mutable std::array<std::map<int,UnitPrototype>,17> unitPrototypes_{};
    mutable std::array<bool,17> unitPrototypesReady_{};
    struct ResearchMenuCacheEntry {
        uint64_t techGeneration = 0;
        int unitId = -1;
        std::vector<int> options;
        bool hasTab = false;
    };
    mutable std::unordered_map<
        uint32_t, ResearchMenuCacheEntry>
        researchMenuCache_;
    bool forceExploreCheat_ = false;
    bool forceSightCheat_ = false;
    bool garrisonCursorActive_ = false;
    bool repairCursorActive_ = false;
    bool attackGroundCursorActive_ = false;
    bool attackGroundJustBegun_ = false;
    bool unitCommandCursorActive_ = false;
    bool unitCommandJustBegun_ = false;
    UnitCommand pendingUnitCommand_ =
        UnitCommand::Stop;
    float ambienceTime_ = 2.0f;
    uint32_t ambienceSequence_ = 0;
    std::string statusMessage_;
    float statusTime_ = 0;
    bool boxSelectActive_ = false;
    bool debug_ = false;
    FrameStats stats_;
    size_t attackOrdersIssued_ = 0;
    size_t attacksLanded_ = 0;
    size_t unitsKilled_ = 0;
    size_t projectilesLaunched_ = 0;
    size_t attackPathsComputed_ = 0;
    size_t attackApproachRetries_ = 0;
    size_t automaticTargetsAcquired_ = 0;
    size_t retaliationOrders_ = 0;
    size_t armedBuildingsEngaged_ = 0;
    size_t attackModeChanges_ = 0;
    std::function<void(const std::string &)> log_;
    std::function<float(const std::string &)> playSound_;
    std::function<std::string(int,HudShortcut)> hudShortcutLabel_;
    std::function<void(int)> playInterfaceSound_;
    std::function<void(int,int,int)> playSpatialInterfaceSound_;
    std::function<void(int,int,int,int,SoundReplay)> playSpatialUnitSound_;
    std::function<void(int, int)> playUnitSound_;
    std::function<float(const std::string &)> playAmbientSound_;
};

} // namespace swgb
