// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

static void monumentVictoryChecks(swgb::Assets &assets) {
    using namespace swgb;
    for (const int mode : {0,1}) {
        for (const bool allied : {false,true}) {
            Scenario scene;
            scene.map.width=scene.map.height=40;
            scene.map.tiles.resize(1600);
            scene.nextUnitId=1;
            scene.playerSlotCount=2;
            scene.victoryType=mode;
            for (int i=0;i<2;++i) {
                auto &player=scene.players[i];
                player.active=player.human=true;
                player.civilization=scene.civilizations[i]=1;
                player.name=i?"Opponent":"Local";
                player.diplomacy[i?1:2]=allied ? 0 : 3;
                player.alliedVictory=allied;
            }
            Game game(assets);
            std::string err;
            check(game.initScenario(scene,&err),err.c_str());
            game.setInitiallyExploredForTesting(false);
            std::vector<int> cues;
            game.setInterfaceSoundPlayer([&](int id){cues.push_back(id);});
            const auto builder=game.spawnObjectForTesting(1,83,2,2.5f,3.5f);
            const auto first=game.spawnFoundationForTesting(1,276,2,12.005f,14.995f,{builder});
            check(first!=0,"Place a Monument foundation");
            for (int i=0;i<10;++i) game.update(.25f,{});
            check(cues.empty(),"An untouched construction site keeps its location private");
            check(game.tileVisibilityForTesting(12,14)==0,"The opponent cannot see the untouched site");
            for (int i=0;i<500 && game.objectHitPoints(first)<=1.f;++i) game.update(.075f,{});
            check(game.objectHitPoints(first)>1.f,"The assigned worker reaches the foundation and starts construction");
            game.update(.25f,{});
            check(game.tileVisibilityForTesting(12,14)==(mode==0?2:0) && game.tileVisibilityForTesting(15,14)==0,
                  "Starting construction reveals the footprint up to its original fractional tile boundary");
            check(cues==(mode==0?std::vector<int>{50308}:std::vector<int>{}),
                  "The foundation announces once in Standard victory");
            check(game.completeFoundationForTesting(first),"Complete the first Monument foundation");
            game.update(.25f,{});
            check(game.tileVisibilityForTesting(17,14)==(mode==0?2:0),"The completed Monument reveals its full sight radius");
            if (mode==0) check(cues==std::vector<int>{50308,50309},"Completion starts the Monument's own timer");
            for (int i=0;i<3900;++i) game.update(.25f,{});
            const auto second=game.spawnObjectForTesting(1,276,2,23.5f,24.5f);
            check(second!=0,"Place a second completed Monument");
            for (int i=0;i<99;++i) game.update(.25f,{});
            check(game.matchResult()<0,"The first Monument still has half a timer unit remaining");
            check(game.damageObjectForTesting(first,100000.f),"Destroy the first Monument immediately before victory");
            game.update(.25f,{});
            check(game.tileVisibilityForTesting(17,14)==(mode==0?1:0),"Destroying the Monument leaves the observed terrain explored");
            check(game.matchResult()<0,"Destruction cancels the expiring Monument on the same owner visit");
            for (int i=0;i<3901;++i) game.update(.25f,{});
            check(game.matchResult()<0,"The surviving Monument uses its own completion time");
            game.update(.25f,{});
            check(game.matchResult()==(mode!=0 ? -1 : allied ? 1 : 0),
                  "The surviving Monument wins exactly at zero for its owner and reciprocal victory allies");
            if (mode==0) {
                const int warnings=allied?0:4;
                check(std::count(cues.begin(),cues.end(),50308)==2 &&
                      std::count(cues.begin(),cues.end(),50309)==2 &&
                      std::count(cues.begin(),cues.end(),50310)==1 &&
                      std::count(cues.begin(),cues.end(),50311)==warnings,
                      "Each Monument warns its opponents at 100 and 50 days, including after another Monument falls");
            } else check(cues.empty(),"Conquest suppresses Standard Monument victory notifications");
        }
    }
    std::puts("PASS: original Monument construction, independent countdowns, destruction, warnings and allied victory");
}
