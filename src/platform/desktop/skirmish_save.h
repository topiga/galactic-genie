// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "../../engine/classic_hud_layout.h"
#include "../../engine/game.h"
#include "preferences.h"
#include "match_size.h"
#include "publish_file.h"
#include "campaign_position.h"
#include <zlib.h>
#include <cstring>
#include <chrono>
#include <cmath>
#include <fstream>
#include <functional>
#include <optional>

namespace desktop {
// Rebuild from desktop inputs and the exact clock reads that scheduled AI work.
// This is a private same-engine format. No game assets or pointers are stored.
class SkirmishSave {
    using Word = uint32_t;
    static constexpr Word campaignMagic=0x43474747u,skirmishMagic=0x53474747u;
    static constexpr Word version=1, campaignVersion=2, maxWords=32*1024*1024;
    std::vector<Word> words;
    size_t cursor=0, run=0;
    Word left=0, tick=0;
    bool replay=false, failed=false, suspended=false;
    // Campaign voices are asynchronous. Record start and poll outcomes,
    // never the sound or text. Older journals have no voice events.
    // A resumed save can contain both scaled and original-size HUD clicks.
    // Keep old frame records intact and distinguish the layout per new frame.
    static constexpr Word largeLive=10, largePaused=11;
    // Earlier input records placed tribute in the chat slot at every width.
    static constexpr Word fiveButtonLive=12, fiveButtonPaused=13;
    static constexpr Word voiceCheckpoint=5, voiceStart=6, voiceUnavailable=7, voiceActive=8, voiceDone=9;
    // A speed change may be followed immediately by a save without a live frame.
    static constexpr Word speedChange=14, buildingGarrisonLive=15;
    static constexpr Word oneButtonLive=16, oneButtonGarrisonLive=17;
    int speedIndex_=1;
    static constexpr Word noVoice=0xffffffffu;
    std::optional<Word> previousHost,voiceFrame;
    uint64_t instructionMs=0;
    void advanceInstructions(Word host,float dt) {
        // Host ticks are recorded in each frame. Across process restarts the
        // new host has an unrelated origin, so use only the first UI step.
        instructionMs+=previousHost ? host-*previousHost : Word(std::lround(1000*dt));
        previousHost=host;
    }
    bool voiceEvent(Word yes,Word no,bool active) {
        if(!mission.valid() || failed)return active;
        if(replay) {
            if(cursor==words.size() || (words[cursor]!=yes && words[cursor]!=no))return false;
            return get()==yes;
        }
        // A missing clip can immediately be followed by a playable one in
        // the same trigger. Both decisions must keep their place in the stream.
        put(active?yes:no);
        run=0;
        return active;
    }
    void put(Word v) {
        if(words.size()>=maxWords) {failed=true;return;}
        words.push_back(v);
    }
    Word get() {
        if(cursor>=words.size()) {failed=true;return 0;}
        return words[cursor++];
    }
    static Word bits(float x) { Word v;std::memcpy(&v,&x,4);return v; }
    float number() {
        Word v=get();float x;std::memcpy(&x,&v,4);
        if(!std::isfinite(x) || std::abs(x)>65536) {failed=true;return 0;}
        return x;
    }
    using Input=swgb::InputState;
    static constexpr bool Input::*buttons[]={
        &Input::storeControlGroup,&Input::nextIdleWorker,&Input::nextIdleMilitary,&Input::centerSelection,
        &Input::toggleDebug,&Input::cursorVisible,&Input::pointerPressed,&Input::pointerHeld,
        &Input::selectPressed,&Input::addToSelection,&Input::commandPressed,&Input::healPressed,
        &Input::cycleAttackMode,&Input::pointerTap,&Input::boxSelectActive,&Input::boxSelectCommit,
        &Input::toggleCheatMenu,&Input::menuUp,&Input::menuDown,&Input::menuLeft,&Input::menuRight,
        &Input::menuActivate,&Input::menuBack,&Input::actionTabLeft,&Input::actionTabRight
    };
    // Old journals have zero in the upper seven bits. Keep that encoding
    // at normal speed and record changes per frame, even while paused.
    static_assert(sizeof(buttons)/sizeof(buttons[0])==25);
    static_assert(swgb::CameraScroll::slowest<128);
    static constexpr float Input::*axes[]={
        &Input::scrollX,&Input::scrollY,&Input::dragX,&Input::dragY,&Input::pointerX,&Input::pointerY,
        &Input::boxStartX,&Input::boxStartY,&Input::boxEndX,&Input::boxEndY
    };
    static Word stamp(const swgb::Game &g) {
        Word h=2166136261u;
        auto mix=[&](Word x){h=(h^x)*16777619u;};
        mix(bits(g.matchTime()));mix(g.legacyRandomForTesting());
        mix(g.worldCheckpointForTesting().value_or(0));
        for(int p:{1,2})for(int r=0;r<4;++r)mix(bits(g.resource(p,r)));
        for(auto id:g.activeObjectIdsForTesting()) {
            mix(id);mix(g.objectUnitId(id));mix(g.objectPlayer(id));mix(bits(g.objectHitPoints(id)));
            for(float v:g.objectPosition(id))mix(bits(v));
            mix(bits(g.objectCarriedAmount(id)));mix(g.objectTaskReferencesForTesting(id));
        }
        return h;
    }
public:
    Preferences setup;
    static constexpr Word buildingSelection=18, notificationJump=19, gatherJump=20, previousView=21;
    // Starting another match can reuse a game that ended at a different
    // resolution and zoom. Its initial camera must match a fresh replay.
    static void resetView(swgb::Game &game) {
        game.setZoom(1.f);
        game.resizeHud(matchSizes.front().width);
    }
    // Earlier recordings changed the width without moving the camera.
    // Record the correction separately so old clicks retain their world targets.
    static constexpr Word resizeHud=22;
    static constexpr Word tributeLive=23, tributePaused=24;
    static constexpr Word diplomacyLive=25, diplomacyPaused=26;
    // Earlier journals encoded shortcuts as ordinary clicks on visible
    // commands. Preserve them while ignoring new clicks on hidden cells.
    static constexpr Word pointerGrid=0x100;
    // Distinguish new cell 14 clicks from journals where a lone worker
    // showed a blank cell even with advanced commands enabled.
    static constexpr Word pointerWithWorkerDelete=0x200;
    // A resumed save may contain both continuous and tile-centered camera jumps.
    static constexpr Word indexedCamera=0x400;
    static bool cameraClick(const Input &in) {
        if(!(in.selectPressed || in.pointerTap) || in.commandPressed)return false;
        const swgb::ClassicHudLayout hud(in.screenW,in.screenH);
        return in.pointerY>=hud.top && std::abs(in.pointerX/hud.scale-hud.mapX)<=hud.rx &&
               std::abs((in.pointerY-hud.top)/hud.scale-hud.mapY)<=hud.ry;
    }
    static constexpr Word pointerMask=pointerGrid|pointerWithWorkerDelete;
    static Word gridRelease(const Input &in) {
        if(!in.selectPressed && !in.pointerTap)return 0;
        const int slot=swgb::ClassicHudLayout(in.screenW,in.screenH).slot(in.pointerX,in.pointerY);
        if(slot==14)return pointerWithWorkerDelete;
        return slot>=0 && slot<12?pointerGrid:0;
    }
    void syncHud(swgb::Game &game,int width) {
        if(game.resizeHud(width) && !words.empty() && !failed) {
            put(resizeHud);put(Word(width));run=0;
        }
    }
    bool returnToView(swgb::Game &game) {
        if(!game.goToPreviousView())return false;
        if(!words.empty() && !failed) {put(previousView);run=0;}
        return true;
    }
    bool jumpToGatherPoint(swgb::Game &game) {
        if(!game.jumpToGatherPoint())return false;
        if(!words.empty() && !failed) {put(gatherJump);run=0;}
        return true;
    }
    bool goToNotification(swgb::Game &game) {
        if(!game.goToLastNotification())return false;
        if(!words.empty() && !failed) {put(notificationJump);run=0;}
        return true;
    }
    bool arid=false;
    Word resourceTier=0,startingAge=2,difficulty=2;
    // Keep Custom (0) and default Desert (1) byte compatible. Older readers
    // reject any other map word instead of replaying with the wrong stocks.
    // Tagged Desert words store the resource tier in the low two bits.
    // Age codes 0 and 1 retain Level 1 and Standard as separate choices.
    // Moderate keeps the original block of six age codes by four tiers.
    static constexpr Word aridOptions=0x100, optionsPerDifficulty=6*4;
    CampaignPosition mission;
    int speedIndex() const { return speedIndex_; }
    // Options 45aa6a assigns 1, 1.5 and 2 to the three speed rows.
    float worldSpeed() const { return 1.f+0.5f*speedIndex_; }
    // Record the resolved DAT shortcut, independent of user bindings.
    bool selectBuilding(swgb::Game &game,int hotKeyId) {
        if(!game.selectNextBuilding(hotKeyId))return false;
        if(!words.empty() && !failed) {
            put(buildingSelection);put(Word(hotKeyId));run=0;
        }
        return true;
    }
    void setSpeed(int index) {
        if(index<0 || index>2 || speedIndex_==index)return;
        speedIndex_=index;
        if(!words.empty() && !failed) {
            put(speedChange);put(Word(index));
            run=0;
        }
    }
    double instructionTime() const { return double(instructionMs)/1000.; }
    std::optional<Word> savedInstructionFrame() const { return voiceFrame; }
    float instructionStarted(float duration) {
        // With a playing callback installed, the queue only needs to know
        // whether playback was accepted. Poll results decide when it ends.
        return voiceEvent(voiceStart,voiceUnavailable,duration>0) ? (replay?1.f:duration) : 0.f;
    }
    std::optional<bool> instructionPlaying(bool playing) {
        // Older recordings can poll one update late at an exact second.
        // Leave the deadline pending until that recorded poll arrives.
        if(replay && (cursor>=words.size() || (words[cursor]!=voiceActive && words[cursor]!=voiceDone)))
            return std::nullopt;
        return voiceEvent(voiceActive,voiceDone,playing);
    }
    void startMission(const CampaignPosition &p) {
        *this=SkirmishSave{};
        if(!p.valid()) {failed=true;return;}
        mission=p;
        put(p.episodeII);put(p.campaign);put(p.mission);put(p.difficulty);put(p.checksum);
    }
    void start(const Preferences &p,bool map,Word tier=0,Word age=2,Word level=2) {
        *this=SkirmishSave{};
        if(tier>3 || age==1 || age>6 || level>4 || (!map && (tier || age!=2))
           || ((!map || !p.conquest) && level!=2)){failed=true;return;}
        setup=p;arid=map;resourceTier=tier;startingAge=age;difficulty=level;
        for(int v:{p.humanCiv,p.aiCiv,p.population,int(p.explored),int(p.conquest)})put(v);
        const Word ageCode=age==2?0:age==0?1:age-1;
        const Word levelCode=level==2?0:level<2?level+1:level;
        const Word options=optionsPerDifficulty*levelCode+4*ageCode+tier;
        put(options ? aridOptions+options : Word(map));
    }
    void readObjectives(swgb::Game &game) {
        // The objectives overlay runs outside game frames. Preserve its
        // acknowledgement at this point, before any subsequent alerts.
        if(mission.valid() && game.objectivesChanged() && !failed) {
            put(4);
            run=0;
        }
        game.acknowledgeObjectives();
    }
    void suspend() {
        if(!words.empty() && !suspended)put(0xffffffffu);
        suspended=true;
        run=0;
    }
    void frame(Word host,float dt,const Input &in,bool paused,bool tribute=false) {
        // The live panels still advance if the recording reaches its size limit.
        advanceInstructions(host,dt);
        if(words.empty() || failed)return;
        suspended=false;
        // Save the effective modifier with the click, independent of the current profile.
        // Old saves can contain clicks on the previously blank Clear button
        // and rejected gifts that the updated dialog now caps to the balance.
        const Word camera=!in.legacyMapClick && cameraClick(in)?indexedCamera:0;
        if(in.diplomacyPanel) put(paused?diplomacyPaused:diplomacyLive);
        else if(tribute) put(paused?tributePaused:tributeLive);
        else if(paused) put(camera|fiveButtonPaused);
        else {
            const Word pointer=camera|(in.hudShortcutClick?0:gridRelease(in));
            if(in.selectPressed && in.oneButtonMouse)
                put(pointer|(in.buildingGarrison?oneButtonGarrisonLive:oneButtonLive));
            else put(pointer|(in.commandPressed && in.buildingGarrison?buildingGarrisonLive:fiveButtonLive));
        }
        put(host);put(bits(dt));
        Word flags=0,mask=1;
        for(auto b:buttons){if(in.*b)flags|=mask;mask<<=1;}
        if(!swgb::CameraScroll::valid(in.scrollDelay) || !supportedMatchSize(in.screenW,in.screenH)) {failed=true;return;}
        if(in.scrollDelay!=swgb::CameraScroll::normal)flags|=Word(in.scrollDelay)<<25;
        put(flags);put(in.controlGroup+1);put(in.zoomStep+1);put(in.screenW);put(in.screenH);
        for(auto a:axes)put(bits(in.*a));
        run=0;
    }
    Word clock(Word now) {
        if(failed || words.empty())return now;
        if(replay) {
            if(!left) {
                if(get()!=3 || !(left=get())) {failed=true;return now;}
                tick=get();
            }
            --left;return tick;
        }
        if(run && words[run+1]==now)++words[run];
        else {put(3);run=words.size();put(1);put(now);}
        return now;
    }
    bool write(const std::filesystem::path &path,const swgb::Game &game,
               std::optional<Word> frame=std::nullopt,
               const std::function<bool()> &confirmReplace={}) const {
        if(failed || words.empty() || !setup.valid() || game.matchResult()>=0)return false;
        // Keep the slot stable from preview through publication. A second
        // window must not block its event loop while a prompt is open.
        PreferencesLock lock(path,PreferencesLock::Mode::Try);
        if(!lock.acquired())return false;
        std::error_code ec;
        const auto status=std::filesystem::symlink_status(path,ec);
        if(status.type()!=std::filesystem::file_type::not_found) {
            if(ec || !std::filesystem::is_regular_file(status))return false;
            if(confirmReplace && !confirmReplace())return false;
        }
        // Append only to the file. A save without an intervening load does
        // not reset the clock or change the live recording.
        const Word tail[]={voiceCheckpoint,frame.value_or(noVoice)};
        const Word extra=mission.valid()?2:0;
        if(words.size()+extra>maxWords)return false;
        Word header[]={mission.valid()?campaignMagic:skirmishMagic,mission.valid()?campaignVersion:version,
                       Word(words.size())+extra,stamp(game),0};
        auto raw=reinterpret_cast<const Bytef*>(words.data());
        header[4]=crc32(crc32(0,reinterpret_cast<const Bytef*>(header),16),raw,words.size()*4);
        if(extra)header[4]=crc32(header[4],reinterpret_cast<const Bytef*>(tail),sizeof(tail));
        return publishFile(path,{{header,sizeof(header)},{raw,words.size()*sizeof(Word)},
                                 {tail,extra*sizeof(Word)}},ec);
    }
private:
    bool readSlot(std::ifstream &f,bool campaign,Word (&header)[5]) {
        if(!f.is_open())return false;
        // A preview leaves the stream at EOF. Rewind the same file and
        // validate its own length, even if its pathname was replaced.
        f.clear();
        f.seekg(0,std::ios::end);
        const auto size=f.tellg();
        f.seekg(0);
        if(!f.read(reinterpret_cast<char*>(header),sizeof(header)) || header[0]!=(campaign?campaignMagic:skirmishMagic) ||
           (header[1]!=version && !(campaign && header[1]==campaignVersion)) ||
           header[2]<(campaign?5u:6u) || header[2]>maxWords)return false;
        if(size!=std::streamoff(sizeof(header)+size_t(header[2])*4))return false;
        words.resize(header[2]);
        auto raw=reinterpret_cast<Bytef*>(words.data());
        if(!f.read(reinterpret_cast<char*>(raw),words.size()*4) || f.peek()!=EOF ||
           header[4]!=crc32(crc32(0,reinterpret_cast<const Bytef*>(header),16),raw,words.size()*4))return false;
        return true;
    }
    CampaignPosition savedPosition() const {
        if(words[0]>1)return {};
        return {bool(words[0]),int(words[1]),int(words[2]),int(words[3]),words[4]};
    }
public:
    static std::ifstream openSlot(const std::filesystem::path &path) {
        std::error_code ec;
        if(!std::filesystem::is_regular_file(std::filesystem::symlink_status(path,ec)))return {};
        return std::ifstream(path,std::ios::binary);
    }
    // Named files may contain either mode. Inspect the same open stream
    // that readSlot will rewind and validate before replay.
    static std::optional<bool> campaignSlot(std::ifstream &file) {
        Word magic=0;
        if(!file.read(reinterpret_cast<char*>(&magic),sizeof(magic)))return {};
        if(magic==campaignMagic)return true;
        if(magic==skirmishMagic)return false;
        return {};
    }
    static bool removeSlot(const std::filesystem::path &path,const std::function<bool()> &confirm) {
        if(path.empty() || !confirm)return false;
        PreferencesLock lock(path,PreferencesLock::Mode::Try);
        if(!lock.acquired())return false;
        auto file=openSlot(path);
        if(!campaignSlot(file).has_value())return false;
        file.close();
        if(!confirm())return true;
        std::error_code ec;
        return std::filesystem::is_regular_file(std::filesystem::symlink_status(path,ec)) &&
               std::filesystem::remove(path,ec);
    }
    static CampaignPosition previewMission(std::ifstream &file) {
        SkirmishSave slot;
        Word header[5];
        return slot.readSlot(file,true,header) ? slot.savedPosition() : CampaignPosition{};
    }
    static CampaignPosition previewMission(const std::filesystem::path &path) {
        auto file=openSlot(path);
        return previewMission(file);
    }
    bool load(const std::filesystem::path &path,swgb::Game &game,std::string &error,
              const std::function<bool(int)> &progress={},
              const std::function<bool(const CampaignPosition &)> &initMission={}) {
        return load(openSlot(path),game,error,progress,initMission);
    }
    bool load(std::ifstream file,swgb::Game &game,std::string &error,
              const std::function<bool(int)> &progress={},
              const std::function<bool(const CampaignPosition &)> &initMission={}) {
        Word header[5];
        if(!readSlot(file,bool(initMission),header))return false;
        file.close();
        cursor=0;left=0;run=0;failed=false;
        mission={};speedIndex_=1;previousHost.reset();voiceFrame.reset();instructionMs=0;
        resetView(game);
        bool ok=false;
        if(initMission) {
            mission=savedPosition();
            cursor=5;
            if(!mission.valid())return false;
            replay=true;
            ok=initMission(mission);
        } else {
            setup.humanCiv=get();setup.aiCiv=get();setup.population=get();
            if(words[3]>1 || words[4]>1)return false;
            setup.explored=get();setup.conquest=get();
            const Word map=get();
            if(map>1 && (map<=aridOptions || map>=aridOptions+5*optionsPerDifficulty))return false;
            arid=map!=0;
            const Word options=map>1?map-aridOptions:0;
            resourceTier=options%4;
            const Word levelCode=options/optionsPerDifficulty;
            if(levelCode && !setup.conquest)return false;
            difficulty=levelCode==0?2:levelCode<=2?levelCode-1:levelCode;
            const Word ageCode=(options%optionsPerDifficulty)/4;
            startingAge=ageCode==0?2:ageCode==1?0:ageCode+1;
            if(!setup.valid())return false;
            replay=true;
            ok=arid?game.initAridSkirmish(1,&error,setup.explored,setup.population,setup.conquest,setup.humanCiv,setup.aiCiv,std::nullopt,resourceTier,startingAge,difficulty)
                :game.initSkirmish(0x5A17,&error,setup.explored,setup.humanCiv,setup.aiCiv,setup.population,setup.conquest);
        }
        using Clock=std::chrono::steady_clock;
        Clock::time_point nextPoll{};
        unsigned untilPoll=0;
        while(ok && !failed && cursor<words.size()) {
            if(progress) {
                // A fixed batch can take nearly a second in a crowded mission.
                // Keep UI polling independent of the recorded simulation clock.
                const auto now=Clock::now();
                if(!untilPoll || now>=nextPoll) {
                    if(!progress(int(100*cursor/words.size()))) {
                        failed=true;
                        break;
                    }
                    nextPoll=now+std::chrono::milliseconds(50);
                    untilPoll=128;
                }
                --untilPoll;
            }
            Word kind=get();
            if(kind==0xffffffffu){game.suspendLocalSimulation();continue;}
            if(kind==resizeHud) {
                const Word width=get();
                bool supported=false;
                for(const auto &size:matchSizes)if(width==Word(size.width))supported=true;
                if(!supported){failed=true;break;}
                game.resizeHud(int(width));
                continue;
            }
            if(kind==previousView) {
                if(!game.goToPreviousView()) {failed=true;break;}
                continue;
            }
            if(kind==gatherJump) {
                if(!game.jumpToGatherPoint()) {failed=true;break;}
                continue;
            }
            if(kind==notificationJump) {
                if(!game.goToLastNotification()) {failed=true;break;}
                continue;
            }
            if(kind==buildingSelection) {
                const auto id=get();
                if(((id<16300 || id>=16400) && id!=swgb::Game::resourceBuildingCommand) ||
                   !game.selectNextBuilding(int(id))) {failed=true;break;}
                continue;
            }
            if(kind==speedChange) {
                const Word index=get();
                if(index>2) {failed=true;break;}
                speedIndex_=int(index);
                continue;
            }
            if(kind==4 && mission.valid()) {game.acknowledgeObjectives();continue;}
            if(kind==voiceCheckpoint && mission.valid()) {
                const auto frame=get();
                previousHost.reset();
                if(cursor==words.size() && frame!=noVoice)voiceFrame=frame;
                continue;
            }
            const bool indexed=kind&indexedCamera;
            kind&=~indexedCamera;
            const Word pointer=kind&pointerMask;
            kind&=~pointerMask;
            const bool large=kind==largeLive || kind==largePaused;
            const bool oneButton=kind==oneButtonLive || kind==oneButtonGarrisonLive;
            const bool buildingGarrison=kind==buildingGarrisonLive || kind==oneButtonGarrisonLive;
            const bool diplomacy=kind==diplomacyLive || kind==diplomacyPaused;
            const bool tribute=diplomacy || kind==tributeLive || kind==tributePaused;
            const bool fiveButtons=tribute || oneButton || buildingGarrison || kind==fiveButtonLive || kind==fiveButtonPaused;
            if(fiveButtons) kind=(kind==fiveButtonPaused || kind==tributePaused || kind==diplomacyPaused)?2:1;
            else if(large) kind=kind==largePaused?2:1;
            if(kind!=1 && kind!=2){failed=true;break;}
            Word host=get();float dt=number();Word flags=get();
            Input in;
            for(auto b:buttons){in.*b=flags&1;flags>>=1;}
            if(oneButton ? !in.selectPressed : (buildingGarrison && !in.commandPressed)) {failed=true;break;}
            in.diplomacyPanel=diplomacy;
            in.oneButtonMouse=oneButton;
            in.buildingGarrison=buildingGarrison;
            Word group=get(),zoom=get();
            in.screenW=get();in.screenH=get();
            for(auto a:axes)in.*a=number();
            if(flags)in.scrollDelay=int(flags);
            if(failed || !swgb::CameraScroll::valid(in.scrollDelay) || group>10 || zoom>2 || dt<0 || dt>.05f ||
               !supportedMatchSize(in.screenW,in.screenH)){failed=true;break;}
            if(indexed && (!fiveButtons || tribute || !cameraClick(in))) {failed=true;break;}
            in.legacyMapClick=!indexed;
            const Word release=gridRelease(in);
            if(pointer && (!fiveButtons || tribute || kind!=1 || !release ||
                           (pointer!=pointerGrid && pointer!=release))) {failed=true;break;}
            in.legacyWorkerCell=pointer==pointerGrid && release==pointerWithWorkerDelete;
            in.hudShortcutClick=!pointer && (in.selectPressed || in.pointerTap);
            in.controlGroup=int(group)-1;in.zoomStep=int(zoom)-1;
            advanceInstructions(host,dt);
            if(large && !swgb::hasLargeHud(in.screenW)){failed=true;break;}
            game.setLegacyHudReplay(!fiveButtons && !large && swgb::hasLargeHud(in.screenW),!fiveButtons,!tribute);
            if(kind==2)game.updatePaused(dt,in);
            else game.updateLocal(host,dt,in,worldSpeed());
            game.setLegacyHudReplay(false);
            game.takeHudMenuRequest();game.takeHudObjectivesRequest();game.takeHudDiplomacyRequest();game.takeHudTreeRequest();game.takeHudChatRequest();
            if(left)failed=true;
        }
        replay=false;
        return ok && !failed && !left && stamp(game)==header[3];
    }
};
}
