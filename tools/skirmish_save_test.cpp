// SPDX-License-Identifier: GPL-3.0-or-later
#include "platform/desktop/skirmish_save.h"
#include "render/soft_renderer.h"
#include <iostream>

int main(int argc,char **argv) {
    if(argc!=4)return 2;
    const std::string mode=argv[3];
    if(mode!="write" && mode!="testmap" && mode!="read" && mode!="reject")return 2;
    swgb::SoftRenderer renderer;
    swgb::Assets assets(&renderer);
    std::string err;
    if(!assets.init(argv[1],&err)) {std::cerr<<err;return 3;}
    desktop::SkirmishSave save;
    swgb::Game game(assets);
    game.setKeyboardMouseControls(true);
    game.setClassicHud(true);
    uint32_t reads=0;
    game.setAiBudgetClockForTesting([&]{return save.clock(1000+(reads++)/64);});
    if(mode=="write" || mode=="testmap") {
        desktop::Preferences p;
        save.start(p,mode=="write");
        if(!(save.arid?game.initAridSkirmish(1,&err,false,75,true,1,3)
                      :game.initSkirmish(0x5A17,&err,false,1,3,75,true)))return 4;
        for(int i=0;i<3200;++i) {
            swgb::InputState input;
            input.nextIdleWorker=i==6;
            input.cursorVisible=true;
            input.pointerX=510;input.pointerY=300;
            input.commandPressed=i==12;
            input.centerSelection=i==17;
            input.controlGroup=i==30?1:-1;input.storeControlGroup=i==30;
            const bool paused=i>=40 && i<50;
            if(i==40){save.suspend();game.suspendLocalSimulation();}
            save.frame(1000+i*50,.05f,input,paused);
            if(paused)game.updatePaused(.05f,input);
            else game.updateLocal(1000+i*50,.05f,input);
            if(i%400==0)game.render(renderer,960,544);
        }
        game.suspendLocalSimulation();save.suspend();
        if(!save.write(argv[2],game))return 5;
    } else {
        const bool ok=save.load(argv[2],game,err);
        if(mode=="reject")return ok?6:0;
        if(!ok){std::cerr<<err<<" reload failed at "<<game.matchTime()<<"\n";return 7;}
    }
    game.suspendLocalSimulation();
    save.suspend();
    reads=0;
    for(int i=0;i<500;++i) {
        save.frame(200000+i*50,.05f,{},false);
        game.updateLocal(200000+i*50,.05f,{});
        if(i%20==0)std::cout<<game.matchTime()<<' '<<game.legacyRandomForTesting()<<' '
            <<game.activeObjectCount()<<' '<<game.selectedObjectCount()<<' '
            <<game.resource(2,0)<<' '<<game.resource(2,1)<<' '<<reads<<'\n';
    }
}
