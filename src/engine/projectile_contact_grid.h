// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "../core/genie_update_list.h"
#include <algorithm>
#include <array>
#include <vector>

namespace swgb {
// 4b1dd0 stores a body in the smallest power-of-two square containing its
// entire footprint. The finest squares are eight original map tiles wide.
class ProjectileContactGrid {
public:
    using Box=std::array<float,4>;
    void reset(int mapSize) {
        mapSize_=mapSize;
        levels_.clear();
        registrations_.clear();
        int shift=3;
        while ((1<<shift)<=mapSize) ++shift;
        for (int side=1;shift>=3;--shift,side*=2)
            levels_.push_back({shift,side,std::vector<GenieUpdateList>(size_t(side)*side)});
    }

    void registerBody(size_t body,const Box &bounds) {
        if (registrations_.size()<=body) registrations_.resize(body+1);
        const auto location=cell(bounds);
        auto &old=registrations_[body];
        if (old.level==location.level && old.cell==location.cell) return;
        removeBody(body);
        old=location;
        old.slot=levels_[old.level].cells[old.cell].append(body);
    }

    void removeBody(size_t body) {
        if (registrations_.size()<=body) return;
        auto &old=registrations_[body];
        if (old.level<0) return;
        const size_t moved=levels_[old.level].cells[old.cell].remove(old.slot);
        if (moved!=GenieUpdateList::npos) registrations_[moved].slot=old.slot;
        old={};
    }

    // Visit in the original broad-phase order. The full caller accepts up
    // to 25 physical intersections; 5524b0 then prepends each accepted body.
    template<class Visit>
    void visit(const Box &bounds,Visit visitBody) const {
        if (levels_.empty()) return;
        const auto common=cell(bounds);
        const auto visitCell=[&](int level,int col,int row) {
            const auto &grid=levels_[level];
            const auto &bodies=grid.cells[size_t(row)*grid.side+col];
            for (size_t i=0;i<bodies.size();++i)
                if (!visitBody(bodies[i])) return false;
            return true;
        };
        for (int level=common.level;level>=0;--level) {
            const int shift=levels_[level].shift;
            if (!visitCell(level,tile(bounds[0])>>shift,tile(bounds[1])>>shift)) return;
        }
        for (int level=common.level+1;level<int(levels_.size());++level) {
            const int shift=levels_[level].shift;
            for (int row=tile(bounds[1])>>shift;row<=tile(bounds[3])>>shift;++row)
                for (int col=tile(bounds[0])>>shift;col<=tile(bounds[2])>>shift;++col)
                    if (!visitCell(level,col,row)) return;
        }
    }

private:
    struct Level { int shift,side; std::vector<GenieUpdateList> cells; };
    struct Registration { int level=-1,cell=-1; size_t slot=0; };
    int tile(float coordinate) const {return std::clamp(int(coordinate),0,mapSize_);}
    Registration cell(const Box &bounds) const {
        const int x=tile(bounds[0]),y=tile(bounds[1]);
        const int delta=(x^tile(bounds[2])) | (y^tile(bounds[3]));
        int level=int(levels_.size())-1;
        while (level>0 && (delta>>levels_[level].shift)!=0) --level;
        const auto &grid=levels_[level];
        return {level,(y>>grid.shift)*grid.side+(x>>grid.shift),0};
    }
    int mapSize_=0;
    std::vector<Level> levels_;
    std::vector<Registration> registrations_;
};
}
