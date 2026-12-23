// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

static void workerRoleChecks(swgb::Assets &assets) {
    for (int civ=1;civ<=8;++civ) {
        const auto &units=assets.dat().civs[civ].units;
        int workers=0;
        for (const auto &unit:units) {
            if (!unit.exists || unit.cls!=58 || !unit.taskSwapGroup) continue;
            ++workers;
            swgb::Scenario scene;
            scene.map.width=scene.map.height=40;scene.map.tiles.resize(1600);
            scene.playerSlotCount=1;scene.players[0].active=scene.players[0].human=true;
            scene.players[0].civilization=scene.civilizations[0]=civ;
            scene.nextUnitId=2;
            swgb::ScenarioUnit worker;
            worker.spawnId=1;worker.player=1;worker.state=2;worker.unitId=unit.id;
            worker.x=19.5f;worker.y=18.5f;scene.units.push_back(worker);
            swgb::Game game(assets);std::string error;
            check(game.initScenario(scene,&error),error.c_str());
            game.setKeyboardMouseControls(true);
            const auto checkName=[&](int role) {
                const int label=civ<=6 ? 34464+6*role+civ-1 : 34604+2*role+civ-7;
                const auto &name=assets.localizedString(label);
                check(!name.empty() && game.objectDisplayNameForTesting(1)==name,
                      "Worker title follows the installed job label for the owner's civilization");
            };
            checkName(unit.languageDllName-5001);
            const auto farm=game.spawnObjectForTesting(civ,50,1,20.5f,20.5f);
            const auto tree=game.spawnObjectForTesting(0,349,0,23.5f,18.5f);
            const auto building=game.spawnFoundationForTesting(civ,45,1,16.5f,18.5f,{});
            const auto harvester=game.spawnObjectForTesting(civ,199,1,22.5f,24.5f);
            check(farm && tree && building && harvester && game.damageObjectForTesting(harvester,20.f),
                  "Create farm, neutral carbon, foundation and damaged harvester");
            check(game.spawnObjectForTesting(civ,109,1,25.5f,11.5f) &&
                  game.spawnObjectForTesting(civ,109,1,26.5f,28.5f) &&
                  game.spawnObjectForTesting(civ,109,1,11.5f,18.5f),"Keep distant work sites in the player's sight");
            game.update(.075f,{});
            game.setObjectResourceForTesting(farm,15.f);
            check(game.selectObjectForTesting(1),"Select a scenario-authored worker specialist");
            int sound=-1;
            game.setUnitSoundPlayer([&](int id,int){sound=id;});
            const bool second=unit.taskSwapGroup==2;
            const auto command=[&](uint32_t target,int expected) {
                swgb::InputState click;click.commandPressed=true;
                check(game.lookAtObject(target) && game.objectScreenPosition(target,960,544,click.pointerX,click.pointerY),
                      "Locate the work site on screen");
                check(game.objectVisibleForTesting(target),"The selected job site is visible to the player");
                sound=-1;game.update(.075f,click);
                if (game.activeJobForTesting(1)!=expected)
                    std::fprintf(stderr,"civ %d source %d target %u expected job %d actual %d status %s\n",civ,unit.id,target,expected,game.activeJobForTesting(1),game.statusMessageForTesting().c_str());
                check(game.activeJobForTesting(1)==expected,"A contextual order installs the original specialist");
                if (units[expected].attackSound>=0)
                    check(sound==units[expected].attackSound,"The new specialist gives its own order acknowledgement");
            };
            command(farm,second?214:259);checkName(2);
            for (int i=0;i<240 && game.objectCarriedAmount(1)<=0;++i) game.update(.075f,{});
            check(game.objectCarriedAmount(1)>0,"The specialist reaches the farm and gathers food");
            command(tree,second?218:123);checkName(7);
            check(game.aiGatherTargetForTesting(1)==tree,"Redirect the farmer to a neutral tree");
            command(building,second?212:118);checkName(1);
            command(harvester,second?222:156);checkName(9);
            check(game.repairTargetForTesting(1)==harvester,"Redirect the builder to repair the harvester");
            struct Site {int target,owner,first,second,role;float x,y;};
            constexpr Site resources[]={
                {69,0,56,57,3,14.5f,20.5f}, {59,0,120,354,4,24.5f,15.5f},
                {66,0,579,581,5,17.5f,23.5f}, {102,0,124,220,8,15.5f,15.5f},
                {48,0,122,216,6,25.5f,22.5f}, {594,1,592,590,10,19.5f,16.5f}
            };
            for (const auto &site:resources) {
                const auto resource=game.spawnObjectForTesting(site.owner?civ:0,site.target,site.owner,site.x,site.y);
                check(resource!=0,"Create the next resource target");
                command(resource,second?site.second:site.first);
                checkName(site.role);
                check(game.aiGatherTargetForTesting(1)==resource,"The new job keeps the clicked resource as its target");
            }
        }
        check(workers==22,"Exercise both groups of eleven original worker masters");
    }
    std::puts("PASS: all 176 scenario worker variants can change jobs and acknowledge their new role");
}
