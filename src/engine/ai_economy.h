// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "ai_resource_selection.h"
#include <algorithm>
#include <array>
#include <cstdint>
#include <unordered_map>
#include <unordered_set>
#include <optional>
#include <vector>
namespace swgb {
struct AiEconomicWorker {
    int32_t id=-1,resource=-1,batch=-1,completed=-1;
    uint32_t lastUpdate=0;
};
struct AiEconomyState {
    // Ordered native admission adapters for original civilian/owned-building registries.
    std::vector<int32_t> civilianIds,depotIds,civilianExplorers,pendingCivilianAssignments;
    std::array<AiEconomicWorker,125> economicWorkers{};
    std::array<AiResourceBucket,4> resources;
    std::unordered_map<uint32_t,std::pair<int,size_t>> resourceSlots;
    std::unordered_map<int32_t,std::pair<int,int>> depotPrototypes;
    std::unordered_set<uint32_t> visibleResources;
    std::unordered_map<uint32_t,size_t> firstSightResources;
    std::array<bool,4> pendingDepotRefresh{}; // Retry unsupported native region callbacks without losing events.
    std::optional<uint32_t> foodRefreshTime; // Captured constructor RNG metadata; absent for unsupported startup paths.
    int32_t nextCivilianId=-1;
    int explorerQuota=0,gathererQuota=0;
    std::array<int,4> resourceOrder{0,1,2,3};
    std::array<int32_t,4> desired{},assigned{};
};

// 5a05f0 resumes by object ID even when the ordered civilian list has changed.
template<class Expired,class Visit>
bool visitAiGatherers(AiEconomyState &economy,Expired expired,Visit visit) {
    const auto &ids=economy.civilianIds;
    auto &cursor=economy.nextCivilianId;
    if (!ids.empty() && cursor==-1) {
        cursor=ids.front();
        if (expired()) return false;
    }
    auto next=std::find(ids.begin(),ids.end(),cursor);
    while (next!=ids.end()) {
        const bool poll=visit(*next++);
        if (poll && next!=ids.end()) {
            cursor=*next;
            if (expired()) return false;
        }
    }
    cursor=-1;
    return true;
}
} // namespace swgb
