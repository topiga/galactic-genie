// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "../src/engine/classic_score.h"

static void classicScoreChecks() {
    using namespace swgb;
    // Windows score entries from an idle human and an expanding opponent.
    // These are ledger inputs, which can lag behind the current inventory.
    check(ClassicScore{{200,200,250,100},2,575}.total()==210 &&
          ClassicScore{{224,57,25,187},95,3210,1335}.total()==1906 &&
          ClassicScore{{240,31,38,226},96,3460,1335}.total()==1971,
          "Stockpile and exploration contributions truncate independently");
    ClassicScore trade{};
    trade.tributePaid=70;trade.tributeReceived=49;
    trade.defeated=54;trade.other=84;
    check(trade.total()==28,"Net tribute and two independent military cost entries");
    trade.tributeReceived=90;
    check(trade.total()==26,"Receiving tribute cannot produce a negative entry");
    std::array<ClassicRank,8> ranks{{{1,210,0},{2,1971,0},{3,1040,0}}};
    rankClassicScores(ranks,3,[](int a,int b){return a<=2 && b<=2;});
    check(ranks[0].id==2 && ranks[1].id==1 && ranks[2].id==3 &&
          ranks[0].teamScore==1090 && ranks[1].teamScore==1090 && ranks[2].teamScore==1040,
          "Mutual teams use an integer average then break ties by personal score");
    check(combatStatRow(47)==20 && combatStatRow(45)==25 && combatStatRow(14)==25 &&
          combatStatRow(39)==18 && combatStatRow(63)==19 && combatStatRow(18)==0,
          "Scouts, economic units, naval and air classes use original combat buckets");
    std::puts("PASS: classic score ledger, allied averages and combat statistics classes");
}
