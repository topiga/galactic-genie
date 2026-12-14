// SPDX-License-Identifier: GPL-3.0-or-later
#include "render/soft_renderer.h"
#include "platform/desktop/menu.h"
#include <iostream>

// Exercise the unlock rules with synthetic victory events. Never touch the
// user's settings or count these events as completed mission playthroughs.
int main(int argc,char **argv) {
    if(argc!=2)return 2;
    using namespace desktop;
    swgb::SoftRenderer renderer;
    Menu menu(renderer,argv[1],{});
    auto require=[](bool ok,const char *label) {if(!ok)throw std::runtime_error(label);};
    auto key=[&](int k) {
        SDL_Event event{};event.type=SDL_KEYDOWN;event.key.keysym.sym=k;
        return menu.event(event,false);
    };
    auto click=[&](const Button &b) {
        SDL_Event event{};event.type=SDL_MOUSEBUTTONDOWN;event.button.button=SDL_BUTTON_LEFT;
        event.button.x=b.rect.x+b.rect.w/2;event.button.y=b.rect.y+b.rect.h/2;
        menu.event(event,false);event.type=SDL_MOUSEBUTTONUP;return menu.event(event,false);
    };
    int total=0;
    for(bool episode:{false,true}) {
        menu.main();key(SDLK_RETURN);
        click(menu.buttons(false).at(episode?2:1));
        require(menu.screen()==Screen::Campaigns,"Campaign selector");
        const int count=episode?2:6;
        if(episode) {
            require(!menu.buttons(false).at(1).enabled,"Republic must start locked");
            key(SDLK_DOWN);key(SDLK_RETURN);
            require(menu.screen()==Screen::Main,"Keyboard must skip locked campaign");
            key(SDLK_RETURN);click(menu.buttons(false).at(2));
        }
        for(int i=0;i<count;++i) {
            auto campaign=menu.buttons(false).at(i);
            require(campaign.enabled,"Campaign unlocked");
            click(campaign);
            require(menu.screen()==Screen::Missions,"Mission selector");
            int completed=0;
            while(true) {
                auto buttons=menu.buttons(false);
                // Mission buttons precede the two back buttons and difficulty.
                if(buttons.size()==size_t(completed+3))break;
                require(buttons.size()==size_t(completed+4),"Exactly one new mission available");
                click(buttons.at(completed));
                require(menu.screen()==Screen::Difficulty,"Mission difficulty");
                key(SDLK_RETURN);
                require(menu.screen()==Screen::Story && key(SDLK_ESCAPE)==Action::Start,"Mission briefing");
                swgb::Scenario scene;std::string error;
                require(menu.loadMission(scene,error),"Mission data");
                require(menu.recordCampaignVictory() && !menu.recordCampaignVictory(),"Single unlock");
                menu.finishGame(true);
                require(menu.screen()==Screen::Story,"Mission ending");
                key(SDLK_ESCAPE);
                require(menu.screen()==Screen::Missions,"Return to mission selector");
                ++completed;++total;
            }
            std::cout<<campaign.label<<" "<<completed<<" unlocks"<<std::endl;
            key(SDLK_ESCAPE);
        }
    }
    require(total==57,"All 57 mission unlocks");
}
