// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "power_field_checks.h"
static void powerGameplayChecks(swgb::Assets &assets) {
    using namespace swgb;
    powerFieldChecks();
    Scenario scenario;scenario.map.width=scenario.map.height=64;scenario.map.tiles.resize(64*64);
    scenario.playerSlotCount=2;scenario.nextUnitId=1;scenario.civilizations.fill(1);
    for(int i=0;i<2;++i) {
        scenario.players[i].active=true;scenario.players[i].human=true;scenario.players[i].civilization=1;
        scenario.players[i].diplomacy.fill(0);
    }
    std::string error;
    const auto spawn=[](Game &g,int id,int owner,float ox,float oy) {
        return g.spawnObjectForTesting(1,id,owner,oy,64-ox);
    };
    Game game(assets);check(game.initScenario(scenario,&error),error.c_str());
    const int radius=std::min(20,int(game.playerAttributeForTesting(1,18)));
    check(radius>=1 && radius<20,"Original core radius permits boundary fixture");
    const auto core=spawn(game,12,1,24.5f,24.5f);
    const auto edge=spawn(game,84,1,24.5f+radius,24.5f);
    const auto outside=spawn(game,84,1,25.5f+radius,24.5f);
    const auto ally=spawn(game,84,2,24.5f+radius,24.5f);
    check(core&&edge&&outside&&ally,"Power boundary objects created");
    const auto receiverGraphic=assets.dat().civs[1].units[84].garrisonGraphic;
    check(receiverGraphic>=0 && game.powerOverlayForTesting(edge)<0,"A new receiver starts with its base graphic");
    check(!game.objectPoweredForTesting(edge),"New source does not mutate previous world power snapshot");
    game.updatePaused(1,{});
    check(!game.objectPoweredForTesting(edge),"Pause does not rebuild power field");
    game.update(.1f,{});
    check(game.objectPoweredForTesting(edge)&&!game.objectPoweredForTesting(outside),
          "Power reaches integer stencil edge but does not add collision footprint");
    check(game.powerOverlayForTesting(edge)==receiverGraphic && game.powerOverlayForTesting(ally)==receiverGraphic &&
          game.powerOverlayForTesting(outside)<0 && game.powerOverlayForTesting(core)<0,
          "Owner updates install the DAT overlay on powered receivers inside their own or allied field");
    game.setDiplomacyForTesting(2,1,3);
    check(game.objectPoweredForTesting(ally,true) && !game.objectPoweredForTesting(ally),
          "Construction sees power from an emitter allied toward the recipient");
    game.setDiplomacyForTesting(2,1,0);
    game.setDiplomacyForTesting(1,2,3);
    check(!game.objectPoweredForTesting(ally,true),
          "The recipient's one-way alliance does not supply construction power");
    check(game.damageObjectForTesting(core,100000),"Destroy power source");
    check(game.objectPoweredForTesting(edge),"Destroyed source remains in current world snapshot until next step");
    game.updatePaused(1,{});
    check(game.objectPoweredForTesting(edge),"Pause preserves pre-destruction power snapshot");
    game.update(.1f,{});
    check(!game.objectActive(core) && game.objectPoweredForTesting(edge),"The world snapshots the standing core before its owner processes lethal damage");
    game.update(.1f,{});
    check(!game.objectPoweredForTesting(edge),"The first world snapshot after retirement clears the power field");
    check(game.powerOverlayForTesting(edge)<0 && game.powerOverlayForTesting(ally)<0,
          "Losing power removes the overlay on the building's next update");

    Game construction(assets);check(construction.initScenario(scenario,&error),error.c_str());
    const auto foundation=construction.spawnFoundationForTesting(1,12,1,24.5f,39.5f,{});
    const auto receiver=spawn(construction,84,1,26.5f,24.5f);
    check(foundation&&receiver,"Power construction fixture");
    construction.update(.1f,{});
    check(!construction.objectPoweredForTesting(receiver),"Incomplete core emits no power");
    check(construction.completeFoundationForTesting(foundation),"Finish core through building completion");
    check(!construction.objectPoweredForTesting(receiver),"Completion waits for next power snapshot");
    // The helper finishes work; the scheduled owner callback performs actual
    // building completion after this world's power snapshot has been captured.
    for(int n=0;n<20&&construction.underConstructionObjectCount();++n)construction.update(.1f,{});
    check(construction.underConstructionObjectCount()==0,"Scheduled owner callback completes core");
    check(!construction.objectPoweredForTesting(receiver),"Completion after snapshot cannot emit in the same world step");
    construction.update(.1f,{});
    check(construction.objectPoweredForTesting(receiver),"Completed core emits on following world step");

    const auto &dat=assets.dat();
    // CC has no radius research. This authored DAT-resource fixture verifies
    // loading a different radius, without inventing an original technology.
    {
        auto &loadedRadius=const_cast<swgb::dat::DatFile&>(assets.dat()).civs[1].resources[18];
        struct RestoreRadius {float &value,saved;~RestoreRadius(){value=saved;}} restore{loadedRadius,loadedRadius};
        loadedRadius=float(radius+2)+.75f;
        Game altered(assets);check(altered.initScenario(scenario,&error),error.c_str());
        const auto alteredCore=spawn(altered,12,1,24.5f,24.5f);
        const auto alteredReceiver=spawn(altered,84,1,25.5f+radius,24.5f);
        check(alteredCore&&alteredReceiver,"Authored loaded-radius fixture");
        check(altered.playerAttributeForTesting(1,18)==loadedRadius,"Loaded DAT radius reaches actual owner provider");
        altered.update(.1f,{});
        check(altered.objectPoweredForTesting(alteredReceiver),"Loaded radius expands original stencil beyond default boundary");
    }

    {
        auto fieldScene=scenario;
        fieldScene.civilizations[0]=fieldScene.players[0].civilization=2;
        Game field(assets);
        check(field.initScenario(fieldScene,&error),error.c_str());
        const int range=int(field.playerAttributeForTesting(1,29));
        check(range>0 && range<18,"Gungan mobile shield has a stock field radius");
        const auto generator=field.spawnObjectForTesting(2,2,1,24.5f,39.5f);
        const auto worker=spawn(field,83,1,24.5f+range,24.5f);
        const auto outside=spawn(field,83,1,25.5f+range,24.5f);
        const auto ally=spawn(field,83,2,24.5f,26.5f);
        const auto aircraft=spawn(field,32,1,25.5f,24.5f);
        field.setDiplomacyForTesting(2,1,3);
        field.update(.075f,{});
        check(field.shieldFieldGraphicForTesting(generator)==10284,"The mobile generator displays its original animated ring");
        check(field.objectShielded(worker) && !field.objectShielded(outside),
              "A mobile shield covers its last stencil tile without a power core");
        check(field.objectShielded(ally) && !field.objectShielded(aircraft),
              "A generator protects an ally's worker while an aircraft requires its own shielding");
        const auto shelter=spawn(field,109,1,24.5f,29.5f);
        const auto passenger=spawn(field,83,1,24.5f,28.5f);
        check(field.garrisonForTesting(passenger,shelter),"Order a worker into a covered Command Center");
        for(int tick=0;tick<100 && field.garrisonContainerForTesting(passenger)<0;++tick)field.update(.075f,{});
        check(field.garrisonContainerForTesting(passenger)==int32_t(shelter),"Worker reaches the covered Command Center");
        const float initial=field.objectShieldPoints(passenger);
        field.update(1.f,{});
        check(field.objectShieldPoints(passenger)==initial+2.f,"Workers continue charging shields inside a protected building");
        field.setDiplomacyForTesting(1,2,3);
        field.setDiplomacyForTesting(2,1,0);
        field.update(.075f,{});
        check(!field.objectShielded(ally),"A recipient's one-way alliance cannot supply its own shield");
        check(field.moveObjectForTesting(generator,44.5f,12.5f) && field.objectShielded(worker),
              "Moving a generator leaves the current world's shield tiles available");
        field.update(.075f,{});
        check(!field.objectShielded(worker),"The next world update moves the mobile shield field");
        const float beforeDrain=field.objectShieldPoints(passenger);
        field.update(1.25f,{});
        check(beforeDrain>0.f && field.objectShieldPoints(passenger)<beforeDrain,
              "A sheltered worker loses shielding after its building leaves the field");
    }

    for(int civ=1;civ<=8;++civ) {
        auto fieldScene=scenario;
        fieldScene.civilizations[0]=fieldScene.players[0].civilization=civ;
        Game field(assets);
        check(field.initScenario(fieldScene,&error),error.c_str());
        const auto generator=field.spawnObjectForTesting(civ,335,1,25.5f,25.5f);
        field.update(.075f,{});
        check(field.shieldFieldGraphicForTesting(generator)<0,"A generator without power has no shield overlay");
        field.spawnObjectForTesting(1,12,2,26.5f,25.5f);
        field.update(.075f,{});
        check(field.shieldFieldGraphicForTesting(generator)==dat.civs[civ].units[335].garrisonGraphic,
              "Allied power installs the original civilization-specific generator art");
    }

    {
        // Boss Nass 3 uses a shielded power core feeding a generator beside the Keep.
        Game field(assets);
        check(field.initScenario(scenario,&error),error.c_str());
        const auto power=spawn(field,12,1,24.5f,26.5f);
        const auto generator=spawn(field,335,1,24.5f,24.5f);
        const auto keep=spawn(field,1293,1,24.5f,17.5f);
        check(power && generator && keep,"Power core, shield generator and campaign Keep spawned");
        for(int i=0;i<800;++i)field.update(1.f,{});
        const float full=field.objectMaxHitPoints(keep);
        const float drain=field.playerAttributeForTesting(1,26);
        check(field.objectShielded(power) && field.objectShielded(keep) &&
              field.objectShieldPoints(keep)==full && full>drain && drain>0,
              "A powered generator shields both its own power supply and the Keep");
        check(field.damageObjectForTesting(power,field.objectHitPoints(power)+field.objectShieldPoints(power)),
              "Lethal damage penetrates the core shield");
        field.update(.075f,{});
        check(!field.objectActive(power) && field.objectShielded(keep),
              "Core retirement preserves the current shield snapshot");
        field.update(.075f,{});
        check(!field.objectPoweredForTesting(generator) && !field.objectShielded(keep) &&
              field.objectShieldPoints(keep)==full,
              "Loss of power stops coverage before the first shield drain");
        field.updatePaused(2.f,{});
        check(field.objectShieldPoints(keep)==full,"Paused Keep retains its residual shield");
        field.update(1.f,{});
        check(field.objectShieldPoints(keep)==full-drain,"Unpowered Keep loses one drain increment");
        field.update(full/drain+1.f,{});
        check(field.objectShieldPoints(keep)==0 && field.objectMaxShieldPoints(keep)==0 &&
              field.objectHitPoints(keep)==full,"Shield depletion leaves Keep health intact");
    }

    int droidId=-1,transportId=-1;
    for(const auto &unit:dat.civs[1].units)if(unit.cls==61&&unit.speed>0&&unit.id>=0&&size_t(unit.id)<dat.unitHeaders.size()) {
        for(const auto &task:dat.unitHeaders[size_t(unit.id)].tasks)if(task.actionType==3)
            for(const auto &container:dat.civs[1].units)
                if(container.speed>0&&container.garrisonCapacity>0&&container.flyMode>0&&
                   ((task.classId>=0&&task.classId==container.cls)||(task.unitId>=0&&task.unitId==container.id))) {
                    droidId=unit.id;transportId=container.id;break;
                }
        if(droidId>=0)break;
    }
    check(droidId>=0&&transportId>=0,"Original DAT provides power droid and compatible transport");
    Game droid(assets);check(droid.initScenario(scenario,&error),error.c_str());
    const auto portable=spawn(droid,droidId,1,24.5f,24.5f);
    const auto nearby=spawn(droid,84,1,24.5f,26.5f);
    const auto transport=spawn(droid,transportId,1,24.5f,24.5f);
    check(portable&&nearby&&transport,"Portable power fixture");droid.update(.1f,{});
    check(droid.objectPoweredForTesting(nearby),"Class61 droid emits owner resource30 field");
    check(droid.garrisonForTesting(portable,transport),"Board power droid into compatible transport");
    for(int n=0;n<300&&droid.garrisonContainerForTesting(portable)<0;++n)droid.update(.1f,{});
    check(droid.garrisonContainerForTesting(portable)==int32_t(transport),"Power droid reaches transport");
    droid.update(.1f,{});
    check(!droid.objectPoweredForTesting(nearby),"Contained class61 droid no longer emits power");
    for(int count:{2,3}) {
        Game facts(assets);check(facts.initScenario(scenario,&error),error.c_str());
        check(spawn(facts,12,1,24.5f,24.5f)!=0,"Allied core for unpowered PER fact");
        for(int i=0;i<count;++i)check(spawn(facts,84,2,24.5f+2*i,24.5f)!=0,"Owned unpowered production building");
        check(spawn(facts,68,2,24.5f,27.5f)!=0,"Excluded unpowered building does not inflate count");
        check(facts.loadAiSourceForTesting(2,"original-unpowered",R"(
(defrule (strategic-number sn-max-unpowered-buildings == 2) => (set-goal 932 1))
(defrule (too-many-unpowered-buildings) => (set-goal 930 1))
(defrule (not (too-many-unpowered-buildings)) => (set-goal 931 1))
)",{},&error),error.c_str());
        for(int n=0;n<12;++n)facts.update(.1f,{});
        check(facts.aiGoalForTesting(2,932)==1,"Original SN162 default is2");
        check(facts.aiGoalForTesting(2,930)==(count>2) && facts.aiGoalForTesting(2,931)==(count<=2),
              "PER strict2/3 unpowered threshold ignores allied power and excluded prototypes");
    }

}
