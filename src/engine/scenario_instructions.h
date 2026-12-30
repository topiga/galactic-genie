// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <algorithm>
#include <array>
#include <cstdint>
#include <cmath>
#include <optional>
#include <deque>
#include <functional>
#include <string>
#include <sstream>
#include <vector>

namespace swgb {

// Source interface rectangle 622 by 51 pixels, with a one-pixel text inset.
template<class Width>
std::vector<std::string> scenarioInstructionLines(const std::string &text,Width width,float maxWidth=620.f) {
    std::vector<std::string> lines;
    std::istringstream paragraphs(text);
    std::string paragraph;
    while(std::getline(paragraphs,paragraph)) {
        if(!paragraph.empty() && paragraph.back()=='\r') paragraph.pop_back();
        std::string line;
        size_t start=0;
        while(start<paragraph.size()) {
            const size_t word=paragraph.find_first_not_of(' ',start);
            if(word==std::string::npos) break;
            const size_t end=paragraph.find(' ',word);
            const auto part=paragraph.substr(start,end-start);
            const bool wrap=!line.empty() && width(line+part)>maxWidth;
            const bool fresh=line.empty() || wrap;
            if(wrap) {
                lines.push_back(std::move(line));
                line=paragraph.substr(word,end-word);
            } else line+=part;
            // An unbroken message can exceed the panel even on a fresh line.
            // Measure whole UTF-8 prefixes, keeping at least one code point
            // when a single glyph is wider than the available space.
            if(fresh && width(line)>maxWidth) {
                std::vector<size_t> edges;
                for(size_t i=1;i<line.size();++i)
                    if((line[i]&0xc0)!=0x80) edges.push_back(i);
                edges.push_back(line.size());
                size_t from=0;
                for(auto first=edges.begin();first!=edges.end();) {
                    const auto next=std::partition_point(first+1,edges.end(),[&](size_t pos) {
                        return width(line.substr(from,pos-from))<=maxWidth;
                    });
                    if(next==edges.end())break;
                    const size_t to=*(next-1);
                    lines.push_back(line.substr(from,to-from));
                    from=to;
                    first=next;
                }
                line.erase(0,from);
            }
            if(end==std::string::npos) break;
            start=end;
        }
        lines.push_back(std::move(line));
    }
    return lines;
}

class ScenarioInstructions {
    struct Line {
        std::string text, sound;
        int duration=0;
        uint8_t color=243;
        double submitted=0;
    };
    struct Panel {
        Line visible;
        std::deque<Line> waiting;
        double started=0;
    };
    std::array<Panel,3> panels_;
    double now_=0, audioEnd_=0, lastPoll_=0;
    int speaking_=-1;
    std::string lastSound_;
    std::function<double()> clock_;
    std::function<float(const std::string &)> play_;
    std::function<std::optional<bool>()> playing_;
    std::function<void()> stop_;

    void present(int channel,Line line) {
        auto &panel=panels_[channel];
        panel.visible=std::move(line);
        panel.started=now_;
        lastSound_=panel.visible.sound;
        const double seconds=!lastSound_.empty() && play_ ? play_(lastSound_) : 0.;
        if(seconds>0) {
            speaking_=channel;
            audioEnd_=now_+seconds;
            lastPoll_=now_;
        }
    }

    void releaseVoice(int channel) {
        if(stop_) stop_();
        speaking_=-1;
        // A caption or unavailable clip has no playback completion to
        // wake the queue. Dispatch it just as show() would on an idle mixer.
        while(speaking_<0) {
            // 4cd9e0 examines its own FIFO first, then its two linked panels.
            int next=-1;
            const auto consider=[&](int i) {
                const auto &q=panels_[i].waiting;
                if(!q.empty() && (next<0 || q.front().submitted<panels_[next].waiting.front().submitted)) next=i;
            };
            consider(channel);
            for(int i=0;i<3;++i) if(i!=channel) consider(i);
            if(next<0) return;
            auto &q=panels_[next].waiting;
            auto line=std::move(q.front());q.pop_front();
            present(next,std::move(line));
            channel=next;
        }
    }

public:
    double now() const { return clock_ ? clock_() : now_; }
    void clock(std::function<double()> read) {clock_=std::move(read);}
    void audio(std::function<float(const std::string&)> play,std::function<std::optional<bool>()> playing,
               std::function<void()> stop) {
        play_=std::move(play); playing_=std::move(playing); stop_=std::move(stop);
    }
    void reset() {
        if(speaking_>=0 && stop_) stop_();
        panels_={};lastSound_.clear();speaking_=-1;now_=0;
    }
    const std::string &text(int channel) const {return panels_.at(channel).visible.text;}
    std::string activeSound() const {return speaking_<0 ? std::string{} : panels_[speaking_].visible.sound;}
    uint8_t color(int channel) const {return panels_.at(channel).visible.color;}
    static int channel(int number) {return number==1 || number==2 ? number : 0;}
    static constexpr float panelTop(int index) { return 34.f + 60.f * index; }
    // Keep result prompts and status notices clear of the active 51-pixel
    // dialogue panels. Work in screen pixels before applying world zoom.
    float overlayTop(float y, float height) const {
        constexpr float gap = 4.f;
        for (int i = 0; i < 3; ++i) {
            if (text(i).empty()) continue;
            const float top = panelTop(i);
            const float below = top + 51.f + gap;
            if (y < below && y + height + gap > top) y = below;
        }
        return y;
    }
    void clear(int index) {
        panels_[index].visible={};
        if(speaking_==index) releaseVoice(index);
    }
    void show(int index,std::string text,int duration,const std::string &sound) {
        if(text.empty()) { clear(index);return; }
        uint8_t color=243;
        const struct {const char *tag;uint8_t color;} colors[]={
            {"<BLUE>",21},{"<RED>",37},{"<GREEN>",241},{"<YELLOW>",243},{"<ORANGE>",85},
            {"<PURPLE>",117},{"<AQUA>",251},{"<GREY>",133},{"<WHITE>",243}
        };
        if(text.front()=='<') for(const auto &item:colors) {
            const std::string tag=item.tag;
            if(text.find(tag)!=std::string::npos) {text.erase(0,tag.size());color=item.color;break;}
        }
        // The original panel has room for 511 single-byte language characters.
        size_t characters=0;
        for(size_t i=0;i<text.size();++i) if((uint8_t(text[i])&0xc0)!=0x80 && ++characters>511) {
            text.resize(i);break;
        }
        const auto &visible=panels_[index].visible;
        if(!visible.text.empty() && visible.text==text && (visible.duration>0)==(duration>0) &&
           lastSound_==sound) return;
        Line line{std::move(text),sound,duration,color,now_};
        if(speaking_>=0) panels_[index].waiting.push_back(std::move(line));
        else present(index,std::move(line));
    }
    void advance(double elapsed) {
        now_=clock_ ? clock_() : now_+elapsed;
        // Timestamps rounded separately from milliseconds can differ by
        // one representable step at an exact deadline (3.02 to 4.02).
        const auto due=[&](double start,int seconds) {
            return now_>=std::nextafter(start+seconds,start);
        };
        for(int i=0;i<3;++i) {
            auto &panel=panels_[i];
            if(speaking_==i) {
                if(due(lastPoll_,1)) {
                    const auto active=playing_ ? playing_() : std::optional<bool>(now_<audioEnd_);
                    if(!active.has_value())continue;
                    lastPoll_=now_;
                    if(!*active) releaseVoice(i);
                }
            } else if(panel.visible.duration>0 && due(panel.started,panel.visible.duration)) {
                panel.visible={};
            }
        }
    }
};

} // namespace swgb
