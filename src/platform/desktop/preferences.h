// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <filesystem>
#include <array>
#include <algorithm>
#include <fstream>
#include <string>

namespace desktop {
struct Preferences {
    int music=100, effects=100, humanCiv=1, aiCiv=3, population=75;
    bool explored=false, conquest=true;
    int campaignDifficulty=3;
    std::array<int,8> completedMissions{};
    bool valid() const {
        return music>=0 && music<=100 && effects>=0 && effects<=100 &&
               humanCiv>=1 && humanCiv<=8 && aiCiv>=1 && aiCiv<=8 &&
               population>=25 && population<=200 && population%25==0 && campaignDifficulty>=1 && campaignDifficulty<=3 &&
               std::all_of(completedMissions.begin(),completedMissions.end(),[](int count){return count>=0 && count<=12;});
    }
};
inline bool readPreferences(const std::filesystem::path &path,Preferences &out) {
    std::ifstream file(path);Preferences parsed;int version=0,explored=0,conquest=0;
    if(!(file>>version>>parsed.music>>parsed.effects>>parsed.humanCiv>>parsed.aiCiv>>parsed.population>>explored) ||
       (version<1 || version>3) || (explored!=0 && explored!=1)) return false;
    if(version>=2 && (!(file>>conquest) || (conquest!=0 && conquest!=1))) return false;
    if(version==3) {
        if(!(file>>parsed.campaignDifficulty)) return false;
        for(auto &count:parsed.completedMissions) if(!(file>>count)) return false;
    }
    file>>std::ws;if(!file.eof() || !parsed.valid()) return false;
    parsed.conquest=conquest!=0;parsed.explored=explored!=0;out=parsed;return true;
}
inline bool writePreferences(const std::filesystem::path &path,const Preferences &settings,std::string &error) {
    if(!settings.valid()) {error="Invalid settings";return false;}
    const auto pending=path.string()+".tmp";
    {
        std::ofstream file(pending,std::ios::trunc);
        file<<3<<' '<<settings.music<<' '<<settings.effects<<' '<<settings.humanCiv<<' '
            <<settings.aiCiv<<' '<<settings.population<<' '<<int(settings.explored)<<' '<<int(settings.conquest)<<' '<<settings.campaignDifficulty;
        for(int count:settings.completedMissions) file<<' '<<count;
        file<<'\n';
        file.close();
        if(!file) {error="Cannot write settings: "+path.string();std::error_code ec;std::filesystem::remove(pending,ec);return false;}
    }
    std::error_code ec;std::filesystem::rename(pending,path,ec);
    if(ec) {error="Cannot replace settings: "+ec.message();std::filesystem::remove(pending,ec);return false;}
    return true;
}
}
