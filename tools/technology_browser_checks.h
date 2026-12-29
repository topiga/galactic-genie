// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

[[gnu::noinline]] static void technologyBrowserChecks(swgb::Assets &assets) {
    swgb::Game game(assets);
    const auto &data=assets.dat();
    for(int civ=1;civ<=8;++civ) {
        std::string error;
        check(game.initSkirmish(10,&error,true,civ,3),error.c_str());
        const auto rng=game.legacyRandomForTesting();
        // Windows Empire has 85 research entries and 21 applicable upgrades.
        // Remaining expected totals are from the installed civilization tables.
        constexpr int capacities[]={0,106,105,100,102,107,100,107,99};
        check(game.researchCapacity(1)==capacities[civ] && game.researchCapacity(2)==capacities[3] &&
              game.researchCapacity(0)==0 && game.researchCapacity(99)==0,
              "Results use each civilization's research and upgrade denominator");
        const auto trees=game.matchTechnologyTrees();
        check(trees.size()==(civ==3?1u:2u),"Match list should contain each civilization once");
        const auto &view=trees.front();
        check(view.civilizationId==civ && view.level==1,"Local civilization must appear first");
        if(civ!=3) {
            const auto &preview=trees.back();
            check(preview.civilizationId==3 && !preview.level,"Faction preview must hide the opponent's tech level");
            for(const auto &branch:preview.branches)
                for(const auto &level:branch.levels)
                    for(const auto &card:level)
                        check(!card.completed,"Preview exposed live research");
        }
        check(!view.civilization.empty() && !view.branches.empty(),"Missing civilization tree");
        std::set<int> units,research;
        bool mounted=false,heavy=false,advanced=false;
        for(const auto &branch:view.branches) {
            for(size_t level=0;level<branch.levels.size();++level) {
                std::set<size_t> columns;
                for(const auto &card:branch.levels[level]) {
                    check(columns.insert(card.column).second,"Overlapping technology cards");
                    if(card.linkedAbove) {
                        check(level>0,"A first-level card cannot have a predecessor");
                        const auto &prior=branch.levels[level-1];
                        check(std::any_of(prior.begin(),prior.end(),[&](const auto &other) {
                            return other.column==card.column && other.group==card.group;
                        }),"Technology connector has no matching predecessor");
                    }
                    // The Windows Empire tree crosses out only the final
                    // mounted upgrade, even before reaching level two.
                    if(civ==1 && !card.research) {
                        if(card.id==359) mounted=!card.disabled && card.column==0 && !card.linkedAbove;
                        if(card.id==391) heavy=!card.disabled && card.column==0 && card.linkedAbove;
                        if(card.id==329) advanced=card.disabled && card.column==0 && card.linkedAbove;
                    }
                    if(civ==1 && card.research && (card.id==197 || card.id==199 || card.id==203))
                        check(card.column==2 && card.linkedAbove==(card.id!=197),"Scanner upgrade column");
                    const auto *sheet=assets.interfaceSheet(card.sheet);
                    check(sheet && size_t(card.icon)<sheet->frames.size() && !card.name.empty(),
                          "Missing technology tree icon or name");
                    auto &ids=card.research?research:units;
                    check(ids.insert(card.id).second,"Duplicate technology tree card");
                    const auto &age=data.techTree.ages.at(level);
                    const auto &list=card.research?age.research:age.units;
                    check(std::find(list.begin(),list.end(),card.id)!=list.end(),"Incorrect tree level");
                }
            }
        }
        if(civ==1) check(mounted && heavy && advanced,"Empire mounted upgrade restrictions");
        check(!units.empty() && !research.empty(),"Empty technology tree");
        for(const auto &age:data.techTree.ages) {
            for(int id:age.units) {
                const auto &unit=data.civs.at(civ).units.at(id);
                check(bool(units.count(id))==(unit.exists && (!unit.civilization || unit.civilization==civ)),
                      "Technology tree unit civilization mismatch");
            }
            for(int id:age.research) {
                const int owner=data.techs.at(id).civ;
                check(bool(research.count(id))==(owner<0 || owner==civ),"Tree research civilization mismatch");
            }
        }
        check(rng==game.legacyRandomForTesting(),"Inspecting the technology tree consumed simulation RNG");
    }
    std::puts("PASS: technology tree cards, levels, icons and civilization filters across eight factions");
}
