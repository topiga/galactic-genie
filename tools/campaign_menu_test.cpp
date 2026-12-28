// SPDX-License-Identifier: GPL-3.0-or-later
#include "engine/game.h"
#include "render/soft_renderer.h"
#include "platform/desktop/menu.h"
#include "platform/desktop/skirmish_save.h"
#include <chrono>
#include <iostream>
#include <thread>

// Exercise the unlock rules with synthetic victory events. Never touch the
// user's settings or count these events as completed mission playthroughs.
int main(int argc,char **argv) {
    const bool simulate=argc==3 && std::string(argv[2])=="--startup";
    const bool saves=argc==4 && std::string(argv[2])=="--saves";
    if(argc!=2 && !simulate && !saves)return 2;
    std::filesystem::path slot;
    if(saves) {
        slot=argv[3];
        if(std::filesystem::exists(slot))return 2;
    }
    using namespace desktop;
    swgb::SoftRenderer renderer;
    swgb::Assets assets(&renderer);
    auto game=std::make_unique<swgb::Game>(assets);
    if(simulate || saves) {
        std::string error;
        if(!assets.init(std::string(argv[1])+"/Data",&error)) throw std::runtime_error(error);
        game->setKeyboardMouseControls(true);
        game->setClassicHud(true);
    }
    SkirmishSave journal;
    uint32_t clockReads=0;
    bool restoring=false,holdVoice=true,skipFirst=false;
    if(saves) {
        game->setAiBudgetClockForTesting([&]{return journal.clock(++clockReads/32);});
        game->setScenarioInstructionClock([&]{return journal.instructionTime();});
        // Hold the first available line while the following triggers queue. The
        // real mixer stays silent during reconstruction, including poll calls.
        game->setScenarioInstructionAudio([&](const std::string &) {
            const bool available=!restoring && !skipFirst;
            skipFirst=false;
            return journal.instructionStarted(available?10.f:0.f);
        },[&]{return journal.instructionPlaying(!restoring && holdVoice);},{});
    }
    Menu menu(renderer,argv[1],{});
    auto require=[](bool ok,const char *label) {if(!ok)throw std::runtime_error(label);};
#ifdef __APPLE__
    // Windows GetTextExtentExPointW, 27 px bold Arial. The space after A
    // must keep its full advance even when Core Text would kern the pair.
    NativeText metrics(renderer,true);
    metrics.family("Arial");
    require(metrics.width("A",27)==19 && metrics.width("A ",27)==27 &&
            metrics.width("A very wide doorway",27)==273,"GDI device advances");
#endif
    auto key=[&](int k) {
        SDL_Event event{};event.type=SDL_KEYDOWN;event.key.keysym.sym=k;
        return menu.event(event,false);
    };
    auto click=[&](const Button &b) {
        SDL_Event event{};event.type=SDL_MOUSEBUTTONDOWN;event.button.button=SDL_BUTTON_LEFT;
        event.button.x=b.rect.x+b.rect.w/2;event.button.y=b.rect.y+b.rect.h/2;
        menu.event(event,false);event.type=SDL_MOUSEBUTTONUP;return menu.event(event,false);
    };
    auto difficultyRows=[&] {
        renderer.beginFrame(menu.width(),menu.height(),1,0,0,0);
        renderer.beginOverlay();menu.render(false);
        auto start=renderer.pixels().begin()+4*menu.width()*173;
        return std::vector<uint8_t>(start,start+4*menu.width()*180);
    };
    auto objectiveBody=[&] {
        renderer.beginFrame(menu.width(),menu.height(),1,0,0,0);
        renderer.beginOverlay();menu.render(false);
        std::vector<uint8_t> body;
        for(int y=80;y<430;++y) {
            auto start=renderer.pixels().begin()+4*(y*menu.width()+220);
            body.insert(body.end(),start,start+495*4);
        }
        return body;
    };
    auto checkTraining=[&](int expected) {
        require(menu.screen()==Screen::Missions,"Basic Training opens the tutorial selector");
        key(SDLK_RETURN);
        swgb::Scenario scene;
        CampaignPosition position;
        std::string error;
        require(menu.screen()==Screen::Difficulty && menu.loadMission(scene,error,&position) &&
                !position.episodeII && position.campaign==8 && position.mission==expected,
                "Basic Training focuses the next unlocked lesson");
        key(SDLK_ESCAPE);key(SDLK_ESCAPE);
        require(menu.screen()==Screen::Campaigns,"Back returns to classic campaigns");
        key(SDLK_ESCAPE);
    };
    auto trainingClick=[&] {
        SDL_Event e{};
        e.type=SDL_MOUSEBUTTONDOWN;e.button.button=SDL_BUTTON_LEFT;
        e.button.x=355;e.button.y=148; // inside the blaster, below the caption
        menu.event(e,false);
        e.type=SDL_MOUSEBUTTONUP;return menu.event(e,false);
    };
    menu.main();
    trainingClick();
    checkTraining(1);
    key(SDLK_DOWN);key(SDLK_RETURN);key(SDLK_RETURN);
    require(menu.screen()==Screen::Options && menu.musicVolume()==90,"Options preview");
    require(trainingClick()==Action::Volume && menu.musicVolume()==100,"Training cancels the options preview");
    checkTraining(1);
    key(SDLK_RETURN);
    trainingClick();
    checkTraining(1);
    int total=0, roundTrips=0;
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
                key(SDLK_RETURN);
                swgb::Scenario next;std::string error;
                require(menu.screen()==Screen::Difficulty && menu.loadMission(next,error),
                        "Keyboard opens an available mission");
                key(SDLK_ESCAPE);
                const int initial=menu.difficulty();
                click(buttons.back());
                key(SDLK_DOWN);key(SDLK_RETURN);
                require(menu.screen()==Screen::Missions && menu.difficulty()==(initial==1?3:initial-1),
                        "Difficulty opens on the active choice");
                key(SDLK_RETURN);key(SDLK_UP);key(SDLK_RETURN);
                require(menu.difficulty()==initial,"Keyboard wraps and restores difficulty");
                key(SDLK_RETURN);key(SDLK_ESCAPE);
                require(menu.screen()==Screen::Missions,"Escape dismisses only the list");
                key(SDLK_RETURN);
                require(menu.buttons(false).size()==buttons.size()+3,"Difficulty retains focus");
                click(buttons.at(completed));
                require(menu.screen()==Screen::Missions && menu.buttons(false).size()==buttons.size(),
                        "Outside click dismisses without launching");
                key(SDLK_RETURN);
                SDL_Event lost{};lost.type=SDL_WINDOWEVENT;lost.window.event=SDL_WINDOWEVENT_FOCUS_LOST;
                menu.event(lost,false);
                require(menu.buttons(false).size()==buttons.size(),"Focus loss closes difficulty");
                click(buttons.at(completed));
                require(menu.screen()==Screen::Difficulty,"Mission difficulty");
                if(!completed) {
                    const auto unfocused=difficultyRows();
                    key(SDLK_DOWN);key(SDLK_DOWN);
                    const auto first=difficultyRows();
                    require(first!=unfocused,"Keyboard focus on easy must be visible");
                    key(SDLK_DOWN);
                    require(difficultyRows()!=first && menu.difficulty()==initial,
                            "Focus moves without changing the saved choice");
                    key(SDLK_RETURN);
                    require(menu.difficulty()==2,"Enter applies the focused difficulty");
                }
                swgb::Scenario clicked;
                require(menu.loadMission(clicked,error) && clicked.originalFilename==next.originalFilename,
                        "Enter after victory selects the next mission");
                key(SDLK_ESCAPE);
                require(menu.difficulty()==initial,"Cancel restores the previous difficulty");
                key(SDLK_RETURN);key(SDLK_KP_ENTER);
                require(menu.screen()==Screen::Story && key(completed%2?SDLK_ESCAPE:SDLK_KP_ENTER)==Action::Start,"Mission briefing");
                swgb::Scenario scene;
                CampaignPosition position;
                require(menu.loadMission(scene,error,&position) && position.valid(),"Mission data");
                if(saves) {
                    const auto title=menu.windowTitle(false,false);
                    const auto progress=menu.preferences().completedMissions;
                    const bool finale=position.episodeII && position.campaign==2 && position.mission==7;
                    // Simulate a missing first clip before a second one starts in the same trigger.
                    skipFirst=finale;
                    journal.startMission(position);
                    require(game->initScenario(scene,&error,position.difficulty),"Start mission to save");
                    swgb::InputState input;
                    input.screenW=960; input.screenH=544;
                    for(uint32_t frame=0;frame<80;++frame) {
                        const auto host=1000+frame*50;
                        input.scrollX=frame<10?1:0;
                        // Replay must use the recorded rate, even after a setting changes.
                        input.scrollDelay=frame<5?105:70;
                        journal.frame(host,.05f,input,false);
                        game->updateLocal(host,.05f,input);
                    }
                    journal.suspend();game->suspendLocalSimulation();
                    const auto camera=game->cameraForTesting();
                    const bool hadAlert=game->objectivesChanged();
                    journal.readObjectives(*game);
                    if(!total) {
                        require(!SkirmishSave::previewMission(slot).valid(),"No preview for a missing slot");
                        require(journal.write(slot,*game),"Prepare campaign preview integrity check");
                        std::ofstream(slot,std::ios::binary|std::ios::app).put('x');
                        require(menu.savedMissionTitle(SkirmishSave::previewMission(slot)).empty(),
                                "Ignore a damaged mission preview");
                    }
                    const auto &panels=game->scenarioInstructions();
                    const auto voice=panels.activeSound();
                    const auto frame=voice.empty()?std::optional<uint32_t>{}:std::optional<uint32_t>{4410};
                    const std::array<std::string,3> lines={panels.text(0),panels.text(1),panels.text(2)};
                    const double elapsed=journal.instructionTime();
                    require(journal.write(slot,*game,frame),"Write campaign save");
                    menu.main();
                    const auto preview=SkirmishSave::previewMission(slot);
                    const auto label=menu.savedMissionTitle(preview);
                    require(preview.valid() && preview.checksum==position.checksum && !label.empty() &&
                            title.find(label)!=std::string::npos && menu.screen()==Screen::Main &&
                            menu.preferences().completedMissions==progress,"Preview the saved mission outside the campaign");
                    restoring=true;
                    journal={};
                    require(!journal.load(slot,*game,error),"Skirmish loader rejects a campaign save");
                    journal={};
                    swgb::Scenario resumed;
                    const auto restore=[&](const CampaignPosition &saved) {
                        return menu.restoreMission(saved,resumed,error) &&
                               game->initScenario(resumed,&error,saved.difficulty);
                    };
                    if(!total) {
                        auto changed=position;
                        changed.checksum^=1;
                        require(!menu.restoreMission(changed,resumed,error),"Reject changed scenario data");
                        changed=position;
                        changed.mission=2;
                        require(!menu.restoreMission(changed,resumed,error),"Reject locked mission");
                        bool asked=false;
                        require(!journal.load(slot,*game,error,[&](int){asked=true;return false;},restore) && asked,
                                "Cancel a restore before the first frame");
                        menu.cancelRestore(initial);
                        require(menu.screen()==Screen::SinglePlayer && !menu.campaignSelected() &&
                                menu.difficulty()==initial && menu.preferences().completedMissions==progress,
                                "Cancelled load restores the menu without changing progress");
                        journal={};
                        // Simulate a slow first progress update. This 80-frame
                        // save should still accept Escape before replay ends.
                        int polls=0;
                        const auto slowProgress=[&](int) {
                            if(++polls>1)return false;
                            std::this_thread::sleep_for(std::chrono::milliseconds(55));
                            return true;
                        };
                        require(!journal.load(slot,*game,error,slowProgress,restore) && polls==2,
                                "Poll for cancellation during a slow partial batch");
                        menu.cancelRestore(initial);
                        journal={};
                    }
                    require(journal.load(slot,*game,error,{},restore),"Restore campaign save and verify replay");
                    restoring=false;
                    require(journal.savedInstructionFrame()==frame && panels.activeSound()==voice &&
                            journal.instructionTime()==elapsed,"Restore campaign voice and presentation clock");
                    for(int i=0;i<3;++i)require(lines[i]==panels.text(i),"Restore campaign subtitle channel");
                    if(!voice.empty())std::cout<<"VOICE "<<scene.originalFilename<<std::endl;
                    if(finale) {
                        // The three opening lines share one panel. After a reload
                        // with a new SDL tick origin, let the active speaker finish.
                        require(!voice.empty(),"Opening narration must still be active");
                        holdVoice=false;
                        for(uint32_t tick=50;tick<=1000;tick+=50) {
                            journal.frame(tick,.05f,{},true);
                            game->updatePaused(.05f,{});
                        }
                        holdVoice=true;
                        const auto nextVoice=panels.activeSound();
                        require(!nextVoice.empty() && nextVoice!=voice && journal.instructionTime()==elapsed+1,
                                "Queued speech continues on the paused UI clock");
                        require(journal.write(slot,*game,0),"Resave at the start of the next line");
                        journal={};
                        restoring=true;
                        require(journal.load(slot,*game,error,{},restore) && journal.savedInstructionFrame()==0 &&
                                panels.activeSound()==nextVoice && journal.instructionTime()==elapsed+1,
                                "Recover the next speaker at frame zero across two restores");
                        restoring=false;
                    }
                    require(!game->objectivesChanged(),"A read objective must stay read after loading");
                    if(hadAlert)std::cout<<"ALERT "<<scene.originalFilename<<std::endl;
                    menu.prepareMissionObjectives(resumed,game->missionObjectives());
                    menu.play();
                    require(menu.windowTitle(false,false)==title && menu.difficulty()==position.difficulty &&
                            camera==game->cameraForTesting() && menu.preferences().completedMissions==progress,
                            "Preserve mission identity, camera, difficulty and unlocks");
                    std::cout<<"SAVE "<<scene.originalFilename<<std::endl;
                }
                require(scene.originalFilename==next.originalFilename,"Cancel and reopen retains the selected mission");
                for(bool paused:{false,true}) {
                    const auto title=menu.windowTitle(paused,paused);
                    auto mission=buttons.at(completed).label;
                    std::replace(mission.begin(),mission.end(),'\n',' ');
                    require(title.find(campaign.label)!=std::string::npos && title.find(mission)!=std::string::npos &&
                            title.find_first_of("\r\n")==std::string::npos,
                            "Window retains its campaign and mission during play and pause");
                }
                if(simulate) {
                    // Reuse the desktop session to catch state leaking between missions.
                    for(int difficulty:{1,2,3}) {
                        if(!game->initScenario(scene,&error,difficulty))
                            throw std::runtime_error(scene.originalFilename+" failed to initialize: "+error);
                        game->update(.075f,{});
                        game->render(renderer,960,544);
                        if(game->matchResult()>=0)
                            throw std::runtime_error(scene.originalFilename+" ended on the first update");
                        std::cout<<"START "<<scene.originalFilename<<" "<<difficulty<<std::endl;
                    }
                }
                const auto playingTitle=menu.windowTitle(false,false);
                const auto name=playingTitle.substr(0,playingTitle.find(" | "));
                auto checkOverlay=[&] {
                    const auto title=menu.windowTitle(false,false);
                    require(menu.overlay() && title.find(name+" | ")==0 && title.find("F3")==std::string::npos &&
                            title.find("B: actions")==std::string::npos,
                            "Overlays retain mission identity without advertising gameplay shortcuts");
                };
                menu.pause();
                checkOverlay();
                key(SDLK_ESCAPE);
                require(menu.playing() && menu.windowTitle(false,false)==playingTitle,"Resume restores gameplay title");
                menu.prepareMissionObjectives(scene,{{"Live trigger objective",false}});
                checkOverlay();
                const auto tabs=menu.buttons(false);
                if(tabs.size()>2) {
                    const auto before=objectiveBody();
                    for(size_t tab=2;tab<tabs.size();++tab) {
                        click(tabs[tab]);click(tabs[1]);
                        require(objectiveBody()==before,"Returning from hints must preserve the initial briefing");
                    }
                    key(SDLK_ESCAPE);
                    menu.showMissionObjectives({{"Live trigger objective",false}});
                    const auto active=objectiveBody();
                    require(active!=before,"Reopening objectives should show live tasks");
                    click(tabs[2]);
                    require(click(tabs[1])==Action::ReadObjectives && objectiveBody()==active,
                            "Return to active tasks and acknowledge their alert");
                    key(SDLK_ESCAPE);
                    menu.showMissionObjectives({{"Live trigger objective",true}});
                    require(objectiveBody()!=active,"Mark completed tasks in the live objectives");
                    if(!roundTrips) {
                        key(SDLK_ESCAPE);
                        std::vector<std::pair<std::string,bool>> tasks;
                        for(int i=1;i<=60;++i) tasks.emplace_back("Task "+std::to_string(i),false);
                        menu.showMissionObjectives(std::move(tasks));
                        const auto top=objectiveBody();
                        key(SDLK_PAGEDOWN);
                        const auto middle=objectiveBody();
                        require(top!=middle,"Page down moves through objectives");
                        key(SDLK_END);
                        const auto bottom=objectiveBody();
                        require(bottom!=middle,"End reaches the last tasks");
                        key(SDLK_PAGEDOWN);key(SDLK_PAGEUP);key(SDLK_PAGEDOWN);
                        require(objectiveBody()==bottom,"Clamp each scroll event at the last page");
                        key(SDLK_HOME);
                        require(objectiveBody()==top,"Home restores the first tasks");
                        auto scrollMouse=[&](Uint32 type,int y) {
                            SDL_Event e{};
                            e.type=type;
                            if(type==SDL_MOUSEMOTION) { e.motion.x=746; e.motion.y=y; }
                            else { e.button.button=SDL_BUTTON_LEFT; e.button.x=746; e.button.y=y; }
                            menu.event(e,false);
                        };
                        scrollMouse(SDL_MOUSEBUTTONDOWN,400);
                        scrollMouse(SDL_MOUSEBUTTONUP,400);
                        require(objectiveBody()==middle,"Scroll track advances one page");
                        key(SDLK_HOME);
                        scrollMouse(SDL_MOUSEBUTTONDOWN,95);
                        scrollMouse(SDL_MOUSEMOTION,540);
                        scrollMouse(SDL_MOUSEBUTTONUP,540);
                        require(objectiveBody()==bottom,"Drag beyond the track reaches the last task");
                        scrollMouse(SDL_MOUSEMOTION,90);
                        require(objectiveBody()==bottom,"Mouse release ends scrolling");
                        scrollMouse(SDL_MOUSEBUTTONDOWN,425);
                        SDL_Event lost{};lost.type=SDL_WINDOWEVENT;lost.window.event=SDL_WINDOWEVENT_FOCUS_LOST;
                        menu.event(lost,false);
                        scrollMouse(SDL_MOUSEMOTION,90);
                        require(objectiveBody()==bottom,"Focus loss cancels a drag");
                        scrollMouse(SDL_MOUSEBUTTONDOWN,425);
                        scrollMouse(SDL_MOUSEBUTTONUP,0);
                        require(objectiveBody()==top,"Dragging back restores the first task");
                        SDL_Event wheel{};wheel.type=SDL_MOUSEWHEEL;wheel.wheel.y=1;
                        wheel.wheel.direction=SDL_MOUSEWHEEL_FLIPPED;
                        menu.event(wheel,false);
                        require(objectiveBody()!=top,"Respect inverted scrolling");
                        wheel.wheel.direction=SDL_MOUSEWHEEL_NORMAL;
                        menu.event(wheel,false);
                        require(objectiveBody()==top,"Opposite wheel inputs cancel");
                    }
                    ++roundTrips;
                }
                key(SDLK_ESCAPE);
                require(menu.playing(),"Closing objectives resumes the mission");
                require(menu.recordCampaignVictory() && !menu.recordCampaignVictory(),"Single unlock");
                menu.finishGame(true);
                require(menu.screen()==Screen::Story,"Mission ending");
                key(completed%2?SDLK_KP_ENTER:SDLK_ESCAPE);
                require(menu.screen()==Screen::Missions,"Return to mission selector");
                // Compare immediate progression with reopening via the campaign list.
                key(SDLK_RETURN);
                swgb::Scenario automatic;
                require(menu.screen()==Screen::Difficulty && menu.loadMission(automatic,error),
                        "Victory focuses an unlocked card");
                key(SDLK_ESCAPE);
                key(SDLK_ESCAPE);
                require(menu.screen()==Screen::Campaigns,"Back returns to campaigns");
                key(SDLK_RETURN);
                require(menu.screen()==Screen::Missions,"Enter reopens the same campaign");
                key(SDLK_RETURN);
                swgb::Scenario resumed;
                require(menu.screen()==Screen::Difficulty && menu.loadMission(resumed,error) &&
                        resumed.originalFilename==automatic.originalFilename,
                        "Reopening a campaign retains the newly unlocked mission");
                key(SDLK_ESCAPE);
                if(!episode && i==5) {
                    menu.main();
                    key(SDLK_UP);key(SDLK_KP_ENTER);
                    require(menu.screen()==Screen::Missions,"Keyboard training shortcut");
                    key(SDLK_RETURN);
                    swgb::Scenario lesson;
                    require(menu.screen()==Screen::Difficulty && menu.loadMission(lesson,error) &&
                            lesson.originalFilename==resumed.originalFilename,
                            "Direct training and campaign lists resume the same lesson");
                    key(SDLK_ESCAPE);
                }
                ++completed;++total;
            }
            std::cout<<campaign.label<<" "<<completed<<" unlocks"<<std::endl;
            key(SDLK_ESCAPE);
        }
    }
    require(roundTrips>0,"No campaign objective tabs exercised");
    std::cout<<roundTrips<<" briefing round trips"<<std::endl;
    menu.main();
    trainingClick();
    checkTraining(7);
    require(total==57,"All 57 mission unlocks");
}
