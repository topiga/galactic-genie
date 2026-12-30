// SPDX-License-Identifier: GPL-3.0-or-later
// Included from classic_hud.h. Rendering and hit testing share logical coordinates.
namespace {
struct TributeLayout {
    static constexpr int resources[]={1,0,3,2};
    static constexpr float width=620, gridX=208, gridY=72, column=98, row=32;
    float scale,x,y,height;
    TributeLayout(int w,int h,int players) {
        height=gridY+row*players+92;
        scale=std::max(.01f,std::min(w/800.f,h/480.f));
        x=(w-width*scale)/2;
        y=(h-height*scale)/2;
    }
};
}

std::string Game::playerCivilizationName(int player) const {
    if(player<1 || size_t(player)>players_.size())return {};
    const int civ=civilizationForPlayer(player);
    const auto &title=assets_.localizedString(10230+civ);
    return title.empty()?factionName(civ):title;
}

std::vector<Game::DiplomacyRow> Game::diplomacyRows() const {
    std::vector<DiplomacyRow> rows;
    for(int id=1; id<=8 && size_t(id)<=players_.size() && uint32_t(id)<=worldPlayerCount_; ++id) {
        const auto &slot=players_[id-1];
        if(!slot.active || resignedPlayers_[id]) continue;
        auto name=playerDisplayName(id);
        if(name.empty()) name=slot.human?commandText(assets_,9646,"Player"):commandText(assets_,9683,"Computer");
        const auto theirs=size_t(localPlayer_)<slot.diplomacy.size()?slot.diplomacy[localPlayer_]:UINT32_MAX;
        rows.push_back({name,playerCivilizationName(id),aiTechLevel(id),
                        assets_.palette()[uint8_t(playerColorBase(id)+3)],id==localPlayer_,
                        slot.alliedVictory,theirs,localStanceToward(id),id});
    }
    return rows;
}

bool Game::tributeRecipient(int player) const {
    return player>=1 && player<=8 && player!=localPlayer_ &&
           uint32_t(player)<=worldPlayerCount_ && players_[size_t(player-1)].active &&
           !resignedPlayers_[player];
}

void Game::handleTributeInput(InputState &in,bool allowOrders) {
    // All gestures belong to the dialog until confirmation or cancellation.
    const auto event=in;
    in={};
    in.screenW=event.screenW;in.screenH=event.screenH;
    in.cursorVisible=event.cursorVisible;
    in.pointerX=event.pointerX;in.pointerY=event.pointerY;
    if (event.menuBack) { tribute_={};return; }
    if (!event.selectPressed && !event.pointerTap && !event.commandPressed && !event.menuActivate) return;
    const auto &recipients=tribute_.recipients;
    const TributeLayout layout(in.screenW,in.screenH,int(recipients.size()));
    const float x=(in.pointerX-layout.x)/layout.scale,y=(in.pointerY-layout.y)/layout.scale;
    int footer=-1;
    int recipient=0,type=-1;
    bool subtract=event.commandPressed;
    if (event.diplomacyPanel) {
        const DiplomacyLayout panel(in.screenW,in.screenH);
        const float px=in.pointerX-panel.x,py=in.pointerY-panel.y;
        if (py>=panel.footerY && py<panel.footerY+30)
            for(int i=0;i<3;++i)
                if (px>=panel.footerX(i) && px<panel.footerX(i)+217) footer=i;
        // The local player has a balance row. Keep actual slot IDs across
        // gaps in scenarios and when another player resigns during editing.
        if (py>=panel.rowY(0) && py<panel.rowY(8)) {
            const size_t row=size_t((py-panel.rowY(0))/30);
            const auto rows=diplomacyRows();
            if (row<rows.size() && !rows[row].self) {
                recipient=rows[row].playerId;
                for(int i=0;i<4;++i)
                    if(px>=panel.columns[i] && px<panel.columns[i]+40) type=panel.resources[i];
            }
        }
    } else {
        if (y>=layout.height-42 && y<layout.height-12) {
            if (x>=320 && x<456) footer=0;
            if (x>=16 && x<296 && !legacyTributeInput_) footer=1;
            if (x>=468 && x<604) footer=2;
        }
        if (x>=layout.gridX && x<layout.gridX+4*layout.column &&
            y>=layout.gridY && y<layout.gridY+layout.row*recipients.size()) {
            recipient=recipients[int((y-layout.gridY)/layout.row)];
            const int column=int((x-layout.gridX)/layout.column);
            type=layout.resources[column];
            subtract|=x-layout.gridX-layout.column*column<25;
        }
    }
    if (event.commandPressed || (event.menuActivate && !legacyTributeInput_)) footer=-1;
    if (footer==1) {
        tribute_.amounts={};
        playInterfaceFeedback(kInterfaceButtonSound);
        return;
    }
    if (footer==2) { tribute_={};return; }
    if (!allowOrders) return;
    if (!event.menuActivate && footer!=0) {
        if (type<0 || std::find(recipients.begin(),recipients.end(),recipient)==recipients.end()) return;
        auto &amount=tribute_.amounts[recipient][type];
        if (subtract) {
            amount=std::max(0.f,amount-100);
            return;
        }
        float reserved=0;
        for (const auto &gifts:tribute_.amounts) reserved+=gifts[type];
        const float rate=playerAttribute(localPlayer_,46),bank=resource(localPlayer_,type);
        // Keep fractional gifts through dispatch. Only the displayed amount
        // is truncated. Older input journals rejected incomplete increments.
        const float remaining=bank-(reserved+reserved*rate);
        const float increment=legacyTributeInput_
            ? ((reserved+100)+(reserved+100)*rate<=bank ? 100.f : 0.f)
            : std::min(100.f,remaining/(1+rate));
        if (increment>0) amount+=increment;
        else playInterfaceFeedback(kInterfaceCannotDoSound);
        return;
    }
    // A spaceport or recipient can disappear and resources can change while
    // choosing amounts. Validate the entire selection before queueing anything.
    if (!hasTributeSpaceport(localPlayer_)) {
        tribute_={};
        showCannotDo(9863,"Tribute requires a Spaceport");
        return;
    }
    for (int type:layout.resources) {
        float total=0;
        for (int id=1;id<=8;++id) {
            const float amount=tribute_.amounts[id][type];
            if (amount && !tributeRecipient(id)) { tribute_={};playInterfaceFeedback(kInterfaceCannotDoSound);return; }
            total+=amount;
        }
        // A capped gift can round up when multiplying the fee back in.
        const float bank=resource(localPlayer_,type);
        const float limit=legacyTributeInput_ ? bank : std::nextafter(bank,INFINITY);
        if (total && total+total*playerAttribute(localPlayer_,46)>limit) {
            playInterfaceFeedback(kInterfaceCannotDoSound);
            return;
        }
    }
    for (int id:recipients) for (int type:layout.resources)
        if (const float amount=tribute_.amounts[id][type]) queueTribute(localPlayer_,id,type,amount);
    tribute_={};
    playInterfaceFeedback(kInterfaceButtonSound);
}

void Game::renderTribute(Renderer &r,int width,int height) {
    const auto &recipients=tribute_.recipients;
    const TributeLayout layout(width,height,int(recipients.size()));
    const float scale=layout.scale/zoom_;
    const float left=layout.x/zoom_,top=layout.y/zoom_;
    const float mx=(cursorX_-layout.x)/layout.scale,my=(cursorY_-layout.y)/layout.scale;
    const auto rect=[&](float x,float y,float w,float h,int red,int green,int blue) {
        r.fillRect(left+x*scale,top+y*scale,w*scale,h*scale,red,green,blue,255);
    };
    const auto label=[&](const std::string &text,float x,float y,float w,float size,bool centered=true) {
        float pixel=size*scale/9;
        float length=textWidth(r,text,pixel);
        if (length>w*scale) { pixel*=w*scale/length;length=textWidth(r,text,pixel); }
        drawBitmapText(r,{text},left+x*scale+(centered?(w*scale-length)/2:0),top+y*scale,pixel);
    };
    const auto button=[&](float x,float y,float w,const std::string &caption) {
        const bool over=mx>=x && mx<x+w && my>=y && my<y+30;
        rect(x,y,w,30,over?154:96,over?209:138,over?247:166);
        rect(x+1,y+1,w-2,28,over?39:19,over?87:49,over?124:72);
        label(caption,x+3,y+8,w-6,13);
    };
    r.fillRect(0,0,width/zoom_,height/zoom_,0,0,0,112);
    rect(0,0,layout.width,layout.height,162,183,199);
    rect(2,2,layout.width-4,layout.height-4,6,17,29);
    rect(5,5,layout.width-10,32,28,56,79);
    const float rate=playerAttribute(localPlayer_,46);
    auto title=commandText(assets_,9856,"Pay tribute (cost %d%%)");
    const auto token=title.find("%d");
    if (token!=std::string::npos) title.replace(token,2,std::to_string(int(std::lround(100*rate))));
    const auto percent=title.find("%%");
    if (percent!=std::string::npos) title.erase(percent,1);
    label(title,10,12,600,16);
    label(commandText(assets_,9862,"Name"),16,48,180,13,false);
    const char *names[]={"Food","Carbon","Ore","Nova"};
    for (int col=0;col<4;++col) {
        const int type=layout.resources[col];
        const float x=layout.gridX+col*layout.column;
        label(commandText(assets_,4301+type,names[type]),x,48,94,12);
        float total=0;
        for (const auto &gifts:tribute_.amounts) total+=gifts[type];
        label(std::to_string(int(std::round(total+total*rate)))+" / "+
              std::to_string(int(resource(localPlayer_,type))),x,layout.height-81,94,12);
    }
    for (size_t row=0;row<recipients.size();++row) {
        const int id=recipients[row];
        const float y=layout.gridY+row*layout.row;
        const auto color=assets_.palette()[uint8_t(playerColorBase(id)+4)];
        rect(16,y+7,15,15,color.r,color.g,color.b);
        label(std::to_string(id)+"  "+playerDisplayName(id),40,y+8,160,13,false);
        for (int col=0;col<4;++col) {
            const float x=layout.gridX+col*layout.column;
            button(x,y,94,std::to_string(int(tribute_.amounts[id][layout.resources[col]])));
            label("-",x+2,y+7,21,14);
            label("+",x+71,y+7,21,14);
        }
    }
    button(16,layout.height-42,280,commandText(assets_,9859,"Clear Tributes"));
    button(320,layout.height-42,136,commandText(assets_,9858,"OK"));
    button(468,layout.height-42,136,commandText(assets_,4002,"Cancel"));
}
