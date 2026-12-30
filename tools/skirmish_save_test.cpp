// SPDX-License-Identifier: GPL-3.0-or-later
#include "platform/desktop/skirmish_save.h"
#include "render/soft_renderer.h"
#include <iostream>

static_assert(desktop::supportedMatchSize(960,544) && desktop::supportedMatchSize(800,600) &&
              desktop::supportedMatchSize(1024,768) && desktop::supportedMatchSize(1280,1024));
static_assert(!desktop::supportedMatchSize(800,768) && !desktop::supportedMatchSize(0,0));

int main(int argc,char **argv) {
    if(argc!=4 && argc!=5)return 2;
    const int civ=argc==5 ? argv[4][0]-'0' : 0;
    if(argc==5 && (civ<1 || civ>8 || argv[4][1]))return 2;
    const std::string mode=argv[3];
    if(mode!="write" && mode!="testmap" && mode!="read" && mode!="reject" && mode!="resave")return 2;
    swgb::SoftRenderer renderer;
    swgb::Assets assets(&renderer);
    std::string err;
    if(!assets.init(argv[1],&err)) {std::cerr<<err;return 3;}
    desktop::SkirmishSave save;
    swgb::Game game(assets);
    game.setKeyboardMouseControls(true);
    game.setClassicHud(true);
    uint32_t reads=0;
    game.setAiBudgetClockForTesting([&]{return save.clock(1000+(reads++)/(civ?32:64));});
    if(mode=="write" || mode=="testmap") {
        desktop::Preferences p;
        if(civ) {
            p.humanCiv=civ;p.aiCiv=9-civ;
            p.explored=true;p.population=100;p.conquest=false;
        }
        save.start(p,mode=="write");
        if(!(save.arid?game.initAridSkirmish(1,&err,p.explored,p.population,p.conquest,p.humanCiv,p.aiCiv)
                      :game.initSkirmish(0x5A17,&err,p.explored,p.humanCiv,p.aiCiv,p.population,p.conquest)))return 4;
        // A fresh start must describe the selected victory, including the
        // short match on either terrain. Some language packs omit these IDs.
        const auto &opening=game.currentInstruction();
        if(p.conquest) {
            const auto &goal=assets.localizedString(9823);
            if(!goal.empty() && opening!=goal) {std::cerr<<"Wrong Conquest objective";return 4;}
        } else {
            const int labels[]={19223,9855,19227,9651,13016};
            bool complete=true;
            for(int id:labels) if(assets.localizedString(id).empty())complete=false;
            if(complete) for(int id:labels) {
                if(opening.find(assets.localizedString(id))==std::string::npos) {
                    std::cerr<<"Missing Command Center objective label "<<id;return 4;
                }
            }
        }
        int previousWidth=desktop::matchSizes.front().width;
        for(int i=0;i<(civ?440:3200);++i) {
            swgb::InputState input;
            // Change display modes both while paused and in live play.
            // Retain the original widescreen-only cases for the other civilizations.
            if(civ==8) {
                if(i>=42 && i<120) {input.screenW=800; input.screenH=600;}
                if(i>=120 && i<240) {input.screenW=1024; input.screenH=768;}
                if(i>=240 && i<400) {input.screenW=1280; input.screenH=1024;}
            }
            input.nextIdleWorker=i==6;
            input.cursorVisible=true;
            input.pointerX=510;input.pointerY=300;
            input.commandPressed=i==12;
            if((civ==5 || civ==6) && input.commandPressed) {
                input.buildingGarrison=true;
                if(!game.objectScreenPosition(game.commandCenterId(1),input.screenW,input.screenH,
                                              input.pointerX,input.pointerY))return 10;
                input.pointerY-=10;
            }
            if((civ==4 || civ==5) && input.commandPressed) {
                input.commandPressed=false;
                input.oneButtonMouse=input.selectPressed=true;
            }
            // Save the resolved HUD click. Replay has no keyboard profile.
            if(civ==3 && i==14 && !game.collectHudShortcut(swgb::Game::HudShortcut::Stop,input))return 11;
            input.centerSelection=i==17;
            input.controlGroup=i==30?1:-1;input.storeControlGroup=i==30;
            const bool paused=i>=40 && i<50;
            if(civ && (i==42 || i==53)) {
                input.scrollDelay=i==42?105:70;
                input.pointerX=0;
            }
            if(i==40){save.suspend();game.suspendLocalSimulation();}
            if(civ==7) {
                if(i==10)save.setSpeed(0);
                if(i==42)save.setSpeed(2); // paused
                if(i==100)save.setSpeed(1);
            }
            const float center=game.cameraForTesting()[1]-
                swgb::classicHudHeight(previousWidth)/(2*game.zoom());
            save.syncHud(game,input.screenW);
            const float resized=game.cameraForTesting()[1]-
                swgb::classicHudHeight(input.screenW)/(2*game.zoom());
            if(std::abs(center-resized)>.001f)return 12;
            previousWidth=input.screenW;
            save.frame(1000+i*50,.05f,input,paused);
            if(paused)game.updatePaused(.05f,input);
            else game.updateLocal(1000+i*50,.05f,input,save.worldSpeed());
            if(civ==7 && (i==39 || i==50 || i==99 || i==100)) {
                const double expected=i<=50?2.175:i==99?7.075:7.150;
                if(std::abs(game.matchTime()-expected)>.0001)return 9;
            }
            if(i%400==0 || (civ==8 && (i==42 || i==120 || i==240)))
                game.render(renderer,input.screenW,input.screenH);
        }
        game.suspendLocalSimulation();save.suspend();
        if(civ==7)save.setSpeed(2); // saved before the next world update
        if(!save.write(argv[2],game))return 5;
    } else {
        if(civ) {
            // Loading from the menu can reuse a game that already ended.
            if(!game.initSkirmish(0x5A17,&err,false,1,3,75,true))return 8;
            game.updateLocal(1000,.05f,{});game.updateLocal(1050,.05f,{});
            game.resignMatch();
            if(civ==8) {
                game.setZoom(.8f);
                game.resizeHud(1280);
            }
        }
        const bool ok=save.load(argv[2],game,err);
        if(mode=="reject")return ok?6:0;
        if(civ==8 && game.zoom()!=1.f)return 13;
        if(!ok){std::cerr<<err<<" reload failed at "<<game.matchTime()<<"\n";return 7;}
    }
    if((civ==5 || civ==6) && mode=="write" && !game.garrisonedCount(game.commandCenterId(1))) {
        std::cerr<<"Garrison click missing after "<<mode<<"\n";
        return 10;
    }
    game.suspendLocalSimulation();
    save.suspend();
    reads=0;
    for(int i=0;i<(civ?160:500);++i) {
        save.frame(200000+i*50,.05f,{},false);
        game.updateLocal(200000+i*50,.05f,{},save.worldSpeed());
        if(i%20==0)std::cout<<game.matchTime()<<' '<<game.legacyRandomForTesting()<<' '
            <<game.activeObjectCount()<<' '<<game.selectedObjectCount()<<' '
            <<game.resource(2,0)<<' '<<game.resource(2,1)<<' '<<reads
            <<' '<<game.cameraForTesting()[0]<<' '<<game.cameraForTesting()[1]<<'\n';
    }
    if(mode=="resave" && !save.write(argv[2],game))return 9;
}
