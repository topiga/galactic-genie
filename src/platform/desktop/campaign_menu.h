// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "../../core/cpx.h"
#include "../../engine/assets.h"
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
    std::vector<swgb::Texture *> pictures_, dialog_, buttons_;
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
    ~CampaignArt() { clear(pictures_);clear(dialog_);clear(buttons_); }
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
    swgb::Texture *picture(int frame=0) const {return pictures_.at(size_t(frame));}
    swgb::Texture *dialog() const {return dialog_.at(0);}
    swgb::Texture *button(int frame) const {return buttons_.at(size_t(frame));}
};
}
