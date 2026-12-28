// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "bytes.h"
#include <utility>

namespace swgb::dat {

// The display graph is distinct from the rules that enable research. IDs
// index the relevant DAT table and are not offsets into these vectors.
struct TreeConnection {
    struct Link { int32_t id,kind; };
    int32_t id=-1,location=-1;
    int32_t group=-1; // shared by successive unit or research upgrades
    int32_t upgradeTech=-1; // unit rows only, distinct from initial enablement
    uint8_t status=0;
    std::vector<int32_t> buildings,units,research;
    std::vector<Link> links;
};
struct TechTree {
    int32_t unitGroups=0;
    std::vector<TreeConnection> ages,buildings,units,research;
};

inline TechTree readTreeLayout(ByteReader &r,bool wide) {
    constexpr int slots=20,zones=20,ages=5;
    const auto ageCount=r.u8();
    const auto buildingCount=r.u8();
    const int unitCount=wide?r.i16():r.u8();
    const auto researchCount=r.u8();
    TechTree tree;
    tree.unitGroups=r.i32();
    // Even a unit without children needs 194 bytes including the link arrays.
    if(unitCount<0 || size_t(unitCount)>r.remaining()/194) throw FormatError("invalid tree unit count");
    const auto list=[&]() { return r.vec<int32_t>(r.u8()); };
    enum class Kind { Age, Building, Unit, Research };
    const auto read=[&](std::vector<TreeConnection> &rows,int count,Kind kind) {
        rows.resize(count);
        for(auto &row:rows) {
            row.id=r.i32();
            row.status=r.u8();
            if(kind==Kind::Unit || kind==Kind::Research) row.location=r.i32();
            if(kind!=Kind::Unit) {
                row.buildings=list();
                row.units=list();
                row.research=list();
            }
            const auto used=r.i32();
            if(used<0 || used>slots) throw FormatError("invalid tree link count");
            int32_t ids[slots],kinds[slots];
            r.array(ids,slots);
            r.array(kinds,slots);
            for(int i=0;i<used;++i) row.links.push_back({ids[i],kinds[i]});
            if(kind==Kind::Unit) {
                row.group=r.i32();
                row.units=list();
                r.i32();
                row.upgradeTech=r.i32();
                r.skip(2*4);
            } else if(kind==Kind::Research) {
                row.group=r.i32();
                r.skip(2*4);
            } else if(kind==Kind::Age) r.skip(1+2*zones+1+4);
            else r.skip(1+2*ages+2*4);
        }
    };
    read(tree.ages,ageCount,Kind::Age);
    read(tree.buildings,buildingCount,Kind::Building);
    read(tree.units,unitCount,Kind::Unit);
    read(tree.research,researchCount,Kind::Research);
    return tree;
}

// Only publish a graph after a layout consumes the entire DAT tail.
inline bool readTechTree(ByteReader tail,TechTree &out) {
    for(bool wide:{false,true}) {
        auto trial=tail;
        try {
            auto tree=readTreeLayout(trial,wide);
            if(trial.remaining()) continue;
            out=std::move(tree);
            return true;
        } catch(const FormatError &) {}
    }
    return false;
}
} // namespace swgb::dat
