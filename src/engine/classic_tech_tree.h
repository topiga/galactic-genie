// SPDX-License-Identifier: GPL-3.0-or-later
// Included from classic_hud.h. The display graph includes future upgrades
// that are intentionally absent from a building's current command grid.
std::vector<Game::TreeView> Game::matchTechnologyTrees() const {
    std::vector<TreeView> views;
    views.push_back(technologyTreeView());
    std::set<int> seen{views.front().civilizationId};
    for(size_t slot=0;slot<players_.size() && slot<worldPlayerCount_;++slot) {
        if(!players_[slot].active) continue;
        const int faction=civilizationForPlayer(int(slot)+1);
        if(faction>0 && seen.insert(faction).second) {
            auto preview=technologyTreeView(faction);
            if(!preview.branches.empty()) views.push_back(std::move(preview));
        }
    }
    return views;
}

Game::TreeView Game::technologyTreeView(int previewCivilization) const {
    TreeView view;
    const auto &data=assets_.dat();
    const int player=localPlayer_;
    // A public civilization preview is available before a world exists.
    const bool preview=previewCivilization!=0;
    if(!preview && (player<=0 || size_t(player)>players_.size())) return view;
    const int civ=preview?previewCivilization:civilizationForPlayer(player);
    if(civ<=0 || size_t(civ)>=data.civs.size()) return view;
    const auto &faction=data.civs[civ];
    const int offset=std::max(1,int(faction.iconSet))-1;
    view.civilizationId=civ;
    // Opponent previews use only public DAT defaults, never live research,
    // unit overrides, discounts or the opponent's current tech level.
    view.level=preview?0:aiTechLevel(player);
    std::set<int> excluded;
    if(preview && size_t(faction.techTreeId)<data.effects.size()) {
        for(const auto &effect:data.effects[faction.techTreeId].commands)
            if(effect.type==102 && effect.d>=0 && effect.d<float(data.techs.size()))
                excluded.insert(int(effect.d));
    }
    const auto &locked=preview?excluded:disabledTechs_[player];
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
    std::vector<int> unitGroup(faction.units.size(),-1),techGroup(data.techs.size(),-1);
    for(const auto &row:data.techTree.research)
        if(size_t(row.id)<techGroup.size()) techGroup[row.id]=row.group;
    std::vector<bool> blockedUpgrade(faction.units.size());
    for(const auto &row:data.techTree.units) {
        if(size_t(row.id)<unitGroup.size()) unitGroup[row.id]=row.group;
        if(size_t(row.id)<blockedUpgrade.size() && size_t(row.upgradeTech)<data.techs.size())
            blockedUpgrade[row.id]=locked.count(row.upgradeTech)!=0;
    }
    const auto unitCard=[&](int id,int sheet) {
        const auto &u=faction.units[id];
        return TreeCard{id,sheet+offset,u.iconId,unitDisplayName(u),preview?price(u.costs):price(unitCosts(player,u)),
                        false,(!preview && disabledUnits_[player].count(id)!=0) || blockedUpgrade[id],false,unitGroup[id]};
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
                technologyDisplayName(id),preview?price(t.costs):price(researchCosts(player,t)),true,
                locked.count(id)!=0,!preview && researchedTechs_[player].count(id)!=0,techGroup[id]});
        }
        // Place continuing chains first, then fill the free columns in DAT
        // group order. Some Jedi groups have two upgrades at the same level.
        for(size_t age=0;age<branch.levels.size();++age) {
            auto &cards=branch.levels[age];
            std::stable_sort(cards.begin(),cards.end(),[](const auto &a,const auto &b){
                return a.group<b.group;
            });
            std::set<size_t> occupied;
            if(age) for(auto &card:cards) {
                if(card.group<0) continue;
                for(const auto &prior:branch.levels[age-1]) {
                    if(prior.group!=card.group || !occupied.insert(prior.column).second) continue;
                    card.column=prior.column;
                    card.linkedAbove=true;
                    break;
                }
            }
            size_t next=0;
            for(auto &card:cards) if(!card.linkedAbove) {
                while(!occupied.insert(next).second) ++next;
                card.column=next++;
            }
        }
        view.branches.push_back(std::move(branch));
    }
    return view;
}

// The results panel counts research rows and unit upgrades separately.
// 5c5c70 skips initial unit enablement and counts tree states 2, 4 and 5.
// Compute this on the results screen only, never on every F4 redraw.
int Game::researchCapacity(int player) const {
    if(player<=0 || size_t(player)>players_.size() || size_t(player)>=disabledTechs_.size())return 0;
    const auto &data=assets_.dat();
    const int civ=civilizationForPlayer(player);
    const auto eligible=[&](int id,int state) {
        if(id<0 || size_t(id)>=data.techs.size() || (state!=2 && state!=4 && state!=5))return false;
        const int faction=data.techs[id].civ;
        return (faction==-1 || faction==civ) && !disabledTechs_[player].count(id);
    };
    int total=0;
    for(const auto &row:data.techTree.research)total+=eligible(row.id,row.status);
    for(const auto &row:data.techTree.units)total+=eligible(row.upgradeTech,row.status);
    return total;
}
