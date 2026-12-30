// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <algorithm>
#include <array>
#include <cstddef>

namespace swgb {
// Each original score entry truncates its attribute before dividing.
// In particular, adding all four stockpiles before division overcounts.
struct ClassicScore {
    std::array<int,4> stock{};
    int exploredPercent=0, assets=0, research=0, defeated=0, other=0;
    int tributePaid=0, tributeReceived=0;

    int military() const { return defeated/5; }
    int technology() const { return research/5+10*exploredPercent; }
    int society() const { return other/5; }
    int total() const { return military()+economy()+technology()+society(); }
    int economy() const {
        int points=assets/5;
        for(int amount:stock)points+=amount/10;
        return points+std::max(0,(tributePaid-tributeReceived)/10);
    }
};

template<class Costs> int classicPaidCost(const Costs &costs) {
    int value=0;
    for(const auto &cost:costs)
        if(cost.type>=0 && (cost.flag&255)==1)value+=cost.amount;
    return value;
}

struct ClassicRank {
    int id, score, teamScore;
    bool operator<(const ClassicRank &other) const {
        return teamScore!=other.teamScore ? teamScore>other.teamScore : score>other.score;
    }
};

// Average mutually allied victory partners, then display high team
// scores first from the bottom. Equal teams sort by personal score.
template<class Allies>
void rankClassicScores(std::array<ClassicRank,8> &ranks,std::size_t count,Allies allies) {
    for(std::size_t i=0;i<count;++i) {
        auto &rank=ranks[i];
        rank.teamScore=rank.score;
        int members=1;
        for(std::size_t j=0;j<count;++j) {
            if(i==j || !allies(rank.id,ranks[j].id))continue;
            rank.teamScore+=ranks[j].score;
            ++members;
        }
        rank.teamScore/=members;
    }
    std::stable_sort(ranks.begin(),ranks.begin()+count);
}

// Economic view uses the source class before the normalized resource.
// Fish, crops and livestock all deliver food but have different job labels.
inline int gatherStatRow(int cls,int resource) {
    switch(cls) {
    case 7: return 9;
    case 1: return 14;
    case 4: case 60: return 7;
    case 23: case 25: return 13;
    default: break;
    }
    switch(resource) {
    case 1: return 6;
    case 2: return 5;
    case 3: return 27;
    default: return 8;
    }
}

// Combat view groups object classes by localized statistics row.
// Indices correspond to the installed language table, starting at 20500.
inline int combatStatRow(int cls) {
    switch(cls) {
    case 9: case 10: return 15;
    case 11: case 13: case 15: case 16: case 17: return 16;
    case 32: case 33: case 34: case 35: case 36: return 17;
    case 37: case 38: case 39: case 40: return 18;
    case 43: case 48: case 59: case 62: case 63: case 64: return 19;
    case 47: case 53: return 20;
    case 49: case 52: case 55: case 56: return 21;
    case 50: case 51: return 22;
    case 54: return 24;
    case 14: case 45: case 58: return 25;
    case 57: return 26;
    case 44: return 28;
    default: return 0;
    }
}
} // namespace swgb
