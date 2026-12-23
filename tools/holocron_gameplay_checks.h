// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

static void holocronPickupGameplayChecks(swgb::Assets &assets) {
    // Stock Padawan/Apprentice, Knight, and Master pairs in civilisation order.
    static constexpr int ranks[][3][2] = {
        {{180,151},{44,36},{115,98}},
        {{183,152},{61,39},{125,100}},
        {{232,157},{74,41},{136,111}},
        {{204,154},{62,40},{134,107}},
        {{52,15},{97,22},{89,33}},
        {{239,178},{77,42},{140,114}},
        {{647,648},{1569,1565},{643,1564}},
        {{652,649},{1567,1563},{645,1566}},
    };
    swgb::Scenario scene;
    scene.map.width=scene.map.height=40;
    scene.map.tiles.resize(1600);
    scene.nextUnitId=1;
    scene.playerSlotCount=2;
    for (int i=0;i<2;++i) {
        scene.players[i].active=scene.players[i].human=true;
        scene.players[i].civilization=scene.civilizations[i]=1;
    }
    const auto rightClick=[](swgb::Game &game,uint32_t source,uint32_t target) {
        check(game.selectObjectForTesting(source) && game.lookAtObject(target),"Select a Jedi and center the holocron");
        swgb::InputState click;
        click.screenW=960;click.screenH=544;click.commandPressed=true;
        check(game.objectScreenPosition(target,960,544,click.pointerX,click.pointerY),"Locate the holocron in the viewport");
        game.update(.125f,click);
    };
    const auto newHolocron=[](const swgb::Game &game,uint32_t previousId) {
        for (const uint32_t id:game.activeObjectIdsForTesting())
            if (id>previousId && game.objectUnitId(id)==285 && game.objectPlayer(id)==0) return id;
        return uint32_t(0);
    };
    for (int civ=1;civ<=8;++civ) {
        scene.players[0].civilization=scene.civilizations[0]=civ;
        for (const auto &rank:ranks[civ-1]) {
            swgb::Game game(assets);std::string error;
            check(game.initScenario(scene,&error),error.c_str());
            game.setKeyboardMouseControls(true);
            const auto jedi=game.spawnObjectForTesting(civ,rank[0],1,13.5f,15.5f);
            const auto relic=game.spawnObjectForTesting(0,285,0,17.5f,15.5f);
            check(jedi && relic,"Spawn a stock Jedi and a Gaia holocron");
            rightClick(game,jedi,relic);
            check(game.objectTaskReferencesForTesting(relic)==2 && game.objectActive(relic) && game.objectUnitId(jedi)==rank[0],
                  "Pick-up must first approach the holocron");
            for (int i=0;i<200 && game.objectTaskReferencesForTesting(relic)>1;++i) game.update(.1f,{});
            check(game.objectTaskReferencesForTesting(relic)==1 && game.objectActive(relic) &&
                  game.damageObjectForTesting(jedi,20),"The movement child finishes before the pickup transforms its wounded actor");
            const auto before=game.objectHitPoints(jedi);
            for (int i=0;i<3 && game.objectActive(relic);++i) game.update(.1f,{});
            check(!game.objectActive(relic) && game.objectActive(jedi) && game.objectUnitId(jedi)==rank[1] &&
                  game.objectPlayer(jedi)==1,"Right-click consumes the holocron and changes the same Jedi to its stock carrier");
            check(std::abs(game.objectHitPoints(jedi)-before)<.01f,"Pick-up preserves a Jedi's wounds");
            check(game.objectTaskReferencesForTesting(relic)==0,"The picked-up object has no remaining task references");
            const auto next=game.spawnObjectForTesting(0,285,0,20.5f,15.5f);
            rightClick(game,jedi,next);
            for (int i=0;i<110;++i) game.update(.1f,{});
            check(game.objectActive(next) && game.objectUnitId(jedi)==rank[1],"An existing carrier cannot pick up a second holocron");
            const int hostOwner=rank[0]==ranks[civ-1][1][0] ? 2 : 1;
            const auto temple=game.spawnObjectForTesting(hostOwner==1 ? civ : 1,104,hostOwner,22.5f,19.5f);
            rightClick(game,jedi,temple);
            for (int i=0;i<220 && game.objectUnitId(jedi)==rank[1];++i) game.update(.1f,{});
            check(game.objectUnitId(jedi)==rank[0] && game.garrisonContainerForTesting(jedi)<0 &&
                  game.objectTaskReferencesForTesting(temple)==0,"Returning the holocron releases its task and leaves the Jedi outside");
            check(game.garrisonedCount(temple)==1 && game.resource(hostOwner,7)==1,
                  "Returning to an owned or allied temple credits its owner");
            game.update(1.f,{});
            check(game.resource(hostOwner,100)>0,"The deposited holocron earns Nova in its new temple");
        }
    }
    scene.players[0].civilization=scene.civilizations[0]=1;
    // Just outside return range but inside the generic walk arrival margin.
    // The carrier must take a final step instead of retrying at the same spot.
    for (int carrier:{151,738}) {
        swgb::Game game(assets);std::string error;
        check(game.initScenario(scene,&error),error.c_str());
        game.setKeyboardMouseControls(true);
        const auto jedi=game.spawnObjectForTesting(1,carrier,1,17.1f,21.305f);
        const auto temple=game.spawnObjectForTesting(1,104,1,18.5f,18.5f);
        check(jedi && temple,"Spawn a carrier beside a temple");
        const auto start=game.objectPosition(jedi);
        rightClick(game,jedi,temple);
        check(!game.garrisonedCount(temple),"Returning from outside the work range must still approach");
        for (int i=0;i<20 && !game.garrisonedCount(temple);++i) game.update(.075f,{});
        check(game.objectPosition(jedi)[1]<start[1] && game.garrisonedCount(temple)==1 &&
              game.objectUnitId(jedi)!=carrier &&
              game.objectTaskReferencesForTesting(temple)==0,
              "A carrier just outside temple range must close the gap and deposit once");
    }
    for (int prototype:{1281,1282,1328,1425}) {
        swgb::Game game(assets);std::string error;
        check(game.initScenario(scene,&error),error.c_str());
        game.setKeyboardMouseControls(true);
        const auto hero=game.spawnObjectForTesting(1,1077,1,13.5f,15.5f);
        const auto artifact=game.spawnObjectForTesting(0,prototype,0,17.5f,15.5f);
        check(hero && artifact,"Spawn a campaign hero and a scenario artifact");
        rightClick(game,hero,artifact);
        check(game.objectTaskReferencesForTesting(artifact)==2,
              "A standard holocron pickup task can approach a campaign artifact");
        for (int i=0;i<200 && game.objectActive(artifact);++i) game.update(.1f,{});
        check(!game.objectActive(artifact) && game.objectUnitId(hero)==610 &&
              game.objectTaskReferencesForTesting(artifact)==0,
              "Picking up the artifact transforms the existing hero into the quest carrier");
    }
    {
        swgb::Game game(assets);std::string error;
        check(game.initScenario(scene,&error),error.c_str());
        game.setKeyboardMouseControls(true);
        const auto first=game.spawnObjectForTesting(1,180,1,13.5f,15.5f);
        const auto second=game.spawnObjectForTesting(1,44,1,14.5f,16.5f);
        const auto relic=game.spawnObjectForTesting(0,285,0,17.5f,15.5f);
        check(first && second && relic,"Spawn competing Jedi and one holocron");
        rightClick(game,first,relic);
        check(game.objectTaskReferencesForTesting(relic)>0 && game.stopUnitForTesting(first) &&
              game.objectTaskReferencesForTesting(relic)==0,"Stop clears the pending pickup and movement target");
        rightClick(game,first,relic);
        rightClick(game,second,relic);
        for (int i=0;i<200;++i) game.update(.1f,{});
        const int carrying=(game.objectUnitId(first)==151)+(game.objectUnitId(second)==36);
        check(carrying==1 && !game.objectActive(relic) && game.objectTaskReferencesForTesting(relic)==0,
              "A contested holocron can be picked up once");
    }
    for (const auto &hero : {std::array<int,2>{1075,609},std::array<int,2>{854,854}}) {
        swgb::Game game(assets);std::string error;
        check(game.initScenario(scene,&error),error.c_str());
        game.setKeyboardMouseControls(true);
        const auto source=game.spawnObjectForTesting(1,hero[0],1,11.5f,15.5f);
        const auto relic=game.spawnObjectForTesting(0,285,0,20.5f,15.5f);
        const auto spotter=game.spawnObjectForTesting(1,180,1,22.5f,17.5f);
        check(source && relic && spotter,"Spawn a campaign hero and a distant holocron revealed by another Jedi");
        rightClick(game,source,relic);
        for (int i=0;i<150 && game.objectActive(relic);++i) game.update(.1f,{});
        check(!game.objectActive(relic) && game.objectUnitId(source)==hero[1],
              "Campaign pickups use the original carrier mapping even when it returns the same master");
    }
    for (const bool scripted : {false,true}) for (const int targetMaster : {83,109,50}) {
        auto setup=scene;
        swgb::ScenarioUnit carrier;
        carrier.spawnId=1; carrier.unitId=741; carrier.player=1; carrier.state=2;
        carrier.x=16.5f; carrier.y=16.5f;
        auto target=carrier;
        target.spawnId=2; target.unitId=targetMaster; target.y=21.5f;
        setup.units={carrier,target}; setup.nextUnitId=3;
        if (scripted) {
            swgb::ScenarioEffect order;
            order.type=12; order.fields.assign(6,-1); order.fields[5]=2; order.selectedUnitIds={1};
            swgb::ScenarioTrigger trigger;
            trigger.enabled=true; trigger.effects={order};
            setup.triggers={trigger};
        }
        swgb::Game game(assets);std::string error;
        check(game.initScenario(setup,&error),error.c_str());
        game.setKeyboardMouseControls(true);
        const auto start=game.objectPosition(1);
        if (scripted) game.update(1.f,{});
        const auto standing=game.objectGraphicForTesting(1);
        check(game.issuePointMoveForTesting(1,start[0]-5,start[1]),"Give the carrier an order to replace");
        if (scripted) game.update(.001f,{});
        else rightClick(game,1,2);
        const auto afterOrder=game.objectPosition(1);
        for (int i=0;i<80;++i) game.update(.1f,{});
        check(game.objectPosition(1)==afterOrder && std::hypot(afterOrder[0]-start[0],afterOrder[1]-start[1])<.2f &&
              game.objectTaskReferencesForTesting(2)==0,"A rejected return cancels the previous move and releases the target");
        check(game.objectUnitId(1)==741 && game.objectGraphicForTesting(1)==standing &&
              !game.objectCountForTesting(0,285),"The campaign hero stays in its carrier form with the holocron");
        const auto temple=game.spawnObjectForTesting(1,104,1,23.5f,20.5f);
        rightClick(game,1,temple);
        for (int i=0;i<240 && game.objectUnitId(1)==741;++i) game.update(.1f,{});
        check(game.objectUnitId(1)==1085 && game.garrisonedCount(temple)==1 && game.resource(1,7)==1,
              "The same campaign hero can subsequently deposit the holocron at the Temple");
    }
    {
        swgb::Game game(assets);std::string error;
        check(game.initScenario(scene,&error),error.c_str());
        game.setKeyboardMouseControls(true);
        const auto hero=game.spawnObjectForTesting(1,741,1,16.5f,16.5f);
        const auto knight=game.spawnObjectForTesting(1,36,1,16.5f,18.5f);
        const auto worker=game.spawnObjectForTesting(1,83,1,21.5f,17.5f);
        const auto heroStart=game.objectPosition(hero),knightStart=game.objectPosition(knight);
        check(game.selectObjectsForTesting({hero,knight}) && game.lookAtObject(worker),"Select both kinds of carrier");
        swgb::InputState click;
        click.screenW=960;click.screenH=544;click.commandPressed=true;
        check(game.objectScreenPosition(worker,960,544,click.pointerX,click.pointerY),"Locate the friendly worker");
        game.update(.125f,click);
        for(int i=0;i<80;++i) game.update(.1f,{});
        check(game.objectPosition(hero)==heroStart && game.objectPosition(knight)!=knightStart,
              "The hero's rejected return leaves the ordinary knight free to move");
    }
    for (const int held : {9,10}) {
        auto setup=scene;
        swgb::ScenarioUnit temple;
        temple.spawnId=12; temple.player=1; temple.unitId=104; temple.state=2;
        temple.x=temple.y=20.5f;
        setup.units={temple};
        for (int i=0;i<held;++i) {
            auto relic=temple;
            relic.spawnId=30+i; relic.player=0; relic.unitId=285; relic.garrisonedInId=12;
            setup.units.push_back(relic);
        }
        setup.nextUnitId=50;
        swgb::Game game(assets);std::string error;
        check(game.initScenario(setup,&error),error.c_str());
        game.setKeyboardMouseControls(true);
        const auto carrier=game.spawnObjectForTesting(1,36,1,16.5f,20.5f);
        rightClick(game,carrier,temple.spawnId);
        for (int i=0;i<150 && game.objectUnitId(carrier)==36;++i) game.update(.1f,{});
        const auto newRelic=newHolocron(game,carrier);
        check(game.objectUnitId(carrier)==44 && game.objectActive(newRelic) &&
              game.objectPlayer(newRelic)==0 && game.objectUnitId(newRelic)==285,
              "A carrier restores its normal form and creates a new Gaia holocron at the temple");
        check(game.objectPosition(newRelic)==game.objectPosition(held==9 ? temple.spawnId : carrier),
              "A boarded holocron moves to temple coordinates while a refused one keeps the carrier coordinates");
        check(game.garrisonedCount(temple.spawnId)==10 && game.resource(1,7)==10 &&
              game.garrisonContainerForTesting(newRelic)==(held==9 ? 12 : -1),
              "A full temple leaves the returned holocron outside while a spare slot admits it");
    }
    for (const auto diplomacy : {std::array<int,2>{3,3},std::array<int,2>{0,3},std::array<int,2>{1,0}}) {
        auto setup=scene;
        setup.players[0].diplomacy[2]=diplomacy[0];
        setup.players[1].diplomacy[1]=diplomacy[1];
        swgb::Game game(assets);std::string error;
        check(game.initScenario(setup,&error),error.c_str());
        game.setKeyboardMouseControls(true);
        const auto carrier=game.spawnObjectForTesting(1,36,1,15.5f,20.5f);
        const auto temple=game.spawnObjectForTesting(1,104,2,20.5f,20.5f);
        rightClick(game,carrier,temple);
        for(int i=0;i<100;++i) game.update(.1f,{});
        check(game.objectUnitId(carrier)==36 && game.garrisonedCount(temple)==0,
              "Returning a holocron requires an owned or mutually allied player temple");
    }
    const auto place=[](swgb::Scenario &setup,uint32_t id,int master,int owner,float x,float y) {
        swgb::ScenarioUnit unit;
        unit.spawnId=id;unit.unitId=master;unit.player=owner;unit.state=2;unit.x=x;unit.y=y;
        setup.units.push_back(unit);
        setup.nextUnitId=std::max(setup.nextUnitId,id+1);
    };
    const auto expectsCapture=[](swgb::Game &game,int viewer,bool captured) {
        const std::string rules=R"(
            (defrule (enemy-captured-holocrons) => (set-goal 1 1))
            (defrule (not (enemy-captured-holocrons)) => (set-goal 1 2))
        )";
        std::string error;
        check(game.loadAiSourceForTesting(viewer,"holocron-control",rules,{},&error),error.c_str());
        game.update(0,{});
        check(game.aiGoalForTesting(viewer,1)==(captured ? 1 : 2),
              "Enemy holocron control follows the announced owner and the reader's outgoing diplomacy");
    };
    for (int civ=1;civ<=8;++civ) {
        auto setup=scene;
        setup.players[0].civilization=setup.civilizations[0]=civ;
        setup.players[0].diplomacy[2]=setup.players[1].diplomacy[1]=3;
        const auto &rank=ranks[civ-1][0];
        place(setup,1,rank[0],1,24.5f,13.5f);
        place(setup,2,285,0,24.5f,17.5f);
        place(setup,3,104,1,20.5f,22.5f);
        swgb::Game game(assets);std::string error;
        check(game.initScenario(setup,&error),error.c_str());
        game.setKeyboardMouseControls(true);
        expectsCapture(game,2,false);
        rightClick(game,1,2);
        for (int i=0;i<100 && game.objectUnitId(1)!=rank[1];++i) game.update(.1f,{});
        check(game.objectUnitId(1)==rank[1] && game.resource(1,7)==0,
              "The Temple ledger stays empty while a Jedi carries the last holocron");
        expectsCapture(game,2,false);
        rightClick(game,1,3);
        for (int i=0;i<220 && game.garrisonedCount(3)==0;++i) game.update(.1f,{});
        check(game.garrisonedCount(3)==1 && game.resource(1,7)==1 && game.resource(1,55)==1,
              "Depositing the last holocron gives the Temple's owner control");
        expectsCapture(game,2,true);
        const auto location=game.objectPosition(3);
        game.setLocalPlayerForTesting(2);
        check(game.objectCountForTesting(1,201)==1 && game.objectCountForTesting(2,201)==1 &&
              game.tileVisibilityForTesting(int(location[0]),int(location[1]))==2,
              "Event 114 grants every normal player sight of the stocked Temple");
        game.setLocalPlayerForTesting(1);
        game.setDiplomacyForTesting(2,1,0);
        expectsCapture(game,2,false);
        game.setDiplomacyForTesting(2,1,1);
        expectsCapture(game,2,true);
        check(game.transferObjectForTesting(3,2),"Capture the Temple with its stored holocron");
        game.update(.075f,{});
        expectsCapture(game,1,true);
        expectsCapture(game,2,false);
        const auto returned=newHolocron(game,3);
        check(returned && game.ejectGarrisonedUnitForTesting(3,returned) && game.objectActive(returned) && game.resource(2,7)==0,
              "Ejecting the holocron puts it back on the ground");
        game.update(.075f,{});
        expectsCapture(game,1,false);
        game.update(.075f,{});
        check(game.objectCountForTesting(1,201)==0 && game.objectCountForTesting(2,201)==0,
              "Event 115 retires the Temple reveal markers");
    }
    uint32_t conquestCheckpoint=0;
    for (const int mode : {1,0}) {
        auto setup=scene;
        setup.victoryType=mode;
        setup.playerSlotCount=3;
        setup.players[2]=setup.players[1];
        setup.civilizations[2]=setup.civilizations[1];
        setup.players[0].alliedVictory=setup.players[1].alliedVictory=true;
        setup.players[2].diplomacy[1]=setup.players[2].diplomacy[2]=3;
        place(setup,1,285,0,18.5f,20.5f);
        place(setup,2,285,0,22.5f,20.5f);
        swgb::Game game(assets);std::string error;
        check(game.initScenario(setup,&error),error.c_str());
        game.setResourceForTesting(1,7,1);
        game.setResourceForTesting(2,7,1);
        game.seedLegacyRandomForTesting(16473);
        game.update(.075f,{});
        if (mode==1) conquestCheckpoint=game.worldCheckpointForTesting().value();
        else {
            uint32_t expected=conquestCheckpoint;
            expected=swgb::genieRandomDraw(expected);
            expected=swgb::genieRandomDraw(expected);
            const auto checkpoint=swgb::genieRandomDraw(expected);
            check(game.legacyRandomForTesting()==expected && game.worldCheckpointForTesting()==checkpoint,
                  "The Standard capture reseeds the world stream once for each of the three recipients");
        }
        check(game.resource(1,55)==1 && game.resource(2,55)==1,"Both opted-in allies hold the shared total");
        expectsCapture(game,3,mode==0);
        game.setDiplomacyForTesting(3,1,0);
        expectsCapture(game,3,false);
        game.setDiplomacyForTesting(3,1,3);
        game.setDiplomacyForTesting(2,1,1);
        game.update(.075f,{});
        expectsCapture(game,3,false);
        if (mode==1) continue;
        game.setDiplomacyForTesting(1,2,3);
        game.setDiplomacyForTesting(2,1,3);
        game.setResourceForTesting(1,7,0);
        game.setResourceForTesting(2,7,2);
        game.update(.075f,{});
        expectsCapture(game,3,true);
        game.setDiplomacyForTesting(1,2,0);
        game.setDiplomacyForTesting(2,1,0);
        game.update(.075f,{});
        game.setResourceForTesting(2,7,0);
        game.update(.075f,{});
        expectsCapture(game,3,true); // Losing the new group sends 115 only for its leader.
        game.setDiplomacyForTesting(3,2,0);
        expectsCapture(game,3,false);
    }
    for (const int holder : {1,2}) {
        auto setup=scene;
        place(setup,1,285,0,18.5f,20.5f);
        swgb::Game game(assets);std::string error;
        check(game.initScenario(setup,&error),error.c_str());
        std::vector<int> sounds;
        game.setInterfaceSoundPlayer([&](int id){sounds.push_back(id);});
        game.setResourceForTesting(holder,7,1);
        game.update(.25f,{});
        const int acquisition=holder==1 ? 3028 : 3029;
        auto message=assets.localizedString(acquisition);
        message.replace(message.find("%d"),2,"200");
        check(game.currentInstruction()==message && sounds==std::vector<int>{50311},
              "Acquiring every holocron announces the original 200-day clock and plays artheld");
        game.setResourceForTesting(holder,7,0);
        game.update(.25f,{});
        check(sounds==std::vector<int>({50311,50312}),"Losing a holocron cancels the clock and plays artlost");
        game.setResourceForTesting(holder,7,1);
        for (int step=1;step<=4000;++step) {
            game.update(.25f,{});
            if (step==2001 || step==2002 || step==3001 || step==3002) {
                const size_t warnings=holder==1 ? 0u : (step>=2002)+(step>=3002);
                check(sounds.size()==3+warnings,"Only enemies hear the 100- and 50-day warnings after crossing each threshold");
            }
            if (step==3999) check(game.matchResult()==-1,"One remaining countdown unit keeps the game in progress");
        }
        check(game.matchResult()==(holder==1 ? 1 : 0),"Standard holocron control gives its owner victory on original update 4000");
    }
    std::puts("PASS: Standard holocron victory, defeat, cancellation and enemy countdown warnings");
    std::puts("PASS: stock Jedi and Sith holocron pickup and temple returns across eight civilizations, competing orders, full temples and campaign units");
}
