// SPDX-License-Identifier: GPL-3.0-or-later
// SWGB scenario header and terrain-map reader.
#pragma once

#include <array>
#include <cstdint>
#include <string>
#include <utility>
#include <vector>

namespace swgb {

struct ScenarioTile {
    uint8_t terrain = 0;
    uint8_t elevation = 0;
};

struct ScenarioMap {
    uint32_t width = 0;
    uint32_t height = 0;
    std::vector<ScenarioTile> tiles;
};

struct ScenarioUnit {
    float x = 0;
    float y = 0;
    float z = 0;
    uint32_t spawnId = 0;
    uint16_t unitId = 0;
    uint8_t state = 0;
    float rotation = 0;
    uint16_t initialFrame = 0;
    int32_t garrisonedInId = -1;
    uint8_t player = 0;
};

struct ScenarioPlayer {
    std::string name;
    int32_t nameStringId = -1; // Optional language resource. Keep the editor name for script lookups.
    std::string aiName;
    std::string aiSource;
    uint8_t aiType = 2; // Editor: 0 custom, 1 standard, 2 none.
    uint32_t civilization = 0;
    uint32_t color = UINT32_MAX;
    bool active = false;
    bool human = false;
    bool alliedVictory = false;
    float cameraX = -1;
    float cameraY = -1;
    std::array<float, 6> resources{};
    std::array<uint32_t, 16> diplomacy{};
    float populationLimit = 0;
    std::vector<int> disabledTechnologies;
    std::vector<int> disabledUnits; // Training and construction share unit prototype IDs.
    int32_t startingAge = -1; // Editor values 0–3 are Tech Levels 1–4, 4 is post-Tech Level 4.
};

struct ScenarioEffect {
    int32_t type = 0;
    std::vector<int32_t> fields;
    std::string message;
    std::string sound;
    std::vector<uint32_t> selectedUnitIds;
};

struct ScenarioCondition {
    int32_t type = 0;
    std::vector<int32_t> fields;
};

struct ScenarioTrigger {
    bool enabled = false;
    bool looping = false;
    bool completed = false;
    bool invalid = false;
    bool objective = false;
    int32_t objectiveOrder = -1;
    int32_t objectiveStringId = -1;
    int32_t initialElapsed = 0;
    std::string description;
    std::string name;
    std::vector<ScenarioEffect> effects;
    std::vector<int32_t> effectOrder;
    std::vector<ScenarioCondition> conditions;
    std::vector<int32_t> conditionOrder;
};

struct Scenario {
    std::string version;
    int32_t saveType = 0;
    uint32_t lastSaveTime = 0;
    std::string instructions;
    int32_t victoryType = 0;
    uint32_t enabledPlayerCount = 0;
    uint32_t playerSlotCount = 0; // Instantiated normal-player records, excluding Gaia.
    uint32_t nextUnitId = 0;
    float playerDataVersion = 0;
    std::string originalFilename;
    std::array<int32_t,3> briefingStringIds{-1,-1,-1}; // Objectives, hints, scouting report.
    std::string hints;
    std::string scouts;
    float cameraX = -1;
    float cameraY = -1;
    float mapCameraX = -1;
    float mapCameraY = -1;
    std::array<uint32_t, 16> civilizations{};
    std::array<ScenarioPlayer, 16> players{};
    ScenarioMap map;
    std::vector<ScenarioUnit> units;
    double triggerSystemVersion = 0;
    uint8_t objectiveState = 0;
    std::vector<ScenarioTrigger> triggers;
    std::vector<uint32_t> triggerOrder;
    std::vector<std::pair<std::string,std::string>> includedFiles;

    bool load(const std::vector<uint8_t> &scx, std::string *err = nullptr);
};

} // namespace swgb
