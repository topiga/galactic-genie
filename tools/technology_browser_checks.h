// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

[[gnu::noinline]] static void technologyBrowserChecks(swgb::Assets &assets) {
    swgb::Game game(assets);
    const auto &data=assets.dat();
    for(int civ=1;civ<=8;++civ) {
        std::string error;
        check(game.initSkirmish(10,&error,true,civ,3),error.c_str());
        const auto rng=game.legacyRandomForTesting();
        const auto view=game.technologyTreeView();
        check(!view.civilization.empty() && !view.branches.empty(),"Missing civilization tree");
        std::set<int> units,research;
        for(const auto &branch:view.branches) {
            for(size_t level=0;level<branch.levels.size();++level) {
                for(const auto &card:branch.levels[level]) {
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
