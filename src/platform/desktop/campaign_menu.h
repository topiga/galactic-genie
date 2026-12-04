// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "../../core/cpx.h"
#include "../../engine/assets.h"
#include "campaign_story.h"
#include <SDL.h>
#include <sstream>
#include <stdexcept>

namespace desktop {

struct CampaignSlot {
    int index;
    SDL_Rect picture, caption;
};

// The POS records in INTERFAC describe both the galaxy selectors and the mission pages.
class CampaignArt {
    swgb::Renderer &renderer_;
    swgb::ResourceSet &resources_;
    std::vector<swgb::Texture *> pictures_, dialog_, buttons_, storyFrames_, objectiveArt_, objectiveTabs_;
    void clear(std::vector<swgb::Texture *> &frames) {
        for(auto *frame:frames) renderer_.destroyTexture(frame);
        frames.clear();
    }
    void loadFrames(int sheetId,const swgb::Palette &palette,std::vector<swgb::Texture *> &frames) {
        std::vector<uint8_t> bytes;
        std::string error;
        swgb::Slp sheet;
        if(!resources_.read(sheetId,bytes) || !sheet.parse(std::move(bytes),&error))
            throw std::runtime_error("Campaign artwork "+std::to_string(sheetId)+": "+error);
        decodeFrames(sheet,palette,frames);
    }
    void decodeFrames(const swgb::Slp &sheet,const swgb::Palette &palette,std::vector<swgb::Texture *> &frames) {
        std::string error;
        for(size_t i=0;i<sheet.frameCount();++i) {
            swgb::SlpImage img;
            if(!sheet.decode(i,img,&error)) throw std::runtime_error(error);
            std::vector<uint8_t> pixels(size_t(img.width)*img.height*4);
            swgb::colorize(img,palette,{},pixels.data(),img.width);
            frames.push_back(renderer_.createTexture(img.width,img.height,pixels.data()));
        }
    }
public:
    std::vector<CampaignSlot> slots;
    std::array<swgb::Rgba,6> bevel{};
    std::array<uint8_t,3> focus{};
    int shadePercent=0;
    CampaignArt(swgb::Renderer &renderer,swgb::ResourceSet &resources):renderer_(renderer),resources_(resources) {}
    ~CampaignArt() { clear(pictures_);clear(dialog_);clear(buttons_);clear(storyFrames_);clear(objectiveArt_);clear(objectiveTabs_); }
    void load(bool episodeII,int campaign) {
        clear(pictures_);clear(dialog_);clear(buttons_);slots.clear();
        // XCAM8 (the tutorial) shares XCAM4's difficulty controls.
        const int design=campaign ? (episodeII ? 53220+4*campaign : 53120+campaign) : (episodeII?53221:53015);
        const int posId=campaign ? (episodeII ? (campaign==1?53230:53226) : 53020+campaign) : (episodeII?53231:53020);
        std::vector<uint8_t> data;
        std::array<int,6> indices{};
        auto settings=[&](int id,int &sheet,int &pal,int &button,int &dialog) {
            if(!resources_.read(id,data)) throw std::runtime_error("Missing campaign interface "+std::to_string(id));
            std::istringstream input(std::string(data.begin(),data.end()));
            std::string line,key,skip;
            while(std::getline(input,line)) {
                std::istringstream row(line);
                if(!(row>>key)) continue;
                if(key=="bevel_colors") {
                    for(auto &index:indices) if(!(row>>index) || index<0 || index>255)
                        throw std::runtime_error("Invalid campaign bevel color");
                    continue;
                }
                if(key=="focus_color1") {
                    for(auto &channel:focus) {
                        int level;
                        if(!(row>>level) || level<0 || level>255) throw std::runtime_error("Invalid campaign focus color");
                        channel=uint8_t(level);
                    }
                    continue;
                }
                row>>skip;
                if(key=="shade_amount") row>>shadePercent;
                if(key=="background1_files") row>>skip>>sheet;
                else if(key=="palette_file") row>>pal;
                else if(key=="button_file") row>>button;
                else if(key=="popup_dialog_sin") row>>dialog;
            }
        };
        int sheet=-1,pal=-1,button=-1,dialog=-1;
        settings(design,sheet,pal,button,dialog);
        swgb::Palette palette;std::string error;
        if(!resources_.read(pal,data) || !palette.parse(data,&error))
            throw std::runtime_error("Missing campaign palette "+std::to_string(pal));
        loadFrames(sheet,palette,pictures_);
        if(campaign) {
            int popup=-1;
            settings(dialog,popup,pal,button,dialog);
            loadFrames(popup,palette,dialog_);
            loadFrames(button,palette,buttons_);
        }
        for(size_t i=0;i<bevel.size();++i) bevel[i]=palette[uint8_t(indices[i])];
        if(!resources_.read(posId,data)) throw std::runtime_error("Missing campaign positions "+std::to_string(posId));
        std::istringstream positions(std::string(data.begin(),data.end()));
        std::string line;
        int previous=0;
        while(std::getline(positions,line)) {
            std::istringstream row(line);CampaignSlot slot{};
            row>>std::ws;if(row.eof()) continue;
            auto &p=slot.picture;auto &c=slot.caption;
            if(!(row>>slot.index>>p.x>>p.y>>p.w>>p.h>>c.x>>c.y>>c.w>>c.h) || slot.index!=++previous || slot.index>12)
                throw std::runtime_error("Invalid campaign positions "+std::to_string(posId));
            if(p.x<0) continue;
            if(p.w<=0 || p.h<=0 || c.w<=0 || c.h<=0 || size_t(4*slot.index)>=pictures_.size())
                throw std::runtime_error("Invalid campaign picture "+std::to_string(slot.index));
            slots.push_back(slot);
        }
        if(slots.empty()) throw std::runtime_error("Empty campaign selector");
    }
    void loadObjectives() {
        if(!objectiveTabs_.empty()) return;
        std::vector<uint8_t> bytes;swgb::Palette palette;std::string error;
        if(!resources_.read(50500,bytes) || !palette.parse(bytes,&error))
            throw std::runtime_error("Missing objectives palette: "+error);
        loadFrames(53208,palette,objectiveArt_);
        loadFrames(53005,palette,objectiveTabs_);
        if(objectiveArt_.size()!=1 || objectiveTabs_.size()!=6)
            throw std::runtime_error("Invalid objectives artwork");
        constexpr int edges[]={219,0,20,20,0,219}; // DLG_OBJX.SIN
        for(size_t i=0;i<6;++i) objectiveBevel[i]=palette[edges[i]];
    }
    std::array<swgb::Rgba,6> objectiveBevel{};
    swgb::Texture *objectiveFrame() const { return objectiveArt_.at(0); }
    swgb::Texture *objectiveTab(int index,bool active) const { return objectiveTabs_.at(2*index+int(active)); }
    void loadBriefing(const std::string &dir,const std::string &background,const std::string &track,CampaignStory &story) {
        clear(storyFrames_);
        auto bytes=[&](const std::string &name) {
            std::ifstream input(swgb::findFileNoCase(dir,name),std::ios::binary|std::ios::ate);
            auto count=input.tellg();
            if(count<=0 || count>64*1024*1024) throw std::runtime_error("Missing or invalid campaign artwork "+name);
            std::vector<uint8_t> data(static_cast<size_t>(count));input.seekg(0);
            if(!input.read(reinterpret_cast<char *>(data.data()),count)) throw std::runtime_error("Cannot read campaign artwork "+name);
            return data;
        };
        swgb::Palette palette;std::string error;
        if(!palette.parse(bytes(background+".pal"),&error)) throw std::runtime_error(error);
        for(auto &cue:story.cues) {
            if(cue.kind!=StoryCue::Kind::Text) continue;
            const auto distance=[&](const swgb::Rgba &c){
                const int r=c.r-cue.color[0],g=c.g-cue.color[1],b=c.b-cue.color[2];
                return r*r+g*g+b*b;
            };
            const auto &c=*std::min_element(palette.colors.begin(),palette.colors.end(),
                [&](const auto &a,const auto &b){return distance(a)<distance(b);});
            cue.color={c.r,c.g,c.b};
        }
        const auto append=[&](const std::string &name) {
            swgb::Slp sheet;
            if(!sheet.parse(bytes(name+".slp"),&error)) throw std::runtime_error(error);
            decodeFrames(sheet,palette,storyFrames_);
        };
        append(background);
        if(storyFrames_.size()!=1) throw std::runtime_error("Expected one briefing backdrop");
        if(std::any_of(story.cues.begin(),story.cues.end(),[](const StoryCue &c){return c.kind==StoryCue::Kind::Picture;}))
            append(track);
        for(const auto &cue:story.cues)
            if(cue.kind==StoryCue::Kind::Picture && size_t(cue.frame)+1>=storyFrames_.size())
                throw std::runtime_error("Missing campaign briefing frame");
    }
    void closeBriefing() {clear(storyFrames_);}
    swgb::Texture *briefingFrame(size_t frame) const {return storyFrames_.at(frame);}
    swgb::Texture *picture(int frame=0) const {return pictures_.at(size_t(frame));}
    swgb::Texture *dialog() const {return dialog_.at(0);}
    swgb::Texture *button(int frame) const {return buttons_.at(size_t(frame));}
};
}
