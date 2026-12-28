// SPDX-License-Identifier: GPL-3.0-or-later
// Included inside Menu. Each page keeps all four levels visible and advances
// horizontally when a production building has more cards than fit the window.
struct TreePage { size_t branch,first; };
swgb::Game::TreeView tree_;
std::vector<TreePage> treePages_;
size_t treePage_=0;
SDL_Point treePointer_{-1,-1};
swgb::Assets *treeAssets_=nullptr;
int treeColumns() const { return std::max(1,(width()-330)/94); }

void turnTreePage(int step) {
    if(treePages_.empty()) return;
    treePage_=(int(treePage_)+step+int(treePages_.size()))%int(treePages_.size());
    pressed_=hovered_=-1;
    treePointer_={-1,-1};
}

void renderTree() {
    drawDialogPanel({0,0,width(),height()});
    const auto page=treePages_[treePage_];
    const auto &branch=tree_.branches[page.branch];
    const auto &building=branch.building;
    const auto picture=[&](const swgb::Game::TreeCard &card,int x,int y) {
        if(card.icon<0) return;
        const auto *sheet=treeAssets_->interfaceSheet(card.sheet);
        if(!sheet || size_t(card.icon)>=sheet->frames.size()) return;
        const auto &f=sheet->frames[card.icon];
        if(f.tex) renderer_.draw(f.tex,{float(x),float(y),36,36,f.u,f.v,f.u+f.w,f.v+f.h});
    };
    const int band=(height()-48)/4;
    const auto *detail=&building;
    for(int age=0;age<4;++age) {
        const int y=6+band*age;
        renderer_.fillRect(222,y,width()-230,band-3,0,9,23,200);
        renderer_.fillRect(222,y,94,band-3,8,45,65,255);
        campaignText(original(20110+age),{222,y+band/2-39,94,42},30,true,true);
        campaignText(original(20114),{222,y+band/2+9,94,35},12,true,true);
        const auto &cards=branch.levels[age];
        for(const auto &card:cards) {
            if(card.column<page.first || card.column>=page.first+treeColumns()) continue;
            const int x=325+int(card.column-page.first)*94,top=y+(band-100)/2;
            if(card.linkedAbove)
                renderer_.fillRect(x+43,top-band+96,2,band-96,225,237,251,255);
            SDL_Rect box{x,top,89,96};
            const bool over=SDL_PointInRect(&treePointer_,&box);
            if(over) detail=&card;
            renderer_.fillRect(x,top,89,96,over?255:105,over?216:148,over?105:188,255);
            renderer_.fillRect(x+1,top+1,87,94,card.completed?32:0,card.research?72:22,card.research?38:98,255);
            picture(card,x+26,top+4);
            if(card.disabled) campaignText("X",{x+23,top,43,41},32,true,true,{255,45,35});
            campaignText(card.name,{x+3,top+44,83,49},11,true,true);
        }
    }
    bevel({9,7,205,height()-56},pauseBevel_,false);
    campaignText(original(20125),{16,23,191,25},13,true,true);
    campaignText(tree_.civilization,{16,48,191,52},18,true,true,{119,233,139});
    picture(building,94,105);
    campaignText(building.name,{16,152,191,66},16,true,true);
    renderer_.fillRect(24,222,174,1,77,152,179,255);
    campaignText(original(detail==&building?20122:detail->research?20120:20121),
                 {16,240,191,36},12,true,true,{129,204,238});
    campaignText(detail->name,{16,278,191,70},14,true,true);
    campaignText(detail->cost,{16,352,191,66},12,true,true);
    if(detail->disabled)
        campaignText(original(20119),{16,421,191,40},12,true,true,{255,99,81});
    campaignText(std::to_string(treePage_+1)+" / "+std::to_string(treePages_.size()),
                 {16,height()-36,191,24},14,true,true);
}
