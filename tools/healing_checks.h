// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

static void movingPatientHealingChecks(swgb::Assets &assets) {
    using namespace swgb;
    constexpr int medics[]{939,941,945,943,167,947,996,1005};
    constexpr int patients[]{448,452,460,454,724,462,1556,724};
    constexpr int troopers[]{448,452,460,454,315,462,1556,1560};
    constexpr int transports[]{1036,1040,1046,1042,1038,1044,1521,1522};
    enum class Situation { Moving, Boarding, LeavingTreatment };
    for (int civilization=1;civilization<=8;++civilization) {
        for (const bool computer : {false,true})
        for (const auto situation : {Situation::Moving,Situation::Boarding,Situation::LeavingTreatment}) {
            const int defender=computer ? 2 : 1;
            const int attacker=3-defender;
            Scenario field;
            field.map.width=field.map.height=40;
            field.map.tiles.resize(1600);
            field.playerSlotCount=field.enabledPlayerCount=2;
            field.nextUnitId=100;
            for (int player=1;player<=2;++player) {
                auto &owner=field.players[player-1];
                owner.active=true;
                owner.human=!computer || player==attacker;
                field.civilizations[player-1]=owner.civilization=civilization;
                owner.diplomacy.fill(3);
                owner.diplomacy[player]=0;
            }
            Game game(assets);
            std::string error;
            check(game.initScenario(field,&error),error.c_str());
            const float contact=situation==Situation::LeavingTreatment ? 20.55f : 23.f;
            const auto medic=game.spawnObjectForTesting(civilization,medics[civilization-1],defender,20,contact);
            const auto patient=game.spawnObjectForTesting(civilization,patients[civilization-1],defender,20,20);
            const auto trooper=game.spawnObjectForTesting(civilization,troopers[civilization-1],attacker,20,18);
            game.setAttackModeForTesting(patient,3);
            game.setAttackModeForTesting(trooper,3);
            const auto advance=[&] {game.update(.075f,{});};
            check(game.issueAttackForTesting(trooper,patient),"An enemy trooper fires on the patient");
            const auto health=game.objectHitPoints(patient);
            for (int tick=0;tick<55 && game.objectHitPoints(patient)==health;++tick) advance();
            check(game.objectHitPoints(patient)<health && game.projectilesLaunchedForTesting()==1,
                  "A real projectile wounds the soldier before treatment");
            check(game.stopUnitForTesting(trooper) && game.issueHealForTesting(medic,patient),
                  "The medic takes an ordinary Heal order after the first shot");
            const auto wounded=game.objectHitPoints(patient);
            if (situation==Situation::LeavingTreatment) {
                for (int tick=0;tick<16 && game.objectHitPoints(patient)==wounded;++tick) advance();
                check(game.objectHitPoints(patient)>wounded && game.issuePointMoveForTesting(patient,26,20),
                      "The exposed patient walks away from active treatment");
                const auto position=game.objectPosition(medic);
                for (int tick=0;tick<70 && game.objectTaskReferencesForTesting(patient);++tick) advance();
                check(game.objectTaskReferencesForTesting(patient)==0 && game.objectPosition(medic)==position &&
                      game.objectHitPoints(patient)<health,
                      "An active heal releases its out-of-range exposed patient before any new treatment");
                continue;
            }

            for (int tick=0;tick<10 && game.objectPosition(medic)[1]>22.85f;++tick) advance();
            if (situation==Situation::Boarding) {
                const auto transport=game.spawnObjectForTesting(civilization,transports[civilization-1],defender,20.3f,20);
                check(game.garrisonForTesting(patient,transport),"The patient boards during the medic's approach");
                for (int tick=0;tick<100 && game.objectHitPoints(patient)==wounded;++tick) advance();
                check(game.garrisonContainerForTesting(patient)==int(transport) &&
                      game.objectHitPoints(patient)>wounded && game.objectPosition(medic)[1]<22.f,
                      "Boarding preserves the approach and treatment begins aboard the transport");
                continue;
            }

            const auto origin=game.objectPosition(medic);
            check(origin[1]<23 && game.issuePointMoveForTesting(patient,26,20),
                  "The patient starts a perpendicular Move during the medic's approach");
            for (int tick=0;tick<70 && game.objectPosition(patient)[0]<21.f;++tick) advance();
            check(game.objectPosition(patient)[0]>=21.f && game.objectTaskReferencesForTesting(patient)>0 &&
                  game.objectPosition(medic)[0]>origin[0]+.03f,
                  "The medic turns toward the moving patient before reaching the first approach point");
        }
    }
}

static void healingRangeChecks(swgb::Assets &assets) {
    swgb::Scenario scene;
    scene.map.width=scene.map.height=40;
    scene.map.tiles.resize(40*40);
    scene.players[0].active=scene.players[0].human=true;
    scene.players[0].civilization=scene.civilizations[0]=1;
    scene.nextUnitId=1;
    swgb::Game game(assets);std::string error;
    check(game.initScenario(scene,&error),error.c_str());

    const auto logray=game.spawnObjectForTesting(1,1256,1,6.5f,6.5f);
    const auto distant=game.spawnObjectForTesting(1,307,1,7.7f,6.5f);
    check(logray && distant && game.damageObjectForTesting(distant,20),"Logray healing fixture");
    const float wounded=game.objectHitPoints(distant);
    const auto lograyStart=game.objectPosition(logray);
    check(game.issueHealForTesting(logray,distant),"Order Logray to heal the wounded infantry");
    for (int tick=0;tick<5;++tick) game.update(.1f,{});
    check(game.objectHitPoints(distant)>wounded && game.objectPosition(logray)==lograyStart,
          "Logray starts healing in the owner's range despite having no weapon range");

    const auto medic=game.spawnObjectForTesting(1,939,1,20.5f,20.5f);
    const auto patient=game.spawnObjectForTesting(1,307,1,21.3f,20.5f);
    check(medic && patient && game.damageObjectForTesting(patient,20) &&
          game.issueHealForTesting(medic,patient),"Moving-patient healing fixture");
    game.update(.1f,{});
    float hp=game.objectHitPoints(patient);
    const auto medicStart=game.objectPosition(medic);
    check(game.moveObjectForTesting(patient,21.6f,21.6f),"Move patient diagonally within the two-footprint range");
    game.update(.1f,{});
    check(game.objectHitPoints(patient)>hp && game.objectPosition(medic)==medicStart,
          "Healing continues when the patient moves inside the two-footprint range");
    hp=game.objectHitPoints(patient);
    check(game.moveObjectForTesting(patient,24.5f,20.5f),"Move the patient outside the healing range");
    game.update(.1f,{});
    check(game.objectHitPoints(patient)==hp && game.objectTaskReferencesForTesting(patient)==0,
          "The existing Heal order ends when the exposed patient moves out of range");
    for (int tick=0;tick<100 && game.objectHitPoints(patient)==hp;++tick) game.update(.1f,{});
    check(game.objectHitPoints(patient)>hp && game.objectPosition(medic)!=medicStart,
          "The idle medic finds the wounded patient and approaches to treat it again");
}

static void boardedPatientHealingChecks(swgb::Assets &assets) {
    constexpr int medics[]{939,941,945,943,167,947,996,1005};
    constexpr int infantry[]{448,452,460,454,724,462,1556,724};
    constexpr int transports[]{1036,1040,1046,1042,1038,1044,1521,1522};
    for (int i=0;i<8;++i) {
        const int civ=i+1;
        swgb::Scenario scene;
        scene.map.width=scene.map.height=40;
        scene.map.tiles.resize(1600);
        scene.players[0].active=scene.players[0].human=true;
        scene.players[0].civilization=scene.civilizations[0]=civ;
        scene.nextUnitId=1;
        swgb::Game game(assets);
        std::string error;
        check(game.initScenario(scene,&error),error.c_str());
        const auto medic=game.spawnObjectForTesting(civ,medics[i],1,20.f,20.f);
        const auto patient=game.spawnObjectForTesting(civ,infantry[i],1,20.3f,20.f);
        const auto transport=game.spawnObjectForTesting(civ,transports[i],1,20.7f,20.f);
        check(game.damageObjectForTesting(patient,10),"Wound the biological infantry before treatment");
        game.setClassicHud(true);game.setKeyboardMouseControls(true);
        check(game.selectObjectForTesting(medic) && game.lookAtObject(patient),"Select the field medic and locate its wounded patient");
        swgb::InputState click;
        check(game.objectScreenPosition(patient,960,544,click.pointerX,click.pointerY),"Locate the patient for a normal Heal order");
        click.commandPressed=true;
        const float initial=game.objectHitPoints(patient);
        game.update(.125f,click);
        for (int tick=0;tick<30 && game.objectHitPoints(patient)==initial;++tick) game.update(.125f,{});
        check(game.objectHitPoints(patient)>initial && game.objectTaskReferencesForTesting(patient)==1,
              "The normal command begins treatment and keeps a patient reference");
        check(game.garrisonForTesting(patient,transport),"Order the patient to board the nearby air transport");
        for (int tick=0;tick<60 && game.garrisonContainerForTesting(patient)<0;++tick) game.update(.125f,{});
        check(game.garrisonContainerForTesting(patient)==int(transport),"The patient completes the boarding order");
        const float boarded=game.objectHitPoints(patient);
        game.update(.125f,{});
        check(game.objectHitPoints(patient)>boarded && game.objectTaskReferencesForTesting(patient)==1,
              "The medic keeps its existing treatment after the wounded patient boards");
        const auto secondMedic=game.spawnObjectForTesting(civ,medics[i],1,18.f,20.f);
        check(!game.issueHealForTesting(secondMedic,patient) && game.objectTaskReferencesForTesting(patient)==1,
              "A second medic cannot start a new Heal order on the contained patient");
        const auto medicPosition=game.objectPosition(medic);
        check(game.issuePointMoveForTesting(transport,23.f,20.f),"Fly the boarded patient outside Heal range");
        for (int tick=0;tick<80 && game.objectPosition(patient)[0]<22.9f;++tick) game.update(.125f,{});
        check(game.objectPosition(patient)[0]>=22.9f,"The patient travels with the transport");
        const float displaced=game.objectHitPoints(patient);
        for (int tick=0;tick<10;++tick) game.update(.125f,{});
        check(game.objectPosition(medic)==medicPosition && game.objectHitPoints(patient)==displaced &&
              game.objectTaskReferencesForTesting(patient)==1,
              "The medic keeps its assignment and stays put while the passenger is outside reach");
        check(game.damageObjectForTesting(transport,game.objectHitPoints(transport)+1),"Destroy the patient's transport");
        for (int tick=0;tick<8 && (game.objectActive(patient) || game.objectTaskReferencesForTesting(patient));++tick)
            game.update(.125f,{});
        check(!game.objectActive(patient) && game.objectTaskReferencesForTesting(patient)==0,
              "The medic releases its assignment after the patient's death");
    }
    std::puts("PASS: existing Heal orders persist through boarding and release on patient death across eight civilizations");
}

static void healingAssignmentChecks(swgb::Assets &assets) {
    swgb::Scenario scene;
    scene.map.width=scene.map.height=40;
    scene.map.tiles.resize(40*40);
    scene.players[0].active=scene.players[0].human=true;
    scene.players[0].civilization=scene.civilizations[0]=1;
    scene.nextUnitId=1;
    swgb::Game game(assets);std::string error;
    check(game.initScenario(scene,&error),error.c_str());

    const auto medic=game.spawnObjectForTesting(1,939,1,10.5f,10.f);
    const auto idleMedic=game.spawnObjectForTesting(1,939,1,10.5f,11.f);
    const auto first=game.spawnObjectForTesting(1,307,1,11.f,10.6f);
    const auto second=game.spawnObjectForTesting(1,307,1,10.5f,12.25f);
    check(medic && idleMedic && first && second && game.damageObjectForTesting(first,24) &&
          game.damageObjectForTesting(second,24),"Two patients wounded near two medics");
    const auto healingGains=[&](float firstExpected, float secondExpected) {
        const float firstHp=game.objectHitPoints(first),secondHp=game.objectHitPoints(second);
        for (int tick=0;tick<10;++tick) game.update(.1f,{});
        return std::abs(game.objectHitPoints(first)-firstHp-firstExpected)<.02f &&
               std::abs(game.objectHitPoints(second)-secondHp-secondExpected)<.02f;
    };
    check(game.issueHealForTesting(medic,first),"Assign the first medic explicitly");
    for (int tick=0;tick<45 && !game.objectTaskReferencesForTesting(second);++tick) game.update(.1f,{});
    check(healingGains(2.f,2.f),
          "An idle medic skips the closer patient already assigned a medic and treats the other casualty");
    check(game.issueHealForTesting(idleMedic,first) && game.issueHealForTesting(idleMedic,first) &&
          healingGains(6.f,0.f),"Two explicitly assigned medics heal 3 HP per second each after a repeated order");
    check(game.moveObjectForTesting(idleMedic,17.f,11.f) && healingGains(3.f,0.f),
          "The medic still approaching a patient counts toward the healing rate");
    check(game.moveObjectForTesting(idleMedic,10.5f,11.f) && game.issueHealForTesting(idleMedic,second) &&
          healingGains(2.f,2.f),"Retargeting moves the healing assignment to the new patient");
    check(game.issueHealForTesting(idleMedic,first) && game.damageObjectForTesting(medic,10000) &&
          healingGains(2.f,0.f),"A medic's death releases their assignment during the remaining Heal order");
}

static void medicPatientPriorityChecks(swgb::Assets &assets) {
    swgb::Scenario scene;
    scene.map.width=scene.map.height=40;scene.map.tiles.resize(1600);
    scene.nextUnitId=1;scene.playerSlotCount=2;
    for (int i=0;i<2;++i) {
        scene.players[i].active=scene.players[i].human=true;
        scene.players[i].civilization=scene.civilizations[i]=1;
    }
    scene.players[0].civilization=scene.civilizations[0]=2;
    {
        swgb::Game game(assets);std::string error;
        check(game.initScenario(scene,&error),error.c_str());
        const auto medic=game.spawnObjectForTesting(2,939,1,16.f,15.f);
        const auto transport=game.spawnObjectForTesting(2,839,1,17.f,15.f);
        check(game.damageObjectForTesting(transport,20) && game.issueHealForTesting(medic,transport),
              "Explicit Heal treats the living Gungan transport");
        game.stopUnitForTesting(medic);
        game.setKeyboardMouseControls(true);
        check(game.selectObjectForTesting(medic) && game.lookAtObject(transport),"Select the medic near the Gungan transport");
        swgb::InputState click;
        click.screenW=960;click.screenH=544;click.commandPressed=true;
        check(game.objectScreenPosition(transport,960,544,click.pointerX,click.pointerY),"Locate the Gungan transport");
        game.update(.125f,click);
        for (int i=0;i<80 && game.garrisonContainerForTesting(medic)<0;++i) game.update(.1f,{});
        check(game.garrisonContainerForTesting(medic)==int32_t(transport),"A normal medic right-click boards the living transport");
    }
    scene.players[0].civilization=scene.civilizations[0]=1;
    struct Pair {int otherOwner,otherDistance,nearWound,otherWound;bool chooseOther;};
    for (auto pair : {Pair{1,4,4,20,true},{2,4,4,20,false},{1,4,8,11,false},{1,6,4,20,false}}) {
        swgb::Game game(assets);std::string error;
        check(game.initScenario(scene,&error),error.c_str());
        game.setDiplomacyForTesting(1,2,0);game.setDiplomacyForTesting(2,1,0);
        const auto medic=game.spawnObjectForTesting(1,939,1,15.5f,15.5f);
        const auto near=game.spawnObjectForTesting(1,307,1,16.5f,15.5f);
        const auto other=game.spawnObjectForTesting(1,307,pair.otherOwner,15.5f+pair.otherDistance,15.5f);
        check(medic && game.damageObjectForTesting(near,pair.nearWound) &&
              game.damageObjectForTesting(other,pair.otherWound),"Wound two idle-medic patients");
        const auto threshold=game.idleClockForTesting(medic)[1];
        check(threshold>=2250 && threshold<3750,"A medic keeps the base controller's initial scan interval");
        for (unsigned elapsed=100;elapsed<=threshold;elapsed+=100) {
            game.update(.1f,{});
            check(!game.objectTaskReferencesForTesting(near) && !game.objectTaskReferencesForTesting(other),
                  "An idle medic waits for its first scheduled patient scan");
        }
        for (int i=0;i<5 && !game.objectTaskReferencesForTesting(near) &&
             !game.objectTaskReferencesForTesting(other);++i) game.update(.1f,{});
        check(game.objectTaskReferencesForTesting(other)==(pair.chooseOther?1:0) &&
              game.objectTaskReferencesForTesting(near)==(pair.chooseOther?0:1),
              "Idle medics prioritize their owner's units, then missing HP less distance, retaining the first tie");
    }
    scene.players[1].civilization=scene.civilizations[1]=2;
    scene.players[1].human=false;
    scene.players[1].aiType=2;
    for (float enemyDistance : {0.f,.75f,3.f}) {
        swgb::Game game(assets);std::string error;
        check(game.initScenario(scene,&error),error.c_str());
        game.setDiplomacyForTesting(1,2,3);game.setDiplomacyForTesting(2,1,3);
        const auto medic=game.spawnObjectForTesting(2,941,2,15.5f,15.5f);
        const auto patient=game.spawnObjectForTesting(2,83,2,14.4f,15.5f);
        check(game.damageObjectForTesting(patient,20),"Wound the computer medic's patient");
        const auto enemy=enemyDistance>0.f?game.spawnObjectForTesting(1,939,1,15.5f+enemyDistance,15.5f):0;
        check(enemyDistance==0.f || enemy,"Place one enemy medic");
        const auto start=game.objectPosition(medic);
        bool assigned=false,moved=false;
        for (int tick=0;tick<55;++tick) {
            game.update(.1f,{});
            assigned=assigned || game.objectTaskReferencesForTesting(patient)>0;
            moved=moved || game.objectPosition(medic)[0]<start[0];
        }
        check(assigned==(enemyDistance==0.f),"A lone visible enemy diverts an idle computer medic from treatment");
        if (enemyDistance>0.f)
            check(moved==(enemyDistance<1.f),"The computer medic backs away only inside its one-tile maximum range");
        if (enemyDistance==3.f) {
            check(game.moveObjectForTesting(enemy,34.f,34.f),"Move the enemy outside sight");
            const float hp=game.objectHitPoints(patient);
            for (int tick=0;tick<60 && game.objectHitPoints(patient)==hp;++tick) game.update(.1f,{});
            check(game.objectHitPoints(patient)>hp,"The computer medic treats the same wounded worker once the enemy leaves");
        }
    }
}

static void healingChecks(swgb::Assets &assets, swgb::SoftRenderer &renderer) {
    movingPatientHealingChecks(assets);
    healingRangeChecks(assets);
    boardedPatientHealingChecks(assets);
    healingAssignmentChecks(assets);
    medicPatientPriorityChecks(assets);
    swgb::Game game(assets); std::string error;
    check(game.init(0x5A17,64,&error,1,1),error.c_str());
    const auto medic=game.spawnObjectForTesting(1,939,1,10.5f,10.5f);
    const auto troop=game.spawnObjectForTesting(1,307,1,11.5f,10.5f);
    const auto building=game.spawnObjectForTesting(1,70,1,14.5f,10.5f);
    const auto droid=game.spawnObjectForTesting(5,309,1,12.5f,10.5f);
    check(medic && troop && building && droid,"Healing fixtures");
    const float full=game.objectHitPoints(troop);
    check(game.damageObjectForTesting(troop,10),"Wound friendly infantry");
    game.damageObjectForTesting(building,10); game.damageObjectForTesting(droid,10);
    check(!game.issueHealForTesting(medic,building),"Medic cannot repair buildings");
    check(!game.issueHealForTesting(medic,droid),"Converted droid infantry still require repair");
    check(!game.issueHealForTesting(medic,medic),"Medic cannot heal itself");
    for (int civ=1;civ<=8;++civ) {
        swgb::Game patients(assets);
        check(patients.init(0x5A17,64,&error,civ,civ),error.c_str());
        const auto healer=patients.spawnObjectForTesting(civ,939,1,10.5f,10.5f);
        for (int id : {13,83,293}) {
            const auto patient=patients.spawnObjectForTesting(civ,id,1,11.5f,10.5f);
            check(patient && patients.damageObjectForTesting(patient,5),"Wound worker or workboat");
            const bool biological=civ==2 || civ==6 || civ==8;
            check(patients.issueHealForTesting(healer,patient)==biological,"Heal follows the patient's civilization graphic");
            const float hp=patients.objectHitPoints(patient);
            patients.update(.125f,{});
            check((patients.objectHitPoints(patient)>hp)==biological,"Accepted treatment restores worker or workboat HP");
            patients.damageObjectForTesting(patient,100000);
        }
    }
    for (int id : {550,939}) {
        const auto machine=game.spawnObjectForTesting(1,id,1,11.5f,10.5f);
        check(machine && game.damageObjectForTesting(machine,5) &&
              !game.issueHealForTesting(medic,machine),"Mechanical scouts and medical droids require repair");
        game.damageObjectForTesting(machine,100000);
    }
    for (int id : {170,252,552,383,403,4,2,640,941,630,735,754}) {
        const auto patient=game.spawnObjectForTesting(2,id,1,10.5f,11.5f);
        check(patient && game.damageObjectForTesting(patient,10),"Wound reference-matrix patient");
        const float before=game.objectHitPoints(patient);
        check(game.issueHealForTesting(medic,patient),"Accept reference-matrix healing class");
        for(int tick=0;tick<10;++tick) game.update(.1f,{});
        check(game.objectHitPoints(patient)>before,"Reference-matrix patient actually gains health");
        game.damageObjectForTesting(patient,100000);
    }
    const auto power=game.spawnObjectForTesting(7,1007,1,10.5f,11.5f);
    game.damageObjectForTesting(power,10);
    check(!game.issueHealForTesting(medic,power),"Power droids do not sustain healing in reference");
    game.damageObjectForTesting(power,100000);
    game.damageObjectForTesting(troop,10);
    const float wounded=game.objectHitPoints(troop);
    check(game.issueHealForTesting(medic,troop),"Medic accepts wounded friendly infantry");
    game.updatePaused(10,{});
    check(game.objectHitPoints(troop)==wounded,"Pause freezes healing");
    for(int i=0;i<20;++i) game.update(.1f,{});
    check(std::abs(game.objectHitPoints(troop)-wounded-4.f)<.02f,
          "Original medic timing: two HP per simulated second");
    for(int i=0;i<100;++i) game.update(.1f,{});
    check(game.objectHitPoints(troop)==full,"Healing stops at maximum health");
    game.damageObjectForTesting(troop,10);
    for(int i=0;i<100;++i) game.update(.1f,{});
    check(game.objectHitPoints(troop)==full,"Idle medic automatically heals nearby wounded units");
    // Exercise the real mouse command path, with the medic outside automatic search range.
    game.setKeyboardMouseControls(true); game.setClassicHud(true);
    game.moveObjectForTesting(medic,8.5f,10.5f);
    game.moveObjectForTesting(troop,18.5f,10.5f);
    game.damageObjectForTesting(troop,10);
    game.lookAt(14.5f,10.5f); game.render(renderer,960,544);
    check(game.selectObjectForTesting(medic),"Select medic for context order");
    check(game.classicHudIconForTesting(0)==15,"Original Heal icon occupies top-left slot");
    check(game.classicHudIconForTesting(1)<0 && game.classicHudIconForTesting(2)<0,
          "Medic has no Guard or Follow combat controls");
    swgb::InputState hotkey; hotkey.healPressed=true;
    game.updatePaused(0,hotkey);
    check(!game.healingCursorActive(),"Pause blocks Heal hotkey");
    game.update(0,hotkey);
    check(game.healingCursorActive() && game.classicHudIconForTesting(14)==0 &&
          game.classicHudIconForTesting(0)<0,"Heal hotkey opens original cancel-only command grid");
    check(!assets.localizedString(3043).empty() &&
          game.statusMessageForTesting()==assets.localizedString(3043),"Local target prompt");
    swgb::InputState miss;
    miss.selectPressed=true; miss.pointerX=320; miss.pointerY=90;
    game.update(0,miss);
    check(game.healingCursorActive() && game.statusMessageForTesting()==assets.localizedString(3043),
          "An invalid target keeps the localized prompt and targeting cursor");
    swgb::InputState cancel; cancel.menuBack=true; game.update(0,cancel);
    check(!game.healingCursorActive(),"Escape cancels healing target selection");
    game.update(0,hotkey); game.updatePaused(0,cancel);
    check(!game.healingCursorActive(),"Paused Escape cancels targeting without issuing an order");
    float x,y; check(game.objectScreenPosition(troop,960,544,x,y),"Locate healing target");
    swgb::InputState input; input.commandPressed=true; input.pointerX=x; input.pointerY=y-12;
    game.update(0,input);
    const auto healTitle=game.classicHudLabelForTesting(0);
    check(!healTitle.empty() && game.statusMessageForTesting().find(healTitle+" ")==0 &&
          game.statusMessageForTesting().size()>healTitle.size()+1,
          "Context healing uses the installed Heal label and includes the patient");
    const float distantHealth=game.objectHitPoints(troop);
    game.update(.1f,{});
    check(game.objectHitPoints(troop)==distantHealth,"Medic cannot heal outside range");
    for(int i=0;i<350;++i) game.update(.1f,{});
    check(game.objectHitPoints(troop)==full,"Right-click medic approaches and heals target");
    game.damageObjectForTesting(troop,10);
    game.moveObjectForTesting(medic,8.5f,10.5f);
    game.lookAt(14.5f,10.5f); game.render(renderer,960,544);
    swgb::InputState healButton; healButton.selectPressed=true;
    healButton.pointerX=25; healButton.pointerY=364;
    game.update(0,healButton);
    check(game.healingCursorActive(),"Original Heal button starts targeting");
    check(game.objectScreenPosition(troop,960,544,x,y),"Locate explicit heal target");
    swgb::InputState healTarget; healTarget.selectPressed=true; healTarget.pointerX=x; healTarget.pointerY=y-12;
    game.update(0,healTarget);
    check(!game.healingCursorActive(),"Left click assigns explicit healing target");
    check(game.statusMessageForTesting()==healTitle,
          "Explicit healing acknowledges the same command as the HUD button");
    for(int i=0;i<350;++i) game.update(.1f,{});
    check(game.objectHitPoints(troop)==full,"Heal button and target click restore health");
    game.render(renderer,960,544);
    check(renderer.savePng("medic-healing.png"),"Render medic fixture with original assets");
    game.moveObjectForTesting(medic,10.5f,10.5f);
    game.setDiplomacyForTesting(1,2,3); game.setDiplomacyForTesting(2,1,0);
    const auto ally=game.spawnObjectForTesting(1,307,2,11.5f,12.5f);
    game.damageObjectForTesting(ally,10);
    check(game.issueHealForTesting(medic,ally),"The wounded ally accepts treatment even with asymmetric diplomacy");
    const float oneWay=game.objectHitPoints(ally);
    game.update(.125f,{});
    check(game.objectHitPoints(ally)==oneWay,"Treatment ends if the medic's owner regards the patient as hostile");
    game.setDiplomacyForTesting(1,2,0); game.setDiplomacyForTesting(2,1,3);
    check(!game.issueHealForTesting(medic,ally),"Medic rejects enemy infantry");
    check(!game.canAttackTargetForTesting(medic,ally) && !game.issueAttackForTesting(medic,ally),
          "Medics cannot attack even when original DAT contains attack fields");
    check(!game.issueAttackGroundForTesting(medic,11.5f,12.5f),"Medic cannot attack ground");
    const float enemyHealth=game.objectHitPoints(ally);
    game.update(.1f,{});
    check(game.objectHitPoints(ally)<=enemyHealth,"Diplomacy change cancels healing");
    check(game.attackTargetForTesting(medic)==0,"Medic never acquires an enemy attack target");
    for (int civ : {1,7}) {
        swgb::Game rates(assets);
        check(rates.init(0x5A17,64,&error,civ,7),error.c_str());
        const auto healer=rates.spawnObjectForTesting(civ,civ==7?996:939,1,10.5f,10.5f);
        for (int patientId : {418,4}) {
            const auto patient=rates.spawnObjectForTesting(civ,patientId,1,11.5f,10.5f);
            rates.damageObjectForTesting(patient,25);
            const float before=rates.objectHitPoints(patient);
            check(rates.issueHealForTesting(healer,patient),"Rate fixture accepts patient");
            for(int i=0;i<20;++i) rates.update(.1f,{});
            check(std::abs(rates.objectHitPoints(patient)-before-(civ==7?8.f:4.f))<.02f,
                  "Healing is HP per second, with Republic bonus independent of target maximum HP");
            rates.damageObjectForTesting(patient,100000);
        }
        rates.setDiplomacyForTesting(1,2,0); rates.setDiplomacyForTesting(2,1,0);
        rates.initializeCivilizationBonusesForTesting();
        const auto patient=rates.spawnObjectForTesting(civ,4,1,11.5f,10.5f);
        rates.damageObjectForTesting(patient,100);
        float before=rates.objectHitPoints(patient);
        check(rates.issueHealForTesting(healer,patient),"Allied Republic rate fixture");
        for(int i=0;i<20;++i) rates.update(.1f,{});
        check(std::abs(rates.objectHitPoints(patient)-before-8.f)<.02f,
              "Republic team bonus applies once, including to allied medics");
        if(civ==7) {
            check(rates.researchTechnologyForTesting(1,578),"Research Upgraded Med Droids");
            before=rates.objectHitPoints(patient);
            for(int i=0;i<20;++i) rates.update(.1f,{});
            check(std::abs(rates.objectHitPoints(patient)-before-9.6f)<.02f,
                  "Upgraded Med Droids heals at 4.8 HP per second");
        }
    }
    {
        swgb::Scenario scene;
        scene.map.width=scene.map.height=24;
        scene.map.tiles.resize(24*24);
        scene.nextUnitId=20;
        scene.playerSlotCount=1;
        scene.players[0].active=scene.players[0].human=true;
        const auto place=[&](uint32_t id,int master,int host,float x) {
            swgb::ScenarioUnit u;u.spawnId=id;u.unitId=master;u.player=1;u.state=2;
            u.x=x;u.y=10.5f;u.garrisonedInId=host;scene.units.push_back(u);
        };
        place(1,109,-1,8.5f);place(2,307,1,8.5f);place(3,319,-1,18.5f);place(4,594,3,18.5f);
        for (int civ=1;civ<=8;++civ) {
            scene.civilizations[0]=scene.players[0].civilization=civ;
            swgb::Game match(assets);std::string setup;
            check(match.initScenario(scene,&setup),setup.c_str());
            check(match.damageObjectForTesting(2,10),"Wound a trooper sheltered in a Command Center");
            const float hp=match.objectHitPoints(2),food=match.resource(1,0);
            const float livestock=match.animalNurseryFoodRateForTesting(3);
            check(livestock>0,"A finished nursery contains one animal");
            match.update(.999f,{});
            check(match.objectHitPoints(2)==hp && match.resource(1,0)==food,
                  "Shelter healing and livestock production wait for the building's first whole second");
            match.update(.001f,{});
            check(match.objectHitPoints(2)==hp+.3f && match.resource(1,0)==food+livestock,
                  "The building pulses each passenger once at its one-second boundary");
            match.update(3.2f,{});
            check(match.objectHitPoints(2)==(hp+.3f)+.3f && match.resource(1,0)==(food+livestock)+livestock,
                  "A long world update advances the clock and issues one passenger pulse");
            check(match.ejectGarrisonedUnitForTesting(1,2) && match.ejectGarrisonedUnitForTesting(3,4),
                  "Both passengers can leave their buildings");
            const float after=match.objectHitPoints(2),supplies=match.resource(1,0);
            match.update(1.f,{});
            check(match.objectHitPoints(2)==after && match.resource(1,0)==supplies,
                  "Leaving shelter ends both passenger callbacks");
        }
    }
    {
        swgb::Scenario scene;
        scene.map.width=scene.map.height=24;
        scene.map.tiles.resize(24*24);
        scene.nextUnitId=20;
        scene.playerSlotCount=1;
        scene.players[0].active=scene.players[0].human=true;
        swgb::ScenarioUnit host;
        host.spawnId=1; host.unitId=109; host.player=1; host.state=2; host.x=host.y=10.5f;
        scene.units={host};
        for (int id=2;id<=4;++id) {
            auto boat=host;
            boat.spawnId=id; boat.unitId=13; boat.garrisonedInId=1;
            scene.units.push_back(boat);
        }
        // An authored garrison admits workboats, including the biological Gungan variant.
        for (const int civ : {1,2}) {
            scene.civilizations[0]=scene.players[0].civilization=civ;
            swgb::Game match(assets);std::string setup;
            check(match.initScenario(scene,&setup),setup.c_str());
            for (int id=2;id<=4;++id) check(match.damageObjectForTesting(id,10),"Wound each garrisoned workboat");
            const float hp=match.objectHitPoints(3);
            // Change the list from [2,3,4] to [4,3] using the original swap-on-removal.
            check(match.ejectGarrisonedUnitForTesting(1,2),"The leading passenger can leave its slot");
            match.setResourceForTesting(1,1,0);
            match.update(1.f,{});
            const bool living=civ==2;
            check(match.objectHitPoints(4)==(living ? hp+.3f : hp),"An organic boat heals with an empty bank");
            const float before=match.objectHitPoints(4);
            match.setResourceForTesting(1,1,.26f);
            match.update(1.f,{});
            if (living) {
                check(match.objectHitPoints(4)==before+.3f && match.objectHitPoints(3)==before+.3f &&
                      match.resource(1,1)==.26f,"Both living workboats heal without spending carbon");
            } else {
                check(std::abs(match.objectHitPoints(4)-before-2.f/3.f)<.00001f && match.objectHitPoints(3)==hp &&
                      std::abs(match.resource(1,1)-.01f)<.00001f,"First mechanical workboat receives the affordable repair pulse");
            }
        }
    }
    swgb::Game garrison(assets);
    check(garrison.init(0x5A17,64,&error,1,1),error.c_str());
    const auto center=garrison.spawnObjectForTesting(1,109,1,10.5f,10.5f);
    const auto passenger=garrison.spawnObjectForTesting(1,307,1,14.5f,10.5f);
    check(garrison.garrisonForTesting(passenger,center),"Order patient into Command Center");
    for(int i=0;i<300 && garrison.garrisonContainerForTesting(passenger)<0;++i)
        garrison.update(.1f,{});
    check(garrison.garrisonContainerForTesting(passenger)==int(center),"Patient reaches garrison");
    garrison.damageObjectForTesting(passenger,20);
    float before=garrison.objectHitPoints(passenger);
    garrison.updatePaused(10,{});
    check(garrison.objectHitPoints(passenger)==before,"Pause freezes garrison healing");
    for(int i=0;i<20;++i) garrison.update(.1f,{});
    check(std::abs(garrison.objectHitPoints(passenger)-before-.6f)<.02f,
          "Original Command Center heals 0.3 HP per second");
    check(garrison.researchTechnologyForTesting(1,501),"Research Bacta Tanks");
    before=garrison.objectHitPoints(passenger);
    for(int i=0;i<20;++i) garrison.update(.1f,{});
    check(std::abs(garrison.objectHitPoints(passenger)-before-2.4f)<.02f,
          "Bacta Tanks multiplies building healing by four");
    check(garrison.ejectGarrisonedUnitForTesting(center,passenger),"Eject healed passenger");
    before=garrison.objectHitPoints(passenger);
    for(int i=0;i<20;++i) garrison.update(.1f,{});
    check(garrison.objectHitPoints(passenger)==before,"Garrison healing ends on leaving building");
    swgb::Game heroes(assets);
    check(heroes.init(0x5A17,64,&error,1,1),error.c_str());
    const auto hero=heroes.spawnObjectForTesting(1,252,1,10.5f,10.5f);
    const auto royal=heroes.spawnObjectForTesting(1,4,1,12.5f,10.5f);
    heroes.damageObjectForTesting(hero,10); heroes.damageObjectForTesting(royal,10);
    before=heroes.objectHitPoints(hero);
    const float royalBefore=heroes.objectHitPoints(royal);
    for(int i=0;i<7;++i) heroes.update(.25f,{});
    check(heroes.objectHitPoints(hero)==before,"Hero recovery is discrete, not continuous");
    heroes.updatePaused(10,{});
    check(heroes.objectHitPoints(hero)==before,"Pause freezes hero recovery timer");
    heroes.update(.25f,{});
    check(heroes.objectHitPoints(hero)==before+1.f && heroes.objectHitPoints(royal)==royalBefore,
          "Hero flag grants one HP per two seconds; special units without flag do not regenerate");
    const auto waiting=heroes.spawnObjectForTesting(1,252,1,16.5f,10.5f);
    check(waiting && heroes.damageObjectForTesting(waiting,10.f),"Wound a hero before a short tactical move");
    const float waitingHP=heroes.objectHitPoints(waiting);
    check(heroes.queueTacticalMoveForTesting(waiting,16.5f,10.5f,1.f),"Queue an already-reached movement order");
    for (int tick=0;tick<8;++tick) heroes.update(.25f,{});
    check(heroes.tacticalMovementStateForTesting(waiting)==-1 && heroes.objectHitPoints(waiting)==waitingHP+1.f,
          "The hero recovers on schedule across movement completion and retirement");
    const auto boundary=heroes.spawnObjectForTesting(1,252,1,18.5f,10.5f);
    check(boundary && heroes.damageObjectForTesting(boundary,10.f),"Wound a hero just below a recovery threshold");
    const float boundaryHP=heroes.objectHitPoints(boundary);
    heroes.update(std::nextafter(2.f,0.f),{});
    heroes.update(0x1p-24f,{});
    check(heroes.objectHitPoints(boundary)==boundaryHP,"The original tests elapsed time before rounding it to float");
    heroes.update(.075f,{});
    check(heroes.objectHitPoints(boundary)==boundaryHP+1.f,"The next actor update pays the retained recovery pulse");
    const auto capped=heroes.spawnObjectForTesting(1,252,1,14.5f,10.5f);
    const float cap=heroes.objectHitPoints(capped);
    heroes.damageObjectForTesting(capped,1);
    heroes.update(2.5f,{});
    check(heroes.objectHitPoints(capped)==cap,"Hero recovery stops at maximum health");
    heroes.update(10.f,{});
    heroes.damageObjectForTesting(capped,5.f);
    heroes.update(1.25f,{});
    check(heroes.objectHitPoints(capped)==cap-5.f,"Full health freezes the retained recovery remainder");
    heroes.update(.25f,{});
    check(heroes.objectHitPoints(capped)==cap-4.f,"Hero retains partial recovery timer across wounds");
    heroes.damageObjectForTesting(capped,100000);
    const float deadHealth=heroes.objectHitPoints(capped);
    heroes.update(10.f,{});
    check(heroes.objectHitPoints(capped)==deadHealth,"Recovery does not revive dead heroes");
    swgb::Game recovery(assets);
    check(recovery.init(0x5A17,64,&error,6,1),error.c_str());
    const auto master=recovery.spawnObjectForTesting(6,140,1,10.5f,10.5f);
    const auto jediHero=recovery.spawnObjectForTesting(6,1080,1,12.5f,10.5f);
    const auto biological=recovery.spawnObjectForTesting(6,307,1,14.5f,10.5f);
    const auto mechanical=recovery.spawnObjectForTesting(6,317,1,18.5f,10.5f);
    const auto foreign=recovery.spawnObjectForTesting(1,307,1,14.5f,14.5f);
    for(auto id:{master,jediHero,biological,mechanical,foreign})
        check(id && recovery.damageObjectForTesting(id,10),"Wound regeneration fixtures");
    const float masterBefore=recovery.objectHitPoints(master);
    const float heroBefore=recovery.objectHitPoints(jediHero);
    float biologicalBefore=recovery.objectHitPoints(biological);
    const float mechanicalBefore=recovery.objectHitPoints(mechanical);
    float foreignBefore=recovery.objectHitPoints(foreign);
    for(int i=0;i<8;++i) recovery.update(.25f,{});
    check(recovery.objectHitPoints(master)==masterBefore+1.f,
          "Jedi Master recovers one HP every two seconds without a hero flag");
    check(recovery.objectHitPoints(jediHero)==heroBefore+2.f,
          "Named Jedi hero shares timer across hero and master branches");
    check(recovery.objectHitPoints(biological)==biologicalBefore,
          "Wookiee biological unit does not regenerate before research");
    check(recovery.researchTechnologyForTesting(1,133),"Research Wookiee Self Regeneration");
    biologicalBefore=recovery.objectHitPoints(biological);
    foreignBefore=recovery.objectHitPoints(foreign);
    recovery.updatePaused(10,{});
    for(int i=0;i<11;++i) recovery.update(.25f,{});
    check(recovery.objectHitPoints(biological)==biologicalBefore,
          "Self Regeneration waits three simulation seconds");
    recovery.update(.25f,{});
    check(recovery.objectHitPoints(biological)==biologicalBefore+1.f &&
          recovery.objectHitPoints(foreign)==foreignBefore+1.f,
          "Self Regeneration uses owner research and biological trait, not unit civilization");
    check(recovery.objectHitPoints(mechanical)==mechanicalBefore,
          "Self Regeneration does not repair mechanical units");
    check(recovery.objectHitPoints(master)==masterBefore+2.f &&
          recovery.objectHitPoints(jediHero)==heroBefore+5.f,
          "Self Regeneration does not replace or add to Jedi Master recovery");
    std::printf("PASS: medic UI, Republic bonus/upgrade, Bacta garrison healing, hero/Jedi/Wookiee recovery and pause\n");
}
