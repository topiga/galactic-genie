// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

[[gnu::noinline]] static void tributeGameplayChecks(swgb::Assets &assets) {
    swgb::Scenario scene;
    scene.map.width=scene.map.height=40;
    scene.map.tiles.resize(1600);
    scene.nextUnitId=1;
    scene.playerSlotCount=3;
    for (int i=0;i<3;++i) {
        scene.players[i].active=scene.players[i].human=true;
        scene.players[i].civilization=scene.civilizations[i]=1;
    }
    swgb::Game game(assets);
    std::string error;
    check(game.initScenario(scene,&error),error.c_str());
    game.setClassicHud(true);
    game.setKeyboardMouseControls(true);
    const auto click=[&](float x,float y,bool right=false,bool paused=false) {
        swgb::InputState input;
        input.screenW=800;input.screenH=600;
        input.pointerX=x;input.pointerY=y;
        input.commandPressed=right;input.selectPressed=!right;
        if (paused) game.updatePaused(.075f,input);
        else game.update(.075f,input);
    };
    click(765,526);
    check(!game.handlesEscape(),"Tribute requires an owned spaceport");
    const auto port=game.spawnObjectForTesting(1,84,1,20,20);
    check(port && game.selectObjectForTesting(port),"Select the spaceport");
    for (int id=1;id<=3;++id) for (int type:{0,1,2,3,53,103,104,156,171,175})
        game.setResourceForTesting(id,type,0);
    game.setResourceForTesting(1,1,1000);
    game.setResourceForTesting(1,3,1000);
    click(765,526);
    check(game.handlesEscape(),"Open tribute from the HUD");
    // 800x600, two recipients. Carbon on the first row, nova on the second.
    click(370,273);
    click(620,389);
    check(!game.handlesEscape() && game.resource(2,1)==0,"Cancel discards tribute");
    click(765,526);
    click(370,273);click(370,273);click(370,273,true);
    click(566,305);click(566,305);
    click(465,389,false,true);
    check(game.handlesEscape() && game.resource(2,1)==0,"Pause prevents sending tribute");
    game.setResourceForTesting(1,3,50);
    click(465,389);
    check(game.handlesEscape() && game.resource(2,1)==0 && game.resource(3,3)==0,
          "A shortfall after editing cannot partially send a transfer");
    game.setResourceForTesting(1,3,1000);
    click(465,389);
    game.update(.075f,{});
    const float fee=assets.dat().civs[1].resources[46];
    check(!game.handlesEscape() && game.objectSelected(port) &&
          game.resource(2,1)==100 && game.resource(3,3)==200 && game.resource(2,3)==0 &&
          game.resource(1,1)==1000-(100+100*fee) && game.resource(1,3)==1000-(200+200*fee) &&
          game.resource(1,53)==300 && game.resource(1,103)==100 && game.resource(1,104)==200 &&
          game.resource(2,156)==100 && game.resource(3,171)==200,
          "HUD tribute uses the queued transfer, DAT fee and participant statistics");
    click(765,526);
    swgb::InputState escape;escape.menuBack=true;
    game.update(0,escape);
    check(!game.handlesEscape(),"Escape closes tribute without opening the game menu");
    std::puts("PASS: spaceport tribute, fees, multiple recipients, pause and cancellation");
}
