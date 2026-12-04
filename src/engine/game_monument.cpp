// SPDX-License-Identifier: GPL-3.0-or-later
#include "game.h"

namespace swgb {

void Game::showMonumentNotice(int id,int owner,int days) {
    std::string text=assets_.localizedString(id);
    const auto number=text.find("%d");
    if (number!=std::string::npos) text.replace(number,2,std::to_string(days));
    else if (id==3105) {
        // The French string contains "% jours". The original CRT prints "jours".
        const auto malformed=text.find("% jours");
        if (malformed!=std::string::npos) text.erase(malformed,2);
    }
    const auto name=text.find("%s");
    if (name!=std::string::npos) text.replace(name,2,players_[size_t(owner-1)].name);
    const int sound=id==3019 || id==3058 ? 50308 : id==3023 || id==3024 ? 50310 :
                    id==3105 ? 50311 : 50309;
    playInterfaceFeedback(sound);
    queueInstruction(text,5.f,{});
}

void Game::updateMonument(Object &building,float dt) {
    auto &action=*building.monument;
    const int owner=building.player;
    if (owner<=0) return;
    if (action.stage==MonumentAction::Stage::Foundation) {
        if (building.awaitingConstructionWork() && !action.receivedConstructionWork) return;
        action.stage=MonumentAction::Stage::Construction;
        showMonumentNotice(owner==localPlayer_ ? 3058 : 3019,owner);
        return;
    }
    const bool localWins=sharesVictory(owner,localPlayer_);
    if (action.stage==MonumentAction::Stage::Construction) {
        if (building.underConstruction) return;
        action.stage=MonumentAction::Stage::Countdown;
        showMonumentNotice(owner==localPlayer_ ? 3020 : localWins ? 3021 : 3022,
                           owner,int(action.remaining)/10);
        return;
    }
    // 574d20 updates this building's action during its owner's object visit.
    action.remaining=std::max(0.f,float(double(action.remaining)-2.0*dt));
    if (action.remaining==0.f) {
        finishMatch(localWins ? 1 : 0);
        return;
    }
    if (int(action.remaining)<1000 && !action.warned100) {
        action.warned100=true;
        if (!localWins) showMonumentNotice(3105,owner,100);
    }
    if (int(action.remaining)<500 && !action.warned50) {
        action.warned50=true;
        if (!localWins) showMonumentNotice(3105,owner,50);
    }
    const float extra=resource(owner,196);
    if (extra>0.f && !action.extended) {
        action.remaining+=extra;
        action.extended=true;
        if (action.remaining>1000.f) action.warned100=false;
        if (action.remaining>500.f) action.warned50=false;
    }
}
} // namespace swgb
