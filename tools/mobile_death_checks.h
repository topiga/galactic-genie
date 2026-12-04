// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
static void mobileDeathChecks(swgb::Assets &assets) {
    // At 75 ms per owner visit stage 5 holds the Knight's remaining 100 Force
    // for seven decay updates; its corpse is born on the following update.
    struct Case { int master, dying, expires, birth, corpse; };
    for (const Case c : {Case{83,7023,15,16,224}, Case{448,6983,20,21,449},
                         Case{44,6001,20,28,46}, Case{32,10505,21,22,-1},
                         Case{13,4987,15,16,1147}}) {
        swgb::Scenario scene;
        scene.map.width=scene.map.height=32;
        scene.map.tiles.resize(32*32);
        scene.civilizations[0]=1;
        scene.nextUnitId=100;
        scene.playerSlotCount=scene.enabledPlayerCount=1;
        scene.players[0].active=scene.players[0].human=true;
        scene.players[0].civilization=1;
        swgb::Game game(assets);
        std::string error;
        check(game.initScenario(scene,&error),"Initialize the mobile death control");
        const auto victim=game.spawnObjectForTesting(1,c.master,1,16.5f,16.5f);
        check(game.damageObjectForTesting(victim,30000),"Deliver lethal damage to a registered unit");
        for (int visit=1;visit<=c.birth+2;++visit) {
            game.update(.075f,{});
            const int stage=visit<c.expires ? 4 : visit<c.birth ? 5 : visit==c.birth ? 7 : visit==c.birth+1 ? 8 : -1;
            check(game.resourceDeathStateForTesting(victim)==stage,"The owner advances death, decay and retirement on the original visits");
            if (stage>=0)
                check(game.objectGraphicForTesting(victim)==c.dying,"The dying actor retains its death graphic through stage eight");
            const auto corpse=victim+1;
            check(game.objectRegisteredForTesting(corpse)==(c.corpse>=0 && visit>=c.birth),
                  "The dead-unit factory registers a corpse on the original visit");
            if (c.corpse>=0 && visit>=c.birth)
                check(game.objectUnitId(corpse)==c.corpse,"The corpse uses the dead unit from the victim's DAT master");
        }
    }
    std::puts("PASS: mobile owner deaths retain their sprite, consume live resources and create registered corpses");
}
