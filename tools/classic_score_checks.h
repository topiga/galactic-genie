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
    check(gatherStatRow(assets.dat().civs.at(0).units.at(69).cls,0)==13 &&
          gatherStatRow(assets.dat().civs.at(0).units.at(450).cls,0)==13 &&
          gatherStatRow(27,0)==8 && gatherStatRow(7,0)==9 && gatherStatRow(1,0)==14 &&
          gatherStatRow(4,0)==7 && gatherStatRow(60,0)==7 &&
          gatherStatRow(31,1)==6 && gatherStatRow(30,2)==5 && gatherStatRow(29,3)==27,
          "Economic statistics distinguish fishing from other food jobs and raw materials");
    check(combatStatRow(47)==20 && combatStatRow(45)==25 && combatStatRow(14)==25 &&
          combatStatRow(39)==18 && combatStatRow(63)==19 && combatStatRow(18)==0,
          "Scouts, economic units, naval and air classes use original combat buckets");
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
