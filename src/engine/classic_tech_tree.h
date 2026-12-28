// SPDX-License-Identifier: GPL-3.0-or-later
// Included from classic_hud.h. The display graph includes future upgrades
// that are intentionally absent from a building's current command grid.
Game::TreeView Game::technologyTreeView() const {
    TreeView view;
    const auto &data=assets_.dat();
    const int player=localPlayer_;
    if(player<=0 || size_t(player)>players_.size()) return view;
    const int civ=civilizationForPlayer(player);
    if(civ<=0 || size_t(civ)>=data.civs.size()) return view;
    const auto &faction=data.civs[civ];
    const int offset=std::max(1,int(faction.iconSet))-1;
    view.civilization=commandText(assets_,10230+civ,factionName(civ).c_str());
    const auto price=[&](const auto &costs) {
        static constexpr const char *names[]={"Food","Carbon","Ore","Nova"};
        std::string line;
        for(const auto &c:costs) {
            if(!c.flag || c.type<0 || c.type>=4 || c.amount<=0) continue;
            if(!line.empty()) line+="   ";
            line+=commandText(assets_,4301+c.type,names[c.type])+" "+std::to_string(c.amount);
        }
        return line;
    };
    // A unit can be trainable later without being trainable now. Only
    // permanent restrictions should mark it unavailable in the browser.
    std::vector<bool> blockedUpgrade(faction.units.size());
    for(const auto &row:data.techTree.units) {
        if(size_t(row.id)<blockedUpgrade.size() && size_t(row.upgradeTech)<data.techs.size())
            blockedUpgrade[row.id]=disabledTechs_[player].count(row.upgradeTech)!=0;
    }
    const auto unitCard=[&](int id,int sheet) {
        const auto &u=faction.units[id];
        return TreeCard{id,sheet+offset,u.iconId,unitDisplayName(u),price(unitCosts(player,u)),
                        false,disabledUnits_[player].count(id)!=0 || blockedUpgrade[id],false};
    };
    // Index the age lists once. The starting research (0) has no age entry.
    std::vector<int> unitAge(faction.units.size(),-1),techAge(data.techs.size(),-1);
    for(const auto &age:data.techTree.ages) {
        if(age.id<1 || age.id>4) continue;
        for(int id:age.units) if(size_t(id)<unitAge.size()) unitAge[id]=age.id-1;
        for(int id:age.research) if(size_t(id)<techAge.size()) techAge[id]=age.id-1;
    }
    for(const auto &b:data.techTree.buildings) {
        if(size_t(b.id)>=faction.units.size() || !faction.units[b.id].exists) continue;
        TreeBranch branch{unitCard(b.id,kBuildingIconSlpBase),{}};
        for(int id:b.units) {
            if(size_t(id)>=unitAge.size() || unitAge[id]<0) continue;
            const auto &u=faction.units[id];
            if(!u.exists || (u.civilization && u.civilization!=civ)) continue;
            branch.levels[unitAge[id]].push_back(unitCard(id,kUnitIconSlpBase));
        }
        for(int id:b.research) {
            if(size_t(id)>=techAge.size() || techAge[id]<0) continue;
            const auto &t=data.techs[id];
            if(t.civ>=0 && t.civ!=civ) continue;
            branch.levels[techAge[id]].push_back({id,kTechnologyIconSlpBase+offset,t.iconId,
                technologyDisplayName(id),price(researchCosts(player,t)),true,
                disabledTechs_[player].count(id)!=0,researchedTechs_[player].count(id)!=0});
        }
        view.branches.push_back(std::move(branch));
    }
    return view;
}
