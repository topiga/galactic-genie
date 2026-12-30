// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

[[gnu::noinline]] static void tributeGameplayChecks(swgb::Assets &assets) {
    swgb::Scenario scene;
    scene.map.width=scene.map.height=40;
    scene.map.tiles.resize(1600);
    scene.nextUnitId=1;
    scene.playerSlotCount=3;
    for (int i=0;i<3;++i) {
        scene.players[i].color=uint32_t(i+4);
        scene.players[i].active=scene.players[i].human=true;
        scene.players[i].civilization=scene.civilizations[i]=1;
    }
    swgb::Game game(assets);
    std::string error;
    check(game.initScenario(scene,&error),error.c_str());
    game.setClassicHud(true);
    game.setKeyboardMouseControls(true);
    int width=800,height=600;
    const auto click=[&](float x,float y,bool right=false,bool paused=false) {
        swgb::InputState input;
        input.screenW=width;input.screenH=height;
        input.pointerX=x;input.pointerY=y;
        input.commandPressed=right;input.selectPressed=!right;
        if (paused) game.updatePaused(.075f,input);
        else game.update(.075f,input);
    };
    click(765,551);
    check(!game.handlesEscape() && game.takeHudDiplomacyRequest() && !game.takeHudDiplomacyRequest(),
          "Diplomacy remains visible without an owned spaceport");
    game.setDiplomacyForTesting(1,2,3);
    game.setDiplomacyForTesting(2,1,0);
    const auto rows=game.diplomacyRows();
    check(rows.size()==3 && rows[0].self && !rows[1].self && rows[1].ours==3 && rows[1].theirs==0,
          "The diplomacy view preserves asymmetric player stances");
    const auto same=[](const swgb::Rgba &a,const swgb::Rgba &b) {
        return a.r==b.r && a.g==b.g && a.b==b.b;
    };
    const auto palette=[&](size_t index) {
        return assets.palette()[uint8_t(assets.dat().playerColours.at(index).playerColorBase+3)];
    };
    game.setFriendOrEnemyColors(true);
    auto colors=game.diplomacyRows();
    check(same(colors[0].color,palette(0)) && same(colors[1].color,palette(1)),
          "Own and hostile colors follow the viewer, not the other player's alliance");
    game.setLocalPlayerForTesting(2);
    game.setDiplomacyForTesting(2,3,1);
    colors=game.diplomacyRows();
    check(same(colors[0].color,palette(3)) && same(colors[1].color,palette(0)) &&
          same(colors[2].color,palette(6)),"Switching viewer remaps allies, self and neutrals");
    game.setDiplomacyForTesting(2,3,2);
    check(same(game.diplomacyRows()[2].color,rows[2].color),"Other stances keep their assigned color");
    game.setDiplomacyForTesting(2,3,scene.players[1].diplomacy[3]);
    game.setLocalPlayerForTesting(1);
    game.setFriendOrEnemyColors(false);
    colors=game.diplomacyRows();
    for(size_t i=0;i<rows.size();++i)
        check(same(colors[i].color,rows[i].color) && colors[i].ours==rows[i].ours &&
              colors[i].theirs==rows[i].theirs,"Restoring colors preserves ownership and diplomacy");
    const auto port=game.spawnObjectForTesting(1,84,1,20,20);
    check(port && game.selectObjectForTesting(port),"Select the spaceport");
    for (int id=1;id<=3;++id) for (int type:{0,1,2,3,53,103,104,156,171,175})
        game.setResourceForTesting(id,type,0);
    game.setResourceForTesting(1,1,1000);
    game.setResourceForTesting(1,3,1000);
    click(765,526);
    click(765,576);
    check(!game.handlesEscape(),"Chat and technology slots must not open tribute");
    game.setLegacyHudReplay(false,true);
    click(765,526);
    game.setLegacyHudReplay(false);
    check(game.handlesEscape(),"Old journals retain third-slot tribute gestures");
    // 800x600, two recipients. Carbon on the first row, nova on the second.
    click(370,273);
    click(620,389);
    check(!game.handlesEscape() && game.resource(2,1)==0,"Cancel discards tribute");
    click(765,551);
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
    click(765,551);
    swgb::InputState escape;escape.menuBack=true;
    game.update(0,escape);
    check(!game.handlesEscape(),"Escape closes tribute without opening the game menu");
    click(765,551);
    click(370,273);click(566,305);
    click(170,389);
    check(game.tributeOpen(),"Clear Tributes leaves the dialog open");
    game.setResourceForTesting(1,1,178.75f);
    click(370,273);click(370,305);
    swgb::InputState enter;enter.menuActivate=true;
    enter.screenW=width;enter.screenH=height;enter.pointerX=620;enter.pointerY=389;
    game.update(.075f,enter);
    game.update(.075f,{});
    const float remainder=37.5f;
    check(!game.tributeOpen() && game.resource(2,1)==200 && game.resource(3,1)==remainder &&
          game.resource(3,3)==200 && game.resource(1,1)>=0 && game.resource(1,1)<1+fee,
          "Enter ignores hover and sends only the affordable remainder after clearing every row");
    game.setResourceForTesting(1,1,178.75f);
    click(765,551);
    game.setLegacyHudReplay(false,false,true);
    click(370,273);click(170,389);click(370,305);click(465,389);
    game.setLegacyHudReplay(false);
    game.update(.075f,{});
    check(game.resource(2,1)==300 && game.resource(3,1)==remainder,
          "Old journals ignore the blank footer and reject incomplete increments");
    game.setResourceForTesting(1,1,1000);
    click(765,551);
    const auto panelClick=[&](int x,int y) {
        swgb::InputState input;
        input.screenW=800;input.screenH=600;input.diplomacyPanel=true;
        input.pointerX=x;input.pointerY=y;input.selectPressed=true;
        game.update(.075f,input);
    };
    panelClick(580,212); // Local balance.
    panelClick(580,242);
    panelClick(397,500); // Clear.
    panelClick(580,272);
    panelClick(102,500); // Confirm.
    game.update(.075f,{});
    check(!game.tributeOpen() && game.resource(2,1)==300 && game.resource(3,1)==remainder+100,
          "Diplomacy rows include the local balance and preserve recipient IDs");
    const auto verifySlots=[&](int w,int h,int x,int chat,int diplomacy,int tree) {
        width=w;height=h;
        click(x,chat);
        check(!game.handlesEscape(),"Chat is separate from diplomacy");
        click(x,tree);
        check(!game.handlesEscape(),"Technology tree is separate from diplomacy");
        click(x,diplomacy);
        check(game.handlesEscape(),"Diplomacy opens tribute at the stock resolution");
        escape.screenW=w;escape.screenH=h;
        game.update(0,escape);
        check(!game.handlesEscape(),"Dismiss diplomacy before resizing");
    };
    verifySlots(1024,768,984,678,705,731);
    verifySlots(1280,1024,1231,908,936,966);
    std::puts("PASS: spaceport tribute, fees, multiple recipients, pause and cancellation");
}
