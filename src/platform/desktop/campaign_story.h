// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "../../engine/assets.h"
#include <SDL.h>
#include <array>
#include <charconv>
#include <fstream>
#include <iomanip>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

namespace desktop {

struct StoryCue {
    enum class Kind { Text, Picture, Sound };
    Kind kind;
    SDL_Rect rect{};
    int begin=0, duration=0, frame=0, textId=0;
    std::string sound;
    std::array<uint8_t,3> color{};
};

inline std::string campaignVoicePath(const std::string &root,const std::string &name) {
    auto path=swgb::findFileNoCase(root+"/Sound/Campaign",name);
    return path.empty()?swgb::findFileNoCase(root+"/Sound/Scenario",name):path;
}

// Campaign MM files use milliseconds and reference localized text by DLL string ID.
struct CampaignStory {
    std::vector<StoryCue> cues;
    int duration=0, elapsed=-1;
    bool ending=false;

    void load(const std::string &path) {
        cues.clear();duration=0;elapsed=-1;
        std::ifstream input(path);
        if(!input) throw std::runtime_error("Missing campaign briefing "+path);
        std::string line;
        while(std::getline(input,line)) {
            std::istringstream fields(line);
            int id, red, green, blue;
            fields>>std::ws;
            if(fields.eof() || fields.peek()=='I') continue;
            StoryCue cue;
            std::string kind,value;
            auto &r=cue.rect;
            if(!(fields>>id>>kind>>r.x>>r.y>>r.w>>r.h>>cue.begin>>cue.duration>>cue.frame
                       >>std::quoted(value)>>red>>green>>blue) || id<1 || cues.size()>=4096 ||
               cue.begin<0 || cue.duration<0 || cue.begin>INT32_MAX-cue.duration ||
               red<0 || red>255 || green<0 || green>255 || blue<0 || blue>255)
                throw std::runtime_error("Invalid campaign briefing record in "+path);
            cue.color={uint8_t(red),uint8_t(green),uint8_t(blue)};
            if(kind=="WND") {duration=cue.begin+cue.duration;continue;}
            if(kind=="TEXT") {
                cue.kind=StoryCue::Kind::Text;
                auto result=std::from_chars(value.data(),value.data()+value.size(),cue.textId);
                if(result.ec!=std::errc{} || result.ptr!=value.data()+value.size() || cue.textId<0 || r.w<=0 || r.h<=0)
                    throw std::runtime_error("Invalid campaign dialogue reference");
            } else if(kind=="PICT") {
                cue.kind=StoryCue::Kind::Picture;
                if(cue.frame<0) throw std::runtime_error("Invalid campaign picture number");
            } else if(kind=="SND") {
                cue.kind=StoryCue::Kind::Sound;
                if(value.empty() || value.find_first_of("/\\:")!=std::string::npos || value=="." || value=="..")
                    throw std::runtime_error("Invalid campaign voice filename");
                cue.sound=value;
            } else throw std::runtime_error("Unknown campaign briefing record "+kind);
            cues.push_back(std::move(cue));
        }
        if(!duration) throw std::runtime_error("Campaign briefing has no duration");
    }
};

}
