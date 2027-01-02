// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "../../engine/assets.h"
#include "../../engine/game.h"
#include "../../engine/classic_hud_layout.h"
#include "../../engine/skirmish_text.h"
#include "../../engine/font_atlas.h"
#include <SDL.h>
#include <stdexcept>
#include <algorithm>
#include <array>
#include <sstream>
#include <string_view>
#include <fstream>
#include <functional>
#include "native_text.h"
#include "preferences.h"
#include "hotkey_sdl.h"
#include "local_chat.h"
#include "campaign_menu.h"
#include "campaign_position.h"
#include <zlib.h>
#include "../../core/language_strings.h"
#include "../../core/scenario.h"

namespace desktop {
// Positive means wheel up. Clamp before reversing so even INT_MIN is safe.
inline int wheelSteps(const SDL_MouseWheelEvent &wheel,int limit=1) {
    const int steps=std::clamp(int(wheel.y),-limit,limit);
    return wheel.direction==SDL_MOUSEWHEEL_FLIPPED ? -steps : steps;
}
inline bool isEnterKey(SDL_Keycode key) { return key==SDLK_RETURN || key==SDLK_KP_ENTER; }
enum class Screen { Launcher, Main, SinglePlayer, Campaigns, Missions, Difficulty, Story, Setup, SetupError, Options, Keys, Help, About, Credits, Playing, Objectives, Chat, Diplomacy, Technology, Pause, Resign, Restart, Load, Achievements, Files };
enum class Action { None, Start, Quit, Mute, Resign, Volume, SaveSettings, SaveMatch, LoadMatch, LocalMessage, ReadObjectives, PreviewTree, WriteFile, ReadFile, DeleteFile };
struct Button { SDL_Rect rect; std::string label; int command; bool enabled = true; SDL_Point caption{}; };

// Keep producer and construction shortcuts in profile order for dispatch and help.
using GridCommand=swgb::Game::HudShortcut;
inline constexpr GridCommand contextCommands[]={
    GridCommand::ReturnToWork,GridCommand::TrainMedic,GridCommand::TrainProbot,
    GridCommand::Alarm,GridCommand::TrainWorker,
    GridCommand::PlaceNursery,GridCommand::PlaceCarbon,GridCommand::PlaceCenter,GridCommand::PlaceFarm,
    GridCommand::PlaceFood,GridCommand::PlaceMonument,GridCommand::PlaceNova,GridCommand::PlaceOre,
    GridCommand::PlacePower,GridCommand::PlacePrefab,GridCommand::PlaceResearch,GridCommand::PlaceSpaceport,
    GridCommand::PlaceWarCenter,GridCommand::PlaceAirbase,GridCommand::PlaceFortress,GridCommand::PlaceHeavy,
    GridCommand::PlaceTemple,GridCommand::PlaceMech,GridCommand::PlaceShipyard,GridCommand::PlaceTroops,
    GridCommand::PlaceAntiAir,GridCommand::PlaceGate,GridCommand::PlaceLightWall,GridCommand::PlaceSentry,
    GridCommand::PlaceShield,GridCommand::PlaceTurret,GridCommand::PlaceWall,
    GridCommand::TrainAirDestroyer,GridCommand::TrainCruiser,GridCommand::TrainDestroyer,GridCommand::TrainFrigate,
    GridCommand::TrainTransport,GridCommand::TrainTrawler,GridCommand::TrainAirTransport,GridCommand::TrainAWing,
    GridCommand::TrainBomber,GridCommand::TrainFighter,GridCommand::TrainAirTrooper,GridCommand::TrainGrenadier,
    GridCommand::TrainMounted,GridCommand::TrainTrooper,GridCommand::TrainAssaultMech,GridCommand::TrainMechDestroyer,
    GridCommand::TrainScout,GridCommand::TrainStrikeMech,GridCommand::TrainAntiAir,GridCommand::TrainArtillery,
    GridCommand::TrainPummel,GridCommand::PlaceAqua,GridCommand::MoreBuildings,
    GridCommand::TrainPadawan,GridCommand::TrainMaster,GridCommand::TrainFreighter,
    GridCommand::BoxFormation,GridCommand::LineFormation,GridCommand::StaggeredFormation,GridCommand::FlankFormation,
    GridCommand::Patrol,GridCommand::Guard,GridCommand::Follow,GridCommand::Aggressive,GridCommand::Defensive,GridCommand::StandGround,GridCommand::Passive,
    GridCommand::TrainCannon,GridCommand::TrainUnique,GridCommand::TrainBountyHunter,GridCommand::TrainAirCruiser,
    GridCommand::QueueFarm,GridCommand::TrainPowerDroid,GridCommand::TrainNexu,GridCommand::TrainReek,GridCommand::TrainAcklay
};

// Desktop navigation uses the original installed art; no game assets are bundled.
class Menu {
    swgb::Renderer &renderer_;
    swgb::ResourceSet interfaceResources_;
    CampaignArt campaignArt_{renderer_,interfaceResources_};
    std::string campaignDirectory_;
    std::array<std::string,8> campaignPaths_;
    bool episodeII_=false, difficultyList_=false, trainingAvailable_=false;
    int confederacyMissions_=0;
    int campaign_=0, mission_=0, difficulty_=3, savedDifficulty_=3;
    std::unique_ptr<swgb::CpxArchive> archive_;
    std::array<int,8> completed_{};
    std::filesystem::path progressPath_;
    Screen errorReturn_=Screen::Setup;

    std::array<std::string,3> missionText_;
    std::vector<std::pair<std::string,bool>> activeObjectives_, objectiveLines_;
    int objectiveTab_=0, objectiveScroll_=0, objectiveDrag_=-1;
    bool initialObjectives_=true, objectiveBold_=true;
    int objectivePixels_=13, pausePixels_=28;
    bool pauseBold_=true;
    CampaignStory story_;
    uint32_t storyTailMs_=0;
    bool beginStory(bool ending) {
        const std::string prefix=episodeII_?"1":"x";
        const std::string slot=std::to_string(campaign_);
        const std::string track=prefix+"c"+slot+"s"+std::to_string(mission_)+(ending?"_end":"_beg");
        const auto dir=campaignDirectory_+"/Media";
        try {
            story_.load(campaignFile(dir,track+".mm"));
            campaignArt_.loadBriefing(dir,prefix+"backgrd"+slot,track,story_);
            storyTailMs_=0;story_.ending=ending;set(Screen::Story);return true;
        } catch(const std::runtime_error &error) {
            std::fprintf(stderr,"Briefing %s: %s\n",track.c_str(),error.what());
            campaignArt_.closeBriefing();return false;
        }
    }
    bool refreshProgress() {
        if(progressPath_.empty()) return false;
        Preferences latest;
        const auto state=loadPreferences(progressPath_,latest);
        if(state!=PreferencesState::Loaded && state!=PreferencesState::Recovered) return false;
        // A victory may still be pending a retry here. Take only new unlocks
        // from the other window, leaving this window's options intact.
        latest.mergeProgress(preferences());
        if(completed_==latest.completedMissions) return false;
        completed_=latest.completedMissions;
        return true;
    }
    void focusCampaignCard(int requested) {
        // Use the available card IDs. The last mission has no successor.
        int best=0;
        const auto cards=campaignButtons();
        for(size_t i=0;i<cards.size();++i) {
            const int slot=cards[i].command-CampaignChoice;
            if(cards[i].enabled && slot>best && slot<=requested && slot<=12) {
                focus_=int(i);
                best=slot;
            }
        }
    }
    void returnToMissions(bool won) {
        const int previous=mission_;
        mission_=0;
        set(Screen::Missions);
        focusCampaignCard(previous+(won?1:0));
    }
    Action finishStory() {
        campaignArt_.closeBriefing();
        if(story_.ending) {returnToMissions(true);return Action::None;}
        play();return Action::Start;
    }
    int campaignIndex() const { return episodeII_?5+campaign_ : campaign_==8?5:campaign_-1; }
    bool campaignLocked(int slot) const {
        return episodeII_ && slot==2 && (confederacyMissions_==0 || completed_[6]<confederacyMissions_);
    }
    static int campaignString(bool episodeII,int slot) {return (episodeII?35128:35228)+30*(slot-1);}
    int campaignString(int slot) const {return campaignString(episodeII_,slot);}
    void showCampaigns(int slot) {
        try {
            if(slot) {
                std::string error;
                auto archive=swgb::CpxArchive::open(campaignPaths_.at(size_t(slot-1)),&error);
                if(!archive) throw std::runtime_error(error);
                campaignArt_.load(episodeII_,slot);
                archive_=std::move(archive);
            } else {
                campaignArt_.load(episodeII_,0);
                archive_.reset();
                campaignPaths_={};
                for(const auto &item:campaignArt_.slots) {
                    const auto name=(episodeII_?"1CAM":"XCAM")+std::to_string(item.index)+(episodeII_?".cp1":".cpx");
                    campaignPaths_.at(size_t(item.index-1))=campaignFile(campaignDirectory_,name);
                    if(episodeII_ && item.index==1) {
                        auto first=swgb::CpxArchive::open(campaignPaths_[0]);
                        confederacyMissions_=first?int(first->entries().size()):0;
                    }
                }
            }
            const int previous=screen_==Screen::Missions?campaign_:0;
            campaign_=slot;mission_=0;difficultyList_=false;
            set(slot?Screen::Missions:Screen::Campaigns);
            if(slot) focusCampaignCard(completed_[campaignIndex()]+1);
            else if(previous) focusCampaignCard(previous);
        } catch(const std::runtime_error &error) {
            archive_.reset();campaign_=mission_=0;
            showStartError(error.what(),Screen::SinglePlayer);
        }
    }
    std::vector<Button> campaignButtons() const {
        if(screen_==Screen::Difficulty) return {
            {{243,463,152,34},original(4001),Play},{{407,463,152,34},original(9275),Back},
            {{175,173,447,39},original(20670),DifficultyChoice+3},{{175,243,447,39},original(20671),DifficultyChoice+2},
            {{175,313,447,39},original(20672),DifficultyChoice+1}};
        std::vector<Button> result;
        for(const auto &slot:campaignArt_.slots) {
            const bool available=screen_==Screen::Campaigns ?
                !campaignPaths_[size_t(slot.index-1)].empty() :
                size_t(slot.index)<=archive_->entries().size() && slot.index<=completed_[campaignIndex()]+1;
            if(available) result.push_back({slot.picture,original(screen_==Screen::Campaigns?
                campaignString(slot.index):campaignString(campaign_)+slot.index),CampaignChoice+slot.index,screen_!=Screen::Campaigns || !campaignLocked(slot.index)});
        }
        result.push_back({{0,6,184,39},original(campaign_?11251:11241),Back});
        result.push_back({{775,1,24,24},"",Back});
        if(screen_==Screen::Missions) {
            result.push_back({{606,475,135,25},original(11216+difficulty_),ChooseDifficulty});
            if(difficultyList_) {
                // Keep keyboard and pointer navigation inside the popup.
                for(auto &button:result) button.enabled=false;
                for(int i=0;i<3;++i)
                    result.push_back({{606,501+i*20,129,20},original(11219-i),DifficultyChoice+3-i});
            }
        }
        return result;
    }
    enum class TextRole { Screen, Caption, Credits, Files };
    int lineWidth(const std::string &line,int pixels,bool bold,TextRole role=TextRole::Screen) {
#ifdef __APPLE__
        if(role==TextRole::Caption)return captionText_.width(line,pixels,bold);
        // Credits are wrapped at startup while the launcher is active.
        if(role==TextRole::Credits || role==TextRole::Files)return pauseButtonText_.width(line,pixels,bold,true);
        if(confirming() || screen_==Screen::Setup || screen_==Screen::Diplomacy || screen_==Screen::Chat || screen_==Screen::Keys || (screen_==Screen::Options && overlay()) || screen_==Screen::About || screen_==Screen::Credits || screen_==Screen::Achievements || screen_==Screen::Technology)return pauseButtonText_.width(line,pixels,bold,true);
        return (screen_==Screen::Objectives?objectiveText_:nativeText_).width(line,pixels,bold);
#else
        int width=0;
        for(unsigned char c:line) if(c>=32 && c<=126) width+=swgb::font::faces[2].glyphs[c-32].advance;
        return width;
#endif
    }
    template<typename Emit>
    void wrapText(const std::string &value,int width,int pixels,bool bold,Emit emit,TextRole role=TextRole::Screen) {
        std::istringstream paragraphs(value);std::string paragraph;
        while(std::getline(paragraphs,paragraph)) {
            if(screen_==Screen::Objectives) {
                if(!paragraph.empty() && paragraph.back()=='\r') paragraph.pop_back();
                size_t start=0,end=0;
                while(end<paragraph.size()) {
                    const auto word=paragraph.find_first_not_of(" \t",end);
                    if(word==std::string::npos) break;
                    auto next=paragraph.find_first_of(" \t",word);
                    if(next==std::string::npos) next=paragraph.size();
                    if(end>start && (next-start>512 || lineWidth(paragraph.substr(start,next-start),pixels,bold,role)>width)) {
                        emit(paragraph.substr(start,end-start));start=word;
                    }
                    // A localized objective can have no word separators.
                    // Measure bounded UTF-8 prefixes and keep the remainder
                    // for the next line, including its completion marker.
                    if(start>=end) {
                        while(start<next) {
                            const auto remaining=std::string_view(paragraph).substr(start,next-start);
                            size_t cut=start+panelCell(remaining,width,bold,"",pixels).size();
                            if(cut==start) {
                                do { ++cut; } while(cut<next && (paragraph[cut]&0xc0)==0x80);
                            }
                            if(cut==next)break;
                            emit(paragraph.substr(start,cut-start));
                            start=cut;
                        }
                    }
                    end=next;
                }
                emit(paragraph.substr(start,end-start));continue;
            }
            std::istringstream words(paragraph);std::string word,line;
            while(words>>word) {
                const auto next=line.empty()?word:line+" "+word;
                if(!line.empty() && lineWidth(next,pixels,bold,role)>width) {emit(line);line=word;} else line=next;
            }
            emit(line);
        }
    }
    void campaignText(const std::string &value,SDL_Rect box,int pixels,bool bold,bool center=false,
                      std::array<uint8_t,3> color={255,255,255},int advance=0,bool shadowed=true,bool clipToRow=false,
                      TextRole role=TextRole::Screen) {
        const bool options=screen_==Screen::Options && overlay();
        if(options && pixels==13)pixels=12;
        if(!advance)advance=options && pixels==12?18:pixels+(screen_==Screen::Story?3:5);
        int y=box.y;
        wrapText(value,box.w,pixels,bold,[&](const std::string &line) {
            if(y+pixels>box.y+box.h) return;
            const int x=box.x+(center?(box.w-lineWidth(line,pixels,bold,role))/2:0);
#ifdef __APPLE__
            const bool indexed=screen_==Screen::Story || screen_==Screen::Objectives;
            if(role!=TextRole::Files && (screen_==Screen::About || screen_==Screen::Credits || screen_==Screen::Achievements || screen_==Screen::Technology)) {
                // Achievements uses a one-pixel lower-left shadow for
                // white titles, names and help, but plain colored values.
                const bool shadow=shadowed && screen_==Screen::Achievements && color==std::array<uint8_t,3>{255,255,255};
                pauseButtonText_.drawColored(line,x,y,color[0],color[1],color[2],pixels,bold,1,shadow,-1,true);
            }
            else if(role==TextRole::Files || options || screen_==Screen::Setup || screen_==Screen::Keys || screen_==Screen::Chat || screen_==Screen::Diplomacy)
                pauseButtonText_.drawColored(line,x,y,color[0],color[1],color[2],pixels,bold,1,shadowed,-1,true,
                                             clipToRow?box.y+box.h:-1);
            else {
                auto &font=role==TextRole::Caption ? captionText_ :
                           screen_==Screen::Objectives ? objectiveText_ : nativeText_;
                font.drawColored(line,x,y,color[0],color[1],color[2],pixels,bold,1,!indexed,1,indexed);
            }
#else
            text(line,float(x),float(y));
#endif
            y+=advance;
        },role);
    }
    void campaignCaption(const std::string &value,SDL_Rect box,bool center=false,
                         std::array<uint8_t,3> color={255,255,255},int pixels=0) {
        campaignText(value,box,pixels?pixels:captionPixels_,captionBold_,center,color,0,true,false,TextRole::Caption);
    }
    std::vector<Button> objectiveButtons() const {
        const int x=(width()-607)/2,y=(height()-523)/2;
        std::vector<Button> controls={{{x+421,y+450,145,30},original(4001),Resume}};
        constexpr int labels[]={10910,10912,10913};
        if(!missionText_[1].empty() || !missionText_[2].empty()) {
            for(int i=0;i<3;++i) if(i==0 || !missionText_[i].empty())
                controls.push_back({{x+59+i*118,y+430,118,64},original(labels[i]),ObjectiveTab+i});
        }
        return controls;
    }
    int objectivePageSize() const { return 359/(objectivePixels_+6); }
    int lastObjectivePage() const { return std::max(0,int(objectiveLines_.size())-objectivePageSize()); }
    SDL_Rect objectiveTrack() const { return {(width()-607)/2+563,(height()-523)/2+80,15,342}; }
    SDL_Rect objectiveThumb() const {
        const auto track=objectiveTrack();
        const int page=objectivePageSize(),last=lastObjectivePage();
        const int h=std::max(20,track.h*page/(page+last));
        return {track.x,track.y+((track.h-h)*objectiveScroll_+last/2)/std::max(1,last),track.w,h};
    }
    bool scrollObjectives(const SDL_Event &event) {
        const int last=lastObjectivePage();
        if(!last) return false;
        const auto track=objectiveTrack(),thumb=objectiveThumb();
        if(event.type==SDL_WINDOWEVENT && event.window.event==SDL_WINDOWEVENT_FOCUS_LOST)
            objectiveDrag_=-1;
        if(event.type==SDL_MOUSEBUTTONDOWN && event.button.button==SDL_BUTTON_LEFT) {
            SDL_Point point{event.button.x,event.button.y};
            if(!SDL_PointInRect(&point,&track)) return false;
            hovered_=pressed_=-1;
            if(SDL_PointInRect(&point,&thumb)) objectiveDrag_=point.y-thumb.y;
            else objectiveScroll_=std::clamp(objectiveScroll_+(point.y<thumb.y?-1:1)*objectivePageSize(),0,last);
            return true;
        }
        if(objectiveDrag_<0) return false;
        const bool released=event.type==SDL_MOUSEBUTTONUP && event.button.button==SDL_BUTTON_LEFT;
        if(event.type!=SDL_MOUSEMOTION && !released) return false;
        const int y=released?event.button.y:event.motion.y;
        const int travel=track.h-thumb.h;
        const int offset=y-track.y-objectiveDrag_;
        // Long briefings can map several lines to the same thumb pixel.
        if(offset!=thumb.y-track.y)
            objectiveScroll_=(std::clamp(offset,0,travel)*last+travel/2)/travel;
        if(released) objectiveDrag_=-1;
        return true;
    }
    void selectObjectiveTab(int tab) {
        objectiveDrag_=-1;
        objectiveTab_=tab;
        objectiveScroll_=0;
        auto &lines=objectiveLines_;
        lines.clear();
        const int font=objectivePixels_;
        lines.emplace_back("",false);
        if(objectiveTab_==0 && !initialObjectives_ && !activeObjectives_.empty()) {
            for(const auto &row:activeObjectives_) {
                wrapText(row.first,495,font,objectiveBold_,[&](const auto &line){lines.emplace_back(line,row.second);});
                lines.emplace_back("",false);
            }
        } else {
            wrapText(missionText_[objectiveTab_],495,font,objectiveBold_,[&](const auto &line){lines.emplace_back(line,false);});
        }
    }
    void renderObjectives() {
        const int x=(width()-607)/2,y=(height()-523)/2;
        image(campaignArt_.objectiveFrame(),x+4,y+5);
        constexpr int labels[]={10910,10912,10913};
        campaignText(original(labels[objectiveTab_]),{x+40,y+21,516,37},27,true,true);
        const auto &lines=objectiveLines_;
        const int font=objectivePixels_,step=font+6,visible=objectivePageSize();
        for(int i=0;i<visible && i+objectiveScroll_<int(lines.size());++i) {
            const auto &[line,done]=lines[i+objectiveScroll_];
            if(line.empty()) continue;
            const int top=y+67+step*i;
            campaignText(line,{x+46,top,503,step},font,objectiveBold_);
            if(done) renderer_.fillRect(x+46,top+font/2+1,lineWidth(line,font,objectiveBold_),1,255,255,255,255);
        }
        if(lastObjectivePage()>0) {
            const auto track=objectiveTrack(),thumb=objectiveThumb();
            renderer_.fillRect(track.x,track.y,track.w,track.h,0,10,19,255);
            renderer_.fillRect(thumb.x,thumb.y,thumb.w,thumb.h,30,73,112,255);
            bevel(thumb,campaignArt_.objectiveBevel,objectiveDrag_>=0);
        }
        const auto controls=objectiveButtons();
        for(size_t i=0;i<controls.size();++i) {
            const auto &b=controls[i];const auto &r=b.rect;
            if(b.command==Resume) {
                for(int line=1;line<r.h-1;++line) {
                    const bool rule=line%5==1;
                    renderer_.fillRect(r.x+1,r.y+line,r.w-2,1,0,rule?0:37,rule?0:41,255);
                }
                bevel(r,campaignArt_.objectiveBevel,pressed_==int(i) && hovered_==pressed_);
                campaignText(b.label,{r.x,r.y+3,r.w,25},19,false,true,
                    focus_==int(i)?std::array<uint8_t,3>{110,166,235}:std::array<uint8_t,3>{255,255,255});
            } else {
                const int tab=b.command-ObjectiveTab;
                image(campaignArt_.objectiveTab(tab,tab==objectiveTab_),r.x+7,r.y+14);
                campaignText(b.label,{r.x+1,r.y+24,r.w,20},12,true,true);
            }
        }
    }
    void bevel(SDL_Rect r,const std::array<swgb::Rgba,6> &colors,bool pushed) {
        for(int edge=0;edge<3;++edge) {
            const auto &top=colors[edge];
            const auto &bottom=colors[5-edge];
            const int inset=pushed && edge==2?1:0;
            renderer_.fillRect(r.x+1+edge-inset,r.y+edge,r.w-1-2*edge+inset,1,top.r,top.g,top.b,255);
            renderer_.fillRect(r.x+r.w-1-edge,r.y+1+edge,1,r.h-2-2*edge+inset,top.r,top.g,top.b,255);
            if(!pushed || edge<2) {
                renderer_.fillRect(r.x+edge,r.y+r.h-1-edge,r.w-2*edge,1,bottom.r,bottom.g,bottom.b,255);
                renderer_.fillRect(r.x+edge,r.y+edge,1,r.h-1-2*edge,bottom.r,bottom.g,bottom.b,255);
            }
        }
    }
    std::string setupHint(int command) const {
        // A highlighted choice previews its own setting until accepted.
        switch(setupOpen_ ? setupOpen_ : command) {
        case Play: case Victory: {
            const bool conquest=command==Conquest || (command!=CommandCenter && conquest_);
            auto goal=swgb::skirmishObjective(conquest,[&](int id) -> const std::string & {
                return strings_.get(id);
            });
            if(command==Play && !strings_.get(30207).empty()) return strings_.get(30207)+"\n"+goal;
            return goal;
        }
        case SetupTree: return strings_.get(30214);
        case ResetSetup: return strings_.get(30279);
        case HumanCiv: case AiCiv: return strings_.get(30546);
        case SetupDifficulty: return strings_.get(30269);
        case StartingAge: return strings_.get(30257);
        case Resources: return strings_.get(30258);
        case Population: return strings_.get(30271);
        case Location:
            if(command==AridMap || (command==Location && aridMap_)) return strings_.get(30110);
            return original(13562)+" - "+original(10621)+" (64 x 64)\n"+original(13514)+" - 4 x 1200";
        case RevealMap: {
            const bool explored=command==RevealExplored || (command==RevealMap && initiallyExplored_);
            return original(9724)+" - "+original(explored?9756:9755);
        }
        case Back: return original(9306)+" - "+original(9500);
        default: return {};
        }
    }
    void renderMenuHint(int command) {
        // The narrow panel below the main hologram is shared with Single Player.
        // Skip descriptions that advertise controls the desktop port lacks.
        int id=0;
        switch(command) {
        case MusicDown: case MusicUp: id=31150;break;
        case EffectsDown: case EffectsUp: id=31151;break;
        case SlowerScroll: case FasterScroll: id=31153;break;
        case SinglePlayer: id=31000;break;
        case Training: id=31003;break;
        case Quit: id=31009;break;
        case EpisodeCampaigns: id=31029;break;
        case ClassicCampaigns: id=31030;break;
        default: return;
        }
        auto hint=strings_.get(id);
        // Original language files use paired toggle tags around the game title.
        for(auto tag=hint.find("<i>");tag!=std::string::npos;tag=hint.find("<i>",tag))
            hint.erase(tag,3);
        campaignCaption(hint,{405,510,367,74});
    }
    void renderCampaign() {
        image(campaignArt_.picture(),0,0);
        const auto controls=campaignButtons();
        int highlighted=-1;
        if(screen_==Screen::Difficulty) highlighted=CampaignChoice+mission_;
        else if(focus_>=0 && focus_<int(controls.size())) highlighted=controls[size_t(focus_)].command;
        const int title=campaign_?(campaign_==8?35446:campaignString(campaign_)+17):11242;
        campaignText(original(title),{235,9,335,40},27,true,true);
        campaignText(original(campaign_?11251:11241),{1,15,181,25},17,false,true,
                     highlighted==Back?campaignArt_.focus:std::array<uint8_t,3>{255,255,255});
        campaignText("X",{778,3,18,17},13,false,true);
        if(!campaign_) renderer_.fillRect(47,451,706,127,0,0,0,uint8_t(std::clamp(campaignArt_.shadePercent,0,100)*255/100));
        for(const auto &slot:campaignArt_.slots) {
            const bool available=campaign_ ? size_t(slot.index)<=archive_->entries().size() && slot.index<=completed_[campaignIndex()]+1 :
                !campaignPaths_[size_t(slot.index-1)].empty();
            if(!available) continue;
            const bool focused=highlighted==CampaignChoice+slot.index;
            const int state=focused && (campaign_ || !campaignLocked(slot.index))?(pressed_>=0 && pressed_==hovered_?3:1):0;
            image(campaignArt_.picture(4*(slot.index-1)+1+state),slot.picture.x,slot.picture.y);
            const int id=campaign_?campaignString(campaign_)+slot.index:campaignString(slot.index);
            campaignCaption(original(id),slot.caption,true);
            if(!campaign_ && focused) campaignCaption(strings_.get(id+1000),{51,451,700,128});
        }
        if(!campaign_) return;
        campaignText(original(20669),{601,450,141,25},17,false,true);
        campaignCaption(original(11216+difficulty_),{613,477,109,20});
        if(difficultyList_ && screen_==Screen::Missions) {
            for(int i=0;i<3;++i) {
                renderer_.fillRect(607,501+20*i,128,20,20,16,16,255);
                campaignCaption(original(11219-i),{614,503+20*i,119,20},false,
                             highlighted==DifficultyChoice+3-i?campaignArt_.focus:std::array<uint8_t,3>{255,255,255});
            }
        }
        if(screen_!=Screen::Difficulty) return;
        image(campaignArt_.dialog(),152,101);
        campaignText(original(20669),{179,110,442,41},27,true,true);
        for(int i=0;i<3;++i) {
            image(campaignArt_.button(difficulty_==3-i?2:0),175,173+70*i);
            bevel({175,173+70*i,39,39},campaignArt_.bevel,false);
            campaignCaption(original(20670+i),{223,182+70*i,395,45},false,
                         focus_==i+2?campaignArt_.focus:std::array<uint8_t,3>{255,255,255});
        }
        campaignCaption(original(20673),{184,375,438,65});
        for(size_t i=0;i<2;++i) {
            const auto &b=controls[i];const auto &r=b.rect;
            renderer_.fillRect(r.x,r.y,r.w,r.h,0,0,0,255);
            bevel(r,campaignArt_.bevel,pressed_==int(i) && hovered_==pressed_);
            campaignText(b.label,{r.x,r.y+5,r.w,28},17,true,true,
                focus_==int(i)?campaignArt_.focus:std::array<uint8_t,3>{255,255,255});
        }
    }

    swgb::LanguageStrings strings_;
    std::array<uint8_t,3> mainFocus_, setupFocus_, pauseFocus_, optionsFocus_, confirmationFocus_;
    std::array<swgb::Rgba,6> mainBevel_{},setupBevel_{},pauseBevel_{},optionsBevel_{},confirmationBevel_{};
    int captionPixels_=11, buttonPixels_=15, dialogPixels_=17;
    bool captionBold_=true, buttonBold_=false, dialogBold_=false;
    const std::string &original(int id) const {
        const auto &value=strings_.get(id);
        if(value.empty()) throw std::runtime_error("Missing interface string: "+std::to_string(id));
        return value;
    }
    std::string singleLineOriginal(int id) const {
        auto value=original(id);std::replace(value.begin(),value.end(),'\n',' ');return value;
    }
#ifdef __APPLE__
    NativeText nativeText_;
    NativeText captionText_{renderer_};
    NativeText buttonText_{renderer_};
    NativeText pauseButtonText_{renderer_,true};
    NativeText pauseCaptionText_{renderer_,true};
    NativeText objectiveText_{renderer_,true};
#endif
    struct SidebarArt { int frame,x,y; swgb::Texture *texture=nullptr; };
    std::array<SidebarArt,9> sidebar_{{
        {49,2,6},{18,75,91},{22,275,85},{30,12,190},{34,275,190},
        {10,12,345},{14,194,357},{26,159,518},{46,0,541}
    }};
    static constexpr SDL_Rect singlePanelBox{441,92,324,272};
    swgb::Texture *singlePanel_=nullptr;
    swgb::Texture *background_ = nullptr, *launcher_ = nullptr, *font_ = nullptr, *button_ = nullptr, *focused_ = nullptr, *setup_ = nullptr, *diplomacyArt_ = nullptr, *chatArt_ = nullptr, *largeChatArt_ = nullptr, *pauseArt_ = nullptr, *confirmationArt_ = nullptr, *optionsArt_ = nullptr, *keyArt_ = nullptr, *singleHighlight_ = nullptr, *optionsHighlight_ = nullptr, *singlePressed_ = nullptr, *optionsPressed_ = nullptr;
    swgb::Texture *trainingHighlight_=nullptr, *trainingPressed_=nullptr;
    Screen screen_ = Screen::Launcher, return_ = Screen::Launcher;
    int focus_ = 0, pressed_ = -1, hovered_ = -1, music_ = 100, effects_ = 100;
    swgb::Texture *setupArrow_=nullptr,*setupTreeIcon_=nullptr;
    std::array<swgb::Texture*,3> sliderSprites_{},keyScrollSprites_{};
    int sliderDrag_=-1, sliderGrip_=0;
    // The F10 scrollbar has 100 positions while the saved mixer has 101
    // levels. A run of arrow clicks from silence starts at stop 99.
    bool musicFromSilent_=false;
    swgb::Texture *selectedRadio_=nullptr;
    std::array<swgb::Texture*,2> chatMuteSprites_{};
    int matchSize_=0,pendingSize_=0;
    int speed_=1,pendingSpeed_=1;
    bool clockVisible_=false;
    bool audioTaunts_=true,pendingTaunts_=true;
    bool oneClickGarrison_=false,pendingGarrison_=false;
    bool friendOrEnemyColors_=false,pendingColors_=false;
    static constexpr int detailModes[]={3,2,0};
    int terrainDetail_=3,pendingDetail_=3;
    bool twoButtonMouse_=true,pendingTwoButton_=true;
    std::string resolutionLabel(int index) const {
        const auto &size=matchSizes[index];
        return size.label && !strings_.get(size.label).empty()?singleLineOriginal(size.label):
            std::to_string(size.width)+" x "+std::to_string(size.height);
    }
    int scrollDelay_=swgb::CameraScroll::normal, savedScrollDelay_=swgb::CameraScroll::normal;
    int savedMusic_ = 100, savedEffects_ = 100;
    bool initiallyExplored_ = false, conquest_=true, aridMap_=false;
    static constexpr int errorPageSize=9;
    std::vector<std::string> errorLines_;
    int errorScroll_=0;
    void showStartError(const std::string &message,Screen back) {
        errorReturn_=back;
        set(Screen::SetupError);
        errorScroll_=0;
        errorLines_.clear();
        // Filenames can be wider than the panel. Split only between UTF-8
        // characters and bound the size of temporary CoreText labels.
        auto fits=[&](const std::string &s) {
            return s.size()<=512 && lineWidth(s,captionPixels_,captionBold_,TextRole::Caption)<=570;
        };
        std::istringstream words(message);
        std::string word,line;
        while(words>>word) {
            if(!line.empty()) {
                if(word.size()<=512 && fits(line+" "+word)) {line+=" "+word;continue;}
                errorLines_.push_back(line);
            }
            size_t start=0;
            while(start<word.size()) {
                size_t end=std::min(start+512,word.size());
                while(true) {
                    while(end>start && end<word.size() && (word[end]&0xc0)==0x80) --end;
                    if(end==start) {
                        do { ++end; } while(end<word.size() && (word[end]&0xc0)==0x80);
                        line=word.substr(start,end-start);
                        break;
                    }
                    line=word.substr(start,end-start);
                    if(fits(line)) break;
                    end=start+(end-start)/2;
                }
                start=end;
                if(start<word.size()) errorLines_.push_back(line);
            }
        }
        if(!line.empty()) errorLines_.push_back(line);
    }
    static constexpr int setupChoiceStart=14, SetupDifficulty=3200, SkirmishLevel=3210, StartingAge=62, AgeChoice=3100, Resources=63, ResourceChoice=3000, SetupTree=64, ResetSetup=65, TwoButtonMouse=66, FriendOrEnemyColors=67, OneClickGarrison=68, AudioTaunts=69, SpeedChoice=70, DetailChoice=73, ResolutionChoice=80, NextResolution=90;
    // A default action can receive Enter before any help is requested.
    bool setupHelp_=false;
    int resourceTier_=0,startingAge_=2,skirmishDifficulty_=2,setupParent_=0;
    std::string ageLabel(int age) const {return original(age?4199+age:4327);}
    std::string resourceLabel(int tier) const {return original(tier?9735+tier:4327);}
    int setupOpen_=0, humanCiv_=1, aiCiv_=3, populationLimit_=75;
    static constexpr int Back = 0, Play = 1, Setup = 2, Options = 3, Help = 4,
                         Quit = 5, Mute = 6, Resume = 7, Resign = 8, Confirm = 9, MusicDown = 10, MusicUp = 11, EffectsDown = 12, EffectsUp = 13, SinglePlayer = 14, Restart = 15, ConfirmRestart = 16, ApplyOptions = 17, RevealMap = 18, RevealStandard = 19, RevealExplored = 20, HumanCiv = 21, AiCiv = 22, Population = 23, Victory = 24, Conquest = 25, CommandCenter = 26, Location = 27, CustomMap = 28, AridMap = 29, ClassicCampaigns=30, EpisodeCampaigns=31, ChooseDifficulty=32, ObjectiveTab=33, SaveMatch=ObjectiveTab+3, LoadMatch=SaveMatch+1, Training=LoadMatch+1, ConfirmLoad=Training+1, SlowerScroll=ConfirmLoad+1, FasterScroll=SlowerScroll+1, PreviousTree=91, NextTree=92, TreeSelector=93, TreeChoice=200, CampaignChoice=100, DifficultyChoice=120, CivChoice = 1000, PopulationChoice = 2000;
    static std::array<SDL_Rect,3> optionActions(SDL_Point o) {
        return {{{o.x+449,o.y+280,160,30},{o.x+159,o.y+382,170,30},{o.x+349,o.y+382,170,30}}};
    }
    swgb::Texture *sprite(swgb::Slp &slp, const swgb::Palette &palette, int frame, int sheetId=0, bool saving=false) {
        swgb::SlpImage img; std::string error;
        if (!slp.decode(frame, img, &error)) throw std::runtime_error(error);
        // F10 shades only the blue button interiors. Keep the original
        // scanlines and the panel between buttons intact.
        const auto shade=[&](SDL_Rect r,int source=199,int target=97) {
            for(int y=r.y+3;y<std::min(img.height,r.y+r.h-3);++y)
                for(int x=r.x+3;x<std::min(img.width,r.x+r.w-3);++x) {
                    const size_t i=size_t(y)*img.width+x;
                    if(img.kind[i]==swgb::PX_COLOR && img.index[i]==source)img.index[i]=uint8_t(target);
                }
        };
        // Achievements shades the two exposed bevel bands under the X
        // using palette 50531. The center retains the panel artwork.
        if(sheetId==50149) {
            shade(resultClose,10,144);
            shade(resultClose,152,94);
        }
        if(sheetId==50028 || sheetId==50032 || sheetId==50103 || sheetId==50104 || sheetId==53233) {
            // These sheets shade the panel artwork once, in indexed color.
            // Quantize half intensity to the installed sheet palette.
            std::array<uint8_t,256> dim{};
            for(int i=0;i<256;++i) {
                const auto color=palette[i];
                int best=3*256*256;
                for(int j=0;j<256;++j) {
                    const auto candidate=palette[j];
                    const int dr=(color.r+1)/2-candidate.r;
                    const int dg=(color.g+1)/2-candidate.g;
                    const int db=(color.b+1)/2-candidate.b;
                    const int distance=dr*dr+dg*dg+db*db;
                    if(distance<best){best=distance;dim[i]=uint8_t(j);}
                }
            }
            const auto dimRect=[&](SDL_Rect r) {
                for(int y=r.y;y<std::min(img.height,r.y+r.h);++y)
                    for(int x=r.x;x<std::min(img.width,r.x+r.w);++x) {
                        const size_t i=size_t(y)*img.width+x;
                        if(img.kind[i]==swgb::PX_COLOR) img.index[i]=dim[img.index[i]];
                    }
            };
            if(sheetId==50028) {
                dimRect({fileOK.x-fileWarning.x,fileOK.y-fileWarning.y,fileOK.w,fileOK.h});
            } else if(sheetId==50032) {
                if(saving)dimRect(saveNameBox);
                dimRect(saveListBox);
                for(const auto &r:saveActions)dimRect(r);
            }
            else if(sheetId==50103)for(const auto &r:keyPanels)dimRect(r);
            else if(sheetId==50104) {
                dimRect({40,553,158,31});dimRect({219,553,158,31});dimRect({679,26,94,20});
                dimRect({370,87,24,18});
                for(int top:{87,161})dimRect({460,top,24,18});
                for(int row=0;row<11;++row)dimRect({615,57+29*row,145,20});
            }
            else for(int row=0;row<5;++row) {
                const int inset=row==3?2:3;
                dimRect({441+inset,92+58*row+inset,324-2*inset,40-2*inset});
            }
        }
        if(sheetId==53233) {
            // Store only the shaded hologram, not a second full background.
            const auto r=singlePanelBox;
            if(img.width<r.x+r.w || img.height<r.y+r.h)
                throw std::runtime_error("Incomplete Single Player background");
            swgb::SlpImage panel;
            panel.width=r.w;panel.height=r.h;
            panel.kind.resize(r.w*r.h);panel.index.resize(r.w*r.h);
            for(int y=0;y<r.h;++y) {
                const size_t start=size_t(y+r.y)*img.width+r.x;
                std::copy_n(img.kind.begin()+start,r.w,panel.kind.begin()+y*r.w);
                std::copy_n(img.index.begin()+start,r.w,panel.index.begin()+y*r.w);
            }
            return spriteTexture(panel,palette);
        }
        if(sheetId==50222) for(const auto &button:pauseButtons({0,0})) shade(button.rect);
        if(sheetId==50221)for(int left:{34,266,498})shade({left,418,217,30});
        if(sheetId==50224 || sheetId==50226) {
            const bool large=sheetId==50226;
            const int shift=large?chatFooterShift:0;
            for(int left:{36,164,293,421})shade({left,large?60:80,120,30});
            shade({25,380+shift,102,30});
            shade({28,415+shift,99,30});
            shade({125,378+shift,412,94});
            for(int left:{68,308})shade({left,470+shift,200,30});
        }
        if(sheetId==50225) for(const auto &rect:optionActions({0,0})) shade(rect);
        return spriteTexture(img,palette);
    }
    swgb::Texture *spriteTexture(const swgb::SlpImage &img,const swgb::Palette &palette) {
        std::vector<uint8_t> rgba(size_t(img.width) * img.height * 4);
        swgb::colorize(img, palette, {}, rgba.data(), img.width);
        return renderer_.createTexture(img.width, img.height, rgba.data());
    }
    void image(swgb::Texture *texture, float x, float y) {
        if (texture) renderer_.draw(texture, {x,y,float(texture->width),float(texture->height),0,0,float(texture->width),float(texture->height)});
    }
    void text(const std::string &value, float x, float y, bool bright = true) {
#ifdef __APPLE__
        captionText_.draw(value,x,y,bright,captionPixels_,captionBold_);
#else
        const auto &face = swgb::font::faces[2];
        for (unsigned char c : value) {
            if (c < 32 || c > 126) continue;
            const auto &g = face.glyphs[c - 32];
            swgb::Quad q{x + g.xoff, y + g.yoff, float(g.w), float(g.h),float(g.x),float(g.y),float(g.x+g.w),float(g.y+g.h)};
            swgb::Quad shadow=q; shadow.x+=1; shadow.y+=1;
            renderer_.drawTinted(font_,shadow,0,0,0,255);
            renderer_.drawTinted(font_, q, bright?245:140, bright?245:150, bright?245:160,255);
            x += g.advance;
        }
#endif
    }
    bool confirming() const { return screen_==Screen::Restart || screen_==Screen::Resign || screen_==Screen::Load; }
    bool confirmingKeys() const { return screen_==Screen::Keys && confirmKeys_; }
    SDL_Rect confirmationBox() const { return {width()/2-225,height()/2-50,450,100}; }
    std::vector<Button> confirmationButtons() const {
        const auto box=confirmationBox();
        constexpr int w=120,h=30;
        const int gap=(box.w-2*w)/3,y=box.y+box.h-h-7;
        const int yes=confirmingKeys()?ResetKeys:screen_==Screen::Load?ConfirmLoad:screen_==Screen::Restart?ConfirmRestart:Confirm;
        return {{{box.x+gap,y,w,h},original(4003),yes},
                {{box.x+2*gap+w,y,w,h},original(4004),Back}};
    }
#ifdef __APPLE__
    void drawPanelLabel(const std::string &label,SDL_Rect r,bool pushed,bool enabled,std::array<uint8_t,3> color) {
        // The captured F10 labels use a 19-pixel monochrome face.
        // Halve the widths separately to center odd advances correctly.
        constexpr int pixels=19;
        const int x=r.x+r.w/2-pauseButtonText_.width(label,pixels,dialogBold_,true)/2+int(pushed);
        const int y=r.y+(r.h-pauseButtonText_.height(label,pixels,dialogBold_,true))/2-int(pushed);
        pauseButtonText_.drawColored(label,x,y,color[0],color[1],color[2],pixels,dialogBold_,1,enabled,-1,true);
    }
#endif
#include "technology_browser.h"
#include "achievements.h"
    std::vector<swgb::Game::DiplomacyRow> diplomacy_;
    // DLG_CHA2 reserves eight full rows and moves the entry and list
    // below them. The 544-pixel desktop mode needs the compact sheet.
    static constexpr int chatFooterShift=84;
    bool largeChat() const { return diplomacy_.size()>4 && height()>=600 && largeChatArt_; }
    int chatFooterOffset() const { return largeChat()?chatFooterShift:0; }
    int chatRosterTop() const { return largeChat()?100:120; }
    struct EditCaret {
        Uint32 lastToggle=0;
        bool visible=false;
        // The reference desktop uses a 530 ms caret interval. A late
        // redraw toggles once and starts a fresh interval from that frame.
        void update(bool editing,Uint32 now,Uint32 interval=530) {
            if(!editing)visible=false;
            else if(now-lastToggle>=interval) {
                visible=!visible;
                lastToggle=now;
            }
        }
        void restart() {
            lastToggle=SDL_GetTicks();
            visible=true;
        }
    } bindingCaret_,chatCaret_;
    bool chatFocused_=true;
    LocalChat::Recordings recordings_;
    LocalChat chat_;
    int reviewedLine_=-1;
    Uint32 reviewedAt_=0;
    int chatDrag_=-1;
    // The 90-pixel track has two-pixel borders and three 16-pixel controls.
    static constexpr int chatTravel=90-4-3*16;
    int chatThumb() const { return 398+(chat_.first-1)*chatTravel/std::max(1,chat_.scrollRange()); }
    void scrollTaunts(int rows) {
        if(chatDrag_>=0)return;
        const int before=chat_.first;
        chat_.scroll(rows);
        // A release must never choose a different recording after the list
        // moves under a held pointer. Keep clicks valid at a clamped end.
        if(chat_.first!=before)pressed_=hovered_=-1;
    }
    bool dragTaunts(const SDL_Event &event) {
        const auto box=chatBox();
        if(event.type==SDL_WINDOWEVENT && event.window.event==SDL_WINDOWEVENT_FOCUS_LOST)
            chatDrag_=pressed_=-1;
        if(event.type==SDL_MOUSEBUTTONDOWN && event.button.button==SDL_BUTTON_LEFT) {
            const int x=event.button.x-box.x,y=event.button.y-box.y-chatFooterOffset();
            if(x<516 || x>=536 || y<398 || y>=452)return false;
            pressed_=hovered_=-1;
            if(y<chatThumb())chat_.scroll(1-LocalChat::visible);
            else if(y>=chatThumb()+16)chat_.scroll(LocalChat::visible-1);
            else chatDrag_=y-chatThumb();
            return true;
        }
        const bool released=event.type==SDL_MOUSEBUTTONUP && event.button.button==SDL_BUTTON_LEFT;
        if(chatDrag_<0 || (!released && event.type!=SDL_MOUSEMOTION))return false;
        const int y=(released?event.button.y:event.motion.y)-box.y-chatFooterOffset()-chatDrag_-398;
        // A click without movement must preserve the exact message index
        // when two lines share a thumb pixel.
        if(y!=chatThumb()-398) {
            // Invert the floored thumb position when every pixel has a row.
            // Short lists have gaps between stops, so choose the nearest row.
            const int range=chat_.scrollRange();
            const int bias=range>=chatTravel?chatTravel-1:chatTravel/2;
            chat_.first=1+(std::clamp(y,0,chatTravel)*range+bias)/chatTravel;
        }
        if(released)chatDrag_=-1;
        return true;
    }
    static constexpr int ChatSend=-100,ChatUp=-101,ChatDown=-102,ChatRecall=-103,ChatRow=-110;
    static constexpr int ChatTaunts=-104,ChatCommands=-105;
    SDL_Rect chatTab(bool commands) const {
        const auto box=chatBox();
        return {box.x+28,box.y+chatFooterOffset()+(commands?415:380),99,30};
    }
    static constexpr int ChatAllies=-120,ChatEnemies=-121,ChatEveryone=-122,ChatSelect=-123,ChatPlayer=-130;
    // The diplomacy list compacts on resignation. Keep exclusions by player slot.
    std::array<bool,9> chatExcluded_{};
    static constexpr int ChatMute=-150;
    uint16_t chatMuted_=0;
    bool skirmishChat_=false;
    bool canMute(size_t i) const {
        const auto &row=diplomacy_[i];
        return skirmishChat_ && !row.self && row.playerId>=1 && row.playerId<=8 && chatMuteSprites_[0];
    }
    SDL_Rect chatMuteButton(int i) const {
        auto r=chatRecipientButton(i);
        r.x+=470;
        return r;
    }
    bool chatRecipient(size_t i) const {
        const auto &row=diplomacy_[i];
        return !row.self && !chatExcluded_[row.playerId];
    }
    void chooseRecipients(int command) {
        // Select switches to manual editing without changing any player switches.
        if(command==ChatSelect)return;
        for(size_t i=0;i<diplomacy_.size();++i) {
            const auto &row=diplomacy_[i];
            chatExcluded_[row.playerId]=!(command==ChatEveryone ||
                (command==ChatAllies && row.ours==0) || (command==ChatEnemies && row.ours==3));
        }
    }
    SDL_Rect chatGroupButton(int i) const {
        const auto box=chatBox();
        return {box.x+36+128*i+i/2,box.y+chatRosterTop()-40,120,30};
    }
    SDL_Rect chatRecipientButton(int i) const {
        const auto box=chatBox();
        const int pitch=chatRowPitch();
        return {box.x+38,box.y+chatRosterTop()+i*pitch,pitch,pitch};
    }
    SDL_Rect chatBox() const {
        if(largeChat())return {width()/2-290,height()/2-300,566,600};
        return {width()/2-297,height()/2-274+(height()<548?12:0),566,520};
    }
    std::string chatLabel(int id) const {
        if(id<=0 || id>LocalChat::last || recordings_[id].empty())return {};
        const auto label=strings_.get(7109+id);
        if(!label.empty())return label;
        // A missing language entry falls back to the descriptive filename.
        const auto stem=std::filesystem::path(recordings_[id]).stem().string();
        const auto start=stem.find_first_not_of(' ',3);
        return start==std::string::npos?std::string{}:stem.substr(start);
    }
    std::vector<Button> chatButtons() const {
        const auto box=chatBox();
        const int x=box.x,y=box.y+chatFooterOffset();
        std::vector<Button> buttons={
            {{x+68,y+470,200,30},original(9952),ChatSend},
            {{x+308,y+470,200,30},original(9249),Resume},
            {{x+516,y+380,20,18},original(9839),ChatUp},
            {{x+516,y+452,20,18},original(9840),ChatDown}};
        for(int i=0;i<LocalChat::visible;++i)
            buttons.push_back({{x+128,y+381+21*i,387,21},"",ChatRow-i});
        buttons.push_back({{x+514,y+350,23,23},original(9839),ChatRecall});
        for(int i=0;i<4;++i)
            buttons.push_back({chatGroupButton(i),original(i==3?9950:9833+i),ChatAllies-i});
        for(size_t i=0;i<diplomacy_.size();++i)
            if(!diplomacy_[i].self)buttons.push_back({chatRecipientButton(int(i)),"",ChatPlayer-int(i)});
        for(size_t i=0;i<diplomacy_.size();++i)
            if(canMute(i))buttons.push_back({chatMuteButton(int(i)),"",ChatMute-int(i)});
        buttons.push_back({chatTab(false),original(9951),ChatTaunts});
        buttons.push_back({chatTab(true),original(9956),ChatCommands});
        return buttons;
    }
    std::array<swgb::Rgba,4> rowColors_{};
    swgb::Rgba panelColor(swgb::Rgba color) const {
        // Only the blue and red ramps have a measured panel shade.
        for(int i:{0,2}) {
            const auto &base=rowColors_[i];
            if(color.r==base.r && color.g==base.g && color.b==base.b)return rowColors_[i+1];
        }
        return color;
    }
    std::string panelLevel(int level) const {
        auto label=strings_.get(510);
        const auto token=label.find("%d");
        if(token==std::string::npos)return std::to_string(level);
        return label.replace(token,2,std::to_string(level));
    }
    void panelRadio(SDL_Rect r,bool selected,bool inset,const std::array<swgb::Rgba,6> &bevelColors) {
        renderer_.fillRect(r.x,r.y,r.h,r.h,0,0,0,255);
        bevel({r.x,r.y,r.h,r.h},bevelColors,inset);
        const float side=r.h-6, origin=(40-side)/2-1;
        const float u=origin-inset,v=origin+inset;
        renderer_.draw(selected?selectedRadio_:sliderSprites_[2],
                       {float(r.x+3),float(r.y+3),side,side,u,v,u+side,v+side});
    }
    int chatRowPitch() const { return largeChat()?30:std::min(30,184/std::max(1,int(diplomacy_.size()))); }
    int chatLogTop() const { return chatRosterTop()+5+int(diplomacy_.size())*chatRowPitch(); }
    SDL_Rect chatLogRect() const {
        const auto box=chatBox();
        const int top=chatLogTop();
        return {box.x+38,box.y+top,500,341+chatFooterOffset()-top};
    }
    int chatHistoryLines() const {
        return std::max(1,(chatLogRect().h-4)/20);
    }
    static constexpr int chatLogWidth=487;
    std::vector<std::string> chatRows_;
    // Reflow only when the history changes. A long word may span several
    // display rows, but recall, recipient names and voice IDs stay together.
    void layoutChatHistory() {
        chatRows_.clear();
        for(const auto &message:chat_.history) {
            std::string_view rest=message.text;
            do {
                auto row=panelCell(rest,chatLogWidth,true,"");
                if(row.empty() && !rest.empty())break;
                if(row.size()<rest.size() && rest[row.size()]!=' ') {
                    const auto space=row.rfind(' ');
                    if(space!=std::string::npos && space>0)row.resize(space);
                }
                rest.remove_prefix(row.size());
                while(!rest.empty() && rest.front()==' ')rest.remove_prefix(1);
                chatRows_.push_back(std::move(row));
            } while(!rest.empty());
        }
    }
    void scrollChatHistory(int rows) {
        const int limit=std::max(0,int(chatRows_.size())-chatHistoryLines());
        chat_.historyOffset=std::clamp(chat_.historyOffset+rows,0,limit);
    }
    void chatFrame(SDL_Rect r,int edges=2) {
        for(int edge=0;edge<edges;++edge) {
            const auto &c=pauseBevel_[edge];
            renderer_.fillRect(r.x,r.y,r.w,1,c.r,c.g,c.b,255);
            renderer_.fillRect(r.x,r.y+r.h-1,r.w,1,c.r,c.g,c.b,255);
            renderer_.fillRect(r.x,r.y,1,r.h,c.r,c.g,c.b,255);
            renderer_.fillRect(r.x+r.w-1,r.y,1,r.h,c.r,c.g,c.b,255);
            ++r.x;++r.y;r.w-=2;r.h-=2;
        }
    }
    static constexpr int chatTextWidth=376;
    int chatWidth(size_t start,size_t end) {
        return lineWidth(chat_.draft.substr(start,end-start),12,true);
    }
    std::pair<size_t,size_t> fieldRange(const std::string &draft,size_t cursor,size_t &firstVisible,
                                        int width,TextRole role=TextRole::Screen) {
        const auto span=[&](size_t a,size_t b) {
            return lineWidth(draft.substr(a,b-a),12,true,role);
        };
        // Scroll the edit field by whole characters and draw the caret
        // independently so it occupies no space in the message.
        size_t start=0,stop=draft.size();
        const auto measure=[&](size_t end) {
            return span(start,end);
        };
        if(measure(stop)>width) {
            // Width measurements rasterize text. Search character boundaries
            // instead of caching every possible prefix of a long draft.
            std::vector<size_t> offsets{0};
            while(offsets.back()<stop) offsets.push_back(adjacentCharacter(draft,offsets.back(),true));
            const auto caret=std::lower_bound(offsets.begin(),offsets.end(),cursor);
            const auto first=std::partition_point(offsets.begin(),caret,[&](size_t i) {
                return span(i,cursor)>width;
            });
            // Keep clicks stable, but after deletion pull earlier characters
            // into view when the entire remaining suffix has room for them.
            start=std::max(*first,std::min(firstVisible,cursor));
            if(start>*first && span(adjacentCharacter(draft,start,false),stop)<=width) {
                start=*std::partition_point(first,caret,[&](size_t i) {
                    return span(i,stop)>width;
                });
            }
            const auto end=std::partition_point(caret+1,offsets.end(),[&](size_t i) {
                return measure(i)<=width;
            });
            stop=*(end-1);
        }
        firstVisible=start;
        return {start,stop};
    }
    size_t fieldCursor(const std::string &draft,std::pair<size_t,size_t> range,int x,
                       TextRole role=TextRole::Screen) {
        const auto [start,stop]=range;
        size_t left=start;
        int previous=0;
        while(left<stop) {
            const auto right=adjacentCharacter(draft,left,true);
            const int next=lineWidth(draft.substr(start,right-start),12,true,role);
            if(2*x<previous+next)break;
            left=right;
            previous=next;
        }
        return left;
    }
    std::pair<size_t,size_t> chatFieldRange() {
        return fieldRange(chat_.draft,chat_.cursor,chat_.firstVisible,chatTextWidth);
    }
    void placeChatCursor(int x) {
        chat_.cursor=fieldCursor(chat_.draft,chatFieldRange(),x);
    }
    // Scenario names and chat messages can contain a single long word.
    // Bound the text before rasterizing it and measure only UTF-8 prefixes.
    std::string panelCell(std::string_view text,int width,bool bold=true,const char *suffix="...",int pixels=12,TextRole role=TextRole::Screen) {
        size_t end=std::min<size_t>(text.size(),256);
        while(end<text.size() && end && (text[end]&0xc0)==0x80)--end;
        std::string value(text.substr(0,end));
        for(auto &c:value)if(c=='\n' || c=='\r' || c=='\t')c=' ';
        if(end==text.size() && lineWidth(value,pixels,bold,role)<=width)return value;
        std::vector<size_t> offsets{0};
        for(size_t i=1;i<=end;++i)
            if(i==end || (value[i]&0xc0)!=0x80)offsets.push_back(i);
        const auto limit=std::partition_point(offsets.begin(),offsets.end(),[&](size_t n) {
            return lineWidth(value.substr(0,n)+suffix,pixels,bold,role)<=width;
        });
        if(limit==offsets.begin())return {};
        return value.substr(0,*(limit-1))+suffix;
    }
    void renderChat() {
        const auto box=chatBox();
        const int x=box.x,y=box.y+chatFooterOffset();
        // The source canvas includes transparent padding on the right and
        // bottom. Its visible frame starts at the chat controls' origin.
        image(largeChat()?largeChatArt_:chatArt_,x,box.y);
        const auto cell=[&](const std::string &value,int left,int top,int width) {
            campaignText(panelCell(value,width,true,""),{x+left,box.y+top,width,19},12,true);
        };
        campaignText(original(9832),{x,box.y+(largeChat()?11:21),540,36},28,true,true);
        const int firstGroup=5+LocalChat::visible;
        for(int i=0;i<4;++i) {
            const SDL_Rect r=chatGroupButton(i);
            const bool hot=hovered_==firstGroup+i;
            const int down=hot && pressed_==hovered_;
            bevel(r,pauseBevel_,down);
            campaignText(original(i==3?9950:9833+i),{r.x+down,r.y+7-down,r.w,18},12,false,true,
                         hot?pauseFocus_:std::array<uint8_t,3>{255,255,255});
        }
        // Leave room for the last message even in an eight-player game.
        const int pitch=chatRowPitch();
        const int scanline=largeChat()?0:2;
        for(size_t i=0;i<diplomacy_.size();++i) {
            const auto &row=diplomacy_[i];
            const int top=chatRosterTop()+3+int(i)*pitch;
            const auto c=panelColor(row.color);
            // The speaker has no bevel. Shade its background before the
            // roster strip, preserving the panel's original scanlines.
            if(canMute(i)) {
                const auto r=chatMuteButton(int(i));
                for(int dy=0;dy<r.h;++dy)
                    if((r.y-box.y+dy)%5!=scanline)
                        renderer_.fillRect(r.x,r.y+dy,r.w,1,dialogShade_.r,dialogShade_.g,dialogShade_.b,255);
            }
            renderer_.fillRect(x+38,box.y+top,494,pitch-6,c.r,c.g,c.b,255);
            if(!row.self)panelRadio(chatRecipientButton(int(i)),chatRecipient(i),false,pauseBevel_);
            if(canMute(i)) {
                const auto r=chatMuteButton(int(i));
                const float side=r.h-6;
                const bool muted=chatMuted_ & (1u<<row.playerId);
                renderer_.draw(chatMuteSprites_[muted],{float(r.x+3),float(r.y+3),side,side,0,0,24,24});
            }
            cell(row.name,83,top+3,180);
            cell(panelLevel(row.level),273,top+3,54);
            cell(row.civilization,333,top+3,175);
        }
        // The message log uses two nested outlines, not the button bevel.
        const int logTop=chatLogTop(),logEnd=341+chatFooterOffset();
        // Shade only the live history area, leaving roster gaps untouched.
        for(int row=logTop+2;row<logEnd-2;++row)
            if(row%5!=scanline)renderer_.fillRect(x+40,box.y+row,496,1,dialogShade_.r,dialogShade_.g,dialogShade_.b,255);
        chatFrame(chatLogRect());
        const int end=int(chatRows_.size())-chat_.historyOffset;
        const int lines=std::min(end,chatHistoryLines());
        for(int i=0;i<lines;++i)
            campaignText(chatRows_[end-1-i],{x+42,box.y+logEnd-21-i*20,chatLogWidth,19},12,true);
        renderer_.fillRect(x+127,y+350,387,23,0,0,0,255);
        chatFrame({x+127,y+350,387,23});
        chatFrame({x+514,y+350,23,23},3);
        for(int row=3;row<20;++row) if((350+chatFooterOffset()+row)%5!=scanline)
            renderer_.fillRect(x+517,y+350+row,17,1,0,37,41,255);
        campaignText(original(9839),{x+514,y+353,23,17},12,false,true);
        campaignText(original(9687),{x+28,y+349,99,23},16,true,true);
        const auto [start,stop]=chatFieldRange();
        const auto field=chat_.draft.substr(start,stop-start);
#ifdef __APPLE__
        if(!field.empty())pauseButtonText_.drawColored(field,x+132,y+352,255,255,255,12,true,1,false,-1,true);
#else
        text(field,float(x+132),float(y+352));
#endif
        chatCaret_.update(chatFocused_,SDL_GetTicks());
        if(chatCaret_.visible)
            renderer_.fillRect(x+132+chatWidth(start,chat_.cursor),y+352,1,15,255,255,255,255);
        for(bool commands:{false,true}) {
            const auto tab=chatTab(commands);
            const int down=chat_.commands==commands;
            bevel(tab,pauseBevel_,down);
            campaignText(original(commands?9956:9951),{tab.x+down,tab.y+7-down,98,20},12,false,true);
        }
        chatFrame({x+127,y+380,389,90});
        chatFrame({x+516,y+380,20,90});
        const auto tile=[&](int top,int frame) {
            chatFrame({x+518,y+top,16,16});
            renderer_.draw(sliderSprites_[frame],{float(x+520),float(y+top+2),12,12,13,13,25,25});
        };
        tile(382,0);
        tile(452,1);
        tile(chatThumb(),2);
        for(int i=0;i<LocalChat::visible;++i) {
            const int id=chat_.rowVoice(i);
            if(!id)break;
            if(chat_.selected==id || hovered_==4+i || (!chat_.selected && hovered_<4 && !i))
                chatFrame({x+129,y+382+21*i,385,23});
            cell(std::to_string(id)+") "+chatLabel(id),140,chatFooterOffset()+384+21*i,369);
        }
    }
    using Diplomacy=swgb::DiplomacyLayout;
    std::array<swgb::Texture*,4> tributeIcons_{};
    SDL_Rect diplomacyBox() const {
        const Diplomacy panel(width(),height());
        return {panel.x,panel.y,754,470};
    }
    SDL_Rect tributeButton(int row,int column) const {
        const auto box=diplomacyBox();
        return {box.x+Diplomacy::columns[column],box.y+Diplomacy::rowY(row),40,30};
    }
    SDL_Rect diplomacyFooter(int index) const {
        const auto box=diplomacyBox();
        return {box.x+Diplomacy::footerX(index),box.y+Diplomacy::footerY,217,30};
    }
    static constexpr int DiplomacyHelp=-140;
    bool pickingHelp_=false;
    int diplomacyHelp_=0;
    SDL_Rect stanceButton(int row,int choice) const {
        const auto box=diplomacyBox();
        return {box.x+344+70*choice,box.y+131+row*30,30,30};
    }
    SDL_Rect victoryButton() const {
        const auto box=diplomacyBox();
        return {box.x+344,box.y+378,30,30};
    }
    int diplomacyTopic(SDL_Point p,bool payments=false) const {
        const auto contains=[&](SDL_Rect r){return SDL_PointInRect(&p,&r);};
        for(size_t row=0;row<diplomacy_.size();++row) {
            if(diplomacy_[row].self)continue;
            if(payments)for(int col=0;col<4;++col)
                if(contains(tributeButton(int(row),col)))return 30353+col;
            for(int choice=0;choice<3;++choice)
                if(contains(stanceButton(int(row),choice)))return 30350+choice;
        }
        const auto box=diplomacyBox();
        if(contains(victoryButton()) || contains({box.x+385,box.y+386,195,18}))return 30358;
        if(contains(diplomacyFooter(1)))return 30357;
        return 0;
    }
    void renderDiplomacy(const swgb::Game *payment,SDL_Point pointer,bool held) {
        const auto box=diplomacyBox();
        image(diplomacyArt_,box.x,box.y);
        const auto cell=[&](const std::string &value,int x,int y,int w,bool center=false) {
            campaignText(panelCell(value,w),{box.x+x,box.y+y,w,18},12,true,center);
        };
        campaignText(original(9851),{box.x,box.y+22,764,36},28,true,true);
        cell(original(9862),34,111,100);
        // Keep the full localized heading on two lines in the narrow column.
        const auto tech=singleLineOriginal(11363);
        const auto split=tech.find_last_of(' ');
        if(split==std::string::npos)cell(tech,133,93,49,true);
        else {
            cell(tech.substr(0,split),133,93,49,true);
            cell(tech.substr(split+1),133,111,49,true);
        }
        cell(original(9852),182,111,97);
        cell(original(9865),282,92,68);
        cell(original(9866),284,111,66);
        cell(original(9864),324,92,211,true);
        for(int i=0;i<3;++i) cell(original(9853+i),324+i*70+(i==1),111,70,true);
        const auto stance=[](uint32_t value){ return value==0?0:value==3?2:1; };
        for(size_t i=0;i<diplomacy_.size();++i) {
            const auto &row=diplomacy_[i];
            const int y=134+int(i)*30;
            const auto c=panelColor(row.color);
            renderer_.fillRect(box.x+28,box.y+y,494,24,c.r,c.g,c.b,255);
            cell(row.name,32,y+3,104);
            cell(panelLevel(row.level),142,y+3,38);
            cell(row.civilization,182,y+3,97);
            if(row.self) {
                panelRadio(victoryButton(),row.alliedVictory,false,pauseBevel_);
                cell(original(9857),385,387,195);
            } else {
                cell(original(9853+stance(row.theirs)),284,y+3,60);
                for(int choice=0;choice<3;++choice) {
                    const bool selected=choice==stance(row.ours);
                    panelRadio(stanceButton(int(i),choice),selected,selected,pauseBevel_);
                }
            }
        }
        if(payment) {
            const float rate=payment->tributeFee();
            auto title=original(9856);
            const auto token=title.find("%d");
            if(token!=std::string::npos)title.replace(token,2,std::to_string(int(std::lround(100*rate))));
            const auto percent=title.find("%%");
            if(percent!=std::string::npos)title.erase(percent,1);
            cell(title,530,107,190,true);
            for(int col=0;col<4;++col) {
                const int type=Diplomacy::resources[col];
                float total=0;
                for(int id=1;id<=8;++id)total+=payment->pendingTribute(id,type);
                for(size_t row=0;row<diplomacy_.size();++row) {
                    const auto &slot=diplomacy_[row];
                    const auto rect=tributeButton(int(row),col);
                    if(slot.self) {
                        const int free=int(payment->resource(slot.playerId,type)-(total+total*rate));
                        cell(std::to_string(std::max(0,free)),rect.x-box.x-4,rect.y-box.y+6,48,true);
                        continue;
                    }
                    const bool pushed=held && SDL_PointInRect(&pointer,&rect);
                    bevel(rect,pauseBevel_,pushed);
                    const int amount=int(payment->pendingTribute(slot.playerId,type));
                    if(amount)cell(std::to_string(amount),rect.x-box.x+2,rect.y-box.y+6,36,true);
                    else if(auto *icon=tributeIcons_[col]) {
                        // The installed frames extend past the button interior.
                        // Crop at native scale and keep the three bevel bands.
                        const float w=std::min(icon->width,rect.w-6),h=std::min(icon->height,rect.h-6);
                        const float u=std::max(0.f,(icon->width-w)/2-pushed);
                        const float v=std::min(icon->height-h,(icon->height-h)/2+pushed);
                        renderer_.draw(icon,{rect.x+(rect.w-w)/2,rect.y+(rect.h-h)/2,w,h,u,v,u+w,v+h});
                    }
                }
            }
        } else {
            // A soft break counts its separating space in the centered line.
            std::vector<std::string> lines;
            wrapText(original(9863),174,12,true,[&](const std::string &line){lines.push_back(line);});
            for(size_t i=0;i<lines.size() && i<5;++i) {
                const int width=lineWidth(i+1<lines.size()?lines[i]+" ":lines[i],12,true);
                campaignText(lines[i],{box.x+544+(174-width)/2,box.y+143+18*int(i),174,18},12,true);
            }
        }
        if(diplomacyHelp_) {
            SDL_Rect panel{box.x+50,box.y+225,648,132};
            renderer_.fillRect(panel.x,panel.y,panel.w,panel.h,0,20,34,255);
            bevel(panel,pauseBevel_,false);
            campaignText(original(diplomacyHelp_),{panel.x+12,panel.y+10,panel.w-24,panel.h-20},12,true,false,{255,255,255},18);
        }
    }
    void drawDialogPanel(SDL_Rect box) {
        // Keep the installed scan lines at their native pitch.
        for(int y=0;y<box.h;y+=confirmationArt_->height) {
            for(int x=0;x<box.w;x+=confirmationArt_->width) {
                const float w=float(std::min(box.w-x,confirmationArt_->width));
                const float h=float(std::min(box.h-y,confirmationArt_->height));
                renderer_.draw(confirmationArt_,{float(box.x+x),float(box.y+y),w,h,0,0,w,h});
            }
        }
        bevel(box,confirmationBevel_,false);
    }
    swgb::Rgba dialogShade_{};
    void shadeDialogButton(SDL_Rect button,int top) {
        // The tiled sheet spans both buttons. Keep its black scanlines
        // aligned to the panel while shading only the interior.
        for(int y=button.y+3;y<button.y+button.h-3;++y)
            if((y-top)%5)renderer_.fillRect(button.x+3,y,button.w-6,1,dialogShade_.r,dialogShade_.g,dialogShade_.b,255);
    }
    void renderConfirmation() {
        drawDialogPanel(confirmationBox());
        const auto box=confirmationBox();
        // F10 uses Quit Current Game (3101), distinct from Resign (3103).
        const auto &prompt=original(confirmingKeys()?19734:screen_==Screen::Load?3100:screen_==Screen::Restart?3102:3101);
        std::vector<std::string> lines;
        constexpr int pixels=12, step=16;
        wrapText(prompt,box.w-12,pixels,true,[&](const std::string &line){lines.push_back(line);});
        int y=box.y+(box.h-32-step*int(lines.size()))/2;
        for(const auto &line:lines) {
            const int x=box.x+1+box.w/2-lineWidth(line,pixels,true)/2;
#ifdef __APPLE__
            pauseButtonText_.drawColored(line,x,y,255,255,255,pixels,true,1,true,-1,true);
#else
            text(line,x,y);
#endif
            y+=step;
        }
    }
    std::vector<Button> pauseButtons(SDL_Point origin) const {
        // The single-player panel has seven rows with wider gaps
        // after Quit Current Game and before Cancel.
        const auto row=[&](int y,int label,int command,bool enabled=true) {
            return Button{{origin.x+38,origin.y+y,220,30},original(label),command,enabled};
        };
        return {row(26,9273,Resign),row(66,9272,SaveMatch),row(99,9276,LoadMatch),
                row(132,9279,Restart),row(165,9506,Options),row(198,9508,OpenAbout),row(238,9275,Resume)};
    }
    SDL_Point pauseOrigin() const {
        // At 800x600 the original draws sheet 50222 at (260,137). Its
        // transparent right and bottom margins are asymmetric.
        return {width()/2-140,height()/2-163};
    }
    SDL_Point optionsOrigin() const {
        // Sheet 50225 sits above the screen midpoint at all three classic sizes.
        return {width()/2-339,height()/2-242};
    }
    SDL_Rect optionSlider(int channel) const {
        if(!overlay()) return {440+80*channel,245,20,100};
        const auto o=optionsOrigin();
        return {o.x+209+100*channel,o.y+107,20,100};
    }
    static constexpr int scrollChannel=2;
    int sliderPosition(int channel) const {
        if(channel==scrollChannel) return scrollDelay_-swgb::CameraScroll::fastest;
        return 100-(channel?effects_:music_);
    }
    int sliderThumb(int channel) const {
        // Scroll uses 100 delay positions, unlike the 101 volume levels.
        const int position=sliderPosition(channel);
        if(channel==scrollChannel) return 18+position*48/99;
        if(overlay()) {
            if(position==100)return 66;
            return 18+std::max(0,position-int(channel==0 && musicFromSilent_))*48/100;
        }
        return 18+(position*48+50)/100;
    }
    bool sliderInput(const SDL_Event &event,Action &action) {
        if(event.type==SDL_KEYDOWN || (event.type==SDL_WINDOWEVENT && event.window.event==SDL_WINDOWEVENT_FOCUS_LOST))
            sliderDrag_=-1;
        const bool down=event.type==SDL_MOUSEBUTTONDOWN && event.button.button==SDL_BUTTON_LEFT;
        const bool up=event.type==SDL_MOUSEBUTTONUP && event.button.button==SDL_BUTTON_LEFT;
        if(!down && !up && event.type!=SDL_MOUSEMOTION) return false;
        if(down) {
            sliderDrag_=-1;
            const SDL_Point p{event.button.x,event.button.y};
            for(int i=0;i<3;++i) {
                const auto r=optionSlider(i);
                if(!SDL_PointInRect(&p,&r)) continue;
                const int y=p.y-r.y, grip=y-sliderThumb(i);
                const bool onThumb=grip>=0 && grip<16;
                if(!onThumb && (y<20 || y>=80)) return false;
                pressed_=hovered_=-1;
                focus_=2*i;
                sliderDrag_=i;
                sliderGrip_=onThumb?grip:8;
                if(onThumb) return true;
                break;
            }
        }
        if(sliderDrag_<0) return false;
        const auto r=optionSlider(sliderDrag_);
        const int y=event.type==SDL_MOUSEMOTION?event.motion.y:event.button.y;
        const int top=std::clamp(y,r.y,r.y+r.h)-r.y-sliderGrip_;
        // A press and release on a rounded thumb must preserve the exact setting.
        if(top!=sliderThumb(sliderDrag_)) {
            const int offset=std::clamp(top-18,0,48);
            if(sliderDrag_==scrollChannel) {
                scrollDelay_=swgb::CameraScroll::fastest+(offset*99+47)/48;
            } else {
                int &volume=sliderDrag_?effects_:music_;
                // F10 draws the thumb with floor division. Round the
                // inverse up so the grabbed pixel follows the pointer.
                // The main menu rounds to nearest in both directions.
                const int next=100-(offset*100+(overlay()?47:24))/48;
                if(!sliderDrag_)musicFromSilent_=false;
                if(volume!=next) {volume=next;action=Action::Volume;}
            }
        }
        if(up) sliderDrag_=-1;
        return true;
    }
    void renderSlider(int channel) {
        const auto r=optionSlider(channel);
        const bool scroll=channel==scrollChannel;
        const int caption=overlay()?(scroll?9456:channel?9438:9435):(scroll?9518:channel?9514:9515);
        const int maxLabel=overlay()?(scroll?9457:9436):(scroll?9519:9516);
        const auto white=std::array<uint8_t,3>{255,255,255};
        campaignText(original(caption),{r.x-(overlay()?0:1),r.y-(overlay()?38:40),scroll?108:80,36},13,true);
        const int x=r.x+(overlay()?25:24), y=r.y+(overlay()?1:3);
        campaignText(original(maxLabel),{x,y,54,18},13,true,false,focus_==2*channel+1?optionsFocus_:white);
        campaignText(original(maxLabel+1),{x,y+80,54,18},13,true,false,focus_==2*channel?optionsFocus_:white);
        if(!scroll && (!overlay() || sliderDrag_==channel)) campaignText(std::to_string(100-sliderPosition(channel))+"%",{r.x+24,r.y+43,54,18},13,true);
        renderer_.fillRect(r.x,r.y,20,100,0,74,125,255);
        renderer_.fillRect(r.x+1,r.y+1,18,98,0,0,0,255);
        for(int y=19;y<82;++y) if(y%5!=3)
            renderer_.fillRect(r.x+2,r.y+y,16,1,0,37,41,255);
        // Design 50018 reuses the centers of the 39px button frames at 1:1.
        auto tile=[&](int y,int frame,int inset) {
            renderer_.fillRect(r.x+2,r.y+y,16,16,0,74,125,255);
            renderer_.fillRect(r.x+3,r.y+y+1,14,14,0,0,0,255);
            // The arrows occupy a 14x13 aperture and the grip a 12x12 one.
            const float w=16-2*inset,h=w-(frame<2),src=11+inset;
            renderer_.draw(sliderSprites_[frame],{float(r.x+2+inset),float(r.y+y+inset),w,h,src,src,src+w,src+h});
        };
        tile(2,0,1);
        tile(82,1,1);
        tile(sliderThumb(channel),2,2);
    }
    std::string soundLabel(bool muted) const {
        return singleLineOriginal(9438)+" — "+original(muted?9658:9657)+" (F8)";
    }
    std::array<swgb::Rgba,6> keyBevel_{};
    Hotkeys hotkeys_,pendingKeys_;
    // A group change outlines its first command without highlighting
    // it until the command list receives a selection.
    bool keyRowSelected_=false;
    bool keyIntro_=false;
    int keyGroup_=0,keySlot_=0,keyOffset_=0,keyDrag_=-1;
    int keyReturnFocus_=0;
    bool binding_=false,confirmKeys_=false,keyConflict_=false,invalidKey_=false;
    static constexpr int OpenKeys=94,ChangeKey=95,ResetKey=96,ResetKeys=97,CloseKeys=98,
                         KeyGroup=300,KeySlot=400;
    static constexpr Hotkeys::Slot keyRows[]={
        Hotkeys::AttackGround,Hotkeys::Convert,Hotkeys::DefensePage,Hotkeys::DeleteUnit,Hotkeys::Deploy,
        Hotkeys::Build,Hotkeys::Garrison,
        Hotkeys::Heal,Hotkeys::MilitaryPage,Hotkeys::Repair,Hotkeys::Rally,Hotkeys::Stop,Hotkeys::Pack,Hotkeys::Unload,
        Hotkeys::Chat,Hotkeys::Diplomacy,Hotkeys::GameClock,Hotkeys::Statistics,Hotkeys::Technology,Hotkeys::Flare,
        Hotkeys::FindAirbase,Hotkeys::FindNursery,Hotkeys::FindCarbon,Hotkeys::FindCenter,Hotkeys::CenterAlternate,
        Hotkeys::FindFood,Hotkeys::FindFortress,Hotkeys::FindHeavy,
        Hotkeys::FindTemple,Hotkeys::Notification,Hotkeys::NotificationAlternate,Hotkeys::FindMech,
        Hotkeys::Military,Hotkeys::MilitaryAlternate,Hotkeys::Worker,Hotkeys::WorkerAlternate,
        Hotkeys::FindPower,Hotkeys::FindResource,Hotkeys::ResourceAlternate,Hotkeys::FindNova,Hotkeys::FindOre,Hotkeys::PreviousView,Hotkeys::FindResearch,Hotkeys::Center,
        Hotkeys::FindShipyard,Hotkeys::FindSpaceport,Hotkeys::FindTroops,Hotkeys::FindTurret,Hotkeys::FindWar,Hotkeys::JumpGather,
        Hotkeys::MapCombat,Hotkeys::MapEconomic,Hotkeys::MapNormal,
        Hotkeys::Objectives,Hotkeys::PauseGame,Hotkeys::ReviewOlder,Hotkeys::ReviewNewer,
        Hotkeys::SaveChapter,Hotkeys::SaveGame,Hotkeys::SendChat,
        Hotkeys::SlowDown,Hotkeys::SpeedUp,Hotkeys::PlayerColors,Hotkeys::MapTerrain,
        Hotkeys::Down,Hotkeys::Left,Hotkeys::Right,Hotkeys::Up,
        Hotkeys::PlaceNursery,Hotkeys::PlaceAqua,Hotkeys::PlaceCarbon,Hotkeys::PlaceCenter,Hotkeys::PlaceFarm,
        Hotkeys::PlaceFood,Hotkeys::PlaceMonument,Hotkeys::MoreBuildings,Hotkeys::PlaceNova,Hotkeys::PlaceOre,
        Hotkeys::PlacePower,Hotkeys::PlacePrefab,Hotkeys::PlaceResearch,Hotkeys::PlaceSpaceport,
        Hotkeys::PlaceWarCenter,Hotkeys::PlaceAirbase,Hotkeys::PlaceFortress,Hotkeys::PlaceHeavy,
        Hotkeys::PlaceTemple,Hotkeys::PlaceMech,Hotkeys::PlaceShipyard,Hotkeys::PlaceTroops,
        Hotkeys::PlaceAntiAir,Hotkeys::PlaceGate,Hotkeys::PlaceLightWall,Hotkeys::PlaceSentry,
        Hotkeys::PlaceShield,Hotkeys::PlaceTurret,Hotkeys::PlaceWall,
        Hotkeys::ReturnToWork,Hotkeys::TrainMedic,Hotkeys::TrainProbot,Hotkeys::Alarm,Hotkeys::TrainWorker,
        Hotkeys::TrainAirDestroyer,Hotkeys::TrainCruiser,Hotkeys::TrainDestroyer,Hotkeys::TrainFrigate,
        Hotkeys::TrainTransport,Hotkeys::TrainTrawler,Hotkeys::TrainAirTransport,Hotkeys::TrainAWing,
        Hotkeys::TrainBomber,Hotkeys::TrainFighter,Hotkeys::TrainAirTrooper,Hotkeys::TrainGrenadier,
        Hotkeys::TrainMounted,Hotkeys::TrainTrooper,Hotkeys::TrainAssaultMech,Hotkeys::TrainMechDestroyer,
        Hotkeys::TrainScout,Hotkeys::TrainStrikeMech,Hotkeys::TrainAntiAir,Hotkeys::TrainArtillery,
        Hotkeys::TrainPummel,Hotkeys::TrainMaster,Hotkeys::TrainPadawan,Hotkeys::TrainFreighter,
        Hotkeys::Patrol,Hotkeys::Guard,Hotkeys::Follow,Hotkeys::Aggressive,Hotkeys::Defensive,Hotkeys::StandGround,Hotkeys::Passive,
        Hotkeys::BoxFormation,Hotkeys::LineFormation,Hotkeys::StaggeredFormation,Hotkeys::FlankFormation,
        Hotkeys::TrainCannon,Hotkeys::TrainUnique,Hotkeys::TrainBountyHunter,Hotkeys::TrainAirCruiser,
        Hotkeys::QueueFarm,Hotkeys::TrainPowerDroid,Hotkeys::TrainNexu,Hotkeys::TrainReek,Hotkeys::TrainAcklay
    };
    static_assert(std::size(keyRows)==Hotkeys::Count);
    static constexpr int keyStarts[]={0,14,64,68,83,90,97,102,108,112,116,120,123,125,126,137,141,142,143,Hotkeys::Count};
    static constexpr int keyGroups[]={20000,20001,20002,20003,20016,20017,20004,20007,20008,20009,20010,20011,20012,20013,20014,20015,20005,20018,20019};
    static_assert(std::size(keyGroups)+1==std::size(keyStarts));
    static constexpr int groupVisible=12;
    static constexpr int groupOverflow=int(std::size(keyGroups))-groupVisible;
    int groupOffset_=0,groupDrag_=-1;
    // Hotkeys spaces intermediate rows across one additional interval.
    // The last row snaps to the end of the track.
    static int listThumb(int column,int offset,int overflow) {
        const auto &panel=keyPanels[column];
        const int travel=panel.h-52,top=panel.y+18;
        if(!overflow)return top;
        if(offset==overflow)return top+travel;
        return top+(travel+10)*offset/(overflow+1);
    }
    int groupThumb() const { return listThumb(0,groupOffset_,groupOverflow); }
    static constexpr int keyLabels[]={19214,19221,19301,19298,19282,19068,19023,19025,19009,19006,19007,19008,
                                      19220,19222,19242,19012,19224,19002,19216,19241,19225,19212,19000,19215,
                                      19324,19057,19058,19319,19054,
                                      19217,19283,19238,19200,19236,19209,19218,19288,19064,19213,19208,19237,19063,
                                      19207,19066,19205,19065,19206,19067,19062,19204,19264,19210,19203,19233,19201,19211,
                                      19044,19280,19059,19279,19320,19045,19036,19014,19034,19035,
                                      19041,19038,19040,19043,19032,19030,19060,19031,19049,19047,19056,19202,19243,19268,19289,19010,
                                      19265,19281,19292,19026,19276,19290,19272,
                                      19274,19271,19018,19266,19291,19277,19273,19027,19270,19275,19026,19023,
                                      19293,19294,19295,19328,19331,19323,19005,19004,19300,19325,19001,19028,19029,19024,19024,19269,19327,19326,19068,19022,19022,19051,19048,19286,
                                      19303,19304,19305,19306,19312,19313,19314,19315,19316,19317,19318,
                                      19321,19322,19330,19003,19069,19013,19015,19016,19017,19329};
    static_assert(std::size(keyLabels)==Hotkeys::Count);
    std::string keyName(int code,bool panel=false) const {
        if(code==Hotkeys::middle)return singleLineOriginal(19712);
        if(code==Hotkeys::home)return singleLineOriginal(19514);
        if(code==Hotkeys::extra1 || code==Hotkeys::extra2)
            return singleLineOriginal(code==Hotkeys::extra1?19719:19720);
        if(!code)return screen_==Screen::Keys?"???":"-";
        const auto key=hotkeySymbol(code);
        std::string name;
        panel=panel || screen_==Screen::Keys;
        if(key.mod & KMOD_CTRL)name+=panel?"CTRL-":"Ctrl+";
        if(key.mod & KMOD_ALT)name+=panel?"ALT-":"Alt+";
        if(key.mod & KMOD_SHIFT)name+=panel?"SHIFT-":"Shift+";
        if(key.sym==SDLK_KP_MINUS)return singleLineOriginal(19542);
        if(key.sym==SDLK_KP_PLUS)return singleLineOriginal(19540);
        if(key.sym==SDLK_RETURN)return singleLineOriginal(19503);
        if(key.sym==SDLK_PAGEUP || key.sym==SDLK_PAGEDOWN) {
            auto label=singleLineOriginal(key.sym==SDLK_PAGEUP?19511:19512);
            if(label=="PG PREC" || label=="PG SUIV")label[2]='.';
            return label;
        }
        if(key.sym==SDLK_BACKSPACE) {
            const auto label=singleLineOriginal(19500);
            return label=="RETOUR ARRIÈRE"?"RET.ARR":label;
        }
        if(key.sym==SDLK_DELETE)return singleLineOriginal(19524);
        if(key.sym==SDLK_SPACE) {
            const auto label=singleLineOriginal(19510);
            return name+(panel && label=="BARRE ESPACE"?"ESPACE":label);
        }
        if(code>=Hotkeys::arrow && code<Hotkeys::arrow+4) {
            constexpr int arrows[]={19518,19515,19517,19516};
            return singleLineOriginal(arrows[code-Hotkeys::arrow]);
        }
        return name+SDL_GetKeyName(layoutSymbol(key.sym));
    }
    static constexpr int keyVisible=14;
    int keyOverflow() const {
        return std::max(0,keyStarts[keyGroup_+1]-keyStarts[keyGroup_]-keyVisible);
    }
    int keyThumb() const { return listThumb(1,keyOffset_,keyOverflow()); }
    void scrollKeys(int offset) {
        keyDrag_=-1;
        keyOffset_=std::clamp(offset,0,keyOverflow());
        pressed_=hovered_=-1;
    }
    int keyRowIndex() const {
        const auto first=keyRows+keyStarts[keyGroup_];
        return int(std::find(first,keyRows+keyStarts[keyGroup_+1],keySlot_)-first);
    }
    void revealKey(int row) {
        scrollKeys(std::clamp(keyOffset_,row-keyVisible+1,row));
        focus_=groupVisible+row-keyOffset_;
    }
    Action activateControl(int command,bool primaryAction) {
        // The Send button returns to the game even for an empty field.
        // Enter and double-click submit in place so Chat stays open.
        if(screen_==Screen::Chat && command==ChatSend) {
            const auto action=activate(ChatSend);
            play();
            return action;
        }
        if(screen_==Screen::Chat && primaryAction && command<=ChatRow && command>ChatRow-LocalChat::visible) {
            // A double-click fills the field and follows the normal Send path.
            // Never send a previous draft if this recording has no label.
            activate(command);
            if(chat_.selected && chat_.selected==chat_.rowVoice(ChatRow-command))return activate(ChatSend);
            return Action::None;
        }
        if(screen_==Screen::Keys && primaryAction && command>=KeySlot) {
            // Enter and double-click edit the visible row after list scrolling.
            keySlot_=command-KeySlot;
            return activate(ChangeKey);
        }
        return activate(command);
    }
    void navigateKeys(const std::vector<Button> &controls,bool tab,int step) {
        // Each list is one tab stop. Arrows select within the focused list
        // immediately, including when a new row has to scroll into view.
        if(focus_<0 || focus_>=int(controls.size()))focus_=0;
        const int command=controls[focus_].command;
        const int current=command>=KeySlot?KeySlot:command>=KeyGroup?KeyGroup:command;
        groupDrag_=keyDrag_=hovered_=-1;
        if(!tab && current==KeyGroup) {
            const int group=std::clamp(keyGroup_+step,0,int(std::size(keyGroups))-1);
            if(group!=keyGroup_)activate(KeyGroup+group);
        } else if(!tab && current==KeySlot) {
            const int last=keyStarts[keyGroup_+1]-keyStarts[keyGroup_]-1;
            const int row=std::clamp(keyRowIndex()+step,0,last);
            activate(KeySlot+keyRows[keyStarts[keyGroup_]+row]);
        }
        constexpr int order[]={KeyGroup,KeySlot,ChangeKey,ResetKey,ResetKeys,CloseKeys};
        constexpr int count=int(std::size(order));
        const int index=int(std::find(order,order+count,current)-order);
        const int next=(!tab && (current==KeyGroup || current==KeySlot))?
            current:order[(index+step+count)%count];
        if(next==KeyGroup) {
            groupOffset_=std::clamp(groupOffset_,keyGroup_-groupVisible+1,keyGroup_);
            focus_=keyGroup_-groupOffset_;
        } else if(next==KeySlot) {
            revealKey(keyRowIndex());
        } else {
            for(size_t i=0;i<controls.size();++i)
                if(controls[i].command==next){focus_=int(i);break;}
        }
    }
    bool keyScrollEvent(const SDL_Event &event) {
        if(event.type==SDL_KEYDOWN) {
            const auto key=event.key.keysym.sym;
            if(key!=SDLK_HOME && key!=SDLK_END && key!=SDLK_PAGEUP && key!=SDLK_PAGEDOWN)
                return false;
            const bool groups=focus_>=0 && focus_<groupVisible;
            const int count=keyStarts[keyGroup_+1]-keyStarts[keyGroup_];
            if(!groups && (focus_<groupVisible || focus_>=groupVisible+std::min(count,keyVisible)))
                return false;
            const int last=groups?int(std::size(keyGroups))-1:count-1;
            const int offset=groups?groupOffset_:keyOffset_;
            const int page=(groups?groupVisible:keyVisible)-1;
            const int current=groups?keyGroup_:keyRowIndex();
            // The first page key selects the visible edge. Only a second
            // press there scrolls, keeping one row from the previous page.
            int row=0;
            if(key==SDLK_END)row=last;
            if(key==SDLK_PAGEUP)row=std::max(0,current==offset?offset-page:offset);
            if(key==SDLK_PAGEDOWN)row=std::min(last,offset+page+(current==offset+page?page:0));
            groupDrag_=keyDrag_=hovered_=pressed_=-1;
            if(groups) {
                if(row!=keyGroup_)activate(KeyGroup+row);
                groupOffset_=std::clamp(groupOffset_,row-page,row);
                focus_=row-groupOffset_;
            } else {
                revealKey(row);
                keySlot_=keyRows[keyStarts[keyGroup_]+row];
                keyRowSelected_=true;
            }
            keyConflict_=invalidKey_=false;
            return true;
        }
        if(event.type==SDL_WINDOWEVENT && event.window.event==SDL_WINDOWEVENT_FOCUS_LOST)
            keyDrag_=groupDrag_=-1;
        const bool down=event.type==SDL_MOUSEBUTTONDOWN && event.button.button==SDL_BUTTON_LEFT;
        const bool released=event.type==SDL_MOUSEBUTTONUP && event.button.button==SDL_BUTTON_LEFT;
        const bool wheel=event.type==SDL_MOUSEWHEEL;
        if(!wheel && !down && !released && event.type!=SDL_MOUSEMOTION)return false;
        if(down)keyDrag_=groupDrag_=-1;
        for(int column=0;column<2;++column) {
            const auto &panel=keyPanels[column];
            const bool groups=column==0;
            const int overflow=groups?groupOverflow:keyOverflow();
            if(!overflow)continue;
            int &drag=groups?groupDrag_:keyDrag_;
            int &offset=groups?groupOffset_:keyOffset_;
            const int top=panel.y+18, travel=panel.h-52;
            const int thumb=groups?groupThumb():keyThumb();
            if(wheel) {
#if SDL_VERSION_ATLEAST(2,26,0)
                const SDL_Point point{event.wheel.mouseX,event.wheel.mouseY};
                if(!SDL_PointInRect(&point,&panel))continue;
#else
                // Earlier SDL releases omit the pointer position.
                if(groups)continue;
#endif
                const int steps=wheelSteps(event.wheel,4);
                if(!steps)return false;
                // The new input owns this list. Releasing the old thumb
                // must not restore the rows under the original pointer.
                drag=-1;
                offset-=steps;
            } else if(down) {
                const SDL_Point point{event.button.x,event.button.y};
                const SDL_Rect track{panel.x+panel.w-18,panel.y+2,16,panel.h-4};
                if(!SDL_PointInRect(&point,&track))continue;
                if(point.y<top)--offset;
                else if(point.y>=top+travel+16)++offset;
                else if(point.y>=thumb && point.y<thumb+16)drag=point.y-thumb;
                else offset+=(point.y<thumb?-1:1)*((groups?groupVisible:keyVisible)-1);
            } else if(drag>=0) {
                const int y=released?event.button.y:event.motion.y;
                // Invert the rendered positions, including the longer last gap.
                // Releasing without motion must preserve the current row.
                offset=0;
                while(offset<overflow && 2LL*y>=2*drag+listThumb(column,offset,overflow)
                                                      +listThumb(column,offset+1,overflow))
                    ++offset;
                if(released)drag=-1;
            } else continue;
            offset=std::clamp(offset,0,overflow);
            pressed_=hovered_=-1;
            return true;
        }
        return false;
    }
    static constexpr SDL_Rect keyPanels[]={
        {95,95,260,265},{386,95,360,305},{95,368,260,37},
        {386,404,360,37},{386,442,360,37},{127,541,193,37},{779,4,17,17}
    };
    std::vector<Button> keyButtons() const {
        std::vector<Button> result;
        for(int i=0;i<groupVisible;++i) {
            const int group=groupOffset_+i;
            result.push_back({{98,97+i*21,234,21},singleLineOriginal(keyGroups[group]),KeyGroup+group});
        }
        const int start=keyStarts[keyGroup_]+keyOffset_;
        for(int i=start;i<std::min(start+keyVisible,keyStarts[keyGroup_+1]);++i)
            result.push_back({{389,97+(i-start)*21,keyOverflow()?338:354,21},singleLineOriginal(keyLabels[keyRows[i]]),KeySlot+keyRows[i]});
        result.push_back({keyPanels[2],singleLineOriginal(19716),ResetKeys});
        result.push_back({keyPanels[3],singleLineOriginal(9303),ChangeKey});
        result.push_back({keyPanels[4],singleLineOriginal(19715),ResetKey});
        result.push_back({keyPanels[5],singleLineOriginal(19718),CloseKeys});
        result.push_back({keyPanels[6],"X",CloseKeys});
        return result;
    }
    void bindKey(int code) {
        const auto &keys=pendingKeys_.keys;
        invalidKey_=!Hotkeys::allowed(keySlot_,code);
        if(invalidKey_)return;
        for(int i=0;i<Hotkeys::Count;++i)
            if(i!=keySlot_ && Hotkeys::conflicts(keySlot_,code,i,keys[i]))keyConflict_=true;
        pendingKeys_.assign(keySlot_,code);
        binding_=false;
    }
    // A long chord can leave several localized "Find..." commands with
    // identical prefixes. Preserve the final word when there is room.
    std::string hotkeyLabel(const std::string &text,int width) {
        if(lineWidth(text,12,false)<=width)return text;
        std::string tail="...";
        for(auto split=text.rfind(' ');split!=std::string::npos && split>0;split=text.rfind(' ',split-1)) {
            const auto candidate="..."+text.substr(split);
            if(lineWidth(candidate,12,false)>width/2) {
                if(tail=="..." && lineWidth(text.substr(0,text.find(' '))+candidate,12,false)<=width)
                    tail=candidate;
                break;
            }
            tail=candidate;
        }
        auto label=panelCell(text,width,false,tail.c_str());
        if(label.size()>tail.size()) {
            const auto end=label.size()-tail.size();
            if(text[end]!=' ') {
                const auto space=text.rfind(' ',end);
                if(space!=std::string::npos && space>0)label=text.substr(0,space)+tail;
            }
        }
        return label;
    }
    void loadBevel(int id,const swgb::Palette &colors,std::array<swgb::Rgba,6> &edges) {
        std::vector<uint8_t> bytes;
        if(!interfaceResources_.read(id,bytes)) throw std::runtime_error("Missing menu design");
        std::istringstream design(std::string(bytes.begin(),bytes.end()));
        std::string line;
        while(std::getline(design,line)) {
            std::istringstream fields(line);std::string key;fields>>key;
            if(key!="bevel_colors") continue;
            for(auto &color:edges) {
                int index;
                if(!(fields>>index) || index<0 || index>255) throw std::runtime_error("Invalid menu bevel color");
                color=colors[uint8_t(index)];
            }
            return;
        }
        throw std::runtime_error("Missing menu bevel colors");
    }
    static constexpr SDL_Rect fileWarning{175,250,450,100},fileOK{340,313,120,30};
    swgb::Texture *fileWarningArt_=nullptr;
    void drawList(SDL_Rect r,bool scroll,int thumb,const std::array<swgb::Rgba,6> &edges) {
        auto frame=[&](SDL_Rect box,bool inset) { listFrame(box,inset,edges); };
        if(scroll)r.w-=20;
        frame(r,true);
        if(!scroll)return;
        const int x=r.x+r.w;
        frame({x,r.y,20,r.h},true);
        auto tile=[&](int y,int sprite) {
            frame({x+2,y,16,16},false);
            image(keyScrollSprites_[sprite],x+4,y+2);
        };
        tile(r.y+2,0);
        tile(r.y+r.h-18,1);
        tile(thumb,2);
    }
    void loadSaveArt(bool saving) {
        if(saveArt_[saving])return;
        std::vector<uint8_t> bytes;
        std::string error;
        swgb::Palette savePalette;
        swgb::Slp saveSheet;
        if(!interfaceResources_.read(50031,bytes) || !savePalette.parse(bytes,&error) ||
           !interfaceResources_.read(50032,bytes) || !saveSheet.parse(std::move(bytes),&error))
            throw std::runtime_error("Missing saved game artwork: "+error);
        // The Save screen names popup design 50029, which shares its palette and bevel.
        if(saving && !fileWarningArt_ && interfaceResources_.read(50028,bytes)) {
            swgb::Slp panel;
            if(panel.parse(std::move(bytes),&error) && panel.frameCount())
                fileWarningArt_=sprite(panel,savePalette,0,50028);
        }
        loadBevel(50030,savePalette,saveBevel_);
        saveArt_[saving]=sprite(saveSheet,savePalette,0,50032,saving);
    }
    void listFrame(SDL_Rect r,bool inset,const std::array<swgb::Rgba,6> &edges) {
        for(int edge=0;edge<2;++edge) {
            const auto &top=edges[inset?5-edge:edge];
            const auto &bottom=edges[inset?edge:5-edge];
            renderer_.fillRect(r.x,r.y,r.w,1,top.r,top.g,top.b,255);
            renderer_.fillRect(r.x+r.w-1,r.y,1,r.h,top.r,top.g,top.b,255);
            renderer_.fillRect(r.x,r.y,1,r.h,bottom.r,bottom.g,bottom.b,255);
            renderer_.fillRect(r.x,r.y+r.h-1,r.w,1,bottom.r,bottom.g,bottom.b,255);
            ++r.x;++r.y;r.w-=2;r.h-=2;
        }
    }

    static constexpr SDL_Rect saveNameBox{104,70,600,23}, saveListBox{100,110,600,420};
    static constexpr std::array<SDL_Rect,3> saveActions{{{108,548,140,40},{330,548,140,40},{561,548,140,40}}};
    std::array<swgb::Rgba,6> saveBevel_{};
    std::array<swgb::Texture*,2> saveArt_{};

    struct FileList {
        bool saving=false,editing=false;
        Screen from=Screen::SinglePlayer;
        std::vector<std::string> names;
        std::string name;
        int first=0,focus=-1,previousFocus=0,previousHover=-1;
        size_t cursor=0,firstVisible=0;
        bool selectAll=false,missingName=false;
        static constexpr int rows=19,editLeft=109,editTop=72,editHeight=15,editWidth=589;
        int drag=-1;
        int overflow() const { return std::max(0,int(names.size())-rows); }
        static constexpr int top=saveListBox.y+18,travel=saveListBox.h-52;
        int thumb() const {
            const int last=std::max(1,overflow());
            return top+int((1LL*travel*first+last/2)/last);
        }
        // Scrolling only moves the viewport. Selecting a row is the
        // separate action that replaces a draft with an existing name.
        bool scroll(const SDL_Event &e) {
            if(e.type==SDL_WINDOWEVENT && e.window.event==SDL_WINDOWEVENT_FOCUS_LOST)drag=-1;
            if(e.type==SDL_KEYDOWN || e.type==SDL_TEXTINPUT)drag=-1;
            const int last=overflow();
            if(!last)return false;
            if(e.type==SDL_MOUSEWHEEL) {
#if SDL_VERSION_ATLEAST(2,26,0)
                const SDL_Point pt{e.wheel.mouseX,e.wheel.mouseY};
                if(!SDL_PointInRect(&pt,&saveListBox))return false;
#endif
                drag=-1;
                first=std::clamp(first-wheelSteps(e.wheel,4),0,last);
                return true;
            }
            if(e.type==SDL_MOUSEBUTTONDOWN && e.button.button==SDL_BUTTON_LEFT) {
                drag=-1;
                const SDL_Point pt{e.button.x,e.button.y};
                if(!SDL_PointInRect(&pt,&saveListBox) || pt.x<saveListBox.x+saveListBox.w-20)return false;
                if(pt.y<top)--first;
                else if(pt.y>=top+travel+16)++first;
                else if(pt.y<thumb())first-=rows-1;
                else if(pt.y>=thumb()+16)first+=rows-1;
                else drag=pt.y-thumb();
                first=std::clamp(first,0,last);
                return true;
            }
            const bool up=e.type==SDL_MOUSEBUTTONUP && e.button.button==SDL_BUTTON_LEFT;
            if(drag<0 || (!up && e.type!=SDL_MOUSEMOTION))return false;
            const int y=up?e.button.y:e.motion.y;
            const auto offset=std::clamp(1LL*y-drag-top,0LL,1LL*travel);
            if(offset!=thumb()-top)first=int((offset*last+travel/2)/travel);
            if(up)drag=-1;
            return true;
        }
        void highlightName() {
            editing=true;selectAll=!name.empty();cursor=name.size();firstVisible=0;
        }
        void clearSelection() {
            if(selectAll) {name.clear();cursor=firstVisible=0;selectAll=false;}
        }
        void select(int index) {
            if(names.empty())return;
            focus=std::clamp(index,0,int(names.size())-1);
            first=std::clamp(first,std::max(0,focus-rows+1),focus);
            name=names[focus];cursor=name.size();firstVisible=0;editing=selectAll=false;
        }
    } files_;
    std::pair<size_t,size_t> fileFieldRange() {
        return fieldRange(files_.name,files_.cursor,files_.firstVisible,FileList::editWidth,TextRole::Files);
    }
    Action fileEvent(const SDL_Event &e) {
        auto &f=files_;
        if(f.missingName) {
            bool dismiss=e.type==SDL_KEYDOWN && !e.key.repeat &&
                         (isEnterKey(e.key.keysym.sym) || e.key.keysym.sym==SDLK_ESCAPE);
            if(e.type==SDL_WINDOWEVENT && e.window.event==SDL_WINDOWEVENT_FOCUS_LOST)pressed_=-1;
            if((e.type==SDL_MOUSEBUTTONDOWN || e.type==SDL_MOUSEBUTTONUP) && e.button.button==SDL_BUTTON_LEFT) {
                const SDL_Point pt{e.button.x,e.button.y};
                const bool inside=SDL_PointInRect(&pt,&fileOK);
                dismiss=e.type==SDL_MOUSEBUTTONUP && inside && pressed_==0;
                pressed_=e.type==SDL_MOUSEBUTTONDOWN && inside?0:-1;
            }
            if(dismiss) {
                pressed_=-1;f.missingName=false;f.editing=true;chatCaret_.restart();
            }
            return Action::None;
        }
        auto accept=[&] {
            if(f.saving && f.name.empty()) {
                pressed_=-1;f.missingName=true;
                return Action::None;
            }
            if(f.saving)return Action::WriteFile;
            return f.focus<0?Action::None:Action::ReadFile;
        };
        auto cancel=[&] {
            if(f.from==Screen::Pause)play();
            else {set(f.from);focus_=f.previousFocus;hovered_=f.previousHover;}
            return Action::None;
        };
        if(e.type==SDL_WINDOWEVENT && e.window.event==SDL_WINDOWEVENT_FOCUS_LOST)pressed_=-1;
        if(f.scroll(e)) {pressed_=-1;return Action::None;}
        if((e.type==SDL_MOUSEBUTTONDOWN || e.type==SDL_MOUSEBUTTONUP) && e.button.button==SDL_BUTTON_LEFT) {
            const SDL_Point pt{e.button.x,e.button.y};
            int hit=-1;
            for(int i=0;i<3;++i)if(SDL_PointInRect(&pt,&saveActions[i]))hit=i;
            const int down=pressed_;pressed_=-1;
            if(e.type==SDL_MOUSEBUTTONDOWN) {
                pressed_=hit;
                if(f.saving && SDL_PointInRect(&pt,&saveNameBox)) {
                    if(!f.editing)f.highlightName();
                    else {
                        f.selectAll=false;
                        f.cursor=fieldCursor(f.name,fileFieldRange(),pt.x-FileList::editLeft,TextRole::Files);
                    }
                    chatCaret_.restart();
                }
                if(SDL_PointInRect(&pt,&saveListBox) && pt.y>=112) {
                    const int row=(pt.y-112)/21;
                    if(row<FileList::rows && f.first+row<int(f.names.size())) {
                        f.select(f.first+row);
                        if(e.button.clicks==2)return accept();
                    }
                }
            } else if(hit>=0 && hit==down) {
                if(hit==0)return accept();
                if(hit==2)return cancel();
                if(f.focus>=0 && f.name==f.names[f.focus])return Action::DeleteFile;
            }
        }
        if(e.type==SDL_TEXTINPUT && f.saving) {
            const std::string added=e.text.text;
            if(!added.empty() && (f.selectAll || f.name.size()+added.size()<=200)) {
                f.clearSelection();
                f.firstVisible=std::min(f.firstVisible,f.cursor);
                f.name.insert(f.cursor,added);f.cursor+=added.size();
                f.editing=true;chatCaret_.restart();
            }
        }
        if(e.type!=SDL_KEYDOWN)return Action::None;
        const auto key=e.key.keysym.sym;
        if(!e.key.repeat && key==SDLK_ESCAPE)return cancel();
        if(!e.key.repeat && isEnterKey(key))return accept();
        // The Save editor owns Home and End. Load has only the list.
        if(!f.saving && (key==SDLK_HOME || key==SDLK_END)) {
            f.select(key==SDLK_HOME?0:int(f.names.size())-1);
        } else if(key==SDLK_UP || key==SDLK_DOWN || key==SDLK_PAGEUP || key==SDLK_PAGEDOWN) {
            const int step=key==SDLK_UP || key==SDLK_DOWN?1:FileList::rows;
            f.select(f.focus+(key==SDLK_UP || key==SDLK_PAGEUP?-step:step));
        } else if(f.saving) {
            if(key==SDLK_a && (e.key.keysym.mod & (KMOD_CTRL|KMOD_GUI))) {
                f.highlightName();chatCaret_.restart();return Action::None;
            }
            if(f.selectAll && (key==SDLK_BACKSPACE || key==SDLK_DELETE))f.clearSelection();
            auto &pos=f.cursor;
            const auto prev=adjacentCharacter(f.name,pos,false);
            const auto next=adjacentCharacter(f.name,pos,true);
            switch(key) {
            case SDLK_HOME:pos=0;break;
            case SDLK_END:pos=f.name.size();break;
            case SDLK_LEFT:pos=f.selectAll?0:prev;break;
            case SDLK_RIGHT:pos=f.selectAll?f.name.size():next;break;
            case SDLK_BACKSPACE:f.name.erase(prev,pos-prev);pos=prev;break;
            case SDLK_DELETE:f.name.erase(pos,next-pos);break;
            default:return Action::None;
            }
            f.selectAll=false;
            f.firstVisible=std::min(f.firstVisible,pos);
            f.editing=true;chatCaret_.restart();
        }
        return Action::None;
    }
    void renderSaveList(bool saving,const std::vector<std::string> &names,int first,int focus,
                        const std::string &name,int pressed=-1,bool editing=false) {
        loadSaveArt(saving);
        image(saveArt_[saving],0,0);
        constexpr std::array<uint8_t,3> white{255,255,255},selected{106,196,230};
        const int gutter=int(names.size())>FileList::rows?20:0;
        campaignText(original(saving?9411:9471),{238,7,325,30},28,true,true,white,0,false,true,TextRole::Files);
        auto fileText=[&](const std::string &filename,int x,int y,const std::array<uint8_t,3> &ink,int width=582) {
            const auto value=panelCell(filename,width,true,"...",12,TextRole::Files);
            // Wrapping would collapse consecutive spaces in a filename.
#ifdef __APPLE__
            pauseButtonText_.drawColored(value,x,y,ink[0],ink[1],ink[2],12,true,1,true,-1,true);
#else
            text(value,float(x),float(y));
#endif
        };
        if(saving) {
            listFrame(saveNameBox,true,saveBevel_);
            if(editing && !files_.missingName) {
                const auto [start,end]=fileFieldRange();
                renderer_.fillRect(106,72,596,19,0,0,0,255);
                const auto visible=name.substr(start,end-start);
                constexpr int x=FileList::editLeft,y=FileList::editTop,h=FileList::editHeight;
                if(files_.selectAll)
                    renderer_.fillRect(x,y,1+lineWidth(visible,12,true,TextRole::Files),h,0,120,212,255);
#ifdef __APPLE__
                if(!visible.empty())pauseButtonText_.drawColored(visible,x,y,255,255,255,12,true,1,false,-1,true);
#else
                text(visible,float(x),float(y));
#endif
                if(chatCaret_.visible) {
                    const int offset=lineWidth(name.substr(start,files_.cursor-start),12,true,TextRole::Files);
                    renderer_.drawEditCaret(x+offset,y,h);
                }
            } else if(!name.empty())fileText(name,114,72,white);
            else if(!files_.missingName)renderer_.fillRect(106,72,596,19,0,0,0,255);
        } else campaignText(original(9474),{101,85,600,20},16,true,true,white,0,false,false,TextRole::Files);
        drawList(saveListBox,gutter!=0,files_.thumb(),saveBevel_);
        for(int i=first;i<int(names.size()) && i<first+FileList::rows;++i) {
            const int y=112+21*(i-first);
            if(i==focus)listFrame({102,y,596-gutter,23},true,saveBevel_);
            fileText(names[i],107,y+2,i==focus && !editing?selected:white,582-gutter);
        }
        constexpr int ids[]={4001,9417,9275};
        for(int i=0;i<3;++i) {
            const auto r=saveActions[i];
            const int down=!files_.missingName && i==pressed;
            bevel(r,saveBevel_,down);
            campaignText(original(ids[i]),{r.x+down,r.y+9-down,141,22},19,false,true,white,0,true,false,TextRole::Files);
        }
        if(files_.missingName) {
            if(fileWarningArt_) {
                image(fileWarningArt_,fileWarning.x,fileWarning.y);
                bevel(fileWarning,saveBevel_,false);
            } else drawDialogPanel(fileWarning);
            const auto &prompt=original(9414);
            campaignText(prompt,{182,276,438,16},12,true,true,white,0,false,false,TextRole::Files);
            bevel(fileOK,saveBevel_,pressed==0);
#ifdef __APPLE__
            drawPanelLabel(original(4001),fileOK,pressed==0,true,selected);
#else
            campaignText(original(4001),{340,319,120,22},19,false,true,selected);
#endif
        }
    }

    void renderKeys() {
        image(keyArt_,0,0);
        // The title control clips descenders at the bottom of its 30px row.
        campaignText(original(9300),{238,7,325,30},28,true,true,{255,255,255},0,false,true);
        campaignText(original(9301),{100,72,257,22},19,false,false,{255,255,255},0,false);
        campaignText(original(9300),{391,72,350,22},19,false,false,{255,255,255},0,false);
        auto panel=[&](SDL_Rect r,bool active) {
            if(active)renderer_.fillRect(r.x,r.y,r.w,r.h,0,0,0,100);
            bevel(r,keyBevel_,active);
        };
        auto frame=[&](SDL_Rect r,bool inset) { listFrame(r,inset,keyBevel_); };
        bindingCaret_.update(binding_,SDL_GetTicks());
        drawList(keyPanels[0],true,groupThumb(),keyBevel_);
        drawList(keyPanels[1],keyOverflow()>0,keyThumb(),keyBevel_);
        const auto controls=keyButtons();
        int help=31206;
        std::string fullLabel;
        for(size_t i=0;i<controls.size();++i) {
            const auto &b=controls[i];
            const auto r=b.rect;
            const int c=b.command;
            const bool focus=!confirmKeys_ && int(i)==focus_;
            const bool selected=c==KeyGroup+keyGroup_ || ((keyRowSelected_ || binding_) && c==KeySlot+keySlot_);
            const bool active=focus && pressed_==int(i);
            // The confirmation owns focus but preserves the selected rows
            // underneath. Otherwise only the active control is yellow.
            const bool highlighted=confirmKeys_ ? selected : binding_ ? c==KeySlot+keySlot_ : focus;
            const std::array<uint8_t,3> color=highlighted ? std::array<uint8_t,3>{255,255,0} :
                                                          std::array<uint8_t,3>{192,220,192};
            if(c>=KeyGroup) {
                if(c==KeyGroup+keyGroup_ || c==KeySlot+keySlot_) {
                    const bool group=c<KeySlot;
                    frame({r.x-1,r.y,group?236:(keyOverflow()?336:356),r.h+2},false);
                }
                int width=r.w-8;
                if(c>=KeySlot) {
                    const auto name=keyName(pendingKeys_.keys[c-KeySlot]);
                    if(binding_ && selected && bindingCaret_.visible)
                        renderer_.fillRect(r.x+r.w-(keyOverflow()?5:1)-12,r.y+19,12,2,255,255,255,255);
                    const int length=lineWidth(name,12,false);
                    width-=length+6;
                    campaignText(name,{r.x+r.w-(keyOverflow()?5:1)-length,r.y+2,length+1,17},12,false,false,color);
                }
                const auto label=hotkeyLabel(b.label,width);
                if(focus && label!=b.label)fullLabel=b.label;
                campaignText(label,{r.x+4,r.y+2,width,17},12,false,false,color);
            } else {
                panel(r,active);
                if(c==CloseKeys && r.w<20)
                    campaignText(b.label,{r.x,r.y,r.w,16},12,false,true,color);
                else campaignText(b.label,{r.x,r.y+(r.h-22)/2,r.w+(c==CloseKeys?0:1),22},19,false,true,color);
            }
            if(focus && !keyIntro_)help=c==ResetKeys?31203:c==ChangeKey?31201:c==ResetKey?31200:
                          c==CloseKeys?31207:c>=KeySlot?31206:31205;
        }
        const bool french=strings_.get(9205)=="Aide";
        const auto hint=binding_ && invalidKey_?(french?"Touche indisponible. Essayez une autre touche ou Échap.":
                                           "Unavailable key. Try another key or press Esc."):
            binding_ && keySlot_==Hotkeys::DeleteUnit?
                (french?"Suppr affecte la touche Suppr. Retour arrière pour effacer. Échap pour annuler.":
                        "Press Delete to assign it. Backspace clears the binding. Esc cancels."):
            binding_?(french?"Appuyez sur une touche. Suppr pour effacer. Échap pour annuler.":
                             "Press a key. Delete clears the binding. Esc cancels."):
            keyConflict_?singleLineOriginal(19733):fullLabel.empty()?singleLineOriginal(help):fullLabel;
        campaignText(hint,{397,515,370,78},12,true,false,{192,220,192},18);
    }
    int idleBinding(int slot) const {
        if(hotkeys_.keys[slot])return hotkeys_.keys[slot];
        return hotkeys_.keys[slot==Hotkeys::Worker?Hotkeys::WorkerAlternate:Hotkeys::MilitaryAlternate];
    }
    std::string helpKey(int code,bool panel=false) const {
        const auto key=keyName(code,panel);
        // Punctuation alone is easy to miss against the launcher scanlines.
        // Name the actual layout symbol, keeping the binding itself intact.
        const bool french=strings_.get(9205)=="Aide";
        if(key==".")return french?"Point (.)":"Period (.)";
        if(key==",")return french?"Virgule (,)":"Comma (,)";
        if(key==";")return french?"Point-virgule (;)":"Semicolon (;)";
        return key;
    }
    std::pair<int,int> helpRowLayout(const std::string &key,const std::string &description) {
        // Keep the original text columns unless a remapped chord needs
        // more room. Shrink the row only when both labels cannot fit.
        for(int pixels=captionPixels_;;--pixels) {
            const int keyWidth=lineWidth(key,pixels,captionBold_,TextRole::Caption);
            const int labelWidth=lineWidth(description,pixels,captionBold_,TextRole::Caption);
            if(keyWidth+labelWidth<=324 || pixels<=9) {
                const int width=std::max(keyWidth,std::min(99,324-labelWidth));
                return {pixels,std::min(width,324)};
            }
        }
    }
    void renderHelp() {
        // The French installation has English and Japanese resource tags.
        // Match the visible Help label for desktop-only instructions.
        const bool french=strings_.get(9205)=="Aide";
        auto label=[&](int id,const char *fallback) {
            return strings_.get(id).empty()?std::string(fallback):singleLineOriginal(id);
        };
        campaignText(label(9300,"Shortcuts"),{410,15,365,31},dialogPixels_,dialogBold_,true);
        int y=93;
        auto row=[&](const std::string &key,const std::string &description) {
            const auto [pixels,width]=helpRowLayout(key,description);
            campaignCaption(key,{434,y,width,22},false,{163,208,255},pixels);
            campaignCaption(description,{442+width,y,324-width,22},false,{255,255,255},pixels);
            y+=23;
        };
        if(twoButtonMouse_) {
            row(french?"Clic gauche":"Left click",french?"Sélectionner ou tracer un cadre":"Select or drag a selection box");
            row(french?"Clic droit":"Right click",french?"Donner un ordre ou annuler la pose":"Give an order or cancel placement");
        } else {
            row(french?"Clic gauche":"Left click",french?"Sélectionner ou donner un ordre":"Select or give an order");
            row(french?"Maj + clic":"Shift + click",french?"Modifier la sélection sans donner d’ordre":"Edit selection without giving an order");
        }
        row(helpKey(hotkeys_.keys[Hotkeys::Build])+" / "+label(19501,"Tab"),label(40062,"Buildings"));
        row("Q / E",french?"Catégorie précédente / suivante":"Previous / next building category");
        row(helpKey(hotkeys_.keys[Hotkeys::Left])+" / "+helpKey(hotkeys_.keys[Hotkeys::Right]),french?"Défilement horizontal":"Pan horizontally");
        row(french?"Molette":"Mouse wheel","Zoom");
        row(helpKey(hotkeys_.keys[Hotkeys::Center]),label(19025,"Center selection"));
        row(helpKey(idleBinding(Hotkeys::Worker)),label(19023,"Next idle worker"));
        row(helpKey(idleBinding(Hotkeys::Military)),label(19068,"Next idle military unit"));
        row("Ctrl + 0-9 / 0-9",french?"Créer / rappeler un groupe":"Store / recall a group");
        row(helpKey(hotkeys_.keys[Hotkeys::PauseGame]),label(19323,"Pause"));
        row("F8",french?"Couper ou rétablir le son":"Mute or restore sound");
        row(french?"F10 / Échap":"F10 / Esc",label(10020,"Game menu"));
        row("Cmd + Q",label(9509,"Quit"));
    }
    static constexpr int OpenAbout=60,OpenCredits=61;
    swgb::Texture *leftLogo_=nullptr,*rightLogo_=nullptr,*creditsImage_=nullptr;
    swgb::Slp creditsSheet_;
    swgb::Palette creditsPalette_;
    std::vector<std::string> creditsLines_;
    size_t noticeLines_=0;
    // The first illustration reaches the center of the text area.
    static constexpr int noticeX=436,noticeWidth=350,noticePixels=12;
    swgb::SlpImage creditsArt_;
    int creditsFrame_=-1,creditsShade_=-1;
    // The text control and illustration carousel have independent clocks.
    static constexpr int creditsWidth=492,creditsSpacing=20;
    static constexpr uint64_t creditsHold=10000,creditsFade=500;
    uint64_t creditsElapsed_=0,creditsLastStep_=0,creditsLastLine_=0;
    int creditsDistance_=0;
    Uint8 creditsButton_=0;
    int creditsLineY(size_t index) const {
        return 441+int(index)*creditsSpacing-creditsDistance_;
    }
    static constexpr int creditsLastY=422;
    bool frenchNotices() const { return strings_.get(9205)=="Aide"; }
    const char *engineNotice() const {
        return frenchNotices()?
            "Moteur libre de la communauté Galactic Genie.\n"
            "Seul le code du moteur est sous GPL v3 ou ultérieure.\n"
            "Star Wars est une marque de Lucasfilm Ltd. LLC.\n"
            "Galactic Genie n’est affilié ni à Lucasfilm ni à Disney.\n"
            "Aucune de ces sociétés ne cautionne ce projet.\n"
            "Le jeu et ses contenus restent la propriété de leurs ayants droit.":
            "Independent engine by the Galactic Genie contributors.\n"
            "GPL v3 or later covers only the engine code.\n"
            "Star Wars is a trademark of Lucasfilm Ltd. LLC.\n"
            "Galactic Genie is unaffiliated with Lucasfilm and Disney.\n"
            "Neither company endorses this project.\n"
            "The game and its assets belong to their respective owners.";
    }
    void loadCredits(const std::string &root) {
        const auto path=swgb::findFileNoCase(root+"/Data","LIST_x1.CRX");
        std::ifstream input(path,std::ios::binary);
        if(!input)return;
        std::vector<uint8_t> bytes;
        std::string error;
        if(!interfaceResources_.read(50588,bytes) || !creditsPalette_.parse(bytes,&error) ||
           !interfaceResources_.read(50188,bytes) || !creditsSheet_.parse(std::move(bytes),&error) ||
           !creditsSheet_.frameCount())return;
        std::string line;
        if(!std::getline(input,line))return;
        const auto append=[&](const std::string &line){creditsLines_.push_back(line);};
        creditsLines_.push_back("Galactic Genie");
        creditsLines_.emplace_back();
        wrapText(engineNotice(),noticeWidth,noticePixels,false,append,TextRole::Credits);
        creditsLines_.emplace_back();
        creditsLines_.emplace_back();
        creditsLines_.push_back(frenchNotices()?"Générique du jeu original":"Original game credits");
        creditsLines_.emplace_back();
        noticeLines_=creditsLines_.size();
        do {
            if(!line.empty() && line.back()=='\r')line.pop_back();
            if(line.empty()) {creditsLines_.emplace_back();continue;}
            char *text=SDL_iconv_string("UTF-8","ISO-8859-1",line.c_str(),line.size()+1);
            if(!text)continue;
            wrapText(text,creditsWidth,16,false,append,TextRole::Credits);
            SDL_free(text);
        } while(std::getline(input,line));
    }
    static int creditsShade(uint64_t phase) {
        if(phase<=creditsHold)return 0;
        // The palette timer stores seconds as a float after subtracting
        // elapsed time on the return leg. It truncates the squared fraction.
        const auto elapsed=phase-creditsHold;
        const double seconds=double(elapsed%creditsFade)*0.001f;
        const float remaining=float(elapsed<creditsFade?seconds:0.5-seconds);
        return int(double(remaining)*remaining*400);
    }
    swgb::Palette creditsColors(int shade) const {
        auto palette=creditsPalette_;
        for(size_t i=0;i<palette.colors.size();++i) {
            // The original keeps the text ink and white untouched.
            if(i==76 || i==255)continue;
            auto &c=palette.colors[i];
            c.r-=c.r*shade/100;
            c.g-=c.g*shade/100;
            c.b-=c.b*shade/100;
        }
        return palette;
    }
    void renderCredits() {
        // Keep only the current illustration decoded. The full sheet is
        // much larger than the other interface textures.
        constexpr auto cycle=creditsHold+2*creditsFade;
        const auto phase=creditsElapsed_%cycle;
        const int frame=int(((creditsElapsed_+creditsFade)/cycle)%creditsSheet_.frameCount());
        const int shade=creditsShade(phase);
        if(frame!=creditsFrame_ || shade!=creditsShade_) {
            std::string error;
            if(frame!=creditsFrame_ && !creditsSheet_.decode(frame,creditsArt_,&error))
                throw std::runtime_error(error);
            auto *next=spriteTexture(creditsArt_,creditsColors(shade));
            if(creditsImage_)renderer_.destroyTexture(creditsImage_);
            creditsImage_=next;creditsFrame_=frame;creditsShade_=shade;
        }
        image(creditsImage_,0,0);
        for(size_t i=0;i<creditsLines_.size();++i) {
            const int y=creditsLineY(i);
            if(y<131 || y>creditsLastY || creditsLines_[i].empty())continue;
            const auto &ink=creditsPalette_[76];
            const bool notice=i<noticeLines_;
            campaignText(creditsLines_[i],{notice?noticeX:300,y,notice?noticeWidth:creditsWidth,18},
                         notice?noticePixels:16,false,true,{ink.r,ink.g,ink.b});
        }
    }
    SDL_Point aboutOrigin() const {return {width()/2-290,height()/2-261};}
    void renderAbout() {
        const auto o=aboutOrigin();
        drawDialogPanel({o.x,o.y,580,522});
        renderer_.fillRect(o.x+10,o.y+10,560,450,0,0,0,255);
        image(leftLogo_,o.x+15,o.y+14);
        image(rightLogo_,o.x+438,o.y+14);
        campaignText(original(9241),{o.x+142,o.y+25,296,40},15,false,true);
        const std::array<uint8_t,3> heading={110,166,235};
        campaignText("Galactic Genie",{o.x+142,o.y+70,296,20},16,true,true,heading);
        campaignText(engineNotice(),{o.x+20,o.y+115,540,100},14,false,true,{255,255,255},16);
        campaignText(frenchNotices()?"Mentions du jeu original":"Original game notices",
                     {o.x+25,o.y+220,530,20},14,true,false,heading);
        campaignText(original(9247),{o.x+25,o.y+244,530,210},13,false,false,{255,255,255},17);
    }
    void set(Screen s) {
        if(s==Screen::Campaigns || s==Screen::Missions) refreshProgress();
        if(s==Screen::Chat) {
            chatFocused_=true;
            chatCaret_.restart();
        }
        sliderDrag_=-1;
        pickingHelp_=false;diplomacyHelp_=0;
        difficultyList_=false;setupOpen_=0;setupHelp_=false;screen_=s;pressed_=hovered_=-1;
        // The F10 panel starts on Cancel, including after leaving Options.
        focus_=s==Screen::Pause ? int(pageButtons(false).size())-1 : 0;
        // Returning from Hotkeys also puts keyboard focus on OK. Keep the
        // pending settings intact instead of opening a new Options session.
        if(s==Screen::Options && overlay()) {
            const auto controls=pageButtons(false);
            for(size_t i=0;i<controls.size();++i)
                if(controls[i].command==ApplyOptions) focus_=int(i);
        }
    }
    void closeDifficultyChoices() {
        difficultyList_=false;
        focus_=int(campaignButtons().size())-1;
        hovered_=pressed_=-1;
    }
    void closeSetupChoices() {
        hovered_=pressed_=-1;
        focus_=setupParent_;
        setupOpen_=0;
    }
#ifdef __APPLE__
    void configureFonts() {
        nativeText_.family(original(102));
        captionText_.family(original(119));
        buttonText_.family(original(146));
        // The panel, pause caption and objective roles have separate
        // language resources even when all three select the same face.
        pauseButtonText_.family(original(110));
        pauseCaptionText_.family(original(113));
        objectiveText_.family(original(170));
        auto fontRole=[&](int id,int &pixels,bool &bold) {
            const auto &size=original(id+1); size_t consumed=0;
            const int points=std::stoi(size,&consumed);
            if(consumed!=size.size() || points<1 || points>72 || (original(id+2)!="N" && original(id+2)!="B"))
                throw std::runtime_error("Invalid interface font definition: "+std::to_string(id));
            // shortcut: font-role assignments and 96-DPI sizing need runtime GDI confirmation.
            pixels=int(std::lround(points*96.0/72.0)); bold=original(id+2)=="B";
        };
        fontRole(170,objectivePixels_,objectiveBold_);
        fontRole(113,pausePixels_,pauseBold_);
        // The stock 20-point role renders at 28 pixels in the paused viewport.
        if(pausePixels_==27)pausePixels_=28;
        fontRole(119,captionPixels_,captionBold_);
        fontRole(146,buttonPixels_,buttonBold_);
        fontRole(110,dialogPixels_,dialogBold_);
    }
#endif
public:
    Menu(swgb::Renderer &renderer, const std::string &root, const Preferences &settings = {}) : renderer_(renderer)
#ifdef __APPLE__
        , nativeText_(renderer)
#endif
    {
        recordings_=tauntFiles(std::filesystem::path(root)/"Taunt");
        chat_.indexRecordings(recordings_);
        if(!settings.valid()) throw std::runtime_error("Invalid menu settings");
        scrollDelay_=settings.scrollDelay;
        matchSize_=settings.matchSize;
        audioTaunts_=settings.audioTaunts;
        oneClickGarrison_=settings.oneClickGarrison;
        friendOrEnemyColors_=settings.friendOrEnemyColors;
        twoButtonMouse_=settings.twoButtonMouse;
        terrainDetail_=settings.terrainDetail;hotkeys_=settings.hotkeys;
        music_=settings.music;effects_=settings.effects;humanCiv_=settings.humanCiv;aiCiv_=settings.aiCiv;
        populationLimit_=settings.population;initiallyExplored_=settings.explored;conquest_=settings.conquest;
        std::string languageError;
        if(!strings_.load(root+"/language.dll",&languageError) ||
           !strings_.load(root+"/language_x1.dll",&languageError,true))
            throw std::runtime_error(languageError);
#ifdef __APPLE__
        configureFonts();
#endif
        // Read expansion first, matching Assets' resource precedence.
        campaignDirectory_=root+"/Campaign";
        trainingAvailable_=!campaignFile(campaignDirectory_,"XCAM8.cpx").empty();
        completed_=settings.completedMissions;difficulty_=settings.campaignDifficulty;
        auto &resources=interfaceResources_; std::string error;
        resources.add(swgb::findFileNoCase(root + "/Data", "interfac_x1.drs"));
        resources.add(swgb::findFileNoCase(root + "/Data", "interfac.drs"));
        std::vector<uint8_t> bytes; swgb::Palette palette; swgb::Slp slp;
        if (!resources.read(53237, bytes) || !palette.parse(bytes, &error) ||
            !resources.read(53233, bytes) || !slp.parse(std::move(bytes), &error))
            throw std::runtime_error("Clone Campaigns menu resources missing: " + error);
        background_ = sprite(slp, palette, 0);
        singlePanel_=sprite(slp,palette,0,53233);
        for(auto &art:sidebar_)art.texture=sprite(slp,palette,art.frame);
        trainingHighlight_ = sprite(slp,palette,24);
        trainingPressed_ = sprite(slp,palette,23);
        singleHighlight_ = sprite(slp,palette,36);
        singlePressed_ = sprite(slp,palette,35);
        optionsHighlight_ = sprite(slp,palette,12);
        optionsPressed_ = sprite(slp,palette,11);
        auto originalArt = [&](int slpId, int paletteId) {
            swgb::Palette p; swgb::Slp sheet;
            if(!resources.read(paletteId,bytes) || !p.parse(bytes,&error) ||
               !resources.read(slpId,bytes) || !sheet.parse(bytes,&error))
                throw std::runtime_error("Interface resource missing: " + std::to_string(slpId) + " " + error);
            return sprite(sheet,p,0,slpId);
        };
        auto focusColor=[&](int id) -> std::array<uint8_t,3> {
            if(!resources.read(id,bytes)) throw std::runtime_error("Missing interface design: "+std::to_string(id));
            std::istringstream file(std::string(bytes.begin(),bytes.end())); std::string line;
            while(std::getline(file,line)) {
                std::istringstream fields(line); std::string key; fields>>key;
                if(key!="focus_color1") continue;
                int red,green,blue;
                if(!(fields>>red>>green>>blue) || red<0 || red>255 || green<0 || green>255 || blue<0 || blue>255)
                    throw std::runtime_error("Invalid interface focus color");
                return {uint8_t(red),uint8_t(green),uint8_t(blue)};
            }
            throw std::runtime_error("Interface design has no focus color");
        };
        mainFocus_=focusColor(53232); setupFocus_=focusColor(50053);
        loadBevel(53232,palette,mainBevel_);
        swgb::Palette dialogPalette;
        if(!resources.read(50500,bytes) || !dialogPalette.parse(bytes,&error))
            throw std::runtime_error("Missing dialog palette");
        loadBevel(50015,dialogPalette,pauseBevel_);
        rowColors_={dialogPalette[19],dialogPalette[225],dialogPalette[35],dialogPalette[81]};
        loadBevel(50018,dialogPalette,optionsBevel_);
        swgb::Slp arrows;
        if(!resources.read(50606,bytes) || !arrows.parse(bytes,&error))
            throw std::runtime_error("Missing options controls: "+error);
        treeSelection_=dialogPalette[238];
        treeHighlight_=dialogPalette[132];
        treeShade_=dialogPalette[129];
        swgb::Slp treeMark;
        if(resources.read(53211,bytes) && treeMark.parse(bytes,&error) && treeMark.frameCount())
            treeMark_=sprite(treeMark,dialogPalette,0);
        swgb::Slp treeArrows;
        if(resources.read(53004,bytes) && treeArrows.parse(bytes,&error) && treeArrows.frameCount()>=2)
            treeArrows_={sprite(treeArrows,dialogPalette,1),sprite(treeArrows,dialogPalette,0)};
        // The Chat dialog uses btn_mute frames 0 and 2 (460648).
        swgb::Slp mute;
        if(resources.read(50791,bytes) && mute.parse(bytes,&error) && mute.frameCount()>=3)
            chatMuteSprites_={sprite(mute,dialogPalette,0),sprite(mute,dialogPalette,2)};
        selectedRadio_=sprite(arrows,dialogPalette,2);
        sliderSprites_={sprite(arrows,dialogPalette,8),sprite(arrows,dialogPalette,10),sprite(arrows,dialogPalette,0)};
        // The F10 design (50015) names popup design 50007.
        loadBevel(50007,dialogPalette,confirmationBevel_);
        confirmationFocus_=focusColor(50007);
        dialogShade_=dialogPalette[97];
        confirmationArt_=originalArt(50212,50500);
        leftLogo_=originalArt(53201,50500);
        rightLogo_=originalArt(53203,50500);
        loadCredits(root);
        pauseFocus_=focusColor(50015); optionsFocus_=focusColor(50018);
        resultArt_[0]=originalArt(50149,50531);
        swgb::Palette resultPalette;
        if(!resources.read(50531,bytes) || !resultPalette.parse(bytes,&error))
            throw std::runtime_error("Missing results palette");
        loadBevel(50061,resultPalette,resultBevel_);
        for(int id:{50765,50768}) {
            swgb::Slp sheet;
            if(!resources.read(id,bytes) || !sheet.parse(std::move(bytes),&error))
                throw std::runtime_error("Missing results controls");
            for(int i=0;i<2;++i)resultArt_[(id==50765?1:3)+i]=sprite(sheet,resultPalette,i);
        }
        resultArt_[5]=originalArt(50763,50531);
        for(int id:{50762,50766}) {
            swgb::Slp sheet;
            if(!resources.read(id,bytes) || !sheet.parse(std::move(bytes),&error))
                throw std::runtime_error("Missing statistics graphics");
            for(int i=0;i<(id==50762?8:9);++i)
                resultArt_[(id==50762?6:14)+i]=sprite(sheet,resultPalette,i);
        }
        setup_=originalArt(50104,50533);
        swgb::Palette setupPalette;
        if(!resources.read(50533,bytes) || !setupPalette.parse(bytes,&error))
            throw std::runtime_error("Missing Standard Game palette");
        loadBevel(50053,setupPalette,setupBevel_);
        // The Standard Game design names btnmain. Its drop-down arrow
        // uses the setup palette, separate from the Options sliders.
        swgb::Slp setupControls;
        swgb::SlpImage arrow;
        if(resources.read(52064,bytes) && setupControls.parse(std::move(bytes),&error) &&
           setupControls.decode(10,arrow,&error) && arrow.width==39 && arrow.height==39)
            setupArrow_=spriteTexture(arrow,setupPalette);
        if(setupControls.frameCount()>16 && setupControls.decode(16,arrow,&error) &&
           arrow.width==39 && arrow.height==39)
            setupTreeIcon_=spriteTexture(arrow,setupPalette);
        pauseArt_=originalArt(50222,50500);
        chatArt_=originalArt(50224,50500);
        if(resources.read(50226,bytes))largeChatArt_=originalArt(50226,50500);
        diplomacyArt_=originalArt(50221,50500);
        swgb::Slp gifts;
        if(resources.read(50732,bytes) && gifts.parse(bytes,&error) && gifts.frameCount()>=4) {
            constexpr int frames[]={0,2,3,1};
            for(int col=0;col<4;++col)tributeIcons_[col]=sprite(gifts,dialogPalette,frames[col]);
        }
        keyArt_=originalArt(50103,50532);
        swgb::Palette keyPalette;
        if(!resources.read(50532,bytes) || !keyPalette.parse(bytes,&error))
            throw std::runtime_error("Missing hotkey palette");
        loadBevel(50084,keyPalette,keyBevel_);
        // Design 50084 uses monochrome glyphs from the middle 12x12 of
        // the list controls. The background around the glyph is opaque.
        swgb::Slp controls;
        if(!resources.read(50688,bytes) || !controls.parse(bytes,&error))
            throw std::runtime_error("Missing hotkey list controls");
        auto keySprite=[&](int frame,int mask,int ink) {
            swgb::SlpImage img;
            if(!controls.decode(frame,img,&error) || img.width!=39 || img.height!=39)
                throw std::runtime_error("Invalid hotkey list control");
            std::array<uint8_t,12*12*4> pixels{};
            for(int i=0;i<144;++i) {
                const auto color=keyPalette[img.index[(13+i/12)*39+13+i%12]==mask?ink:0];
                pixels[4*i]=color.r;pixels[4*i+1]=color.g;pixels[4*i+2]=color.b;pixels[4*i+3]=255;
            }
            return renderer_.createTexture(12,12,pixels.data());
        };
        keyScrollSprites_={keySprite(8,240,241),keySprite(10,240,241),keySprite(0,130,163)};
        optionsArt_=originalArt(50225,50500);
        auto loadBmp = [&](const char *name, bool transparent) -> swgb::Texture * {
            SDL_Surface *bmp = SDL_LoadBMP((root + "/Launcher/" + name).c_str());
            if (!bmp) return nullptr;
            SDL_Surface *rgba = SDL_ConvertSurfaceFormat(bmp, SDL_PIXELFORMAT_RGBA32, 0);
            SDL_FreeSurface(bmp);
            if (!rgba) throw std::runtime_error(SDL_GetError());
            std::vector<uint8_t> pixels(size_t(rgba->w)*rgba->h*4);
            for(int y=0;y<rgba->h;++y) {
                const auto *row=static_cast<uint8_t *>(rgba->pixels)+y*rgba->pitch;
                std::copy(row,row+rgba->w*4,pixels.data()+size_t(y)*rgba->w*4);
            }
            if(transparent) for(size_t i=0;i<pixels.size();i+=4)
                if(pixels[i]==0 && pixels[i+1]==0 && pixels[i+2]==0) pixels[i+3]=0;
            auto *texture=renderer_.createTexture(rgba->w,rgba->h,pixels.data());
            SDL_FreeSurface(rgba);
            return texture;
        };
        launcher_=loadBmp("Product.bmp",false);
        button_=loadBmp("unselect.bmp",true);
        focused_=loadBmp("focused.bmp",true);
#ifndef __APPLE__
        const auto &face = swgb::font::faces[2];
        font_ = renderer_.createMaskTexture(face.atlasW, face.atlasH, face.alpha);
#endif
    }
    ~Menu() {
        for(auto *t:resultArt_)if(t)renderer_.destroyTexture(t);
        for(auto *t:chatMuteSprites_) if(t) renderer_.destroyTexture(t);
        if(selectedRadio_) renderer_.destroyTexture(selectedRadio_);
        if(setupArrow_)renderer_.destroyTexture(setupArrow_);
        if(setupTreeIcon_)renderer_.destroyTexture(setupTreeIcon_);
        if(treeMark_) renderer_.destroyTexture(treeMark_);
        for(auto *t:treeArrows_) if(t) renderer_.destroyTexture(t);
        for(auto *t:keyScrollSprites_) if(t) renderer_.destroyTexture(t);
        for(auto *t:sliderSprites_) if(t) renderer_.destroyTexture(t);
        for(auto *t:tributeIcons_) if(t) renderer_.destroyTexture(t);
        for(const auto &art:sidebar_) if(art.texture) renderer_.destroyTexture(art.texture);
        for (auto *t : {leftLogo_,rightLogo_,creditsImage_,background_, singlePanel_, launcher_, font_, button_, focused_, setup_, diplomacyArt_, chatArt_, largeChatArt_, pauseArt_, confirmationArt_, optionsArt_, keyArt_, fileWarningArt_, saveArt_[0], saveArt_[1], trainingHighlight_, trainingPressed_, singleHighlight_, optionsHighlight_, singlePressed_, optionsPressed_}) if (t) renderer_.destroyTexture(t);
    }
    void setProgressPath(const std::filesystem::path &path) { progressPath_=path; }
    Screen screen() const { return screen_; }
    bool playing() const { return screen_ == Screen::Playing; }
    const Hotkeys &hotkeys() const { return hotkeys_; }
    std::string hudShortcut(int label,GridCommand command=GridCommand::None) const {
        int slot;
        if(command!=GridCommand::None) {
            switch(command) {
            case GridCommand::AttackGround: slot=Hotkeys::AttackGround; break;
            case GridCommand::Convert: slot=Hotkeys::Convert; break;
            case GridCommand::Deploy: slot=Hotkeys::Deploy; break;
            case GridCommand::Garrison: slot=Hotkeys::Garrison; break;
            case GridCommand::Repair: slot=Hotkeys::Repair; break;
            case GridCommand::Rally: slot=Hotkeys::Rally; break;
            case GridCommand::Stop: slot=Hotkeys::Stop; break;
            case GridCommand::Pack: slot=Hotkeys::Pack; break;
            case GridCommand::Unload: slot=Hotkeys::Unload; break;
            case GridCommand::DefensePage: slot=Hotkeys::DefensePage; break;
            case GridCommand::MilitaryPage: slot=Hotkeys::MilitaryPage; break;
            case GridCommand::DeleteUnit: slot=Hotkeys::DeleteUnit; break;
            default:
                const auto found=std::find(std::begin(contextCommands),std::end(contextCommands),command);
                if(found==std::end(contextCommands))return {};
                slot=Hotkeys::contextSlot(int(found-std::begin(contextCommands)));
            }
        } else switch(label) {
        case 19023: slot=Hotkeys::Worker; break;
        case 19068: slot=Hotkeys::Military; break;
        case 4124: slot=Hotkeys::Heal; break;
        case 19214: slot=Hotkeys::Build; break;
        case 19300: slot=Hotkeys::Objectives; break;
        case 19301: slot=Hotkeys::Chat; break;
        case 19298: slot=Hotkeys::Diplomacy; break;
        case 19282: slot=Hotkeys::Technology; break;
        case 40050: slot=Hotkeys::MapNormal; break;
        case 40051: slot=Hotkeys::MapCombat; break;
        case 40053: slot=Hotkeys::MapEconomic; break;
        case 40049: slot=Hotkeys::MapTerrain; break;
        case 4140: slot=Hotkeys::Flare; break;
        case 4116: case 4117: slot=Hotkeys::Statistics; break;
        default: return {}; // F10 is already part of the installed menu help.
        }
        const bool idle=slot==Hotkeys::Worker || slot==Hotkeys::Military;
        const int code=idle?idleBinding(slot):hotkeys_.keys[slot];
        if(!code)return {};
        auto text=strings_.get(19732);
        const auto marker=text.find("%s");
        if(marker==std::string::npos)return {};
        return text.replace(marker,2,idle?helpKey(code,true):keyName(code,true));
    }
    Preferences preferences() const {
        // A pending victory can be retried on quit before a profile exists.
        // Never publish previews when creating that first profile.
        const bool preview=screen_==Screen::Options || screen_==Screen::Keys;
        return {preview?savedMusic_:music_,preview?savedEffects_:effects_,humanCiv_,aiCiv_,
                populationLimit_,initiallyExplored_,conquest_,
                screen_==Screen::Difficulty?savedDifficulty_:difficulty_,completed_,
                preview?savedScrollDelay_:scrollDelay_,matchSize_,audioTaunts_,oneClickGarrison_,friendOrEnemyColors_,twoButtonMouse_,terrainDetail_,hotkeys_};
    }
    bool conquest() const {return conquest_;}
    int populationLimit() const {return populationLimit_;}
    int humanCiv() const {return humanCiv_;}
    int aiCiv() const {return aiCiv_;}
    bool aridMap() const {return aridMap_;}
    int resourceTier() const {return aridMap_?resourceTier_:0;}
    int skirmishDifficulty() const {return aridMap_ && conquest_?skirmishDifficulty_:2;}
    int startingAge() const {return aridMap_?startingAge_:2;}
    bool campaignSelected() const {return bool(archive_) && mission_>0;}
    std::string windowTitle(bool paused,bool muted) const {
        if(!playing() && !overlay()) return "Galactic Genie — Clone Campaigns";
        std::string title="Galactic Genie — ";
        if(campaignSelected()) {
            const int base=campaignString(campaign_);
            title+=singleLineOriginal(base)+" — "+singleLineOriginal(base+mission_);
        } else {
            const auto &label=strings_.get(9226);
            title+=label.empty()?"Skirmish":label;
        }
        // Menu overlays suspend play independently of the F3 pause flag.
        if(overlay()) return title+" | "+original(9001)+(muted?" | "+soundLabel(true):"");
        const auto pauseKey=keyName(hotkeys_.keys[Hotkeys::PauseGame]);
        title+=paused?" | "+original(9001)+" ("+pauseKey+")":" | "+keyName(hotkeys_.keys[Hotkeys::Build])+": "+singleLineOriginal(9956)+" | "+pauseKey+": "+original(19323);
        return title+" | "+soundLabel(muted);
    }
    std::string savedMissionTitle(const CampaignPosition &saved) const {
        if(!saved.valid())return {};
        const int base=campaignString(saved.episodeII,saved.campaign);
        if(strings_.get(base).empty() || strings_.get(base+saved.mission).empty())return {};
        return singleLineOriginal(base)+" — "+singleLineOriginal(base+saved.mission);
    }
    bool loadMission(swgb::Scenario &scene,std::string &error,CampaignPosition *position=nullptr) const {
        std::vector<uint8_t> bytes;
        if(!campaignSelected() || !archive_->read(size_t(mission_-1),bytes,&error) || !scene.load(bytes,&error))
            return false;
        if(position) *position={episodeII_,campaign_,mission_,difficulty_,uint32_t(crc32(0,bytes.data(),bytes.size()))};
        return true;
    }
    bool restoreMission(const CampaignPosition &saved,swgb::Scenario &scene,std::string &error) {
        if(!saved.valid()) return false;
        episodeII_=saved.episodeII;
        showCampaigns(0);
        if(screen_!=Screen::Campaigns || campaignLocked(saved.campaign)) return false;
        showCampaigns(saved.campaign);
        if(screen_!=Screen::Missions || saved.mission>completed_[campaignIndex()]+1) return false;
        mission_=saved.mission;
        CampaignPosition installed;
        if(!loadMission(scene,error,&installed) || installed.checksum!=saved.checksum) return false;
        difficulty_=saved.difficulty;
        return true;
    }
    void cancelRestore(int previousDifficulty) {
        difficulty_=previousDifficulty;
        archive_.reset();campaign_=mission_=0;
        set(Screen::SinglePlayer);
    }
    void showMissionObjectives(std::vector<std::pair<std::string,bool>> rows,bool initial=false) {
        campaignArt_.loadObjectives();
        if(!campaignSelected()) missionText_={original(conquest_?9823:13016),"",""};
        activeObjectives_=std::move(rows);initialObjectives_=initial;
        set(Screen::Objectives);selectObjectiveTab(0);
    }
    void prepareMissionObjectives(const swgb::Scenario &scene,std::vector<std::pair<std::string,bool>> rows) {
        missionText_={scene.instructions,scene.hints,scene.scouts};
        for(size_t i=0;i<missionText_.size();++i) {
            const auto &value=strings_.get(scene.briefingStringIds[i]);
            if(!value.empty()) missionText_[i]=value;
        }
        showMissionObjectives(std::move(rows),true);
    }
    int difficulty() const {return difficulty_;}
    void startFailed(const std::string &error) {showStartError(error,campaignSelected()?Screen::Missions:Screen::Setup);}
    bool initiallyExplored() const { return initiallyExplored_; }
    int musicVolume() const { return music_; }
    void setMatchSpeed(int speed) { speed_=pendingSpeed_=speed; }
    int matchSpeed() const { return speed_; }
    int scrollDelay() const { return scrollDelay_; }
    int effectsVolume() const { return effects_; }
    bool overlay() const {
        return screen_ == Screen::About || screen_ == Screen::Chat || screen_ == Screen::Objectives || (screen_ == Screen::Technology && !setupTree_) || screen_ == Screen::Diplomacy || screen_ == Screen::Pause || confirming() ||
               (screen_ == Screen::Options && return_ == Screen::Pause);
    }
    int width() const { return screen_ == Screen::Launcher ? 501 : (playing() || overlay()) ? matchSizes[matchSize_].width : 800; }
    int height() const { return screen_ == Screen::Launcher ? 482 : (playing() || overlay()) ? matchSizes[matchSize_].height : 600; }
    SDL_Rect restoreCancelButton() const {
        return {width()/2-96,height()/2+13,192,30};
    }
    void drawRestoreProgress(const std::string &status,const std::string &cancel,int percent,bool pushed) {
        drawDialogPanel(confirmationBox());
        const auto box=confirmationBox();
        campaignText(status,{box.x+8,box.y+10,box.w-16,26},dialogPixels_,dialogBold_,true);
        const SDL_Rect bar{box.x+24,box.y+37,box.w-48,16};
        bevel(bar,confirmationBevel_,false);
        renderer_.fillRect(bar.x+3,bar.y+3,bar.w-6,bar.h-6,0,0,0,255);
        const int fill=(bar.w-6)*std::clamp(percent,0,100)/100;
        const auto &c=confirmationFocus_;
        if(fill)renderer_.fillRect(bar.x+3,bar.y+3,fill,bar.h-6,c[0],c[1],c[2],255);
        const auto button=restoreCancelButton();
        shadeDialogButton(button,confirmationBox().y);
        bevel(button,confirmationBevel_,pushed);
#ifdef __APPLE__
        drawPanelLabel(cancel,button,pushed,true,c);
#else
        campaignText(cancel,{button.x,button.y+6,button.w,24},dialogPixels_,dialogBold_,true,c);
#endif
    }
    bool saveShortcut(const SDL_Event &event) const {
        return playing() && event.type==SDL_KEYDOWN && !event.key.repeat &&
               hotkeyCode(event.key.keysym)==hotkeys_.keys[Hotkeys::SaveGame];
    }
    bool handleSpeedKey(const SDL_Keysym &key) {
        const int code=hotkeyCode(key);
        if(code!=Hotkeys::keypadMinus && code!=Hotkeys::keypadPlus)return false;
        setMatchSpeed(std::clamp(speed_+(code==Hotkeys::keypadPlus?1:-1),0,2));
        return true;
    }
    bool handleColorKey(swgb::Game &game,const SDL_Keysym &key) {
        if(hotkeyCode(key)!=Hotkeys::defaults[Hotkeys::PlayerColors])return false;
        friendOrEnemyColors_=!friendOrEnemyColors_;
        game.setFriendOrEnemyColors(friendOrEnemyColors_);
        return true;
    }
    bool handleClockKey(const SDL_Keysym &key) {
        if(hotkeyCode(key)!=Hotkeys::function+11)return false;
        clockVisible_=!clockVisible_;
        return true;
    }
    void resetClock() { clockVisible_=false; }
    void drawGameClock(const swgb::Game &game) {
        if(!clockVisible_)return;
        const int seconds=game.elapsedGameSeconds();
        char time[32];
        std::snprintf(time,sizeof(time),"%02d:%02d:%02d",seconds/3600,seconds/60%60,seconds%60);
        const auto label=std::string(time)+" ("+original(9432+speed_)+") ("+
            original(11216+std::clamp(game.matchDifficulty(),0,4))+")";
        // Draw before beginOverlay resets the world transform. The
        // instruction renderer compensates for zoom in its glyphs.
        renderer_.drawScenarioInstruction(label,4.f/game.zoom(),4.f/game.zoom(),255,255,255);
    }
    void drawPauseCaption(int w,int h) {
        const auto &label=original(9001);
        // The pause panel is centered inside the playable viewport.
        const int centerY=(h-int(swgb::classicHudHeight(w)))/2;
#ifdef __APPLE__
        const int x=w/2-pauseCaptionText_.width(label,pausePixels_,pauseBold_,true)/2;
        const int y=centerY-(pauseCaptionText_.height(label,pausePixels_,pauseBold_,true)+1)/2-2;
        pauseCaptionText_.drawColored(label,x,y,255,255,255,pausePixels_,pauseBold_,1,true,1,true);
#else
        text(label,(w-int(label.size())*8)/2,centerY-5);
#endif
    }
    void showTechnology(const swgb::Game &game,swgb::Assets &assets) {
        setupTree_=false;
        treeViews_=game.matchTechnologyTrees();
        treeAssets_=&assets;
        treePages_.clear();
        selectTree(0);
        if(!treePages_.empty()) set(Screen::Technology);
    }
    void previewTechnology(const swgb::Game &game,swgb::Assets &assets) {
        if(screen_!=Screen::Setup)return;
        treeViews_.clear();
        treePages_.clear();
        size_t selected=0;
        for(int civ=1;civ<=8;++civ) {
            auto view=game.technologyTreeView(civ);
            if(view.branches.empty())continue;
            if(civ==humanCiv_)selected=treeViews_.size();
            treeViews_.push_back(std::move(view));
        }
        if(treeViews_.empty())return;
        treeAssets_=&assets;
        setupTree_=true;
        selectTree(selected);
        if(!treePages_.empty())set(Screen::Technology);
    }
    bool twoButtonMouse() const { return twoButtonMouse_; }
    bool buildingGarrison(SDL_Keymod mods) const { return oneClickGarrison_ || (mods & KMOD_ALT); }
    const LocalChat::Recordings &recordings() const { return recordings_; }
    int chatVoice() const {
        return audioTaunts_ && !chat_.history.empty()?chat_.history.back().voice:0;
    }
    uint16_t mutedChatPlayers() const { return chatMuted_; }
    void resetChat() { chatMuted_=0;chat_=LocalChat{};chat_.indexRecordings(recordings_);chatRows_.clear();chatExcluded_.fill(false);reviewedLine_=-1; }
    // Match review is read-only. Keep it independent of the dialog's page
    // and never send a taunt or suspend gameplay while browsing messages.
    bool reviewChat(const SDL_Keysym &key,Uint32 now) {
        const int code=hotkeyCode(key);
        if(code!=Hotkeys::pageUp && code!=Hotkeys::pageDown)return false;
        if(chat_.history.empty())return true;
        const int last=int(chat_.history.size())-1;
        if(reviewedLine_<0 || now-reviewedAt_>=5000)reviewedLine_=last;
        else reviewedLine_=std::clamp(reviewedLine_+(code==Hotkeys::pageUp?-1:1),0,last);
        reviewedAt_=now;
        return true;
    }
    const LocalChat::Line *reviewedChat(Uint32 now) const {
        return reviewedLine_>=0 && now-reviewedAt_<5000 ? &chat_.history[reviewedLine_] : nullptr;
    }
    void showChat(const swgb::Game &game) {
        skirmishChat_=game.skirmishActive();
        diplomacy_=game.diplomacyRows();
        chat_.showCommands(false);
        chat_.clearDraft();
        chat_.historyOffset=0;chatDrag_=-1;reviewedLine_=-1;
        set(Screen::Chat);
        layoutChatHistory();
    }
    const LocalChat &chat() const { return chat_; }
    // The engine owns staged gifts and records clicks, including paused
    // frames. Only question-mark help is consumed by the desktop.
    void prepareTribute(const swgb::Game &game,swgb::InputState &in) {
        in.diplomacyPanel=game.tributeOpen() && game.matchResult()<0;
        if(!in.diplomacyPanel)return;
        if(pickingHelp_)diplomacy_=game.diplomacyRows();
        const SDL_Point p{int(in.pointerX),int(in.pointerY)};
        const auto box=diplomacyBox();
        const SDL_Rect help{box.x+684,box.y+378,30,30};
        if(pickingHelp_ || diplomacyHelp_) {
            if(in.selectPressed || in.commandPressed || in.menuBack || in.menuActivate) {
                diplomacyHelp_=pickingHelp_ && in.selectPressed ? diplomacyTopic(p,true) : 0;
                pickingHelp_=false;
                in.selectPressed=in.commandPressed=in.menuBack=in.menuActivate=false;
            }
        } else if(in.selectPressed && SDL_PointInRect(&p,&help)) {
            pickingHelp_=true;
            in.selectPressed=false;
        }
    }
    void drawTribute(const swgb::Game &game,SDL_Point pointer,bool held) {
        // Reuse the sheet, text renderer and footer without navigating away
        // from the live match or changing its pause state.
        const auto previous=screen_;
        const int focus=focus_,pressed=pressed_,hover=hovered_;
        screen_=Screen::Diplomacy;
        diplomacy_=game.diplomacyRows();
        focus_=0;pressed_=hovered_=-1;
        const auto controls=buttons(false);
        for(size_t i=0;i<controls.size();++i)
            if(SDL_PointInRect(&pointer,&controls[i].rect)) {
                focus_=hovered_=int(i);
                if(held)pressed_=int(i);
            }
        render(false,false,&game,pointer,held);
        screen_=previous;focus_=focus;pressed_=pressed;hovered_=hover;
    }
    void showDiplomacy(const swgb::Game &game) {
        diplomacy_=game.diplomacyRows();
        set(Screen::Diplomacy);
    }
    // Finish before the desktop selects a surface. Switching back to a
    // larger match during render would misinterpret an 800x600 frame.
    void advanceCredits(Uint32 milliseconds) {
        if(screen_!=Screen::Credits)return;
        creditsElapsed_+=milliseconds;
        // The default credits control advances once per eligible visit.
        // A slow frame must not skip several names on the next visit.
        if(creditsElapsed_-creditsLastStep_>=47) {
            creditsLastStep_=creditsElapsed_;
            creditsDistance_+=2;
            if(!creditsLastLine_ && creditsLineY(creditsLines_.size()-1)<=creditsLastY)
                creditsLastLine_=creditsElapsed_;
        }
        if(creditsLastLine_ && creditsElapsed_-creditsLastLine_>12000)play();
    }
    void openFiles(bool saving,std::vector<std::string> names) {
        const auto from=screen_==Screen::Files?files_.from:screen_;
        const int focus=screen_==Screen::Files?files_.previousFocus:focus_;
        const int hover=screen_==Screen::Files?files_.previousHover:hovered_;
        files_={saving,saving,from,std::move(names),{}};
        files_.previousFocus=focus;files_.previousHover=hover;
        if(!files_.names.empty()) {
            if(saving)files_.focus=0;
            else files_.select(0);
        }
        chatCaret_.restart();
        set(Screen::Files);
    }
    void refreshAfterRemoval(std::vector<std::string> names) {
        // The catalogue is sorted. Keep the next surviving entry in view
        // even if another save appeared or disappeared during confirmation.
        const int next=int(std::lower_bound(names.begin(),names.end(),files_.name)-names.begin());
        const int first=files_.first;
        openFiles(files_.saving,std::move(names));
        files_.first=std::min(first,files_.overflow());
        if(!files_.saving)files_.select(next);
        else if(!files_.names.empty())files_.focus=files_.first;
    }
    const std::string &fileName() const {return files_.name;}
    bool savingFile() const {return screen_==Screen::Files && files_.saving;}
    void pause() { if (playing()) set(Screen::Pause); }
    void main() {archive_.reset();campaign_=mission_=0;set(Screen::Main);}
    bool recordCampaignVictory() {
        if(!campaignSelected() || completed_[campaignIndex()]>=mission_) return false;
        completed_[campaignIndex()]=mission_;
        return true;
    }
    void showAchievements(const swgb::Game &game) {
        captureResults(game);
        set(Screen::Achievements);
    }
    void confirmQuit(swgb::Game &game) {
        // Skirmish Quit displays live scores without declaring a winner.
        if(campaignSelected()) game.resignMatch();
        else showAchievements(game);
    }
    void finishGame(bool won=false) {
        if(!campaignSelected()) {main();return;}
        if(won && beginStory(true)) return;
        returnToMissions(won);
    }
    template<typename Voice>
    Action advanceStory(uint32_t delta,Voice voice,const std::function<bool()> &narrating={}) {
        if(screen_!=Screen::Story) return Action::None;
        const int before=story_.elapsed;
        // The first frame's delta includes time spent on the previous screen
        // and loading the briefing. Start its picture and voice together.
        story_.elapsed=before<0?0:int(std::min<int64_t>(story_.duration,int64_t(before)+delta));
        for(const auto &cue:story_.cues)
            if(cue.kind==StoryCue::Kind::Sound && cue.begin>before && cue.begin<=story_.elapsed)
                voice(cue.sound);
        if(story_.elapsed<story_.duration) return Action::None;
        // A translated line can outlast the slideshow. Bound the wait in case
        // the audio device stops advancing after the last cue starts.
        constexpr uint32_t maxTailMs=2000;
        if(before>=story_.duration) storyTailMs_+=std::min(delta,maxTailMs);
        if(storyTailMs_<maxTailMs && narrating && narrating()) return Action::None;
        return finishStory();
    }
    void resumeSkirmish(const Preferences &p,bool arid,int tier=0,int age=2,int level=2) {
        skirmishDifficulty_=level;
        startingAge_=age;
        resourceTier_=tier;
        archive_.reset();campaign_=mission_=0;
        humanCiv_=p.humanCiv;aiCiv_=p.aiCiv;populationLimit_=p.population;
        initiallyExplored_=p.explored;conquest_=p.conquest;aridMap_=arid;
        return_=Screen::SinglePlayer;
        play();
    }
    void play() { set(Screen::Playing); }
    std::vector<Button> mainButtons() const {
        // The labels start at fixed artwork coordinates in each language.
        return {{{275,190,136,101},original(9500),SinglePlayer,true,{328,207}},
                {{12,345,144,171},original(9506),Options,true,{97,367}},
                {{3,540,88,48},original(9509),Quit,true,{30,559}},
                {{275,85,137,95},original(9503),Training,trainingAvailable_,{292,99}},
                {{50,205,160,40},original(9505),Help,false,{60,211}},
                {{235,397,150,40},original(9501),Help,false,{262,405}},
                {{235,550,150,40},original(9504),Help,false,{256,566}},
                {{105,143,100,40},original(9502),Help,false,{153,156}}};
    }
    static constexpr SDL_Rect panelCloseBox{779,4,17,17};
    static Button panelClose() { return {panelCloseBox,"X",Back}; }
    std::vector<Button> pageButtons(bool muted) const {
        switch (screen_) {
        case Screen::Launcher: return {{{120,175,260,50},original(9472),Play},{{120,240,260,50},original(9205),Help},{{120,305,260,50},original(9506),Options},{{120,370,260,50},original(9509),Quit}};
        case Screen::Achievements: return resultButtons();
        case Screen::Main: return mainButtons();
        case Screen::Campaigns: case Screen::Missions: case Screen::Difficulty: return campaignButtons();
        case Screen::SinglePlayer: return {
            {{441,92,324,40},original(9222),ClassicCampaigns},
            {{441,150,324,40},original(9224),EpisodeCampaigns},
            {{441,208,324,40},original(9226),Setup},
            {{441,266,324,40},original(9229),Help,false},
            {{441,324,324,40},original(9223),LoadMatch},panelClose()};
        case Screen::Setup: {
            std::vector<Button> controls={{{37,550,164,37},original(9710),Play},{{216,550,164,37},original(4002),Back},
                {{613,287,168,24},original(initiallyExplored_?9756:9755),RevealMap},
                {{241,84,120,24},original(10230+humanCiv()),HumanCiv},
                {{241,158,120,24},original(10230+aiCiv()),AiCiv},
                {{613,258,168,24},std::to_string(populationLimit_),Population},
                {{613,345,168,24},original(conquest_?4321:13016),Victory},
                {{613,113,168,24},original(aridMap_?10875:13562),Location},
                {{676,23,100,26},original(9824),ResetSetup},
                panelClose(),
                {{275,498,37,37},original(9799),SetupTree},
                {{613,229,168,24},resourceLabel(resourceTier_),Resources,aridMap_},
                {{613,316,168,24},ageLabel(startingAge_),StartingAge,aridMap_},
                {{613,171,168,24},original(11216+skirmishDifficulty_),SetupDifficulty,aridMap_ && conquest_}};
            if(!setupOpen_)return controls;
            // Keep every choice directly below its opener. Copy the rectangle
            // before appending rows, since the vector may reallocate.
            const auto opener=std::find_if(controls.begin(),controls.end(),
                [&](const Button &b){return b.command==setupOpen_;});
            if(opener==controls.end())return controls;
            auto row=opener->rect;
            row.y+=row.h;
            const auto first=controls.size();
            const auto add=[&](const std::string &name,int command) {
                controls.push_back({row,name,command});
            };
            switch(setupOpen_) {
            case RevealMap: add(original(9755),RevealStandard);add(original(9756),RevealExplored);break;
            case Location: add(original(13562),CustomMap);add(original(10875),AridMap);break;
            case Victory: add(original(4321),Conquest);add(original(13016),CommandCenter);break;
            case SetupDifficulty:
                for(int i=4;i>=0;--i)add(original(11216+i),SkirmishLevel+i);
                break;
            case StartingAge:
                for(int age:{0,2,3,4,5,6})add(ageLabel(age),AgeChoice+age);
                break;
            case Resources:
                for(int tier=0;tier<=3;++tier)add(resourceLabel(tier),ResourceChoice+tier);
                break;
            case Population:
                for(int count=25;count<=200;count+=25)add(std::to_string(count),PopulationChoice+count);
                break;
            case HumanCiv: case AiCiv:
                for(int civ=1;civ<=8;++civ)add(original(10230+civ),CivChoice+civ);
                break;
            }
            // Keep the entire list above the help panel frame. Drawing and
            // hit testing share the same rectangles, including the last row.
            constexpr int panelBottom=490;
            const int count=int(controls.size()-first);
            if(count>0) {
                row.h=std::min(28,(panelBottom-row.y)/count);
                for(size_t i=first;i<controls.size();++i) {
                    controls[i].rect=row;
                    row.y+=row.h;
                }
            }
            return controls;
        }
        case Screen::SetupError: return {{{315,430,170,35},original(4001),Back}};
        case Screen::Keys: return confirmKeys_?confirmationButtons():keyButtons();
        case Screen::Options: {
            const auto o=optionsOrigin();
            auto arrow=[&](int channel,bool up) {
                auto r=optionSlider(channel);
                r.h=20;
                if(!up) r.y+=80;
                return r;
            };
            const auto actions=optionActions(o);
            const SDL_Rect mute=overlay()?actions[0]:SDL_Rect{455,355,300,38};
            const SDL_Rect ok=overlay()?actions[1]:SDL_Rect{455,405,145,38};
            const SDL_Rect cancel=overlay()?actions[2]:SDL_Rect{610,405,145,38};
            std::vector<Button> choices={{arrow(0,false),"-",MusicDown},{arrow(0,true),"+",MusicUp},
                    {arrow(1,false),"-",EffectsDown},{arrow(1,true),"+",EffectsUp},
                    {arrow(2,false),"-",SlowerScroll},{arrow(2,true),"+",FasterScroll},
                    {mute,overlay()?original(9529):soundLabel(muted),overlay()?OpenKeys:Mute},{ok,original(4001),ApplyOptions},{cancel,original(9275),overlay()?Resume:Back}};
            if(overlay()) {
                for(int row=0;row<3;++row)
                    choices.push_back({{o.x+59,o.y+107+35*row,146,30},original(9432+row),SpeedChoice+row});
                for(int row=0;row<3;++row)
                    choices.push_back({{o.x+509,o.y+107+35*row,146,30},original(9530+row),DetailChoice+row});
                choices.push_back({{o.x+209,o.y+220,300,28},original(9526),AudioTaunts});
                choices.push_back({{o.x+209,o.y+255,235,28},original(9453),OneClickGarrison});
                choices.push_back({{o.x+209,o.y+290,225,28},original(9528),TwoButtonMouse});
                choices.push_back({{o.x+209,o.y+325,300,28},original(9534),FriendOrEnemyColors});
                // Keep the three original rows in place and the compact desktop size last.
                for(int row=0;row<int(matchSizes.size());++row) {
                    const int mode=(row+1)%int(matchSizes.size());
                    choices.push_back({{o.x+59,o.y+247+35*row,146,30},resolutionLabel(mode),ResolutionChoice+mode});
                }
            } else {
                const auto title=strings_.get(9440).empty()?"Resolution":singleLineOriginal(9440);
                choices.push_back({{455,105,300,38},title+"   "+resolutionLabel(pendingSize_),NextResolution});
                choices.push_back(panelClose());
            }
            return choices;
        }
        case Screen::Objectives: return objectiveButtons();
        case Screen::Help: return {{{465,425,260,45},original(9306),Back},panelClose()};
        case Screen::Technology: {
            const auto box=treeSelector();
            if(treeList_) {
                std::vector<Button> rows;
                for(size_t i=0;i<treeViews_.size();++i)
                    rows.push_back({{box.x,box.y+box.h+24*int(i),box.w,24},treeLabel(i),TreeChoice+int(i)});
                return rows;
            }
            return {{{width()-105,height()-22,100,20},original(20101),Resume},
                    {{treeLeft()+8,height()-22,50,20},"<",PreviousTree},
                    {{treeLeft()+68,height()-22,50,20},">",NextTree},
                    {box,"",TreeSelector,treeViews_.size()>1}};
        }
        case Screen::Chat: return chatButtons();
        case Screen::Diplomacy: {
            const auto box=diplomacyBox();
            return {{diplomacyFooter(0),original(9858),Resume},
                    {diplomacyFooter(1),original(9859),Resume,false},
                    {diplomacyFooter(2),original(4002),Resume},
                    {{box.x+684,box.y+378,30,30},original(4009),DiplomacyHelp}};
        }
        case Screen::About: {
            const auto o=aboutOrigin();
            return {{{o.x+90,o.y+480,170,30},original(9248),OpenCredits,!creditsLines_.empty()},
                    {{o.x+320,o.y+480,170,30},original(9249),Resume}};
        }
        case Screen::Pause: return pauseButtons(pauseOrigin());
        case Screen::Restart: case Screen::Resign: case Screen::Load: return confirmationButtons();
        default: return {};
        }
    }
    std::vector<Button> buttons(bool muted) const {
        auto controls=pageButtons(muted);
        if(screen_==Screen::SinglePlayer || (screen_==Screen::Options && return_==Screen::Main)) {
            const auto navigation=mainButtons();
            controls.insert(controls.end(),navigation.begin(),navigation.end());
        }
        return controls;
    }
    Action activate(int command) {
        if(screen_==Screen::Diplomacy && command==DiplomacyHelp) {
            pickingHelp_=true;
            return Action::None;
        }
        if(screen_==Screen::Achievements) {
            if(command==Play){play();return Action::Start;}
            if(command==Back)main();
            else if(command<=-200 && command>=-205) {
                resultPage_=-200-command;
                resultColumn_=-1;
            }
            return Action::None;
        }
        if(screen_==Screen::Keys) {
            keyConflict_=invalidKey_=false;
            if(confirmKeys_) {
                if(command==ResetKeys)pendingKeys_={};
                confirmKeys_=false;
                focus_=keyReturnFocus_;
                hovered_=pressed_=-1;
            } else if(command==CloseKeys || command==Back)set(Screen::Options);
            else if(command==ResetKeys) {
                keyReturnFocus_=focus_;
                confirmKeys_=true;
                groupDrag_=keyDrag_=hovered_=pressed_=-1;
                focus_=0;
            }
            else if(command==ResetKey || command==ChangeKey) {
                // Wheel and thumb scrolling preserve selection. Bring the
                // actual binding back into view before changing it.
                revealKey(keyRowIndex());
                keyRowSelected_=true;
                if(command==ResetKey)bindKey(Hotkeys::defaults[keySlot_]);
                else binding_=true;
            }
            else if(command>=KeySlot){keySlot_=command-KeySlot;keyRowSelected_=true;}
            else if(command>=KeyGroup) {
                keyRowSelected_=false;keyGroup_=command-KeyGroup;keyOffset_=0;keyDrag_=-1;
                keySlot_=keyRows[keyStarts[keyGroup_]];
                pressed_=hovered_=-1;
            }
            return Action::None;
        }
        if(command==OpenKeys) {
            keyRowSelected_=false;keyGroup_=keyOffset_=groupOffset_=0;keyDrag_=groupDrag_=-1;keySlot_=keyRows[0];binding_=confirmKeys_=keyConflict_=false;
            bindingCaret_={};keyIntro_=true;set(Screen::Keys);return Action::None;
        }
        if(screen_==Screen::Options && command==TwoButtonMouse) {
            pendingTwoButton_=!pendingTwoButton_;
            return Action::None;
        }
        if(screen_==Screen::Options && command==FriendOrEnemyColors) {
            pendingColors_=!pendingColors_;
            return Action::None;
        }
        if(screen_==Screen::Options && command==OneClickGarrison) {
            pendingGarrison_=!pendingGarrison_;
            return Action::None;
        }
        if(screen_==Screen::Options && command==AudioTaunts) {
            pendingTaunts_=!pendingTaunts_;
            return Action::None;
        }
        if(screen_==Screen::Options && command>=DetailChoice && command<DetailChoice+3) {
            pendingDetail_=detailModes[command-DetailChoice];
            return Action::None;
        }
        if(screen_==Screen::Options && command>=SpeedChoice && command<SpeedChoice+3) {
            pendingSpeed_=command-SpeedChoice;
            return Action::None;
        }
        if(screen_==Screen::Options && command>=ResolutionChoice && command<ResolutionChoice+int(matchSizes.size())) {
            pendingSize_=command-ResolutionChoice;
            return Action::None;
        }
        if(screen_==Screen::Chat && command!=Resume) {
            if(command==ChatRecall) {chat_.recall();chatCaret_.restart();}
            if(command==ChatTaunts || command==ChatCommands) {
                chatDrag_=-1;
                chat_.showCommands(command==ChatCommands);
            }
            if(command==ChatSend) {
                std::vector<std::string> recipients;
                // A leading channel applies to this message only. Unlike the
                // Enemies button, '#' includes neutral players too.
                const char channel=chat_.draft.empty()?0:chat_.draft.front();
                for(size_t i=0;i<diplomacy_.size();++i) {
                    const auto &row=diplomacy_[i];
                    if(row.self)continue;
                    const bool include=channel==';'?row.ours==0:
                                       channel=='#'?row.ours!=0:
                                       channel=='*'||chatRecipient(i);
                    if(include)recipients.push_back(row.name);
                }
                if(chat_.send([&](int id){return chatLabel(id);},std::move(recipients))) {
                    chatCaret_.restart();
                    layoutChatHistory();
                    return Action::LocalMessage;
                }
            }
            if(command<=ChatAllies && command>=ChatSelect)chooseRecipients(command);
            if(command<=ChatPlayer && size_t(ChatPlayer-command)<diplomacy_.size()) {
                const size_t i=ChatPlayer-command;
                if(!diplomacy_[i].self)chatExcluded_[diplomacy_[i].playerId]=chatRecipient(i);
            }
            if(command<=ChatMute && size_t(ChatMute-command)<diplomacy_.size()) {
                const size_t i=ChatMute-command;
                if(canMute(i))chatMuted_^=uint16_t(1u<<diplomacy_[i].playerId);
            }
            if(command==ChatUp || command==ChatDown) chat_.scroll(command==ChatUp?-1:1);
            if(command<=ChatRow && command>ChatRow-LocalChat::visible) {
                const int id=chat_.rowVoice(ChatRow-command);
                chat_.choose(id,chatLabel(id));
                chatCaret_.restart();
            }
            return Action::None;
        }
        if(screen_==Screen::Technology && treeList_ && command>=TreeChoice &&
           size_t(command-TreeChoice)<treeViews_.size()) {
            // Rebuilding a producer starts at its first column. Keep the
            // current page when confirming the already selected faction.
            const size_t choice=command-TreeChoice;
            if(choice==treeChoice_)closeTreeList();
            else selectTree(choice);
            return Action::None;
        }
        if(setupOpen_==SetupDifficulty && command>=SkirmishLevel && command<SkirmishLevel+5) {
            skirmishDifficulty_=command-SkirmishLevel;
            closeSetupChoices();
            return Action::None;
        }
        if(setupOpen_==StartingAge && (command==AgeChoice || (command>=AgeChoice+2 && command<=AgeChoice+6))) {
            startingAge_=command-AgeChoice;
            closeSetupChoices();
            return Action::None;
        }
        if(setupOpen_==Resources && command>=ResourceChoice && command<=ResourceChoice+3) {
            resourceTier_=command-ResourceChoice;
            closeSetupChoices();
            return Action::None;
        }
        if(command>CivChoice && command<=CivChoice+8 && (setupOpen_==HumanCiv || setupOpen_==AiCiv)) {
            (setupOpen_==HumanCiv?humanCiv_:aiCiv_)=command-CivChoice;closeSetupChoices();return Action::None;
        }
        if(command>=PopulationChoice+25 && command<=PopulationChoice+200 && setupOpen_==Population) {
            populationLimit_=command-PopulationChoice;closeSetupChoices();return Action::None;
        }
        if(command>CampaignChoice && command<=CampaignChoice+12) {
            const int slot=command-CampaignChoice;
            if(screen_==Screen::Campaigns) {
                if(!campaignLocked(slot)) showCampaigns(slot);
            }
            else {mission_=slot;savedDifficulty_=difficulty_;difficultyList_=false;set(Screen::Difficulty);}
            return Action::None;
        }
        if(command>DifficultyChoice && command<=DifficultyChoice+3) {
            difficulty_=command-DifficultyChoice;
            if(screen_==Screen::Missions) closeDifficultyChoices();
            return Action::None;
        }
        if(command>=ObjectiveTab && command<ObjectiveTab+3) {
            // Only reopening from the HUD changes the briefing into live objectives.
            selectObjectiveTab(command-ObjectiveTab);
            return objectiveTab_==0 ? Action::ReadObjectives : Action::None;
        }
        const bool cancelOptions=screen_==Screen::Options &&
            (command==Back || command==Resume || command==SinglePlayer || command==Training || command==Quit);
        if(cancelOptions) {music_=savedMusic_;effects_=savedEffects_;scrollDelay_=savedScrollDelay_;}
        switch(command) {
        case Training:
            episodeII_=false;
            showCampaigns(0);
            if(screen_==Screen::Campaigns) showCampaigns(8);
            break;
        case ClassicCampaigns: case EpisodeCampaigns: episodeII_=command==EpisodeCampaigns;showCampaigns(0);break;
        case ChooseDifficulty:
            difficultyList_=true;
            focus_=int(campaignButtons().size())-difficulty_;
            hovered_=pressed_=-1;
            break;
        case Back: if(screen_==Screen::Difficulty) {difficulty_=savedDifficulty_;returnToMissions(false);}
            else if(screen_==Screen::Missions && difficultyList_) closeDifficultyChoices();
            else if(screen_==Screen::Missions) showCampaigns(0);
            else if(screen_==Screen::Campaigns) main();
            else if(screen_==Screen::SetupError) set(errorReturn_); else if(screen_==Screen::SinglePlayer) set(Screen::Main); else if(screen_==Screen::Setup) {set(Screen::SinglePlayer); return_=Screen::Main;} else set(return_); break;
        case Play: if (screen_ == Screen::Launcher) set(Screen::Main); else if(screen_==Screen::Difficulty && beginStory(false)) return Action::None;
            else {play(); return Action::Start;} break;
        case SinglePlayer: return_ = Screen::Main; set(Screen::SinglePlayer); break;
        case Setup: archive_.reset();campaign_=mission_=0;return_ = Screen::SinglePlayer; set(Screen::Setup); break;
        case Options:
            if(screen_!=Screen::Options) {
                return_ = screen_==Screen::SinglePlayer?Screen::Main:screen_;
                pendingSize_=matchSize_;pendingSpeed_=speed_;pendingTaunts_=audioTaunts_;
                pendingGarrison_=oneClickGarrison_;pendingColors_=friendOrEnemyColors_;pendingTwoButton_=twoButtonMouse_;pendingDetail_=terrainDetail_;pendingKeys_=hotkeys_;
                savedMusic_=music_;savedEffects_=effects_;savedScrollDelay_=scrollDelay_;
                musicFromSilent_=false;
            }
            set(Screen::Options);
            break;
        case NextResolution: pendingSize_=(pendingSize_+1)%int(matchSizes.size());break;
        case ApplyOptions:
            oneClickGarrison_=pendingGarrison_;audioTaunts_=pendingTaunts_;
            friendOrEnemyColors_=pendingColors_;twoButtonMouse_=pendingTwoButton_;terrainDetail_=pendingDetail_;hotkeys_=pendingKeys_;
            speed_=pendingSpeed_;matchSize_=pendingSize_;set(return_); return Action::SaveSettings;
        case SetupTree: return Action::PreviewTree;
        case ResetSetup: {
            // Reset the match rules, leaving the two civilization choices
            // and the rest of the player's preferences alone.
            const Preferences defaults;
            populationLimit_=defaults.population;
            initiallyExplored_=defaults.explored;
            conquest_=defaults.conquest;
            aridMap_=false;resourceTier_=0;startingAge_=2;skirmishDifficulty_=2;
            break;
        }
        case RevealMap: case HumanCiv: case AiCiv: case Population: case Victory: case Location: case Resources: case StartingAge: case SetupDifficulty:
            if(setupOpen_==command) closeSetupChoices();
            else {
                setupParent_=focus_;
                setupOpen_=command;
                int row=0;
                switch(command) {
                case HumanCiv: row=humanCiv_-1;break;
                case AiCiv: row=aiCiv_-1;break;
                case Population: row=populationLimit_/25-1;break;
                case Victory: row=!conquest_;break;
                case Location: row=aridMap_;break;
                case Resources: row=resourceTier_;break;
                case SetupDifficulty: row=4-skirmishDifficulty_;break;
                case StartingAge: row=startingAge_?startingAge_-1:0;break;
                case RevealMap: row=initiallyExplored_;break;
                }
                focus_=setupChoiceStart+row;
            }
            break;
        case Conquest: case CommandCenter:
            conquest_=command==Conquest;closeSetupChoices();break;
        case RevealStandard: case RevealExplored:
            initiallyExplored_=command==RevealExplored;closeSetupChoices();break;
        case CustomMap: case AridMap:
            aridMap_=command==AridMap;closeSetupChoices();break;
        case OpenAbout:
            set(Screen::About);
            if(creditsLines_.empty())focus_=1;
            break;
        case OpenCredits:
            if(creditsLines_.empty())break;
            creditsElapsed_=creditsLastStep_=creditsLastLine_=0;
            creditsButton_=0;creditsDistance_=0;set(Screen::Credits);break;
        case Help: return_ = screen_; set(Screen::Help); break;
        case Quit: return Action::Quit;
        case Mute: return Action::Mute;
        case SlowerScroll: scrollDelay_=std::min(swgb::CameraScroll::slowest,scrollDelay_+10);break;
        case FasterScroll: scrollDelay_=std::max(swgb::CameraScroll::fastest,scrollDelay_-10);break;
        case MusicDown: case MusicUp: case EffectsDown: case EffectsUp: {
            const bool effects=command==EffectsDown || command==EffectsUp;
            int &volume=effects?effects_:music_;
            if(!effects && (volume==0 || volume==100))musicFromSilent_=volume==0;
            const int delta=(command==MusicUp || command==EffectsUp)?10:-10;
            if(effects && overlay()) {
                // Windows F10 uses stops 1..100, so five clicks up from
                // Off yield 51%, while five down from High yield 50%.
                // Retain genuine silence at the desktop Off endpoint.
                const int stop=std::clamp(std::max(volume,1)+delta,1,100);
                volume=stop==1?0:stop;
            } else volume=std::clamp(volume+delta,0,100);
            return Action::Volume;
        }
        case SaveMatch: return Action::SaveMatch;
        case LoadMatch:
            if(screen_!=Screen::Pause)return Action::LoadMatch;
            return_=Screen::Playing;set(Screen::Load);break;
        case ConfirmLoad:
            // Remain suspended if slot selection or reconstruction is cancelled.
            set(Screen::Pause);return Action::LoadMatch;
        case TreeSelector:
            treePointer_={-1,-1};
            treeList_=true;focus_=int(treeChoice_);pressed_=hovered_=-1;
            break;
        case PreviousTree: turnTreePage(-1); break;
        case NextTree: turnTreePage(1); break;
        case Resume:
            if(screen_==Screen::Technology && setupTree_) {
                setupTree_=false;
                set(Screen::Setup);
            } else play();
            break;
        case Resign: return_ = Screen::Playing; set(Screen::Resign); break;
        case Confirm: play(); return Action::Resign;
        case Restart: return_ = Screen::Playing; set(Screen::Restart); break;
        case ConfirmRestart: play(); return Action::Start;
        }
        return cancelOptions?Action::Volume:Action::None;
    }
    Action event(const SDL_Event &event, bool muted) {
        if(screen_==Screen::Files)return fileEvent(event);
        // Context help owns the next click, including over a disabled control.
        if(screen_==Screen::Diplomacy && (pickingHelp_ || diplomacyHelp_)) {
            if(event.type==SDL_MOUSEBUTTONDOWN) {
                diplomacyHelp_=pickingHelp_ && event.button.button==SDL_BUTTON_LEFT
                    ? diplomacyTopic({event.button.x,event.button.y}) : 0;
                pickingHelp_=false;
                pressed_=-1;
                return Action::None;
            }
            if(event.type==SDL_KEYDOWN || (event.type==SDL_WINDOWEVENT &&
               event.window.event==SDL_WINDOWEVENT_FOCUS_LOST)) {
                pickingHelp_=false;diplomacyHelp_=0;
                pressed_=-1;
                return Action::None;
            }
        }
        if(event.type==SDL_WINDOWEVENT && (event.window.event==SDL_WINDOWEVENT_LEAVE ||
                                         event.window.event==SDL_WINDOWEVENT_FOCUS_LOST)) {
            // Clear pointer-only help without moving the keyboard focus.
            setupHelp_=false;
            hovered_=-1;
            treePointer_={-1,-1};
            resultColumn_=-1;
        }
        if(screen_==Screen::Credits) {
            // A release from another window must not resume the match.
            if(event.type==SDL_WINDOWEVENT && event.window.event==SDL_WINDOWEVENT_FOCUS_LOST)
                creditsButton_=0;
            if(event.type==SDL_MOUSEBUTTONDOWN)creditsButton_=event.button.button;
            if((event.type==SDL_MOUSEBUTTONUP && creditsButton_ && event.button.button==creditsButton_) ||
               (event.type==SDL_KEYDOWN && !event.key.repeat &&
               (event.key.keysym.sym==SDLK_ESCAPE || isEnterKey(event.key.keysym.sym))))play();
            return Action::None;
        }
        if(confirmingKeys() && event.type==SDL_WINDOWEVENT && event.window.event==SDL_WINDOWEVENT_FOCUS_LOST)
            return activate(Back);
        if(screen_==Screen::Keys && binding_) {
            if(event.type==SDL_WINDOWEVENT && event.window.event==SDL_WINDOWEVENT_FOCUS_LOST)
                binding_=false;
            if(binding_ && event.type==SDL_MOUSEBUTTONDOWN) {
                const int code=extraButtonCode(event.button.button);
                if(code>0)bindKey(code);
            }
            if(event.type==SDL_KEYDOWN && !event.key.repeat) {
                const auto key=event.key.keysym.sym;
                if(key==SDLK_ESCAPE)binding_=false;
                else if(key<SDLK_LCTRL || key>SDLK_RGUI)
                    bindKey((key==SDLK_DELETE && keySlot_!=Hotkeys::DeleteUnit) ||
                            (key==SDLK_BACKSPACE && keySlot_!=Hotkeys::PreviousView)
                            ? 0 : hotkeyCode(event.key.keysym));
            }
            return Action::None;
        }
        if(screen_==Screen::Keys && !confirmKeys_) {
            if(event.type==SDL_MOUSEMOTION || event.type==SDL_MOUSEBUTTONDOWN ||
               event.type==SDL_KEYDOWN || event.type==SDL_MOUSEWHEEL)keyIntro_=false;
            if(keyScrollEvent(event))return Action::None;
        }
        if(screen_==Screen::Chat) {
            if(event.type==SDL_WINDOWEVENT) {
                if(event.window.event==SDL_WINDOWEVENT_FOCUS_LOST)chatFocused_=false;
                if(event.window.event==SDL_WINDOWEVENT_FOCUS_GAINED) {
                    chatFocused_=true;
                    chatCaret_.restart();
                }
            }
            if(dragTaunts(event))return Action::None;
            if(event.type==SDL_MOUSEBUTTONDOWN && event.button.button==SDL_BUTTON_LEFT) {
                const auto box=chatBox();
                const int x=event.button.x-box.x,y=event.button.y-box.y-chatFooterOffset();
                if(x>=127 && x<514 && y>=350 && y<373) {
                    pressed_=-1;
                    placeChatCursor(x-132);
                    chatCaret_.restart();
                    return Action::None;
                }
            }
            // A release from before an edit must not send or replace the new draft.
            if(event.type==SDL_TEXTINPUT) {
                pressed_=-1;
                chat_.type(event.text.text);
                chatCaret_.restart();
                return Action::None;
            }
            if(event.type==SDL_MOUSEWHEEL) {
                if(const int steps=wheelSteps(event.wheel,4)) {
#if SDL_VERSION_ATLEAST(2,26,0)
                    const SDL_Point point{event.wheel.mouseX,event.wheel.mouseY};
                    const auto log=chatLogRect();
                    if(SDL_PointInRect(&point,&log)) {
                        scrollChatHistory(steps);
                        return Action::None;
                    }
                    const auto box=chatBox();
                    const SDL_Rect voices{box.x+127,box.y+chatFooterOffset()+380,409,90};
                    if(!SDL_PointInRect(&point,&voices))return Action::None;
#endif
                    scrollTaunts(-steps);
                }
                return Action::None;
            }
            if(event.type==SDL_KEYDOWN) {
                const auto key=event.key.keysym.sym;
                if(key==SDLK_ESCAPE) play();
                else if(key==SDLK_BACKSPACE || key==SDLK_DELETE) {
                    chatCaret_.restart();
                    pressed_=-1;
                    chat_.erase(key==SDLK_DELETE);
                }
                else if(key==SDLK_HOME || key==SDLK_END || key==SDLK_LEFT || key==SDLK_RIGHT) {
                    if(key==SDLK_HOME)chat_.cursor=0;
                    else if(key==SDLK_END)chat_.cursor=chat_.draft.size();
                    else chat_.cursor=chat_.adjacent(chat_.cursor,key==SDLK_RIGHT);
                    chatCaret_.restart();
                }
                else if(key==SDLK_PAGEUP || key==SDLK_PAGEDOWN)
                    scrollChatHistory(key==SDLK_PAGEUP?chatHistoryLines():-chatHistoryLines());
                else if(key==SDLK_UP || key==SDLK_DOWN) scrollTaunts(key==SDLK_UP?-1:1);
                else if(isEnterKey(key) && !event.key.repeat) {
                    pressed_=-1;
                    return activate(ChatSend);
                }
                return Action::None;
            }
        }
        if(event.type==SDL_WINDOWEVENT && event.window.event==SDL_WINDOWEVENT_FOCUS_GAINED &&
           (screen_==Screen::Campaigns || screen_==Screen::Missions)) {
            const auto before=campaignButtons();
            if(refreshProgress()) {
                // Inserting mission cards shifts Back and the difficulty controls.
                // Keep the focused control by identity and discard any old press.
                pressed_=hovered_=-1;
                const auto after=campaignButtons();
                if(focus_>=0 && focus_<int(before.size())) {
                    const auto &prior=before[focus_];
                    for(size_t i=0;i<after.size();++i)
                        if(after[i].command==prior.command && SDL_RectEquals(&after[i].rect,&prior.rect)) {
                            focus_=int(i);
                            break;
                        }
                }
            }
            return Action::None;
        }
        if(screen_==Screen::Story) {
            if(event.type==SDL_KEYDOWN && !event.key.repeat &&
               (event.key.keysym.sym==SDLK_ESCAPE || event.key.keysym.sym==SDLK_SPACE || isEnterKey(event.key.keysym.sym)))
                return finishStory();
            return Action::None;
        }
        if(screen_==Screen::Technology) {
            if(event.type==SDL_MOUSEMOTION && !treeList_) treePointer_={event.motion.x,event.motion.y};
            if(!treeList_ && event.type==SDL_KEYDOWN && (event.key.keysym.sym==SDLK_LEFT || event.key.keysym.sym==SDLK_RIGHT)) {
                turnTreePage(event.key.keysym.sym==SDLK_LEFT?-1:1);
                return Action::None;
            }
        }
        if(screen_==Screen::Objectives || screen_==Screen::SetupError) {
            const bool objectives=screen_==Screen::Objectives;
            if(objectives && scrollObjectives(event)) return Action::None;
            int &offset=objectives?objectiveScroll_:errorScroll_;
            const int page=objectives?objectivePageSize():errorPageSize;
            const int last=objectives?lastObjectivePage():std::max(0,int(errorLines_.size())-page);
            if(event.type==SDL_MOUSEWHEEL) {
                const int steps=wheelSteps(event.wheel);
                if(objectives && steps)objectiveDrag_=-1;
                offset=std::clamp(offset-3*steps,0,last);
                return Action::None;
            }
            if(event.type==SDL_KEYDOWN) {
                const auto scrollTo=[&](int row) {
                    if(objectives)objectiveDrag_=-1;
                    offset=std::clamp(row,0,last);
                    return Action::None;
                };
                switch(event.key.keysym.sym) {
                case SDLK_HOME: return scrollTo(0);
                case SDLK_END: return scrollTo(last);
                case SDLK_PAGEUP: return scrollTo(offset-page);
                case SDLK_PAGEDOWN: return scrollTo(offset+page);
                }
            }
        }
        if(screen_==Screen::Options) {
            Action action=Action::None;
            if(sliderInput(event,action)) return action;
        }
        auto controls = buttons(muted);
        if (controls.empty()) return Action::None;
        // Only popup rows receive input. Keep the underlying controls styled normally.
        if(setupOpen_) {
            for(int i=0;i<setupChoiceStart;++i) controls[i].enabled=false;
        }
        if (event.type == SDL_MOUSEMOTION) {
            if(screen_==Screen::Achievements) {
                const int x=event.motion.x,y=event.motion.y;
                // Windows uses 94-pixel cells with a shared boundary.
                // The first cell owns the extra pixel at the left edge.
                resultColumn_=x>=145 && x<710 && y>=47 && y<467?(std::max(x,146)-146)/94:-1;
            }
            hovered_=-1;
            SDL_Point p{event.motion.x,event.motion.y};
            for(size_t i=0;i<controls.size();++i) {
                if(!controls[i].enabled || !SDL_PointInRect(&p,&controls[i].rect))continue;
                hovered_=int(i);
                // F10 and its panels retain keyboard focus until a mouse press.
                if(screen_!=Screen::Pause && screen_!=Screen::About && screen_!=Screen::Achievements &&
                   !(screen_==Screen::Options && overlay()))focus_=hovered_;
            }
            // The arrows have button hit boxes, but the track and thumb
            // also own the slider's help text in the main menu.
            if(screen_==Screen::Options && return_==Screen::Main && hovered_<0) {
                for(int channel=0;channel<=scrollChannel;++channel) {
                    const auto track=optionSlider(channel);
                    if(SDL_PointInRect(&p,&track) && focus_/2!=channel) focus_=2*channel;
                }
            }
            if(screen_==Screen::Setup)setupHelp_=hovered_>=0;
        }
        if(event.type==SDL_WINDOWEVENT && event.window.event==SDL_WINDOWEVENT_FOCUS_LOST) {
            pressed_=-1;
            if(screen_==Screen::Technology && treeList_) closeTreeList();
            if(difficultyList_) closeDifficultyChoices();
            if(setupOpen_) closeSetupChoices();
        }
        if(event.type==SDL_MOUSEBUTTONDOWN && event.button.button==SDL_BUTTON_LEFT) {
            pressed_=-1;
            SDL_Point p{event.button.x,event.button.y};
            for(size_t i=controls.size();i-->0;) if(controls[i].enabled && SDL_PointInRect(&p,&controls[i].rect)) {
                hovered_=pressed_=int(i);
                if(screen_!=Screen::Achievements || i<2)focus_=int(i);
                break;
            }
            if(screen_==Screen::Technology && treeList_ && pressed_<0) closeTreeList();
            if(difficultyList_ && pressed_<0) closeDifficultyChoices();
            if(screen_==Screen::Setup)setupHelp_=pressed_>=0;
            if(setupOpen_ && pressed_<0) closeSetupChoices();
        }
        if (event.type == SDL_MOUSEBUTTONUP && event.button.button == SDL_BUTTON_LEFT) {
            const int pressed=pressed_; pressed_=-1;
            SDL_Point p{event.button.x,event.button.y};
            if(pressed>=0 && pressed<int(controls.size()) && controls[pressed].enabled && SDL_PointInRect(&p,&controls[pressed].rect)) {
                // A release can arrive without a final motion event. Commit
                // focus before the action replaces rows or saves its opener.
                hovered_=pressed;
                if(screen_!=Screen::Achievements || pressed<2)focus_=pressed;
                return activateControl(controls[pressed].command,event.button.clicks==2);
            }
        }
        if(event.type == SDL_KEYDOWN && !event.key.repeat) {
            pressed_=-1;
            auto key=event.key.keysym.sym;
            if(key==SDLK_ESCAPE) {
                if(screen_==Screen::Technology && treeList_) {closeTreeList();return Action::None;}
                if(setupOpen_) {closeSetupChoices();return Action::None;}
                // Escape follows Cancel in the in-game Options panel,
                // restoring previewed settings and closing the F10 overlay.
                if(screen_==Screen::Technology || (screen_==Screen::Options && overlay()))
                    return activate(Resume);
                if(screen_==Screen::About || screen_==Screen::Pause || screen_==Screen::Objectives || screen_==Screen::Diplomacy) play();
                else if(screen_==Screen::Main) set(Screen::Launcher);
                else if(screen_!=Screen::Launcher) return activate(Back);
            } else if((confirming() || confirmingKeys()) && (key==SDLK_LEFT || key==SDLK_RIGHT)) {
                focus_=1-focus_;
            } else if(key==SDLK_TAB || key==SDLK_DOWN || key==SDLK_UP) {
                if(screen_==Screen::Setup)setupHelp_=true;
                int step=key==SDLK_UP || (key==SDLK_TAB && (event.key.keysym.mod & KMOD_SHIFT))?-1:1;
                if(screen_==Screen::Keys && !confirmKeys_) {
                    navigateKeys(controls,key==SDLK_TAB,step);
                    return Action::None;
                }
                if(screen_==Screen::Achievements) {
                    // 4ebec2 registers Main Menu and Play Again only. Pointer
                    // help stays on the current column during keyboard travel.
                    if(key==SDLK_TAB && (event.key.keysym.mod & KMOD_CTRL)) {
                        // Keep all result pages reachable without a mouse.
                        const int pages=history_.samples.empty()?5:6;
                        return activate(-200-(resultPage_+pages+step)%pages);
                    }
                    focus_=1-focus_;
                    return Action::None;
                }
                // The in-game Options panel cycles only through its three
                // action buttons. Slider arrows and radio rows are mouse targets.
                const bool optionsPanel=screen_==Screen::Options && overlay();
                for(size_t n=0;n<controls.size();++n) {
                    focus_=(focus_+step+int(controls.size()))%int(controls.size());
                    const auto &button=controls[focus_];
                    if(!button.enabled)continue;
                    if(!optionsPanel || button.command==OpenKeys ||
                       button.command==ApplyOptions || button.command==Resume)break;
                }
            } else if((isEnterKey(key) || key==SDLK_SPACE) && focus_>=0 &&
                      focus_<int(controls.size()) && controls[focus_].enabled) {
                if(screen_==Screen::Setup)setupHelp_=true;
                return activateControl(controls[focus_].command,isEnterKey(key));
            }
        }
        return Action::None;
    }
    void render(bool muted,bool manuallyPaused=false,const swgb::Game *payment=nullptr,
                SDL_Point pointer={},bool held=false) {
        // A confirmation replaces the F10 sheet, exposing the paused map.
        if(manuallyPaused && confirming())drawPauseCaption(width(),height());
        if(!overlay()) renderer_.beginFrame(width(),height(),1,16,38,51);
        if(screen_==Screen::Files) {
            const auto &f=files_;
            chatCaret_.update(f.editing,SDL_GetTicks());
            renderSaveList(f.saving,f.names,f.first,f.focus,f.name,pressed_,f.editing);
            renderer_.endFrame();return;
        }
        if(screen_==Screen::Achievements){renderAchievements();renderer_.endFrame();return;}
        if(screen_==Screen::Credits) {renderCredits();renderer_.endFrame();return;}
        if(screen_==Screen::Keys) {
            renderKeys();
            if(!confirmKeys_) {renderer_.endFrame();return;}
        }
        if(screen_==Screen::Story) {
            image(campaignArt_.briefingFrame(0),0,0);
            const int frameTime=std::min(story_.elapsed,story_.duration-1);
            for(const auto &cue:story_.cues) {
                if(frameTime<cue.begin || frameTime>=cue.begin+cue.duration) continue;
                if(cue.kind==StoryCue::Kind::Picture) image(campaignArt_.briefingFrame(size_t(cue.frame)+1),cue.rect.x,cue.rect.y);
                if(cue.kind==StoryCue::Kind::Text) campaignText(strings_.get(cue.textId),cue.rect,dialogPixels_,dialogBold_,false,cue.color);
            }
            renderer_.endFrame();return;
        }
        if(screen_==Screen::Campaigns || screen_==Screen::Missions || screen_==Screen::Difficulty) {
            renderCampaign();renderer_.endFrame();return;
        }
        if(screen_==Screen::Objectives) {renderObjectives();renderer_.endFrame();return;}
        if(confirmingKeys())renderConfirmation();
        else if(screen_==Screen::Technology)renderTree();
        else if(overlay()) {
            if(screen_==Screen::Options) {
                const auto o=optionsOrigin();
                image(optionsArt_,o.x,o.y);
                campaignText(singleLineOriginal(9439),{o.x+64,o.y+78,140,20},13,true);
                campaignText(original(9533),{o.x+509,o.y+69,140,38},13,true);
                campaignText(singleLineOriginal(9440),{o.x+64,o.y+218,140,20},13,true);
                campaignText(original(9431),{o.x,o.y+24,678,36},28,true,true);
            } else if(screen_==Screen::Pause) {
                const auto origin=pauseOrigin();
                image(pauseArt_,origin.x,origin.y);
            } else if(screen_==Screen::About) renderAbout();
            else if(screen_==Screen::Chat) renderChat();
            else if(screen_==Screen::Diplomacy) renderDiplomacy(payment,pointer,held);
            else if(confirming()) renderConfirmation();
        } else if(screen_==Screen::Launcher) {
            image(launcher_,0,0);
            if(!launcher_) text("STAR WARS GALACTIC BATTLEGROUNDS",70,75);
        } else if(screen_==Screen::SetupError) {
            image(setup_,0,0);
            renderer_.draw(pauseArt_,{90,170,620,310,0,0,float(pauseArt_->width),float(pauseArt_->height)});
            text(original(2006),115,195);
            const int count=int(errorLines_.size());
            for(int i=0;i<errorPageSize && errorScroll_+i<count;++i)
                text(errorLines_[errorScroll_+i],115,235+20*i);
            if(count>errorPageSize)
                text(std::to_string(errorScroll_+1)+"-"+std::to_string(errorScroll_+errorPageSize)+
                     " / "+std::to_string(count),115,435);
        } else if(screen_==Screen::Setup) {
            image(setup_,0,0);
            // Keep translations inside their own column. Preserve the measured
            // face size where possible and shrink headings before truncating.
            const auto setupText=[&](const std::string &value,int x,int y,int width,int size,bool bold,
                                     bool light=false,int center=0,bool right=false) {
                const int preferred=size;
                while(size>14 && (value.size()>256 || lineWidth(value,size,bold)>width))--size;
                const auto label=panelCell(value,width,bold,"...",size);
#ifdef __APPLE__
                if(right)x+=width-lineWidth(label,size,bold);
                else if(center)x=center-lineWidth(label,size,bold)/2;
                const int ink=light?255:0;
                pauseButtonText_.drawColored(label,x,y+(preferred-size)/2,ink,ink,ink,size,bold,1,light && size==12,-1,true);
#else
                text(label,x,y,light);
#endif
            };
            setupText(original(9226),160,21,456,28,true,true,270);
            setupText(original(9682),515,24,152,19,false,true,592);
            setupText(original(9680),40,59,190,19,false);
            setupText(original(9681),240,57,118,19,false);
            setupText(original(9213),365,57,74,19,false);
            setupText(original(9647),444,57,54,19,false);
            setupText(original(9213),58,87,176,12,true);
            setupText(original(9688),40,131,448,19,false);
            setupText(original(9683),58,161,176,12,true);
            // The player column marks the local slot. Neither side has an
            // assigned team in this two-player setup.
            const auto slot=[&](int x,int y,bool player) {
                bevel({x,y,30,24},setupBevel_,false);
                const std::string value=player?"1":"-";
#ifdef __APPLE__
                const int left=x+15-pauseButtonText_.width(value,12,true,true)/2;
                const int ink=player?0:255;
                pauseButtonText_.drawColored(value,left,y+4,ink,ink,255,12,true,1,true,-1,true);
#else
                text(value,x+12,y+3,true);
#endif
            };
            slot(367,84,true);slot(457,84,false);slot(457,158,false);
            const int labels[]={13510,13560,13511,13512,13513,13541,13514,13516,13522,13515,13518};
            const std::string values[]={original(aridMap_?9653:13562),original(aridMap_?13561:10621),"",
                aridMap_?original(10611):"64 x 64",aridMap_ && conquest_?"":original(13562),"1",
                aridMap_?"":"4 x 1200","","",aridMap_?"":original(4201),""};
            for(int i=0;i<11;++i) {
                setupText(original(labels[i]),512,58+i*29,96,12,true,false,0,true);
                const int y=55+i*29;
                for(int inset=0;inset<2;++inset) {
                    const auto c=inset?swgb::Rgba{}:setupBevel_[0];
                    const int x=613+inset,w=149-2*inset,h=24-2*inset;
                    renderer_.fillRect(x,y+inset,w,1,c.r,c.g,c.b,255);
                    renderer_.fillRect(x,y+inset+h-1,w,1,c.r,c.g,c.b,255);
                    renderer_.fillRect(x,y+inset,1,h,c.r,c.g,c.b,255);
                    renderer_.fillRect(x+w-1,y+inset,1,h,c.r,c.g,c.b,255);
                }
                if(!values[i].empty())setupText(values[i],620,y+3,138,12,true,true);
            }
        } else {
            image(background_,0,0);
            for(const auto &art:sidebar_)image(art.texture,art.x,art.y);
            if(screen_==Screen::SinglePlayer)image(singlePanel_,singlePanelBox.x,singlePanelBox.y);
            const auto navigation=buttons(muted);
            const Button *focused = focus_ < int(navigation.size()) ? &navigation[focus_] : nullptr;
            int highlighted=screen_==Screen::SinglePlayer?SinglePlayer:screen_==Screen::Options?Options:-1;
            if(focused && focused->rect.x<400) highlighted=focused->command;
            if(focused && focused->enabled && (screen_==Screen::Main || screen_==Screen::SinglePlayer ||
                                              (screen_==Screen::Options && return_==Screen::Main)))
                renderMenuHint(focused->command);
            if(highlighted==SinglePlayer) {
                const bool selected=screen_==Screen::SinglePlayer || (pressed_==focus_ && hovered_==pressed_);
                image(selected?singlePressed_:singleHighlight_,275,190);
            }
            if(highlighted==Training) image(pressed_==focus_ && hovered_==pressed_?trainingPressed_:trainingHighlight_,275,85);
            if(highlighted==Options) image(pressed_==focus_ && hovered_==pressed_?optionsPressed_:optionsHighlight_,12,345);
            if(screen_==Screen::SinglePlayer || screen_==Screen::Options) {
                const auto title=original(screen_==Screen::Options?9506:9500);
#ifdef __APPLE__
                drawPanelLabel(title,{414,9,384,30},false,true,{255,255,255});
#else
                text(title,445,18);
#endif
            } else if(screen_==Screen::Help) {
                renderHelp();
            }
        }
        if(screen_==Screen::Options)
            for(int channel=0;channel<3;++channel) renderSlider(channel);
        const auto controls=buttons(muted);
        if(screen_==Screen::Setup && setupHelp_ && focus_>=0 && focus_<int(controls.size())) {
            const auto hint=setupHint(controls[focus_].command);
            constexpr SDL_Rect box{395,505,380,78};
            int pixels=12,advance=17;
            for(;pixels>=10;--pixels) {
                int lines=0;
                wrapText(hint,box.w,pixels,false,[&](const auto &){++lines;});
                advance=std::min(17,box.h/std::max(lines,1));
                if(advance>=pixels+2 || pixels==10)break;
            }
            campaignText(hint,box,pixels,false,false,{255,255,255},std::max(advance,pixels+2));
        }
        for(size_t i=0;i<controls.size();++i) {
            const auto &b=controls[i]; const auto &r=b.rect;
            const bool mainModeButton=(screen_==Screen::SinglePlayer && r.x>=420) ||
                ((screen_==Screen::Help || screen_==Screen::Options) && b.command==Back && r.x==panelCloseBox.x);
            const bool optionsButton=screen_==Screen::Options && overlay();
            if(screen_==Screen::Options && i<6) continue; // Arrows are part of the sliders.
            if(screen_==Screen::Technology) {
                if(b.command==TreeSelector) continue; // Drawn in the faction pane.
                if(treeList_) renderer_.fillRect(r.x,r.y,r.w,r.h,8,30,42,255);
            }
            if(screen_==Screen::Chat && b.command<=ChatUp) continue;
            const bool dialog=confirming() || confirmingKeys();
            const bool pauseButton=screen_==Screen::About || screen_==Screen::Chat || screen_==Screen::Technology || screen_==Screen::Pause || screen_==Screen::Diplomacy || dialog || optionsButton;
            const bool pushed=(int(i)==pressed_ && hovered_==pressed_) ||
                (screen_==Screen::Diplomacy && b.command==DiplomacyHelp && pickingHelp_);
            if(screen_==Screen::Setup && b.command==SetupTree) {
                bevel(r,setupBevel_,pushed);
                if(setupTreeIcon_)renderer_.draw(setupTreeIcon_,
                    {float(r.x+3+pushed),float(r.y+3-pushed),31,31,3,3,34,34});
                else text("T",r.x+12,r.y+10);
                continue;
            }
            if(screen_==Screen::Setup && int(i)>=setupChoiceStart) {
                const auto c=setupBevel_[0];
                renderer_.fillRect(r.x,r.y,r.w,r.h,c.r,c.g,c.b,255);
                renderer_.fillRect(r.x+1,r.y+1,r.w-2,r.h-2,0,0,0,255);
#ifdef __APPLE__
                const auto color=int(i)==focus_?setupFocus_:std::array<uint8_t,3>{255,255,255};
                pauseButtonText_.drawColored(panelCell(b.label,r.w-12),r.x+6,r.y+5,
                    color[0],color[1],color[2],12,true,1,false,-1,true);
#else
                text(b.label,r.x+6,r.y+5);
#endif
                continue;
            }
            if(screen_==Screen::Setup && b.command==SetupDifficulty && (!aridMap_ || !conquest_))continue;
            if(screen_==Screen::Setup && (b.command==Resources || b.command==StartingAge) && !aridMap_)continue;
            if(screen_==Screen::Setup && (b.command==SetupDifficulty || b.command==StartingAge || b.command==Resources || b.command==Population || b.command==Victory ||
                    b.command==Location || b.command==RevealMap || b.command==HumanCiv || b.command==AiCiv)) {
                const bool civ=b.command==HumanCiv || b.command==AiCiv;
                const int arrowX=civ?r.x:r.x+r.w-18;
                const auto c=setupBevel_[0];
                renderer_.fillRect(arrowX,r.y,18,24,c.r,c.g,c.b,255);
                renderer_.fillRect(arrowX+1,r.y+1,16,22,0,0,0,255);
                if(setupArrow_)
                    renderer_.draw(setupArrow_,{float(arrowX+3),float(r.y+6),12,12,13,13,25,25});
                else
                    renderer_.draw(sliderSprites_[1],{float(arrowX+2),float(r.y+5),14,13,12,12,26,25});
                const int x=r.x+(civ?26:7);
#ifdef __APPLE__
                const auto color=int(i)==focus_?setupFocus_:(civ?std::array<uint8_t,3>{0,0,0}:std::array<uint8_t,3>{255,255,255});
                pauseButtonText_.drawColored(panelCell(b.label,civ?98:140),x,r.y+3,
                    color[0],color[1],color[2],12,true,1,!civ,-1,true);
#else
                text(b.label,x,r.y+3,!civ);
#endif
                continue;
            }
            if(screen_==Screen::Setup && (b.command==Play || b.command==Back || b.command==ResetSetup)) {
                bevel(r,setupBevel_,pushed);
#ifdef __APPLE__
                const auto color=int(i)==focus_?setupFocus_:std::array<uint8_t,3>{255,255,255};
                if(r.w==17)pauseButtonText_.drawColored(b.label,r.x+5+pushed,r.y-pushed,
                    color[0],color[1],color[2],12,false,1,true,-1,true);
                else drawPanelLabel(b.label,r,pushed,true,color);
#else
                text(b.label,r.x+4,r.y+4);
#endif
                continue;
            }
            const bool speedRow=b.command>=SpeedChoice && b.command<SpeedChoice+3;
            const bool detailRow=b.command>=DetailChoice && b.command<DetailChoice+3;
            const bool sizeRow=b.command>=ResolutionChoice && b.command<ResolutionChoice+int(matchSizes.size());
            const bool toggle=b.command>=TwoButtonMouse && b.command<=AudioTaunts;
            if(optionsButton && (speedRow || sizeRow || detailRow || toggle)) {
                bool selected=false;
                switch(b.command) {
                case TwoButtonMouse: selected=pendingTwoButton_;break;
                case FriendOrEnemyColors: selected=pendingColors_;break;
                case OneClickGarrison: selected=pendingGarrison_;break;
                case AudioTaunts: selected=pendingTaunts_;break;
                default:
                    selected=detailRow ? detailModes[b.command-DetailChoice]==pendingDetail_ :
                        b.command==(speedRow?SpeedChoice+pendingSpeed_:ResolutionChoice+pendingSize_);
                }
                // A checked toggle keeps its raised border. Only a selected
                // radio button stays depressed after release.
                const int inset=(selected && !toggle) || pushed;
                panelRadio(r,selected,inset,optionsBevel_);
                const auto color=int(i)==focus_?optionsFocus_:std::array<uint8_t,3>{255,255,255};
                const int labelOffset=toggle?35:40;
                // Keep explicit breaks in the localized mouse interface label.
                const bool split=toggle && b.label.find('\n')!=std::string::npos;
                const int top=r.y+(toggle?7:6)-(split?9:0);
                campaignText(b.label,{r.x+labelOffset,top,r.w-labelOffset,split?36:20},13,true,false,color);
                continue;
            }
            if(screen_==Screen::Launcher && button_) {
                image(int(i)==focus_ && focused_?focused_:button_,r.x-40,r.y-9);
            } else if(mainModeButton || pauseButton) {
                const bool tree=screen_==Screen::Technology;
                if(dialog)shadeDialogButton(r,confirmationBox().y);
                if(screen_==Screen::Diplomacy && b.command==DiplomacyHelp)
                    shadeDialogButton(r,r.y+3);
                if(mainModeButton && !b.enabled) {
                    const auto edge=mainBevel_[0];
                    for(int offset:{0,r.h-2})renderer_.fillRect(r.x,r.y+offset,r.w,2,edge.r,edge.g,edge.b,255);
                    for(int offset:{0,r.w-2})renderer_.fillRect(r.x+offset,r.y,2,r.h,edge.r,edge.g,edge.b,255);
                } else bevel(r,mainModeButton?mainBevel_:(dialog || tree)?confirmationBevel_:optionsButton?optionsBevel_:pauseBevel_,pushed);
                if(tree && (b.command==PreviousTree || b.command==NextTree)) {
                    // Clip the installed 9x17 arrow to the inside of the bevel.
                    if(auto *arrow=treeArrows_[b.command==NextTree]) {
                        renderer_.draw(arrow,{float(r.x+21),float(r.y+3),9,14,0,float(1-pushed),9,float(15-pushed)});
                        continue;
                    }
                }
            } else if(screen_!=Screen::Main && !(r.x<400 && (screen_==Screen::SinglePlayer || (screen_==Screen::Options && !overlay())))) {
                renderer_.fillRect(r.x,r.y,r.w,r.h,48,111,145,255);
                renderer_.fillRect(r.x+1,r.y+1,r.w-2,r.h-2,0,0,0,255);
                renderer_.fillRect(r.x+3,r.y+3,r.w-6,r.h-6,0,42,53,255);
                for(int y=r.y+5;y<r.y+r.h-3;y+=4) renderer_.fillRect(r.x+3,y,r.w-6,1,0,12,20,255);
            }
            const bool navigation = r.x<420 && (screen_==Screen::Main || screen_==Screen::SinglePlayer || (screen_==Screen::Options && return_==Screen::Main));
            if(!mainModeButton && !pauseButton && int(i)==focus_ && b.enabled && (!navigation || (b.command!=SinglePlayer && b.command!=Options && b.command!=Training))) renderer_.fillRect(r.x,r.y+r.h-3,r.w,2,102,152,203,255);
#ifdef __APPLE__
            if(pauseButton) {
                // F10 confirmations inherit the parent focus color, even
                // though their bevel and background use the popup design.
                const auto &highlight=optionsButton?optionsFocus_:pauseFocus_;
                // Clear Tributes retains the normal label even with no Spaceport.
                const bool normalLabel=b.enabled || screen_==Screen::Diplomacy;
                const auto color=!normalLabel?std::array<uint8_t,3>{147,142,138}:int(i)==(screen_==Screen::Chat?hovered_:focus_)?highlight:std::array<uint8_t,3>{255,255,255};
                if(screen_==Screen::Technology && b.command==Resume) {
                    const int x=r.x+(r.w-lineWidth(b.label,11,true))/2+int(pushed);
                    pauseButtonText_.drawColored(b.label,x,r.y+3-int(pushed),color[0],color[1],color[2],11,true,1,true,-1,true);
                } else if(screen_==Screen::Technology)
                    campaignText(b.label,{r.x,r.y+2,r.w,16},12,true,true,color);
                else if(optionsButton && b.command==Mute)
                    campaignText(b.label,{r.x,r.y+7,r.w,18},13,true,true,color);
                else drawPanelLabel(b.label,r,pushed,normalLabel,color);
                continue;
            }
#endif
#ifdef __APPLE__
            const bool setupChoice=screen_==Screen::Setup && b.command!=Play && b.command!=Back;
            const auto &focusColor=screen_==Screen::Setup?setupFocus_:overlay()?(screen_==Screen::Options?optionsFocus_:pauseFocus_):mainFocus_;
            if(mainModeButton) {
                const auto color=!b.enabled?std::array<uint8_t,3>{153,138,138}:int(i)==focus_?focusColor:std::array<uint8_t,3>{255,255,255};
                if(b.command==Back)
                    pauseButtonText_.drawColored(b.label,r.x+5+pushed,r.y-pushed,color[0],color[1],color[2],12,false,1,true,-1,true);
                else drawPanelLabel(b.label,r,pushed,b.enabled,color);
            } else if(navigation) {
                // Sidebar captions remain white on unavailable destinations.
                pauseButtonText_.drawColored(b.label,b.caption.x,b.caption.y,255,255,255,12,true,1,true,-1,true);
            } else {
                auto &font=setupChoice?captionText_:buttonText_;
                const int pixels=setupChoice?captionPixels_:buttonPixels_;
                const bool bold=setupChoice?captionBold_:buttonBold_;
                const float x=r.x+(r.w-font.width(b.label,pixels,bold))/2.f;
                const float y=r.y+(r.h-font.height(b.label,pixels,bold))/2.f;
                font.draw(b.label,x,y,b.enabled,pixels,bold,int(i)==focus_ && b.enabled,focusColor);
            }
#else
            const float x=navigation?b.caption.x:r.x+(r.w-lineWidth(b.label,buttonPixels_,buttonBold_))/2.f;
            const float y=navigation?b.caption.y:r.y+(pauseButton?7:12);
            text(b.label,x,y,b.enabled);
#endif
        }
        renderer_.endFrame();
    }
};
}
