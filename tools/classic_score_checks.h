// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "../src/engine/classic_score.h"

static void classicScoreChecks(swgb::Assets &assets) {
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
    ranks={{{1,100,0},{2,90,0},{3,100,0},{4,110,0}}};
    rankClassicScores(ranks,4,[](int a,int b){return a%2==b%2;});
    check(ranks[0].id==4 && ranks[1].id==2 && ranks[2].id==3 && ranks[3].id==1,
          "Tied F4 teams stay together before personal score and player number break ties");
    ranks={{{1,210,0},{2,210,0},{3,210,0}}};
    rankClassicScores(ranks,3,[](int,int){return false;});
    check(ranks[0].id==3 && ranks[1].id==2 && ranks[2].id==1,
          "Equal solo scores display higher player numbers first from the bottom");
    std::array<Game::ScoreRow,2> rows{};
    rows[0].id=1;rows[0].points.assets=500;
    rows[1].id=2;rows[1].points.assets=700;rows[1].resigned=true;
    const auto count=collectClassicRanks(ranks,rows);
    rankClassicScores(ranks,count,[](int,int){return true;});
    check(count==2 && ranks[0].id==2 && ranks[0].struck && !ranks[1].struck &&
          ranks[0].teamScore==120 && ranks[1].teamScore==120,
          "Resigned players retain their F4 row, strikeout and team contribution");
    const int jobs[][3]={{56,57,13},{118,212,11},{120,354,8},{122,216,7},{123,218,6},
                         {124,220,5},{156,222,10},{214,259,9},{579,581,27},{590,592,14}};
    bool roles=true;
    for(const auto &job:jobs)
        for(int id:{job[0],job[1]})
            roles &= economicStatRow(58,id,false)==job[2] && economicStatRow(58,id,true)==12;
    check(roles && economicStatRow(58,83,false)==0 && economicStatRow(58,293,false)==0 &&
          economicStatRow(14,13,true)==3 && economicStatRow(14,13,false)==0 &&
          economicStatRow(12,83,false)==23 && economicStatRow(45,83,true)==23 &&
          economicStatRow(47,123,false)==0,
          "Economic statistics count specialists, idle workers, trawlers and both trade classes");
    check(combatStatRow(47)==20 && combatStatRow(45)==25 && combatStatRow(14)==25 &&
          combatStatRow(39)==18 && combatStatRow(63)==19 && combatStatRow(18)==0,
          "Scouts, economic units, naval and air classes use original combat buckets");
    for(int civ=1;civ<=8;++civ) {
        const auto &droid=assets.dat().civs.at(civ).units.at(1239);
        std::array<int,29> counts{};
        countCombatUnit(counts,droid.cls,droid.id);
        check(counts[17]==1 && counts[21]==1,"Explosive Droid adds to both F4 combat totals");
        countCombatUnit(counts,52,1);
        check(counts[17]==1 && counts[21]==2,"Ordinary trooper only adds to the trooper total");
    }
    check(showsMarketPrices(84) && !showsMarketPrices(530),
          "Only a standard Spaceport reveals F4 market prices");
    Scenario scene;
    scene.map.width=scene.map.height=40;
    scene.map.tiles.resize(1600);
    scene.nextUnitId=1;
    scene.playerSlotCount=scene.enabledPlayerCount=2;
    for(int p=0;p<2;++p) {
        scene.players[p].active=true;
        scene.players[p].civilization=scene.civilizations[p]=1;
        scene.players[p].diplomacy.fill(3);
        scene.players[p].diplomacy[p+1]=0;
    }
    Game game(assets);std::string error;
    check(game.initScenario(scene,&error),error.c_str());
    const auto center=game.spawnObjectForTesting(1,109,1,12,12);
    const auto attacker=game.spawnObjectForTesting(1,307,2,24,24);
    check(center && attacker && game.damageObjectForTesting(center,100000,attacker),"Score building impact");
    game.damageObjectForTesting(center,100000,attacker);
    const auto result=game.matchScores();
    check(result.size()==2 && result[1].points.military()==75 && game.resource(2,43)==1 &&
          game.resource(1,155)==1,"The Command Center contributes 375 once before removal");
    const auto builder=game.spawnObjectForTesting(1,83,2,18,18);
    const int base=game.matchScores()[1].points.assets;
    int society=0;
    for(int id:{1211,276}) {
        const auto site=game.spawnFoundationForTesting(1,id,2,id==1211?14:28,24,{builder});
        check(site && game.matchScores()[1].points.assets==base &&
              game.matchScores()[1].points.society()==society,"Society foundation is not a paid economic unit");
        check(game.completeFoundationForTesting(site),"Complete society building");
        game.update(.075f,{});
        society+=id==1211?110:1800;
        check(game.matchScores()[1].points.society()==society &&
              game.matchScores()[1].points.assets==base,"Credit completed society cost once");
        game.damageObjectForTesting(site,100000,0);
        game.update(.075f,{});
        check(game.matchScores()[1].points.society()==society,"Destruction preserves construction score");
    }
    std::puts("PASS: classic score ledger, allied averages and combat statistics classes");
}
