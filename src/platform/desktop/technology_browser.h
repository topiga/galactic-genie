// SPDX-License-Identifier: GPL-3.0-or-later
// Included inside Menu. Each page keeps all four levels visible and advances
// horizontally when a production building has more cards than fit the window.
struct TreePage { size_t branch,first; };
std::vector<swgb::Game::TreeView> treeViews_;
size_t treeChoice_=0;
bool treeList_=false,setupTree_=false;
std::vector<TreePage> treePages_;
size_t treePage_=0;
SDL_Point treePointer_{-1,-1};
swgb::Assets *treeAssets_=nullptr;
std::array<swgb::Texture*,2> treeArrows_{};
swgb::Texture *treeMark_=nullptr;
swgb::Rgba treeSelection_{},treeHighlight_{},treeShade_{};
int treeMode() const { return height()==1024?1:height()==768?0:2; }
int treePanelWidth() const { return treeMode()==1?452:treeMode()==0?352:340; }
int treeLeft() const { return treePanelWidth()+172; }
int treeColumns() const { return std::max(1,(width()-treeLeft())/67); }

SDL_Rect treeSelector() const {
    return {55,height()<600?73:80,treePanelWidth()-110,25};
}
std::string treeLabel(size_t i) const {
    return treeViews_[i].civilization+(!setupTree_ && i==0?strings_.get(20126):"");
}
void closeTreeList() {
    treeList_=false;
    hovered_=pressed_=-1;
    focus_=0;
}
void selectTree(size_t choice) {
    const int producer=treePages_.empty()?87:
        treeViews_[treeChoice_].branches[treePages_[treePage_].branch].building.id;
    treeChoice_=choice;
    treePointer_={-1,-1};
    treePages_.clear();
    treePage_=0;
    const auto &branches=treeViews_[choice].branches;
    for(size_t i=0;i<branches.size();++i) {
        const auto &branch=branches[i];
        size_t count=0;
        for(const auto &row:branch.levels) for(const auto &card:row) count=std::max(count,card.column+1);
        if(branch.building.id==producer && count) treePage_=treePages_.size();
        for(size_t first=0;first<count;first+=treeColumns()) treePages_.push_back({i,first});
    }
    closeTreeList();
}
void turnTreePage(int step) {
    if(treePages_.empty()) return;
    treePage_=(int(treePage_)+step+int(treePages_.size()))%int(treePages_.size());
    pressed_=hovered_=-1;
    treePointer_={-1,-1};
}

// The language table supplies abbreviated, two-line card captions separately
// from the full names used in the detail pane. A leading newline is meaningful.
const std::string &treeCaption(const swgb::Game::TreeCard &card,int civ) const {
    const auto &data=treeAssets_->dat();
    int id=0;
    if(card.research) {
        if(size_t(card.id)<data.techs.size()) {
            const int name=data.techs[card.id].languageDllName;
            if(name>=7000 && name<8000)id=name+10000;
        }
    } else if(size_t(civ)<data.civs.size() && size_t(card.id)<data.civs[civ].units.size()) {
        const int name=data.civs[civ].units[card.id].languageDllName;
        if(name>=5000 && name<6000)id=name+9000;
    }
    if(!id)return card.name;
    const auto &caption=strings_.get(id);
    return caption.empty()?card.name:caption;
}

template<typename Emit>
void treeCaptionLines(const std::string &caption,Emit emit) {
    // Keep an explicit second row even when the first row is too wide
    // in the installed language. Full names remain visible on hover.
    const auto row=[&](const std::string &line) {
        const int pixels=lineWidth(line,9,false)>61?8:9;
        emit(panelCell(line,61,false,"",pixels),pixels);
    };
    if(caption.find('\n')!=std::string::npos) {
        std::istringstream input(caption);
        std::string line;
        for(int i=0;i<2 && std::getline(input,line);++i)row(line);
    } else wrapText(caption,61,9,false,row);
}

void renderTree() {
    const auto page=treePages_[treePage_];
    const auto &branch=treeViews_[treeChoice_].branches[page.branch];
    const auto &building=branch.building;
    const int mode=treeMode(),panel=treePanelWidth();
    const float sy=height()<600?height()/600.f:1.f;
    const auto y=[&](int v){return int(v*sy+.5f);};
    const auto art=[&](int id,int index,int x,int top,int w,int h) {
        const auto *sheet=treeAssets_->interfaceSheet(id);
        if(!sheet || size_t(index)>=sheet->frames.size()) return;
        const auto &f=sheet->frames[index];
        if(f.tex) renderer_.draw(f.tex,{float(x),float(top),float(w),float(h),f.u,f.v,f.u+f.w,f.v+f.h});
    };
    // Each stock size supplies a left pane, a tiling background and five
    // level strips (one per active level plus the unlit strip).
    renderer_.fillRect(0,0,width(),height(),0,0,0,255);
    // Background seams are anchored to the viewport under the level strip.
    for(int x=(panel+152)/152*152;x<width();x+=152) art(50341,mode,x,0,152,height());
    art(50342,mode,0,0,panel,height());
    art(50342,3+5*mode+((setupTree_ || treeChoice_)?4:std::clamp(treeViews_[treeChoice_].level-1,0,3)),panel,0,152,height());
    // The card overlay is shared across the eight technology sheets.
    const auto unavailable=[&](int x,int top,int size) {
        art(53261,146,x,top,size,size);
    };
    const int band=height()/4;
    const swgb::Game::TreeCard *detail=nullptr;
    const auto tile=[&](const swgb::Game::TreeCard &card,int x,int top,bool producer) {
        const SDL_Rect box{x,top,64,64};
        const bool over=SDL_PointInRect(&treePointer_,&box);
        if(over) detail=&card;
        // The six swatches on the installed legend use these palette entries.
        const int index=producer?82:card.research?(card.completed?55:185):(card.completed?20:16);
        const auto color=treeAssets_->palette()[index];
        // Raised tile with a recessed 36-pixel icon well.
        const auto edge=[&](int left,int y,int size,swgb::Rgba light,swgb::Rgba dark) {
            renderer_.fillRect(left,y,size,size,dark.r,dark.g,dark.b,255);
            renderer_.fillRect(left,y,size-1,size-1,light.r,light.g,light.b,255);
        };
        edge(x,top,64,over?swgb::Rgba{255,216,105,255}:treeHighlight_,treeShade_);
        renderer_.fillRect(x+1,top+1,62,62,color.r,color.g,color.b,255);
        edge(x+13,top+2,38,treeShade_,treeHighlight_);
        renderer_.fillRect(x+14,top+3,36,36,color.r,color.g,color.b,255);
        art(card.sheet,card.icon,x+14,top+3,36,36);
        if(card.disabled) unavailable(x+14,top+3,36);
        int lineY=top+39;
        const auto &caption=treeCaption(card,treeViews_[treeChoice_].civilizationId);
        treeCaptionLines(caption,[&](const std::string &line,int pixels){
            if(lineY>top+51) return;
            campaignText(line,{x+2,lineY,61,12},pixels,false);
            lineY+=11;
        });
    };
    const int producerX=std::min(width()-64,treeLeft()+5*67/2);
    const int producerY=height()<600?2:6;
    const auto rowY=[&](int age) {return age?age*(band+1)+6:std::max(68,band-72);};
    // A branch connects to the first card in each column, even when it
    // starts in a later age. A new group reusing the column stays separate.
    // Preview a clipped column at the right edge, but advance by full cards.
    const size_t columns=std::max(1,(width()-treeLeft()+66)/67);
    const int mid=(producerY+64+rowY(0))/2;
    const int root=producerX+32;
    int first=root,last=root;
    const auto vertical=[&](int x,int start,int end) {
        if(end>start)renderer_.fillRect(x,start,2,end-start,255,255,255,255);
    };
    for(size_t col=0;col<columns;++col) {
        for(int age=0;age<4;++age) {
            const auto &cards=branch.levels[age];
            if(std::none_of(cards.begin(),cards.end(),[&](const auto &card) {
                return card.column==page.first+col;
            }))continue;
            const int x=treeLeft()+int(col)*67+32;
            first=std::min(first,x);
            last=std::max(last,x);
            vertical(x,mid,rowY(age));
            break;
        }
    }
    vertical(root,producerY+65,mid);
    if(rowY(0)>producerY+64)
        renderer_.fillRect(first,mid,last-first+2,2,255,255,255,255);
    for(int age=0;age<4;++age) {
        // Follow the one-pixel seams between level strips. The ordinal
        // uses the left center pixel when its text width is even.
        const int baseline=(age+1)*band+age;
        campaignText(original(20110+age),{panel-1,baseline-42,153,17},12,true,true);
        campaignText(original(20114),{panel,baseline-25,152,21},12,true,true);
        for(const auto &card:branch.levels[age]) {
            if(card.column<page.first || card.column>=page.first+columns) continue;
            const int x=treeLeft()+int(card.column-page.first)*67,top=rowY(age);
            if(age && card.linkedAbove)vertical(x+32,rowY(age-1)+65,top);
            tile(card,x,top,false);
        }
    }
    tile(building,producerX,producerY,true);
    const int legendY=y(mode==1?850:mode==0?588:466);
    const int legendX=mode==1?170:mode==0?159:140;
    const int markX=mode==1?123:mode==0?111:100;
    const int markY=y(mode==1?925:mode==0?663:522);
    campaignText(original(20125),{60,y(60),panel-85,24},12,false);
    const auto selector=treeSelector();
    const auto frame=[&](int x,int w) {
        const auto border=confirmationBevel_[0];
        renderer_.fillRect(x,selector.y,w,selector.h,border.r,border.g,border.b,255);
        renderer_.fillRect(x+1,selector.y+1,w-2,selector.h-2,0,0,0,255);
    };
    frame(selector.x,selector.w-19);
    renderer_.fillRect(selector.x+2,selector.y+2,selector.w-23,selector.h-4,
                       treeSelection_.r,treeSelection_.g,treeSelection_.b,255);
    const int arrowX=selector.x+selector.w-18;
    frame(arrowX,18);
    if(treeViews_.size()>1)
        renderer_.draw(sliderSprites_[1],{float(arrowX+4),float(selector.y+7),11,10,14,14,25,24});
    const auto faction=treeLabel(treeChoice_);
#ifdef __APPLE__
    pauseButtonText_.drawColored(faction,62,y(83),0,0,0,12,false,1,false,-1,true);
#else
    text(faction,61,y(82));
#endif
    const int bodyTop=y(115),bodyHeight=legendY-y(70)-bodyTop;
    if(detail) {
        campaignText(original(detail==&building?20122:detail->research?20120:20121),
                     {36,bodyTop,panel-72,36},12,true,false,{145,210,243});
        campaignText(detail->name,{36,bodyTop+38,panel-72,70},16,true);
        campaignText(detail->cost,{36,bodyTop+115,panel-72,60},12,true);
        if(detail->disabled)
            campaignText(original(20119),{36,bodyTop+183,panel-72,44},12,true,false,{255,105,90});
    } else {
        auto bonus=strings_.get(20149+treeViews_[treeChoice_].civilizationId);
        for(size_t pos=0;(pos=bonus.find("<b>",pos))!=std::string::npos;) bonus.erase(pos,3);
        int pixels=12,advance=18;
        std::vector<std::string> lines;
        for(;pixels>=9;--pixels) {
            lines.clear();
            wrapText(bonus,panel-80,pixels,false,[&](const auto &line){lines.push_back(line);});
            advance=std::min(18,bodyHeight/std::max(1,int(lines.size())));
            if(advance>=pixels+3 || pixels==9) break;
        }
        int lineY=bodyTop;
        for(const auto &line:lines) {
            if(lineY+pixels>bodyTop+bodyHeight) break;
            campaignText(line,{35,lineY,panel-80,pixels+2},pixels,false);
            lineY+=std::max(pixels+2,advance);
        }
    }
    campaignText(original(20124),{legendX-112,legendY-36,104,35},12,false,true,{255,255,255},18);
    campaignText(singleLineOriginal(20128),{legendX-33,legendY-18,95,18},12,false,true);
    for(int i=0;i<3;++i)
        campaignText(original(i==0?20121:i==1?20122:20120),
                     {legendX+32,legendY+y(22*i)+4,panel-legendX-42,18},12,false);
    if(treeMark_) image(treeMark_,markX+5,markY+11);
    else unavailable(markX+5,markY+10,25);
    campaignText(original(20119),{markX+42,markY+17,panel-markX-60,26},12,false);
}
