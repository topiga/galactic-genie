// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

static void scenarioObjectConditionChecks(swgb::Assets &assets) {
    swgb::Scenario scene;
    scene.map.width=scene.map.height=40;
    scene.map.tiles.resize(1600);
    scene.playerSlotCount=2;
    scene.civilizations.fill(1);
    for(int i=0;i<2;++i) {
        auto &slot=scene.players[i];
        slot.active=slot.human=true;
        slot.civilization=1;
    }
    const auto add=[&](int master,float x,float y) {
        swgb::ScenarioUnit u;
        u.spawnId=uint32_t(scene.units.size());
        u.state=2;u.player=1;u.unitId=master;u.x=x;u.y=y;
        scene.units.push_back(u);
    };
    add(109,16,16);
    add(83,20.75f,11.25f);
    add(83,21,16);
    add(83,16,11);
    scene.nextUnitId=4;

    const auto condition=[](int type,int actor,int other,int player=-1) {
        swgb::ScenarioCondition c;
        c.type=type;c.fields.assign(16,-1);
        c.fields[2]=actor;c.fields[3]=other;c.fields[5]=player;
        return c;
    };
    const auto watch=[&](swgb::ScenarioCondition c) {
        swgb::ScenarioTrigger t;
        t.enabled=true;t.conditions={c};
        scene.triggerOrder.push_back(scene.triggers.size());
        scene.triggers.push_back(t);
        return scene.triggers.size()-1;
    };
    const auto near=watch(condition(2,1,0));
    const auto reverse=watch(condition(2,0,1));
    const auto farX=watch(condition(2,2,0));
    const auto farY=watch(condition(2,0,3));
    const auto missing=watch(condition(2,1,99));
    const auto owned=watch(condition(7,0,-1,1));
    const auto captured=watch(condition(7,1,-1,2));
    const auto absent=watch(condition(7,99,-1,1));
    const auto invalid=watch(condition(7,1,-1,9));
    auto timer=condition(10,-1,-1);
    timer.fields[7]=2;
    const auto change=watch(timer);
    swgb::ScenarioEffect handoff;
    handoff.type=18;handoff.fields.assign(23,-1);
    handoff.fields[7]=1;handoff.fields[8]=2;handoff.selectedUnitIds={1};
    scene.triggers[change].effects={handoff};
    const auto former=watch(timer);
    scene.triggers[former].conditions.push_back(condition(7,1,-1,1));

    swgb::Game game(assets);
    std::string error;
    check(game.initScenario(scene,&error),error.c_str());
    game.update(1.05f,{});
    check(game.triggerFired(near) && game.triggerFired(reverse),
          "Bring Object to Object accepts truncated diagonal offsets with either zero-ID operand");
    check(game.triggerEnabled(farX) && game.triggerEnabled(farY),
          "Bring Object to Object excludes the next whole tile on either axis");
    check(game.triggerFired(owned) && game.triggerEnabled(captured),
          "Capture Object checks the named object's current owner");
    for(auto id:{missing,absent,invalid})
        check(!game.triggerEnabled(id) && !game.triggerFired(id),
              "Missing objects and invalid owners disable object conditions");
    game.update(1.05f,{});
    game.update(1.05f,{});
    check(game.objectPlayer(1)==2 && game.triggerFired(captured) && game.triggerEnabled(former),
          "Changing ownership satisfies only the new owner's capture condition");
    std::puts("PASS: scenario proximity and capture conditions");
}
