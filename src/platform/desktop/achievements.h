// SPDX-License-Identifier: GPL-3.0-or-later
// Included inside Menu. Keep a snapshot so the match can be suspended.
struct ResultLine {
    std::string name;
    swgb::Rgba color;
    std::array<std::array<std::string,6>,5> cells;
};
std::vector<ResultLine> results_;
std::array<swgb::Texture*,5> resultArt_{};
int resultPage_=0;
std::string resultTime_;

void captureResults(const swgb::Game &game) {
    results_.clear();
    for(const auto &row:game.matchScores()) {
        const auto &p=row.points;
        const auto counter=[&](int n){return std::to_string(int(game.resource(row.id,n)));};
        ResultLine line{row.name,row.color,{}};
        line.cells[0]={std::to_string(p.military()),std::to_string(p.economy()),
                       std::to_string(p.technology()),std::to_string(p.society()),std::to_string(p.total()),""};
        // A dash marks an unavailable historical counter. Zero is a measured value.
        line.cells[1]={counter(20),counter(154),counter(43),counter(155),counter(41),"--"};
        line.cells[2]={counter(166),counter(167),counter(168),counter(169),counter(101),
                       counter(175)+"/"+counter(171)};
        line.cells[3]={"--","--","--",std::to_string(p.exploredPercent)+"%",counter(21),"--"};
        line.cells[4]={"--","--","--",counter(100),"--","--"};
        results_.push_back(std::move(line));
    }
    const int t=int(game.matchTime());
    char clock[32];
    std::snprintf(clock,sizeof(clock),"%02d:%02d:%02d",t/3600,t/60%60,t%60);
    resultTime_=clock;
    resultPage_=0;
}

std::vector<Button> resultButtons() const {
    std::vector<Button> buttons={{{645,497,130,37},original(9882),Back},
                                 {{512,497,130,37},original(9946),Play},
                                 {{776,4,20,20},"X",Back}};
    for(int i=0;i<6;++i)
        buttons.push_back({{82+108*i,541,99,48},original(9871+i),-200-i,i<5});
    return buttons;
}

void renderAchievements() {
    image(resultArt_[0],0,0);
    campaignText(original(9936),{290,2,258,34},27,true,true);
    campaignText(original(9871+resultPage_),{108,10,174,22},16,true,true);
    campaignText(resultTime_,{665,15,90,18},13,true,true);
    campaignText(original(9937),{24,50,118,20},12,true);
    campaignText(original(9945),{711,50,70,20},12,true,true);
    for(int col=0;col<(resultPage_?6:5);++col)
        campaignText(original(9886+10*resultPage_+col),{146+95*col,resultPage_?42:47,92,32},11,true,true);
    int y=82;
    for(const auto &row:results_) {
        // The F4 tint is meant for a dark background. Use the darker
        // player shade on the blue results table and keep grey readable.
        const auto c=row.color;
        const int low=std::min({c.r,c.g,c.b}),high=std::max({c.r,c.g,c.b});
        const auto shade=[&](int v){return uint8_t(high-low<32?64:128*(v-low)/(high-low));};
        const std::array<uint8_t,3> ink{shade(c.r),shade(c.g),shade(c.b)};
        renderer_.fillRect(16,y,124,33,ink[0],ink[1],ink[2],255);
        campaignText(row.name,{24,y+9,114,18},12,true);
        for(int col=0;col<6;++col)
            campaignText(row.cells[resultPage_][col],{146+95*col,y+9,92,18},12,true,true,ink);
        y+=52;
    }
    const auto buttons=resultButtons();
    for(int i=0;i<int(buttons.size());++i) {
        const auto &b=buttons[i];
        const auto r=b.rect;
        const bool down=pressed_==i && hovered_==i;
        if(i==2) {
            renderer_.fillRect(r.x,r.y,r.w,r.h,0,0,0,255);
            bevel(r,pauseBevel_,down);
        } else image(resultArt_[i<2?(down?4:3):(down || i-3==resultPage_?1:2)],r.x,r.y);
        using Color=std::array<uint8_t,3>;
        const Color ink=!b.enabled?Color{130,130,130}:
                        (hovered_>=0?hovered_:focus_)==i?Color{114,183,244}:Color{255,255,255};
        const int font=i<2?14:12;
        const bool multiline=lineWidth(b.label,font,i>=2)>r.w-6;
        campaignText(b.label,{r.x+3,r.y+(r.h-font)/2-(multiline?9:0),r.w-6,32},font,i>=2,true,ink);
    }
}
