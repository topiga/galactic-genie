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
    int group=0;
    bool struck=false;
    bool operator<(const ClassicRank &other) const {
        if(teamScore!=other.teamScore)return teamScore>other.teamScore;
        if(group!=other.group)return group>other.group;
        if(score!=other.score)return score>other.score;
        return id>other.id;
    }
};

// F4 keeps defeated players in the standings and in team averages.
// Font 8 is the same counter face as font 11 with strikeout enabled.
template<class Rows>
std::size_t collectClassicRanks(std::array<ClassicRank,8> &ranks,const Rows &entries) {
    std::size_t count=0;
    for(const auto &entry:entries) {
        if(count==ranks.size())break;
        const int score=entry.points.total();
        ranks[count++]={entry.id,score,score,0,entry.resigned};
    }
    return count;
}

// Average mutually allied victory partners, then display high team
// scores first from the bottom. Tied teams stay together in reverse
// discovery order, then sort by personal score and player number.
template<class Allies>
void rankClassicScores(std::array<ClassicRank,8> &ranks,std::size_t count,Allies allies) {
    int groups=0;
    for(std::size_t i=0;i<count;++i)ranks[i].group=0;
    for(std::size_t i=0;i<count;++i) {
        auto &rank=ranks[i];
        if(!rank.group)rank.group=++groups;
        rank.teamScore=rank.score;
        int members=1;
        for(std::size_t j=0;j<count;++j) {
            if(i==j || !allies(rank.id,ranks[j].id))continue;
            if(!ranks[j].group)ranks[j].group=rank.group;
            rank.teamScore+=ranks[j].score;
            ++members;
        }
        rank.teamScore/=members;
    }
    std::stable_sort(ranks.begin(),ranks.begin()+count);
}

// F4 checks only the standard Spaceport counter. Scenario ports (530)
// still permit trading, but do not reveal the three market price rows.
inline bool showsMarketPrices(int prototype) { return prototype==84; }

// F4 counts the current worker prototype, which can outlive its source
// during delivery. An unassigned worker walking to a point has no job row.
inline int economicStatRow(int cls,int role,bool idle) {
    if(cls==12 || cls==45)return 23;
    if(cls==14)return idle?3:0;
    if(cls!=58)return 0;
    if(idle)return 12;
    switch(role) {
    case 56:  case 57:  return 13; // fisher
    case 118: case 212: return 11; // builder
    case 120: case 354: return 8;  // forager
    case 122: case 216: return 7;  // hunter
    case 123: case 218: return 6;  // carbon
    case 124: case 220: return 5;  // ore
    case 156: case 222: return 10; // repairer
    case 214: case 259: return 9;  // farmer
    case 579: case 581: return 27; // nova
    case 590: case 592: return 14; // herder
    default: return 0;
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

inline void countCombatUnit(std::array<int,29> &counts,int cls,int prototype) {
    if(const int label=combatStatRow(cls))++counts[label];
    // The F4 heavy weapons total also reads the Explosive Droid's
    // prototype counter, independently of its class in the trooper row.
    if(prototype==1239)++counts[17];
}
} // namespace swgb
