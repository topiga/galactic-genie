// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
static void tradeGameplayChecks(swgb::Assets &assets) {
    swgb::Scenario scene;
    scene.map.width=scene.map.height=40;
    scene.map.tiles.resize(1600);
    scene.nextUnitId=1;
    scene.playerSlotCount=2;
    for (int i=0;i<2;++i) {
        scene.players[i].active=scene.players[i].human=true;
        scene.players[i].civilization=scene.civilizations[i]=1;
    }
    const auto clickPort=[](swgb::Game &game,uint32_t ship,uint32_t port) {
        check(game.selectObjectForTesting(ship) && game.lookAtObject(port),"Select the freighter and center the port");
        swgb::InputState click;
        click.commandPressed=true;
        check(game.objectScreenPosition(port,960,544,click.pointerX,click.pointerY),"Locate the port in the viewport");
        game.update(.075f,click);
    };
    for (int civ=1;civ<=8;++civ) {
        scene.players[0].civilization=scene.civilizations[0]=civ;
        swgb::Game game(assets);std::string error;
        check(game.initScenario(scene,&error),error.c_str());
        game.setKeyboardMouseControls(true);
        const auto home=game.spawnObjectForTesting(civ,84,1,7.5f,18.5f);
        const auto port=game.spawnObjectForTesting(1,civ%2 ? 84 : 530,2,27.5f,18.5f);
        const auto ship=game.spawnObjectForTesting(civ,931,1,23.5f,18.5f);
        check(home && port && ship,
              "Select the faction cargo freighter near a foreign trade building");
        game.setDiplomacyForTesting(1,2,civ%4);
        game.setDiplomacyForTesting(2,1,0);
        const auto nova=game.resource(1,3),income=game.resource(1,101);
        clickPort(game,ship,port);
        check(game.objectTaskReferencesForTesting(port)>0,"Right-click begins a freighter trade route");
        bool sawEmptyShip=false,sawLoadedShip=false;
        for (int i=0;i<1000 && game.objectCarriedAmount(ship)==0.f;++i) {
            game.update(.075f,{});
            sawEmptyShip|=game.objectGraphicForTesting(ship)==assets.dat().civs[civ].units[931].walkingGraphic;
        }
        check(sawEmptyShip,"The outbound freighter uses its civilization's empty walking sprite");
        const float cargo=game.objectCarriedAmount(ship);
        const float expectedQuote=civ==8 ? 4.8515625f : 3.8812499f;
        const float expectedPayout=civ==8 ? 5.0547290f : 4.0437832f;
        check(cargo==expectedQuote && game.resource(1,3)==nova,"Picking up trade cargo quotes Nova before payment");
        game.updatePaused(20,{});
        check(game.objectCarriedAmount(ship)==cargo && game.resource(1,3)==nova,"Pause preserves trade cargo");
        for (int i=0;i<1000 && game.resource(1,101)==income;++i) {
            game.update(.075f,{});
            sawLoadedShip|=game.objectGraphicForTesting(ship)==10325+civ-1;
        }
        check(sawLoadedShip,"The returning freighter uses its civilization's loaded sprite");
        const float earned=game.resource(1,101)-income;
        check(earned==expectedPayout && std::abs(game.resource(1,3)-nova-earned)<.001f,
              "The return credits the freighter owner with the original footprint-based Nova payout");
        for(int i=0;i<1600 && game.resource(1,101)<income+1.5f*earned;++i)game.update(.075f,{});
        check(std::abs(game.resource(1,101)-income-2*earned)<.001f,"The freighter repeats the same route");
        check(game.stopUnitForTesting(ship) && !game.objectTaskReferencesForTesting(port) &&
              !game.objectTaskReferencesForTesting(home),"Stop releases both trade buildings");
    }
    // Interrupt either leg through the player command or ownership pipeline.
    // These cases have no alternative home, unlike the reroute test below.
    enum class Interrupt { LoseShip, LoseHome, TransferShip, TransferHome,
                           TransferPartner, Move, LoseEmptyShip, LosePartnerBeforePickup };
    for(int civ=1;civ<=8;++civ) {
        scene.players[0].civilization=scene.civilizations[0]=civ;
        for(auto event:{Interrupt::LoseShip,Interrupt::LoseHome,Interrupt::TransferShip,
                        Interrupt::TransferHome,Interrupt::TransferPartner,Interrupt::Move,
                        Interrupt::LoseEmptyShip,Interrupt::LosePartnerBeforePickup}) {
            swgb::Game game(assets);
            std::string error;
            check(game.initScenario(scene,&error),error.c_str());
            game.setKeyboardMouseControls(true);
            game.setDiplomacyForTesting(1,2,0);
            game.setDiplomacyForTesting(2,1,0);
            const auto home=game.spawnObjectForTesting(civ,84,1,7.5f,18.5f);
            const auto partner=game.spawnObjectForTesting(1,84,2,27.5f,18.5f);
            const auto ship=game.spawnObjectForTesting(civ,931,1,23.5f,18.5f);
            const auto income=game.resource(1,101),otherIncome=game.resource(2,101);
            const auto nova=game.resource(1,3),otherNova=game.resource(2,3);
            clickPort(game,ship,partner);
            const bool outbound=event==Interrupt::LoseEmptyShip || event==Interrupt::LosePartnerBeforePickup;
            if(!outbound) for(int i=0;i<200 && game.objectCarriedAmount(ship)<=0;++i)
                game.update(.075f,{});
            check(game.objectTaskReferencesForTesting(partner)>0 &&
                  (game.objectCarriedAmount(ship)>0)==!outbound,"Interrupt the intended trade leg");
            bool applied=false;
            switch(event) {
                case Interrupt::LoseEmptyShip:
                case Interrupt::LoseShip: applied=game.damageObjectForTesting(ship,1e6f); break;
                case Interrupt::LoseHome: applied=game.damageObjectForTesting(home,1e6f); break;
                case Interrupt::LosePartnerBeforePickup: applied=game.damageObjectForTesting(partner,1e6f); break;
                case Interrupt::TransferShip: applied=game.transferObjectForTesting(ship,2); break;
                case Interrupt::TransferHome: applied=game.transferObjectForTesting(home,2); break;
                case Interrupt::TransferPartner: applied=game.transferObjectForTesting(partner,1); break;
                case Interrupt::Move: applied=game.issuePointMoveForTesting(ship,19,12); break;
            }
            check(applied,"Interrupt the trade route");
            for(int i=0;i<600;++i) game.update(.075f,{});
            check(!game.objectTaskReferencesForTesting(home) && !game.objectTaskReferencesForTesting(partner) &&
                  !game.objectCarriedAmount(ship),"Interrupted trade clears both ports and cargo");
            check(game.resource(1,101)==income && game.resource(2,101)==otherIncome &&
                  game.resource(1,3)==nova && game.resource(2,3)==otherNova,
                  "Neither owner is credited for an interrupted delivery");
            if(event==Interrupt::Move) {
                const auto pos=game.objectPosition(ship);
                check(std::hypot(pos[0]-19,pos[1]-12)<.1f,"The replacement move survives trade cancellation");
            }
        }
    }
    scene.players[0].civilization=scene.civilizations[0]=1;
    {
        // A freighter can approach a port from a grid node just outside pickup range.
        swgb::Game game(assets);std::string error;
        check(game.initScenario(scene,&error),error.c_str());
        game.setKeyboardMouseControls(true);
        game.setDiplomacyForTesting(1,2,0);
        const auto home=game.spawnObjectForTesting(1,84,1,7,18);
        const auto partner=game.spawnObjectForTesting(1,84,2,27,18);
        const auto ship=game.spawnObjectForTesting(1,931,1,29.524f,18.524f);
        const auto income=game.resource(1,101);
        clickPort(game,ship,partner);
        for(int i=0;i<60 && game.objectCarriedAmount(ship)==0;++i) game.update(.075f,{});
        check(home && game.objectCarriedAmount(ship)>0 && game.resource(1,101)==income,
              "A freighter beside an aligned port closes the last fraction of a tile before pickup");
        for(int i=0;i<800 && game.resource(1,101)==income;++i) game.update(.075f,{});
        check(game.resource(1,101)>income,"A close approach delivers cargo to the home port");
    }
    for (int lost:{0,1,2}) {
        swgb::Game game(assets);std::string error;
        check(game.initScenario(scene,&error),error.c_str());
        game.setKeyboardMouseControls(true);
        const auto first=game.spawnObjectForTesting(1,84,1,10.5f,18.5f);
        const auto second=game.spawnObjectForTesting(1,84,1,4.5f,25.5f);
        const auto partner=game.spawnObjectForTesting(1,84,2,27.5f,18.5f);
        const auto ship=game.spawnObjectForTesting(1,931,1,23.5f,18.5f);
        const auto income=game.resource(1,101);
        clickPort(game,ship,partner);
        for(int i=0;i<200 && game.objectCarriedAmount(ship)<=0;++i) game.update(.075f,{});
        check(game.objectCarriedAmount(ship)>0 && game.objectTaskReferencesForTesting(first)==2 &&
              !game.objectTaskReferencesForTesting(second),"Trade uses the nearest completed owned Spaceport");
        if (!lost) {
            check(game.stopUnitForTesting(ship) && game.objectCarriedAmount(ship)==0,
                  "Stopping a loaded freighter discards the cargo");
        } else {
            check(game.damageObjectForTesting(lost==1 ? partner : first,100000),"Destroy a port during the return trip");
        }
        for(int i=0;i<1000 && game.resource(1,101)==income;++i) game.update(.075f,{});
        if (!lost) check(game.resource(1,101)==income,"A cancelled trip earns no Nova");
        else check(game.resource(1,101)>income,"A loaded freighter can deliver after a port is destroyed");
        if (lost==1) {
            const auto paid=game.resource(1,101);
            for (int i=0;i<400;++i) game.update(.075f,{});
            check(game.resource(1,101)==paid && game.objectTaskReferencesForTesting(first)==0,
                  "A lost foreign port ends the route after the outstanding delivery");
        }
    }
    std::puts("PASS: cargo freighters trade with both port types and deliver Nova across eight civilizations");
}
