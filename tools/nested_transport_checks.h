// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

static void nestedTransportChecks(swgb::Assets &assets) {
    for (const int carrierId:{1036,191}) {
        swgb::Game game(assets);
        std::string error;
        check(game.initSkirmish(0x5A17,&error),error.c_str());
        game.setClassicHud(true);
        game.setKeyboardMouseControls(true);
        if (carrierId==191)
            for (int y=13;y<=22;++y)
                for (int x=19;x<=24;++x)
                    game.setTerrainForTesting(x,y,22);
        const auto mech=game.spawnObjectForTesting(1,249,1,16,16);
        const auto carrier=game.spawnObjectForTesting(1,carrierId,1,19.1f,16);
        check(mech && carrier,"Create the stock assault mech and its prospective transport");

        const auto clickUnit=[&](uint32_t id,bool right) {
            check(game.lookAtObject(id),"Center the transport target");
            swgb::InputState click;
            check(game.objectScreenPosition(id,960,544,click.pointerX,click.pointerY),
                  "Locate the transport target");
            click.selectPressed=!right;
            click.commandPressed=right;
            game.update(0,click);
        };
        const auto rightClick=[&](uint32_t unit,uint32_t target) {
            check(game.selectObjectForTesting(unit),"Select the prospective passenger");
            clickUnit(target,true);
        };
        const auto slotClick=[&](int column,int row) {
            swgb::InputState button;
            button.pointerX=button.boxStartX=(26+42*column)*1.2f;
            button.pointerY=button.boxStartY=340+(20+42*row)*1.2f;
            button.pointerPressed=button.pointerHeld=true;
            game.update(0,button);
            button.pointerPressed=button.pointerHeld=false;
            button.selectPressed=true;
            game.update(0,button);
        };
        const auto board=[&](uint32_t unit,uint32_t target) {
            rightClick(unit,target);
            for (int i=0;i<180 && game.garrisonContainerForTesting(unit)<0;++i)
                game.update(.05f,{});
            if (game.garrisonContainerForTesting(unit)!=int32_t(target))
                std::fprintf(stderr,"Boarding failed for stock unit %d into %d, carrier type %d\n",
                             game.objectUnitId(unit),game.objectUnitId(target),carrierId);
            check(game.garrisonContainerForTesting(unit)==int32_t(target),
                  "Contextual boarding physically puts the passenger inside its transport");
        };
        const auto unload=[&](uint32_t transport) {
            check(game.selectObjectForTesting(transport) && game.classicHudIconForTesting(13)==17,
                  "Loaded transport has an Unload button");
            slotClick(1,3);
            clickUnit(transport,false);
            for (int i=0;i<180 && game.garrisonedCount(transport)>0;++i)
                game.update(.05f,{});
            check(game.garrisonedCount(transport)==0,"Unload clears the immediate passenger list");
        };

        // This leaves exactly enough capacity for the mech and its passengers
        // once the direct passenger of the outer transport is removed.
        const int crewCount=assets.dat().civs[1].units[carrierId].garrisonCapacity-1;
        std::vector<uint32_t> crew{game.spawnObjectForTesting(1,83,1,14,16)};
        const auto extra=game.spawnObjectForTesting(1,83,1,17,17);
        board(crew.back(),mech);
        board(extra,carrier);
        board(mech,carrier);
        std::vector<uint32_t> releaseOrder;
        game.setUnitSoundPlayer([&](int sound,int) {
            if (sound!=assets.dat().ungarrisonSound) return;
            for (auto id:{mech,extra})
                if (game.garrisonContainerForTesting(id)<0 &&
                    std::find(releaseOrder.begin(),releaseOrder.end(),id)==releaseOrder.end())
                    releaseOrder.push_back(id);
        });
        unload(carrier);
        game.setUnitSoundPlayer({});
        check(releaseOrder==std::vector<uint32_t>({mech,extra}) &&
              game.garrisonContainerForTesting(crew.front())==int32_t(mech),
              "Outer unload releases direct seats in reverse registry order");
        check(game.moveObjectForTesting(extra,17,17),"Return the direct passenger to the boarding fixture");
        for (int i=1;i<crewCount;++i) {
            crew.push_back(game.spawnObjectForTesting(1,83,1,14,16));
            board(crew.back(),mech);
        }
        board(extra,carrier);
        rightClick(mech,carrier);
        for (int i=0;i<50;++i) game.update(.05f,{});
        check(game.garrisonContainerForTesting(mech)<0,"A loaded mech cannot fit when one berth is already occupied");

        unload(carrier);
        check(game.moveObjectForTesting(extra,17,19),"Move the direct passenger clear of the embarkation point");
        board(mech,carrier);
        check(game.garrisonedCount(carrier)==1 && game.garrisonedCount(mech)==crew.size(),
              "A loaded mech uses its own portrait and keeps its crew in its own roster");
        rightClick(extra,carrier);
        for (int i=0;i<60;++i) game.update(.05f,{});
        check(game.garrisonContainerForTesting(extra)<0,"A loaded mech consumes the remaining slots in the outer transport");

        unload(carrier);
        check(game.objectActive(mech) && game.garrisonContainerForTesting(mech)<0 &&
              game.garrisonedCount(mech)==crew.size(),
              "Unloading the outer transport releases only the mech");
        for (auto passenger:crew)
            check(game.garrisonContainerForTesting(passenger)==int32_t(mech),
                  "The mech's crew stays aboard after outer unload");
        const auto landing=game.objectPosition(mech);
        if (carrierId==191)
            check(game.terrainAtForTesting(int(landing[0]),int(landing[1]))!=22,
                  "The mech lands on the shore while its crew stays inside");

        board(mech,carrier);
        check(game.damageObjectForTesting(carrier,game.objectHitPoints(carrier)+1),
              "Lethal combat damage sinks the loaded outer transport");
        for (int i=0;i<10;++i) game.update(.05f,{});
        check(!game.objectActive(carrier) && !game.objectActive(mech),
              "Losing the outer transport kills its contained mech");
        for (auto passenger:crew)
            check(!game.objectActive(passenger) && game.garrisonContainerForTesting(passenger)<0,
                  "Crew cannot escape an assault mech inside a destroyed carrier");

        const auto loneMech=game.spawnObjectForTesting(1,249,1,16,20);
        const auto groundCrew=game.spawnObjectForTesting(1,83,1,14,20);
        board(groundCrew,loneMech);
        check(game.damageObjectForTesting(loneMech,game.objectHitPoints(loneMech)+1),
              "Lethal combat damage destroys an uncontained assault mech");
        game.update(0,{});
        check(game.objectActive(groundCrew) && game.garrisonContainerForTesting(groundCrew)<0,
              "Crew escapes an uncontained assault mech on open ground");
    }
    std::puts("PASS: nested assault mech capacity, direct unload, and passenger survival by carrier");
}
