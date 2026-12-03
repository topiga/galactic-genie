// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

static void garrisonAdmissionChecks(swgb::Assets &assets) {
    constexpr int width=960,height=544;
    enum Relation { Own, MutualAlly, OneWayAlly };
    struct Trial { int actor, host; bool dedicated, boards; Relation relation=Own; };
    const Trial trials[]={
        {167,109,true,true},  // Medic, worker shelter bit.
        {167,109,false,false},
        {167,109,true,true,MutualAlly},
        {167,109,true,false,OneWayAlly},
        {174,109,true,true},  // Foot trooper.
        {174,109,false,false},
        {44,109,true,true},   // Infantry Force unit.
        {15,109,true,true},   // Force unit using the separate Force bit.
        {305,79,true,true},   // Missile trooper, infantry shelter bit.
        {309,79,true,true},   // Foot scout and tower (class 10 host).
        {258,109,true,false}, // Mounted scout must use a mounted shelter.
        {258,82,true,true},
        {289,82,true,true},   // Mounted anti-air can board the Fortress.
        {289,109,true,false},
        {2,82,true,false},    // Grenade trooper with transport tasks only.
        {594,319,false,true}, // Ordinary contextual boarding at the first Animal Nursery.
        {594,320,false,false},
        {594,320,true,true},
        {258,191,false,true}, // Right-click boards a transport ship.
        {191,45,false,false}, // Transport ships cannot board a Shipyard.
        {189,191,false,false}, // Naval fighters have no boarding task.
        {773,82,false,false}, // A fighter cannot garrison in a Fortress.
        {258,249,false,true}, // A scout's spare seat does not make it a transport.
        {258,249,false,true,MutualAlly},
        {258,249,false,false,OneWayAlly},
        {289,249,false,true}, // Likewise, mounted anti-air can board another vehicle.
        {258,1036,true,true}, // Dedicated Garrison into a flying transport.
        {83,45,true,false},   // Shipyards have no garrison slots.
    };
    const int medics[]={939,941,945,943,167,947,996,1005};
    const int mountedScouts[]={550,552,556,554,258,558,927,932};
    const int mountedAntiAir[]={359,361,376,370,289,378,1043,1047};
    const int transportShips[]={838,839,841,840,191,842,1513,1515};
    for (int civilization=1; civilization<=8; ++civilization) {
        const auto prototype=[&](int unit) {
            switch (unit) {
            case 167: return medics[civilization-1];
            case 258: return mountedScouts[civilization-1];
            case 289: return mountedAntiAir[civilization-1];
            case 191: return transportShips[civilization-1];
            default: return unit;
            }
        };
        for (const auto &trial:trials) {
            swgb::Game game(assets);
            std::string error;
            check(game.initSkirmish(0x5A17,&error,true,civilization,civilization),error.c_str());
            game.setClassicHud(true);
            game.setKeyboardMouseControls(true);
            const int owner=trial.relation==Own?1:2;
            if (owner==2) {
                game.setDiplomacyForTesting(1,2,0);
                game.setDiplomacyForTesting(2,1,trial.relation==MutualAlly?0:3);
            }
            const bool navalHost=trial.host==191;
            const bool navalActor=trial.actor==191 || trial.actor==189;
            if (navalHost || navalActor)
                for (int y=13; y<=19; ++y)
                    for (int x=navalActor?14:19; x<=22; ++x)
                        game.setTerrainForTesting(x,y,22);
            const auto actor=game.spawnObjectForTesting(civilization,prototype(trial.actor),1,16,16);
            const auto host=game.spawnObjectForTesting(civilization,prototype(trial.host),owner,navalHost?19.1f:19.f,16);
            check(actor && host && game.lookAtObject(host) && game.selectObjectForTesting(actor),
                  "Select the stock passenger near its prospective shelter");
            if (trial.dedicated) {
                check(game.classicHudIconForTesting(12)==1,"Stock actor has its Garrison button");
                swgb::InputState button;
                button.pointerX=button.boxStartX=26*1.2f;
                button.pointerY=button.boxStartY=340+146*1.2f;
                button.pointerPressed=button.pointerHeld=true;
                game.update(0,button);
                button.pointerPressed=button.pointerHeld=false;
                button.selectPressed=true;
                game.update(0,button);
                check(game.garrisonCursorActive(),"Dedicated Garrison enters targeting mode");
            }
            swgb::InputState click;
            check(game.objectScreenPosition(host,width,height,click.pointerX,click.pointerY),
                  "Locate the shelter in the viewport");
            click.selectPressed=trial.dedicated;
            click.commandPressed=!trial.dedicated;
            game.update(0,click);
            for (int i=0; i<120 && game.garrisonContainerForTesting(actor)<0; ++i) game.update(.05f,{});
            const bool boards=game.garrisonContainerForTesting(actor)==int32_t(host);
            if (boards!=trial.boards)
                std::fprintf(stderr,"Garrison civ %d actor %d host %d dedicated %d relation %d boarded %d expected %d\n",
                             civilization,prototype(trial.actor),prototype(trial.host),trial.dedicated,
                             int(trial.relation),boards,trial.boards);
            check(boards==trial.boards,"Stock Garrison command obeys shelter and transport admission");
        }
    }
    std::puts("PASS: stock shelter class masks and transport admission through both Garrison commands");
}
