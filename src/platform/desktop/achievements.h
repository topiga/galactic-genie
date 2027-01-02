// SPDX-License-Identifier: GPL-3.0-or-later
// Included inside Menu. Keep a snapshot so the match can be suspended.
struct ResultLine {
    std::string name;
    std::array<std::array<std::string,6>,5> cells;
    std::string civilization;
    bool won=false;
    std::array<std::array<int,6>,5> ranks{};
};
std::vector<ResultLine> results_;
swgb::Game::MatchHistory history_;
std::array<swgb::Texture*,23> resultArt_{};
std::array<swgb::Rgba,6> resultBevel_{};
int resultPage_=0,resultColumn_=-1;
std::string resultTime_;

void captureResults(const swgb::Game &game) {
    history_=game.matchHistory();
    results_.clear();
    for(const auto &row:game.matchScores()) {
        const auto &p=row.points;
        const auto counter=[&](int n){return std::to_string(int(game.resource(row.id,n)));};
        // The live diplomacy list omits resigned players. Timeline labels
        // belong to the original score slots, even after a concession.
        ResultLine line{row.name,{},game.playerCivilizationName(row.id)};
        line.cells[0]={std::to_string(p.military()),std::to_string(p.economy()),
                       std::to_string(p.technology()),std::to_string(p.society()),std::to_string(p.total()),""};
        // A dash marks an unavailable historical counter. Zero is a measured value.
        line.cells[1]={counter(20),counter(154),counter(43),counter(155),counter(41),"--"};
        line.cells[2]={counter(166),counter(167),counter(168),counter(169),counter(101),
                       counter(175)+"/"+counter(171)};
        line.cells[3]={"","","",std::to_string(p.exploredPercent)+"%",counter(21),"--"};
        const int capacity=game.researchCapacity(row.id);
        const int percent=capacity?100*int(game.resource(row.id,21))/capacity:0;
        line.cells[3][5]=std::to_string(percent)+"%";
        // The original Society page reads the current temple stock (7).
        line.cells[4]={"--","--",counter(7),counter(100),"--","--"};
        if(row.id>=1 && row.id<=2 && !history_.samples.empty()) {
            for(int i=0;i<3;++i) {
                const int sec=history_.levels[row.id-1][i];
                if(sec<0)continue;
                char stamp[24];
                std::snprintf(stamp,sizeof(stamp),"%d:%02d",sec/60,sec%60);
                line.cells[3][i]=stamp;
            }
            line.cells[1][5]=std::to_string(history_.armyHigh[row.id-1]);
            line.cells[4][0]=std::to_string(history_.monuments[row.id-1]);
            line.cells[4][1]=std::to_string(history_.fortresses[row.id-1]);
            line.cells[4][4]=std::to_string(history_.workerHigh[row.id-1]);
        }
        // The desktop skirmish always uses human slot one. Windows
        // marks the winner separately from the highest personal score.
        line.won=game.matchResult()==(row.id==1?1:0);
        line.cells[4][5]=(line.won || (game.matchResult()<0 && !row.resigned))?original(4003):"";
        line.ranks[0][4]=p.total();
        for(int i=0;i<5;++i) {
            line.ranks[1][i]=int(game.resource(row.id,std::array<int,5>{20,154,43,155,41}[i]));
            line.ranks[2][i]=int(game.resource(row.id,i==4?101:166+i));
        }
        line.ranks[3][3]=p.exploredPercent;
        line.ranks[3][4]=int(game.resource(row.id,21));
        // Only the absolute research count receives a medal.
        line.ranks[4][2]=int(game.resource(row.id,7));
        line.ranks[4][3]=int(game.resource(row.id,100));
        if(row.id<=2 && !history_.samples.empty()) {
            const int slot=row.id-1;
            line.ranks[1][5]=history_.armyHigh[slot];
            line.ranks[4][0]=history_.monuments[slot];
            line.ranks[4][1]=history_.fortresses[slot];
            line.ranks[4][4]=history_.workerHigh[slot];
            for(int j=0;j<3;++j) {
                const int sec=history_.levels[slot][j];
                if(sec>0)line.ranks[3][j]=std::numeric_limits<int>::max()-sec;
            }
        }
        results_.push_back(std::move(line));
    }
    const int t=int(game.matchTime());
    char clock[32];
    std::snprintf(clock,sizeof(clock),"%02d:%02d:%02d",t/3600,t/60%60,t%60);
    resultTime_=clock;
    resultPage_=0;resultColumn_=-1;
}

static constexpr SDL_Rect resultClose{776,4,20,20};
std::vector<Button> resultButtons() const {
    std::vector<Button> buttons={{{644,497,130,37},original(9882),Back},
                                 {{512,497,130,37},original(9946),Play},
                                 {resultClose,"X",Back}};
    // The Society frame sits one pixel to the right of the regular grid.
    constexpr int tabs[]={83,191,299,407,516,623};
    for(int i=0;i<6;++i)
        buttons.push_back({{tabs[i],541,99,48},original(9871+i),-200-i,i<5 || !history_.samples.empty()});
    return buttons;
}

void renderResultsTable() {
    campaignText(original(9937),{30,50,112,20},12,true);
    campaignText(original(9945),{711,50,77,20},12,true,true);
    // The Windows table has unequal column widths. Title and value
    // use the same centers even when a heading wraps onto two lines.
    constexpr int centers[]={192,286,380,474,568,662};
    for(int col=0;col<(resultPage_?6:5);++col) {
        const auto &heading=original(9886+10*resultPage_+col);
        const int font=lineWidth(singleLineOriginal(9886+10*resultPage_+col),12,true)>92 &&
                       heading.find('\n')==std::string::npos?11:12;
        const auto split=heading.find('\n');
        if(split==std::string::npos) {
            campaignText(heading,{centers[col]-46,47,93,32},font,true,true);
        } else {
            // The first line includes the break in its centering width.
            campaignText(heading.substr(0,split),{centers[col]-46,47,90,17},font,true,true);
            campaignText(heading.substr(split+1),{centers[col]-46,65,93,17},font,true,true);
        }
    }
    int y=82,index=0;
    for(const auto &row:results_) {
        // Two-player skirmish slots use the original blue and red bands.
        image(resultArt_[6+index],2,y);
        using Ink=std::array<uint8_t,3>;
        const Ink ink=index?Ink{105,17,16}:Ink{41,53,70};
        // Each side in the desktop 1v1 has its own short team bar.
        renderer_.fillRect(730,y+14,4,6,173,38,0,255);
        renderer_.fillRect(734,y+16,29,2,173,38,0,255);
        renderer_.fillRect(763,y+14,4,6,173,38,0,255);
        if(row.won)image(resultArt_[19],9,y-6);
        ++index;
        campaignText(panelCell(row.name,114),{25,y+9,114,18},12,true);
        for(int col=0;col<6;++col) {
            const auto &label=row.cells[resultPage_][col];
            const int rank=row.ranks[resultPage_][col];
            const bool award=rank>0 && std::none_of(results_.begin(),results_.end(),[&](const auto &other) {
                return &other!=&row && other.ranks[resultPage_][col]>=rank;
            });
            // Windows offsets medals by three pixels per numeric
            // character, including a percent sign or time separator.
            if(award)image(resultArt_[20],centers[col]-21-3*int(label.size()),y+8);
            campaignText(label,{centers[col]-46,y+8,93,18},12,true,true,ink);
        }
        y+=52;
    }
}

void renderTimeline() {
    auto *tile=resultArt_[5];
    for(int y=35;y<486;y+=tile->height)for(int x=30;x<780;x+=tile->width) {
        const float w=float(std::min(tile->width,780-x)),h=float(std::min(tile->height,486-y));
        renderer_.draw(tile,{float(x),float(y),w,h,0,0,w,h});
    }
    for(int edge=0;edge<2;++edge) {
        const auto light=resultBevel_[edge],dark=resultBevel_[5-edge];
        const int w=750-2*edge,h=451-2*edge;
        renderer_.fillRect(30+edge,35+edge,w,1,dark.r,dark.g,dark.b,255);
        renderer_.fillRect(779-edge,35+edge,1,h,dark.r,dark.g,dark.b,255);
        renderer_.fillRect(30+edge,35+edge,1,h,light.r,light.g,light.b,255);
        renderer_.fillRect(30+edge,485-edge,w,1,light.r,light.g,light.b,255);
    }
    const auto caption=[&](const std::string &text,int x,int y,int width) {
        campaignText(text,{x,y,width,16},12,false,false,{255,255,255},0,false);
    };
    caption(original(11364),40,41,560);
    caption(original(11351),38,417,152);
    caption(original(11350),38,432,152);
    // The white axes cover the ends of the dark plot frame.
    renderer_.fillRect(70,60,690,349,0,0,0,255);
    renderer_.fillRect(40,60,30,2,255,255,255,255);
    renderer_.fillRect(65,61,694,348,255,255,255,255);
    renderer_.fillRect(65,409,695,5,255,255,255,255);
    const auto &samples=history_.samples;
    if(samples.empty())return;
    const float end=samples.back().time;
    constexpr int width=689,height=348;
    // The results graph covers whole half-minute intervals. An advance
    // between ticks first appears at the following recorded sample.
    const int intervals=std::max(1,int(std::ceil(end/30)));
    // The original stores a single-precision interval width and carries
    // its fractional part between columns. Exact integer division puts
    // some boundaries a pixel late when the stored width rounds down.
    constexpr auto columns=[](int count) {
        std::array<int,width+1> x{};
        const float step=float(width)/count;
        const int whole=int(step);
        const float fraction=step-whole;
        float carry=0;
        for(int i=1;i<count;++i) {
            carry+=fraction;
            x[i]=x[i-1]+whole;
            if(carry>=1.f) { ++x[i]; carry-=1.f; }
        }
        x[count]=width;
        return x;
    };
    static_assert(columns(78)[6]==52 && columns(78)[72]==635);
    static_assert(columns(83)[27]==224 && columns(83)[66]==547);
    static_assert(columns(80)[29]==249 && columns(80)[62]==533);
    const auto positions=columns(std::min(intervals,width));
    const auto tickX=[&](int tick) {
        return intervals<=width?positions[tick]:int(int64_t(width)*tick/intervals);
    };
    const auto eventX=[&](float seconds) {
        if(end<=30)return int((width-1)*std::clamp(seconds/std::max(end,0.001f),0.f,1.f));
        const int tick=std::clamp(int(std::ceil(seconds/30)),0,intervals);
        return std::min(width-1,tickX(tick));
    };
    std::array<int,width> splits{};
    const auto sampleAt=[&](float t) -> const swgb::Game::PopulationSample & {
        const auto it=std::upper_bound(samples.begin(),samples.end(),t,
            [](float time,const auto &sample){return time<sample.time;});
        return it==samples.begin()?samples.front():*std::prev(it);
    };
    // Round the civilian share inside each player's allocated band before
    // interpolation. The darker army strip fills the remaining pixels.
    constexpr auto civilianHeight=[](int pixels,int population,int army) {
        if(pixels<=0 || population<=0)return 0;
        const int civilians=population-std::clamp(army,0,population);
        return (pixels*civilians+population/2)/population;
    };
    static_assert(civilianHeight(174,4,1)==131 && civilianHeight(194,5,1)==155);
    static_assert(civilianHeight(139,4,1)==104 && civilianHeight(209,6,1)==174);
    struct Bands { int split,blueCivil,redCivil; bool populated; };
    const auto bandsAt=[&](float t) {
        const auto &sample=sampleAt(t);
        const int total=sample.population[0]+sample.population[1];
        if(!total)return Bands{0,0,height,false};
        const int split=height*sample.population[0]/total;
        return Bands{split,civilianHeight(split,sample.population[0],sample.army[0]),
                     civilianHeight(height-split,sample.population[1],sample.army[1]),true};
    };
    // Windows connects integer band heights between consecutive samples.
    // Keep sub-interval matches readable using their recorded seconds.
    for(int tick=0;tick<intervals;++tick) {
        const int left=tickX(tick),right=tickX(tick+1);
        if(left==right)continue;
        const auto from=bandsAt(30.f*tick),to=bandsAt(30.f*(tick+1));
        // Rounding two complementary shares down can otherwise paint
        // a phantom army pixel. Empty samples have no military share.
        const auto redArmy=[](const Bands &b) {return b.populated && b.split+b.redCivil<height;};
        const bool hasRedArmy=redArmy(from) || redArmy(to);
        for(int x=left;x<right;++x) {
            const auto lerp=[&](int a,int b){return ((right-x)*a+(x-left)*b)/(right-left);};
            const auto band=end<=30?bandsAt(end*x/(width-1)):
                Bands{lerp(from.split,to.split),lerp(from.blueCivil,to.blueCivil),
                      lerp(from.redCivil,to.redCivil),from.populated || to.populated};
            if(!band.populated)continue;
            splits[x]=band.split;
            if(band.split)renderer_.fillRect(70+x,61,1,band.split,125,155,205,255);
            if(band.split<height)renderer_.fillRect(70+x,61+band.split,1,height-band.split,244,78,46,255);
            const int blue=band.split-band.blueCivil;
            const int red=end<=30 || hasRedArmy ? height-band.split-band.redCivil : 0;
            if(blue>0)renderer_.fillRect(70+x,61+band.blueCivil,1,blue,0,0,128,255);
            if(red>0)renderer_.fillRect(70+x,409-red,1,red,173,25,0,255);
        }
    }
    const int firstSplit=splits.front();
    int previous=-1;
    const auto drawLabel=[&](int x,int minutes,const auto &pop) {
        char stamp[24];
        std::snprintf(stamp,sizeof(stamp),"%d:%02d",minutes/60,minutes%60);
        caption(std::to_string(pop[0]+pop[1]),63+x,417,44);
        caption(stamp,63+x,432,44);
    };
    // The original divides the last plotted interval index by twelve
    // before applying the label margins. Never advance by zero on short games.
    constexpr auto labelStride=[](int count) {return std::max(1,(count-1)/12);};
    static_assert(labelStride(12)==1 && labelStride(78)==6 && labelStride(84)==6);
    static_assert(labelStride(85)==7 && labelStride(87)==7);
    const int plotted=std::min(intervals,width);
    const int stride=labelStride(plotted);
    for(int column=stride;column<plotted;column+=stride) {
        const int x=positions[column];
        if(x<146 || x-previous<44 || x>width-14)continue;
        // A compressed column starts at the first sample mapped to it.
        const int tick=int((int64_t(column)*intervals+plotted-1)/plotted);
        drawLabel(x,tick/2,sampleAt(30.f*tick).population);
        previous=x;
    }
    if(previous<0)drawLabel(width-20,int(end)/60,samples.back().population);
    for(int i=0;i<2 && i<int(results_.size());++i) {
        const int center=i?(height+firstSplit)/2:firstSplit/2;
        const int labelY=45+std::clamp(center,18,height-18);
        campaignText(panelCell(results_[i].name,155,false),{71,labelY,155,16},12,false,false,{0,0,0});
        campaignText(panelCell(results_[i].civilization,155,false),{71,labelY+16,155,16},12,false,false,{0,0,0});
        for(int j=0;j<3;++j) {
            const int sec=history_.levels[i][j];
            if(sec<=0 || end<=0)continue;
            const int column=eventX(sec);
            const int top=61+(i?splits[column]:0);
            const int bottom=61+(i?height:splits[column]);
            renderer_.fillRect(70+column,top,1,bottom-top,0,0,0,255);
            image(resultArt_[14+j],67+column,(top+bottom)/2-5);
        }
    }
    for(const auto &event:history_.events) {
        if(end<=0)break;
        const int x=70+eventX(event.time);
        const int y=event.owner==1?105:340;
        renderer_.fillRect(x,event.owner==1?61:y,1,event.owner==1?y-61:409-y,92,28,0,255);
        image(resultArt_[event.destroyed?22:21],x-8,y-8);
    }
    struct LegendEntry { int frame,x,y,title,description; };
    constexpr LegendEntry legend[]={
        {14,50,462,11360,11363},{15,153,462,11361,11363},{16,256,462,11362,11363},
        {21,356,461,11352,11355},{22,459,461,11352,11356},{17,563,460,11353,11357}
    };
    int label=66;
    for(const auto &item:legend) {
        image(resultArt_[item.frame],item.x,item.y);
        caption(original(item.title),label,454,85);
        caption(original(item.description),label,466,85);
        label+=103;
    }
}

void renderAchievements() {
    image(resultArt_[0],0,0);
    campaignText(original(9936),{290,2,260,34},28,true,true);
    if(resultPage_<5)campaignText(original(9938+resultPage_),{108,11,175,22},16,true,true);
    campaignText(resultTime_,{669,16,90,18},12,true,true);
    if(resultPage_==5)renderTimeline();
    else renderResultsTable();
    if(hovered_>=3 && hovered_<9) {
        auto hint=strings_.get(42220+hovered_-3);
        for(size_t pos;(pos=hint.find("<b>"))!=std::string::npos;)hint.erase(pos,3);
        const auto split=hint.find('\n');
        campaignText(hint.substr(0,split),{70,487,435,16},12,true);
        if(split!=std::string::npos)
            campaignText(hint.substr(split+1),{70,505,435,32},12,true,false,{255,255,255},18);
    } else if(hovered_==0 || hovered_==1) {
        campaignText(strings_.get(hovered_==0?42229:42226),{69,495,435,32},12,true);
    } else if(resultColumn_>=0 && resultPage_<5 && resultColumn_<(resultPage_?6:5)) {
        auto hint=strings_.get(42300+10*resultPage_+resultColumn_);
        if(resultPage_==2 && resultColumn_==5)hint+=" / "+strings_.get(42326);
        // The column help shares the tab description origin,
        // with room for three bold lines above the navigation strip.
        campaignText(hint,{70,487,435,51},12,true,false,{255,255,255},18);
    }
    const auto buttons=resultButtons();
    for(int i=0;i<int(buttons.size());++i) {
        const auto &b=buttons[i];
        const auto r=b.rect;
        const bool down=pressed_==i && hovered_==i;
        if(i==2) {
            bevel(r,resultBevel_,down);
        } else image(resultArt_[i<2?(down?4:3):(down || i-3==resultPage_?1:2)],r.x,r.y);
        using Color=std::array<uint8_t,3>;
        const Color ink=!b.enabled?Color{130,130,130}:
                        hovered_==i?Color{192,220,192}:
                        focus_==i?Color{125,155,205}:Color{255,255,255};
        if(i==2) {
            campaignText(b.label,{r.x+1,r.y+2,r.w,16},12,false,true,ink);
        } else if(i<2) {
            campaignText(b.label,{r.x+3+(i==0),r.y+9,r.w-6,32},15,false,true,ink);
        } else {
            auto split=b.label.find('\n');
            if(split==std::string::npos && lineWidth(b.label,12,true)>r.w-16) {
                for(auto pos=b.label.find(' ');pos!=std::string::npos;pos=b.label.find(' ',pos+1)) {
                    if(lineWidth(b.label.substr(0,pos),12,true)>r.w-6)break;
                    split=pos;
                }
            }
            const int x=r.x+3-(i==7);
            if(split!=std::string::npos) {
                campaignText(b.label.substr(0,split),{x,r.y+6,90,17},12,true,true,ink);
                campaignText(b.label.substr(split+1),{x,r.y+24,93,17},12,true,true,ink);
            } else {
                campaignText(b.label,{x,r.y+15,r.w-6,18},12,true,true,ink);
            }
        }
    }
}
