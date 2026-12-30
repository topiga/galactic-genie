// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <algorithm>
#include <array>
#include <filesystem>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace desktop {

// Single-player messages never become simulation commands or network packets.
class LocalChat {
public:
    static constexpr int last=62,visible=4;
    struct Line {
        std::string text;
        int voice=0;
        // Snapshot names since the roster can shrink after resignations.
        std::vector<std::string> recipients{};
    };
    std::vector<Line> history;
    std::string draft;
    size_t cursor=0; // UTF-8 byte offset, always between code points.
    size_t firstVisible=0;
    size_t adjacent(size_t pos,bool right) const {
        if(right) {
            if(pos<draft.size()) ++pos;
            while(pos<draft.size() && (draft[pos]&0xc0)==0x80) ++pos;
        } else {
            if(pos) --pos;
            while(pos && (draft[pos]&0xc0)==0x80) --pos;
        }
        return pos;
    }
    // Number of newer messages below the visible history. Taunt selection
    // and the draft are independent of this position.
    int historyOffset=0;
    void scrollHistory(int rows,int lines) {
        const int limit=std::max(0,int(history.size())-std::max(1,lines));
        historyOffset=std::clamp(historyOffset+rows,0,limit);
    }
    void pageHistory(bool older,int lines) {
        const int page=std::max(1,lines);
        scrollHistory(older?page:-page,page);
    }
    // The Commands tab filters the same numbered recordings. A row
    // offset in that list is not the voice ID used for playback or recall.
    static constexpr std::array<int,13> commandIds={3,4,5,6,31,32,33,34,35,36,37,38,42};
    bool commands=false;
    int first=1;
    int scrollRange() const { return (commands?int(commandIds.size()):last)-visible; }
    int rowVoice(int row) const { return commands?commandIds[first-1+row]:first+row; }
    void showCommands(bool value) {
        if(commands==value)return;
        commands=value;
        first=1;
    }
    int selected=0;

    // Browse sent lines without submitting them or losing an unfinished edit.
    size_t recalled=0;
    Line savedDraft;
    size_t savedCursor=0;
    void recall() {
        if(history.empty())return;
        if(!recalled) {
            savedDraft={draft,selected};
            savedCursor=cursor;
        }
        if(recalled==history.size()) {
            draft=std::move(savedDraft.text);
            selected=savedDraft.voice;
            cursor=savedCursor;
            recalled=0;
        } else {
            const auto &line=history[history.size()-1-recalled];
            ++recalled;
            draft=line.text;
            selected=line.voice;
            cursor=draft.size();
        }
        firstVisible=0;
    }

    static int number(std::string_view input) {
        if(input.empty() || input.size()>2) return 0;
        int n=0;
        for(char c:input) {
            if(c<'0' || c>'9') return 0;
            n=10*n+c-'0';
        }
        return n<=last?n:0;
    }
    void scroll(int rows) { first=std::clamp(first+rows,1,scrollRange()+1); }
    void choose(int id,const std::string &text) {
        if(id<1 || id>last || text.empty()) return;
        recalled=0;draft=text;cursor=draft.size();firstVisible=0;
        selected=id;
    }
    void clearDraft() { recalled=0;draft.clear();cursor=firstVisible=0;selected=0; }
    void type(std::string_view input) {
        // SDL_TEXTINPUT supplies whole UTF-8 code points. Never truncate a sequence.
        for(size_t i=0;i<input.size();) {
            size_t end=i+1;
            while(end<input.size() && (input[end]&0xc0)==0x80) ++end;
            if(draft.size()+end-i>240) break;
            if(static_cast<unsigned char>(input[i])>=32) {
                recalled=0;
                firstVisible=std::min(firstVisible,cursor);
                draft.insert(cursor,input.substr(i,end-i));
                cursor+=end-i;
                selected=0;
            }
            i=end;
        }
    }
    void erase(bool forward=false) {
        const auto other=adjacent(cursor,forward);
        if(other==cursor) return;
        const auto start=std::min(cursor,other);
        recalled=0;
        firstVisible=std::min(firstVisible,start);
        draft.erase(start,std::max(cursor,other)-start);
        cursor=start;
        selected=0;
    }
    template<class Lookup> bool send(Lookup label,std::vector<std::string> recipients={}) {
        if(draft.find_first_not_of(' ')==std::string::npos) return false;
        int voice=selected?selected:number(draft);
        std::string text=voice?label(voice):draft;
        if(text.empty()) {text=draft;voice=0;}
        if(history.size()==64) history.erase(history.begin());
        history.push_back({std::move(text),voice,std::move(recipients)});
        historyOffset=0;
        clearDraft();
        return true;
    }
};

// Stock recordings are named "01, ...mp3". Their descriptive suffix varies
// across releases. User input must never be treated as a filename.
inline std::array<std::string,LocalChat::last+1> tauntFiles(const std::filesystem::path &directory) {
    std::array<std::string,LocalChat::last+1> files{};
    std::error_code ec;
    for(std::filesystem::directory_iterator it(directory,ec),end; !ec && it!=end;it.increment(ec)) {
        const auto &path=it->path();
        const auto name=path.filename().string();
        if(name.size()<7 || name[2]!=',' || (path.extension()!=".mp3" && path.extension()!=".MP3")) continue;
        const int id=LocalChat::number(std::string_view(name).substr(0,2));
        if(id && it->is_regular_file(ec) && (files[id].empty() || path.string()<files[id])) files[id]=path.string();
    }
    return files;
}
} // namespace desktop
