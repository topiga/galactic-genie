// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

static void holocronDropGameplayChecks(swgb::Assets &assets,swgb::SoftRenderer &renderer) {
    swgb::Scenario scene;
    scene.map.width=scene.map.height=40;
    scene.map.tiles.resize(1600);
    scene.nextUnitId=1;
    scene.playerSlotCount=2;
    for (int p=0;p<2;++p) {
        scene.players[p].active=scene.players[p].human=true;
        scene.players[p].civilization=scene.civilizations[p]=1;
    }
    const auto &carrierMaster=assets.dat().civs[1].units[151];
    const auto &relicMaster=assets.dat().civs[0].units[285];
    const float standOffY=carrierMaster.collisionSize[1]+relicMaster.collisionSize[1]+.01f;
    const auto makeButton=[] {
        swgb::InputState click;
        click.screenW=960;click.screenH=544;
        click.selectPressed=true;click.pointerX=33;click.pointerY=368;
        return click;
    };
    for (int blocked:{0,1,4}) {
        swgb::Game game(assets);std::string error;
        check(game.initScenario(scene,&error),error.c_str());
        game.setKeyboardMouseControls(true);game.setClassicHud(true);
        const auto carrier=game.spawnObjectForTesting(1,151,1,16.5f,15.5f);
        const auto other=game.spawnObjectForTesting(1,36,1,12.5f,10.5f);
        uint32_t lastId=other;
        constexpr std::array<float,2> offsets[]={{0,1},{1,0},{0,-1},{-1,0}};
        for (int i=0;i<blocked;++i)
            lastId=game.spawnObjectForTesting(1,72,1,16.5f+offsets[i][0],15.5f+offsets[i][1]);
        check(carrier && other && lastId && game.damageObjectForTesting(carrier,16),"Spawn wounded selected carrier and controls");
        if (!blocked) {
            check(game.issuePointMoveForTesting(carrier,20.5f,15.5f),"Start a move before issuing Drop");
            for (int i=0;i<3;++i) game.update(.125f,{});
            check(game.objectPosition(carrier)[0]>16.5f,"The carrier is moving before the Drop order");
        }
        const auto origin=game.objectPosition(carrier);
        game.lookAt(16.5f,15.5f);game.render(renderer,960,544);
        check(game.selectObjectsForTesting({carrier,other}) && game.classicHudIconForTesting(0)==16,
              "The primary holocron carrier has the original Drop icon in slot zero");
        game.updatePaused(0,makeButton());
        check(game.objectUnitId(carrier)==151 && game.objectCountForTesting(0,285)==0,"Paused drop input cannot issue a world order");
        const auto before=game.objectHitPoints(carrier);
        game.update(.125f,makeButton());
        check(game.objectUnitId(carrier)==180 && game.objectUnitId(other)==36 &&
              std::abs(game.objectHitPoints(carrier)-before)<.01f,
              "The Drop button unloads only the primary carrier and preserves its wounds");
        const auto relic=lastId+1;
        const auto position=game.objectPosition(relic);
        const float standOffX=carrierMaster.collisionSize[0]+relicMaster.collisionSize[0];
        check(game.objectActive(relic) && game.objectUnitId(relic)==285 && game.objectPlayer(relic)==0 &&
              std::abs(position[0]-(origin[0]+(blocked==1?standOffX:0.f)))<.001f &&
              std::abs(position[1]-(origin[1]+(blocked==0?standOffY:0.f)))<.001f,
              "The drop spawns a Gaia holocron at the first clear side, or at the source when surrounded");
        game.update(.125f,{});
        check(game.objectPosition(carrier)==origin,"The master switch cancels the carrier's move");
        check(game.classicHudIconForTesting(0)!=16,"The unladen Jedi no longer offers the Drop action");
    }
    {
        swgb::Game game(assets);std::string error;
        check(game.initScenario(scene,&error),error.c_str());
        const auto carrier=game.spawnObjectForTesting(1,151,1,17.625f,15.125f);
        const auto unladen=game.spawnObjectForTesting(1,180,1,10.5f,13.5f);
        check(carrier && unladen && game.damageObjectForTesting(carrier,10000) &&
              game.damageObjectForTesting(unladen,10000),"Kill a carrier and an unladen Jedi");
        game.update(.125f,{});
        const auto relic=unladen+1;
        const auto position=game.objectPosition(relic);
        check(!game.objectActive(carrier) && game.objectHitPoints(carrier)==0 &&
              game.objectActive(relic) && game.objectUnitId(relic)==285 && game.objectPlayer(relic)==0 &&
              position[0]==17.625f && position[1]==15.125f,
              "Carrier death drops a Gaia holocron at the exact position");
        game.update(.125f,{});
        check(game.objectCountForTesting(0,285)==1,"There is one drop for one carrier death");
    }
    std::puts("PASS: original holocron drop button, primary selection, placement and carrier death");
}
