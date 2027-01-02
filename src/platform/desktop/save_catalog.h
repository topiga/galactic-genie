// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <algorithm>
#include <filesystem>
#include <string>
#include <vector>

namespace desktop {

// Installed prompts may quote a filename in place. Insert it literally
// once, even when the name itself contains a percent sign.
inline std::string saveSlotPrompt(std::string prompt,const std::string &name) {
    const auto marker=prompt.find("%s");
    if(marker==std::string::npos)prompt+="\n"+name;
    else prompt.replace(marker,2,name);
    return prompt;
}

// Keep legacy skirmish.ggs and campaign.ggs visible in the same list.
// Never resolve an empty profile against the current working directory.
inline std::filesystem::path saveSlotPath(const std::filesystem::path &profile,
                                           const std::string &name) {
    if(profile.empty() || name.empty() || name.size()>200 ||
       name.front()=='.' || name.front()==' ' || name.back()=='.' || name.back()==' ' ||
       name.find_first_of("<>:\"/\\|?*")!=std::string::npos)return {};
    for(unsigned char c:name)if(c<32 || c==127)return {};
    // Windows reserves device names even with an extension.
    auto base=name.substr(0,name.find('.'));
    while(!base.empty() && base.back()==' ')base.pop_back();
    for(char &c:base)if(c>='a' && c<='z')c-=32;
    if(base=="CON" || base=="PRN" || base=="AUX" || base=="NUL" ||
       (base.size()==4 && (base.compare(0,3,"COM")==0 || base.compare(0,3,"LPT")==0) &&
        base[3]>='0' && base[3]<='9'))return {};
    return profile/std::filesystem::u8path(name+".ggs");
}

// Only enumerate direct, ordinary save files. A directory read failure
// must not look like a successful empty or partial list in the chooser.
inline std::vector<std::string> saveSlotNames(const std::filesystem::path &profile,
                                              std::error_code &error) {
    namespace fs=std::filesystem;
    if(profile.empty()) {
        error=std::make_error_code(std::errc::invalid_argument);
        return {};
    }
    std::vector<std::string> names;
    for(fs::directory_iterator it(profile,error),end; !error && it!=end; it.increment(error)) {
        const auto &path=it->path();
        if(path.extension()!=".ggs")continue;
        const auto name=path.stem().u8string();
        if(saveSlotPath(profile,name)!=path)continue;
        const auto status=it->symlink_status(error);
        if(error)return {};
        if(fs::is_regular_file(status))names.push_back(name);
    }
    if(error)return {};
    std::sort(names.begin(),names.end());
    return names;
}

} // namespace desktop
