// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
static void scenarioImportChecks(swgb::Assets &assets) {
    swgb::Scenario scenario;
    scenario.map.width=scenario.map.height=32;scenario.map.tiles.resize(32*32);
    scenario.playerSlotCount=2;scenario.civilizations.fill(1);
    for(int i=0;i<2;++i){auto &p=scenario.players[i];p.active=true;p.human=i==0;p.civilization=1;}
    swgb::ScenarioUnit center;center.unitId=109;center.player=1;center.state=2;center.x=16;center.y=16;
    swgb::ScenarioUnit worker=center;worker.spawnId=1;worker.unitId=83;worker.garrisonedInId=0;
    scenario.units={center,worker};scenario.nextUnitId=2;
    swgb::ScenarioTrigger remove;remove.enabled=true;
    swgb::ScenarioEffect effect;effect.type=15;effect.selectedUnitIds={0};remove.effects.push_back(effect);
    swgb::ScenarioTrigger victory;victory.enabled=true;
    swgb::ScenarioCondition destroyed;destroyed.type=6;destroyed.fields.resize(4,-1);destroyed.fields[2]=0;destroyed.fields[3]=0;victory.conditions.push_back(destroyed);
    effect={};effect.type=13;effect.fields.resize(8,-1);effect.fields[7]=1;victory.effects.push_back(effect);
    swgb::ScenarioTrigger delayedDefeat=victory;
    swgb::ScenarioCondition timer;timer.type=10;timer.fields.resize(8,-1);timer.fields[7]=1;
    delayedDefeat.conditions={timer};delayedDefeat.effects.front().fields[7]=2;
    scenario.triggers={remove,victory,delayedDefeat};scenario.triggerOrder={0,1,2};
    swgb::Game game(assets);std::string error;
    check(game.initScenario(scenario,&error),error.c_str());
    check(game.objectRegisteredForTesting(2)&&game.objectUnitId(2)==109&&game.objectRegisteredForTesting(1),
          "Imported ID0 gets an addressable unused ID without changing nonzero IDs");
    check(game.garrisonContainerForTesting(1)==2,"Garrison reference to original ID0 follows the remap");
    check(scenario.units[0].spawnId==0&&scenario.units[1].garrisonedInId==0&&scenario.triggers[0].effects[0].selectedUnitIds[0]==0&&scenario.triggers[1].conditions[0].fields[3]==0,
          "Import normalization leaves source scenario untouched");
    game.update(.2f,{});
    check(game.currentInstruction()==assets.localizedString(9004)+" Enter: main menu.",
          "Imported scenario immediately shows the localized match result");
    check(!game.objectActive(2)&&game.matchResult()==1,
          "Selected-object effect and destroyed-object condition both address remapped ID0");
    game.update(1.f,{});
    check(game.matchResult()==1,"Later scenario triggers cannot reverse a finished match");
    check(game.spawnObjectForTesting(1,83,1,5,5)==3,"Future object IDs cannot collide with the imported replacement");
    swgb::Scenario sparse=scenario;
    sparse.units[1].spawnId=5;sparse.nextUnitId=6;
    sparse.triggers[0].effects[0].selectedUnitIds.push_back(1);
    sparse.triggers[0].effects[0].fields.resize(6,-1);sparse.triggers[0].effects[0].fields[5]=2;
    sparse.triggers[1].conditions[0].fields[3]=3;
    check(game.initScenario(sparse,&error)&&game.objectUnitId(4)==109&&game.garrisonContainerForTesting(5)==4,
          "A sparse scenario reuses an unreferenced editor ID for object zero");
    check(game.spawnObjectForTesting(1,83,1,5,5)==6,"A deleted-ID gap preserves the original first runtime ID");
    game.update(.2f,{});
    scenario.units.push_back(center);
    check(!game.initScenario(scenario,&error),"Ambiguous duplicate zero IDs are rejected");
    scenario.units.pop_back();scenario.units[1].spawnId=uint32_t(std::numeric_limits<int32_t>::max());
    check(!game.initScenario(scenario,&error)&&game.matchResult()==1,
          "Unrepresentable signed-reference replacement rejects before resetting the match");
    swgb::Scenario cliffs=scenario;
    cliffs.units.clear();cliffs.triggers.clear();cliffs.nextUnitId=26;
    for (int face=0;face<25;++face) {
        swgb::ScenarioUnit cliff{};
        cliff.spawnId=uint32_t(face+1);cliff.unitId=264;cliff.state=2;
        cliff.x=2.f+float(face%5);cliff.y=2.f+float(face/5);cliff.rotation=float(face)+.25f;
        cliffs.units.push_back(cliff);
    }
    check(game.initScenario(cliffs,&error),error.c_str());
    for (int face=0;face<25;++face) {
        const float facing=game.objectFacing(uint32_t(face+1));
        const double screenX=2*(std::cos(facing)-std::sin(facing));
        const double screenY=std::cos(facing)+std::sin(facing);
        const double pi=std::acos(-1.);
        const auto angle=std::lround((std::atan2(screenY,screenX)-pi*.5)/(2*pi/25));
        check((angle%25+25)%25==face,"Scenario cliff renders the original packed face after truncating rotation");
    }
    std::puts("PASS: scenario ID0 registration, garrison and trigger references, future IDs and source immutability");
}
