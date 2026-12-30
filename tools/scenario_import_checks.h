// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "idle_selection_checks.h"
#include "scenario_object_condition_checks.h"
#include "scenario_training_queue_checks.h"
#include "scenario_unit_availability_checks.h"
static void scenarioAttackNoticeChecks(swgb::Assets &assets) {
    swgb::Scenario scene;
    scene.map.width=scene.map.height=40;
    scene.map.tiles.resize(1600);
    scene.nextUnitId=1;
    scene.playerSlotCount=2;
    for(int i=0;i<2;++i) {
        auto &slot=scene.players[i];
        slot.active=slot.human=true;
        scene.civilizations[i]=slot.civilization=1;
        slot.diplomacy[2-i]=3;
    }
    auto &source=scene.players[1];
    source.name="Raiders %s";
    swgb::Game game(assets);
    std::string error;
    const auto hit=[&](int victimType,int attackerType,int owner,int messageId,const std::string &name) {
        check(game.initScenario(scene,&error),error.c_str());
        const auto victim=game.spawnObjectForTesting(1,victimType,1,16,16);
        const auto attacker=game.spawnObjectForTesting(owner?1:0,attackerType,owner,21,16);
        check(victim && attacker && game.damageObjectForTesting(victim,1,attacker),"Local target takes damage");
        auto text=assets.localizedString(messageId);
        auto pos=text.find("%s");
        if(pos!=std::string::npos) text.replace(pos,2,name);
        check(game.statusMessageForTesting()==(text.empty()?"WE ARE UNDER ATTACK!":text),
              "Attack warning uses the target category and inserts the attacker name once");
    };
    hit(83,448,2,37156,source.name);
    source.nameStringId=48801;
    const auto &localized=assets.localizedString(source.nameStringId);
    hit(109,448,2,37160,localized.empty()?source.name:localized);
    source.nameStringId=999999;
    hit(83,448,2,37156,source.name);
    hit(83,1251,0,37165,{});
}

static void scenarioImportChecks(swgb::Assets &assets) {
    scenarioAttackNoticeChecks(assets);
    scenarioObjectConditionChecks(assets);
    idleSelectionChecks(assets);
    scenarioTrainingQueueChecks(assets);
    scenarioUnitAvailabilityChecks(assets);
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
    swgb::ScenarioCondition timer;timer.type=10;timer.fields.resize(8,-1);timer.fields[7]=3;
    delayedDefeat.conditions={timer};delayedDefeat.effects.front().fields[7]=2;
    scenario.triggers={remove,victory,delayedDefeat};scenario.triggerOrder={0,1,2};
    swgb::Game game(assets);std::string error;
    {
        auto landscape=scenario;
        landscape.triggers.clear();
        landscape.triggerOrder.clear();
        landscape.units.clear();
        std::string clip;
        game.setAmbientSoundPlayer([&](const std::string &name){clip=name;return 1.f;});
        const auto listen=[&](int terrain) {
            for(auto &tile:landscape.map.tiles)tile.terrain=terrain;
            check(game.initScenario(landscape,&error),error.c_str());
            clip.clear();
            game.updatePaused(3.f,{});
            check(clip.empty(),"Pause does not advance terrain ambience");
            game.update(2.1f,{});
            return clip;
        };
        check(listen(0).find("ETERA-")==0,"Grass uses its external terrain clip");
        check(listen(1).find("ETERA-W")==0,"Water uses the installed water clips");
        check(listen(26).find("ETERA-B")==0,"ICE1 uses its assigned sound despite the terrain name");
        check(listen(3).empty(),"Metal with no sound assignment stays silent");
        game.setAmbientSoundPlayer({});
    }
    {
        auto discovery=scenario;
        discovery.triggers.clear();
        discovery.triggerOrder.clear();
        discovery.units.clear();
        auto add=[&](int owner,int master,float x,float y) {
            auto actor=center;
            actor.spawnId=discovery.nextUnitId++;
            actor.player=owner;actor.unitId=master;actor.x=x;actor.y=y;
            discovery.units.push_back(actor);
            return actor.spawnId;
        };
        const auto scout=add(1,452,6.5f,6.5f);
        const auto medic=add(0,947,24.5f,24.5f);
        const auto outpost=add(0,1187,26.5f,24.5f);
        const auto prey=add(0,1249,23.5f,23.5f);
        check(game.initScenario(discovery,&error),error.c_str());
        game.update(.075f,{});
        check(game.objectPlayer(medic)==0 && game.objectPlayer(outpost)==0,
              "Exploration alone leaves a distant neutral medic and tower unclaimed");
        check(game.moveObjectForTesting(scout,24.5f,8.5f),"Approach neutral medic and tower");
        for (int i=0;i<3;++i) game.update(.075f,{});
        check(game.objectPlayer(medic)==1 && game.objectPlayer(outpost)==1 &&
              game.objectPlayer(prey)==0 && game.objectActive(prey),
              "The scenario sight callback rescues a medic and tower before one second and excludes wild prey");
        check(game.transferObjectForTesting(medic,0),"Return the medic to Gaia");
        for (int i=0;i<20;++i) game.update(.075f,{});
        check(game.objectPlayer(medic)==0,"The first rescue consumes the sight flag");
        discovery.players[0].human=false;
        discovery.players[1].human=true;
        const auto second=add(2,452,25.5f,23.5f);
        discovery.units.front().x=23.5f;discovery.units.front().y=24.5f;
        check(game.initScenario(discovery,&error),error.c_str());
        game.update(.075f,{});
        check(game.objectPlayer(medic)==0 && game.objectPlayer(second)==2,
              "The lowest viewer is tested first even when computer controlled");
        check(game.moveObjectForTesting(scout,4.5f,4.5f),"Move computer observer away");
        for (int i=0;i<3;++i) game.update(.075f,{});
        check(game.objectPlayer(medic)==2,"A sight change lets the remaining human rescue the medic");
        std::puts("PASS: direct scenario discovery, viewer order and one-shot neutral rescue");
    }
    {
        auto escort=scenario;
        escort.units.clear();
        escort.triggers.clear();
        escort.triggerOrder.clear();
        auto add=[&](int id,int player,int master,float x) {
            swgb::ScenarioUnit u;
            u.spawnId=id;u.state=2;u.player=player;u.unitId=master;u.x=x;u.y=10.5f;
            escort.units.push_back(u);
        };
        add(1,1,452,5.5f);
        add(2,0,1321,24.5f);
        add(3,0,1321,26.5f);
        add(4,0,452,23.5f);
        escort.nextUnitId=5;
        for(int id:{2,3,4}) {
            swgb::ScenarioCondition arrive;
            arrive.type=1;arrive.fields.resize(16,-1);arrive.fields[2]=id;
            arrive.fields[9]=arrive.fields[10]=2;
            arrive.fields[11]=arrive.fields[12]=4;
            swgb::ScenarioTrigger t;t.enabled=id!=3;t.conditions={arrive};
            escort.triggerOrder.push_back(escort.triggers.size());
            escort.triggers.push_back(t);
        }
        check(game.initScenario(escort,&error),error.c_str());
        auto tick=[&]{for(int n=0;n<20;++n) game.update(.075f,{});};
        tick();
        check(game.objectPlayer(2)==0,"Distant escort remains neutral");
        check(game.moveObjectForTesting(1,10.5f,6.5f),"Approach neutral escort");
        tick();
        check(game.objectVisibleForTesting(2),"Rescuers see the escort");
        check(game.objectPlayer(2)==1 && !game.triggerFired(0),"Discovering the escort grants control before arrival");
        check(game.objectPlayer(3)==1 && game.objectPlayer(4)==1 && !game.triggerFired(1),
              "Direct sight rescues both the dormant escort and the ordinary trooper without activating objectives");
        check(game.moveObjectForTesting(2,3.5f,28.5f),"Return rescued hero");
        tick();
        check(game.triggerFired(0),"Returning the same hero completes the escort");
        std::puts("PASS: scenario escort discovery and return");
    }
    {
        auto rescue=scenario;
        rescue.units.clear();
        rescue.nextUnitId=1;
        rescue.triggerOrder={0};
        auto add=[&](int player,int type,float x,float y) {
            swgb::ScenarioUnit u;
            u.spawnId=rescue.nextUnitId++;u.player=player;u.unitId=type;u.state=2;u.x=x;u.y=y;
            rescue.units.push_back(u);
            return u.spawnId;
        };
        add(1,452,10.5f,10.5f);
        const auto animal=add(0,1430,12.5f,10.5f);
        const auto distant=add(0,1430,25.5f,10.5f);
        const auto owned=add(2,1430,10.5f,13.5f);
        const auto soldier=add(0,452,9.5f,10.5f);
        swgb::ScenarioCondition arrive;
        arrive.type=5;arrive.fields.resize(16,-1);
        arrive.fields[0]=1;arrive.fields[4]=1430;arrive.fields[5]=1;
        arrive.fields[9]=arrive.fields[10]=2;
        arrive.fields[11]=arrive.fields[12]=4;
        swgb::ScenarioTrigger objective;
        objective.enabled=objective.objective=true;
        objective.conditions={arrive};
        auto start=[&](const swgb::ScenarioTrigger &trigger) {
            rescue.triggers={trigger};
            check(game.initScenario(rescue,&error),error.c_str());
            for(int n=0;n<20;++n) game.update(.075f,{});
            check(game.objectVisibleForTesting(animal),"Rescuer can see the neutral animal");
        };
        auto disabled=objective;disabled.enabled=false;
        start(disabled);
        check(game.objectPlayer(animal)==1 && game.objectPlayer(soldier)==1 && !game.triggerFired(0),
              "Sight rescues visible actors even with the return objective disabled");
        auto counter=objective;counter.objective=false;
        start(counter);
        check(game.objectPlayer(animal)==1 && game.objectPlayer(distant)==0,
              "An ordinary area counter leaves sight-based rescue unchanged");
        auto invalid=objective;invalid.conditions[0].fields.resize(9);
        start(invalid);
        check(game.objectPlayer(animal)==1 && game.objectPlayer(distant)==0,
              "A missing destination leaves sight-based rescue unchanged");
        auto foreign=objective;foreign.conditions[0].fields[5]=2;
        start(foreign);
        check(game.objectPlayer(animal)==1 && game.objectPlayer(distant)==0,
              "Another player's objective cannot redirect a sight rescue or reveal a distant animal");
        auto empty=objective;empty.conditions[0].fields[0]=0;
        start(empty);
        check(game.objectPlayer(animal)==1 && game.objectPlayer(distant)==0,
              "Sight rescue also applies with an empty-area condition");
        auto troops=objective;troops.conditions[0].fields[4]=452;
        start(troops);
        check(game.objectPlayer(soldier)==1 && game.objectPlayer(animal)==1 && game.objectPlayer(distant)==0,
              "Area filters do not constrain which visible actors can be rescued");
        // A delivery can consume the requested units while retaining an
        // unrelated editor category on the removal effect.
        swgb::ScenarioEffect consume;
        consume.type=15;consume.fields.resize(23,-1);
        consume.fields[6]=1430;consume.fields[7]=1;consume.fields[21]=1;
        objective.effects={consume};
        start(objective);
        check(game.objectPlayer(animal)==1 && !game.triggerFired(0),"Discover a neutral objective animal before returning it");
        check(game.objectPlayer(distant)==0 && game.objectPlayer(owned)==2,"Rescue leaves unseen and already owned animals alone");
        check(game.moveObjectForTesting(animal,3.5f,28.5f),"Return the rescued animal to the objective area");
        for(int n=0;n<20;++n) game.update(.075f,{});
        check(game.triggerFired(0),"The returned animal counts for its new owner");
        check(!game.objectActive(animal) && game.objectActive(distant) && game.objectActive(owned) &&
              game.objectActive(soldier),"Removal uses the exact prototype and owner despite the editor category");
        std::puts("PASS: scenario area objective animal rescue and return");
    }
    {
        // A transport pickup removes regular troops but leaves the heroes
        // inside the same area for the following mission objective.
        auto pickup=scenario;
        pickup.players[1].human=true;
        pickup.units.clear();
        const auto add=[&](int owner,int prototype,float x) {
            auto actor=center;
            actor.spawnId=pickup.nextUnitId++;
            actor.player=owner;actor.unitId=prototype;actor.x=x;
            pickup.units.push_back(actor);
            return actor.spawnId;
        };
        const auto trooper=add(1,307,12);
        const auto master=add(1,731,14);
        const auto apprentice=add(1,814,16);
        const auto outside=add(1,307,25);
        const auto ally=add(2,307,18);
        pickup.triggerOrder={0};
        for(int operation:{15,14}) for(int category:{4,5}) {
            swgb::ScenarioEffect take;
            take.type=operation;take.fields.assign(23,-1);
            take.fields[7]=1;take.fields[21]=category;
            take.fields[16]=10;take.fields[17]=10;take.fields[18]=20;take.fields[19]=20;
            swgb::ScenarioTrigger depart;depart.enabled=true;depart.effects={take};
            pickup.triggers={depart};
            check(game.initScenario(pickup,&error),error.c_str());
            game.update(1.05f,{});
            check(game.triggerFired(0) && (game.objectHitPoints(trooper)>0)==(category!=4) &&
                  (game.objectHitPoints(master)>0)==(category!=5) &&
                  (game.objectHitPoints(apprentice)>0)==(category!=5),
                  "Area kill and removal distinguish regular troops from heroes by combat level");
            check(game.objectHitPoints(ally)>0 && game.objectHitPoints(outside)>0,
                  "Area cleanup leaves other owners and outlying troops untouched");
        }
        std::puts("PASS: scenario area kill and removal separate troop and hero categories");
    }
    {
        auto levels=scenario;
        levels.triggers.clear();
        levels.triggerOrder.clear();
        for(int threshold=0;threshold<=4;++threshold) {
            swgb::ScenarioCondition condition;
            condition.type=19;
            condition.fields={threshold};
            swgb::ScenarioTrigger trigger;
            trigger.enabled=true;
            trigger.conditions={condition};
            levels.triggers.push_back(trigger);
            levels.triggerOrder.push_back(threshold);
        }
        for(int difficulty=0;difficulty<=4;++difficulty) {
            check(game.initScenario(levels,&error,difficulty),error.c_str());
            for(int step=0;step<20;++step) game.update(.075f,{});
            for(int threshold=0;threshold<=4;++threshold)
                check(game.triggerFired(threshold)==(difficulty>=threshold),
                      "Scenario difficulty includes every threshold up to the selected level");
        }
    }
    {
        auto recon=scenario;
        auto plane=center;
        plane.spawnId=2;plane.unitId=163;plane.player=2;plane.x=8;
        recon.units.push_back(plane);recon.nextUnitId=3;
        auto lost=victory;
        swgb::ScenarioCondition defeated;defeated.type=13;defeated.fields.resize(6,-1);defeated.fields[5]=2;
        lost.conditions={defeated};
        auto destroy=remove;
        destroy.conditions={timer};destroy.effects.front().type=14;destroy.effects.front().selectedUnitIds={2};
        recon.triggers={destroy,lost};recon.triggerOrder={0,1};
        check(game.initScenario(recon,&error),"load reconnaissance scenario");
        for(int i=0;i<30;++i)game.update(.075f,{});
        check(!game.triggerFired(1),"surviving aircraft prevents defeat");
        for(int i=0;i<160 && !game.triggerFired(1);++i)game.update(.075f,{});
        check(game.triggerFired(0)&&game.triggerFired(1),"loss of final aircraft satisfies Player Defeated without resignation");
        recon.units.pop_back();
        check(game.initScenario(recon,&error),"reload with empty reinforcement slot");
        for(int i=0;i<80;++i)game.update(.075f,{});
        check(!game.triggerFired(1),"empty reinforcement slot is not a defeated army");
    }
    // Scenario files store the river under the deck. Span axes rotate with the map.
    for (bool acrossX : {false,true}) {
        auto crossing=scenario;
        crossing.triggers={remove};
        crossing.triggers.front().effects.front().selectedUnitIds={3};
        crossing.triggerOrder={0};
        for(int i=0;i<32;++i) for(int j=15;j<=16;++j)
            crossing.map.tiles[acrossX ? i*32+j : j*32+i].terrain=1;
        auto ram=center;
        ram.spawnId=2;ram.unitId=200;
        ram.x=acrossX?10.5f:16.5f;ram.y=acrossX?16.5f:10.5f;
        auto span=center;
        span.spawnId=3;span.player=2;span.unitId=acrossX?1022:1027;
        span.x=acrossX?16.f:16.5f;span.y=acrossX?16.5f:16.f;
        crossing.units={ram,span};
        crossing.nextUnitId=4;
        check(game.initScenario(crossing,&error),error.c_str());
        auto open=[&](int side) {
            return game.positionPassableForTesting(2,acrossX?16.5f+side:15.5f,
                                                     acrossX?16.5f:15.5f-side);
        };
        check(open(-1) && open(0) && open(1) && !open(-2) && !open(2),
              "A ram can use exactly the three deck lanes without opening adjacent water");
        const float tx=acrossX?16.5f:22.5f,ty=acrossX?9.5f:15.5f;
        check(game.pathReachesForTesting(2,tx,ty),"Plan a route across an intact span");
        for(int i=0;i<20 && !game.triggerFired(0);++i)game.update(.075f,{});
        check(game.triggerFired(0) && !open(0) && !game.pathReachesForTesting(2,tx,ty),
              "Removing the deck invalidates the cached river crossing");
        for (int owner : {0,2}) {
            auto orders=crossing;
            orders.triggers.clear();
            orders.triggerOrder.clear();
            orders.players[0].diplomacy[owner]=3;
            orders.players[1].human=true;
            orders.units.back().player=owner;
            if (acrossX) orders.units.front().x=12.5f;
            else orders.units.front().y=12.5f;
            swgb::Game march(assets);
            check(march.initScenario(orders,&error),error.c_str());
            march.setClassicHud(true);
            march.setKeyboardMouseControls(true);
            check(march.selectObjectForTesting(2) && march.lookAtObject(3),"Select the ram at the river");
            swgb::InputState click;
            check(march.objectScreenPosition(3,960,544,click.pointerX,click.pointerY),"Locate the deck");
            click.commandPressed=true;
            const auto goal=march.objectPosition(3);
            const float hp=march.objectHitPoints(3);
            march.update(.075f,click);
            check(!march.attackTargetForTesting(2),"Right-clicking the deck issues movement, not an attack");
            for (int i=0;i<140;++i) march.update(.075f,{});
            const auto pos=march.objectPosition(2);
            check(std::hypot(pos[0]-goal[0],pos[1]-goal[1])<1.f &&
                  !march.attackTargetForTesting(2) && march.objectHitPoints(3)==hp,
                  "Ram reaches the intact deck without acquiring it as an enemy");
        }
        crossing.units.back().unitId=acrossX?1028:1032;
        check(game.initScenario(crossing,&error),error.c_str());
        check(!open(0) && !game.pathReachesForTesting(2,tx,ty),
              "A broken span closes the route when loading another scenario");
    }
    {
        auto landing=scenario;
        landing.units.clear();
        landing.nextUnitId=1;
        auto add=[&](int owner,int master,float x,float y,int host=-1) {
            swgb::ScenarioUnit u;
            u.spawnId=landing.nextUnitId++;u.state=2;u.player=owner;u.unitId=master;
            u.x=x;u.y=y;u.garrisonedInId=host;landing.units.push_back(u);
            return u.spawnId;
        };
        add(1,452,16.5f,16.5f);
        const auto ship=add(0,839,2.5f,7.5f);
        const auto cargo=add(0,622,10.5f,15.5f,ship);
        const auto ally=add(2,622,1.5f,3.5f,ship);
        const auto outside=add(0,839,3.f,7.5f);
        const auto other=add(0,622,1.5f,3.5f,outside);
        swgb::ScenarioEffect handoff;
        handoff.type=18;handoff.fields.assign(23,-1);
        handoff.fields[7]=0;handoff.fields[8]=1;
        handoff.fields[16]=0;handoff.fields[17]=1;handoff.fields[18]=2;handoff.fields[19]=7;
        swgb::ScenarioTrigger give;give.enabled=true;
        landing.triggerOrder={0};
        for(bool named:{false,true}) {
            handoff.fields[6]=named?622:-1;
            give.effects={handoff};landing.triggers={give};
            check(game.initScenario(landing,&error),error.c_str());
            game.update(1.05f,{});
            check(game.triggerFired(0) && game.objectPlayer(ship)==(named?0:1) &&
                  game.objectPlayer(cargo)==1 && game.garrisonContainerForTesting(cargo)==int(ship),
                  "Area ownership selects embarked reinforcements by their transport tile");
            check(game.objectPlayer(outside)==0 && game.objectPlayer(other)==0 && game.objectPlayer(ally)==2,
                  "Ownership filters still exclude other owners and transports on the next tile");
        }
        std::puts("PASS: scenario area handoff of embarked reinforcements");
    }
    {
        // An army handoff can use a class filter followed by an owner-wide transfer.
        auto handoff=scenario;
        handoff.players[1].human=true;
        auto home=center;home.spawnId=1;
        auto base=center;base.spawnId=2;base.player=2;base.x=8;base.y=8;
        auto unit=base;unit.spawnId=3;unit.unitId=315;unit.x=12;
        auto other=unit;other.spawnId=4;other.unitId=305;other.y=12;
        handoff.units={home,base,unit,other};handoff.nextUnitId=5;
        swgb::ScenarioEffect transfer;
        transfer.type=18;transfer.fields.assign(23,-1);
        transfer.fields[7]=2;transfer.fields[8]=1;
        swgb::ScenarioTrigger give;give.enabled=true;
        handoff.triggerOrder={0};
        for(int mode=0;mode<5;++mode) {
            auto group=transfer;group.fields[20]=52;
            auto rest=transfer;
            if(mode==1)rest.fields[7]=-1;
            if(mode==2)rest.fields[8]=3;
            if(mode==3)rest.selectedUnitIds={4};
            if(mode==4)rest.fields[7]=3;
            give.effects={group,rest};give.effectOrder={0,1};
            handoff.triggers={give};
            check(game.initScenario(handoff,&error),error.c_str());
            for(int i=0;i<20 && !game.triggerFired(0);++i)game.update(.075f,{});
            check(game.triggerFired(0) && game.objectPlayer(1)==1 && game.objectPlayer(3)==1 &&
                  game.objectPlayer(2)==(mode==0?1:2) && game.objectPlayer(4)==(mode==0 || mode==3?1:2),
                  "Transfer the source roster only for a valid unfiltered ownership effect");
        }
        // A named captive retains a generic type filter in the mission file.
        // The prototype takes precedence even when that type does not match.
        handoff.units[2].unitId=1107;
        auto captive=transfer;
        captive.fields[6]=1107;
        captive.fields[21]=1;
        give.effects={captive};give.effectOrder={0};
        handoff.triggers={give};
        check(game.initScenario(handoff,&error),error.c_str());
        for(int i=0;i<20 && !game.triggerFired(0);++i)game.update(.075f,{});
        check(game.triggerFired(0) && game.objectPlayer(3)==1 && game.objectPlayer(4)==2 &&
              game.objectPlayer(2)==2,"Transfer only the named captive despite a stale type filter");
        std::puts("PASS: scenario ownership filters, whole roster and invalid player guards");
    }
    {
        swgb::Scenario construction;
        construction.map.width=construction.map.height=40;
        construction.map.tiles.resize(40*40);
        construction.playerSlotCount=1;
        construction.civilizations.fill(1);
        auto &player=construction.players[0];
        player.active=player.human=true;player.civilization=1;player.populationLimit=20;
        construction.nextUnitId=50;
        swgb::ScenarioUnit worker;
        worker.spawnId=11;worker.unitId=83;worker.player=1;worker.state=2;worker.x=19;worker.y=18;
        construction.units={worker};
        constexpr std::array<std::array<int,2>,5> trials{{{3,1},{4,0},{5,1},{20,0},{20,1}}};
        for (const auto &[type,amount] : trials) {
            swgb::ScenarioCondition condition;
            condition.type=type;condition.fields.assign(16,-1);
            condition.fields[0]=amount;
            condition.fields[4]=70;condition.fields[5]=1;
            condition.fields[9]=condition.fields[10]=0;
            condition.fields[11]=condition.fields[12]=39;
            swgb::ScenarioTrigger trigger;
            trigger.enabled=true;trigger.conditions={condition};
            construction.triggers.push_back(trigger);
        }
        check(game.initScenario(construction,&error),error.c_str());
        const auto shelter=game.spawnFoundationForTesting(1,70,1,18.5f,18.5f,{11});
        check(shelter && game.underConstructionObjectCount()==1,"Place a Shelter foundation with a builder");
        game.update(1.05f,{});
        check(game.triggerFired(1) && !game.triggerFired(0) && !game.triggerFired(2),
              "Ownership and area thresholds exclude a Shelter foundation");
        check(!game.triggerFired(3) && game.triggerFired(4),
              "A pending Shelter matches the one-foundation maximum");
        for (int tick=0;tick<800 && !game.triggerFired(2);++tick)game.update(.075f,{});
        check(game.underConstructionObjectCount()==0 && game.triggerFired(0) && game.triggerFired(2),
              "Ownership and area thresholds count the finished Shelter");
        check(game.triggerFired(3),"The zero-foundation maximum advances after construction completes");
    }
    {
        swgb::Scenario selectors;
        selectors.map.width=selectors.map.height=40;
        selectors.map.tiles.resize(40*40);
        selectors.playerSlotCount=1;
        selectors.civilizations.fill(1);
        auto &player=selectors.players[0];
        player.active=player.human=true;player.civilization=1;player.populationLimit=20;
        selectors.nextUnitId=50;
        swgb::ScenarioUnit nerf;
        nerf.spawnId=11;nerf.unitId=594;nerf.player=1;nerf.state=2;nerf.x=19;nerf.y=18;
        selectors.units={nerf};

        // An explicit Nerf overrides class and category, and class overrides category.
        const std::array<std::array<int,4>,5> trials{{
            {3,594,295,1}, {5,594,295,1}, {4,-1,1,1}, {3,-1,-1,3}, {3,-1,-1,4},
        }};
        for (const auto &[operation,prototype,group,category] : trials) {
            swgb::ScenarioCondition condition;
            condition.type=operation;condition.fields.assign(16,-1);
            condition.fields[0]=operation==4 ? 0 : 1;
            condition.fields[4]=prototype;condition.fields[5]=1;
            condition.fields[9]=condition.fields[10]=0;
            condition.fields[11]=condition.fields[12]=39;
            condition.fields[13]=group;condition.fields[14]=category;
            swgb::ScenarioTrigger trigger;
            trigger.enabled=true;trigger.conditions={condition};
            selectors.triggers.push_back(trigger);
        }
        check(game.initScenario(selectors,&error),error.c_str());
        game.update(1.05f,{});
        check(game.triggerFired(0) && game.triggerFired(1),
              "A Nerf counts by prototype despite different class and category filters");
        check(!game.triggerFired(2) && game.triggerFired(3) && !game.triggerFired(4),
              "Scenario counts select by class before falling back to the DAT combat level");
    }
    {
        swgb::Scenario powered;
        powered.map.width=powered.map.height=64;
        powered.map.tiles.resize(64*64);
        powered.playerSlotCount=2;
        powered.civilizations.fill(1);
        powered.nextUnitId=40;
        for (size_t owner=0;owner<2;++owner) {
            auto &player=powered.players[owner];
            player.active=player.human=true;player.civilization=1;player.populationLimit=20;
        }
        powered.players[0].diplomacy[2]=0;
        powered.players[1].diplomacy[1]=3;
        const auto addActor=[&](uint32_t id,int prototype,int owner,float x,float y,int host=-1) {
            swgb::ScenarioUnit actor;
            actor.spawnId=id;actor.unitId=prototype;actor.player=owner;actor.state=2;
            actor.x=x;actor.y=y;actor.garrisonedInId=host;
            powered.units.push_back(actor);
        };
        addActor(1,12,2,21.5f,24.5f);
        addActor(2,1302,1,22.5f,20.5f);
        addActor(3,1302,1,45.5f,45.5f);
        addActor(4,50,1,45.5f,49.5f);
        addActor(5,83,1,26.f,23.5f);
        addActor(6,109,1,25.5f,28.5f);
        addActor(7,83,1,10.5f,10.5f,6);
        const auto addCondition=[&](int operation,int prototype,int amount,std::array<int,4> area) {
            swgb::ScenarioCondition condition;
            condition.type=operation;condition.fields.assign(16,-1);
            condition.fields[0]=amount;condition.fields[4]=prototype;condition.fields[5]=1;
            std::copy(area.begin(),area.end(),condition.fields.begin()+9);
            swgb::ScenarioTrigger trigger;
            trigger.enabled=true;trigger.conditions={condition};
            powered.triggers.push_back(trigger);
        };
        addCondition(22,1302,1,{22,20,22,20});
        addCondition(22,1302,1,{45,45,45,45});
        addCondition(22,50,1,{45,49,45,49});
        addCondition(22,84,1,{18,24,18,24});
        addCondition(5,83,1,{25,28,25,28});
        addCondition(5,83,1,{25,23,25,23});
        addCondition(22,1302,0,{45,45,45,45});
        check(game.initScenario(powered,&error),error.c_str());
        const auto foundation=game.spawnFoundationForTesting(1,84,1,24.5f,45.5f,{});
        check(foundation,"Place a receiver foundation in the emitter field");
        game.update(1.05f,{});
        check(!game.triggerFired(0) && !game.triggerFired(1) && game.triggerFired(2) &&
              !game.triggerFired(3) && game.triggerFired(6),
              "Powered Objects in Area counts the self-powered Farm and honors zero and directional alliance");
        check(game.triggerFired(4) && !game.triggerFired(5),
              "Objects in Area uses the garrison host and excludes the next integer tile");
        game.setDiplomacyForTesting(2,1,0);
        game.setDiplomacyForTesting(1,2,3);
        game.update(1.05f,{});
        check(game.triggerFired(0) && !game.triggerFired(1) && !game.triggerFired(3),
              "An allied core powers eligible finished receivers within the rectangle");
        check(game.completeFoundationForTesting(foundation),"Finish the receiver through construction");
        for (int tick=0;tick<40 && !game.triggerFired(3);++tick)game.update(.075f,{});
        check(game.triggerFired(3),"The powered threshold sees the completed receiver");
    }
    {
        // A scripted gate must open a passage in an existing wall, including for non-local owners.
        swgb::Scenario scene;
        scene.map.width=scene.map.height=40;
        scene.map.tiles.resize(1600);
        scene.playerSlotCount=2;
        scene.civilizations.fill(1);
        for(int i=0;i<2;++i) {
            auto &p=scene.players[i];
            p.active=p.human=true;
            p.civilization=1;
        }
        swgb::ScenarioUnit part;
        part.player=2;part.state=2;part.unitId=117;part.x=20.5f;
        for(int y=15;y<25;++y) {
            part.spawnId=y;part.y=y+.5f;
            scene.units.push_back(part);
        }
        part.spawnId=30;part.unitId=424;part.x=16.5f;part.y=20.5f;
        scene.units.push_back(part);
        scene.nextUnitId=40;
        swgb::ScenarioEffect gate;
        gate.type=11;gate.fields.assign(23,-1);
        gate.fields[6]=88;gate.fields[7]=2;gate.fields[14]=20;gate.fields[15]=20;
        swgb::ScenarioTrigger open;
        open.enabled=true;open.effects={gate};
        scene.triggers={open};
        check(game.initScenario(scene,&error),error.c_str());
        check(!game.segmentClearForTesting(30,20.5f,23.5f,20.5f,16.5f),"Wall blocks the initial crossing");
        game.update(1.05f,{});
        check(game.objectCountForTesting(2,88)==1 && !game.objectActive(19) && !game.objectActive(20) &&
              game.objectActive(17) && game.objectActive(22),"Scripted gate replaces only walls at its site");
        check(game.segmentClearForTesting(30,20.5f,23.5f,20.5f,16.5f),"Scout can cross the scripted gate");
        scene.units[4].player=1; // Segment 19 belongs to another player.
        check(game.initScenario(scene,&error),error.c_str());
        game.update(1.05f,{});
        check(game.objectActive(19),"Scripted gates preserve another player's wall");
    }
    {
        swgb::Scenario scripted;
        scripted.map.width=scripted.map.height=40;
        scripted.map.tiles.resize(40*40);
        scripted.playerSlotCount=1;
        scripted.civilizations.fill(1);
        auto &player=scripted.players[0];
        player.active=player.human=true;player.civilization=1;player.populationLimit=20;
        scripted.nextUnitId=40;

        const auto place=[](int prototype,int x,int y) {
            swgb::ScenarioEffect effect;
            effect.type=25;effect.fields.assign(23,-1);
            effect.fields[6]=prototype;effect.fields[7]=1;
            effect.fields[14]=x;effect.fields[15]=y;
            return effect;
        };
        swgb::ScenarioTrigger placement;
        placement.enabled=true;
        placement.effects={place(276,12,14),place(276,12,14),place(109,20,20),place(83,30,30)};
        scripted.triggers.push_back(placement);
        constexpr std::array<std::array<int,3>,3> checks{{{20,276,0},{3,276,1},{3,109,1}}};
        for (const auto &[operation,prototype,amount] : checks) {
            swgb::ScenarioCondition condition;
            condition.type=operation;condition.fields.assign(16,-1);
            condition.fields[0]=amount;condition.fields[4]=prototype;condition.fields[5]=1;
            swgb::ScenarioTrigger trigger;
            trigger.enabled=true;trigger.conditions={condition};
            scripted.triggers.push_back(trigger);
        }
        check(game.initScenario(scripted,&error),error.c_str());
        const float carbon=game.resource(1,1);
        game.update(1.05f,{});
        check(game.objectCountForTesting(1,276)==1 && game.objectHitPoints(40)==1.f &&
              game.underConstructionObjectCount()==2 && !game.triggerFired(1) && !game.triggerFired(2),
              "Scripted Monument placement creates an unfinished foundation at an unobstructed site");
        check(game.objectCountForTesting(1,83)==1 && game.resource(1,1)==carbon,
              "Scripted placement creates a normal worker and charges no resources");
        check(game.objectHitPoints(41)==game.objectMaxHitPoints(41) && !game.triggerFired(3),
              "A scripted Command Center starts at full work while in foundation state");
        game.update(1.05f,{});
        check(game.triggerFired(3) && game.underConstructionObjectCount()==1 && !game.triggerFired(1),
              "The Command Center completes on its next owner visit while the Monument remains unfinished");
        check(game.damageObjectForTesting(40,10000),"Destroy scripted unfinished Monument");
        game.update(1.05f,{});
        check(game.triggerFired(1) && !game.triggerFired(2),
              "The scenario loss condition fires when the scripted foundation is destroyed");
    }
    {
        swgb::Scenario research;
        research.map.width=research.map.height=40;
        research.map.tiles.resize(40*40);
        research.playerSlotCount=1;
        research.civilizations.fill(1);
        auto &player=research.players[0];
        player.active=player.human=true;player.civilization=1;player.populationLimit=25;
        player.resources[0]=700;
        research.nextUnitId=40;
        const std::array<int,5> prototypes{109,68,319,87,109};
        for (size_t i=0;i<prototypes.size();++i) {
            swgb::ScenarioUnit building;
            building.spawnId=10+i;building.unitId=prototypes[i];building.player=1;building.state=2;
            building.x=7+7*i;building.y=19;
            research.units.push_back(building);
        }
        for (int type : {17,9}) {
            swgb::ScenarioCondition condition;
            condition.type=type;condition.fields.assign(16,-1);condition.fields[5]=condition.fields[6]=1;
            swgb::ScenarioTrigger trigger;
            trigger.enabled=true;trigger.conditions={condition};
            research.triggers.push_back(trigger);
        }
        swgb::Game researchGame(assets);
        check(researchGame.initScenario(research,&error),error.c_str());
        researchGame.setClassicHud(true);
        check(researchGame.selectObjectForTesting(10),"Select a Command Center to compare research states");
        const auto press=[&](int slot) {
            swgb::InputState click;
            click.screenW=800;click.screenH=600;
            click.pointerX=click.boxStartX=26+41*(slot%4);
            click.pointerY=click.boxStartY=453+41*(slot/4);
            click.pointerPressed=click.pointerHeld=true;researchGame.update(0,click);
            click.pointerPressed=click.pointerHeld=false;click.selectPressed=true;researchGame.update(0,click);
        };
        const int workerSlot=assets.dat().civs[1].units[83].buttonId-1;
        const int ageSlot=assets.dat().techs[1].buttonId-1;
        const int workerIcon=assets.dat().civs[1].units[83].iconId;
        const int ageIcon=assets.dat().techs[1].iconId;
        check(researchGame.classicHudIconForTesting(ageSlot)==ageIcon,
              "An idle Command Center offers Tech Level 2");
        press(workerSlot);
        researchGame.update(1.05f,{});
        const auto &creation=assets.localizedString(4310);
        const auto &workerName=assets.localizedString(19054);
        if (!creation.empty() && !workerName.empty())
            check(researchGame.statusMessageForTesting()==creation+" - "+workerName,
                  "Worker order feedback uses the installed creation label and unit name");
        check(researchGame.classicHudIconForTesting(ageSlot)!=ageIcon &&
              researchGame.classicHudIconForTesting(workerSlot)==workerIcon,
              "A busy Command Center keeps training buttons and hides research");
        check(researchGame.selectObjectForTesting(14) &&
              researchGame.classicHudIconForTesting(ageSlot)==ageIcon &&
              researchGame.selectObjectForTesting(10),
              "Training at one Command Center leaves the other free to research");
        const float trainingFood=researchGame.resource(1,0);
        press(ageSlot);
        check(researchGame.productionQueueSizeForTesting(10)==1 && researchGame.resource(1,0)==trainingFood,
              "Clicking the hidden Tech Level 2 slot leaves the worker order and bank alone");
        check(!researchGame.triggerFired(0) && !researchGame.triggerFired(1),
              "Training never activates a research condition");
        check(researchGame.cancelProductionForTesting(10) &&
              researchGame.classicHudIconForTesting(ageSlot)==ageIcon,
              "Research returns when the Command Center's queue empties");
        const float idleFood=researchGame.resource(1,0);
        press(ageSlot);
        researchGame.update(1.05f,{});
        check(researchGame.productionQueueSizeForTesting(10)==1 && researchGame.resource(1,0)==idleFood-500.f &&
              researchGame.triggerFired(0) && !researchGame.triggerFired(1),
              "The idle producer can start paid research and satisfy Researching Technology");
        const auto &researchLabel=assets.localizedString(4309);
        const auto &ageName=assets.localizedString(assets.dat().techs[1].languageDllName);
        if (!researchLabel.empty() && !ageName.empty())
            check(researchGame.statusMessageForTesting()==researchLabel+" - "+ageName,
                  "Research order feedback uses the installed research label and technology name");
        check(researchGame.classicHudIconForTesting(workerSlot)!=workerIcon,
              "Active research hides the worker button");
        press(workerSlot);
        check(researchGame.productionQueueSizeForTesting(10)==1,
              "Clicking the hidden worker slot leaves active research alone");
        researchGame.setClassicHud(false);
        swgb::InputState open;
        open.cycleAttackMode=true;
        researchGame.update(0,open);
        check(researchGame.actionMenuOpenForTesting(),"The alternate panel can still manage the active research order");
        researchGame.setClassicHud(true);
        for (int tick=0;tick<1500 && !researchGame.triggerFired(1);++tick)researchGame.update(.075f,{});
        check(researchGame.triggerFired(1) && researchGame.technologyResearched(1,1) &&
              researchGame.classicHudIconForTesting(workerSlot)==workerIcon,
              "Genuine completion satisfies Research Technology and restores training");

        check(researchGame.initScenario(research,&error),error.c_str());
        check(researchGame.selectObjectForTesting(10),"Select the Command Center for the internal queue control");
        press(workerSlot);
        check(researchGame.queueTechnologyForTesting(10,1),"Install an internal research action behind the worker");
        researchGame.update(1.05f,{});
        check(!researchGame.triggerFired(0) && !researchGame.triggerFired(1),
              "Internally queued research is neither active nor complete while waiting");

        // A different player's queue can finish even on a mission with no local economy.
        research.playerSlotCount=2;
        research.players[1]=research.players[0];
        research.units.back().player=2;
        check(researchGame.initScenario(research,&error),error.c_str());
        const auto initialStatus=researchGame.statusMessageForTesting();
        check(researchGame.queueTechnologyForTesting(14,1),"Queue another player's Tech Level 2");
        researchGame.update(.3f,{});
        check(researchGame.technologyResearched(2,1) && !researchGame.technologyResearched(1,1) &&
              researchGame.statusMessageForTesting()==initialStatus,
              "Another player's completed research leaves the local HUD alone");
        check(researchGame.queueTechnologyForTesting(10,1),"Queue local Tech Level 2");
        researchGame.update(.3f,{});
        auto notice=assets.localizedString(37157);
        if (notice.empty()) notice="-- %s: Research complete --";
        const auto marker=notice.find("%s");
        const auto &techName=assets.localizedString(assets.dat().techs[1].languageDllName);
        if (marker!=std::string::npos && !techName.empty()) {
            notice.replace(marker,2,techName);
            check(researchGame.statusMessageForTesting()==notice,
                  "Local research completion uses the installed language template");
        }
        check(researchGame.technologyResearched(1,1) && !researchGame.statusMessageForTesting().empty(),
              "Local research still announces a successful upgrade");
    }
    {
        swgb::Scenario combat;
        combat.map.width=combat.map.height=40;
        combat.map.tiles.resize(40*40);
        combat.playerSlotCount=2;
        combat.civilizations.fill(1);
        for (size_t owner=0;owner<2;++owner) {
            auto &p=combat.players[owner];p.active=p.human=true;p.civilization=1;
        }
        combat.nextUnitId=50;
        const auto add=[&](uint32_t id,int prototype,int owner,float x,float y) {
            swgb::ScenarioUnit actor;
            actor.spawnId=id;actor.unitId=prototype;actor.player=owner;actor.state=2;actor.x=x;actor.y=y;
            combat.units.push_back(actor);
        };
        add(10,83,1,16,16);
        add(11,83,2,20,16);
        add(12,83,0,20,20);
        add(13,83,1,16,20);
        add(14,109,2,28,28);
        add(15,83,2,20,23);
        swgb::ScenarioCondition kills;
        kills.type=8;kills.fields.assign(16,-1);kills.fields[0]=2;kills.fields[1]=20;kills.fields[5]=1;
        swgb::ScenarioTrigger victory;victory.enabled=true;victory.conditions={kills};
        combat.triggers={victory};
        check(game.initScenario(combat,&error),error.c_str());
        check(game.damageObjectForTesting(11,1,10) && game.resource(1,20)==0,
              "Nonlethal hits do not change the unit-kill resource");
        check(game.damageObjectForTesting(11,1000,10) && game.resource(1,20)==1,
              "A lethal hit on a hostile unit credits its damage owner");
        check(game.damageObjectForTesting(12,1000,10) && game.resource(1,20)==1,
              "A Gaia casualty does not credit the unit-kill resource");
        check(game.damageObjectForTesting(14,100000,10) && game.objectHitPoints(14)==0 && game.resource(1,20)==1,
              "Building destruction does not credit the unit-kill resource");
        check(game.damageObjectForTesting(15,1000) && game.resource(1,20)==1,
              "Unattributed damage does not credit a player");
        game.update(1.05f,{});
        check(!game.triggerFired(0),"The authored kill threshold has one qualifying casualty");
        check(game.damageObjectForTesting(13,1000,10) && game.resource(1,20)==2,
              "The damage owner receives credit for an owned unit regardless of diplomacy");
        game.update(1.05f,{});
        check(game.triggerFired(0),"The authored kill threshold fires after the second casualty");
    }
    {
        swgb::Scenario shelter;
        shelter.map.width=shelter.map.height=40;
        shelter.map.tiles.resize(40*40);
        shelter.playerSlotCount=1;
        shelter.civilizations.fill(1);
        auto &player=shelter.players[0];
        player.active=player.human=true;player.civilization=1;
        shelter.nextUnitId=50;
        swgb::ScenarioUnit center;
        center.spawnId=10;center.unitId=109;center.player=1;center.state=2;center.x=20;center.y=20;
        shelter.units={center};
        for (int i=0;i<2;++i) {
            auto worker=center;
            worker.spawnId=11+i;worker.unitId=83;worker.x=14+i;
            shelter.units.push_back(worker);
        }
        for (int i=0;i<4;++i) {
            swgb::ScenarioCondition filled;
            filled.type=18;filled.fields.assign(16,-1);
            filled.fields[0]=i==1 ? 2 : 0;filled.fields[2]=i==2 ? 99 : 10;
            swgb::ScenarioTrigger trigger;
            trigger.enabled=true;trigger.conditions={filled};
            if (i==3) {
                swgb::ScenarioCondition delay;
                delay.type=10;delay.fields.assign(16,-1);delay.fields[7]=30;
                trigger.conditions.push_back(delay);
            }
            shelter.triggers.push_back(trigger);
        }
        check(game.initScenario(shelter,&error),error.c_str());
        game.update(1.05f,{});
        check(!game.triggerFired(0) && !game.triggerFired(2),
              "A never-used or missing garrison does not satisfy a zero minimum");
        check(game.garrisonForTesting(11,10),"Shelter the first worker");
        for (int tick=0;tick<150 && !game.triggerFired(0);++tick)game.update(.075f,{});
        check(game.triggerFired(0) && !game.triggerFired(1),
              "A registered garrison satisfies only the reached minimum");
        check(game.garrisonForTesting(12,10),"Shelter the second worker");
        for (int tick=0;tick<150 && !game.triggerFired(1);++tick)game.update(.075f,{});
        check(game.triggerFired(1),"The scenario garrison trigger sees both occupants");
        check(game.ejectGarrisonedUnitForTesting(10,11) && game.ejectGarrisonedUnitForTesting(10,12),
              "Evacuate the same shelter");
        for (int tick=0;tick<31 && !game.triggerFired(3);++tick)game.update(1.05f,{});
        check(game.garrisonedCount(10)==0 && game.triggerFired(3),
              "An emptied garrison still satisfies a zero minimum");
    }
    {
        swgb::Scenario population;
        population.map.width=population.map.height=40;
        population.map.tiles.resize(40*40);
        population.playerSlotCount=2;
        population.civilizations.fill(1);
        for (size_t owner=0;owner<2;++owner) {
            auto &p=population.players[owner];p.active=p.human=true;p.civilization=1;p.populationLimit=20;
        }
        population.nextUnitId=50;
        swgb::ScenarioUnit center;
        center.spawnId=10;center.unitId=109;center.player=1;center.state=2;center.x=20;center.y=20;
        population.units={center};
        for (int i=0;i<3;++i) {
            auto worker=center;
            worker.spawnId=11+i;worker.unitId=83;worker.x=14+i;
            population.units.push_back(worker);
        }
        for (int owner : {1,2}) {
            swgb::ScenarioCondition filled;
            filled.type=8;filled.fields.assign(16,-1);
            filled.fields[0]=owner==1 ? 4 : 1;filled.fields[1]=11;filled.fields[5]=owner;
            swgb::ScenarioTrigger trigger;
            trigger.enabled=true;trigger.conditions={filled};
            population.triggers.push_back(trigger);
        }
        check(game.initScenario(population,&error),error.c_str());
        game.update(1.05f,{});
        check(game.resource(1,11)==3 && game.resource(2,11)==0 && !game.triggerFired(0),
              "The imported population resource counts workers before training");
        check(game.garrisonForTesting(11,10) && game.resource(1,11)==3,
              "Sheltering an active worker preserves its population");
        check(game.queueUnitForTesting(10,83), "Queue another worker at the existing Command Center");
        check(game.resource(1,11)==3, "Pending production does not change live population");
        for (int tick=0;tick<45 && !game.triggerFired(0);++tick)game.update(.075f,{});
        check(game.triggerFired(0) && game.resource(1,11)==4,
              "The population trigger fires on the completed fourth worker");
        check(game.transferObjectForTesting(12,2), "Transfer an active worker to the second owner");
        for (int tick=0;tick<45 && !game.triggerFired(1);++tick)game.update(.075f,{});
        check(game.triggerFired(1) && game.resource(1,11)==3 && game.resource(2,11)==1,
              "Ownership transfer changes each owner's live resource");
        check(game.damageObjectForTesting(12,1000), "Kill the transferred worker");
        game.update(.075f,{});
        check(game.resource(2,11)==0,"A dead worker releases its owner's population");
    }
    {
        swgb::Scenario combat=scenario;
        combat.players[0].diplomacy[2]=combat.players[1].diplomacy[1]=3;
        auto soldier=center;
        soldier.unitId=448;soldier.spawnId=70;soldier.x=5;soldier.y=5;
        auto peer=soldier;peer.spawnId=186;peer.x=6;
        auto victim=center;victim.spawnId=187;victim.player=2;victim.x=22;
        combat.units={soldier,peer,victim};combat.nextUnitId=188;
        auto adjustment=[](int type,int amount,std::vector<uint32_t> ids) {
            swgb::ScenarioEffect e;e.type=type;e.fields.resize(8,-1);
            e.fields[1]=amount;e.selectedUnitIds=std::move(ids);return e;
        };
        swgb::ScenarioTrigger initial,targeted;initial.enabled=targeted.enabled=true;
        initial.effects={adjustment(28,5,{70,70}),adjustment(28,-1,{186}),
                         adjustment(24,124,{187}),adjustment(24,-1,{187})};
        swgb::ScenarioCondition target;target.type=14;target.fields.resize(5,-1);
        target.fields[2]=70;target.fields[3]=186;target.fields[4]=83;
        targeted.conditions={target};
        auto invalid=targeted;invalid.conditions[0].fields[3]=99999;
        combat.triggers={initial,targeted,invalid};combat.triggerOrder={0,1,2};
        check(game.initScenario(combat,&error),error.c_str());
        const int base=game.unitAttackForTesting(70,3);
        const float hp=game.objectHitPoints(187);
        game.setAttackModeForTesting(70,3);
        game.issuePointMoveForTesting(70,5,12);
        for (int n=0;n<28 && !game.triggerFired(0);++n) game.update(.075f,{});
        check(game.triggerFired(0) && !game.triggerFired(1) &&
              game.unitAttackForTesting(70,3)==base+10 && game.unitAttackForTesting(186,3)==base &&
              game.objectHitPoints(187)==hp-123,
              "Scenario adjustments stack on each selected instance and a point order has no target");
        check(game.issueAttackForTesting(70,187),"Scenario soldier can attack the opposing Command Center");
        for (int n=0;n<28 && !game.triggerFired(1);++n) game.update(.075f,{});
        check(game.triggerFired(1) && !game.triggerFired(2),
              "Object Has Target reads the current action after both authored references resolve");

        auto builder=worker;
        builder.spawnId=188;builder.garrisonedInId=-1;builder.x=10;builder.y=10;
        combat.units.push_back(builder);
        combat.nextUnitId=189;
        auto rename=adjustment(26,-1,{70,188});
        rename.message="Outpost_A-1";
        auto localized=adjustment(26,-1,{187});
        localized.fields.resize(11,-1);localized.fields[10]=19054;
        localized.message="Unused literal";
        auto buildings=adjustment(27,115,{});
        buildings.fields[6]=109;buildings.fields[7]=2;
        initial.effects={rename,localized,adjustment(24,7,{70}),adjustment(27,10,{70,70}),
                         adjustment(27,-5,{70}),adjustment(28,5,{70}),adjustment(27,-1,{186}),buildings};
        combat.triggers={initial};combat.triggerOrder={0};
        check(game.initScenario(combat,&error),error.c_str());
        const float maximum=game.objectMaxHitPoints(70);
        const auto peerName=game.objectDisplayNameForTesting(186);
        const auto workerName=game.objectDisplayNameForTesting(188);
        for (int n=0;n<28 && !game.triggerFired(0);++n) game.update(.075f,{});
        check(game.triggerFired(0) && game.objectMaxHitPoints(70)==maximum+15 &&
              std::abs(game.objectHitPoints(70)-(maximum-7)*(maximum+15)/maximum)<.001f &&
              game.unitAttackForTesting(70,3)==base+5 && game.objectMaxHitPoints(186)==maximum &&
              !game.privateMasterForTesting(186) && game.objectHitPoints(187)==hp+115 &&
              game.objectMaxHitPoints(187)==hp+115,
              "Change Object HP preserves wounds across stacked adjustments and owner scans");
        check(game.objectDisplayNameForTesting(70)==rename.message && game.objectDisplayNameForTesting(186)==peerName &&
              game.objectDisplayNameForTesting(188)==workerName && !game.privateMasterForTesting(188) &&
              !assets.localizedString(19054).empty() && game.objectDisplayNameForTesting(187)==assets.localizedString(19054),
              "Scenario names follow the selected actor through stat changes and skip workers");
    }
    {
        swgb::Scenario dialogue=scenario;
        swgb::ScenarioEffect line;
        line.type=20;line.fields.resize(13,-1);line.fields[10]=52006;
        line.message="Authored fallback";line.sound="TU1_WNARN_L08";
        for (int id : {52006,-1}) {
            line.fields[10]=id;
            swgb::ScenarioTrigger show;show.enabled=true;show.effects={line};
            dialogue.triggers={show};dialogue.triggerOrder={0};
            check(game.initScenario(dialogue,&error),error.c_str());
            for(int i=0;i<20 && !game.triggerFired(0);++i)game.update(.075f,{});
            const auto &expected=id<0?line.message:assets.localizedString(id);
            check(!expected.empty() && game.currentInstruction()==expected,
                  "Scenario dialogue uses the installed language or the authored literal");
        }
    }
    {
        swgb::Scenario dialogue=scenario;
        const auto line=[](int channel,std::string text,int duration,std::string sound={}) {
            swgb::ScenarioEffect e;e.type=20;e.fields.resize(23,-1);
            e.fields[12]=duration;e.fields[22]=channel;e.message=std::move(text);e.sound=std::move(sound);
            return e;
        };
        swgb::ScenarioTrigger show,clear;show.enabled=clear.enabled=true;
        show.effects={line(-1,"<BLUE>Report",2),line(1,"2. Hold",0),line(2,"Guide",-1),
                      line(8,"Report",5),line(1,"Narration",1,"voice"),line(2,"Queued",0)};
        clear.conditions={timer};
        swgb::ScenarioEffect erase;erase.type=21;erase.fields.resize(23,-1);erase.fields[22]=1;
        clear.effects={erase};
        dialogue.triggers={show,clear};dialogue.triggerOrder={0,1};
        int plays=0,stops=0;
        game.setScenarioInstructionAudio([&](const std::string &name){++plays;return name=="voice"?8.f:0.f;},
                                         []{return true;},[&]{++stops;});
        check(game.initScenario(dialogue,&error),error.c_str());
        for(int i=0;i<20 && !game.triggerFired(0);++i)game.update(.075f,{});
        const auto &panels=game.scenarioInstructions();
        check(panels.text(0)=="Report" && panels.color(0)==21 && panels.text(1)=="Narration" &&
              panels.text(2)=="Guide" && plays==1,"Three authored instruction channels can remain visible during speech");
        check(panels.overlayTop(44,42)==209 && panels.overlayTop(104,28)==209,
              "Result and status overlays clear all three visible dialogue panels");
        struct ReviewRenderer : swgb::SoftRenderer {
            float y=-1.f;
            bool drawScenarioInstruction(const std::string &text,float,float top,uint8_t,uint8_t,uint8_t,bool) override {
                if(text=="Reviewed")y=top;
                return true;
            }
        } review;
        const std::string recalled="Reviewed";
        game.render(review,960,544,false,0,&recalled);
        check(std::abs(review.y*game.zoom()-209.f)<.01f,"Chat review clears three active dialogue panels");
        game.updatePaused(1.999f,{});
        check(panels.text(0)=="Report","Repeated instructions keep the original deadline and color");
        game.updatePaused(.002f,{});
        check(panels.text(0).empty() && panels.text(1)=="Narration" && panels.text(2)=="Guide",
              "Wall-clock expiration continues while paused and playing narration holds its panel");
        game.render(review,960,544,false,0,&recalled);
        check(std::abs(review.y*game.zoom()-30.f)<.01f,"Chat review returns to the first free row");
        check(panels.overlayTop(44,42)==44 && panels.overlayTop(44,60)==209,
              "A short result fits above narration after the first panel expires");
        for(int i=0;i<72 && !game.triggerFired(1);++i)game.update(.075f,{});
        check(game.triggerFired(1) && stops==1 && panels.text(1).empty() && panels.text(2)=="Queued",
              "Clearing one speaking panel stops its sound and releases the pending instruction");
        check(panels.overlayTop(104,28)==104,"Clearing a panel frees its status slot");
        for(bool cancel:{false,true}) {
            swgb::ScenarioInstructions queue;
            int starts=0,finished=0;
            queue.audio([&](const std::string &name){++starts;return name=="missing"?0.f:1.f;},
                        []{return false;},[&]{++finished;});
            queue.show(0,"First",1,"first");
            queue.show(0,"Caption",3,{});
            queue.show(1,"Unavailable",4,"missing");
            queue.show(2,"Next",2,"next");
            if(cancel)queue.clear(0);else queue.advance(1.);
            check(queue.text(0)=="Caption" && queue.text(1)=="Unavailable" && queue.text(2)=="Next" &&
                  queue.activeSound()=="next" && starts==3 && finished==1,
                  "Silent and missing queued clips release the next voice without extra stops");
            queue.advance(1.);
            check(queue.activeSound().empty() && finished==2 && queue.text(0)=="Caption",
                  "Only the next audible instruction owns the playback clock");
        }
        {
            swgb::ScenarioInstructions timed;
            double clock=3.02;
            int polls=0;
            timed.clock([&]{return clock;});
            timed.audio([](const std::string &){return 1.f;},[&]() -> std::optional<bool> {
                if(++polls==1)return std::nullopt;
                return false;
            },{});
            timed.advance(0);
            timed.show(1,"Caption",1,{});
            timed.show(0,"Voice",0,"clip");
            clock=4.019;timed.advance(0);
            check(!timed.text(1).empty() && polls==0,"Instruction deadlines never fire a millisecond early");
            clock=4.02;timed.advance(0);
            check(timed.text(1).empty() && polls==1 && timed.activeSound()=="clip",
                  "Exact deadline expires text and waits for a deferred replay poll");
            clock=4.021;timed.advance(0);
            check(polls==2 && timed.activeSound().empty(),"Deferred voice poll resumes on the next update");
        }
        swgb::ScenarioInstructions ending;
        ending.show(0,"Camp defeated",10,{});
        check(ending.overlayTop(44,42)==89,"Victory leaves the last campaign instruction readable");
        game.setSoundPlayer({});
    }
    {
        swgb::Scenario goals=scenario;
        goals.triggers.clear();goals.triggerOrder.clear();
        for(int order : {2,1,1,-1,999999,0}) {
            swgb::ScenarioTrigger t;t.objective=true;t.objectiveOrder=order;
            t.description=std::to_string(goals.triggers.size());
            t.completed=goals.triggers.empty();t.enabled=!t.completed && order!=0;
            goals.triggers.push_back(t);
        }
        check(game.initScenario(goals,&error),error.c_str());
        const std::vector<std::pair<std::string,bool>> expected={{"1",false},{"2",false},{"0",true}};
        check(game.missionObjectives()==expected,"Active and completed objectives use the original display order and bounds");
        int alerts=0;
        game.setInterfaceSoundPlayer([&](int id){ if(id==50364) ++alerts; });
        check(!game.objectivesChanged(),"A mission without a stored update starts with no objective notice");
        game.update(1.05f,{});
        check(game.objectivesChanged() && alerts==1,"Multiple objective completions produce one unread sound");
        game.acknowledgeObjectives();
        game.update(1.05f,{});
        check(!game.objectivesChanged() && alerts==1,"Reading objectives clears the notice until another change");
        goals.objectiveState=1;
        goals.triggers[1].conditions={destroyed};
        goals.triggers[2].conditions={timer};
        check(game.initScenario(goals,&error) && game.objectivesChanged() && alerts==1,
              "The saved unread flag is restored silently");
        struct NoticeRenderer : swgb::SoftRenderer {
            int shade=-1;
            bool drawScenarioInstruction(const std::string &,float,float,uint8_t,uint8_t green,
                                         uint8_t,bool centered) override {
                if(centered)shade=green;
                return true;
            }
        } hud;
        game.setClassicHud(true);
        const auto notice=[&] {
            hud.shade=-1;
            game.render(hud,960,544);
            return hud.shade;
        };
        check(notice()==-1,"A stored objective notice waits for the first UI second");
        // Loading replays updates without drawing the intervening HUD frames.
        game.updatePaused(2.25f,{});
        check(notice()==100 && notice()==100,"A skipped bright phase leaves the objective notice dim");
        game.updatePaused(.75f,{});
        check(notice()==255,"Objective text brightens on the next paused UI second");
        game.acknowledgeObjectives();
        check(notice()==-1,"Reading objectives hides both phases of the notice");
        swgb::ScenarioCondition missing;missing.type=14;missing.fields.resize(4,-1);missing.fields[2]=999;
        goals.objectiveState=0;goals.triggers={goals.triggers[1]};
        goals.triggers[0].conditions={missing};
        check(game.initScenario(goals,&error) && game.missionObjectives().size()==1,error.c_str());
        game.updatePaused(1.25f,{});
        game.update(1.05f,{});
        check(!game.triggerEnabled(0) && game.missionObjectives().empty() && game.objectivesChanged() && alerts==2,
              "Invalidating an objective removes the row and rings once");
        check(notice()==255,"A late objective starts bright when the trigger fires");
        game.setClassicHud(false);
        game.setInterfaceSoundPlayer({});
    }
    {
        swgb::Scenario opening=scenario;
        opening.cameraX=3;opening.cameraY=8;
        opening.mapCameraX=center.x;opening.mapCameraY=center.y;
        check(game.initScenario(opening,&error),error.c_str());
        float sx,sy;
        check(game.objectScreenPosition(2,800,600,sx,sy) &&
              std::abs(sx-400)<1 && std::abs(sy-300)<1,
              "Mission opens on the authored map camera when the player-data view is elsewhere");
    }
    swgb::Scenario advanced=scenario;
    advanced.version="1.21";
    advanced.players[0].startingAge=2;
    advanced.players[0].resources[0]=123;
    advanced.players[1].startingAge=0;
    advanced.players[0].disabledTechnologies={61};
    advanced.players[0].disabledUnits={83};
    check(game.initScenario(advanced,&error),error.c_str());
    check(game.technologyResearched(1,1) && game.technologyResearched(1,2) &&
          !game.technologyResearched(1,3) && !game.technologyResearched(2,1) &&
          !game.technologyResearched(1,61) && !game.unitAvailableForTesting(1,83) &&
          game.resource(1,0)==123 && game.tileVisibilityForTesting(0,0)==0,
          "Authored players receive their selected starting ages before play and distant terrain starts unexplored");
    advanced.players[0].disabledTechnologies={-1};
    advanced.players[0].startingAge=1;
    advanced.players[1].disabledTechnologies={-1};
    check(game.initScenario(advanced,&error),error.c_str());
    check(game.technologyResearched(1,1) && !game.technologyResearched(1,0) &&
          !game.technologyResearched(1,486) && !game.technologyResearched(2,0) &&
          !game.technologyResearched(2,1) && !game.technologyResearched(2,486),
          "A wildcard restricts automatic and building research while the explicit starting age still completes");
    check(game.initScenario(scenario,&error),error.c_str());
    check(game.objectRegisteredForTesting(2)&&game.objectUnitId(2)==109&&game.objectRegisteredForTesting(1),
          "Imported ID0 gets an addressable unused ID without changing nonzero IDs");
    check(game.garrisonContainerForTesting(1)==2,"Garrison reference to original ID0 follows the remap");
    check(scenario.units[0].spawnId==0&&scenario.units[1].garrisonedInId==0&&scenario.triggers[0].effects[0].selectedUnitIds[0]==0&&scenario.triggers[1].conditions[0].fields[3]==0,
          "Import normalization leaves source scenario untouched");
    game.update(1.01f,{});
    check(!game.objectActive(2) && game.objectRegisteredForTesting(2) && game.matchResult()<0,
          "Removed center waits for owner-list retirement before Destroy Object fires");
    for (int i=0;i<30 && game.matchResult()<0;++i) game.update(.05f,{});
    check(!game.objectRegisteredForTesting(1), "Removing a garrisoned building retires its passenger");
    const auto enter=assets.localizedString(19503).empty()?std::string("Enter"):assets.localizedString(19503);
    const auto ok=assets.localizedString(4001).empty()?std::string("OK"):assets.localizedString(4001);
    const auto confirm="  ["+enter+"] "+ok;
    check(game.currentInstruction()==assets.localizedString(9004)+confirm,
          "Imported scenario immediately shows the localized match result");
    check(!game.objectActive(2)&&game.matchResult()==1,
          "Selected-object effect and destroyed-object condition both address remapped ID0");
    game.update(1.f,{});
    check(game.matchResult()==1,"Later scenario triggers cannot reverse a finished match");
    check(game.spawnObjectForTesting(1,83,1,5,5)==3,"Future object IDs cannot collide with the imported replacement");
    check(game.initScenario(scenario,&error),error.c_str());
    game.resignMatch();
    check(game.matchResult()==0 && game.currentInstruction()==assets.localizedString(9005)+confirm,
          "Resignation retains the localized result without promising a return to the main menu");
    {
        swgb::Scenario orders=scenario;
        auto atAt=center;
        atAt.unitId=1276;atAt.spawnId=18168;atAt.player=2;
        worker.spawnId=1;worker.garrisonedInId=-1;worker.x=8;worker.y=8;
        orders.units={atAt,worker};orders.nextUnitId=18169;
        swgb::ScenarioEffect freeze,stop,move;
        // The ATAT ready - 2 trigger in xcam3_scn4 explicitly selects 18168 across owners.
        freeze.type=22;freeze.selectedUnitIds={18168};freeze.fields.resize(8,-1);freeze.fields[7]=1;
        stop.type=29;stop.selectedUnitIds={1};
        move.type=12;move.selectedUnitIds={18168};move.fields.resize(16,-1);
        move.fields[14]=22;move.fields[15]=16;
        swgb::ScenarioTrigger halt,resume;
        halt.enabled=resume.enabled=true;halt.effects={freeze,stop};
        resume.conditions={timer};resume.effects={move};
        orders.triggers={halt,resume};orders.triggerOrder={0,1};
        check(game.initScenario(orders,&error),error.c_str());
        for (auto id : {18168u,1u}) {
            game.setAttackModeForTesting(id,1);
            game.issuePointMoveForTesting(id,27,6);
        }
        for (int i=0;i<24 && !game.triggerFired(0);++i) game.update(.075f,{});
        check(game.triggerFired(0) && game.attackModeForTesting(18168)==2 &&
              game.attackModeForTesting(1)==1 && game.pointMovementStatusForTesting(18168)<0 &&
              game.pointMovementStatusForTesting(1)<0,
              "Freeze cancels the selected AT-AT's order and sets Stand Ground; Stop preserves the worker's stance");
        const auto halted=game.objectPosition(18168);
        for (int i=0;i<4;++i) game.update(.075f,{});
        check(game.objectPosition(18168)==halted,"The frozen AT-AT holds its position");
        for (int i=0;i<80 && game.objectPosition(18168)==halted;++i) game.update(.075f,{});
        check(game.triggerFired(1) && game.objectPosition(18168)!=halted &&
              game.attackModeForTesting(18168)==2,"Task Object moves the AT-AT again in Stand Ground");
    }
    swgb::Scenario sparse=scenario;
    sparse.units[1].spawnId=5;sparse.nextUnitId=6;
    sparse.triggers[0].effects[0].selectedUnitIds.push_back(1);
    sparse.triggers[0].effects[0].fields.resize(6,-1);sparse.triggers[0].effects[0].fields[5]=2;
    sparse.triggers[1].conditions[0].fields[3]=3;
    check(game.initScenario(sparse,&error)&&game.objectUnitId(4)==109&&game.garrisonContainerForTesting(5)==4,
          "A sparse scenario reuses an unreferenced editor ID for object zero");
    check(game.spawnObjectForTesting(1,83,1,5,5)==6,"A deleted-ID gap preserves the original first runtime ID");
    game.update(1.01f,{});
    for (int i=0;i<30 && game.matchResult()<0;++i) game.update(.05f,{});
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
    swgb::Scenario drop = cliffs;
    drop.units.clear();
    auto addPassengerOrHost = [&](int id, int prototype, float x, float y, int host = -1) {
        swgb::ScenarioUnit u;
        u.spawnId = id; u.unitId = prototype; u.player = 2; u.state = 2;
        u.x = x; u.y = y; u.garrisonedInId = host;
        drop.units.push_back(u);
    };
    addPassengerOrHost(10, 109, 16, 16);
    addPassengerOrHost(11, 83, 16, 16, 10);
    addPassengerOrHost(12, 83, 16, 16, 10);
    addPassengerOrHost(20, 1036, 8, 8);
    addPassengerOrHost(21, 83, 8, 8, 20);
    swgb::ScenarioEffect unload;
    unload.type = 17;
    unload.selectedUnitIds = {10, 20};
    unload.fields.assign(16, -1);
    unload.fields[7] = 2;
    unload.fields[14] = 12; unload.fields[15] = 23;
    swgb::ScenarioTrigger order;
    order.enabled = true; order.effects = {unload};
    drop.triggers = {order};
    check(game.initScenario(drop, &error), error.c_str());
    check(game.ejectGarrisonedUnitForTesting(10, 12) && game.ejectGarrisonedUnitForTesting(10, 11),
          "Both control passengers have an exit");
    const auto firstExit = game.objectPosition(12), secondExit = game.objectPosition(11);
    check(firstExit != secondExit, "The first passenger occupies the preferred building exit");
    check(game.initScenario(drop, &error), error.c_str());
    game.update(1.01f, {});
    check(!game.garrisonedCount(10) && game.objectPosition(11) == secondExit &&
          game.objectPosition(12) == firstExit, "Buildings eject the roster backwards on the trigger visit");
    check(game.garrisonedCount(20) == 1 && !game.unloadActiveForTesting(20),
          "A campaign transport keeps its passenger while tactical command 721 awaits dispatch");
    game.update(0, {}); // Flush the trigger-staged tactical order after the owners.
    game.update(0, {});
    check(game.unloadActiveForTesting(20), "Dispatch starts the campaign transport's unload order");
    for (int i = 0; i < 900 && game.garrisonedCount(20); ++i) game.update(.1f, {});
    const auto landing = game.objectPosition(20);
    check(!game.garrisonedCount(20) && game.objectActive(21) &&
          std::hypot(landing[0]-23, landing[1]-20) < 1.f,
          "The transport travels to the authored coordinates and releases its passenger");
    drop.triggers[0].effects[0].fields[14] = 0;
    check(game.initScenario(drop, &error), error.c_str());
    game.update(1.01f, {}); game.update(0, {}); game.update(0, {});
    check(game.unloadActiveForTesting(20), "Original X zero is a valid unload destination on the map edge");
    for (int type : {14,15}) {
        drop.units.clear();
        addPassengerOrHost(10,109,16,16);
        addPassengerOrHost(11,83,16,16,10);
        addPassengerOrHost(20,833,8,8);
        addPassengerOrHost(21,1328,20,20);
        addPassengerOrHost(22,826,24,24);
        drop.triggers[0].effects[0] = {};
        auto &death = drop.triggers[0].effects[0];
        death.type=type;
        death.selectedUnitIds={10,20,21,22};
        check(game.initScenario(drop,&error),error.c_str());
        const float livestockHealth=game.objectHitPoints(20);
        check(game.objectResourceAmount(20)>0.f,"Livestock control has food");
        game.update(1.01f,{});
        for (int i=0;i<8;++i) game.update(.05f,{});
        const auto stats=game.combatStats();
        check(!stats.unitsKilled && !stats.attacksLanded,"Scripted deaths do not credit combat");
        check(game.objectActive(22) && game.objectPlayer(22)==0 && game.objectHitPoints(22)==1.f,
              "Both effects return the capture flag to Gaia with one HP");
        if (type==14) {
            check(game.objectActive(11) && game.garrisonContainerForTesting(11)<0,
                  "Kill Object evacuates the command center on its owner's turn");
            check(game.objectHitPoints(20)==livestockHealth && game.objectActive(21),
                  "The creatable kill callback preserves stocked livestock and holocrons");
            check(stats.activeRemains>0,"A killed command center leaves remains");
        } else {
            check(!game.objectRegisteredForTesting(10) && !game.objectRegisteredForTesting(11) &&
                  !game.objectRegisteredForTesting(20) && !game.objectRegisteredForTesting(21),
                  "Remove Object retires livestock, holocrons and the center with its crew");
            check(!stats.activeRemains,"Removing the same objects bypasses corpses");
        }
    }
    for (int type : {14,15}) {
        drop.units.clear();
        addPassengerOrHost(10,1239,17,17);
        addPassengerOrHost(11,70,17,18.25f);
        drop.units.back().player=1;
        drop.triggers[0].effects[0].type=type;
        drop.triggers[0].effects[0].selectedUnitIds={10};
        check(game.initScenario(drop,&error),error.c_str());
        game.setDiplomacyForTesting(2,1,3);
        game.setDiplomacyForTesting(1,2,3);
        const float before=game.objectHitPoints(11);
        game.update(1.01f,{});
        game.update(.05f,{});
        check((game.objectHitPoints(11)<before)==(type==14),
              "Only Kill Object lets the explosive droid run its death blast");
    }
    // A zero-quantity bridge objective waits until the last matching object is gone.
    swgb::Scenario counted=cliffs;
    counted.units={center};
    counted.units[0].spawnId=7;
    counted.triggers.clear();
    auto addCount=[&](int type,int quantity,int x1,int x2) {
        swgb::ScenarioCondition c;
        c.type=type;c.fields.assign(16,-1);c.fields[0]=quantity;c.fields[4]=109;c.fields[5]=1;
        c.fields[9]=x1;c.fields[10]=0;c.fields[11]=x2;c.fields[12]=31;
        swgb::ScenarioTrigger trigger;trigger.enabled=true;trigger.conditions={c};
        counted.triggers.push_back(trigger);
    };
    addCount(3,0,0,31);addCount(5,0,13,18);addCount(5,0,20,25);
    addCount(5,1,13,18);addCount(5,2,13,18);addCount(5,-1,20,25);
    check(game.initScenario(counted,&error),error.c_str());
    game.update(1.01f,{});
    check(!game.triggerFired(0) && !game.triggerFired(1) && game.triggerFired(2) &&
          game.triggerFired(3) && !game.triggerFired(4) && !game.triggerFired(5),
          "Own Objects and Objects in Area match zero only for an empty selection");
    std::puts("PASS: scenario ID0 registration, garrison and trigger references, source immutability, scripted unloading, killing and removal");
}
