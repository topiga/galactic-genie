// SPDX-License-Identifier: GPL-3.0-or-later
#include "platform/desktop/save_catalog.h"
#include <cassert>
#include <chrono>
#include <fstream>

int main() {
    namespace fs=std::filesystem;
    using namespace desktop;
    assert(saveSlotPrompt("Supprimer '%s' ?","été %s")=="Supprimer 'été %s' ?");
    assert(saveSlotPrompt("Replace?","100% complete")=="Replace?\n100% complete");
    const auto dir=fs::temp_directory_path()/
        ("gg-save-list-"+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    if(!fs::create_directory(dir))return 1;
    std::error_code ec;
    assert(saveSlotPath({},"slot").empty());
    assert(saveSlotNames({},ec).empty() && ec);
    assert(saveSlotNames(dir/"missing",ec).empty() && ec);
    assert(saveSlotNames(dir,ec).empty() && !ec);
    for(const auto *name:{"",".","..","../save","/abs","a/b","a\\b","C:slot","bad\nname",
                          "untitled."," hidden","trailing ",".hidden","Aux","COM1.foo","lpt9","nul .txt"})
        assert(saveSlotPath(dir,name).empty());
    assert(saveSlotPath(dir,std::string("ab\0cd",5)).empty());
    assert(saveSlotPath(dir,std::string(201,'x')).empty());
    const std::vector<std::string> names={"Mission 2.1","campagne été","campaign","skirmish"};
    for(const auto &name:names) {
        const auto file=saveSlotPath(dir,name);
        assert(file==dir/fs::u8path(name+".ggs"));
        std::ofstream(file)<<"test";
    }
    for(const auto *name:{"settings","campaign.ggs.tmp","test.ggs.lock",".hidden.ggs","old.ggs.bak"})
        std::ofstream(dir/name)<<"ignore";
    fs::create_directory(dir/"folder.ggs");
#ifndef _WIN32
    fs::create_symlink(dir/"campaign.ggs",dir/"link.ggs");
    fs::create_symlink(dir/"missing",dir/"broken.ggs");
#endif
    assert(saveSlotNames(dir,ec)==names && !ec);
    fs::remove_all(dir);
}
