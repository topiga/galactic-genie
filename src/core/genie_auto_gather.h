// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <unordered_map>
#include <vector>

namespace swgb {
// Player auto-gather list (614f10 / 615000). Each viewer remembers the tile first reported.
class GenieAutoGather {
public:
    struct Record { uint32_t id; uint8_t x,y; };
    static int groupForClass(int cls) {
        switch (cls) {
        case 31:return 0;
        case 27:return 1;
        case 23:case 24:case 25:return 2;
        case 30:return 3;
        case 29:return 4;
        default:return -1;
        }
    }
    static int distance(int x,int y,const Record &target) {
        const int dx=std::abs(x-target.x),dy=std::abs(y-target.y);
        return std::abs(dx-dy)+int(double(std::min(dx,dy))*1.4f+.61f);
    }
    void observe(uint32_t id,unsigned group,uint8_t x,uint8_t y,uint16_t viewers) {
        if (!viewers || group>=5) return;
        auto existing=membership_.find(id);
        if (existing!=membership_.end() && existing->second.group!=group) forget(id,0xffff);
        auto &entry=membership_[id];
        entry.group=uint8_t(group);
        auto &seen=entry.viewers;
        const uint16_t added=viewers & ~seen;
        if (!added) return;
        for (unsigned i=0;i<16;++i)
            if (added&(1u<<i)) rows_[i][group].push_back({id,x,y});
        seen|=added;
    }
    void forget(uint32_t id,uint16_t viewers) {
        auto it=membership_.find(id);
        if (it==membership_.end()) return;
        const uint16_t removed=it->second.viewers&viewers;
        for (unsigned i=0;i<16;++i) {
            if (!(removed&(1u<<i))) continue;
            auto &rows=rows_[i][it->second.group];
            auto slot=std::find_if(rows.begin(),rows.end(),[&](const Record &r){return r.id==id;});
            if (slot!=rows.end()) { *slot=rows.back(); rows.pop_back(); }
        }
        it->second.viewers&=~removed;
        if (!it->second.viewers) membership_.erase(it);
    }
    const std::vector<Record>& records(unsigned viewer,unsigned group) const {return rows_.at(viewer).at(group);}
private:
    std::array<std::array<std::vector<Record>,5>,16> rows_;
    struct Membership { uint16_t viewers=0; uint8_t group=0; };
    std::unordered_map<uint32_t,Membership> membership_;
};
}
