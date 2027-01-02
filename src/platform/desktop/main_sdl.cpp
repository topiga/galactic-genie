// SPDX-License-Identifier: GPL-3.0-or-later
#include "../../engine/game.h"
#include "../../render/soft_renderer.h"
#include "../../core/audio.h"
#include "menu.h"
#include "skirmish_save.h"
#include "save_catalog.h"
#include <cstdlib>
#include <SDL.h>
#include <vorbis/vorbisfile.h>
#include <thread>
#include <utility>
#include <algorithm>
#include <array>
#include <atomic>
#include <cmath>
#if defined(__aarch64__) && defined(__ARM_NEON)
#include <arm_neon.h>
#endif
#include <cstdio>
#include <map>
#include <memory>
#include <optional>
#include <stdexcept>
#include <string>

namespace {
#ifdef __APPLE__
class DesktopRenderer : public swgb::SoftRenderer {
    desktop::NativeText text_{*this};
    desktop::NativeText hudText_{*this,true,desktop::NativeText::Baseline::Device};
    desktop::NativeText instructionText_{*this,true,desktop::NativeText::Baseline::Typographic,
                                         desktop::NativeText::Spacing::DrawText};
    int instructionPixels_=12;
    bool instructionBold_=true;
    float textScale_=1;
public:
    explicit DesktopRenderer(const std::string &root) {
        swgb::LanguageStrings strings; std::string error;
        if(!strings.load(root+"/language.dll",&error) || strings.get(102).empty())
            throw std::runtime_error("Missing gameplay font definition: "+error);
        text_.family(strings.get(102));
        hudText_.family(strings.get(102));
        instructionText_.family(strings.get(170));
        instructionPixels_=int(std::lround(std::stoi(strings.get(171))*96./72.));
        instructionBold_=strings.get(172)=="B";
    }
    void beginFrame(int w,int h,float scale,uint8_t r,uint8_t g,uint8_t b) override {
        textScale_=scale;
        SoftRenderer::beginFrame(w,h,scale,r,g,b);
    }
    float measureInterfaceText(const std::string &value,int pixels) override { return text_.width(value,pixels,false); }
    void drawInterfaceText(const std::string &value,float x,float y,int pixels,uint8_t r,uint8_t g,uint8_t b) override {
        text_.drawColored(value,x,y,r,g,b,pixels,false,textScale_);
    }
    static bool hudBold(HudFont font) {
        return font==HudFont::Counter || font==HudFont::Statistics ||
               font==HudFont::StruckCounter || font==HudFont::Heading;
    }
    float measureHudText(const std::string &value,int pixels,HudFont font) override {
        return hudText_.width(value,pixels,hudBold(font),true);
    }
    void drawHudText(const std::string &value,float x,float y,int pixels,HudFont font,
                     uint8_t red,uint8_t green,uint8_t blue) override {
        if(font==HudFont::Statistics || font==HudFont::StruckCounter) {
            hudText_.drawStatistics(value,x,y,red,green,blue,pixels,textScale_,font==HudFont::StruckCounter);
            return;
        }
        hudText_.drawColored(value,x,y,red,green,blue,pixels,hudBold(font),
                             textScale_,font==HudFont::Counter || font==HudFont::HelpBody,
                             -1,true);
    }
    bool drawScenarioInstruction(const std::string &text,float x,float y,uint8_t r,uint8_t g,uint8_t b,bool centered=false) override {
        const auto lines=swgb::scenarioInstructionLines(text,[&](const std::string &line) {
            return instructionText_.width(line,instructionPixels_,instructionBold_);
        });
        const float step=1.f/textScale_;
        const int height=instructionText_.height("Ag",instructionPixels_,instructionBold_);
        int offset=centered ? 0 : 1;
        for(const auto &line:lines) {
            if(offset+height>51) break;
            const float left=centered ? x-step*(1+instructionText_.width(line,instructionPixels_,instructionBold_)/2) : x;
            const auto draw=[&](int dx,int dy,uint8_t red,uint8_t green,uint8_t blue) {
                instructionText_.drawColored(line,left+step*(1+dx),y+step*(offset+dy),
                    red,green,blue,instructionPixels_,instructionBold_,textScale_,false,0,true);
            };
            for(int dx:{-1,1}) for(int dy:{-1,1}) draw(dx,dy,0,0,0);
            draw(0,0,r,g,b);offset+=height;
        }
        return true;
    }
};
#endif
class Audio {
    using SoundReplay=swgb::Game::SoundReplay;
    // Each DAT item has its own playback cursor, even when two civilizations
    // use the same WAV. Only decoded samples are shared by resource ID.
    static int64_t unitSoundKey(int id,int itemIndex) {
        return (int64_t(id)+1)*0x100000000LL+uint32_t(itemIndex);
    }
    // External terrain clips use the world mix but have no DAT item cursor.
    static constexpr int terrainKey=-3;
    static bool worldEffect(int64_t key) {
        // These interface cues match the full-level world mix in Windows
        // meter samples. Button feedback stays on the quieter menu bus.
        return key==terrainKey || key>=unitSoundKey(0,0) || key==50302 ||
               key==50315 || key==50355 || key==50357 || key==50358;
    }
    struct Voice {
        std::shared_ptr<swgb::AudioClip> clip; size_t at = 0;
        std::array<float,2> gain{1,1};
        int64_t soundKey=0;
    };
    static std::array<float,2> soundGains(int pan,int volume) {
        pan=std::clamp(pan,-10000,10000); volume=std::clamp(volume,-10000,0);
        return {std::pow(10.f,(volume-std::max(0,pan))/2000.f),
                std::pow(10.f,(volume+std::min(0,pan))/2000.f)};
    }
    // The original queues up to 255 requests per flush (545250) and
    // previously started buffers can keep playing across flushes. Bound
    // the desktop pool separately from that per-flush request limit.
    static constexpr size_t effectCapacity=4096;
    std::vector<Voice> voices_{2};
    // Story narration and the mission dialogue queue never speak together.
    // Neither should compete with combat effects for a free voice.
    Voice speech_;
    std::map<std::string,float> terrainDurations_;
    SDL_AudioDeviceID device_ = 0;
    // Publish the slider pair in a single update when Options is cancelled.
    std::atomic<unsigned> gains_{(100u<<8)|100u};
    std::atomic<unsigned> nonzero_{0}, musicSamples_{0}, musicLoops_{0};
    static constexpr unsigned loopTestTailFrames=1024;
    std::array<int16_t, 131072> musicRing_{};
    std::atomic<uint64_t> read_{0}, written_{0};
    std::atomic<bool> stopMusic_{false}, muted_{false};
    OggVorbis_File music_{};
    bool musicOpen_ = false;
    std::thread musicThread_;
    static void callback(void *ctx, Uint8 *stream, int bytes) {
        static_cast<Audio *>(ctx)->mix(reinterpret_cast<int16_t *>(stream), bytes / 2);
    }
public:
    static constexpr int menuClick=50331;
    explicit Audio(bool required) {
        // Allocate before opening SDL. The callback never resizes the
        // vector and iterates only admitted slots, not the entire pool.
        voices_.reserve(effectCapacity);
        SDL_AudioSpec spec{};
        spec.freq = 44100; spec.format = AUDIO_S16SYS; spec.channels = 2;
        spec.samples = 1024; spec.callback = callback; spec.userdata = this;
        if (SDL_InitSubSystem(SDL_INIT_AUDIO) == 0)
            device_ = SDL_OpenAudioDevice(nullptr, 0, &spec, nullptr, 0);
        if (!device_) {
            if (required) throw std::runtime_error(SDL_GetError());
            std::fprintf(stderr, "Audio output unavailable: %s\n", SDL_GetError());
            return;
        }
        SDL_PauseAudioDevice(device_, 0);
    }
    ~Audio() {
        if (device_) SDL_CloseAudioDevice(device_);
        stopMusic_ = true;
        if (musicThread_.joinable()) musicThread_.join();
        if (musicOpen_) ov_clear(&music_);
    }
    void setVolumes(int music, int effects) {
        gains_=(unsigned(std::clamp(music,0,100))<<8)|unsigned(std::clamp(effects,0,100));
    }
    void toggleMute() { muted_ = !muted_.load(); }
    bool muted() const { return !device_ || muted_; }
    void startMusic(const std::string &root, bool testLoop) {
        if (!device_) return;
        // Disc installations may have CD audio only. A missing or unreadable
        // optional track must not take down effects, speech or the match.
        const auto unavailable=[&](const std::string &reason) {
            if(musicOpen_) { ov_clear(&music_); musicOpen_=false; }
            if(testLoop)throw std::runtime_error(reason);
            std::fprintf(stderr,"Music disabled: %s\n",reason.c_str());
        };
        std::string path;
        for(const auto *folder:{"MUSIC","Music","music"}) {
            path=desktop::campaignFile(root+"/"+folder,"Track02.ogg");
            if(!path.empty())break;
        }
        if(path.empty())return unavailable("Track02.ogg not found in the game music folder");
        if(ov_fopen(path.c_str(),&music_)!=0)return unavailable("Cannot open soundtrack: "+path);
        musicOpen_ = true;
        const auto *info = ov_info(&music_, -1);
        if (!info || info->channels != 2 || info->rate != 44100)
            return unavailable("Soundtrack must be 44100 Hz stereo Vorbis");
        if (testLoop && ov_pcm_seek(&music_, std::max<ogg_int64_t>(0, ov_pcm_total(&music_, -1) - loopTestTailFrames)) != 0)
            throw std::runtime_error("Music seek test failed");
        musicThread_ = std::thread([this] {
            std::array<int16_t, 2048> pcm{};
            int section = 0, consecutiveErrors = 0;
            while (!stopMusic_) {
                const auto write = written_.load(std::memory_order_relaxed);
                if (write - read_.load(std::memory_order_acquire) + pcm.size() > musicRing_.size()) {
                    SDL_Delay(2); continue;
                }
                const long bytes = ov_read(&music_, reinterpret_cast<char *>(pcm.data()), sizeof(pcm),
                                          SDL_BYTEORDER == SDL_BIG_ENDIAN, 2, 1, &section);
                if (bytes == 0) {
                    if (ov_pcm_seek(&music_, 0) != 0 || ++consecutiveErrors > 4) break;
                    musicLoops_++; continue;
                }
                if (bytes < 0) { if (++consecutiveErrors > 4) break; continue; }
                consecutiveErrors = 0;
                if (bytes % 4) break;
                const auto *current = ov_info(&music_, section);
                if (!current || current->channels != 2 || current->rate != 44100) break;
                for (size_t i = 0; i < size_t(bytes) / 2; ++i)
                    musicRing_[(write + i) % musicRing_.size()] = pcm[i];
                written_.store(write + bytes / 2, std::memory_order_release);
            }
            if (!stopMusic_) std::fprintf(stderr, "Soundtrack decoding stopped unexpectedly\n");
        });
    }
    bool musicVerified() const {
        // The decoder can seek ahead while the callback is still playing
        // the tail. Require more nonzero samples than that stereo tail holds.
        return musicLoops_ > 0 && musicSamples_ > 2*loopTestTailFrames;
    }
    void mix(int16_t *out, int samples) {
        auto read = read_.load(std::memory_order_relaxed);
        const auto available = written_.load(std::memory_order_acquire);
        unsigned musicNonzero = 0, effectNonzero = 0;
        // Apply changes to both stereo channels at the same callback boundary.
        const unsigned gains=gains_.load(std::memory_order_relaxed);
        const int musicGain=int(gains>>8), effectsGain=int(gains&255);
        const bool mute=muted_.load(std::memory_order_relaxed);
        const auto nextMusic=[&]() {
            const int music=read<available ? musicRing_[read++%musicRing_.size()] : 0;
            if(music)++musicNonzero;
            return (music/8)*musicGain/100;
        };
        if(mute || !effectsGain) {
            // Keep music and speech in sync with the match, including across
            // an empty ring buffer. The decoder owns the unpublished samples.
            const auto advance=[&](Voice &v) {
                if(v.clip)v.at=std::min(v.at+size_t(samples),v.clip->samples.size());
            };
            for(auto &voice:voices_)advance(voice);
            advance(speech_);
        }
        // Completed voices stay allocated until the next admission on the
        // main thread. Avoid building effect buses during quiet intervals.
        const auto playing=[](const Voice &v) {
            return v.clip && v.at<v.clip->samples.size();
        };
        if(mute || !effectsGain ||
           (!playing(speech_) && std::none_of(voices_.begin(),voices_.end(),playing))) {
            if(mute || (!effectsGain && !musicGain) || read==available) {
                std::fill_n(out,samples,0);
                read=std::min(read+uint64_t(samples),available);
            } else {
                // A music-only callback needs no effect buffers or panning.
                for(int i=0;i<samples;++i)out[i]=static_cast<int16_t>(nextMusic());
                musicSamples_.fetch_add(musicNonzero,std::memory_order_relaxed);
            }
            read_.store(read,std::memory_order_release);
            return;
        }
        // Mix contiguous runs from one clip at a time. SDL serializes play()
        // against the callback, so the active clips and their gains stay fixed.
        // The Empire worker selection peaks at 0.459 in the Windows session
        // meter and 0.457 in the decoded clip. DAT voices use unity gain.
        // Preserve the existing headroom for interface sounds and narration.
        // The voice sum fits in int. Widen before applying the percentage.
        constexpr int block=2048; // One 1024-frame stereo callback.
        while(samples>0) {
            const int count=std::min(samples,block);
            std::array<int,block> totals,units;
            std::fill_n(totals.begin(),count,0);
            std::fill_n(units.begin(),count,0);
            const auto accumulate=[&](Voice &v) {
                if(!v.clip || v.at>=v.clip->samples.size())return;
                const int length=int(std::min<size_t>(count,v.clip->samples.size()-v.at));
                const auto *pcm=v.clip->samples.data()+v.at;
                auto &bus=worldEffect(v.soundKey)?units:totals;
                if(v.gain[0]==1.f && v.gain[1]==1.f) {
                    for(int i=0;i<length;++i)bus[i]+=pcm[i];
                } else {
                    int i=0;
#if defined(__aarch64__) && defined(__ARM_NEON)
                    // Four interleaved stereo frames. A partial callback can
                    // leave this clip on the right channel. FCVTAS rounds
                    // halfway cases away from zero, just like std::lround.
                    const float first=v.gain[v.at%2], second=v.gain[1-v.at%2];
                    const float32x4_t gains={first,second,first,second};
                    const auto add=[&](int *dst,int16x4_t values) {
                        auto scaled=vmulq_f32(vcvtq_f32_s32(vmovl_s16(values)),gains);
                        vst1q_s32(dst,vaddq_s32(vld1q_s32(dst),vcvtaq_s32_f32(scaled)));
                    };
                    for(;i+8<=length;i+=8) {
                        const auto values=vld1q_s16(pcm+i);
                        add(bus.data()+i,vget_low_s16(values));
                        add(bus.data()+i+4,vget_high_s16(values));
                    }
#endif
                    for(;i<length;++i)
                        bus[i]+=int(std::lround(pcm[i]*v.gain[(v.at+i)%2]));
                }
                v.at+=length;
            };
            for(auto &voice:voices_)accumulate(voice);
            accumulate(speech_);
            for(int i=0;i<count;++i) {
                const int total=units[i]+totals[i]/3;
                if(total)++effectNonzero;
                out[i]=static_cast<int16_t>(std::clamp<int64_t>(
                    int64_t(total)*effectsGain/100+nextMusic(),-32768,32767));
            }
            out+=count;
            samples-=count;
        }
        read_.store(read, std::memory_order_release);
        nonzero_.fetch_add(effectNonzero, std::memory_order_relaxed);
        musicSamples_.fetch_add(musicNonzero, std::memory_order_relaxed);
    }
    unsigned mixedSamples() const { return nonzero_.load(); }
    void checkMixer(swgb::Assets &assets) {
        SDL_PauseAudioDevice(device_, 1);
        // Two stereo frames at 44.1 kHz. A changed archive may reuse an id.
        std::vector<uint8_t> wav={
            'R','I','F','F',44,0,0,0,'W','A','V','E','f','m','t',' ',16,0,0,0,
            1,0,2,0,68,172,0,0,16,177,2,0,4,0,16,0,'d','a','t','a',8,0,0,0,
            1,0,2,0,3,0,4,0};
        const auto first=decodeEffect(1,wav);
        if(!first || first!=decodeEffect(1,wav))
            throw std::runtime_error("Repeated effect was decoded twice");
        wav[44]=5;
        const auto changed=decodeEffect(1,wav);
        if(!changed || first->samples==changed->samples)
            throw std::runtime_error("Effect cache reused a changed source");
        for(size_t i=0;i<decoded_.size();++i)decodeEffect(int(i+2),wav);
        if(changed==decodeEffect(1,wav) || first->samples.front()!=1)
            throw std::runtime_error("Effect eviction invalidated a playing clip");
        // A rotating set of short effects should hit the byte cache even
        // when there are more than sixteen distinct cues in a battle.
        std::array<std::shared_ptr<swgb::AudioClip>,24> shortEffects;
        for(size_t i=0;i<shortEffects.size();++i)
            shortEffects[i]=decodeEffect(int(100+i),wav);
        for(size_t i=0;i<shortEffects.size();++i)
            if(!shortEffects[i] || shortEffects[i]!=decodeEffect(int(100+i),wav))
                throw std::runtime_error("Short battle effects did not survive a full rotation");
        // Exercise the shared byte limit with large interface cues,
        // using tiny synthetic PCM.
        for(int id=0;id<12;++id) {
            auto padded=wav;
            padded.reserve(400*1024);
            effect(std::move(padded),0,0,50357);
            if(!voices_[0].clip || voices_[0].clip!=decodeEffect(50357,wav))
                throw std::runtime_error("Interface effect was not reused");
            ++wav[44];
        }
        size_t retained=0;
        for(const auto &entry:decoded_)retained+=entry.retainedBytes();
        if(retained>4*1024*1024 || retained<400*1024)
            throw std::runtime_error("Effect cache exceeded its budget or dropped large cues");
        // Both sources and one decoded clip fit. The playing voice owns
        // the other clip until it ends, without pinning it in the cache.
        decoded_={};
        const auto paddedEffect=[&](int resource) {
            auto bytes=wav;
            bytes.reserve(2*1024*1024-4);
            return decodeEffect(resource,std::move(bytes));
        };
        auto active=paddedEffect(500);
        std::weak_ptr<swgb::AudioClip> lifetime=active;
        auto recent=paddedEffect(501);
        if(!active || !recent || active!=decodeEffect(500,wav) || recent!=decodeEffect(501,wav))
            throw std::runtime_error("An active effect was decoded twice under pressure");
        active.reset();
        if(!lifetime.expired() || !decodeEffect(500,wav))
            throw std::runtime_error("A retired effect was pinned or could not be decoded again");
        decoded_={};
        voices_.assign(2,Voice{});
        auto clip = std::make_shared<swgb::AudioClip>();
        clip->samples = {3000, -3000, 6000, -6000};
        voices_[0] = {clip, 0}; voices_[1] = {clip, 0};
        int16_t out[6]{}; mix(out, 6);
        voices_.assign(2,Voice{});
        if (out[0] != 2000 || out[1] != -2000 || out[2] != 4000 || out[3] != -4000 || out[4] || out[5])
            throw std::runtime_error("Mixer overlap/end check failed");
        play(clip,0,0,terrainKey);
        play(clip,0,0,terrainKey);
        mix(out,4);
        if(out[0]!=6000 || out[1]!=-6000 || out[2]!=12000 || out[3]!=-12000)
            throw std::runtime_error("Terrain clips lost world gain or independent playback");
        for(int alert:{50302,50315,50355,50357,50358}) {
            voices_[0]={clip,0,soundGains(-2000,0),alert};
            voices_[1]={clip,0,soundGains(0,0),50331};
            mix(out,4);
            if(out[0]!=4000 || out[1]!=-1300 || out[2]!=8000 || out[3]!=-2600)
                throw std::runtime_error("Battle alert lost its spatial gain or changed menu feedback");
        }
        voices_.assign(2,Voice{});
        voices_[0]={clip,0,soundGains(-2000,0)}; mix(out,4);
        if(out[0]!=1000 || out[1]!=-100) throw std::runtime_error("DirectSound left-pan check failed");
        voices_[0]={clip,0,soundGains(2000,-2000)}; mix(out,4);
        if(out[0]!=10 || out[1]!=-100) throw std::runtime_error("DirectSound cumulative pan/volume check failed");
        voices_.assign(2,Voice{});
        // Stable channel ratios in battle meter captures range from
        // -1.2 to +7.2 dB. Exercise that range on the unit bus, including
        // the vectorized path and its scalar tail. Pan is in hundredths of dB.
        auto stereo=std::make_shared<swgb::AudioClip>();
        stereo->samples.assign(10,16000);
        for(int pan:{-120,-60,-30,50,100,320,720})for(int level:{100,50}) {
            setVolumes(0,level);
            voices_[0]={stereo,0,soundGains(pan,0),unitSoundKey(1,1)};
            std::array<int16_t,10> block{};
            mix(block.data(),int(block.size()));
            for(size_t i=0;i<block.size();i+=2) {
                const int left=block[i],right=block[i+1];
                if(std::max(left,right)!=16000*level/100 || std::min(left,right)<=0 ||
                   std::abs(2000*std::log10(double(right)/left)-pan)>0.5)
                    throw std::runtime_error("Battle effect stereo balance changed");
            }
        }
        setVolumes(100,100);
        // Exercise both stereo phases, signed halfway cases and a short tail.
        auto panned=std::make_shared<swgb::AudioClip>();
        panned->samples={-32768,32767,1,-1,3,-3,5,-5,7,-7,9,-9,11,-11,13,-13,15,-15,17,-17};
        for(size_t offset:{0u,1u}) {
            const std::array<float,2> gain{.5f,.25f};
            voices_[0]={panned,offset,gain,unitSoundKey(1,1)};
            std::array<int16_t,21> actual{};
            mix(actual.data(),int(actual.size()));
            for(size_t i=0;i<actual.size();++i) {
                const auto j=i+offset;
                const auto expected=j<panned->samples.size()?std::lround(panned->samples[j]*gain[j%2]):0;
                if(actual[i]!=expected)throw std::runtime_error("Panned effect rounding or phase changed");
            }
        }
        setVolumes(0,50); voices_[0]={clip,0}; mix(out,4);
        if(out[0]!=500 || out[2]!=1000) throw std::runtime_error("Effects volume check failed");
        voices_.assign(2,Voice{}); setVolumes(100,100);
        for(int id:{50331,50315,50357,50358}) {
            voices_.assign(2,Voice{});
            play(clip,0,0,id); mix(out,2); play(clip,0,0,id); mix(out,2);
            const int expected=id==50331?1000:3000;
            if(out[0]!=expected || out[1]!=-expected ||
               std::count_if(voices_.begin(),voices_.end(),[](const Voice &v) {return v.clip!=nullptr;})!=1)
                throw std::runtime_error("Original sound-buffer restart check failed");
        }
        voices_.assign(2,Voice{});
        if(!play(clip,0,0,instructionKey,1) || instructionFrame()!=1)
            throw std::runtime_error("Instruction seek failed");
        mix(out,2);
        if(out[0]!=2000 || out[1]!=-2000 || instructionFrame() || play(clip,0,0,instructionKey,2))
            throw std::runtime_error("Instruction resume offset or end check failed");
        // A repeated shot updates its pan without replaying the opening sample.
        const auto shot=unitSoundKey(7,50331);
        if(!play(clip,0,0,shot)) throw std::runtime_error("Missing initial shot");
        mix(out,2);
        if(play(clip,2000,0,shot,0,SoundReplay::KeepPlaying))
            throw std::runtime_error("A repeated animation restarted its buffer");
        mix(out,2);
        if(out[0]!=600 || out[1]!=-6000)
            throw std::runtime_error("Animation lost its position or new pan");
        if(!play(clip,0,0,shot,0,SoundReplay::KeepPlaying) ||
           !play(clip,0,0,unitSoundKey(7,50332)) || !play(clip,0,0,50331))
            throw std::runtime_error("Sound variants must have independent buffers");
        mix(out,2);
        if(out[0]!=7000 || out[1]!=-7000) throw std::runtime_error("Sound variant overlap check failed");
        // The last admitted restart wins even if a later request keeps the
        // buffer playing. A rejected restart may still update its pan.
        for(int restartAt:{1,255}) {
            voices_.assign(2,Voice{});
            play(clip,0,0,shot);
            mix(out,2);
            for(int i=0;i<256;++i)
                queueUnit(clip,i==255?2000:0,0,shot,i==restartAt?SoundReplay::Restart:SoundReplay::KeepPlaying);
            if(pendingCount_!=1 || requestCount_!=255)
                throw std::runtime_error("Repeated shots lost the presentation request limit");
            flushUnitEffects();
            mix(out,2);
            const int sample=restartAt==1?3000:6000;
            if(out[0]!=sample/10 || out[1]!=-sample)
                throw std::runtime_error("Repeated shots lost their restart or final pan");
        }
        // Duplicate requests occupy queue slots even when only one buffer
        // plays. Rejected requests must not spill into the following frame.
        for(auto mode:{SoundReplay::KeepPlaying,SoundReplay::Restart}) {
            voices_.assign(2,Voice{});
            for(int i=0;i<255;++i)queueUnit(clip,0,0,shot,mode);
            queueUnit(clip,0,0,unitSoundKey(8,50331),mode);
            mix(out,2);
            if(out[0] || out[1])throw std::runtime_error("Unit effect started before presentation");
            flushUnitEffects();
            mix(out,2);
            if(out[0]!=3000 || out[1]!=-3000)throw std::runtime_error("DAT queue exceeded its request limit");
            queueUnit(clip,2000,0,shot,mode);
            queueUnit(clip,0,0,unitSoundKey(8,50331),mode);
            flushUnitEffects();
            mix(out,2);
            const bool restart=mode==SoundReplay::Restart;
            if(out[0]!=(restart?3300:3600) || out[1]!=(restart?-6000:-9000))
                throw std::runtime_error("Deferred unit restart, pan or next-frame admission failed");
        }
        // A busy battle must leave room for the story and mission speaker.
        voices_.assign(2,Voice{});
        auto effect=std::make_shared<swgb::AudioClip>();
        effect->samples.resize(12,30);
        // A callback finishes the queued shot. The first new cue takes
        // its old slot, so the shot must start in a different one.
        play(effect,0,0,shot,5);
        const auto other=unitSoundKey(91,1);
        queueUnit(effect,0,0,other,SoundReplay::Restart);
        queueUnit(effect,0,0,shot,SoundReplay::KeepPlaying);
        mix(out,2);
        flushUnitEffects();
        mix(out,2);
        if(voices_[0].soundKey!=other || voices_[1].soundKey!=shot || out[0]!=60 || out[1]!=60)
            throw std::runtime_error("A queued shot overwrote the new occupant of its slot");
        voices_.assign(2,Voice{});
        for(int i=0;i<255;++i)
            if(!play(effect,0,0,unitSoundKey(i,1)))throw std::runtime_error("Effect burst truncated");
        mix(out,2);
        if(out[0]!=7650 || out[1]!=7650 || !play(effect,0,0,unitSoundKey(255,1)))
            throw std::runtime_error("Effect burst blocked the following cue");
        if(!play(clip,0,0,narrationKey))
            throw std::runtime_error("Busy mixer dropped story narration");
        mix(out,2);
        if(out[0]!=8680 || out[1]!=6680)
            throw std::runtime_error("Narration must mix with all active effects");
        if(!play(clip,0,0,instructionKey,1) || instructionFrame()!=1)
            throw std::runtime_error("Busy mixer dropped resumed mission speech");
        stopNarration();
        mix(out,2);
        if(out[0]!=9680 || out[1]!=5680 || instructionFrame())
            throw std::runtime_error("Mission speech must replace the story and end at the saved offset");
        if(!play(clip,0,0,instructionKey))throw std::runtime_error("Mission speech restart failed");
        stopNarration(instructionKey);
        mix(out,2);
        if(out[0]!=7680 || out[1]!=7680 || instructionFrame())
            throw std::runtime_error("Stopping dialogue must leave effects playing");
        mix(out,4);
        mix(out,2);
        if(out[0]!=30 || out[1]!=30 || !play(clip) || effect.use_count()!=1)
            throw std::runtime_error("Finished effects must retire after the last cue");
        voices_.assign(2,Voice{});
        // New cues must reuse holes in order without disturbing a survivor.
        for(int i=0;i<5;++i)play(effect,0,0,unitSoundKey(i,2),i%2?0:5);
        for(int i=5;i<9;++i)queueUnit(effect,0,0,unitSoundKey(i,2),SoundReplay::KeepPlaying);
        mix(out,2);
        flushUnitEffects();
        size_t slot=0;
        for(int i:{5,1,6,3,7,8}) {
            if(slot>=voices_.size() || voices_[slot].soundKey!=unitSoundKey(i,2) ||
               voices_[slot].at!=(i<5?2u:0u))
                throw std::runtime_error("Battle queue changed free slot order or interrupted a survivor");
            ++slot;
        }
        voices_.assign(2,Voice{});
        // Two full presentation queues overlap on 210 buffers. The first
        // 45 keep playing, even when a late restart changes their balance.
        auto burst=std::make_shared<swgb::AudioClip>();
        burst->samples={10,10,20,20};
        for(int i=0;i<255;++i)
            queueUnit(burst,0,0,unitSoundKey(i,1),SoundReplay::Restart);
        flushUnitEffects();
        mix(out,2);
        if(out[0]!=2550 || out[1]!=2550)throw std::runtime_error("Incomplete first battle queue");
        for(int i=45;i<300;++i)
            queueUnit(burst,0,0,unitSoundKey(i,1),i%2?SoundReplay::Restart:SoundReplay::KeepPlaying);
        queueUnit(burst,-2000,0,unitSoundKey(0,1),SoundReplay::Restart);
        flushUnitEffects();
        mix(out,2);
        // 150 second frames and 150 first frames. Only buffer zero is panned.
        if(out[0]!=4500 || out[1]!=4482)
            throw std::runtime_error("Overlapping battle queues lost playback position or pan");
        mix(out,2);
        if(out[0]!=3000 || out[1]!=3000)
            throw std::runtime_error("Overlapping battle queues left the wrong cues playing");
        voices_.assign(2,Voice{});
        // Quitting before presentation must also discard deferred shots.
        for(int id:{50300,50301,50303,50315,50325,50329,50354,50355,50357,50358,50362,50363,50364})
            play(effect,0,0,id);
        play(effect);
        play(effect,0,0,unitSoundKey(0,1));
        play(effect,0,0,instructionKey);
        play(effect,0,0,menuClick);
        queueUnit(effect,0,0,unitSoundKey(1,1),SoundReplay::Restart);
        stopMatchAudio();
        if(voices_.size()!=2 || voices_.front().soundKey!=menuClick)
            throw std::runtime_error("Menu retained empty battle slots or lost its click");
        flushUnitEffects();
        mix(out,2);
        if(out[0]!=10 || out[1]!=10 || instructionFrame() || requestCount_ || effect.use_count()!=2)
            throw std::runtime_error("Match audio leaked across a transition or cut the interface cue");
        voices_.assign(2,Voice{});
        play(clip,0,0,narrationKey);
        play(effect,0,0,50315);
        musicRing_[0]=8000;musicRing_[1]=-8000;read_=0;written_=2;
        stopMatchAudio();
        mix(out,2);
        if(out[0]!=2000 || out[1]!=-2000 || speechFrame(narrationKey)!=1)
            throw std::runtime_error("Leaving a match interrupted story narration or music");
        stopNarration();read_=0;written_=0;
        // A flush limits requests, not the lifetime of earlier buffers.
        // Match three original batches without advancing the first clips.
        int nextId=0;
        for(int batch:{255,1,255}) {
            for(int i=0;i<batch;++i)
                queueUnit(effect,0,0,unitSoundKey(nextId++,1),SoundReplay::Restart);
            flushUnitEffects();
        }
        mix(out,2);
        if(out[0]!=15330 || out[1]!=15330)
            throw std::runtime_error("Previous batches lost active voices");
        for(int i=0;i<5;++i)mix(out,2);
        if(!play(clip) || voices_.size()!=2 || effect.use_count()!=1)
            throw std::runtime_error("Finished burst retained excess slots");
        voices_.assign(2,Voice{});
        auto loud=std::make_shared<swgb::AudioClip>();
        loud->samples={27000,-27000,27000,-27000};
        for(int i=0;i<1024;++i)play(loud,0,0,unitSoundKey(i,8));
        mix(out,2);
        if(out[0]!=32767 || out[1]!=-32768)throw std::runtime_error("Dense effects overflowed gain scaling");
        voices_.assign(2,Voice{});
        for(int i=0;i<2;++i)play(loud,0,0,unitSoundKey(i,8));
        mix(out,2);
        if(out[0]!=32767 || out[1]!=-32768)throw std::runtime_error("Overlapping unit cues wrapped");
        setVolumes(0,50);mix(out,2);setVolumes(100,100);
        if(out[0]!=27000 || out[1]!=-27000)throw std::runtime_error("Effects clipped before the volume slider");
        // Battle meters can reach full scale on just one channel. Clamp
        // after summing all buses, without ducking the other channel or
        // carrying the peak into the next frame.
        for(int pan:{-2000,2000}) {
            voices_.assign(2,Voice{});
            auto burst=std::make_shared<swgb::AudioClip>();
            burst->samples={18000,18000,-18000,-18000,18000,18000,-18000,-18000};
            for(int i=0;i<2;++i)play(burst,pan,0,unitSoundKey(i,8));
            auto speech=std::make_shared<swgb::AudioClip>();
            speech->samples={12000,12000,-12000,-12000,-12000,-12000,12000,12000};
            speech_={speech,0};
            for(int i=0;i<8;++i)musicRing_[i]=speech->samples[i]>0?8000:-8000;
            read_=0;written_=8;
            int16_t stereo[10];
            mix(stereo,10);
            constexpr int hot[]={32767,-32768,31000,-31000,0};
            constexpr int quiet[]={8600,-8600,-1400,1400,0};
            for(int frame=0;frame<5;++frame)
                if(stereo[2*frame+(pan>0)]!=hot[frame] || stereo[2*frame+(pan<0)]!=quiet[frame])
                    throw std::runtime_error("Battle mix lost independent channel headroom");
            speech_={};read_=0;written_=0;
        }
        // A partial callback can leave the next block on the right channel.
        // Mix through the block boundary and the end of both clips.
        voices_.assign(2,Voice{});
        auto longClip=std::make_shared<swgb::AudioClip>();
        longClip->samples.assign(2052,3000);
        voices_[0]={longClip,0};
        voices_[1]={longClip,0,soundGains(2000,0)};
        std::array<int16_t,2054> tail;
        mix(out,1);
        mix(tail.data(),int(tail.size()));
        for(size_t i=0;i<tail.size();++i) {
            const int expected=i>=2051 ? 0 : (i%2 ? 1100 : 2000);
            if(tail[i]!=expected)throw std::runtime_error("Mixer block lost stereo phase or clip end");
        }
        voices_.assign(2,Voice{}); musicRing_[0]=8000; musicRing_[1]=-8000; written_=2; read_=0;
        setVolumes(50,0); mix(out,2);
        if(out[0]!=500 || out[1]!=-500) throw std::runtime_error("Music volume check failed");
        musicRing_[2]=8000; written_=3; setVolumes(0,0); mix(out,1);
        if(out[0]) throw std::runtime_error("Zero volume check failed");
        // Muting must advance every active stream, without consuming future
        // samples if the decoder has only published a partial callback.
        for(bool master:{false,true}) {
            setVolumes(master?100:0,master?100:0);
            if(master)toggleMute();
            voices_[0]={clip,0};speech_={clip,0};
            read_=musicRing_.size()-1;written_=musicRing_.size();
            std::fill_n(out,6,123);
            mix(out,2);
            if(out[0] || out[1] || read_!=written_ || voices_[0].at!=2 || speech_.at!=2)
                throw std::runtime_error("Silent callback stalled a stream");
            if(master)toggleMute();
            setVolumes(100,100);
            musicRing_[0]=8000; musicRing_[1]=-8000; written_+=2;
            mix(out,4);
            if(out[0]!=5000 || out[1]!=-5000 || out[2] || out[3])
                throw std::runtime_error("Stereo resume lost ring or voice position");
        }
        voices_[0]={clip,0};speech_={clip,0};
        musicRing_.back()=8000;musicRing_[0]=-8000;
        read_=musicRing_.size()-1;written_=musicRing_.size()+1;
        setVolumes(50,0);mix(out,3);
        if(out[0]!=500 || out[1]!=-500 || out[2] || read_!=written_ ||
           voices_[0].at!=3 || speech_.at!=3)
            throw std::runtime_error("Music-only callback lost ring or voice position");
        setVolumes(100,100);mix(out,2);
        if(out[0]!=-4000 || out[1])
            throw std::runtime_error("Effects did not resume at the current sample");
        // The last effect has expired but its slot still owns the clip.
        // Drain a wrapped partial music buffer, then resume speech alone.
        read_=musicRing_.size()-1;written_=musicRing_.size()+1;
        mix(out,4);
        if(out[0]!=1000 || out[1]!=-1000 || out[2] || out[3] || read_!=written_)
            throw std::runtime_error("Quiet interval lost music or replayed an effect");
        speech_={clip,0};mix(out,2);
        if(out[0]!=1000 || out[1]!=-1000)
            throw std::runtime_error("Speech did not interrupt music-only mixing");
        voices_.assign(2,Voice{}); speech_={};
        read_=0; written_=0; setVolumes(100,100);
        musicLoops_=1; musicSamples_=2*loopTestTailFrames;
        if(musicVerified())throw std::runtime_error("Pre-loop music alone passed the restart check");
        musicLoops_=0; musicSamples_=0;
        // The stock sound 568 has separate civilization entries for WAV 5251.
        // Repeating the first entry must not re-pan or restart the other.
        int firstResource=0,secondResource=0;
        if(assets.soundBytes(568,1,0,&firstResource) && firstResource==5251 &&
           assets.soundBytes(568,4,0,&secondResource) && secondResource==5251) {
            unitEffect(assets,568,1,0,-600,0,SoundReplay::KeepPlaying);
            unitEffect(assets,568,4,0,600,0,SoundReplay::KeepPlaying);
            flushUnitEffects();
            mix(out,2);
            unitEffect(assets,568,1,0,-300,0,SoundReplay::Restart);
            flushUnitEffects();
            if(voices_[0].at!=0 || voices_[1].at!=2 || !voices_[0].clip ||
               voices_[0].clip!=voices_[1].clip || voices_[0].gain!=soundGains(-300,0) ||
               voices_[1].gain!=soundGains(600,0))
                throw std::runtime_error("Shared WAV lost independent DAT playback");
            voices_.assign(2,Voice{});
        }
        // Exercise four stock cues together at pans observed separately in
        // battle. Compare the queued output with a scalar mix of the decoded
        // samples, including the point where each shorter cue ends.
        struct BattleCue { int id,resource,choice,pan; };
        constexpr BattleCue cues[]={{613,8149,0,50},{71,8336,0,100},
                                   {1247,8932,1600,-60},{554,8764,0,320}};
        const auto installed=[&](BattleCue cue) {
            int resource=0;
            return assets.soundBytes(cue.id,1,cue.choice,&resource) && resource==cue.resource;
        };
        if(std::all_of(std::begin(cues),std::end(cues),installed)) {
            std::vector<int> expected;
            for(const auto &cue:cues) {
                const auto before=pendingCount_;
                unitEffect(assets,cue.id,1,cue.choice,cue.pan,0,SoundReplay::Restart);
                if(pendingCount_!=before+1)throw std::runtime_error("Battle cue missing from queue");
                const auto &pcm=pending_[before].voice.clip->samples;
                if(pcm.size()>expected.size())expected.resize(pcm.size());
                const double quiet=std::pow(10.,-std::abs(cue.pan)/2000.);
                const size_t quietChannel=cue.pan<0?1:0;
                for(size_t i=0;i<pcm.size();++i)
                    expected[i]+=i%2==quietChannel?int(std::lround(quiet*pcm[i])):pcm[i];
            }
            flushUnitEffects();
            std::vector<int16_t> mixed(expected.size()+2);
            mix(mixed.data(),int(mixed.size()));
            expected.resize(mixed.size());
            for(size_t i=0;i<mixed.size();++i)
                if(std::abs(mixed[i]-std::clamp(expected[i],-32768,32767))>1)
                    throw std::runtime_error("Overlapping battle cues lost gain, phase or duration");
            voices_.assign(2,Voice{});
        }
        // The worker death sound comes from the graphic. Exercise the
        // actual event, civilization lookup and queued mixer together.
        auto fixture=std::make_unique<swgb::Game>(assets);
        std::string error;
        for(int civ=1;civ<=8;++civ) {
            if(!fixture->initSkirmish(0x5A17,&error,true,civ,9-civ))
                throw std::runtime_error(error);
            const auto worker=fixture->spawnObjectForTesting(civ,83,1,24,24);
            if(!fixture->lookAtObject(worker) || fixture->tileVisibilityForTesting(24,24)!=2)
                throw std::runtime_error("Worker sound fixture is out of sight");
            int events=0;
            fixture->setWorldSoundPlayer([&](int id,int owner,int pan,int volume,SoundReplay mode) {
                if(id!=400 || owner!=civ || pan || volume || mode!=SoundReplay::KeepPlaying)
                    throw std::runtime_error("Unexpected centered worker death sound");
                ++events;
                unitEffect(assets,id,owner,fixture->unitSoundChoice(),pan,volume,mode);
            });
            fixture->damageObjectForTesting(worker,5000);
            for(int step=0;step<20;++step)fixture->update(1.f/30,{});
            fixture->setWorldSoundPlayer({});
            if(events!=1 || pendingCount_!=1)
                throw std::runtime_error("Worker death should queue one effect");
            const auto clip=pending_[0].voice.clip;
            flushUnitEffects();
            std::vector<int16_t> mixed(clip->samples.size());
            mix(mixed.data(),int(mixed.size()));
            if(mixed.empty() || mixed!=clip->samples)
                throw std::runtime_error("Centered worker death lost unity gain");
            voices_.assign(2,Voice{});
        }
        nonzero_ = 0;
        SDL_PauseAudioDevice(device_, 0);
    }
private:
    // The DAT dispatcher (544400) queues modes 1 and 2, including repeats.
    // 545250 counts requests, independently of the number of active voices.
    struct Request { Voice voice; SoundReplay replay; size_t slot; };
    std::array<Request,255> pending_{};
    size_t pendingCount_=0,requestCount_=0;

    // Caller holds the audio lock. Never decode or compute gains here.
    bool startLocked(const Voice &next,SoundReplay replay) {
        const auto soundKey=next.soundKey;
        // Release completed trailing slots on the caller thread so
        // a single burst does not permanently increase callback cost.
        while(voices_.size()>2) {
            const auto &last=voices_.back();
            if(last.clip && last.at<last.clip->samples.size())break;
            voices_.pop_back();
        }
        Voice *chosen=nullptr, *freeSlot=nullptr;
        if(soundKey==narrationKey || soundKey==instructionKey) chosen=&speech_;
        for(auto &voice:voices_) {
            // Retire finished clips on the caller thread after a busy battle.
            if(voice.clip && voice.at>=voice.clip->samples.size()) voice={};
            if(!voice.clip) {
                if(!freeSlot) freeSlot=&voice;
            } else if(soundKey && soundKey!=terrainKey && voice.soundKey==soundKey) chosen=&voice;
        }
        if(!chosen) chosen=freeSlot;
        if(!chosen) {
            if(voices_.size()>=effectCapacity)return false;
            voices_.push_back(next);
            return true;
        }
        return replaceVoice(*chosen,next,replay);
    }
    static bool replaceVoice(Voice &chosen,const Voice &next,SoundReplay replay) {
        if(replay==SoundReplay::KeepPlaying && next.soundKey && chosen.soundKey==next.soundKey &&
           chosen.clip && chosen.at<chosen.clip->samples.size()) {
            chosen.gain=next.gain;
            return false;
        }
        chosen=next;
        return true;
    }
    void queueUnit(std::shared_ptr<swgb::AudioClip> clip,int pan,int volume,int64_t key,SoundReplay replay) {
        if(!clip->frameCount() || clip->samples.size()>44100*2*120)return;
        const auto gain=soundGains(pan,volume);
        // Pan and volume belong to the shared buffer and are set before
        // admission. Even a rejected retrigger can reposition a playing cue.
        size_t slot=effectCapacity;
        SDL_LockAudioDevice(device_);
        for(size_t i=0;i<voices_.size();++i) {
            if(voices_[i].soundKey!=key)continue;
            voices_[i].gain=gain;
            slot=i;
            break;
        }
        SDL_UnlockAudioDevice(device_);
        // The callback cannot advance between starts in a single flush.
        // Count every request, but start each shared buffer only once, in
        // first-request order. Only admitted requests can force a restart.
        const bool admitted=requestCount_<pending_.size();
        if(admitted)++requestCount_;
        for(size_t i=0;i<pendingCount_;++i) {
            auto &request=pending_[i];
            if(request.voice.soundKey!=key)continue;
            request.voice.gain=gain;
            request.slot=slot;
            if(admitted && replay==SoundReplay::Restart)request.replay=replay;
            return;
        }
        if(admitted)pending_[pendingCount_++]={{std::move(clip),0,gain,key},replay,slot};
    }
    void discardPendingUnits() {
        while(pendingCount_)pending_[--pendingCount_].voice.clip.reset();
        requestCount_=0;
    }
public:
    // Called only when leaving a match or committing its replacement.
    // The pending queue belongs to the main thread. The callback also
    // reads active voices, so retire those under the device lock.
    void stopMatchAudio() {
        discardPendingUnits();
        if(!device_)return;
        SDL_LockAudioDevice(device_);
        // Preserve the single menu click and its cursor, even when it
        // followed a full battle queue. Keep the reserved capacity, but
        // don't scan thousands of empty slots on every menu callback.
        Voice click;
        for(auto &voice:voices_) {
            if(voice.soundKey==menuClick) {
                click=std::move(voice);
                break;
            }
        }
        voices_.clear();
        voices_.resize(2);
        voices_.front()=std::move(click);
        if(speech_.soundKey==instructionKey)speech_={};
        SDL_UnlockAudioDevice(device_);
    }
    void flushUnitEffects() {
        if(!pendingCount_)return;
        SDL_LockAudioDevice(device_);
        // The first full scan retires all finished voices. The callback
        // cannot advance again until this batch is complete.
        startLocked(pending_[0].voice,pending_[0].replay);
        size_t freeSlot=0;
        for(size_t i=1;i<pendingCount_;++i) {
            const auto &request=pending_[i];
            // Revalidate the pan lookup. A clip can finish and its slot can
            // be reused between queueing and presentation.
            if(request.slot<voices_.size() && voices_[request.slot].soundKey==request.voice.soundKey)
                replaceVoice(voices_[request.slot],request.voice,request.replay);
            else if(request.slot==effectCapacity) {
                // A missing DAT key can only start in this flush, which
                // contains one request per key. Slots only become occupied
                // while locked, so continue the first-free search in order.
                while(freeSlot<voices_.size() && voices_[freeSlot].clip)++freeSlot;
                if(freeSlot<voices_.size())voices_[freeSlot]=request.voice;
                else if(voices_.size()<effectCapacity)voices_.push_back(request.voice);
            } else startLocked(request.voice,request.replay);
        }
        SDL_UnlockAudioDevice(device_);
        discardPendingUnits();
    }
    float play(std::shared_ptr<swgb::AudioClip> clip, int pan=0, int volume=0, int64_t soundKey=0, uint32_t firstFrame=0,
               SoundReplay replay=SoundReplay::Restart) {
        if (firstFrame>=clip->frameCount() || clip->samples.size() > 44100 * 2 * 120) return 0;
        const Voice next{clip,size_t(firstFrame)*swgb::AudioClip::kChannels,soundGains(pan,volume),soundKey};
        SDL_LockAudioDevice(device_);
        const bool accepted=startLocked(next,replay);
        SDL_UnlockAudioDevice(device_);
        return accepted ? float(clip->frameCount()-firstFrame) / swgb::AudioClip::kSampleRate : 0;
    }
    static constexpr int narrationKey=-1;
    static constexpr int instructionKey=-2;
    std::optional<uint32_t> instructionFrame() {return speechFrame(instructionKey);}
    std::optional<uint32_t> speechFrame(int key) {
        if (!device_) return std::nullopt;
        SDL_LockAudioDevice(device_);
        std::optional<uint32_t> frame;
        if(speech_.soundKey==key && speech_.clip && speech_.at<speech_.clip->samples.size())
            frame=uint32_t(speech_.at/swgb::AudioClip::kChannels);
        SDL_UnlockAudioDevice(device_);
        return frame;
    }
    void stopNarration(int key=narrationKey) {
        if (!device_) return;
        SDL_LockAudioDevice(device_);
        if(speech_.soundKey==key) speech_={};
        SDL_UnlockAudioDevice(device_);
    }
    float file(const std::string &path, bool wav, int key=0, uint32_t firstFrame=0) {
        if (!device_) return 0;
        auto clip = std::make_shared<swgb::AudioClip>(); std::string error;
        if (!(wav ? swgb::loadWav(path, *clip, &error) : swgb::loadMp3(path, *clip, &error))) {
            std::fprintf(stderr, "audio: %s\n", error.c_str()); return 0;
        }
        return play(clip,0,0,key,firstFrame);
    }
    float terrain(const std::string &directory,const std::string &name,bool restoring) {
        if(!device_) return 0.f;
        // The next cue depends on clip length even when a busy mixer drops
        // this one. Replay silently and decode each distinct length just once.
        const auto key=directory+"/"+name;
        if(restoring) {
            const auto known=terrainDurations_.find(key);
            if(known!=terrainDurations_.end()) return known->second;
        }
        const auto path=desktop::campaignFile(directory,name+".wav");
        auto clip=std::make_shared<swgb::AudioClip>();
        float duration=0;
        if(!path.empty() && swgb::loadWav(path,*clip)) {
            duration=float(clip->frameCount())/swgb::AudioClip::kSampleRate;
            if(!restoring) play(clip,0,0,terrainKey);
        }
        terrainDurations_[key]=duration;
        return duration;
    }
private:
    // Repeated battle cues often span several presentation frames. Cache
    // decoded samples only, never playback position, priority or spatial gain.
    // Compare the source too, since another installation can reuse a DRS id.
    struct DecodedEffect {
        int resource=0;
        std::vector<uint8_t> source;
        std::shared_ptr<swgb::AudioClip> clip;
        std::weak_ptr<swgb::AudioClip> playing;
        size_t retainedBytes() const {
            return source.capacity()+(clip ? clip->samples.capacity()*sizeof(int16_t) : 0);
        }
    };
    // Match the source archive's 32-entry working set. Short effects
    // can share the same 4 MiB budget without evicting each other early.
    std::array<DecodedEffect,32> decoded_{};
    size_t nextDecoded_=0;
    // Borrow DAT samples for lookup. Only a new cache entry needs ownership.
    template<class Bytes>
    std::shared_ptr<swgb::AudioClip> decodeEffect(int resource,Bytes &&bytes) {
        for(const auto &entry:decoded_) {
            if(entry.resource!=resource || entry.source!=bytes)continue;
            if(entry.clip)return entry.clip;
            if(auto playing=entry.playing.lock())return playing;
        }
        auto clip=std::make_shared<swgb::AudioClip>();
        std::string error;
        if(!swgb::decodeWav(bytes,*clip,&error)) {
            std::fprintf(stderr,"audio: %s\n",error.c_str());
            return {};
        }
        // Keep at most 4 MiB of sample and source data in the cache.
        // The alarm and recall cues exceed 256 KiB apiece. Let larger
        // entries borrow unused capacity without evicting active voices.
        constexpr size_t budget=4*1024*1024;
        const size_t cost=bytes.capacity()+clip->samples.capacity()*sizeof(int16_t);
        if(cost<=budget) {
            decoded_[nextDecoded_]={resource,std::forward<Bytes>(bytes),clip,{}};
            nextDecoded_=(nextDecoded_+1)%decoded_.size();
            size_t retained=0;
            for(auto &entry:decoded_) {
                if(!entry.source.empty() && !entry.clip && entry.playing.expired())entry={};
                retained+=entry.retainedBytes();
            }
            // Drop ownership of the oldest samples first. A voice can
            // still supply its decoded clip if the source bytes match.
            // Count those bytes even while only a weak reference remains.
            for(size_t i=0;i+1<decoded_.size() && retained>budget;++i) {
                auto &entry=decoded_[(nextDecoded_+i)%decoded_.size()];
                if(!entry.clip)continue;
                retained-=entry.retainedBytes();
                if(entry.clip.use_count()>1) {
                    entry.playing=entry.clip;
                    entry.clip.reset();
                } else entry={};
                retained+=entry.retainedBytes();
            }
            // Source data alone may exceed the remaining budget.
            for(size_t i=0;i<decoded_.size() && retained>budget;++i) {
                auto &entry=decoded_[(nextDecoded_+i)%decoded_.size()];
                retained-=entry.retainedBytes();
                entry={};
            }
        }
        return clip;
    }
public:
    void unitEffect(swgb::Assets &assets,int id,int civ,uint32_t choice,int pan,int volume,SoundReplay replay) {
        if(!device_)return;
        int resource=0,itemIndex=0;
        const auto *bytes=assets.soundBytes(id,civ,choice,&resource,nullptr,&itemIndex);
        if(!bytes)return;
        const auto key=unitSoundKey(id,itemIndex);
        for(size_t i=0;i<pendingCount_;++i)if(pending_[i].voice.soundKey==key) {
            queueUnit(pending_[i].voice.clip,pan,volume,key,replay);
            return;
        }
        if(auto clip=decodeEffect(resource,*bytes))
            queueUnit(clip,pan,volume,key,replay);
    }
    void effect(std::vector<uint8_t> bytes, int pan=0, int volume=0, int resource=0,
                SoundReplay replay=SoundReplay::Restart) {
        if(!device_)return;
        if(auto clip=decodeEffect(resource,std::move(bytes)))
            play(clip,pan,volume,resource,0,replay);
    }
};

// A load can fail after replaying thousands of frames. Keep the menu, world
// and recording together at a stable address so every callback follows its
// own session and a cancelled replay can simply be discarded.
struct DesktopSession {
    const std::string &root;
    Audio &audio;
    desktop::Menu menu;
    desktop::SkirmishSave journal;
    swgb::Game game;
    bool restoring=false;

    DesktopSession(swgb::Renderer &renderer,swgb::Assets &assets,const std::string &directory,
                   Audio &mixer,const desktop::Preferences &settings)
        : root(directory),audio(mixer),menu(renderer,root,settings),game(assets) {
        game.setAiBudgetClockForTesting([this]{return journal.clock(swgb::aiHostMilliseconds());});
        game.setKeyboardMouseControls(true);
        game.setClassicHud(true);
        game.setTerrainDetail(swgb::TerrainDetail(settings.terrainDetail));
        game.setFriendOrEnemyColors(settings.friendOrEnemyColors);
        game.setOneButtonHints(!settings.twoButtonMouse);
        game.setLogger([](const std::string &message) { std::fprintf(stderr, "%s\n", message.c_str()); });
        game.setSoundPlayer([this](const std::string &name) {
            if(restoring)return 0.f;
            return audio.file(root + "/Sound/Scenario/" + name + ".mp3", false);
        });
        game.setScenarioInstructionClock([this]{return journal.instructionTime();});
        game.setScenarioInstructionAudio([this](const std::string &name) {
            return journal.instructionStarted(restoring?0.f:playInstruction(name,0));
        },[this]{return journal.instructionPlaying(!restoring && audio.instructionFrame().has_value());},
           [this]{if(!restoring)audio.stopNarration(Audio::instructionKey);});
        game.setAmbientSoundPlayer([this](const std::string &name) {
            return audio.terrain(root+"/Sound/Terrain",name,restoring);
        });
        game.setHudShortcutLabel([this](int label,swgb::Game::HudShortcut command){
            return menu.hudShortcut(label,command);
        });
        game.setInterfaceSoundPlayer([this,&assets](int id) {
            if(restoring)return;
            std::vector<uint8_t> bytes; if (assets.readSoundResource(id, bytes)) audio.effect(std::move(bytes),0,0,id);
        });
        game.setSpatialInterfaceSoundPlayer([this,&assets](int id,int pan,int volume) {
            if(restoring)return;
            std::vector<uint8_t> bytes; if(assets.readSoundResource(id,bytes)) audio.effect(std::move(bytes),pan,volume,id);
        });
        game.setWorldSoundPlayer([this,&assets](int id,int civ,int pan,int volume,swgb::Game::SoundReplay replay) {
            if(!restoring) audio.unitEffect(assets,id,civ,game.unitSoundChoice(),pan,volume,replay);
        });
        game.setUnitSoundPlayer([this,&assets](int id, int civ) {
            if(!restoring) audio.unitEffect(assets,id,civ,game.unitSoundChoice(),0,0,swgb::Game::SoundReplay::Restart);
        });
    }
    DesktopSession(const DesktopSession &)=delete;
    DesktopSession &operator=(const DesktopSession &)=delete;

    float playInstruction(const std::string &name,uint32_t firstFrame) {
        const auto directory=root+"/Sound/Scenario";
        for(bool wav:{false,true}) {
            const auto path=desktop::campaignFile(directory,name+(wav?".wav":".mp3"));
            if(path.empty())continue;
            const auto duration=audio.file(path,wav,Audio::instructionKey,firstFrame);
            if(duration>0)return duration;
        }
        return 0.f;
    }
    void suspend() {
        journal.suspend();
        game.suspendLocalSimulation();
        game.clearWorldCursor();
    }
    bool restore(std::ifstream slot,bool campaign,std::string &error,
                 const std::function<bool(int)> &progress) {
        swgb::Scenario scene;
        std::function<bool(const desktop::CampaignPosition &)> init;
        if(campaign)init=[&](const auto &position) {
            return menu.restoreMission(position,scene,error) &&
                   game.initScenario(scene,&error,position.difficulty);
        };
        restoring=true;
        const bool ok=journal.load(std::move(slot),game,error,progress,init);
        restoring=false;
        if(!ok)return false;
        if(campaign) {
            menu.prepareMissionObjectives(scene,game.missionObjectives());
            menu.play();
        } else menu.resumeSkirmish(journal.setup,journal.arid,journal.resourceTier,journal.startingAge,journal.difficulty);
        menu.setMatchSpeed(journal.speedIndex());
        suspend();
        return true;
    }
    void resumeSpeech() {
        if(const auto frame=journal.savedInstructionFrame()) {
            const auto name=game.scenarioInstructions().activeSound();
            if(!name.empty())playInstruction(name,*frame);
        }
    }
};

void checkMaskRendering() {
    swgb::SoftRenderer renderer;
    const uint8_t alpha[] = {0,255,128,64};
    auto *mask=renderer.createMaskTexture(2,2,alpha);
    renderer.beginFrame(2,2,1,0,0,0);
    renderer.drawTinted(mask,{0,0,2,2,0,0,2,2},200,100,50,128);
    const auto tinted=renderer.pixels();
    renderer.beginFrame(2,2,1,0,0,0);
    renderer.draw(mask,{0,0,2,2,0,0,2,2});
    const auto plain=renderer.pixels();
    renderer.destroyTexture(mask);
    for(int i=0;i<4;++i) {
        for(int c=0;c<3;++c) {
            const int color=c==0?200:c==1?100:50;
            if(tinted[i*4+c]!=color*(alpha[i]*128/255)/255 || plain[i*4+c]!=alpha[i])
                throw std::runtime_error("Mask texture sampling self-check failed");
        }
    }
    const uint8_t rgba[]={80,160,240,255},full=255,half=128;
    auto *color=renderer.createTexture(1,1,rgba);
    auto *opaque=renderer.createMaskTexture(1,1,&full);
    auto *partial=renderer.createMaskTexture(1,1,&half);
    const swgb::Quad pixel{0,0,1,1,0,0,1,1};
    renderer.beginFrame(1,1,1,0,0,0);
    renderer.drawMaskedTinted(color,pixel,opaque,pixel,255,255,255,255);
    if(!std::equal(rgba,rgba+3,renderer.pixels().begin()))
        throw std::runtime_error("White terrain tint must preserve the source texture colors");
    renderer.beginFrame(1,1,1,0,0,0);
    renderer.drawMaskedTinted(color,pixel,partial,pixel,128,64,255,128);
    const auto mixed=renderer.pixels();
    if(mixed[0]!=10 || mixed[1]!=10 || mixed[2]!=60)
        throw std::runtime_error("Terrain texture, lighting and mask alpha must combine");
    renderer.beginFrame(1,1,1,0,0,0);
    renderer.drawMaskedTinted(opaque,pixel,partial,pixel,128,64,255,128);
    const auto silhouette=renderer.pixels();
    if(silhouette[0]!=32 || silhouette[1]!=16 || silhouette[2]!=64)
        throw std::runtime_error("Alpha-only occlusion silhouettes must retain their tint");
    renderer.destroyTexture(color);renderer.destroyTexture(opaque);renderer.destroyTexture(partial);
}

void checkPreferences(swgb::Renderer &renderer,const std::string &root) {
    const auto directory=std::filesystem::temp_directory_path()/
        ("galactic-genie-preferences-"+std::to_string(SDL_GetPerformanceCounter()));
    if(!std::filesystem::create_directory(directory)) throw std::runtime_error("Cannot create settings test directory");
    const auto path=directory/"settings.txt";
    auto require=[](bool ok) {if(!ok) throw std::runtime_error("Preferences self-check failed");};
    desktop::Preferences settings{30,80,7,8,25,true},loaded;std::string error;
    require(!desktop::readPreferences(path,loaded));
    settings.campaignDifficulty=2;settings.completedMissions[5]=4;
    require(desktop::writePreferences(path,settings,error) && desktop::readPreferences(path,loaded));
    require(loaded.campaignDifficulty==2 && loaded.completedMissions==settings.completedMissions);
    require(loaded.music==30 && loaded.effects==80 && loaded.humanCiv==7 && loaded.aiCiv==8 && loaded.population==25 && loaded.explored);
    {std::ofstream file(path);file<<"1 30 80 7 8 25 1\n";}
    require(desktop::readPreferences(path,loaded) && !loaded.conquest && loaded.explored);
    {std::ofstream file(path);file<<"2 30 80 7 8 25 1 1\n";}
    require(desktop::readPreferences(path,loaded) && loaded.conquest && loaded.campaignDifficulty==3 &&
            loaded.completedMissions==std::array<int,8>{});
    // A prior temporary file belongs to its creator, even after a crash.
    const auto pending=directory/"settings.txt.tmp";
    {std::ofstream file(pending);file<<"prior data";}
    require(loaded.scrollDelay==swgb::CameraScroll::normal);
    {std::ofstream file(path);file<<"3 30 80 7 8 25 1 1 2 0 0 0 0 0 4 0 0\n";}
    require(desktop::readPreferences(path,loaded) && loaded.scrollDelay==swgb::CameraScroll::normal &&
            loaded.completedMissions==settings.completedMissions);
    require(loaded.matchSize==0 && loaded.audioTaunts);
    settings.audioTaunts=false;
    require(desktop::writePreferences(path,settings,error,desktop::ProfileUpdate::Options));
    require(desktop::readPreferences(path,loaded) && !loaded.audioTaunts && loaded.matchSize==0);
    require(!loaded.oneClickGarrison);
    settings.oneClickGarrison=true;
    require(desktop::writePreferences(path,settings,error,desktop::ProfileUpdate::Options));
    require(desktop::readPreferences(path,loaded) && loaded.oneClickGarrison && !loaded.audioTaunts);
    require(!loaded.friendOrEnemyColors);
    settings.friendOrEnemyColors=true;
    require(desktop::writePreferences(path,settings,error,desktop::ProfileUpdate::Options));
    require(desktop::readPreferences(path,loaded) && loaded.friendOrEnemyColors && loaded.oneClickGarrison && !loaded.audioTaunts);
    require(loaded.twoButtonMouse);
    settings.twoButtonMouse=false;
    require(desktop::writePreferences(path,settings,error,desktop::ProfileUpdate::Options));
    require(desktop::readPreferences(path,loaded) && !loaded.twoButtonMouse && loaded.friendOrEnemyColors);
    require(loaded.terrainDetail==3);
    for(int detail:{0,2,3}) {
        settings.terrainDetail=detail;
        require(desktop::writePreferences(path,settings,error,desktop::ProfileUpdate::Options));
        require(desktop::readPreferences(path,loaded) && loaded.terrainDetail==detail && !loaded.twoButtonMouse);
    }
    using Keys=desktop::Hotkeys;
    require(loaded.hotkeys.keys==Keys::defaults);
    require(settings.hotkeys.assign(Keys::Heal,'b') && settings.hotkeys.keys[Keys::Build]==0);
    require(settings.hotkeys.assign(Keys::Technology,Keys::ctrl+'k'));
    require(!settings.hotkeys.assign(Keys::Left,Keys::ctrl+'k'));
    require(!settings.hotkeys.assign(Keys::Chat,Keys::function+10));
    require(desktop::writePreferences(path,settings,error,desktop::ProfileUpdate::Options));
    require(desktop::readPreferences(path,loaded) && loaded.hotkeys.keys==settings.hotkeys.keys);
    require(desktop::matchKey(loaded.hotkeys,desktop::hotkeySymbol('b')).sym==SDLK_y);
    require(desktop::matchKey(loaded.hotkeys,desktop::hotkeySymbol('y')).sym==SDLK_UNKNOWN);
    require(desktop::matchKey(loaded.hotkeys,desktop::hotkeySymbol(Keys::ctrl+'k')).sym==SDLK_F2);
    require(settings.hotkeys.assign(Keys::Left,'t') && !settings.hotkeys.keys[Keys::Chat]);
    require(settings.hotkeys.assign(Keys::Chat,Keys::alt+'t') && !settings.hotkeys.keys[Keys::Left]);
    require(settings.hotkeys.assign(Keys::Right,'k') && !settings.hotkeys.keys[Keys::Technology]);
    std::array<Uint8,SDL_NUM_SCANCODES> heldKeys{};
    heldKeys[SDL_GetScancodeFromKey(SDLK_k)]=1;
    require(desktop::scrollHeld(settings.hotkeys,Keys::Right,heldKeys.data()));
    require(!desktop::scrollHeld(settings.hotkeys,Keys::Left,heldKeys.data()));
    require(settings.hotkeys.assign(Keys::Stop,Keys::ctrl+'x'));
    require(desktop::writePreferences(path,settings,error,desktop::ProfileUpdate::Options));
    require(desktop::readPreferences(path,loaded) && loaded.hotkeys.keys==settings.hotkeys.keys);
    require(desktop::matchKey(loaded.hotkeys,desktop::hotkeySymbol(Keys::ctrl+'x')).sym==SDLK_s);
    // Profiles before v17 may own either chord in a contextual grid.
    Keys legacyGrid;
    legacyGrid.keys[Keys::TrainScout]=Keys::function+4;
    legacyGrid.keys[Keys::PlaceAqua]=Keys::alt+'f';
    legacyGrid.migrateOldBindings(Keys::countForVersion(16));
    require(legacyGrid.valid() && !legacyGrid.keys[Keys::Statistics] && !legacyGrid.keys[Keys::Flare]);
    require(desktop::matchKey(legacyGrid,desktop::hotkeySymbol(Keys::function+4)).sym==SDLK_UNKNOWN);
    require(desktop::matchKey(legacyGrid,desktop::hotkeySymbol(Keys::alt+'f')).sym==SDLK_UNKNOWN);
    Keys panelKeys;
    require(panelKeys.assign(Keys::Statistics,Keys::ctrl+'k') && panelKeys.assign(Keys::Flare,Keys::alt+'j'));
    require(panelKeys.profileVersion()==17 && panelKeys.valid());
    require(desktop::matchKey(panelKeys,desktop::hotkeySymbol(Keys::ctrl+'k')).sym==SDLK_F4);
    require(desktop::hotkeyCode(desktop::matchKey(panelKeys,desktop::hotkeySymbol(Keys::alt+'j')))==Keys::alt+'f');
    auto panelProfile=settings;
    panelProfile.hotkeys=panelKeys;
    require(desktop::writePreferences(path,panelProfile,error,desktop::ProfileUpdate::Options));
    require(desktop::readPreferences(path,loaded) && loaded.hotkeys.keys==panelKeys.keys);
    Keys previous=panelKeys;
    previous.keys[Keys::TrainScout]=Keys::function+11;
    previous.migrateOldBindings(Keys::countForVersion(17));
    require(previous.valid() && !previous.keys[Keys::GameClock]);
    require(desktop::matchKey(previous,desktop::hotkeySymbol(Keys::function+11)).sym==SDLK_UNKNOWN);
    require(panelProfile.hotkeys.assign(Keys::GameClock,Keys::alt+'k'));
    require(panelProfile.hotkeys.profileVersion()==18);
    require(desktop::writePreferences(path,panelProfile,error,desktop::ProfileUpdate::Options));
    require(desktop::readPreferences(path,loaded) && loaded.hotkeys.keys==panelProfile.hotkeys.keys);
    require(desktop::matchKey(loaded.hotkeys,desktop::hotkeySymbol(Keys::alt+'k')).sym==SDLK_F11);
    Keys previousClock=loaded.hotkeys;
    previousClock.keys[Keys::TrainScout]='h';
    previousClock.migrateOldBindings(Keys::countForVersion(18));
    require(previousClock.valid() && !previousClock.keys[Keys::FindCenter]);
    require(desktop::matchKey(previousClock,desktop::hotkeySymbol('h')).sym==SDLK_UNKNOWN);
    require(panelProfile.hotkeys.assign(Keys::FindCenter,Keys::ctrl+'u'));
    require(panelProfile.hotkeys.profileVersion()==19);
    require(desktop::writePreferences(path,panelProfile,error,desktop::ProfileUpdate::Options));
    require(desktop::readPreferences(path,loaded) && loaded.hotkeys.keys==panelProfile.hotkeys.keys);
    require(desktop::matchKey(loaded.hotkeys,desktop::hotkeySymbol(Keys::ctrl+'u')).sym==SDLK_h);
    Keys oldBuilding;
    oldBuilding.keys[Keys::Stop]=Keys::ctrl+'s';
    oldBuilding.migrateOldBindings(Keys::countForVersion(19));
    require(oldBuilding.valid() && !oldBuilding.keys[Keys::FindSpaceport]);
    require(desktop::matchKey(oldBuilding,desktop::hotkeySymbol(Keys::ctrl+'s')).sym==SDLK_s);
    require(desktop::extraButtonCode(SDL_BUTTON_X1)==Keys::extra1 &&
            desktop::extraButtonCode(SDL_BUTTON_X2)==Keys::extra2 && desktop::extraButtonCode(SDL_BUTTON_LEFT)<0);
    require(panelProfile.hotkeys.assign(Keys::CenterAlternate,Keys::extra2) &&
            !panelProfile.hotkeys.keys[Keys::WorkerAlternate] && !panelProfile.hotkeys.assign(Keys::Stop,Keys::extra1));
    require(panelProfile.hotkeys.assign(Keys::WorkerAlternate,Keys::ctrl+'i'));
    require(panelProfile.hotkeys.profileVersion()==20 && panelProfile.hotkeys.valid());
    require(desktop::writePreferences(path,panelProfile,error,desktop::ProfileUpdate::Options));
    require(desktop::readPreferences(path,loaded) && loaded.hotkeys.keys==panelProfile.hotkeys.keys);
    require(desktop::matchKey(loaded.hotkeys,desktop::hotkeySymbol(Keys::ctrl+'i')).sym==SDLK_PERIOD);
    Keys oldMap;
    oldMap.keys[Keys::TrainScout]=Keys::alt+'c';
    oldMap.migrateOldBindings(Keys::countForVersion(20));
    require(oldMap.valid() && !oldMap.keys[Keys::MapCombat]);
    require(desktop::matchKey(oldMap,desktop::hotkeySymbol(Keys::alt+'c')).sym==SDLK_UNKNOWN);
    require(panelProfile.hotkeys.assign(Keys::MapTerrain,Keys::ctrl+'l'));
    require(panelProfile.hotkeys.profileVersion()==21 && panelProfile.hotkeys.valid());
    require(desktop::writePreferences(path,panelProfile,error,desktop::ProfileUpdate::Options));
    require(desktop::readPreferences(path,loaded) && loaded.hotkeys.keys==panelProfile.hotkeys.keys);
    require(desktop::hotkeyCode(desktop::matchKey(loaded.hotkeys,desktop::hotkeySymbol(Keys::ctrl+'l')))==Keys::alt+'m');
    require(panelProfile.hotkeys.assign(Keys::PauseGame,Keys::alt+'p'));
    require(panelProfile.hotkeys.assign(Keys::SpeedUp,Keys::ctrl+'k'));
    require(panelProfile.hotkeys.profileVersion()==22 && panelProfile.hotkeys.valid());
    require(desktop::writePreferences(path,panelProfile,error,desktop::ProfileUpdate::Options));
    require(desktop::readPreferences(path,loaded) && loaded.hotkeys.keys==panelProfile.hotkeys.keys);
    require(desktop::matchKey(loaded.hotkeys,desktop::hotkeySymbol(Keys::function+3)).sym==SDLK_UNKNOWN);
    require(desktop::matchKey(loaded.hotkeys,desktop::hotkeySymbol(Keys::alt+'p')).sym==SDLK_F3);
    require(desktop::matchKey(loaded.hotkeys,desktop::hotkeySymbol(Keys::keypadPlus)).sym==SDLK_UNKNOWN);
    require(desktop::matchKey(loaded.hotkeys,desktop::hotkeySymbol(Keys::ctrl+'k')).sym==SDLK_KP_PLUS);
    Keys earlier;
    earlier.keys[Keys::TrainScout]=Keys::function+12;
    earlier.keys[Keys::Heal]=Keys::alt+'o';
    earlier.migrateOldBindings(Keys::countForVersion(22));
    require(earlier.valid() && !earlier.keys[Keys::SaveGame] && !earlier.keys[Keys::Objectives]);
    require(panelProfile.hotkeys.assign(Keys::SaveGame,Keys::ctrl+'u'));
    require(panelProfile.hotkeys.assign(Keys::Objectives,Keys::alt+'i'));
    require(panelProfile.hotkeys.profileVersion()==23 && panelProfile.hotkeys.valid());
    require(desktop::writePreferences(path,panelProfile,error,desktop::ProfileUpdate::Options));
    require(desktop::readPreferences(path,loaded) && loaded.hotkeys.keys==panelProfile.hotkeys.keys);
    require(desktop::hotkeyCode(desktop::matchKey(loaded.hotkeys,desktop::hotkeySymbol(Keys::alt+'i')))==Keys::alt+'o');
    require(loaded.hotkeys.keys[Keys::SendChat]==SDLK_RETURN);
    require(panelProfile.hotkeys.assign(Keys::SendChat,Keys::ctrl+'j'));
    require(panelProfile.hotkeys.profileVersion()==24 && panelProfile.hotkeys.valid());
    require(desktop::writePreferences(path,panelProfile,error,desktop::ProfileUpdate::Options));
    require(desktop::readPreferences(path,loaded) && loaded.hotkeys.keys==panelProfile.hotkeys.keys);
    require(desktop::matchKey(loaded.hotkeys,desktop::hotkeySymbol(SDLK_RETURN)).sym==SDLK_UNKNOWN);
    require(desktop::matchKey(loaded.hotkeys,desktop::hotkeySymbol(Keys::ctrl+'j')).sym==SDLK_RETURN);
    require(loaded.hotkeys.keys[Keys::ReviewOlder]==Keys::pageUp);
    require(panelProfile.hotkeys.assign(Keys::ReviewOlder,Keys::alt+'j'));
    require(panelProfile.hotkeys.profileVersion()==25 && panelProfile.hotkeys.valid());
    require(desktop::writePreferences(path,panelProfile,error,desktop::ProfileUpdate::Options));
    require(desktop::readPreferences(path,loaded) && loaded.hotkeys.keys==panelProfile.hotkeys.keys);
    require(desktop::matchKey(loaded.hotkeys,desktop::hotkeySymbol(Keys::pageUp)).sym==SDLK_UNKNOWN);
    require(desktop::matchKey(loaded.hotkeys,desktop::hotkeySymbol(Keys::alt+'j')).sym==SDLK_PAGEUP);
    require(loaded.hotkeys.keys[Keys::Notification]==Keys::home &&
            loaded.hotkeys.keys[Keys::NotificationAlternate]==desktop::extraButtonCode(SDL_BUTTON_MIDDLE));
    require(panelProfile.hotkeys.assign(Keys::NotificationAlternate,Keys::alt+'l'));
    require(panelProfile.hotkeys.profileVersion()==26 && panelProfile.hotkeys.valid());
    require(desktop::writePreferences(path,panelProfile,error,desktop::ProfileUpdate::Options));
    require(desktop::readPreferences(path,loaded) && loaded.hotkeys.keys==panelProfile.hotkeys.keys);
    require(desktop::matchKey(loaded.hotkeys,desktop::hotkeySymbol(Keys::alt+'l')).sym==SDLK_HOME);
    require(loaded.hotkeys.keys[Keys::FindTurret]==(Keys::ctrl+'v') && loaded.hotkeys.keys[Keys::JumpGather]=='j');
    require(panelProfile.hotkeys.assign(Keys::JumpGather,Keys::alt+'x'));
    require(panelProfile.hotkeys.profileVersion()==27 && panelProfile.hotkeys.valid());
    require(desktop::writePreferences(path,panelProfile,error,desktop::ProfileUpdate::Options));
    require(desktop::readPreferences(path,loaded) && loaded.hotkeys.keys==panelProfile.hotkeys.keys);
    require(desktop::matchKey(loaded.hotkeys,desktop::hotkeySymbol(Keys::alt+'x')).sym==SDLK_j);
    require(loaded.hotkeys.keys[Keys::PreviousView]==SDLK_BACKSPACE);
    require(panelProfile.hotkeys.assign(Keys::PreviousView,Keys::alt+'z'));
    require(panelProfile.hotkeys.profileVersion()==28 && panelProfile.hotkeys.valid());
    require(desktop::writePreferences(path,panelProfile,error,desktop::ProfileUpdate::Options));
    require(desktop::readPreferences(path,loaded) && loaded.hotkeys.keys==panelProfile.hotkeys.keys);
    require(desktop::matchKey(loaded.hotkeys,desktop::hotkeySymbol(Keys::alt+'z')).sym==SDLK_BACKSPACE);
    require(loaded.hotkeys.resourceShortcut(desktop::hotkeyCode(desktop::hotkeySymbol(SDLK_COLON))));
    SDL_Keysym punctuation{};
    punctuation.scancode=SDL_SCANCODE_PERIOD;
    punctuation.sym=SDLK_SEMICOLON;
    require(desktop::matchKey(Keys{},punctuation).sym==SDLK_PERIOD);
    punctuation.scancode=SDL_SCANCODE_SEMICOLON;
    require(desktop::hotkeyCode(punctuation)==SDLK_SEMICOLON);
    punctuation.scancode=SDL_SCANCODE_SLASH;
    punctuation.sym=SDLK_SLASH;
    require(Keys{}.resourceShortcut(desktop::hotkeyCode(punctuation)));
    punctuation.mod=KMOD_SHIFT;
    require(!Keys{}.resourceShortcut(desktop::hotkeyCode(punctuation)));
    require(!loaded.hotkeys.resourceShortcut(0) && !loaded.hotkeys.resourceShortcut(-1));
    require(panelProfile.hotkeys.assign(Keys::MilitaryAlternate,Keys::alt+'u'));
    require(panelProfile.hotkeys.assign(Keys::FindResource,Keys::ctrl+'z'));
    require(panelProfile.hotkeys.assign(Keys::ResourceAlternate,Keys::extra1));
    require(panelProfile.hotkeys.profileVersion()==29 && panelProfile.hotkeys.valid());
    require(desktop::writePreferences(path,panelProfile,error,desktop::ProfileUpdate::Options));
    require(desktop::readPreferences(path,loaded) && loaded.hotkeys.keys==panelProfile.hotkeys.keys);
    require(desktop::matchKey(loaded.hotkeys,desktop::hotkeySymbol(Keys::alt+'u')).sym==SDLK_COMMA);
    require(loaded.hotkeys.resourceShortcut(Keys::ctrl+'z') && loaded.hotkeys.resourceShortcut(Keys::extra1));
    require(loaded.hotkeys.keys[Keys::TrainPadawan]=='a' && loaded.hotkeys.keys[Keys::TrainMaster]=='s' &&
            loaded.hotkeys.keys[Keys::TrainFreighter]=='a');
    require(panelProfile.hotkeys.assign(Keys::TrainMaster,'k') && panelProfile.hotkeys.profileVersion()==30);
    require(desktop::writePreferences(path,panelProfile,error,desktop::ProfileUpdate::Options));
    require(desktop::readPreferences(path,loaded) && loaded.hotkeys.keys==panelProfile.hotkeys.keys);
    require(loaded.hotkeys.keys[Keys::StandGround]=='m' && loaded.hotkeys.keys[Keys::Guard]=='x');
    require(panelProfile.hotkeys.assign(Keys::StandGround,Keys::alt+'k') && panelProfile.hotkeys.profileVersion()==31);
    require(desktop::writePreferences(path,panelProfile,error,desktop::ProfileUpdate::Options));
    require(desktop::readPreferences(path,loaded) && loaded.hotkeys.keys==panelProfile.hotkeys.keys);
    require(loaded.hotkeys.keys[Keys::QueueFarm]=='f' && loaded.hotkeys.keys[Keys::TrainAirCruiser]=='f');
    require(panelProfile.hotkeys.assign(Keys::QueueFarm,'s') && panelProfile.hotkeys.keys[Keys::TrainCannon]=='s' &&
            panelProfile.hotkeys.profileVersion()==32);
    require(desktop::writePreferences(path,panelProfile,error,desktop::ProfileUpdate::Options));
    require(desktop::readPreferences(path,loaded) && loaded.hotkeys.keys==panelProfile.hotkeys.keys);
    require(loaded.hotkeys.keys[Keys::SaveChapter]==Keys::function+9);
    require(!Keys::contextual(Keys::SaveChapter) && Keys::page(Keys::SaveChapter)==0);
    require(panelProfile.hotkeys.assign(Keys::SaveChapter,Keys::ctrl+'u') &&
            panelProfile.hotkeys.profileVersion()==33);
    require(desktop::writePreferences(path,panelProfile,error,desktop::ProfileUpdate::Options));
    require(desktop::readPreferences(path,loaded) && loaded.hotkeys.keys==panelProfile.hotkeys.keys);
    require(!desktop::matchKey(loaded.hotkeys,desktop::hotkeySymbol(Keys::ctrl+'u')).sym);
    // F9 was available to older profiles. Migration preserves the user's binding.
    Keys legacyChapter;
    legacyChapter.keys[Keys::Heal]=Keys::function+9;
    legacyChapter.migrateOldBindings(Keys::countForVersion(32));
    require(legacyChapter.valid() && !legacyChapter.keys[Keys::SaveChapter] &&
            legacyChapter.keys[Keys::Heal]==Keys::function+9);
    // A v11 user could already have claimed S for another command.
    std::ostringstream old;
    old<<"100 100 1 3 75 0 1 3 0 0 0 0 0 0 0 0 84 0 1 0 0 1 3";
    for(int i=0;i<Keys::countForVersion(11);++i)old<<' '<<(i==Keys::Heal?'s':Keys::defaults[i]);
    std::istringstream legacyKeys(old.str());
    require(desktop::parsePreferences(legacyKeys,11,loaded));
    require(loaded.hotkeys.keys[Keys::Stop]==0 && loaded.hotkeys.keys[Keys::Heal]=='s' && loaded.hotkeys.valid());
    std::istringstream truncatedKeys(old.str());
    require(!desktop::parsePreferences(truncatedKeys,12,loaded));
    settings.hotkeys={};
    require(settings.hotkeys.keys[Keys::Alarm]==settings.hotkeys.keys[Keys::Build]);
    require(settings.hotkeys.assign(Keys::Alarm,'s') && !settings.hotkeys.keys[Keys::TrainMedic] &&
            settings.hotkeys.keys[Keys::Stop]=='s' && settings.hotkeys.profileVersion()==13);
    require(desktop::writePreferences(path,settings,error,desktop::ProfileUpdate::Options));
    require(desktop::readPreferences(path,loaded) && loaded.hotkeys.keys==settings.hotkeys.keys);
    require(settings.hotkeys.assign(Keys::Alarm,'i') && !settings.hotkeys.keys[Keys::Rally]);
    settings.hotkeys={};
    require(settings.hotkeys.assign(Keys::PlacePrefab,'w') && !settings.hotkeys.keys[Keys::PlaceFood] &&
            settings.hotkeys.keys[Keys::PlaceShipyard]=='w' && settings.hotkeys.keys[Keys::ReturnToWork]=='w');
    require(settings.hotkeys.profileVersion()==14 && desktop::writePreferences(path,settings,error,desktop::ProfileUpdate::Options));
    require(desktop::readPreferences(path,loaded) && loaded.hotkeys.keys==settings.hotkeys.keys);
    settings.hotkeys={};
    require(settings.hotkeys.assign(Keys::TrainFighter,'s') && !settings.hotkeys.keys[Keys::TrainBomber] &&
            settings.hotkeys.keys[Keys::TrainArtillery]=='s' && settings.hotkeys.keys[Keys::TrainMedic]=='s');
    require(settings.hotkeys.profileVersion()==15 && desktop::writePreferences(path,settings,error,desktop::ProfileUpdate::Options));
    require(desktop::readPreferences(path,loaded) && loaded.hotkeys.keys==settings.hotkeys.keys);
    settings.hotkeys={};
    require(settings.hotkeys.assign(Keys::MoreBuildings,'g') && !settings.hotkeys.keys[Keys::PlaceAqua] &&
            settings.hotkeys.keys[Keys::Garrison]=='g' && settings.hotkeys.profileVersion()==16);
    require(desktop::writePreferences(path,settings,error,desktop::ProfileUpdate::Options));
    require(desktop::readPreferences(path,loaded) && loaded.hotkeys.keys==settings.hotkeys.keys);
    settings.hotkeys={};
    settings.twoButtonMouse=true;
    settings.friendOrEnemyColors=false;
    settings.oneClickGarrison=false;
    settings.audioTaunts=true;
    require(desktop::writePreferences(path,settings,error,desktop::ProfileUpdate::Skirmish));
    require(desktop::readPreferences(path,loaded) && !loaded.audioTaunts);
    for(int mode=1;mode<int(desktop::matchSizes.size());++mode) {
        settings.matchSize=mode;
        require(desktop::writePreferences(path,settings,error,desktop::ProfileUpdate::Options));
        require(desktop::readPreferences(path,loaded) && loaded.matchSize==mode && loaded.audioTaunts && !loaded.oneClickGarrison && !loaded.friendOrEnemyColors && loaded.twoButtonMouse);
    }
    settings.matchSize=0;
    settings.scrollDelay=42;
    settings.music=60;require(desktop::writePreferences(path,settings,error));
    require(desktop::readPreferences(path,loaded) && loaded.music==60 && loaded.scrollDelay==42);
    {std::ifstream file(pending);std::string line;std::getline(file,line);require(line=="prior data");}
    std::filesystem::remove(pending);
    // Failing the final rename must clean up only our own pending file.
    const auto occupied=directory/"occupied";
    require(std::filesystem::create_directory(occupied));
    require(!desktop::publishPreferences(occupied,settings,error));
    require(std::filesystem::is_directory(occupied) && !std::filesystem::exists(directory/"occupied.tmp"));
    std::filesystem::remove(occupied);
    auto olderSession=settings;
    olderSession.completedMissions.fill(0);
    olderSession.completedMissions[2]=1;
    require(desktop::writePreferences(path,olderSession,error) && desktop::readPreferences(path,loaded));
    require(loaded.completedMissions[2]==1 && loaded.completedMissions[5]==4);
    auto victory=olderSession;
    victory.scrollDelay=105;victory.music=20;victory.campaignDifficulty=1;victory.completedMissions[2]=2;
    require(desktop::writePreferences(path,victory,error,desktop::ProfileUpdate::Progress));
    require(desktop::readPreferences(path,loaded) && loaded.completedMissions[2]==2 &&
            loaded.completedMissions[5]==4 && loaded.music==60 && loaded.scrollDelay==42 && loaded.campaignDifficulty==2);
    auto stale=victory;
    stale.effects=15;stale.humanCiv=2;stale.aiCiv=4;
    stale.population=125;stale.explored=false;stale.conquest=false;
    require(desktop::writePreferences(path,stale,error,desktop::ProfileUpdate::Campaign));
    require(desktop::readPreferences(path,loaded) && loaded.campaignDifficulty==1 &&
            loaded.music==60 && loaded.scrollDelay==42 && loaded.population==25);
    stale.campaignDifficulty=3;
    require(desktop::writePreferences(path,stale,error,desktop::ProfileUpdate::Skirmish));
    require(desktop::readPreferences(path,loaded) && loaded.campaignDifficulty==1 &&
            loaded.music==60 && loaded.scrollDelay==42 && loaded.population==125 &&
            loaded.humanCiv==2 && loaded.aiCiv==4 && !loaded.conquest && !loaded.explored);
    stale.population=150;
    require(desktop::writePreferences(path,stale,error,desktop::ProfileUpdate::Options));
    require(desktop::readPreferences(path,loaded) && loaded.campaignDifficulty==1 &&
            loaded.music==20 && loaded.effects==15 && loaded.scrollDelay==105 &&
            loaded.population==125 && loaded.completedMissions[2]==2 && loaded.completedMissions[5]==4);
    std::array<std::thread,8> writers;
    std::array<bool,8> wrote{};
    for (size_t i=0; i<writers.size(); ++i) {
        writers[i]=std::thread([&,i] {
            auto session=settings;
            session.completedMissions[i]=5;
            std::string failure;
            wrote[i]=desktop::writePreferences(path,session,failure);
        });
    }
    for (auto &writer:writers) writer.join();
    require(std::all_of(wrote.begin(),wrote.end(),[](bool ok){return ok;}));
    require(desktop::readPreferences(path,loaded));
    require(std::all_of(loaded.completedMissions.begin(),loaded.completedMissions.end(),[](int count){return count==5;}));
    // A truncated profile must not lose unlocks when a stale window saves options.
    desktop::Preferences recovered;
    const auto backup=desktop::preferencesBackup(path);
    require(desktop::readPreferences(backup,recovered) && recovered.completedMissions==loaded.completedMissions);
    {std::ofstream file(path);file<<"3 100 100 1";}
    require(desktop::loadPreferences(path,recovered)==desktop::PreferencesState::Recovered &&
            recovered.completedMissions==loaded.completedMissions);
    require(desktop::writePreferences(path,olderSession,error));
    require(desktop::loadPreferences(path,recovered)==desktop::PreferencesState::Loaded &&
            recovered.completedMissions==loaded.completedMissions);
    settings.population=0;require(!desktop::writePreferences(path,settings,error));
    require(desktop::readPreferences(path,loaded) && loaded.population==25);
    for(const char *bad:{"5 30 80 7 8 25 1 1 2 0 0 0 0 0 4 0 0 84 4", "4 30 80 7 8 25 1 1 2 0 0 0 0 0 4 0 0", "4 30 80 7 8 25 1 1 2 0 0 0 0 0 4 0 0 9",
                        "4 30 80 7 8 25 1 1 2 0 0 0 0 0 4 0 0 110", "3 30 80 7 8 25 1 1 3 0 0", "3 30 80 7 8 25 1 1 3 0 0 0 0 0 0 13 0", "", "1 30 80", "2 30 80 7 8 25 1", "1 101 80 7 8 25 1",
                        "1 30 80 0 8 25 1", "1 30 80 7 9 25 1", "1 30 80 7 8 26 1",
                        "6 30 80 7 8 25 1 1 2 0 0 0 0 0 4 0 0 84 1 2", "1 30 80 7 8 25 2", "1 30 80 7 8 25 1 junk"}) {
        {std::ofstream file(path);file<<bad;}
        loaded=desktop::Preferences{};
        require(!desktop::readPreferences(path,loaded) && loaded.music==100 && loaded.humanCiv==1);
    }
    require(!desktop::writePreferences(directory/"missing"/"settings.txt",desktop::Preferences{},error));
    {std::ofstream file(path);file<<"34 future profile";}
    require(desktop::loadPreferences(path,loaded)==desktop::PreferencesState::Invalid &&
            !desktop::writePreferences(path,olderSession,error));
    {std::ifstream file(path);std::string line;std::getline(file,line);require(line=="34 future profile");}
    {std::ofstream file(path);}
    require(desktop::loadPreferences(path,loaded)==desktop::PreferencesState::Recovered &&
            loaded.completedMissions==recovered.completedMissions);
    std::filesystem::remove(path);
    require(desktop::loadPreferences(path,loaded)==desktop::PreferencesState::Missing);
    std::filesystem::remove(backup);
    {std::ofstream file(path);file<<"3 100";}
    require(!desktop::writePreferences(path,olderSession,error));
    {std::ifstream file(path);std::string line;std::getline(file,line);require(line=="3 100");}
    std::filesystem::remove(path);
    // Simulate another window winning missions after this menu was created.
    desktop::Preferences local,other;
    local.music=40;local.completedMissions[4]=3;
    desktop::Menu menu(renderer,root,local);
    menu.setProgressPath(path);
    auto key=[&](int k) {
        SDL_Event e{};e.type=SDL_KEYDOWN;e.key.keysym.sym=k;menu.event(e,false);
    };
    SDL_Event gained{};gained.type=SDL_WINDOWEVENT;gained.window.event=SDL_WINDOWEVENT_FOCUS_GAINED;
    menu.main();key(SDLK_RETURN);key(SDLK_DOWN);key(SDLK_RETURN);
    require(menu.screen()==desktop::Screen::Campaigns && !menu.buttons(false).at(1).enabled);
    other.completedMissions[6]=7;
    require(desktop::writePreferences(path,other,error));
    menu.event(gained,false);
    require(menu.buttons(false).at(1).enabled);
    other.completedMissions[7]=2;
    require(desktop::writePreferences(path,other,error));
    key(SDLK_DOWN);key(SDLK_RETURN);
    require(menu.screen()==desktop::Screen::Missions && menu.buttons(false).size()==6);
    key(SDLK_DOWN); // Back, immediately after the newest available card.
    other.completedMissions[7]=4;
    require(desktop::writePreferences(path,other,error));
    {std::ofstream file(path);file<<"3 100";}
    menu.event(gained,false);
    require(menu.buttons(false).size()==8 && menu.musicVolume()==40 &&
            menu.preferences().completedMissions[4]==3);
    key(SDLK_RETURN);
    require(menu.screen()==desktop::Screen::Campaigns);
    std::filesystem::remove(backup);
    std::filesystem::remove(path);std::filesystem::remove(path.string()+".lock");std::filesystem::remove(directory);
    std::fprintf(stderr,"PREFERENCES PASS: round trip, concurrent unlocks, recovery, future version and write failures\n");
}

void presentPixels(SDL_Surface &surface,const std::vector<uint8_t> &pixels,int width,int height) {
    if (pixels.size()!=size_t(width)*height*4) throw std::runtime_error("Unexpected framebuffer size");
    if (surface.w==width && surface.h==height) {
        if (SDL_LockSurface(&surface)!=0) throw std::runtime_error(SDL_GetError());
        const int result=SDL_ConvertPixels(width,height,SDL_PIXELFORMAT_RGBA32,pixels.data(),width*4,
                                           surface.format->format,surface.pixels,surface.pitch);
        SDL_UnlockSurface(&surface);
        if (result!=0) throw std::runtime_error(SDL_GetError());
        return;
    }
    // A window surface can have a different pixel size during a resize or on a high-density display.
    std::unique_ptr<SDL_Surface,decltype(&SDL_FreeSurface)> source(
        SDL_CreateRGBSurfaceWithFormatFrom(const_cast<uint8_t *>(pixels.data()),width,height,32,width*4,
                                           SDL_PIXELFORMAT_RGBA32),SDL_FreeSurface);
    if (!source || SDL_SetSurfaceBlendMode(source.get(),SDL_BLENDMODE_NONE)!=0 ||
        SDL_BlitScaled(source.get(),nullptr,&surface,nullptr)!=0) throw std::runtime_error(SDL_GetError());
}

int buildingJump(const SDL_Keysym &key) {
    using Keys=desktop::Hotkeys;
    constexpr int ids[]={16350,16352,16309,16319,16301,16317,16367,
                         16357,16361,16353,16351,16305,16344,16349,16346,16364,16340};
    static_assert(std::size(ids)==Keys::CenterAlternate-Keys::FindAirbase);
    const int code=desktop::hotkeyCode(key);
    if(code==Keys::defaults[Keys::FindTurret])return 16372;
    for(size_t i=0;i<std::size(ids);++i)
        if(code==Keys::defaults[Keys::FindAirbase+i])return ids[i];
    return 0;
}

bool handleStatisticsKey(swgb::Game &game,const SDL_Keysym &key) {
    if(key.sym!=SDLK_F4 || (key.mod & (KMOD_SHIFT|KMOD_GUI|KMOD_CTRL|KMOD_MODE|KMOD_ALT)))return false;
    game.toggleMapStatistics();
    return true;
}

// Use the same HUD hit regions as the mouse so tribute availability,
// paused inspection and replay all follow the ordinary click path.
bool collectPanelKey(swgb::InputState &in,const SDL_Keysym &key,int width,int height,bool advanced=false) {
    if(in.pointerPressed || in.selectPressed || in.commandPressed ||
       in.boxSelectCommit || (key.mod & (KMOD_SHIFT|KMOD_GUI|KMOD_CTRL|KMOD_MODE)))return false;
    const swgb::ClassicHudLayout hud(width,height);
    int y;
    if(key.mod & KMOD_ALT) {
        if(key.sym==SDLK_t)y=hud.chatY;
        else if(key.sym==SDLK_d)y=hud.diplomacyY;
        else if(key.sym==SDLK_o)y=hud.objectivesY;
        else if(advanced) {
            using Map=swgb::ClassicHudLayout;
            int button;
            switch(key.sym) {
            case SDLK_n: button=Map::Normal; break;
            case SDLK_c: button=Map::Combat; break;
            case SDLK_r: button=Map::Economic; break;
            case SDLK_m: button=Map::Terrain; break;
            case SDLK_f: button=Map::Flare; break;
            default: return false;
            }
            const auto c=hud.mapControl(button);
            in.selectPressed=true;
            in.pointerX=hud.x(c.x+c.inset+c.diameter*.5f);
            in.pointerY=hud.y(c.y+c.diameter*.5f);
            return true;
        } else return false;
    } else if(key.sym==SDLK_F1) {
        in.selectPressed=true;
        in.pointerX=hud.x(hud.helpX+hud.helpSize/2);
        in.pointerY=hud.y(hud.helpY+hud.helpSize/2);
        return true;
    } else if(key.sym==SDLK_RETURN)y=hud.chatY;
    else if(key.sym==SDLK_F2)y=hud.treeY;
    else return false;
    in.selectPressed=true;
    in.pointerX=hud.x(hud.sideX+25);
    in.pointerY=hud.y(y+9);
    return true;
}

// A key can be shared by multiple producers and worker pages. Build the
// visible grid just once and only dispatch an action offered by that grid.
bool collectContextKey(swgb::Game &game,swgb::InputState &in,const desktop::Hotkeys &map,
                       SDL_Keysym pressed,int width,int height) {
    using Command=swgb::Game::HudShortcut;
    using Keys=desktop::Hotkeys;
    const auto &commands=desktop::contextCommands;
    static_assert(std::size(commands)==Keys::Statistics-Keys::ReturnToWork+Keys::SaveChapter-Keys::TrainPadawan);
    const int code=desktop::hotkeyCode(pressed);
    if(code<=0)return false;
    Command choices[std::size(commands)];
    size_t count=0;
    for(size_t i=0;i<std::size(commands);++i)
        if(map.keys[Keys::contextSlot(int(i))]==code)choices[count++]=commands[i];
    if(!count)return false;
    in.screenW=width;
    in.screenH=height;
    return game.collectHudShortcuts(choices,count,in);
}

// F1 normally toggles help, but can also be explicitly bound to a grid
// action. Only a visible, actionable command takes precedence over help.
bool collectGridOrPanelKey(swgb::Game &game,swgb::InputState &in,const desktop::Hotkeys &keys,
                           SDL_Keysym raw,SDL_Keysym resolved,int width,int height,bool paused) {
    if(!paused && collectContextKey(game,in,keys,raw,width,height))return true;
    return collectPanelKey(in,resolved,width,height,game.advancedMapEnabled());
}

bool collectCommandKey(swgb::Game &game,swgb::InputState &in,const SDL_Keysym &key,int width,int height) {
    using Command=swgb::Game::HudShortcut;
    if(key.mod & (KMOD_GUI|KMOD_MODE|KMOD_CTRL|KMOD_ALT|KMOD_SHIFT))return false;
    Command command;
    switch(key.sym) {
    case SDLK_n: command=Command::DefensePage; break;
    case SDLK_v: command=Command::MilitaryPage; break;
    case SDLK_DELETE: command=Command::DeleteUnit; break;
    case SDLK_t: command=Command::AttackGround; break;
    case SDLK_c: command=Command::Convert; break;
    case SDLK_u: command=Command::Deploy; break;
    case SDLK_g: command=Command::Garrison; break;
    case SDLK_r: command=Command::Repair; break;
    case SDLK_i: command=Command::Rally; break;
    case SDLK_s: command=Command::Stop; break;
    case SDLK_p: command=Command::Pack; break;
    case SDLK_l: command=Command::Unload; break;
    default: return false;
    }
    in.screenW=width;
    in.screenH=height;
    return game.collectHudShortcut(command,in);
}

// The engine paints the installed pointer only over the battlefield.
// Restore SDL's pointer for HUD controls, dialogs and loss of focus.
class WorldCursor {
    bool hidden_=false;
public:
    WorldCursor()=default;
    WorldCursor(const WorldCursor &)=delete;
    WorldCursor &operator=(const WorldCursor &)=delete;
    ~WorldCursor() { sync(false); }
    void sync(bool drawn) {
        if(drawn==hidden_)return;
        if(drawn && SDL_ShowCursor(SDL_QUERY)!=SDL_ENABLE)return;
        if(SDL_ShowCursor(drawn?SDL_DISABLE:SDL_ENABLE)>=0)hidden_=drawn;
    }
};

// A release can be the first event outside the click radius. Missing
// that final displacement can issue a world order in one-button mode.
bool selectionDragEvent(const SDL_Event &event,float startX,float startY) {
    if(event.type==SDL_MOUSEMOTION)
        return std::hypot(event.motion.x-startX,event.motion.y-startY)>5;
    return event.type==SDL_MOUSEBUTTONUP && event.button.button==SDL_BUTTON_LEFT &&
           std::hypot(event.button.x-startX,event.button.y-startY)>5;
}

// A background window can still have mouse focus. Paused matches allow
// inspection, so suppress continuous scrolling only when input focus is lost.
void pollCameraInput(swgb::InputState &input,const desktop::Hotkeys &bindings,
                     Uint32 flags,const Uint8 *keys) {
    const bool active=(flags & SDL_WINDOW_INPUT_FOCUS)!=0;
    input.cursorVisible=active && (flags & SDL_WINDOW_MOUSE_FOCUS);
    const auto scroll=[&](int slot){return active && desktop::scrollHeld(bindings,slot,keys);};
    input.scrollX=scroll(desktop::Hotkeys::Right)-scroll(desktop::Hotkeys::Left);
    input.scrollY=scroll(desktop::Hotkeys::Down)-scroll(desktop::Hotkeys::Up);
}

// SDL may deliver several key-downs before the next simulation update.
void collectMatchKey(swgb::InputState &input,const SDL_Keysym &sym) {
    const auto key=sym.sym;
    if(sym.mod & (KMOD_GUI|KMOD_MODE|KMOD_ALT))return;
    if(key>=SDLK_0 && key<=SDLK_9 && !(sym.mod & KMOD_SHIFT)) {
        input.controlGroup=int(key-SDLK_0);
        input.storeControlGroup=(sym.mod & KMOD_CTRL)!=0;
    }
    // Bound chords have already been translated. Never fall through from
    // an unhandled building shortcut (e.g. Ctrl+B) to the plain command.
    if(sym.mod & KMOD_CTRL)return;
    input.centerSelection |= key==SDLK_SPACE;
    input.healPressed |= key == SDLK_y;
    input.nextIdleWorker |= key == SDLK_PERIOD;
    input.nextIdleMilitary |= key == SDLK_COMMA;
    input.menuBack |= key == SDLK_ESCAPE;
    input.cycleAttackMode |= key == SDLK_TAB || key == SDLK_b;
    input.actionTabLeft |= key == SDLK_q;
    input.actionTabRight |= key == SDLK_e;
    input.toggleDebug |= key == SDLK_m;
    input.menuUp |= key == SDLK_UP; input.menuDown |= key == SDLK_DOWN;
    input.menuLeft |= key == SDLK_LEFT; input.menuRight |= key == SDLK_RIGHT;
    input.menuActivate |= desktop::isEnterKey(key);
}

// The native slots use the installed language table. Keep string storage
// alive for SDL and allow a partial language pack to fall back per label.
struct SaveDialogs {
    SDL_Window *window;
    const swgb::Assets &assets;

    const char *label(int id,const char *fallback) const {
        const auto &text=assets.localizedString(id);
        return text.empty()?fallback:text.c_str();
    }
    // Match the visible Help label, as in the launcher. Some French
    // installations advertise English and Japanese resource locales.
    bool french() const { return assets.localizedString(9205)=="Aide"; }
    void unavailable(bool missingFolder) const {
        const char *message;
        if(missingFolder)
            message=french()?
                "Le dossier du profil est inaccessible. Les paramètres, la progression des campagnes et les parties ne pourront pas être enregistrés.":
                "The profile folder is unavailable. Settings, campaign unlocks and matches cannot be saved.";
        else
            message=french()?
                "Impossible de lire votre profil. Les paramètres et la progression des campagnes ne seront pas enregistrés.":
                "Your profile could not be read. Settings and campaign unlocks will not be saved.";
        SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_WARNING,french()?"Paramètres indisponibles":"Settings unavailable",
                                 message,window);
    }
    void settingsFailure(const std::string &reason) const {
        SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_WARNING,
            french()?"Échec de l’enregistrement des paramètres":"Settings were not saved",reason.c_str(),window);
    }
    bool retryProgress(const std::string &mission,const std::string &reason,bool quitting) const {
        const SDL_MessageBoxButtonData buttons[]={
            {SDL_MESSAGEBOX_BUTTON_ESCAPEKEY_DEFAULT,0,quitting?label(9509,"Quit"):label(4001,"OK")},
            {SDL_MESSAGEBOX_BUTTON_RETURNKEY_DEFAULT,1,label(4005,"Retry")}};
        auto message=mission+"\n"+reason;
        if(quitting)message+=french()?
            "\n\nSi vous quittez maintenant, vous perdrez votre progression non enregistrée dans la campagne.":
            "\n\nQuitting now will lose the unsaved campaign progress.";
        const SDL_MessageBoxData dialog={SDL_MESSAGEBOX_WARNING,window,
            french()?"Progression de la campagne non enregistrée":"Campaign progress was not saved",
            message.c_str(),2,buttons,nullptr};
        int answer=0;
        if(SDL_ShowMessageBox(&dialog,&answer)<0) {
            SDL_ShowSimpleMessageBox(dialog.flags,dialog.title,dialog.message,window);
            return false;
        }
        return answer==1;
    }
    const char *slotLabel(bool campaign) const {
        return campaign?label(11242,"Campaigns"):label(9226,"Standard Game");
    }
    bool replace(bool campaign,const std::string &title,bool &cancelled) const {
        const SDL_MessageBoxButtonData buttons[]={
            {SDL_MESSAGEBOX_BUTTON_ESCAPEKEY_DEFAULT,0,label(4004,"No")},
            {0,1,label(4003,"Yes")}};
        const auto prompt=desktop::saveSlotPrompt(label(9416,"This file already exists. Overwrite it?"),
                                                   title.empty()?slotLabel(campaign):title);
        const SDL_MessageBoxData dialog={SDL_MESSAGEBOX_WARNING,window,
            label(9411,"Save Game"),prompt.c_str(),2,buttons,nullptr};
        int answer=0;
        if(SDL_ShowMessageBox(&dialog,&answer)<0)return false;
        cancelled=answer!=1;
        return !cancelled;
    }
    void saved(bool ok,bool campaign,const std::string &title) const {
        std::string message=label(9411,"Save Game");
        message+=" — ";
        message+=ok?label(4001,"OK"):label(4008,"Error");
        message+="\n";
        message+=title.empty()?slotLabel(campaign):title;
        if(ok) {
            message+="\nF10 → ";
            message+=label(9276,"Load");
        }
        SDL_ShowSimpleMessageBox(ok?SDL_MESSAGEBOX_INFORMATION:SDL_MESSAGEBOX_WARNING,
                                 "Galactic Genie",message.c_str(),window);
    }
    bool confirmRemoval(const std::string &name) const {
        const SDL_MessageBoxButtonData buttons[]={
            {SDL_MESSAGEBOX_BUTTON_ESCAPEKEY_DEFAULT,0,label(4004,"No")},
            {0,1,label(4003,"Yes")}};
        const auto prompt=desktop::saveSlotPrompt(label(9418,"Delete this file?"),name);
        const SDL_MessageBoxData dialog={SDL_MESSAGEBOX_WARNING,window,
            label(9417,"Delete"),prompt.c_str(),2,buttons,nullptr};
        int answer=0;
        return SDL_ShowMessageBox(&dialog,&answer)==0 && answer==1;
    }
    void progress(desktop::Menu &menu,int percent,bool pushed) const {
        std::string status=percent<0?label(1106,"Loading game…"):label(1203,"Loading");
        if(percent>=0)status+=" "+std::to_string(percent)+"%";
        const auto cancel=label(4111,"Cancel (Esc)");
        SDL_SetWindowTitle(window,("Galactic Genie — "+status+" | "+cancel).c_str());
        menu.drawRestoreProgress(status,cancel,percent,pushed);
    }
    void loadError(bool missing) const {
        SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_WARNING,label(9471,"Load"),
            missing?label(9719,"No saved game found."):label(9473,"Cannot load this saved game."),window);
    }
};

bool requestsQuit(const SDL_Event &event) {
    return event.type==SDL_QUIT ||
           (event.type==SDL_WINDOWEVENT && event.window.event==SDL_WINDOWEVENT_CLOSE) ||
           (event.type==SDL_KEYDOWN && event.key.keysym.sym==SDLK_q && (event.key.keysym.mod & KMOD_GUI));
}

enum class RestoreInput { Continue, Cancel, Quit };

// A release left over from the load prompt must not cancel the replay.
// Keep the press across event batches, even when the percentage is unchanged.
struct RestoreControls {
    SDL_Rect cancel{};
    bool armed=false,pushed=false;
    RestoreInput action=RestoreInput::Continue;
    static int SDLCALL filter(void *data,SDL_Event *event) {
        auto &self=*static_cast<RestoreControls *>(data);
        if(requestsQuit(*event)) {
            self.action=RestoreInput::Quit;
            return 0;
        }
        const auto inside=[&](int x,int y) {
            const SDL_Point point{x,y};
            return SDL_PointInRect(&point,&self.cancel);
        };
        if(event->type==SDL_WINDOWEVENT && event->window.event==SDL_WINDOWEVENT_FOCUS_LOST)
            self.pushed=self.armed=false;
        bool stop=event->type==SDL_KEYDOWN && event->key.keysym.sym==SDLK_ESCAPE;
        if(event->type==SDL_MOUSEBUTTONDOWN && event->button.button==SDL_BUTTON_LEFT)
            self.pushed=self.armed=inside(event->button.x,event->button.y);
        if(event->type==SDL_MOUSEMOTION)
            self.pushed=self.armed && inside(event->motion.x,event->motion.y);
        if(event->type==SDL_MOUSEBUTTONUP && event->button.button==SDL_BUTTON_LEFT) {
            stop=self.armed && inside(event->button.x,event->button.y);
            self.pushed=self.armed=false;
        }
        if(stop && self.action!=RestoreInput::Quit)self.action=RestoreInput::Cancel;
        return event->type<SDL_KEYDOWN || event->type>SDL_MOUSEWHEEL;
    }
    RestoreInput poll() {
        SDL_PumpEvents();
        action=RestoreInput::Continue;
        SDL_FilterEvents(filter,this);
        return action;
    }
};

// F8 and F10 are reserved outside the editable bindings. Use the same
// modifier rules in menus and matches, including when Caps Lock is on.
bool fixedFunctionKey(const SDL_Keysym &key,int number) {
    return desktop::hotkeyCode(key)==desktop::Hotkeys::function+number;
}

// Tribute owns Enter and Escape independently of the player's chat binding.
// Do not translate other panel shortcuts into clicks inside the payment grid.
bool collectTributeKey(swgb::InputState &input,const SDL_Keysym &raw,const SDL_Keysym &resolved) {
    if(fixedFunctionKey(resolved,3) || fixedFunctionKey(resolved,8) || fixedFunctionKey(resolved,10))
        return false;
    if(raw.sym==SDLK_ESCAPE)input.menuBack=true;
    else if(desktop::hotkeyCode(raw)==SDLK_RETURN && !input.pointerPressed &&
            !input.selectPressed && !input.commandPressed && !input.boxSelectCommit) {
        input.menuActivate=true;
        // A cursor parked over Cancel must not turn a keyboard confirmation
        // into a mouse cancellation in the journaled input.
        input.pointerX=input.pointerY=-1;
    }
    return true;
}

void checkMatchKeys() {
    for(auto key:{SDLK_RETURN,SDLK_KP_ENTER}) {
        SDL_Keysym raw{};raw.sym=key;
        desktop::Hotkeys map;
        if(desktop::matchKey(map,raw).sym!=SDLK_RETURN)
            throw std::runtime_error("Chat lost Enter");
        map.assign(desktop::Hotkeys::SendChat,desktop::Hotkeys::ctrl+'j');
        for(auto mod:{KMOD_NONE,KMOD_NUM,KMOD_CTRL,KMOD_SHIFT,KMOD_ALT}) {
            raw.mod=mod;
            swgb::InputState input;
            input.pointerX=620;input.pointerY=389;
            const auto resolved=desktop::matchKey(map,raw);
            const bool plain=mod==KMOD_NONE || mod==KMOD_NUM;
            if((plain && resolved.sym!=SDLK_UNKNOWN) || !collectTributeKey(input,raw,resolved) ||
               input.menuActivate!=plain || (plain && input.pointerX>=0))
                throw std::runtime_error("Tribute and chat Enter routing failed");
        }
    }
    for(auto mod:{KMOD_NONE,KMOD_CTRL,KMOD_ALT,KMOD_GUI,KMOD_MODE,KMOD_SHIFT,KMOD_CAPS,KMOD_NUM}) {
        for(int number:{8,10}) {
            auto key=desktop::hotkeySymbol(desktop::Hotkeys::function+number);
            key.mod=mod;
            const bool plain=mod==KMOD_NONE || mod==KMOD_CAPS || mod==KMOD_NUM;
            if(fixedFunctionKey(key,number)!=plain ||
               fixedFunctionKey(desktop::matchKey({},key),number)!=plain)
                throw std::runtime_error("Modified mute or pause menu shortcut");
        }
    }
    {
        swgb::InputState camera;
        std::array<Uint8,SDL_NUM_SCANCODES> held{};
        held[SDL_SCANCODE_UP]=held[SDL_SCANCODE_RIGHT]=1;
        for(bool active:{true,false})for(bool hover:{true,false}) {
            const Uint32 flags=(active?SDL_WINDOW_INPUT_FOCUS:0)|(hover?SDL_WINDOW_MOUSE_FOCUS:0);
            pollCameraInput(camera,desktop::Hotkeys{},flags,held.data());
            if(camera.cursorVisible!=(active && hover) || camera.scrollX!=int(active) ||
               camera.scrollY!=-int(active))
                throw std::runtime_error("Background window retained camera controls");
        }
    }
    for(int dx:{3,4}) {
        SDL_Event release{};
        release.type=SDL_MOUSEBUTTONUP;release.button.button=SDL_BUTTON_LEFT;
        release.button.x=400+dx;release.button.y=304;
        if(selectionDragEvent(release,400,300)!=(dx==4))
            throw std::runtime_error("Selection release ignored the click radius");
        release.button.button=SDL_BUTTON_RIGHT;
        if(selectionDragEvent(release,400,300))
            throw std::runtime_error("Right release committed a selection drag");
    }
    RestoreControls controls;
    controls.cancel={10,10,20,20};
    const auto mouse=[&](Uint32 type,int x) {
        SDL_Event event{};event.type=type;
        event.button.button=SDL_BUTTON_LEFT;event.button.x=x;event.button.y=15;
        if(SDL_PushEvent(&event)!=1)throw std::runtime_error("Missing restore mouse event");
        return controls.poll();
    };
    if(mouse(SDL_MOUSEBUTTONUP,15)!=RestoreInput::Continue ||
       mouse(SDL_MOUSEBUTTONDOWN,5)!=RestoreInput::Continue ||
       mouse(SDL_MOUSEBUTTONUP,15)!=RestoreInput::Continue ||
       mouse(SDL_MOUSEBUTTONDOWN,15)!=RestoreInput::Continue || !controls.pushed ||
       mouse(SDL_MOUSEBUTTONUP,30)!=RestoreInput::Continue || controls.pushed ||
       mouse(SDL_MOUSEBUTTONDOWN,15)!=RestoreInput::Continue ||
       mouse(SDL_MOUSEBUTTONUP,15)!=RestoreInput::Cancel || controls.pushed)
        throw std::runtime_error("Cancel requires a press and release on the restore button");
    SDL_Event escape{};
    escape.type=SDL_KEYDOWN;
    escape.key.keysym.sym=SDLK_ESCAPE;
    if(SDL_PushEvent(&escape)!=1 || controls.poll()!=RestoreInput::Cancel ||
       controls.poll()!=RestoreInput::Continue)
        throw std::runtime_error("Escape should cancel exactly one restore");
    SDL_Event quit=escape;
    quit.key.keysym.sym=SDLK_q;
    if(SDL_PushEvent(&quit)!=1 || controls.poll()!=RestoreInput::Continue)
        throw std::runtime_error("Plain Q interrupted restore");
    quit.key.keysym.mod=KMOD_GUI;
    if(SDL_PushEvent(&escape)!=1 || SDL_PushEvent(&quit)!=1 || controls.poll()!=RestoreInput::Quit)
        throw std::runtime_error("Quit lost during restore");
    SDL_Event close{};
    close.type=SDL_WINDOWEVENT;
    close.window.event=SDL_WINDOWEVENT_CLOSE;
    if(SDL_PushEvent(&close)!=1 || controls.poll()!=RestoreInput::Quit)
        throw std::runtime_error("Close lost during restore");
    swgb::InputState input;
    for (auto key : {SDLK_ESCAPE,SDLK_LSHIFT}) {
        SDL_Keysym sym{};
        sym.sym=key;
        collectMatchKey(input,sym);
    }
    if (!input.menuBack) throw std::runtime_error("Modifier discarded Escape");
    input={};
    for (auto key : {SDLK_DOWN,SDLK_RETURN}) {
        SDL_Keysym sym{};
        sym.sym=key;
        collectMatchKey(input,sym);
    }
    if (!input.menuDown || !input.menuActivate)
        throw std::runtime_error("Same-frame menu navigation lost a key");

    desktop::Hotkeys bindings;
    for(auto mod:{KMOD_GUI,KMOD_MODE,KMOD_ALT,KMOD_CTRL}) {
        input={};
        for(auto key:{SDLK_SPACE,SDLK_b,SDLK_PERIOD,SDLK_RETURN,SDLK_2}) {
            SDL_Keysym pressed{};
            pressed.sym=key;
            pressed.mod=mod;
            collectMatchKey(input,desktop::matchKey(bindings,pressed));
        }
        if(input.centerSelection || input.cycleAttackMode || input.nextIdleWorker ||
           input.menuActivate || input.controlGroup!=(mod==KMOD_CTRL?2:-1) ||
           input.storeControlGroup!=(mod==KMOD_CTRL))
            throw std::runtime_error("Modified key leaked into a match command");
    }
    const int chord=desktop::Hotkeys::ctrl+'k';
    bindings.keys[desktop::Hotkeys::Heal]=chord;
    input={};
    collectMatchKey(input,desktop::matchKey(bindings,desktop::hotkeySymbol(chord)));
    if(!input.healPressed)throw std::runtime_error("Modified Heal binding lost");
}

void checkPresentation() {
    const std::vector<uint8_t> pixels={255,0,0,0, 0,255,0,255, 0,0,255,255, 255,255,255,255};
    for (int size:{1,2,4}) {
        std::unique_ptr<SDL_Surface,decltype(&SDL_FreeSurface)> surface(
            SDL_CreateRGBSurfaceWithFormat(0,size,size,32,SDL_PIXELFORMAT_RGBA32),SDL_FreeSurface);
        if (!surface) throw std::runtime_error(SDL_GetError());
        presentPixels(*surface,pixels,2,2);
        auto *first=static_cast<uint8_t *>(surface->pixels);
        auto *last=first+(size-1)*surface->pitch+(size-1)*4;
        if ((size>=2 && (first[0]!=255 || first[1]!=0 || first[2]!=0)) ||
            last[0]!=255 || last[1]!=255 || last[2]!=255)
            throw std::runtime_error("Scaled desktop presentation failed");
    }
}

int run(const std::string &root, bool smoke) {
    std::unique_ptr<SDL_Window, decltype(&SDL_DestroyWindow)> window(
        SDL_CreateWindow("Galactic Genie — Clone Campaigns",
                         SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, 960, 544, 0), SDL_DestroyWindow);
    if (!window) throw std::runtime_error(SDL_GetError());
#ifdef __APPLE__
    DesktopRenderer renderer(root);
#else
    swgb::SoftRenderer renderer;
#endif
#ifdef __APPLE__
    if(smoke) {
        renderer.beginFrame(200,50,1,0,0,0);
        renderer.drawInterfaceText("Éclaireur",10,5,14,210,160,90);
        const auto unzoomed=renderer.pixels();
        const float measured=renderer.measureInterfaceText("Éclaireur",14);
        renderer.beginFrame(200,50,2,0,0,0);
        renderer.drawInterfaceText("Éclaireur",5,2.5f,14,210,160,90);
        if(renderer.pixels()!=unzoomed || renderer.measureInterfaceText("Éclaireur",14)!=measured || measured<=0)
            throw std::runtime_error("Gameplay typography changed with world zoom");
        for(const auto font:{swgb::Renderer::HudFont::Counter,swgb::Renderer::HudFont::Statistics,swgb::Renderer::HudFont::Heading,
                             swgb::Renderer::HudFont::Value,swgb::Renderer::HudFont::HelpBody}) {
            const bool number=font==swgb::Renderer::HudFont::Value;
            const int size=number?11:12;
            const std::string sample=number?"2500/2500":"Niveau tech. 1";
            const auto renderHud=[&](float zoom) {
                renderer.beginFrame(200,40,zoom,0,0,0);
                renderer.drawHudText(sample,10/zoom,4/zoom,size,font,255,255,255);
            };
            renderHud(1);
            const auto original=renderer.pixels();
            renderHud(2);
            if(renderer.pixels()!=original || renderer.measureHudText(sample,size,font)<=0 ||
               std::any_of(original.begin(),original.end(),[](uint8_t v){return v!=0 && v!=255;}))
                throw std::runtime_error("HUD typography lost monochrome or zoom invariance");
        }
        // A blank run isolates the GDI strike from the glyph masks.
        for(int size:{12,14}) {
            using Font=swgb::Renderer::HudFont;
            renderer.beginFrame(200,40,1,0,0,0);
            renderer.drawHudText(" H ",10,4,size,Font::Counter,255,255,255);
            int baseline=0;
            for(int y=0;y<40;++y)for(int x=0;x<200;++x)
                if(renderer.pixels()[4*(y*200+x)])baseline=y+1;
            if(baseline!=4+(size==12?12:13))
                throw std::runtime_error("HUD glyph baseline differs from device ascent");
            const int width=int(renderer.measureHudText("    ",size,Font::Counter));
            if(width<=0 || width>180)throw std::runtime_error("Invalid HUD space advance");
            for(auto font:{Font::Counter,Font::StruckCounter,Font::Counter}) {
                renderer.beginFrame(200,40,1,0,0,0);
                renderer.drawHudText("    ",10,4,size,font,255,255,255);
                for(int y=0;y<40;++y)for(int x=0;x<200;++x) {
                    const bool strike=font==Font::StruckCounter && y==13 && x>=10 && x<10+width;
                    if((renderer.pixels()[4*(y*200+x)]!=0)!=strike)
                        throw std::runtime_error("HUD strike position or cached counter changed");
                }
            }
        }
        desktop::NativeText text(renderer); text.family("Arial");
        const std::string caption="Éditeur de cartes";
        const int measuredWidth=text.width(caption,14,false),measuredHeight=text.height(caption,14,false);
        if(text.label(caption,14,false,false,true).texture)
            throw std::runtime_error("Measuring a caption created a texture");
        renderer.beginFrame(200,40,1,0,0,0);
        text.draw(caption,0,0,true,14,false);
        if(!text.label(caption,14,false,false,true).texture ||
           text.width(caption,14,false)!=measuredWidth || text.height(caption,14,false)!=measuredHeight)
            throw std::runtime_error("Drawing a measured caption lost its metrics or texture");
        // Paging through a long list must keep captions in frequent use.
        for(int i=0;i<300;++i) {
            text.width(std::to_string(i),14,false);
            if(i%20==0 && !text.label(caption,14,false,false,true).texture)
                throw std::runtime_error("Text cache evicted an active caption");
        }
        if(text.width("Éditeur de cartes",14,false)<=text.width("Éditeur",14,false) ||
           std::none_of(renderer.pixels().begin(),renderer.pixels().end(),[](uint8_t v){return v>0 && v<255;}))
            throw std::runtime_error("Original-family UTF-8 font self-check failed");
        renderer.beginFrame(40,40,1,0,0,0);
        text.draw("T",0,0,true,20,false);
        int first=-1,last=-1;
        for(int y=0;y<40;++y) {
            int ink=0;
            for(int x=0;x<40;++x) if(renderer.pixels()[(y*40+x)*4]>127) ++ink;
            if(ink) { if(first<0) first=ink; last=ink; }
        }
        if(first<=last) throw std::runtime_error("Interface glyph orientation check failed");
        bool rejected=false;
        try { text.draw(std::string(1,char(0xff)),0,0,true); } catch(const std::runtime_error &) { rejected=true; }
        if(!rejected) throw std::runtime_error("Invalid UTF-8 was accepted");
    }
#endif
    swgb::Assets assets(&renderer); std::string error;
    if (!assets.init(root + "/Data", &error)) throw std::runtime_error(error);
    const SaveDialogs dialogs{window.get(),assets};
    desktop::Preferences settings;std::filesystem::path settingsPath;
    bool protectProfile=false;
    if(!smoke) {
        char *directory=SDL_GetPrefPath("Galactic Genie","Clone Campaigns");
        if(directory) {
            settingsPath=std::filesystem::path(directory)/"settings.txt";SDL_free(directory);
            const auto state=desktop::loadPreferences(settingsPath,settings);
            if(state==desktop::PreferencesState::Recovered)
                std::fprintf(stderr,"Recovered settings from backup: %s\n",settingsPath.string().c_str());
            protectProfile=state==desktop::PreferencesState::Invalid;
            if(protectProfile) dialogs.unavailable(false);
        } else {
            std::fprintf(stderr,"Settings directory unavailable: %s\n",SDL_GetError());
            dialogs.unavailable(true);
        }
    }
    Audio audio(smoke);
    audio.setVolumes(settings.music,settings.effects);
    if (smoke) { audio.checkMixer(assets); checkMaskRendering(); checkPreferences(renderer,root); checkMatchKeys(); checkPresentation(); }
    const auto saveFolder=settingsPath.parent_path();
    if (smoke) {
        std::vector<uint8_t> wave;
        if (!assets.readSoundResource(Audio::menuClick, wave)) throw std::runtime_error("Smoke click WAV missing");
        audio.effect(std::move(wave),0,0,Audio::menuClick);
    }
    const auto playDialogue=[&](const std::string &name) {
        return audio.file(desktop::campaignVoicePath(root,name),false,Audio::narrationKey);
    };
    const auto createSession=[&](const desktop::Preferences &prefs) {
        auto session=std::make_unique<DesktopSession>(renderer,assets,root,audio,prefs);
        if(!protectProfile)session->menu.setProgressPath(settingsPath);
        return session;
    };
    auto active=createSession(settings);
    const auto prepareLoad=[&](std::ifstream slot,bool campaign,
                               const std::function<bool(int)> &progress) {
        // Restoring opens the campaign selectors in the isolated candidate.
        // Only that menu reads the latest unlocks until the load succeeds.
        auto candidate=createSession(active->menu.preferences());
        if(!candidate->restore(std::move(slot),campaign,error,progress))candidate.reset();
        return candidate;
    };
    // A failed unlock stays in the menu even after the ending or a load.
    // Keep its title for a final retry without saving unconfirmed options.
    std::optional<std::string> pendingVictory;
    auto saveSettings=[&](desktop::ProfileUpdate update,bool quitting=false) {
        if(smoke || settingsPath.empty() || protectProfile)return;
        std::string failure;
        do {
            if(desktop::writePreferences(settingsPath,active->menu.preferences(),failure,update)) {
                pendingVictory.reset();
                return;
            }
            std::fprintf(stderr,"%s\n",failure.c_str());
            if(update!=desktop::ProfileUpdate::Progress) {
                dialogs.settingsFailure(failure);
                return;
            }
        } while(pendingVictory && dialogs.retryProgress(*pendingVictory,failure,quitting));
    };
    bool startedTextInput=false;
    const auto startMatch=[&]() {
        audio.stopMatchAudio();
        active->menu.resetChat();
        active->menu.setMatchSpeed(1);
        active->menu.resetClock();
        auto &game=active->game;
        auto &menu=active->menu;
        auto &journal=active->journal;
        desktop::SkirmishSave::resetView(game);
        journal=desktop::SkirmishSave{};
        if(!menu.campaignSelected())journal.start(menu.preferences(),menu.aridMap(),menu.resourceTier(),menu.startingAge(),menu.skirmishDifficulty());
        swgb::Scenario mission;
        desktop::CampaignPosition position;
        const bool ready=menu.campaignSelected() && menu.loadMission(mission,error,&position);
        if(ready) journal.startMission(position);
        const bool started=menu.campaignSelected()
            ?ready && game.initScenario(mission,&error,menu.difficulty())
            :menu.aridMap()
            ?game.initAridSkirmish(1,&error,menu.initiallyExplored(),menu.populationLimit(),menu.conquest(),menu.humanCiv(),menu.aiCiv(),std::nullopt,menu.resourceTier(),menu.startingAge(),menu.skirmishDifficulty())
            :game.initSkirmish(0x5A17,&error,menu.initiallyExplored(),menu.humanCiv(),menu.aiCiv(),menu.populationLimit(),menu.conquest());
        if(!started) {
            std::fprintf(stderr,"Could not start game: %s\n",error.c_str());
            menu.startFailed(error);
        } else if(menu.campaignSelected()) menu.prepareMissionObjectives(mission,game.missionObjectives());
        return started;
    };
    const auto restoreBackground=[&] {
        auto &menu=active->menu;
        // Cover the suspended battlefield directly, without stacking
        // another dialog on top of F10 or redrawing the game every poll.
        if(menu.overlay())active->game.render(renderer,menu.width(),menu.height());
        else menu.render(audio.muted());
        renderer.beginOverlay();
    };
    if (smoke) {
        auto &game=active->game;
        auto &menu=active->menu;
        auto key = [&](SDL_Keycode code) {
            SDL_Event event{}; event.type = SDL_KEYDOWN; event.key.keysym.sym = code;
            return menu.event(event, audio.muted());
        };
        auto require = [](bool ok,int line=__builtin_LINE()) {
            if(!ok)throw std::runtime_error("Menu navigation self-check failed at line "+std::to_string(line));
        };
        {
            const auto measure=[](const std::string &text) {
                int pixels=0;
                for(unsigned char c:text)if((c&0xc0)!=0x80)pixels+=c=='W'?3:1;
                return pixels;
            };
            using Lines=std::vector<std::string>;
            require(swgb::scenarioInstructionLines("WéWéWé",measure,4)==Lines{"Wé","Wé","Wé"});
            require(swgb::scenarioInstructionLines("ab cdWWé",measure,4)==Lines{"ab","cd","W","Wé"});
            require(swgb::scenarioInstructionLines("A  B C\r\n\nD",measure,4)==Lines{"A  B","C","","D"});
            require(swgb::scenarioInstructionLines("WW",measure,1)==Lines{"W","W"});
        }
        const auto choose=[&](int x,int y) {
            SDL_Event e{};e.type=SDL_MOUSEBUTTONDOWN;e.button.button=SDL_BUTTON_LEFT;
            e.button.x=x;e.button.y=y;menu.event(e,false);
            e.type=SDL_MOUSEBUTTONUP;return menu.event(e,false);
        };
        menu.render(false); require(renderer.savePng("launcher-smoke.png"));
        choose(245,330);require(menu.screen()==desktop::Screen::Options);
        choose(605,123);menu.render(false);require(renderer.savePng("launcher-options-smoke.png"));
        require(menu.width()==800 && menu.height()==600 && menu.preferences().matchSize==0);
        require(choose(680,422)==desktop::Action::Volume && menu.screen()==desktop::Screen::Launcher);
        key(SDLK_DOWN);key(SDLK_RETURN);require(menu.screen()==desktop::Screen::Help);
        menu.render(false);require(renderer.savePng("launcher-help-smoke.png"));
        const auto helpFrame=renderer.pixels();
        key(SDLK_ESCAPE);require(menu.screen()==desktop::Screen::Launcher);
        choose(245,265);require(menu.screen()==desktop::Screen::Help);
        menu.render(false);require(renderer.pixels()==helpFrame);
        choose(595,447);require(menu.screen()==desktop::Screen::Launcher);
        choose(245,265);choose(787,12);require(menu.screen()==desktop::Screen::Launcher);
        choose(245,330);choose(450,335);
        require(menu.musicVolume()==90);
        require(choose(787,12)==desktop::Action::Volume && menu.screen()==desktop::Screen::Launcher);
        require(menu.musicVolume()==100);
        key(SDLK_RETURN); require(menu.screen() == desktop::Screen::Main);
        menu.render(false); require(renderer.savePng("menu-smoke.png"));
        const auto menuBackground=renderer.pixels();
        // Focusing Basic Training changes the blaster and the description panel.
        const auto regionChanged=[&](SDL_Rect box,const auto &previous) {
            for(int y=box.y;y<box.y+box.h;++y) {
                const auto row=4*(y*menu.width()+box.x);
                if(!std::equal(previous.begin()+row,previous.begin()+row+4*box.w,renderer.pixels().begin()+row))
                    return true;
            }
            return false;
        };
        require(regionChanged({410,15,365,31},helpFrame));
        for(int row=0;row<14;++row) {
            require(regionChanged({434,93+row*23,105,22},helpFrame));
            require(regionChanged({541,93+row*23,225,22},helpFrame));
        }
        key(SDLK_UP);
        menu.render(false);
        require(regionChanged({275,120,137,60},menuBackground));
        require(regionChanged({405,510,367,74},menuBackground));
        require(renderer.savePng("training-smoke.png"));
        key(SDLK_DOWN);
        menu.render(false);
        require(renderer.pixels()==menuBackground);
        SDL_Event disabled{}; disabled.type=SDL_MOUSEBUTTONUP; disabled.button.button=SDL_BUTTON_LEFT;
        disabled.button.x=280; disabled.button.y=410;
        require(menu.event(disabled,false)==desktop::Action::None && menu.screen()==desktop::Screen::Main);
        key(SDLK_RETURN); require(menu.screen() == desktop::Screen::SinglePlayer);
        menu.render(false); require(renderer.savePng("single-player-smoke.png"));
        require(choose(570,340)==desktop::Action::LoadMatch);
        {
            std::vector<std::string> names;
            for(int i=1;i<=25;++i)names.push_back("Game "+std::to_string(i));
            menu.openFiles(false,names);
            require(menu.fileName()=="Game 1" && key(SDLK_RETURN)==desktop::Action::ReadFile);
            key(SDLK_END);require(menu.fileName()=="Game 25");
            require(choose(200,497)==desktop::Action::None && menu.fileName()=="Game 25");
            key(SDLK_HOME);require(menu.fileName()=="Game 1");
            require(choose(200,115)==desktop::Action::None && menu.fileName()=="Game 1");
            key(SDLK_PAGEDOWN);require(menu.fileName()=="Game 20");
            menu.render(false);
            auto sorted=names;
            std::sort(sorted.begin(),sorted.end());
            menu.openFiles(false,sorted);
            key(SDLK_END);
            sorted.pop_back();
            menu.refreshAfterRemoval(sorted);
            require(menu.fileName()==sorted.back());
            require(choose(200,497)==desktop::Action::None && menu.fileName()==sorted.back());
            menu.refreshAfterRemoval({});
            require(menu.fileName().empty() && key(SDLK_RETURN)==desktop::Action::None);
            key(SDLK_ESCAPE);require(menu.screen()==desktop::Screen::SinglePlayer);
            menu.openFiles(true,names);
            require(menu.savingFile() && menu.fileName().empty());
            require(choose(175,565)==desktop::Action::None);
            menu.render(false);
            require(choose(200,204)==desktop::Action::None && menu.fileName().empty());
            require(key(SDLK_ESCAPE)==desktop::Action::None && menu.savingFile());
            require(key(SDLK_RETURN)==desktop::Action::None);
            require(choose(400,326)==desktop::Action::None && menu.savingFile());
            require(choose(200,204)==desktop::Action::None && menu.fileName()=="Game 5");
            require(choose(390,563)==desktop::Action::DeleteFile);
            SDL_Event input{};input.type=SDL_TEXTINPUT;
            SDL_strlcpy(input.text.text," é!",sizeof(input.text.text));
            menu.event(input,false);key(SDLK_LEFT);key(SDLK_BACKSPACE);
            require(menu.fileName()=="Game 5 !" && choose(390,563)==desktop::Action::None);
            require(key(SDLK_RETURN)==desktop::Action::WriteFile);
            choose(109,80);
            SDL_strlcpy(input.text.text,"é",sizeof(input.text.text));
            menu.event(input,false);require(menu.fileName()=="éGame 5 !");
            key(SDLK_BACKSPACE);require(menu.fileName()=="Game 5 !");
            choose(200,204);choose(149,81);
            menu.render(false);
            menu.event(input,false);require(menu.fileName()=="é");
            choose(200,204);choose(149,81);choose(109,81);
            menu.event(input,false);require(menu.fileName()=="éGame 5");
            // The scrollbar must never select a file or discard typed text.
            menu.openFiles(true,names);
            SDL_strlcpy(input.text.text,"draft",sizeof(input.text.text));
            menu.event(input,false);
            SDL_Event wheel{};wheel.type=SDL_MOUSEWHEEL;wheel.wheel.y=-1;
#if SDL_VERSION_ATLEAST(2,26,0)
            wheel.wheel.mouseX=230;wheel.wheel.mouseY=160;
#endif
            menu.event(wheel,false);
            require(menu.fileName()=="draft");
            choose(690,519);require(menu.fileName()=="draft");
            choose(200,121);require(menu.fileName()=="Game 3");
            choose(690,455);choose(200,497);require(menu.fileName()=="Game 25");
            choose(690,119);choose(200,121);require(menu.fileName()=="Game 6");
            menu.openFiles(true,{});
            SDL_strlcpy(input.text.text,"WWWWWWWWWWWWWWé",sizeof(input.text.text));
            for(int i=0;i<8;++i)menu.event(input,false);
            const auto draft=menu.fileName();
            menu.render(false);
            const auto tail=renderer.pixels();
            key(SDLK_HOME);menu.render(false);
            require(regionChanged({120,72,570,19},tail));
            key(SDLK_END);menu.render(false);
            choose(109,80);
            SDL_strlcpy(input.text.text,"Z",sizeof(input.text.text));
            menu.event(input,false);
            const auto inserted=menu.fileName().find('Z');
            require(inserted>0 && inserted<draft.size());
            key(SDLK_BACKSPACE);require(menu.fileName()==draft);
            menu.render(false);
            choose(630,567);require(menu.screen()==desktop::Screen::SinglePlayer);
            menu.openFiles(false,{});
            require(key(SDLK_RETURN)==desktop::Action::None && menu.fileName().empty());
            key(SDLK_ESCAPE);
            std::fprintf(stderr,"FILES PASS: list selection, paging, UTF-8 edits, actions and cancellation\n");
        }
        const auto checkProgress=[&](const char *name) {
            restoreBackground();
            const auto background=renderer.pixels();
            dialogs.progress(menu,0,false);
            const auto empty=renderer.pixels();
            dialogs.progress(menu,50,false);
            const auto cancel=menu.restoreCancelButton();
            const int cx=menu.width()/2,cy=menu.height()/2;
            require(regionChanged({cx-198,cy-10,198,10},empty));
            require(!regionChanged({cx,cy-10,198,10},empty));
            require(!regionChanged({0,0,menu.width(),cy-50},background));
            require(renderer.savePng(name));
            const auto half=renderer.pixels();
            dialogs.progress(menu,50,true);
            require(regionChanged(cancel,half));
            dialogs.progress(menu,50,false);
            require(renderer.pixels()==half);
        };
        checkProgress("restore-single-player-smoke.png");
        for(bool episodeII:{false,true}) {
            choose(580,episodeII?170:112);
            require(menu.screen()==desktop::Screen::Campaigns);
            menu.render(false);require(renderer.savePng(episodeII?"episode-ii-smoke.png":"classic-campaigns-smoke.png"));
            key(SDLK_RETURN);require(menu.screen()==desktop::Screen::Missions);
            menu.render(false);require(renderer.savePng(episodeII?"confederacy-menu-smoke.png":"oom9-menu-smoke.png"));
            key(SDLK_RETURN);require(menu.screen()==desktop::Screen::Difficulty);
            menu.render(false);require(renderer.savePng("campaign-difficulty-smoke.png"));
            choose(193,263);require(menu.difficulty()==2 && menu.preferences().campaignDifficulty==3);key(SDLK_ESCAPE);
            require(menu.screen()==desktop::Screen::Missions && menu.difficulty()==3);
            key(SDLK_RETURN);require(key(SDLK_RETURN)==desktop::Action::None && menu.screen()==desktop::Screen::Story);
            unsigned spoken=0;
            auto dialogue=[&](const std::string &name) {
                auto alternate=name;
                for(auto &c:alternate)c=char(SDL_tolower(static_cast<unsigned char>(c)));
                require(!desktop::campaignVoicePath(root,alternate).empty());
                require(playDialogue(name)>0);
                ++spoken;
            };
            require(menu.advanceStory(500,dialogue)==desktop::Action::None && spoken==1);
            menu.advanceStory(12000,dialogue);
            menu.render(false);require(renderer.savePng(episodeII?"confederacy-briefing-smoke.png":"oom9-briefing-smoke.png"));
            require(key(SDLK_ESCAPE)==desktop::Action::Start);audio.stopNarration();
            require(startMatch() && menu.campaignSelected() && game.matchResult()<0);
            require(menu.screen()==desktop::Screen::Objectives && menu.overlay());
            game.render(renderer,960,544);renderer.beginOverlay();menu.render(false);
            require(renderer.savePng(episodeII?"confederacy-objectives-smoke.png":"oom9-objectives-smoke.png"));
            if(!episodeII) {
                // Cancel on the second progress callback. The original
                // campaign must still produce a replayable save.
                key(SDLK_RETURN);require(menu.playing());
                const auto dir=std::filesystem::temp_directory_path()/
                    ("galactic-genie-restore-"+std::to_string(SDL_GetPerformanceCounter()));
                require(std::filesystem::create_directory(dir));
                const auto slot=desktop::saveSlotPath(dir,"test");
                require(slot==dir/"test.ggs");
                for(uint32_t n=0;n<160;++n) {
                    const uint32_t host=1000+n*25;
                    active->journal.frame(host,.025f,{},false);
                    game.updateLocal(host,.025f,{});
                }
                menu.pause();
                active->suspend();
                const auto time=active->journal.instructionTime();
                const auto rng=game.legacyRandomForTesting();
                bool asked=false;
                const auto decline=[&] {
                    asked=true;
                    require(!active->journal.write(slot,game));
                    return false;
                };
                require(time==4.0 && active->journal.write(slot,game,{},decline) && !asked);
                require(!active->journal.write(slot,game,{},decline) && asked);
                require(!std::filesystem::exists(slot.string()+".tmp"));
                std::fprintf(stderr,"SLOT PASS: first save, concurrent writer rejection and overwrite cancellation\n");
                int visits=0;
                require(!prepareLoad(desktop::SkirmishSave::openSlot(slot),true,[&](int){return ++visits<2;}) && visits==2);
                require(menu.screen()==desktop::Screen::Pause && menu.campaignSelected());
                require(active->journal.instructionTime()==time && game.legacyRandomForTesting()==rng);
                const auto pending=dir/"test.ggs.tmp";
                {std::ofstream file(pending);file<<"prior data";}
                require(active->journal.write(slot,game));
                {std::ifstream file(pending);std::string line;std::getline(file,line);require(line=="prior data");}
                std::filesystem::remove(pending);
                auto selected=desktop::SkirmishSave::openSlot(slot);
                require(desktop::SkirmishSave::campaignSlot(selected)==true);
                require(desktop::SkirmishSave::previewMission(selected).valid());
                std::error_code listError;
                menu.openFiles(true,desktop::saveSlotNames(dir,listError));
                SDL_Event typed{};typed.type=SDL_TEXTINPUT;
                SDL_strlcpy(typed.text.text,"Mission é 1",sizeof(typed.text.text));
                menu.event(typed,false);
                require(key(SDLK_RETURN)==desktop::Action::WriteFile);
                const auto copy=desktop::saveSlotPath(dir,menu.fileName());
                require(active->journal.write(copy,game));
                require(desktop::saveSlotNames(dir,listError).size()==2 && !listError);
                menu.openFiles(false,desktop::saveSlotNames(dir,listError));
                require(key(SDLK_RETURN)==desktop::Action::ReadFile && menu.fileName()=="Mission é 1");
                require(choose(395,567)==desktop::Action::DeleteFile);
                require(desktop::SkirmishSave::removeSlot(copy,[]{return false;}) && std::filesystem::exists(copy));
                require(desktop::SkirmishSave::removeSlot(copy,[]{return true;}) && !std::filesystem::exists(copy));
                key(SDLK_ESCAPE);require(menu.playing());menu.pause();
                std::fprintf(stderr,"NAMED PASS: campaign header, catalogue, declined and confirmed removal\n");
#ifndef _WIN32
                // Simulate another window publishing a different save while
                // the chooser is open. Loading must use the previewed file.
                const auto other=dir/"replacement.ggs";
                {std::ofstream file(other);file<<"other save";}
                std::filesystem::rename(other,slot);
                require(!desktop::SkirmishSave::previewMission(slot).valid());
#endif
                auto restored=prepareLoad(std::move(selected),true,{});
                require(restored && restored->menu.campaignSelected() && restored->menu.playing());
                require(restored->journal.instructionTime()==time && restored->game.legacyRandomForTesting()==rng);
                std::filesystem::remove(slot);std::filesystem::remove(slot.string()+".lock");
                auto copyLock=copy;copyLock+=".lock";
                std::filesystem::remove(copyLock);
                std::filesystem::remove(dir);
                std::fprintf(stderr,"RESTORE PASS: cancelled replay preserves the live campaign and its next save\n");
            }
            key(SDLK_RETURN);require(menu.playing());
            swgb::InputState objectiveClick{};
            objectiveClick.screenW=800;objectiveClick.screenH=600;
            objectiveClick.selectPressed=true;objectiveClick.pointerX=768;objectiveClick.pointerY=502;
            game.updatePaused(.075f,objectiveClick);
            require(game.takeHudObjectivesRequest() && !game.takeHudObjectivesRequest());
            objectiveClick.selectPressed=false;
            require(collectPanelKey(objectiveClick,desktop::hotkeySymbol(desktop::Hotkeys::alt+'o'),800,600));
            game.updatePaused(.075f,objectiveClick);
            require(game.takeHudObjectivesRequest() && !game.takeHudObjectivesRequest());
            menu.showMissionObjectives(game.missionObjectives());
            key(SDLK_ESCAPE);require(menu.playing());
            game.update(.075f,{});game.render(renderer,960,544);
            require(renderer.savePng(episodeII?"confederacy-mission-smoke.png":"oom9-mission-smoke.png"));
            if(episodeII) require(game.technologyResearched(1,2));
            if(episodeII) {
                menu.finishGame(true);
                require(menu.screen()==desktop::Screen::Story);
                int voices=0;
                auto speak=[&](const std::string &){++voices;};
                require(menu.advanceStory(90000,speak)==desktop::Action::None &&
                        menu.screen()==desktop::Screen::Story);
                require(menu.advanceStory(90000,speak,[]{return true;})==desktop::Action::None &&
                        menu.screen()==desktop::Screen::Story);
                const int spokenAtEnd=voices;
                require(menu.advanceStory(300,speak,[]{return true;})==desktop::Action::None &&
                        menu.screen()==desktop::Screen::Story && voices==spokenAtEnd);
                require(menu.advanceStory(1,speak,[]{return false;})==desktop::Action::None &&
                        menu.screen()==desktop::Screen::Missions && voices==spokenAtEnd);
                key(SDLK_RETURN);key(SDLK_RETURN);
                require(menu.advanceStory(0,[](const std::string &){})==desktop::Action::None);
                require(menu.advanceStory(90000,[](const std::string &){})==desktop::Action::Start && startMatch());
            }
            if(menu.screen()==desktop::Screen::Objectives) key(SDLK_RETURN);
            menu.pause();key(SDLK_DOWN);key(SDLK_DOWN);require(key(SDLK_RETURN)==desktop::Action::SaveMatch);
            key(SDLK_DOWN);key(SDLK_RETURN);
            require(key(SDLK_ESCAPE)==desktop::Action::None && menu.playing() && menu.campaignSelected());
            menu.pause();
            require(choose(400,248)==desktop::Action::None && menu.screen()==desktop::Screen::Restart);
            require(key(SDLK_RETURN)==desktop::Action::Start && startMatch());
            game.resignMatch();require(game.matchResult()==0);
            menu.finishGame();require(menu.screen()==desktop::Screen::Missions);
            key(SDLK_ESCAPE);require(menu.screen()==desktop::Screen::Campaigns);
            key(SDLK_ESCAPE);require(menu.screen()==desktop::Screen::Main);
            key(SDLK_RETURN);require(menu.screen()==desktop::Screen::SinglePlayer);
        }
        std::fprintf(stderr,"CAMPAIGN PASS: base and Episode II selectors, difficulty, normal mission start, restart, resignation and return\n");
        menu.render(false);
        const size_t buttonInterior=(220*800+460)*4;
        require(!std::equal(menuBackground.begin()+buttonInterior,menuBackground.begin()+buttonInterior+4,
                            renderer.pixels().begin()+buttonInterior));
        // The hologram closes from the small X. The old Back area is inert.
        choose(540,436);require(menu.screen()==desktop::Screen::SinglePlayer);
        choose(787,12);require(menu.screen()==desktop::Screen::Main);
        key(SDLK_RETURN);key(SDLK_RETURN);require(menu.screen()==desktop::Screen::Campaigns);
        key(SDLK_ESCAPE);require(menu.screen()==desktop::Screen::Main);
        key(SDLK_RETURN);require(menu.screen()==desktop::Screen::SinglePlayer);
        const auto openStandard=[&]() {
            key(SDLK_DOWN);key(SDLK_DOWN);key(SDLK_RETURN);
            require(menu.screen()==desktop::Screen::Setup);
        };
        SDL_Event buttonPress{};buttonPress.type=SDL_MOUSEBUTTONDOWN;buttonPress.button.button=SDL_BUTTON_LEFT;
        buttonPress.button.x=600;buttonPress.button.y=228;
        menu.event(buttonPress,false);menu.render(false);require(renderer.savePng("single-player-pressed-smoke.png"));
        buttonPress.type=SDL_MOUSEBUTTONUP;buttonPress.button.x=790;menu.event(buttonPress,false);
        require(menu.screen()==desktop::Screen::SinglePlayer);
        SDL_Event click{}; click.type=SDL_MOUSEBUTTONUP; click.button.button=SDL_BUTTON_LEFT;
        click.button.x=25; click.button.y=490;
        menu.event(click,false); require(menu.screen()==desktop::Screen::SinglePlayer);
        click.type=SDL_MOUSEBUTTONDOWN; menu.event(click,false);
        click.type=SDL_MOUSEBUTTONUP; click.button.x=790; menu.event(click,false);
        require(menu.screen()==desktop::Screen::SinglePlayer);
        click.button.x=25; click.type=SDL_MOUSEBUTTONDOWN; menu.event(click,false);
        SDL_Event lostFocus{}; lostFocus.type=SDL_WINDOWEVENT; lostFocus.window.event=SDL_WINDOWEVENT_FOCUS_LOST;
        menu.event(lostFocus,false); click.type=SDL_MOUSEBUTTONUP; menu.event(click,false);
        require(menu.screen()==desktop::Screen::SinglePlayer);
        click.type=SDL_MOUSEBUTTONDOWN; menu.event(click,false);
        click.type=SDL_MOUSEBUTTONUP; menu.event(click,false); require(menu.screen()==desktop::Screen::Options);
        click.type=SDL_MOUSEBUTTONDOWN; menu.event(click,false);
        click.type=SDL_MOUSEBUTTONUP; menu.event(click,false); key(SDLK_ESCAPE); require(menu.screen()==desktop::Screen::Main);
        key(SDLK_RETURN); require(menu.screen()==desktop::Screen::SinglePlayer);
        openStandard();
        require(!menu.initiallyExplored());
        menu.render(false); require(renderer.savePng("setup-smoke.png"));
        {
            constexpr SDL_Rect hint{395,505,380,78};
            const auto empty=renderer.pixels();
            SDL_Event motion{};motion.type=SDL_MOUSEMOTION;
            motion.motion.x=293;motion.motion.y=516;
            menu.event(motion,false);menu.render(false);
            require(regionChanged(hint,empty));
            motion.motion.x=390;motion.motion.y=360;
            menu.event(motion,false);menu.render(false);
            require(!regionChanged(hint,empty));
            key(SDLK_TAB);menu.render(false);
            require(regionChanged(hint,empty));
            menu.event(lostFocus,false);menu.render(false);
            require(!regionChanged(hint,empty));
        }
        require(choose(293,516)==desktop::Action::PreviewTree);
        menu.previewTechnology(game,assets);
        require(menu.screen()==desktop::Screen::Technology && !menu.overlay());
        menu.render(false);require(renderer.savePng("setup-tree-smoke.png"));
        choose(100,91);require(menu.buttons(false).size()==8);
        key(SDLK_UP);key(SDLK_RETURN);menu.render(false);
        key(SDLK_ESCAPE);
        require(menu.screen()==desktop::Screen::Setup && menu.humanCiv()==1 && menu.aiCiv()==3);
        // Setup choices share the opener's entire width, including its arrow.
        const auto setupControls=menu.buttons(false);
        const auto checkSetupList=[&](int index) {
            const auto r=setupControls[index].rect;
            choose(r.x+r.w-1,r.y+r.h-1);
            const auto list=menu.buttons(false);
            require(list.size()>setupControls.size());
            int top=r.y+r.h;
            for(size_t row=setupControls.size();row<list.size();++row) {
                const auto item=list[row].rect;
                require(item.x==r.x && item.w==r.w && item.y==top && item.h>=24);
                top+=item.h;
            }
            require(top<=490);
            key(SDLK_ESCAPE);
        };
        for(int index=2;index<=7;++index)checkSetupList(index);
        choose(780,310);choose(613,339);require(menu.initiallyExplored());
        choose(613,287);choose(780,311);require(!menu.initiallyExplored());
        key(SDLK_ESCAPE);openStandard();
        key(SDLK_TAB); key(SDLK_TAB); key(SDLK_RETURN);
        require(menu.buttons(false).size()==setupControls.size()+2);
        menu.event(lostFocus,false); require(menu.buttons(false).size()==setupControls.size() && !menu.initiallyExplored());
        key(SDLK_RETURN);
        click.button.x=500; click.button.y=450; click.type=SDL_MOUSEBUTTONDOWN; menu.event(click,false);
        click.type=SDL_MOUSEBUTTONUP; menu.event(click,false);
        require(menu.buttons(false).size()==setupControls.size() && !menu.initiallyExplored());
        key(SDLK_RETURN);
        // An open list owns navigation and consumes the click that dismisses it.
        require(choose(100,570)==desktop::Action::None && menu.screen()==desktop::Screen::Setup);
        require(menu.buttons(false).size()==setupControls.size());
        key(SDLK_RETURN);key(SDLK_UP);key(SDLK_RETURN);
        require(menu.initiallyExplored() && menu.buttons(false).size()==setupControls.size());
        key(SDLK_RETURN);key(SDLK_DOWN);key(SDLK_RETURN);
        require(!menu.initiallyExplored() && menu.buttons(false).size()==setupControls.size());
        key(SDLK_RETURN);
        menu.render(false); require(renderer.savePng("setup-reveal-smoke.png"));
        key(SDLK_DOWN); key(SDLK_RETURN);
        require(menu.initiallyExplored() && menu.screen()==desktop::Screen::Setup);
        key(SDLK_ESCAPE); require(menu.screen()==desktop::Screen::SinglePlayer);
        openStandard(); require(menu.initiallyExplored());
        click.button.x=700; click.button.y=302; click.type=SDL_MOUSEBUTTONDOWN; menu.event(click,false);
        click.type=SDL_MOUSEBUTTONUP; menu.event(click,false);
        key(SDLK_ESCAPE); require(menu.screen()==desktop::Screen::Setup && menu.initiallyExplored());
        key(SDLK_RETURN);
        click.button.y=330; click.type=SDL_MOUSEBUTTONDOWN; menu.event(click,false);
        click.type=SDL_MOUSEBUTTONUP; menu.event(click,false);
        require(!menu.initiallyExplored());
        key(SDLK_TAB); key(SDLK_RETURN); // Human civilization dropdown.
        require(menu.buttons(false).size()==setupControls.size()+8);
        menu.render(false); require(renderer.savePng("setup-civilizations-smoke.png"));
        click.button.x=330;click.button.y=175;click.type=SDL_MOUSEBUTTONDOWN;menu.event(click,false);
        click.type=SDL_MOUSEBUTTONUP;menu.event(click,false);
        require(menu.humanCiv()==3 && menu.aiCiv()==3 && menu.buttons(false).size()==setupControls.size());
        key(SDLK_RETURN);for(int i=0;i<4;++i) key(SDLK_DOWN);key(SDLK_RETURN);
        require(menu.humanCiv()==7);
        key(SDLK_TAB);key(SDLK_RETURN);for(int i=0;i<5;++i) key(SDLK_DOWN);key(SDLK_RETURN);
        require(menu.aiCiv()==8);
        key(SDLK_ESCAPE);openStandard();
        require(menu.humanCiv()==7 && menu.aiCiv()==8);
        key(SDLK_TAB);key(SDLK_TAB);key(SDLK_RETURN);key(SDLK_DOWN);key(SDLK_RETURN);
        require(menu.initiallyExplored());
        choose(728,35);
        require(!menu.initiallyExplored() && menu.humanCiv()==7 && menu.aiCiv()==8);
        choose(787,12);require(menu.screen()==desktop::Screen::SinglePlayer);
        openStandard();
        // Restore the original fixture for the existing desktop combat/HUD checks.
        key(SDLK_TAB);key(SDLK_TAB);key(SDLK_TAB);key(SDLK_RETURN);
        for(int i=0;i<6;++i) key(SDLK_UP);key(SDLK_RETURN);
        key(SDLK_TAB);key(SDLK_RETURN);for(int i=0;i<5;++i) key(SDLK_UP);key(SDLK_RETURN);
        require(menu.humanCiv()==1 && menu.aiCiv()==3 && menu.populationLimit()==75);
        key(SDLK_TAB);key(SDLK_RETURN);key(SDLK_UP);key(SDLK_UP);key(SDLK_RETURN);
        require(menu.populationLimit()==25);
        key(SDLK_RETURN);key(SDLK_DOWN);key(SDLK_DOWN);key(SDLK_RETURN);
        require(menu.populationLimit()==75 && menu.conquest());
        key(SDLK_TAB);key(SDLK_RETURN);
        // Preview the highlighted objective without committing the choice.
        {
            constexpr SDL_Rect hint{395,505,380,78};
            menu.render(false);
            const auto conquestHint=renderer.pixels();
            key(SDLK_DOWN);menu.render(false);
            require(menu.conquest() && regionChanged(hint,conquestHint));
            const auto centerHint=renderer.pixels();
            key(SDLK_ESCAPE);menu.render(false);
            require(menu.conquest() && !regionChanged(hint,conquestHint));
            key(SDLK_RETURN);key(SDLK_DOWN);key(SDLK_RETURN);menu.render(false);
            require(!menu.conquest() && !regionChanged(hint,centerHint));
            require(renderer.savePng("setup-center-smoke.png"));
        }
        // Return to Conquest to exercise the real original-personality menu entry.
        click.button.x=700;click.button.y=360;click.type=SDL_MOUSEBUTTONDOWN;menu.event(click,false);
        click.type=SDL_MOUSEBUTTONUP;menu.event(click,false);key(SDLK_UP);key(SDLK_RETURN);
        require(menu.conquest());
        // Real RMS launch, retained settings, error recovery and same-seed restart.
        click.button.x=700;click.button.y=130;click.type=SDL_MOUSEBUTTONDOWN;menu.event(click,false);
        click.type=SDL_MOUSEBUTTONUP;menu.event(click,false);
        key(SDLK_DOWN);key(SDLK_RETURN);
        require(menu.aridMap() && menu.humanCiv()==1 && menu.aiCiv()==3 && menu.buttons(false)[3].enabled && menu.buttons(false)[4].enabled);
        click.button.x=330;click.button.y=165;click.type=SDL_MOUSEBUTTONDOWN;menu.event(click,false);
        click.type=SDL_MOUSEBUTTONUP;menu.event(click,false);key(SDLK_DOWN);key(SDLK_RETURN);
        require(menu.aiCiv()==4);
        menu.render(false);require(renderer.savePng("setup-arid-smoke.png"));
        for(int index=11;index<int(setupControls.size());++index)checkSetupList(index);
        choose(772,240);key(SDLK_UP);key(SDLK_RETURN);
        require(menu.resourceTier()==3);
        key(SDLK_RETURN);key(SDLK_DOWN);key(SDLK_ESCAPE);
        require(menu.resourceTier()==3);
        choose(772,327);key(SDLK_DOWN);key(SDLK_RETURN);
        require(menu.startingAge()==3);
        choose(772,183);key(SDLK_DOWN);key(SDLK_RETURN);
        require(menu.skirmishDifficulty()==1);
        require(choose(100,570)==desktop::Action::Start && startMatch());
        require(game.matchDifficulty()==1 && active->journal.difficulty==1 && active->journal.startingAge==3 && game.technologyTreeView().level==2);
        require(active->journal.resourceTier==3 && game.resource(1,0)==1000 && game.resource(2,0)==1000);
        menu.startFailed("Return to setup to exercise the default resource level.");
        key(SDLK_RETURN);
        require(menu.screen()==desktop::Screen::Setup && menu.resourceTier()==3);
        choose(772,183);key(SDLK_UP);key(SDLK_RETURN);
        require(menu.skirmishDifficulty()==2);
        choose(772,327);key(SDLK_UP);key(SDLK_RETURN);
        choose(772,240);key(SDLK_DOWN);key(SDLK_RETURN);
        require(menu.resourceTier()==0 && menu.startingAge()==2);
        menu.startFailed("The selected map could not be loaded. Your setup choices have been kept.");
        menu.render(false);require(renderer.savePng("setup-error-smoke.png"));
        const auto shortError=renderer.pixels();
        std::string path;
        for(int i=0;i<110;++i) path+="Éclaireur/";
        menu.startFailed(path+"final.scx");menu.render(false);
        const auto firstErrorPage=renderer.pixels();
        require(!regionChanged({690,230,110,190},shortError) && !regionChanged({300,425,200,50},shortError));
        key(SDLK_END);menu.render(false);
        require(regionChanged({115,235,570,180},firstErrorPage) && !regionChanged({300,425,200,50},shortError));
        key(SDLK_HOME);menu.render(false);require(renderer.pixels()==firstErrorPage);
        key(SDLK_PAGEDOWN);menu.render(false);require(renderer.pixels()!=firstErrorPage);
        menu.startFailed("The selected map could not be loaded. Your setup choices have been kept.");
        menu.render(false);require(renderer.pixels()==shortError);
        key(SDLK_RETURN);require(menu.screen()==desktop::Screen::Setup && menu.aridMap() && menu.populationLimit()==75);
        require(key(SDLK_RETURN)==desktop::Action::Start && startMatch());
        const auto aridCount=game.activeObjectCount();const auto aridCheckpoint=game.worldCheckpointForTesting();
        require(aridCount>1000 && game.skirmishActive() && game.resource(1,0)==200 && game.aiRuleCountForTesting(2)>0);
        require(game.objectCountForTesting(1,550)==1 && game.objectCountForTesting(2,554)==1);
        for(int frame=0;frame<3;++frame) {game.update(1.f/30,{});game.render(renderer,960,544);}
        require(renderer.savePng("arid-gameplay-smoke.png"));
        menu.pause();key(SDLK_DOWN);key(SDLK_DOWN);require(key(SDLK_RETURN)==desktop::Action::SaveMatch);
        key(SDLK_DOWN);key(SDLK_RETURN);
        require(key(SDLK_ESCAPE)==desktop::Action::None && menu.playing());
        menu.pause();choose(400,248);require(key(SDLK_RETURN)==desktop::Action::Start && startMatch());
        require(game.activeObjectCount()==aridCount && game.worldCheckpointForTesting()==aridCheckpoint && game.matchTime()==0 && game.aiRuleCountForTesting(2)>0);
        menu.startFailed("Return to setup for the existing small-match fixture.");key(SDLK_RETURN);
        click.button.x=700;click.button.y=130;click.type=SDL_MOUSEBUTTONDOWN;menu.event(click,false);
        click.type=SDL_MOUSEBUTTONUP;menu.event(click,false);
        key(SDLK_UP);key(SDLK_RETURN);
        require(!menu.aridMap() && menu.humanCiv()==1 && menu.aiCiv()==4);
        click.button.x=330;click.button.y=165;click.type=SDL_MOUSEBUTTONDOWN;menu.event(click,false);
        click.type=SDL_MOUSEBUTTONUP;menu.event(click,false);key(SDLK_UP);key(SDLK_RETURN);
        require(menu.aiCiv()==3);
        // Restore the Command Center objective used by the existing Custom fixture.
        click.button.x=700;click.button.y=360;click.type=SDL_MOUSEBUTTONDOWN;menu.event(click,false);
        click.type=SDL_MOUSEBUTTONUP;menu.event(click,false);key(SDLK_DOWN);key(SDLK_RETURN);
        require(!menu.conquest());
        key(SDLK_ESCAPE); require(menu.screen()==desktop::Screen::SinglePlayer);
        key(SDLK_ESCAPE); require(menu.screen()==desktop::Screen::Main);
        key(SDLK_DOWN); key(SDLK_RETURN); require(menu.screen()==desktop::Screen::Options);
        require(key(SDLK_RETURN)==desktop::Action::Volume && menu.musicVolume()==90 && menu.effectsVolume()==100);
        for(int i=0;i<20;++i) key(SDLK_RETURN);
        require(menu.musicVolume()==0);
        key(SDLK_RIGHT); key(SDLK_TAB);
        for(int i=0;i<20;++i) key(SDLK_RETURN);
        require(menu.musicVolume()==100);
        key(SDLK_TAB); require(key(SDLK_RETURN)==desktop::Action::Volume && menu.effectsVolume()==90);
        require(key(SDLK_ESCAPE)==desktop::Action::Volume);
        require(menu.musicVolume()==100 && menu.effectsVolume()==100 && menu.screen()==desktop::Screen::Main);
        key(SDLK_DOWN); key(SDLK_RETURN);
        // Hovering a track transfers focus without previewing a new value.
        SDL_Event trackHover{};
        trackHover.type=SDL_MOUSEMOTION;
        trackHover.motion.x=530;trackHover.motion.y=295;
        require(menu.event(trackHover,false)==desktop::Action::None && menu.effectsVolume()==100);
        require(key(SDLK_RETURN)==desktop::Action::Volume && menu.effectsVolume()==90 && menu.musicVolume()==100);
        choose(610,255);
        require(menu.scrollDelay()==74 && menu.preferences().scrollDelay==84);
        key(SDLK_ESCAPE);
        require(menu.scrollDelay()==84);
        key(SDLK_DOWN); key(SDLK_RETURN);
        key(SDLK_RETURN); // Preview music at 90%.
        for(int i=0;i<7;++i) key(SDLK_TAB);
        require(key(SDLK_RETURN)==desktop::Action::SaveSettings); // OK retains the preview.
        require(menu.screen()==desktop::Screen::Main && menu.musicVolume()==90);
        key(SDLK_DOWN); key(SDLK_RETURN); key(SDLK_RETURN);
        require(menu.musicVolume()==80);
        // Re-selecting Options must not replace the cancellation baseline.
        click.button.x=25; click.button.y=490; click.type=SDL_MOUSEBUTTONDOWN; menu.event(click,false);
        click.type=SDL_MOUSEBUTTONUP; menu.event(click,false);
        require(key(SDLK_ESCAPE)==desktop::Action::Volume && menu.musicVolume()==90);
        key(SDLK_DOWN); key(SDLK_RETURN); key(SDLK_RETURN);
        click.button.x=320; click.button.y=230; click.type=SDL_MOUSEBUTTONDOWN; menu.event(click,false);
        click.type=SDL_MOUSEBUTTONUP;
        require(menu.event(click,false)==desktop::Action::Volume);
        require(menu.screen()==desktop::Screen::SinglePlayer && menu.musicVolume()==90);
        openStandard(); require(key(SDLK_RETURN)==desktop::Action::Start);
        menu.pause(); require(menu.overlay() && menu.width()==960 && menu.height()==544);
        // The single-player F10 panel has seven rows. Check both edges of
        // Save, the gap below it and the return to play via Cancel.
        const auto pauseRows=menu.buttons(false);
        require(pauseRows.size()==7);
        const int rowY[]={135,175,208,241,274,307,347};
        for(size_t i=0;i<pauseRows.size();++i) {
            const SDL_Rect expected{378,rowY[i],220,30};
            require(SDL_RectEquals(&pauseRows[i].rect,&expected));
        }
        auto renderPause=[&]() {
            renderer.beginFrame(menu.width(),menu.height(),1,0,0,0);
            renderer.beginOverlay();menu.render(false);
        };
        renderPause();
        const auto raised=renderer.pixels();
        SDL_Event savePress{};
        savePress.type=SDL_MOUSEBUTTONDOWN;savePress.button.button=SDL_BUTTON_LEFT;
        savePress.button.x=400;savePress.button.y=190;
        menu.event(savePress,false);
        renderPause();
        // The inner left edge retracts on press. The original scan lines
        // inside the control stay visible and the outer edge stays put.
        require(regionChanged({380,180,1,18},raised) && !regionChanged({378,180,2,18},raised));
        require(!regionChanged({386,180,10,18},raised));
        savePress.type=SDL_MOUSEBUTTONUP;savePress.button.x=360;
        require(menu.event(savePress,false)==desktop::Action::None);
        renderPause();
        require(!regionChanged({380,180,1,18},raised));
        require(choose(378,175)==desktop::Action::SaveMatch);
        require(choose(597,204)==desktop::Action::SaveMatch);
        require(choose(598,188)==desktop::Action::None && choose(490,205)==desktop::Action::None);
        require(choose(490,362)==desktop::Action::None && menu.playing());
        menu.pause();
        require(key(SDLK_RETURN)==desktop::Action::None && menu.playing());
        menu.pause();
        key(SDLK_UP); key(SDLK_UP); key(SDLK_RETURN);
        require(menu.overlay() && menu.screen()==desktop::Screen::Options);
        // The F10 sliders share the live audio preview and Cancel baseline.
        // Click the middle, grab off-center and release over OK without accepting.
        choose(360,187);
        require(menu.musicVolume()==50 && menu.effectsVolume()==100);
        renderPause();
        auto hasArrow=[&](int x,int y) {
            for(int j=y;j<y+14;++j) for(int i=x;i<x+14;++i)
                if(renderer.pixels()[(j*menu.width()+i)*4]>200) return true;
            return false;
        };
        for(int x:{353,453,553}) require(hasArrow(x,140) && hasArrow(x,220));
        const auto halfVolume=renderer.pixels();
        SDL_Event grip{};
        grip.type=SDL_MOUSEBUTTONDOWN;grip.button.button=SDL_BUTTON_LEFT;
        grip.button.x=360;grip.button.y=180;
        require(menu.event(grip,false)==desktop::Action::None && menu.musicVolume()==50);
        SDL_Event drag{};drag.type=SDL_MOUSEMOTION;drag.motion.x=460;drag.motion.y=168;
        require(menu.event(drag,false)==desktop::Action::Volume && menu.musicVolume()==75);
        renderPause();
        require(regionChanged({352,179,16,16},halfVolume) && !regionChanged({450,137,20,100},halfVolume));
        grip.type=SDL_MOUSEBUTTONUP;grip.button.y=450;
        require(menu.event(grip,false)==desktop::Action::Volume && menu.musicVolume()==0);
        require(menu.screen()==desktop::Screen::Options && menu.effectsVolume()==100);
        // F10 arrow sweeps captured on Windows. The two endpoints have
        // different rounding. Verify the actual rendered thumb on each row.
        const int fromLow[]={66,60,55,51,46,41,36,31,27,22,18};
        const int fromHigh[]={18,22,27,32,37,42,46,51,56,61,66};
        renderPause();
        const auto sliderBaseline=renderer.pixels();
        const auto checkThumb=[&](int x,int position) {
            for(int y=0;y<16;++y)for(int col=0;col<16;++col) {
                const int src=((137+18+y)*menu.width()+452+col)*4;
                const int dst=((137+position+y)*menu.width()+x+col)*4;
                require(std::equal(sliderBaseline.begin()+src,sliderBaseline.begin()+src+4,
                                   renderer.pixels().begin()+dst));
            }
        };
        for(int i=0;i<=10;++i) {
            if(i) {
                require(choose(360,147)==desktop::Action::Volume);
                require(choose(460,227)==desktop::Action::Volume);
            }
            renderPause();
            require(menu.musicVolume()==10*i && menu.effectsVolume()==100-10*i);
            checkThumb(352,fromLow[i]);
            checkThumb(452,fromHigh[i]);
        }
        for(int i=1;i<=10;++i) {
            choose(360,227);choose(460,147);
            renderPause();
            checkThumb(352,fromHigh[i]);
            checkThumb(452,fromLow[i]);
            require(menu.effectsVolume()==std::min(100,1+10*i));
        }
        // From Off and High, drag each thumb one pixel inward and
        // back. The two rounded values must land on the requested row.
        for(int x:{360,460}) {
            const int start=x==360?66:18;
            const int step=x==360?-1:1;
            grip.type=SDL_MOUSEBUTTONDOWN;grip.button.x=x;grip.button.y=137+start+5;
            require(menu.event(grip,false)==desktop::Action::None);
            drag.motion.x=x;drag.motion.y=grip.button.y+step;
            require(menu.event(drag,false)==desktop::Action::Volume);
            renderPause();
            checkThumb(x-8,start+step);
            grip.type=SDL_MOUSEBUTTONUP;
            require(menu.event(grip,false)==desktop::Action::Volume);
            renderPause();
            checkThumb(x-8,start);
        }
        require(choose(360,147)==desktop::Action::Volume && menu.musicVolume()==10);
        require(choose(460,227)==desktop::Action::Volume && menu.effectsVolume()==90);
        grip.type=SDL_MOUSEBUTTONDOWN;grip.button.x=460;grip.button.y=187;
        require(menu.event(grip,false)==desktop::Action::Volume && menu.effectsVolume()==50);
        require(menu.preferences().music==90 && menu.preferences().effects==100);
        SDL_Event lost{};lost.type=SDL_WINDOWEVENT;lost.window.event=SDL_WINDOWEVENT_FOCUS_LOST;
        menu.event(lost,false);
        require(menu.event(drag,false)==desktop::Action::None && menu.effectsVolume()==50);
        // The scroll thumb controls camera delay, never either mixer gain.
        grip.button.x=560;grip.button.y=197;
        menu.event(grip,false);
        drag.motion.y=0;menu.event(drag,false);
        require(menu.scrollDelay()==10 && menu.musicVolume()==10 && menu.effectsVolume()==50);
        grip.type=SDL_MOUSEBUTTONUP;grip.button.y=400;menu.event(grip,false);
        require(menu.scrollDelay()==109 && menu.preferences().scrollDelay==84);
        require(choose(508,428)==desktop::Action::Volume && menu.playing());
        menu.pause();
        require(menu.scrollDelay()==84);
        require(menu.musicVolume()==90 && menu.effectsVolume()==100);
        key(SDLK_UP); key(SDLK_UP); key(SDLK_RETURN);
        // Keep the 90% value when its grip rounds to the nearest pixel.
        choose(360,167);
        require(menu.musicVolume()==90);
        key(SDLK_RETURN); require(menu.musicVolume()==80);
        for(int i=0;i<3;++i) key(SDLK_TAB); // Hotkeys, OK, Cancel.
        require(key(SDLK_RETURN)==desktop::Action::Volume);
        require(menu.playing() && menu.musicVolume()==90);
        menu.pause();
        key(SDLK_UP); key(SDLK_UP); key(SDLK_RETURN);
        // The F10 options panel opens on OK. Enter alone must not lower music.
        require(key(SDLK_RETURN)==desktop::Action::SaveSettings);
        require(menu.screen()==desktop::Screen::Pause && menu.musicVolume()==90);
        key(SDLK_UP); key(SDLK_UP); key(SDLK_RETURN);
        choose(360,227); // Music down
        require(menu.musicVolume()==80);
        choose(560,147); // Scroll speed up
        require(menu.scrollDelay()==74);
        key(SDLK_TAB);key(SDLK_TAB);key(SDLK_RETURN);
        require(menu.screen()==desktop::Screen::Pause && menu.musicVolume()==80);
        require(menu.preferences().scrollDelay==74);
        require(menu.preferences().music==80 && menu.preferences().effects==100);
        require(choose(379,210)==desktop::Action::None && menu.overlay());
        game.render(renderer,960,544);renderer.beginOverlay();menu.render(false);
        require(renderer.savePng("load-smoke.png"));
        require(choose(520,289)==desktop::Action::None && menu.playing());
        menu.pause();choose(379,210);
        require(key(SDLK_RETURN)==desktop::Action::LoadMatch && menu.screen()==desktop::Screen::Pause);
        checkProgress("restore-pause-smoke.png");
        // A release from the old menu or a click between the answers
        // must never confirm a destructive action.
        for(bool restart:{false,true}) {
            const auto dialog=restart?desktop::Screen::Restart:desktop::Screen::Resign;
            auto openPrompt=[&]() {
                if(menu.playing())menu.pause();
                key(SDLK_DOWN);
                if(restart){key(SDLK_DOWN);key(SDLK_DOWN);key(SDLK_DOWN);}
                key(SDLK_RETURN);require(menu.screen()==dialog);
            };
            openPrompt();
            auto answers=menu.buttons(false);
            require(answers.size()==2);
            for(int i=0;i<2;++i) {
                const SDL_Rect box{325+i*190,285,120,30};
                require(SDL_RectEquals(&answers[i].rect,&box));
            }
            game.render(renderer,960,544);
            restoreBackground();
            const auto background=renderer.pixels();
            renderer.beginOverlay();menu.render(false);
            require(!regionChanged({0,0,960,222},background) && !regionChanged({0,322,960,222},background));
            // The popup shade stops at the bevel and preserves every fifth scanline.
            const auto popupColor=[&](int x,int y,int red,int green,int blue) {
                const auto *p=renderer.pixels().data()+4*(y*960+x);
                return p[0]==red && p[1]==green && p[2]==blue;
            };
            for(const auto &answer:answers)
                for(int y=answer.rect.y+3;y<answer.rect.y+answer.rect.h-3;++y) {
                    const int x=answer.rect.x+4;
                    require((y-222)%5?popupColor(x,y,0,37,41):popupColor(x,y,0,0,0));
                }
            bool focused=false;
            for(int y=288;y<312;++y)for(int x=328;x<442;++x)
                if(popupColor(x,y,110,166,235))focused=true;
            require(focused);
            require(renderer.savePng(restart?"restart-smoke.png":"quit-smoke.png"));
            const auto runningPrompt=renderer.pixels();
            restoreBackground();
            renderer.beginOverlay();menu.render(false,true);
            require(regionChanged({0,0,960,222},runningPrompt));
            require(!regionChanged({0,222,960,322},runningPrompt));
            require(choose(480,300)==desktop::Action::None && menu.screen()==dialog);
            require(choose(515,285)==desktop::Action::None && menu.playing());
            openPrompt();
            require(key(SDLK_ESCAPE)==desktop::Action::None && menu.playing());
            openPrompt();
            key(SDLK_RIGHT);
            require(key(SDLK_RETURN)==desktop::Action::None && menu.playing());
            openPrompt();
            require(choose(444,314)==(restart?desktop::Action::Start:desktop::Action::Resign));
            require(menu.playing());
            if(!restart) {
                menu.confirmQuit(game);
                require(menu.screen()==desktop::Screen::Achievements && game.matchResult()<0);
                menu.render(false);
                require(renderer.savePng("quit-results-smoke.png"));
                require(choose(568,510)==desktop::Action::Start && menu.playing());
            }
        }
        require(menu.playing());
        require(startMatch() && game.aiRuleCountForTesting(2)==0);
        require(!menu.initiallyExplored() && game.tileVisibilityForTesting(60,2)==0);
        // A visible foreign object shows our diplomatic stance toward its owner.
        // Compare only the owner panel so changes on the map cannot satisfy the test.
        {
            const auto worker=game.objectPosition(6);
            const auto opponent=game.spawnObjectForTesting(menu.aiCiv(),83,2,worker[0]+1,worker[1]);
            require(opponent && game.selectObjectForTesting(opponent));
            game.render(renderer,960,544);
            const auto enemy=renderer.pixels();
            require(renderer.savePng("hud-enemy-smoke.png"));
            game.setDiplomacyForTesting(1,2,0);
            game.render(renderer,960,544);
            require(regionChanged({358,482,158,28},enemy));
            const auto allied=renderer.pixels();
            require(renderer.savePng("hud-ally-smoke.png"));
            game.setDiplomacyForTesting(1,2,1);
            game.render(renderer,960,544);
            require(regionChanged({358,482,158,28},allied));
            require(renderer.savePng("hud-neutral-smoke.png"));
            require(game.selectObjectForTesting(6));
            game.render(renderer,960,544);
            require(regionChanged({358,412,158,29},enemy));
            const auto workerPanel=renderer.pixels();
            // The icon and adjacent value share a localized rollover, even while paused.
            const SDL_Rect helpStrip{10,316,210,18};
            const auto hoverStat=[&](int x,int y,bool visible=true) {
                swgb::InputState pointer;
                pointer.cursorVisible=visible;
                pointer.pointerX=x;
                pointer.pointerY=y;
                game.updatePaused(0,pointer);
                game.render(renderer,960,544);
            };
            hoverStat(229,477);
            require(regionChanged(helpStrip,workerPanel));
            const auto attackHelp=renderer.pixels();
            require(renderer.savePng("hud-attack-help-smoke.png"));
            hoverStat(249,477);
            require(!regionChanged(helpStrip,attackHelp));
            hoverStat(229,498);
            require(!regionChanged(helpStrip,workerPanel)); // No empty worker armor tooltip.
            hoverStat(229,498,false);
            require(!regionChanged(helpStrip,workerPanel));
            hoverStat(229,489);
            require(!regionChanged(helpStrip,workerPanel));
            swgb::InputState toggleHelp;
            SDL_Keysym helpKey{};
            helpKey.sym=SDLK_F1;
            require(collectPanelKey(toggleHelp,helpKey,960,544));
            game.updatePaused(0,toggleHelp);
            hoverStat(229,477);
            require(game.popupHelpEnabled() && regionChanged({10,270,205,40},attackHelp));
            require(renderer.savePng("hud-extended-help-smoke.png"));
            game.updatePaused(0,toggleHelp);
            require(!game.popupHelpEnabled());
            game.clearSelectionForTesting();
            game.render(renderer,960,544);
            // A worker shows attack but has no zero-armor icon or value.
            for(int y:{470,492}) {
                require(regionChanged({222,y,18,17},workerPanel)==(y==470));
                require(regionChanged({246,y,38,17},workerPanel)==(y==470));
            }
            const auto trooper=game.spawnObjectForTesting(menu.humanCiv(),4,1,worker[0]+2,worker[1]);
            require(trooper && game.selectObjectForTesting(trooper));
            hoverStat(229,498,false);
            const auto troopPanel=renderer.pixels();
            require(regionChanged({222,492,18,17},workerPanel));
            hoverStat(229,498);
            require(regionChanged(helpStrip,troopPanel));
            require(renderer.savePng("hud-armor-help-smoke.png"));
            require(startMatch());
        }
        const auto initialTime=game.matchTime();
        require(game.selectObjectForTesting(6));
        for(int mode:{1,2,3,0}) {
            const int cx=menu.width()/2,cy=menu.height()/2;
            menu.pause();
            choose(cx,cy+17);
            require(menu.screen()==desktop::Screen::Options);
            require(menu.matchSpeed()==1);
            // Change the simulation rate independently of resolution.
            for(int speed:{0,2,1}) {
                choose(cx-265,cy-120+35*speed);
                require(menu.matchSpeed()==(speed==0?1:speed==2?0:2));
                require(choose(cx-90,cy+155)==desktop::Action::SaveSettings);
                require(menu.matchSpeed()==speed);
                choose(cx,cy+17);
            }
            const int row=mode?mode-1:3;
            const int rowY=cy+20+row*35;
            choose(cx-265,rowY);

            require(menu.width()==cx*2 && menu.height()==cy*2 && menu.preferences().matchSize!=mode);
            if(mode==1) {
                choose(cx-180,cy-120);
                key(SDLK_ESCAPE);
                require(menu.playing() && menu.preferences().matchSize==0 && menu.matchSpeed()==1);
                menu.pause();
                choose(cx,cy+17);choose(cx-153,rowY); // label also selects the mode
            }
            require(choose(cx-90,cy+155)==desktop::Action::SaveSettings);
            const auto &size=desktop::matchSizes[mode];
            require(menu.screen()==desktop::Screen::Pause && menu.preferences().matchSize==mode &&
                    menu.width()==size.width && menu.height()==size.height);
            game.render(renderer,menu.width(),menu.height());
            require(renderer.pixels().size()==size_t(size.width)*size.height*4);
            const auto name="match-"+std::to_string(size.width)+"x"+std::to_string(size.height);
            require(renderer.savePng(name+".png"));
            renderer.beginOverlay();menu.render(false);
            require(renderer.savePng(name+"-pause.png"));
            // Check the button, its black scanline and the unshaded gap.
            const auto panelPixel=[&](int x,int y,int red,int green,int blue) {
                const auto offset=4*((size.height/2-163+y)*size.width+size.width/2-140+x);
                const auto &pixels=renderer.pixels();
                return pixels[offset]==red && pixels[offset+1]==green && pixels[offset+2]==blue;
            };
            require(panelPixel(48,69,0,37,41) && panelPixel(48,71,0,0,0) &&
                    panelPixel(48,59,2,33,53));
            const auto openAbout=[&] {
                choose(size.width/2+8,size.height/2+50);
                require(menu.screen()==desktop::Screen::About && menu.overlay());
            };
            openAbout();
            renderer.beginOverlay();menu.render(false);
            require(renderer.savePng(name+"-about.png"));
            if(menu.buttons(false).front().enabled) {
                key(SDLK_TAB);
                SDL_Event overCredits{};
                overCredits.type=SDL_MOUSEMOTION;
                overCredits.motion.x=size.width/2-115;
                overCredits.motion.y=size.height/2+234;
                menu.event(overCredits,false);
                key(SDLK_RETURN); // Close remains selected.
            } else choose(size.width/2+115,size.height/2+234);
            require(menu.playing());
            menu.pause();
            key(SDLK_UP);
            // Passing over Restart must leave Enter on About.
            SDL_Event passRestart{};
            passRestart.type=SDL_MOUSEMOTION;
            passRestart.motion.x=size.width/2+8;
            passRestart.motion.y=size.height/2-16;
            menu.event(passRestart,false);
            key(SDLK_RETURN);
            require(menu.screen()==desktop::Screen::About);
            key(SDLK_ESCAPE);
            require(menu.playing());
            menu.pause();openAbout();
            if(menu.buttons(false).front().enabled) {
                choose(size.width/2-115,size.height/2+234);
                require(menu.screen()==desktop::Screen::Credits && menu.width()==800);
                SDL_Event interrupted{};
                interrupted.type=SDL_MOUSEBUTTONDOWN;
                interrupted.button.button=SDL_BUTTON_LEFT;
                menu.event(interrupted,false);
                SDL_Event lostWindow{};
                lostWindow.type=SDL_WINDOWEVENT;
                lostWindow.window.event=SDL_WINDOWEVENT_FOCUS_LOST;
                menu.event(lostWindow,false);
                interrupted.type=SDL_MOUSEBUTTONUP;
                menu.event(interrupted,false);
                require(menu.screen()==desktop::Screen::Credits);
                menu.render(false);
                require(renderer.savePng(name+"-credits.png"));
                const auto firstArt=renderer.pixels();
                key(SDLK_SPACE);
                require(menu.screen()==desktop::Screen::Credits);
                menu.advanceCredits(4000);
                menu.render(false);
                require(firstArt==renderer.pixels());
                for(int step=0;step<12;++step)menu.advanceCredits(47);
                menu.render(false);
                require(firstArt!=renderer.pixels());
                if(mode==0) {
                    // The illustration darkens but the credits ink survives
                    // the midpoint. A full-screen black overlay loses both.
                    menu.advanceCredits(10500-4000-12*47);
                    menu.render(false);
                    const auto &pixels=renderer.pixels();
                    bool lit=false,dark=false;
                    for(size_t p=0;p+3<pixels.size() && !(lit && dark);p+=4) {
                        if(pixels[p] || pixels[p+1] || pixels[p+2])lit=true;
                        else dark=true;
                    }
                    require(lit && dark);
                    key(SDLK_ESCAPE);
                } else if(mode==1)choose(403,275);
                else if(mode==2)key(SDLK_RETURN);
                else {
                    for(int step=0;step<10000 && !menu.playing();++step)menu.advanceCredits(47);
                }
            } else key(SDLK_ESCAPE);
            require(menu.playing() && game.matchTime()==initialTime);
            require(menu.width()==size.width && menu.height()==size.height);
            menu.pause();
            game.render(renderer,menu.width(),menu.height());
            choose(menu.width()/2,menu.height()/2+17);
            require(menu.screen()==desktop::Screen::Options);
            renderer.beginOverlay();menu.render(false);
            require(renderer.savePng(name+"-options.png"));
            // Hovering over Slow must not redirect keyboard navigation.
            SDL_Event overSlow{};
            overSlow.type=SDL_MOUSEMOTION;
            overSlow.motion.x=size.width/2-255;
            overSlow.motion.y=size.height/2-122;
            menu.event(overSlow,false);
            key(SDLK_TAB);key(SDLK_DOWN); // OK to Cancel to Hotkeys.
            key(SDLK_RETURN);
            require(menu.screen()==desktop::Screen::Keys && menu.width()==800 && menu.height()==600);
            menu.render(false);
            require(renderer.savePng(name+"-keys.png"));
            // Entering Hotkeys selects a group. Its first command has
            // an outline, but only a chosen command should turn yellow.
            const auto yellowRow=[&](int left,int right) {
                const auto &pixels=renderer.pixels();
                for(int y=99;y<117;++y) for(int x=left;x<right;++x) {
                    const auto i=4*(y*800+x);
                    if(pixels[i]==255 && pixels[i+1]==255 && pixels[i+2]==0)return true;
                }
                return false;
            };
            require(yellowRow(101,329) && !yellowRow(392,741));
            choose(210,385); // Reset All Keys opens a modal, even at larger match sizes.
            require(menu.buttons(false).size()==2 && menu.width()==800 && menu.height()==600);
            menu.render(false);
            require(renderer.savePng(name+"-keys-reset.png"));
            choose(209,557); // The underlying Back button must stay blocked.
            require(menu.screen()==desktop::Screen::Keys && menu.buttons(false).size()==2);
            choose(495,328);
            require(menu.screen()==desktop::Screen::Keys && menu.buttons(false).size()>2);
            choose(210,385);
            choose(304,328);
            require(menu.screen()==desktop::Screen::Keys && menu.buttons(false).size()>2);
            choose(451,107);
            menu.render(false);
            require(yellowRow(392,741));
            // A second click enters editing. Escape must leave the panel open.
            for(auto type:{SDL_MOUSEBUTTONDOWN,SDL_MOUSEBUTTONUP}) {
                SDL_Event click{};
                click.type=type;
                click.button.button=SDL_BUTTON_LEFT;
                click.button.clicks=2;
                click.button.x=451;
                click.button.y=107;
                menu.event(click,false);
            }
            key(SDLK_ESCAPE);
            require(menu.screen()==desktop::Screen::Keys);
            const auto firstBinding=[&] { return menu.buttons(false).at(12).command; };
            // Release back on a shorter group after passing over the last
            // command. Tab moves between lists, Down selects the next group.
            SDL_Event groupClick{};
            groupClick.type=SDL_MOUSEBUTTONDOWN;
            groupClick.button.button=SDL_BUTTON_LEFT;
            groupClick.button.x=145;groupClick.button.y=149;
            menu.event(groupClick,false);
            SDL_Event passRow{};
            passRow.type=SDL_MOUSEMOTION;passRow.motion.x=451;passRow.motion.y=380;
            menu.event(passRow,false);
            groupClick.type=SDL_MOUSEBUTTONUP;
            menu.event(groupClick,false);
            const int shortGroup=firstBinding();
            key(SDLK_TAB);key(SDLK_RETURN);
            require(firstBinding()==shortGroup);
            // Enter edits the focused binding. Escape cancels without closing Hotkeys.
            key(SDLK_ESCAPE);
            require(menu.screen()==desktop::Screen::Keys && firstBinding()==shortGroup);
            choose(145,149);
            key(SDLK_DOWN);
            require(firstBinding()!=shortGroup);
            choose(145,127);
            const int top=firstBinding(),overlap=menu.buttons(false).at(12+13).command;
            key(SDLK_END);
            require(firstBinding()!=top);
            key(SDLK_HOME);key(SDLK_DOWN);
            require(firstBinding()==top);
            key(SDLK_TAB);
            key(SDLK_PAGEDOWN);
            require(firstBinding()==top);
            key(SDLK_PAGEDOWN);
            require(firstBinding()==overlap);
            key(SDLK_END);
            const int bottom=firstBinding();
            require(bottom!=overlap && bottom!=top);
            const auto lastPage=menu.buttons(false);
            require(lastPage.at(12+7).label==assets.localizedString(19329) &&
                    lastPage.at(12+7).command!=lastPage.at(12+8).command);
            key(SDLK_HOME);
            require(firstBinding()==top);
            // Scroll the selected row out of view, then ask to rebind it.
            choose(736,270);
            require(firstBinding()==overlap);
            choose(486,421);
            require(firstBinding()==top);
            key(SDLK_ESCAPE);
            require(menu.screen()==desktop::Screen::Keys);
            choose(736,270);
            require(firstBinding()==overlap);
            choose(736,120);
            require(firstBinding()==top);
            choose(145,169);
            menu.render(false);
            require(renderer.savePng(name+"-economic-keys.png"));
            const int initial=firstBinding();
            choose(736,390);
            require(firstBinding()!=initial);
            menu.render(false);
            require(renderer.savePng(name+"-economic-bottom.png"));
            SDL_Event wheel{};wheel.type=SDL_MOUSEWHEEL;wheel.wheel.y=1;
#if SDL_VERSION_ATLEAST(2,26,0)
            const auto groupLabel=menu.buttons(false).front().label;
            const int scrolled=firstBinding();
            wheel.wheel.y=-1;
            wheel.wheel.mouseX=145;wheel.wheel.mouseY=385; // Reset All Keys
            menu.event(wheel,false);
            require(menu.buttons(false).front().label==groupLabel);
            wheel.wheel.mouseY=120;
            SDL_Event groupGrip{};
            groupGrip.type=SDL_MOUSEBUTTONDOWN;groupGrip.button.button=SDL_BUTTON_LEFT;
            groupGrip.button.x=344;groupGrip.button.y=120;
            menu.event(groupGrip,false);
            menu.event(wheel,false);
            groupGrip.type=SDL_MOUSEBUTTONUP;
            menu.event(groupGrip,false);
            require(menu.buttons(false).front().label!=groupLabel);
            wheel.wheel.y=1;
            menu.event(wheel,false);
            require(menu.buttons(false).front().label==groupLabel);
            wheel.wheel.mouseX=370; // gap between lists
            menu.event(wheel,false);
            require(firstBinding()==scrolled);
            wheel.wheel.mouseX=450;wheel.wheel.mouseY=421; // Change Key
            menu.event(wheel,false);
            require(firstBinding()==scrolled);
            wheel.wheel.mouseY=120;
#endif
            menu.event(wheel,false);
            require(firstBinding()==initial);
            SDL_Event drag{};drag.type=SDL_MOUSEBUTTONDOWN;drag.button.button=SDL_BUTTON_LEFT;
            drag.button.x=736;drag.button.y=120;menu.event(drag,false);
            drag.type=SDL_MOUSEBUTTONUP;drag.button.y=373;menu.event(drag,false);
            require(firstBinding()!=initial);
            choose(736,104);
            require(firstBinding()==initial);
            choose(450,380);
            key(SDLK_DOWN);
            require(firstBinding()!=initial);
            choose(145,337);
            menu.render(false);
            require(renderer.savePng(name+"-heavy-keys.png"));
            choose(345,349);
            choose(145,337);
            require(menu.buttons(false).at(12).label==assets.localizedString(19048));
            menu.render(false);
            require(renderer.savePng(name+"-temple-keys.png"));
            choose(345,349);
            choose(145,337);
            require(menu.buttons(false).at(12).label==assets.localizedString(19286));
            choose(345,349);
            choose(145,337);
            require(menu.buttons(false).at(12).label==assets.localizedString(19312));
            menu.render(false);
            require(renderer.savePng(name+"-military-unit-keys.png"));
            for(int firstLabel:{19321,19069,19013,19015}) {
                choose(345,349);
                choose(145,337);
                require(menu.buttons(false).at(12).label==assets.localizedString(firstLabel));
            }
            menu.render(false);
            require(renderer.savePng(name+"-nursery-keys.png"));
            choose(345,160);
            choose(145,232);
            menu.render(false);
            require(renderer.savePng(name+"-center-keys.png"));
            choose(145,127);
            choose(451,190);
            choose(530,420);
            key(SDLK_k);
            require(menu.preferences().hotkeys.keys==desktop::Hotkeys::defaults);
            choose(209,557);
            require(menu.screen()==desktop::Screen::Options && menu.width()==size.width);
            // Back and Escape both restore OK. Up then Enter must reopen
            // Hotkeys without touching a volume slider or committing edits.
            key(SDLK_UP);key(SDLK_RETURN);
            require(menu.screen()==desktop::Screen::Keys);
            key(SDLK_ESCAPE);
            require(menu.screen()==desktop::Screen::Options);
            key(SDLK_UP);key(SDLK_RETURN);
            require(menu.screen()==desktop::Screen::Keys);
            key(SDLK_ESCAPE);
            require(menu.screen()==desktop::Screen::Options);
            require(!menu.buildingGarrison(KMOD_NONE) && menu.buildingGarrison(KMOD_LALT) && menu.buildingGarrison(KMOD_RALT));
            choose(size.width/2+185,size.height/2-85);
            require(menu.preferences().terrainDetail==3);
            choose(size.width/2-116,size.height/2+62);
            require(menu.twoButtonMouse() && menu.preferences().twoButtonMouse);
            choose(size.width/2-116,size.height/2+97);
            require(!menu.preferences().friendOrEnemyColors);
            choose(size.width/2-116,size.height/2+27);
            require(!menu.preferences().oneClickGarrison);
            choose(size.width/2-116,size.height/2-8);
            require(menu.preferences().audioTaunts);
            require(key(SDLK_ESCAPE)==desktop::Action::Volume);
            require(menu.playing() && menu.preferences().matchSize==mode && menu.preferences().audioTaunts);
            require(menu.preferences().terrainDetail==3);
            require(menu.twoButtonMouse() && !menu.buildingGarrison(KMOD_NONE) && !menu.preferences().friendOrEnemyColors);
            if(mode==0) {
                menu.pause();
                choose(size.width/2,size.height/2+17);
                choose(size.width/2+187,size.height/2+53);
                choose(145,127);
                choose(451,190);
                choose(530,420);
                key(SDLK_k);
                choose(200,383);
                key(SDLK_RETURN);
                choose(530,420);
                key(SDLK_DELETE);
                choose(530,460);
                // Restore Delete Unit from the keyboard after clearing it.
                choose(145,107);
                choose(451,170);
                choose(530,420);
                key(SDLK_BACKSPACE);
                choose(530,420);
                key(SDLK_DELETE);
                choose(145,127);
                choose(451,190);
                choose(530,420);
                key(SDLK_F10);
                key(SDLK_k);
                choose(200,383);
                key(SDLK_ESCAPE);
                key(SDLK_ESCAPE);
                require(menu.screen()==desktop::Screen::Options);
                choose(size.width/2+220,size.height/2-50);
                choose(size.width/2-55,size.height/2+62);
                choose(size.width/2-55,size.height/2+97);
                choose(size.width/2-55,size.height/2+27);
                choose(size.width/2-55,size.height/2-8);
                require(choose(size.width/2-90,size.height/2+155)==desktop::Action::SaveSettings);
                require(menu.preferences().terrainDetail==0);
                require(menu.hotkeys().keys[desktop::Hotkeys::Technology]=='k');
                require(menu.hotkeys().keys[desktop::Hotkeys::DeleteUnit]==SDLK_DELETE);
                require(menu.preferences().friendOrEnemyColors && !menu.twoButtonMouse() && !menu.preferences().twoButtonMouse);
                require(!menu.preferences().audioTaunts && menu.preferences().oneClickGarrison && menu.buildingGarrison(KMOD_NONE));
            }
            menu.play();
            const swgb::ClassicHudLayout side(size.width,size.height);
            swgb::InputState inspect;
            inspect.screenW=size.width;inspect.screenH=size.height;
            inspect.selectPressed=true;
            inspect.pointerX=side.x(side.sideX+25);
            if(mode==0) {
                desktop::LocalChat sparse;
                desktop::LocalChat::Recordings files{};
                sparse.indexRecordings(files);
                require(!sparse.rowVoice(0) && !sparse.scrollRange());
                files[1]="01, First.mp3";
                files[42]="42, Command.mp3";
                sparse.indexRecordings(files);
                require(sparse.rowVoice(1)==42 && !sparse.rowVoice(2));
                sparse.showCommands(true);
                require(sparse.rowVoice(0)==42 && !sparse.rowVoice(1) && !sparse.scrollRange());
                const auto &voices=menu.recordings();
                int decoded=0;
                for(int id=1;id<=desktop::LocalChat::last;++id) {
                    if(voices[id].empty()) continue;
                    swgb::AudioClip clip;
                    require(swgb::loadMp3(voices[id],clip) && !clip.samples.empty());
                    ++decoded;
                }
                std::printf("CHAT: decoded %d installed taunts\n",decoded);
            }
            const auto panelKey=[&](SDL_Keycode code,Uint16 mod) {
                SDL_Keysym pressed{};
                pressed.sym=code;pressed.mod=mod;
                swgb::InputState command;
                command.screenW=size.width;command.screenH=size.height;
                if(!collectPanelKey(command,pressed,size.width,size.height,game.advancedMapEnabled()))return false;
                require(!collectPanelKey(command,pressed,size.width,size.height,game.advancedMapEnabled()));
                game.updatePaused(0,command);
                return true;
            };
            require(!panelKey(SDLK_F2,KMOD_LALT) && !panelKey(SDLK_t,KMOD_NONE) &&
                    !panelKey(SDLK_d,KMOD_LCTRL|KMOD_LALT));
            require(!game.popupHelpEnabled() && panelKey(SDLK_F1,KMOD_NONE) && game.popupHelpEnabled());
            swgb::InputState overMap;
            overMap.screenW=size.width;overMap.screenH=size.height;
            overMap.pointerX=side.x(side.mapX);overMap.pointerY=side.y(side.mapY);
            overMap.cursorVisible=true;
            game.updatePaused(0,overMap);
            game.render(renderer,size.width,size.height);
            const auto mapHelp=renderer.pixels();
            require(renderer.savePng(name+"-map-help.png"));
            // Side controls must have their own rollover without a selected unit.
            game.clearSelectionForTesting();
            auto overMenu=overMap;
            overMenu.pointerX=side.x(side.sideX+25);
            const SDL_Rect helpBody{10,int(side.y(-110)),260,25};
            auto overIdle=overMap;
            overIdle.pointerX=side.x(side.idleX+side.idleSize/2);
            overIdle.pointerY=side.y(side.idleY+side.idleSize/2);
            game.updatePaused(0,overIdle);
            game.render(renderer,size.width,size.height);
            require(regionChanged(helpBody,mapHelp) && !menu.hudShortcut(19023).empty() &&
                    !menu.hudShortcut(19068).empty());
            require(renderer.savePng(name+"-idle-help.png"));
            for(float y:{side.menuY,side.objectivesY,side.chatY,side.diplomacyY,side.treeY}) {
                overMenu.pointerY=side.y(y+9);
                game.updatePaused(0,overMenu);
                game.render(renderer,size.width,size.height);
                require(regionChanged(helpBody,mapHelp));
                if(y==side.menuY)require(renderer.savePng(name+"-menu-help.png"));
                const auto detail=renderer.pixels();
                auto away=overMenu;
                away.cursorVisible=false;
                game.updatePaused(0,away);
                game.render(renderer,size.width,size.height);
                require(regionChanged(helpBody,detail));
            }
            swgb::InputState helpClick;
            helpClick.screenW=size.width;helpClick.screenH=size.height;
            helpClick.pointerTap=true;
            helpClick.pointerX=side.x(side.helpX+10);
            helpClick.pointerY=side.y(side.helpY+10);
            game.updatePaused(0,helpClick);
            require(!game.popupHelpEnabled());
            game.updatePaused(0,overMap);
            game.render(renderer,size.width,size.height);
            require(regionChanged({10,int(side.y(-130)),260,50},mapHelp));
            using Map=swgb::ClassicHudLayout;
            const auto clickMap=[&](int button) {
                const auto c=side.mapControl(button);
                auto click=helpClick;
                click.pointerX=side.x(c.x+c.inset+c.diameter*.5f);
                click.pointerY=side.y(c.y+c.diameter*.5f);
                game.updatePaused(0,click);
            };
            require(!game.advancedMapEnabled() && game.mapTerrainVisible());
            clickMap(Map::Advanced);
            require(game.advancedMapEnabled() && game.mapFilter()==Map::Normal);
            game.render(renderer,size.width,size.height);
            require(renderer.savePng(name+"-map-controls.png"));
            if(side.scale==1.f) {
                // In this opening the camera lies inside the minimap.
                // Find its horizontal edges independently of the projection.
                const int cx=int(side.x(side.mapX)),cy=int(side.y(side.mapY));
                int edges=0;
                for(int y=cy-int(side.ry*2/3);y<cy+int(side.ry*2/3);++y) {
                    int run=0;
                    for(int x=cx-int(side.rx/2);x<cx+int(side.rx/2);++x) {
                        const auto *p=renderer.pixels().data()+4*(y*size.width+x);
                        run=p[0]==255 && p[1]==255 && p[2]==255?run+1:0;
                        if(run!=8)continue;
                        const auto *shadow=p+4*(size.width+1);
                        require(!shadow[0] && !shadow[1] && !shadow[2]);
                        ++edges;
                    }
                }
                require(edges==2);
            }
            require(menu.hudShortcut(40051).find("ALT-C")!=std::string::npos);
            require(menu.hudShortcut(4116)==menu.hudShortcut(4117) &&
                    menu.hudShortcut(4116).find("F4")!=std::string::npos);
            require(menu.hudShortcut(19299).empty());
            require(menu.hudShortcut(4124).find("(Y)")==std::string::npos &&
                    menu.hudShortcut(4124).find('Y')!=std::string::npos);
            require(menu.hudShortcut(0,desktop::GridCommand::Convert).find('C')!=std::string::npos);
            // Assigning K to the global technology tree clears Follow.
            const bool treeUsesK=menu.hotkeys().keys[desktop::Hotkeys::Technology]=='k';
            require(menu.hotkeys().keys[desktop::Hotkeys::Follow]==(treeUsesK?0:'k'));
            for(auto command:desktop::contextCommands)
                require(menu.hudShortcut(0,command).empty()==(treeUsesK && command==desktop::GridCommand::Follow));
            const auto combat=side.mapControl(Map::Combat);
            auto hoverCombat=overMap;
            hoverCombat.pointerX=side.x(combat.x+combat.inset+combat.diameter/2);
            hoverCombat.pointerY=side.y(combat.y+combat.diameter/2);
            require(panelKey(SDLK_F1,KMOD_NONE) && game.popupHelpEnabled());
            game.updatePaused(0,hoverCombat);
            game.render(renderer,size.width,size.height);
            require(renderer.savePng(name+"-combat-help.png"));
            require(panelKey(SDLK_F1,KMOD_NONE) && !game.popupHelpEnabled());
            for(int filter:{Map::Combat,Map::Economic,Map::Normal}) {
                clickMap(filter);
                require(game.mapFilter()==filter);
                game.render(renderer,size.width,size.height);
            }
            desktop::Hotkeys mapKeys;
            using MapKeys=desktop::Hotkeys;
            const bool colors=menu.preferences().friendOrEnemyColors;
            require(mapKeys.assign(MapKeys::PlayerColors,MapKeys::ctrl+'l'));
            require(!menu.handleColorKey(game,desktop::matchKey(mapKeys,desktop::hotkeySymbol(MapKeys::alt+'g'))));
            const auto mappedColors=desktop::matchKey(mapKeys,desktop::hotkeySymbol(MapKeys::ctrl+'l'));
            require(menu.handleColorKey(game,mappedColors) && menu.preferences().friendOrEnemyColors!=colors);
            require(menu.handleColorKey(game,mappedColors) && menu.preferences().friendOrEnemyColors==colors);
            swgb::InputState hiddenMap;
            collectMatchKey(hiddenMap,desktop::hotkeySymbol(MapKeys::alt+'m'));
            require(!hiddenMap.toggleDebug);
            collectMatchKey(hiddenMap,desktop::hotkeySymbol('m'));
            require(hiddenMap.toggleDebug);
            require(panelKey(SDLK_o,KMOD_LALT) && game.takeHudObjectivesRequest() && !game.takeHudObjectivesRequest());
            SDL_Event saveKey{};
            saveKey.type=SDL_KEYDOWN;saveKey.key.keysym.sym=SDLK_F12;
            require(menu.saveShortcut(saveKey));
            saveKey.key.repeat=1;
            require(!menu.saveShortcut(saveKey));
            saveKey.key.repeat=0;saveKey.key.keysym.mod=KMOD_LCTRL;
            require(!menu.saveShortcut(saveKey));
            require(panelKey(SDLK_c,KMOD_LALT) && game.mapFilter()==Map::Combat);
            require(panelKey(SDLK_r,KMOD_RALT) && game.mapFilter()==Map::Economic);
            require(panelKey(SDLK_n,KMOD_LALT) && game.mapFilter()==Map::Normal);
            require(panelKey(SDLK_m,KMOD_LALT) && !game.mapTerrainVisible());
            require(panelKey(SDLK_m,KMOD_LALT) && game.mapTerrainVisible());
            clickMap(Map::Terrain);
            require(!game.mapTerrainVisible());
            game.render(renderer,size.width,size.height);
            require(renderer.savePng(name+"-map-black.png"));
            if(side.scale==1.f) {
                // All three stock sheets have a blue diamond about six
                // horizontal radii long. Allow controls to cover a few pixels.
                int rim=0;
                for(int dy=-int(side.ry);dy<=side.ry;++dy) {
                    const int y=int(side.y(side.mapY))+dy;
                    const int half=int(side.rx*(1-std::abs(dy)/side.ry));
                    for(int sign:{-1,1})for(int dx=-4;dx<=4;++dx) {
                        const int x=int(side.x(side.mapX))+sign*half+dx;
                        const auto *p=renderer.pixels().data()+4*(y*size.width+x);
                        if(p[0]==74 && p[1]==121 && p[2]==208)++rim;
                    }
                }
                require(rim>5*side.rx);
            }
            const auto priorCamera=game.cameraForTesting();
            double flareClock=active->journal.instructionTime();
            game.setScenarioInstructionClock([&flareClock]{return flareClock;});
            require(panelKey(SDLK_f,KMOD_LALT) && game.hudTargeting());
            swgb::InputState marker=helpClick;
            if(size.width==800) {
                auto aim=marker;
                aim.pointerTap=false;aim.cursorVisible=true;
                aim.pointerX=420;aim.pointerY=236;
                game.updatePaused(0,aim);
                game.render(renderer,size.width,size.height);
                require(game.hudTargeting() && renderer.savePng(name+"-flare-target.png"));
                const auto countColor=[&](SDL_Rect box,int red,int green,int blue) {
                    int count=0;
                    const auto &pixels=renderer.pixels();
                    for(int y=box.y;y<box.y+box.h;++y)for(int x=box.x;x<box.x+box.w;++x) {
                        const int pos=4*(y*size.width+x);
                        if(pixels[pos]==red && pixels[pos+1]==green && pixels[pos+2]==blue)++count;
                    }
                    return count;
                };
                require(countColor({420,236,30,26},255,199,0)>=110);
                require(countColor({0,372,800,11},255,255,0)>100);
            }
            // Original picker and marker centers on each installed mask.
            const int flareY=side.ry==67?13:side.ry==82?14:17;
            const int flareX=side.ry==99?27:28;
            marker.pointerX=side.x(side.mapX+30);
            marker.pointerY=side.y(side.mapY+flareY);
            game.updatePaused(0,marker);
            require(!game.hudTargeting() && priorCamera==game.cameraForTesting());
            marker.pointerTap=false;
            const double placedAt=flareClock;
            flareClock+=.40;
            game.updatePaused(0,marker);
            game.render(renderer,size.width,size.height);
            require(renderer.savePng(name+"-map-flare.png"));
            if(side.scale==1.f) {
                const auto colorAt=[&](int dx,int dy,int red,int green,int blue) {
                    const auto pos=4*((int(marker.pointerY)+dy)*size.width+int(side.x(side.mapX+flareX))+dx);
                    const auto &pixels=renderer.pixels();
                    return pixels[pos]==red && pixels[pos+1]==green && pixels[pos+2]==blue;
                };
                const auto hasCross=[&](int blue) {
                    for(int d=-4;d<=4;++d)
                        if(!colorAt(d,d,255,255,blue) || !colorAt(d,-d,255,255,blue))return false;
                    return true;
                };
                const int first=hasCross(97)?97:255,other=first==97?255:97;
                require(hasCross(first));
                // Clock last advanced on the .40 redraw. Check both late
                // frames and a short gap that must not advance it again.
                struct Stage { double age; int radius,red,green,blue,crossBlue; };
                for(const auto &stage:std::array<Stage,6>{{
                    {.5,16,255,255,227,first},{.8,11,255,255,166,other},{1.2,8,255,255,97,first},
                    {1.55,6,255,247,37,other},{1.8,4,255,199,0,other},{2.15,2,191,123,0,first}}}) {
                    flareClock=placedAt+stage.age;
                    game.updatePaused(0,marker);
                    game.render(renderer,size.width,size.height);
                    const int r=stage.radius;
                    const int span=r>4?r:0; // the cross covers the innermost corners
                    for(int d=-span;d<=span;++d)for(int e:{-r,r}) {
                        require(colorAt(d,e,stage.red,stage.green,stage.blue));
                        require(colorAt(e,d,stage.red,stage.green,stage.blue));
                    }
                    require(colorAt(0,0,255,255,stage.crossBlue));
                }
                for(double age:{13.2,13.8}) {
                    flareClock=placedAt+age;
                    game.updatePaused(0,marker);
                    game.render(renderer,size.width,size.height);
                    if(age<13.6)require(hasCross(other));
                    else require(!hasCross(97) && !hasCross(255));
                }
            }
            clickMap(Map::Flare);
            require(game.handlesEscape());
            marker.menuBack=true;
            game.updatePaused(0,marker);
            require(!game.hudTargeting());
            clickMap(Map::Flare);
            marker={};
            marker.screenW=size.width;marker.screenH=size.height;
            marker.commandPressed=true;
            marker.pointerX=size.width/2;marker.pointerY=size.height/3;
            // Isolate this marker from subsequent resolution checks when
            // the journal clock resumes at its original time.
            flareClock=placedAt-14.;
            game.updatePaused(0,marker);
            require(!game.hudTargeting() && priorCamera==game.cameraForTesting());
            game.setScenarioInstructionClock([session=active.get()]{return session->journal.instructionTime();});
            clickMap(Map::Combat);
            clickMap(Map::Statistics);
            require(game.mapStatisticsVisible());
            for(int mode:{Map::Combat,Map::Economic,Map::Normal}) {
                clickMap(mode);
                game.render(renderer,size.width,size.height);
                if(size.width==800 && mode!=Map::Normal) {
                    // The Windows counters end at x=792 and y=418. Check
                    // ink extents independently of the installed language.
                    int lastX=-1,lastY=-1;
                    const auto &pixels=renderer.pixels();
                    for(int y=400;y<430;++y)for(int x=779;x<800;++x) {
                        const int pos=4*(y*size.width+x);
                        if(pixels[pos]==223 && pixels[pos+1]==223 && pixels[pos+2]==223) {
                            lastX=std::max(lastX,x);
                            lastY=y;
                        }
                    }
                    require(lastX>=790 && lastX<=793 && lastY==418);
                }
                require(renderer.savePng(name+"-statistics-"+std::to_string(mode)+".png"));
            }
            clickMap(Map::Combat);
            clickMap(Map::Advanced);
            require(!game.advancedMapEnabled() && game.mapStatisticsVisible() && game.mapFilter()==Map::Combat);
            desktop::Hotkeys bindings;
            const auto clockKey=desktop::hotkeySymbol(desktop::Hotkeys::function+11);
            require(!menu.handleClockKey(desktop::hotkeySymbol(desktop::Hotkeys::alt+desktop::Hotkeys::function+11)));
            game.render(renderer,size.width,size.height);
            const auto hiddenClock=renderer.pixels();
            require(menu.handleClockKey(clockKey));
            menu.drawGameClock(game);
            require(renderer.pixels()!=hiddenClock && renderer.savePng(name+"-clock.png"));
            require(menu.handleClockKey(clockKey));
            game.render(renderer,size.width,size.height);
            menu.drawGameClock(game);
            require(renderer.pixels()==hiddenClock);
            SDL_Keysym statsKey{};
            statsKey.sym=SDLK_F4; statsKey.mod=KMOD_LALT;
            require(!handleStatisticsKey(game,desktop::matchKey(bindings,statsKey)));
            statsKey.mod=KMOD_NONE;
            require(bindings.assign(desktop::Hotkeys::TrainScout,desktop::hotkeyCode(statsKey)));
            require(!handleStatisticsKey(game,desktop::matchKey(bindings,statsKey)) && game.mapStatisticsVisible());
            bindings.keys=desktop::Hotkeys::defaults;
            require(handleStatisticsKey(game,desktop::matchKey(bindings,statsKey)) && !game.mapStatisticsVisible());
            require(handleStatisticsKey(game,desktop::matchKey(bindings,statsKey)) && game.mapStatisticsVisible());
            clickMap(Map::Advanced);
            clickMap(Map::Statistics);
            require(!game.mapStatisticsVisible());
            clickMap(Map::Normal);
            clickMap(Map::Terrain);
            clickMap(Map::Advanced);
            require(!game.advancedMapEnabled() && game.mapTerrainVisible() && game.mapFilter()==Map::Normal);
            require(panelKey(SDLK_t,KMOD_LALT) && game.takeHudChatRequest());
            require(!panelKey(SDLK_RETURN,KMOD_LCTRL));
            require(panelKey(SDLK_RETURN,KMOD_NONE) && game.takeHudChatRequest());
            require(panelKey(SDLK_d,KMOD_RALT) && game.takeHudDiplomacyRequest());
            require(panelKey(SDLK_F2,KMOD_NONE) && game.takeHudTreeRequest());
            inspect.pointerY=side.y(side.chatY+9);
            game.updatePaused(0,inspect);
            require(game.takeHudChatRequest() && !game.takeHudChatRequest());
            menu.showChat(game);
            require(menu.overlay() && menu.width()==size.width && menu.height()==size.height);
            const int chatX=size.width/2-297,chatY=size.height/2-274+(size.height<548?12:0);
            if(game.skirmishActive()) {
                // Muting a sender must survive closing Chat and stay separate
                // from the recipient selection and the global audio setting.
                const int incoming=game.diplomacyRows().at(1).playerId;
                const auto taunts=menu.preferences().audioTaunts;
                choose(chatX+523,chatY+165);
                require(menu.mutedChatPlayers()==(1u<<incoming));
                key(SDLK_ESCAPE);
                menu.showChat(game);
                require(menu.mutedChatPlayers()==(1u<<incoming) && menu.preferences().audioTaunts==taunts);
                choose(chatX+523,chatY+165);
                require(!menu.mutedChatPlayers());
            }
            // Editing while Send is held invalidates the old click.
            SDL_Event pendingSend{};
            pendingSend.type=SDL_MOUSEBUTTONDOWN;
            pendingSend.button.button=SDL_BUTTON_LEFT;
            pendingSend.button.x=chatX+151;pendingSend.button.y=chatY+485;
            menu.event(pendingSend,false);
            SDL_Event typed{};
            typed.type=SDL_TEXTINPUT;
            SDL_strlcpy(typed.text.text,"é",sizeof typed.text.text);
            menu.event(typed,false);
            pendingSend.type=SDL_MOUSEBUTTONUP;
            require(menu.event(pendingSend,false)==desktop::Action::None && menu.chat().draft=="é");
            key(SDLK_BACKSPACE);
            // Scrolling underneath a pressed row must preserve the draft.
            const auto draftBeforeScroll=menu.chat().draft;
            const int voiceBeforeScroll=menu.chat().selected;
            SDL_Event rowPress{};
            rowPress.type=SDL_MOUSEBUTTONDOWN;
            rowPress.button.button=SDL_BUTTON_LEFT;
            rowPress.button.x=chatX+175;rowPress.button.y=chatY+391;
            menu.event(rowPress,false);
            key(SDLK_DOWN);
            rowPress.type=SDL_MOUSEBUTTONUP;
            menu.event(rowPress,false);
            require(menu.chat().first==2 && menu.chat().selected==voiceBeforeScroll &&
                    menu.chat().draft==draftBeforeScroll);
            key(SDLK_UP);
            SDL_Event scrollChat{};
            scrollChat.type=SDL_MOUSEWHEEL;
#if SDL_VERSION_ATLEAST(2,26,0)
            scrollChat.wheel.mouseX=chatX+175;
            scrollChat.wheel.mouseY=chatY+391;
#endif
            scrollChat.wheel.y=7;
            scrollChat.wheel.direction=SDL_MOUSEWHEEL_FLIPPED;
            menu.event(scrollChat,false);
            require(menu.chat().first==5 && desktop::wheelSteps(scrollChat.wheel)==-1);
            scrollChat.wheel.direction=SDL_MOUSEWHEEL_NORMAL;
            menu.event(scrollChat,false);
            require(menu.chat().first==1 && desktop::wheelSteps(scrollChat.wheel)==1);
            choose(chatX+526,chatY+461);
            require(menu.chat().first==2);
            choose(chatX+526,chatY+405);
            require(menu.chat().first==2); // Same thumb pixel as the first line.
            choose(chatX+526,chatY+389);
            require(menu.chat().first==1);
            choose(chatX+526,chatY+432);
            require(menu.chat().first==4);
            choose(chatX+526,chatY+398);
            require(menu.chat().first==1);
            SDL_Event grip{};
            grip.type=SDL_MOUSEBUTTONDOWN;grip.button.button=SDL_BUTTON_LEFT;
            grip.button.x=chatX+526;grip.button.y=chatY+405;
            menu.event(grip,false);
            SDL_Event slide{};
            slide.type=SDL_MOUSEMOTION;
            slide.motion.x=chatX+526;slide.motion.y=chatY+407;
            menu.event(slide,false);
            require(menu.chat().first==5); // First row whose thumb moves two pixels.
            grip.type=SDL_MOUSEBUTTONUP;grip.button.y=chatY+459;
            menu.event(grip,false);
            require(menu.chat().first==59);
            choose(chatX+175,chatY+454);
            require(menu.chat().selected==62);
            grip.type=SDL_MOUSEBUTTONDOWN;grip.button.y=chatY+443;
            menu.event(grip,false);
            grip.type=SDL_MOUSEBUTTONUP;grip.button.y=chatY+380;
            menu.event(grip,false);
            require(menu.chat().first==1 && menu.chat().selected==62);
            choose(chatX+70,chatY+430);
            require(menu.chat().commands && menu.chat().selected==62);
            choose(chatX+175,chatY+391);
            require(menu.chat().selected==3);
            grip.type=SDL_MOUSEBUTTONDOWN;grip.button.y=chatY+405;
            menu.event(grip,false);
            menu.event(slide,false);
            require(menu.chat().first==1); // The next command is over four pixels away.
            grip.type=SDL_MOUSEBUTTONUP;grip.button.y=chatY+459;
            menu.event(grip,false);
            choose(chatX+175,chatY+454);
            require(menu.chat().selected==42 && menu.chat().first==10);
            choose(chatX+70,chatY+395);
            require(!menu.chat().commands && menu.chat().first==1 && menu.chat().selected==42);
            choose(chatX+175,chatY+391);
            require(menu.chat().selected==1);
            // Select enters manual editing with the current audience and draft intact.
            choose(chatX+320,chatY+90); // Everyone
            choose(chatX+471,chatY+90);
            if(mode==0) {
                const auto before=menu.chat().history.size();
                for(int clicks:{1,2}) {
                    rowPress.type=SDL_MOUSEBUTTONDOWN;
                    rowPress.button.clicks=clicks;
                    menu.event(rowPress,false);
                    rowPress.type=SDL_MOUSEBUTTONUP;
                    const auto action=menu.event(rowPress,false);
                    if(clicks==1)require(action==desktop::Action::None && menu.chat().selected==1 &&
                                         menu.chat().history.size()==before);
                    else require(action==desktop::Action::LocalMessage && menu.chat().draft.empty() &&
                                 menu.chat().history.size()==before+1 && menu.chat().history.back().voice==1);
                }
            } else require(key(SDLK_RETURN)==desktop::Action::LocalMessage && menu.chat().history.back().voice==1);
            std::vector<std::string> everyone;
            for(const auto &row:game.diplomacyRows())if(!row.self)everyone.push_back(row.name);
            require(!everyone.empty() && menu.chat().history.back().recipients==everyone);
            choose(chatX+90,chatY+90); // Allies
            key(SDLK_ESCAPE);
            menu.showChat(game);
            require(menu.chatVoice()==(mode?1:0));
            SDL_Event inputText{};
            inputText.type=SDL_TEXTINPUT;
            SDL_strlcpy(inputText.text.text,"Test é",sizeof(inputText.text.text));
            menu.event(inputText,false);
            key(SDLK_LEFT);
            require(menu.chat().cursor==5);
            SDL_strlcpy(inputText.text.text,"à",sizeof(inputText.text.text));
            menu.event(inputText,false);
            require(menu.chat().draft=="Test àé" && menu.chat().cursor==7);
            choose(chatX+128,chatY+360);
            require(menu.chat().cursor==0);
            choose(chatX+512,chatY+360);
            require(menu.chat().cursor==9);
            key(SDLK_LEFT);
            require(menu.chat().cursor==7);
            key(SDLK_DELETE);
            require(menu.chat().draft=="Test à");
            key(SDLK_HOME);key(SDLK_BACKSPACE);key(SDLK_RIGHT);
            require(menu.chat().cursor==1);
            key(SDLK_END);key(SDLK_BACKSPACE);
            require(menu.chat().draft=="Test " && menu.chat().cursor==5);
            require(choose(chatX+151,chatY+485)==desktop::Action::LocalMessage && menu.chat().history.back().voice==0);
            std::vector<std::string> expectedRecipients;
            for(const auto &row:game.diplomacyRows())if(!row.self && row.ours==0)expectedRecipients.push_back(row.name);
            require(menu.chat().history.back().recipients==expectedRecipients);
            require(menu.playing());
            menu.showChat(game);
            const auto beforeEmptySend=menu.chat().history.size();
            require(choose(chatX+151,chatY+485)==desktop::Action::None && menu.playing());
            require(menu.chat().history.size()==beforeEmptySend);
            menu.showChat(game);
            choose(chatX+320,chatY+90); // Everyone
            game.render(renderer,size.width,size.height);
            renderer.beginOverlay();menu.render(false);
            require(renderer.savePng(name+"-chat.png"));
            SDL_strlcpy(inputText.text.text,"62",sizeof(inputText.text.text));
            menu.event(inputText,false);
            require(key(SDLK_KP_ENTER)==desktop::Action::LocalMessage && menu.chat().history.back().voice==62 &&
                    menu.screen()==desktop::Screen::Chat);
            require(menu.chatVoice()==(mode?62:0));
            SDL_strlcpy(inputText.text.text,"àé",sizeof(inputText.text.text));
            menu.event(inputText,false);
            key(SDLK_LEFT);
            const auto sentCount=menu.chat().history.size();
            require(sentCount>=3);
            const auto recall=[&]() { require(choose(chatX+525,chatY+361)==desktop::Action::None); };
            recall();
            require(menu.chat().selected==62 && menu.chat().draft==menu.chat().history.back().text);
            recall();
            require(!menu.chat().selected && menu.chat().draft=="Test ");
            recall();
            require(menu.chat().selected==1);
            for(size_t i=3;i<sentCount;++i) {
                recall();
                require(menu.chat().draft==menu.chat().history[sentCount-i-1].text);
            }
            recall();
            require(menu.chat().draft=="àé" && menu.chat().cursor==2 && menu.chat().history.size()==sentCount);
            key(SDLK_BACKSPACE);
            key(SDLK_DELETE);
            if(mode==0) {
                // Everyone remains selected after a one-message override.
                for(const char *text:{";team","#others","*all","normal"}) {
                    SDL_strlcpy(inputText.text.text,text,sizeof(inputText.text.text));
                    menu.event(inputText,false);
                    require(key(SDLK_RETURN)==desktop::Action::LocalMessage);
                    std::vector<std::string> names;
                    for(const auto &row:game.diplomacyRows()) {
                        if(row.self || (*text==';' && row.ours!=0) || (*text=='#' && row.ours==0))continue;
                        names.push_back(row.name);
                    }
                    require(menu.chat().history.back().recipients==names);
                }
                // A long draft must not look empty after holding Backspace.
                SDL_strlcpy(inputText.text.text,"WWWWWWWWWWWWWWWWWWWW",sizeof(inputText.text.text));
                for(int i=0;i<4;++i)menu.event(inputText,false);
                renderer.beginOverlay();menu.render(false);
                require(menu.chat().firstVisible>0 && menu.chat().cursor==65);
                key(SDLK_BACKSPACE);
                SDL_strlcpy(inputText.text.text,"éx",sizeof(inputText.text.text));
                menu.event(inputText,false);
                require(menu.chat().draft==std::string(64,'W')+"é" && menu.chat().cursor==66);
                for(int i=0;i<20;++i)key(SDLK_BACKSPACE);
                renderer.beginOverlay();menu.render(false);
                require(menu.chat().cursor==45 && menu.chat().firstVisible<menu.chat().cursor);
                for(int i=0;i<45;++i)key(SDLK_BACKSPACE);
                // A long unbroken message scrolls over multiple display
                // rows without splitting the message used for recall.
                for(int i=0;i<64;++i)key(SDLK_PAGEUP);
                SDL_strlcpy(inputText.text.text,"WWWWWWWWWWWWWWWWWWWW",sizeof(inputText.text.text));
                const int oldOffset=menu.chat().historyOffset;
                for(int i=0;i<4;++i)menu.event(inputText,false);
                require(key(SDLK_RETURN)==desktop::Action::LocalMessage);
                require(menu.chat().history.back().text==std::string(65,'W'));
                for(int i=0;i<64;++i)key(SDLK_PAGEUP);
                require(menu.chat().historyOffset>oldOffset+1);
                for(int line=0;line<66;++line) {
                    const auto text="line "+std::to_string(line);
                    SDL_strlcpy(inputText.text.text,text.c_str(),sizeof(inputText.text.text));
                    menu.event(inputText,false);
                    require(key(SDLK_RETURN)==desktop::Action::LocalMessage);
                }
                require(menu.chat().history.size()==64 && menu.chat().history.front().text=="line 2");
                choose(chatX+175,chatY+391);
                const auto draft=menu.chat().draft;
                const int selected=menu.chat().selected;
#if SDL_VERSION_ATLEAST(2,26,0)
                const int firstVoice=menu.chat().first;
                scrollChat.wheel.mouseY=chatY+330;
                scrollChat.wheel.y=2;
                menu.event(scrollChat,false);
                require(menu.chat().historyOffset==2 && menu.chat().first==firstVoice);
                scrollChat.wheel.mouseY=chatY+360; // Draft
                menu.event(scrollChat,false);
                require(menu.chat().historyOffset==2 && menu.chat().first==firstVoice);
                scrollChat.wheel.mouseY=chatY+330;
                scrollChat.wheel.direction=SDL_MOUSEWHEEL_FLIPPED;
                menu.event(scrollChat,false);
                require(!menu.chat().historyOffset && menu.chat().first==firstVoice);
                require(menu.chat().selected==selected && menu.chat().draft==draft);
#endif
                key(SDLK_PAGEUP);
                const int page=menu.chat().historyOffset;
                require(page>0 && menu.chat().selected==selected && menu.chat().draft==draft);
                for(int i=0;i<64;++i)require(key(SDLK_PAGEUP)==desktop::Action::None);
                require(menu.chat().historyOffset==64-page);
                game.render(renderer,size.width,size.height);
                renderer.beginOverlay();menu.render(false);
                require(renderer.savePng(name+"-chat-oldest.png"));
                for(int i=0;i<64;++i)key(SDLK_PAGEDOWN);
                require(!menu.chat().historyOffset && menu.chat().draft==draft);
                key(SDLK_PAGEUP);
                require(key(SDLK_RETURN)==desktop::Action::LocalMessage && !menu.chat().historyOffset);
                key(SDLK_ESCAPE);
                const auto older=desktop::hotkeySymbol(desktop::Hotkeys::pageUp);
                const auto newer=desktop::hotkeySymbol(desktop::Hotkeys::pageDown);
                const Uint32 tick=0xffffff00u;
                require(menu.playing() && menu.reviewChat(older,tick));
                require(menu.reviewedChat(tick)==&menu.chat().history.back());
                require(menu.reviewChat(older,tick) && menu.reviewedChat(tick)->text=="line 65");
                for(int i=0;i<70;++i)menu.reviewChat(older,tick);
                require(menu.reviewedChat(tick)->text=="line 3");
                require(menu.reviewChat(newer,tick) && menu.reviewedChat(tick)->text=="line 4");
                const auto *review=menu.reviewedChat(tick+4999);
                require(review!=nullptr);
                game.render(renderer,size.width,size.height,true,0,&review->text);
                require(renderer.savePng(name+"-chat-review.png"));
                require(menu.reviewedChat(tick+4999) && !menu.reviewedChat(tick+5000));
                require(menu.reviewChat(older,tick+5001) && menu.reviewedChat(tick+5001)==&menu.chat().history.back());
                menu.resetChat();
                require(menu.reviewChat(older,tick+5002) && !menu.reviewedChat(tick+5002));
                menu.showChat(game);
            }
            if(mode==1) choose(chatX+360,chatY+485);
            else key(SDLK_ESCAPE);
            require(menu.playing());
            inspect.pointerY=side.y(side.diplomacyY+9);
            game.updatePaused(0,inspect);
            require(game.takeHudDiplomacyRequest());
            menu.showDiplomacy(game);
            require(menu.overlay() && menu.width()==size.width && menu.height()==size.height);
            game.render(renderer,size.width,size.height);
            renderer.beginOverlay();menu.render(false);
            require(renderer.savePng(name+"-diplomacy.png"));
            // The question mark and help dismissal must not close Diplomacy.
            choose(size.width/2+329,size.height/2+161);
            choose(size.width/2-11,size.height/2+161);
            game.render(renderer,size.width,size.height);
            renderer.beginOverlay();menu.render(false);
            require(renderer.savePng(name+"-diplomacy-help.png"));
            key(SDLK_ESCAPE);
            require(menu.screen()==desktop::Screen::Diplomacy);
            if(mode==1) choose(size.width/2+236,size.height/2+201);
            else key(SDLK_ESCAPE);
            require(menu.playing());
            inspect.pointerY=side.y(side.treeY+9);
            game.updatePaused(0,inspect);
            require(game.takeHudTreeRequest() && !game.takeHudTreeRequest());
            menu.showTechnology(game,assets);
            require(menu.overlay() && menu.screen()==desktop::Screen::Technology);
            renderer.beginOverlay();menu.render(false);
            require(renderer.savePng(name+"-tree.png"));
            const auto firstPage=renderer.pixels();
            if(mode==1) {
                SDL_Event hover{};
                hover.type=SDL_MOUSEMOTION;hover.motion.x=540;hover.motion.y=95;
                menu.event(hover,false);
                renderer.beginOverlay();menu.render(false);
                require(firstPage!=renderer.pixels());
                require(renderer.savePng(name+"-tree-hover.png"));
                SDL_Event leave{};
                leave.type=SDL_WINDOWEVENT;
                leave.window.event=SDL_WINDOWEVENT_LEAVE;
                menu.event(leave,false);
                renderer.beginOverlay();menu.render(false);
                require(firstPage==renderer.pixels());
            }
            key(SDLK_RIGHT);
            renderer.beginOverlay();menu.render(false);
            require(firstPage!=renderer.pixels());
            const int selectorY=mode==0?83:90;
            const auto nextPage=renderer.pixels();
            choose(100,selectorY);
            key(SDLK_RETURN);
            renderer.beginOverlay();menu.render(false);
            require(nextPage==renderer.pixels());
            key(SDLK_LEFT);
            renderer.beginOverlay();menu.render(false);
            require(firstPage==renderer.pixels());
            choose(100,selectorY);
            key(SDLK_ESCAPE);
            require(menu.screen()==desktop::Screen::Technology);
            choose(100,selectorY);
            choose(100,selectorY+48);
            renderer.beginOverlay();menu.render(false);
            require(firstPage!=renderer.pixels());
            require(renderer.savePng(name+"-tree-other.png"));
            choose(100,selectorY);
            key(SDLK_UP);key(SDLK_RETURN);
            renderer.beginOverlay();menu.render(false);
            require(firstPage==renderer.pixels());
            // The navigation sprites must preserve the keyboard page order.
            const int treeLeft=(size.height==1024?452:size.height==768?352:340)+172;
            choose(treeLeft+93,size.height-12);
            renderer.beginOverlay();menu.render(false);
            require(firstPage!=renderer.pixels());
            choose(treeLeft+33,size.height-12);
            SDL_Event closeHover{};
            closeHover.type=SDL_MOUSEMOTION;
            closeHover.motion.x=size.width-70;closeHover.motion.y=size.height-12;
            menu.event(closeHover,false);
            renderer.beginOverlay();menu.render(false);
            require(firstPage==renderer.pixels());
            if(mode==1) choose(size.width-70,size.height-20);
            else key(SDLK_ESCAPE);
            require(menu.playing());
            menu.pause();
            if(mode==2 || mode==3) {
                const swgb::ClassicHudLayout hud(size.width,size.height);
                const swgb::ClassicHudLayout legacy(size.width,size.height,true);
                require(hud.top==(mode==2?568:774) && legacy.top<hud.top);
                require(hud.slot(mode==2?16:27,mode==2?586:803)==0);
                require(hud.slot(mode==2?163:200,mode==2?733:976)==15);
                require(hud.slot(mode==2?57:68,mode==2?586:803)==-1);
                const auto center=hud.project(48,48,96);
                require(center[0]==(mode==2?770:966) && center[1]==(mode==2?681:919));
                for(int tx:{1,48,95}) for(int ty:{1,48,95}) {
                    const auto point=hud.project(tx,ty,96);
                    float x,y;
                    require(hud.mapPoint(point[0],point[1],96,x,y) &&
                            std::abs(x-tx)<.001f && std::abs(y-ty)<.001f);
                }
                // Screen-space button corners from the two larger GAME.SIN layouts.
                swgb::InputState click;
                click.screenW=size.width; click.screenH=size.height;
                click.selectPressed=true;
                click.pointerX=mode==2?959:1206;
                click.pointerY=mode==2?617:841;
                game.updatePaused(0,click);
                require(game.takeHudMenuRequest());
                click.pointerX+=49;
                click.pointerY=(mode==2?644:870)+18;
                game.updatePaused(0,click);
                require(game.takeHudObjectivesRequest());
                click.pointerX+=1;
                game.updatePaused(0,click);
                require(!game.takeHudObjectivesRequest());
            }
            if(mode!=0) {
                // Check the portrait border and health bar against the original
                // Command Center placement, independent of the command grid.
                require(game.selectObjectForTesting(game.commandCenterId(1)));
                game.render(renderer,size.width,size.height);
                const int px=mode==1?180:mode==2?250:310;
                const int py=mode==1?477:mode==2?623:850;
                const auto colorAt=[&](int x,int y,int red,int green,int blue) {
                    const auto *p=renderer.pixels().data()+4*(y*size.width+x);
                    return p[0]==red && p[1]==green && p[2]==blue;
                };
                for(int offset=0;offset<40;++offset) {
                    require(colorAt(px+offset,py,255,201,121));
                    require(colorAt(px+offset,py+39,255,201,121));
                    require(colorAt(px+offset,py+42,0,255,0));
                }
                require(renderer.savePng(name+"-center.png"));
                // At 200 food the Windows Command Center shades the Tech 2 button.
                const float food=game.resource(1,0);
                const auto funded=renderer.pixels();
                game.setResourceForTesting(1,0,200);
                game.render(renderer,size.width,size.height);
                const int left=mode==1?8:mode==2?18:29;
                const int top=mode==1?517:mode==2?672:907;
                int changed=0;
                for(int y=top;y<top+36;++y) for(int x=left;x<left+36;++x) {
                    const auto *old=funded.data()+4*(y*size.width+x);
                    if((x+y)%2) {
                        require(colorAt(x,y,0,0,0));
                        if(old[0] || old[1] || old[2]) ++changed;
                    } else require(colorAt(x,y,old[0],old[1],old[2]));
                }
                require(changed>0 && renderer.savePng(name+"-low-food.png"));
                // Reducing the number of digits keeps food aligned to the same edge.
                const int foodRight=mode==1?572:mode==2?755:946;
                const int foodY=mode==1?439:mode==2?577:791;
                const auto rightEdge=[&] {
                    for(int x=foodRight+3;x>=foodRight-30;--x) for(int y=foodY;y<foodY+9;++y) {
                        const auto *p=renderer.pixels().data()+4*(y*size.width+x);
                        if(p[0]>192 && p[1]>192 && p[2]>192) return x;
                    }
                    return -1;
                };
                require(std::abs(rightEdge()-foodRight)<=2);
                // Capture all four counters at the standard Tiny Desert opening.
                const float carbon=game.resource(1,1),ore=game.resource(1,2),nova=game.resource(1,3);
                game.setResourceForTesting(1,1,200);
                game.setResourceForTesting(1,2,250);
                game.setResourceForTesting(1,3,100);
                game.render(renderer,size.width,size.height);
                require(renderer.savePng(name+"-inventory.png"));
                game.setResourceForTesting(1,1,carbon);
                game.setResourceForTesting(1,2,ore);
                game.setResourceForTesting(1,3,nova);
                game.setResourceForTesting(1,0,8);
                game.render(renderer,size.width,size.height);
                require(std::abs(rightEdge()-foodRight)<=2);
                game.setResourceForTesting(1,0,food);
                require(game.selectObjectForTesting(6));
            }
            choose(size.width/2,size.height/2+90);
            require(menu.playing() && game.matchTime()==initialTime);
        }
        menu.showAchievements(game);
        require(!game.matchHistory().samples.empty());
        // Compare rendered column hints on both sides of the measured
        // Windows hit boundaries. The score page has no sixth column.
        const auto renderedHint=[&]() {
            menu.render(false);
            std::vector<uint8_t> region;
            const auto &pixels=renderer.pixels();
            for(int row=486;row<539;++row) {
                const auto start=pixels.begin()+(row*menu.width()+42)*4;
                region.insert(region.end(),start,start+463*4);
            }
            return region;
        };
        const auto resultHint=[&](int x,int y) {
            SDL_Event motion{};
            motion.type=SDL_MOUSEMOTION;motion.motion.x=x;motion.motion.y=y;
            menu.event(motion,false);
            return renderedHint();
        };
        const auto blank=resultHint(144,100);
        const auto militaryHint=resultHint(236,562);
        const auto scoreHint=resultHint(128,562);
        require(militaryHint!=blank && scoreHint!=militaryHint);
        key(SDLK_TAB);
        require(renderedHint()==scoreHint);
        const auto scoreColumn=resultHint(160,100);
        key(SDLK_UP);
        require(renderedHint()==scoreColumn);
        for(int col=0;col<5;++col) {
            const int start=col?146+94*col:145;
            const auto help=resultHint(start,47);
            require(help!=blank && help==resultHint(239+94*col,466));
            require(help!=resultHint(start-1,100));
        }
        require(blank==resultHint(616,100) && blank==resultHint(400,46) && blank==resultHint(400,467));
        for(int tab=0;tab<6;++tab) {
            choose(128+108*tab,562);
            require(menu.screen()==desktop::Screen::Achievements);
            menu.render(false);
            const auto resultPixel=[&](int x,int y,int red,int green,int blue) {
                const auto offset=4*(y*menu.width()+x);
                const auto &pixels=renderer.pixels();
                return pixels[offset]==red && pixels[offset+1]==green && pixels[offset+2]==blue;
            };
            // Both selected and raised tabs preserve the red edge. The close
            // control uses the results palette, including the shaded inset.
            for(int x:{85,193,301,409,518,625})require(resultPixel(x,550,173,25,0));
            require(resultPixel(777,4,173,25,0) && resultPixel(779,8,39,42,48) &&
                    resultPixel(780,8,9,14,8) && resultPixel(646,502,128,0,0));
            if(tab==5) {
                require(resultPixel(30,35,173,25,0) && resultPixel(779,36,8,14,13));
                require(resultPixel(779,485,173,25,0) && resultPixel(778,484,96,106,123));
                require(resultPixel(69,60,255,255,255) && resultPixel(70,60,0,0,0));
                require(resultPixel(759,408,0,0,0) && resultPixel(564,468,244,78,46));
                for(int y=409;y<414;++y)require(resultPixel(759,y,255,255,255));
            }
            require(renderer.savePng(("results-"+std::to_string(tab)+"-smoke.png").c_str()));
        }
        {
            // A concession removes a diplomacy row, but both civilization
            // labels must remain on the same initial timeline bands.
            auto match=std::make_unique<swgb::Game>(assets);
            require(match->initSkirmish(14,&error,false,1,3,75,true));
            const auto timeline=[&]() {
                menu.showAchievements(*match);
                choose(672,562);
                menu.render(false);
            };
            timeline();
            const auto before=renderer.pixels();
            require(match->loadAiSourceForTesting(2,"timeline-concession",
                "(defrule (true) => (resign) (disable-self))",{},&error));
            match->update(0,{});
            for(int i=0;i<3;++i)match->update(.1f,{});
            require(match->matchResult()==1 && match->diplomacyRows().size()==1);
            timeline();
            for(int y=61;y<409;++y) {
                const int start=4*(y*menu.width()+71);
                require(std::equal(before.begin()+start,before.begin()+start+155*4,renderer.pixels().begin()+start));
            }
        }
        {
            auto demo=std::make_unique<swgb::Game>(assets);
            require(demo->initSkirmish(0x5A17,&error));
            const auto center=demo->commandCenterId(1);
            desktop::SkirmishSave jumps;
            desktop::Preferences jumpSetup;
            jumpSetup.explored=true;jumpSetup.population=200;jumpSetup.conquest=false;
            jumps.start(jumpSetup,false);
            require(!jumps.returnToView(*demo));
            const auto home=buildingJump(desktop::hotkeySymbol('h'));
            require(center && home==16319 && jumps.selectBuilding(*demo,home) && demo->objectSelected(center));
            require(!jumps.selectBuilding(*demo,buildingJump(desktop::hotkeySymbol(desktop::Hotkeys::ctrl+'c'))) &&
                    demo->objectSelected(center));
            const auto save=std::filesystem::temp_directory_path()/
                ("gg-building-jump-"+std::to_string(SDL_GetPerformanceCounter()));
            const int initialSpeed=menu.matchSpeed();
            menu.setMatchSpeed(jumps.speedIndex());
            const auto speedKey=[&](int code,int expected) {
                require(menu.handleSpeedKey(desktop::hotkeySymbol(code)));
                jumps.setSpeed(menu.matchSpeed());
                require(menu.matchSpeed()==expected && jumps.speedIndex()==expected);
            };
            require(!menu.handleSpeedKey(desktop::hotkeySymbol(desktop::Hotkeys::ctrl+desktop::Hotkeys::keypadMinus)));
            speedKey(desktop::Hotkeys::keypadMinus,0);
            speedKey(desktop::Hotkeys::keypadMinus,0);
            speedKey(desktop::Hotkeys::keypadPlus,1);
            speedKey(desktop::Hotkeys::keypadPlus,2);
            speedKey(desktop::Hotkeys::keypadPlus,2);
            menu.setMatchSpeed(initialSpeed);
            require(jumps.write(save,*demo));
            desktop::SkirmishSave reader;
            auto replay=std::make_unique<swgb::Game>(assets);
            auto matchFile=desktop::SkirmishSave::openSlot(save);
            require(desktop::SkirmishSave::campaignSlot(matchFile)==false);
            const bool restored=reader.load(std::move(matchFile),*replay,error);
            std::filesystem::remove(save);
            require(restored && reader.speedIndex()==2 && replay->objectSelected(center));
            require(!reader.jumpToGatherPoint(*replay));
            require(replay->setGatherPointForTesting(center,12,16,center) && !reader.jumpToGatherPoint(*replay));
            require(replay->setGatherPointForTesting(center,12,16));
            replay->lookAt(12,16);
            const auto rallyCamera=replay->cameraForTesting();
            replay->lookAt(5,5);
            require(reader.jumpToGatherPoint(*replay) && replay->cameraForTesting()==rallyCamera &&
                    replay->objectSelected(center));
            require(reader.jumpToGatherPoint(*replay)); // Same view must keep the previous jump.
            require(reader.returnToView(*replay));
            const auto previous=replay->cameraForTesting();
            replay->lookAt(5,5);
            require(previous==replay->cameraForTesting());
            require(reader.returnToView(*replay) && replay->cameraForTesting()==rallyCamera &&
                    replay->objectSelected(center));
            const auto second=replay->spawnObjectForTesting(1,109,1,25,25);
            require(second && replay->selectNextBuilding(home) && replay->objectSelected(second));
            require(replay->selectNextBuilding(home) && replay->objectSelected(center));
            std::vector<uint32_t> depots;
            for(int slot=desktop::Hotkeys::FindAirbase;slot<desktop::Hotkeys::CenterAlternate;++slot) {
                const auto code=desktop::Hotkeys::defaults[slot];
                const auto id=buildingJump(desktop::hotkeySymbol(code));
                if(id==home)continue;
                const auto &units=assets.dat().civs[1].units;
                const auto unit=std::find_if(units.begin(),units.end(),[&](const auto &u) {
                    return u.exists && (!u.civilization || u.civilization==1) && u.type==swgb::dat::UT_Building && u.hotKeyId==id && u.hitPoints>0;
                });
                require(id && unit!=units.end());
                // Select any existing starter (Power Core or Troop Center)
                // before testing that the next jump reaches the new building.
                replay->selectNextBuilding(id);
                const auto building=replay->spawnObjectForTesting(1,int(unit-units.begin()),1,30,30);
                require(building && replay->selectNextBuilding(id) && replay->objectSelected(building));
                if(unit->id==68 || unit->id==323 || unit->id==562 || unit->id==584)depots.push_back(building);
            }
            require(depots.size()==4 && replay->selectObjectForTesting(depots.front()));
            for(size_t i=1;i<depots.size();++i)
                require(reader.selectBuilding(*replay,swgb::Game::resourceBuildingCommand) &&
                        replay->objectSelected(depots[i]));
            const int turretKey=buildingJump(desktop::hotkeySymbol(desktop::Hotkeys::ctrl+'v'));
            require(turretKey==16372);
            std::vector<uint32_t> towers;
            for(int id:{79,234,235}) {
                const auto tower=replay->spawnObjectForTesting(1,id,1,22+int(towers.size())*3,20);
                require(tower!=0);
                towers.push_back(tower);
            }
            for(auto tower:towers)
                require(replay->selectNextBuilding(turretKey) && replay->objectSelected(tower));
            require(replay->selectNextBuilding(turretKey) && replay->objectSelected(towers.front()));
            demo->clearSelectionForTesting();
            const auto &h=demo->matchHistory();
            const int workers=h.workerHigh[0];
            for(int i=0;i<45;++i)demo->update(1.f/30,{});
            const auto worker=demo->spawnObjectForTesting(1,83,1,17,16);
            require(worker!=0);
            const auto enemy=demo->spawnObjectForTesting(1,307,2,20,16);
            int warnings=0;
            demo->setClassicHud(true);
            demo->setInterfaceSoundPlayer([&](int id){if(id==50315)++warnings;});
            require(!jumps.goToNotification(*demo));
            require(enemy && demo->damageObjectForTesting(worker,1,enemy));
            require(demo->damageObjectForTesting(worker,1,enemy) && warnings==1);
            demo->render(renderer,800,600);
            auto warningPixels=[&](uint8_t gb) {
                int count=0;
                const auto &pixels=renderer.pixels();
                for(int y=160;y<180;++y) for(int x=4;x<480;++x) {
                    const auto i=4*(800*y+x);
                    if(pixels[i]==255 && pixels[i+1]==gb && pixels[i+2]==gb) ++count;
                }
                return count;
            };
            require(warningPixels(100)>100 && renderer.savePng("attack-notice-smoke.png"));
            require(demo->selectObjectForTesting(center) && demo->lookAtObject(worker));
            const auto attackSite=demo->cameraForTesting();
            demo->lookAt(5,5);
            require(jumps.goToNotification(*demo) && demo->cameraForTesting()==attackSite);
            require(demo->objectSelected(center));
            demo->clearSelectionForTesting();
            {
                auto wild=std::make_unique<swgb::Game>(assets);
                require(wild->initSkirmish(0x5A17,&error));
                wild->setClassicHud(true);
                const auto victim=wild->spawnObjectForTesting(1,83,1,17,16);
                const auto beast=wild->spawnObjectForTesting(0,126,0,18,16);
                require(victim && beast && wild->damageObjectForTesting(victim,1,beast));
                wild->render(renderer,800,600);
                require(warningPixels(255)>100 && warningPixels(100)==0);
                require(renderer.savePng("wildlife-notice-smoke.png"));
                require(wild->goToLastNotification());
                const auto site=wild->cameraForTesting();
                require(wild->lookAtObject(victim) && wild->cameraForTesting()==site);
                require(wild->initSkirmish(0x5A17,&error) && !wild->goToLastNotification());
                const auto producer=wild->commandCenterId(1),foe=wild->commandCenterId(2);
                require(producer && foe && wild->queueUnitForTesting(foe,83));
                const auto finish=[&](uint32_t id) {
                    for(int i=0;i<60 && wild->productionQueueSizeForTesting(id);++i)wild->update(1.f/30,{});
                    require(!wild->productionQueueSizeForTesting(id));
                };
                finish(foe);
                require(!wild->goToLastNotification());
                const auto checkNotice=[&](int label,uint32_t site,const char *shot) {
                    auto pattern=assets.localizedString(label);
                    const auto marker=pattern.find("%s");
                    const auto &actual=wild->statusMessageForTesting();
                    if(marker!=std::string::npos) {
                        const auto suffix=pattern.substr(marker+2);
                        require(actual.size()>pattern.size()-2 && actual.find(pattern.substr(0,marker))==0 &&
                                actual.compare(actual.size()-suffix.size(),suffix.size(),suffix)==0);
                    }
                    require(wild->lookAtObject(site));
                    const auto target=wild->cameraForTesting();
                    wild->lookAt(5,5);
                    require(wild->goToLastNotification() && wild->cameraForTesting()==target);
                    wild->render(renderer,800,600);
                    require(renderer.savePng(shot));
                };
                require(wild->queueUnitForTesting(producer,83));
                finish(producer);
                checkNotice(37159,producer,"training-notice-smoke.png");
                require(wild->queueTechnologyForTesting(producer,1));
                finish(producer);
                checkNotice(37157,producer,"research-notice-smoke.png");
                const auto builder=wild->spawnObjectForTesting(1,83,1,17,16);
                const auto prefab=wild->spawnFoundationForTesting(1,70,1,24,24,{builder});
                require(prefab && wild->completeFoundationForTesting(prefab));
                for(int i=0;i<10;++i)wild->update(1.f/30,{});
                checkNotice(37158,prefab,"construction-notice-smoke.png");
                int announcements=0;
                wild->setInterfaceSoundPlayer([&](int id){if(id==50302)++announcements;});
                const auto previous=wild->cameraForTesting();
                const auto opponent=wild->matchScores().at(1).name;
                for(int age=1;age<=3;++age) {
                    require(wild->queueTechnologyForTesting(foe,age));
                    finish(foe);
                    auto text=assets.localizedString(3035+age);
                    if(text.empty())text="%s advanced to Tech Level "+std::to_string(age+1)+".";
                    const auto at=text.find("%s");
                    require(at!=std::string::npos && !opponent.empty());
                    text.replace(at,2,opponent);
                    require(announcements==age && wild->statusMessageForTesting()==text);
                    wild->render(renderer,800,600);
                    require(warningPixels(255)>100 && warningPixels(100)==0);
                }
                // A duplicate queue entry or private research must not broadcast another advance.
                for(int tech:{3,174}) {
                    require(wild->queueTechnologyForTesting(foe,tech));
                    finish(foe);
                    require(announcements==3);
                }
                wild->lookAt(5,5);
                require(wild->goToLastNotification() && wild->cameraForTesting()==previous);
                wild->setInterfaceSoundPlayer({});
            }
            demo->setInterfaceSoundPlayer({});
            const auto monument=demo->spawnFoundationForTesting(1,276,1,24,24,{worker});
            require(monument && demo->completeFoundationForTesting(monument));
            require(demo->researchTechnologyForTesting(1,1));
            for(int i=0;i<30;++i)demo->update(1.f/30,{});
            require(demo->goToLastNotification() && demo->cameraForTesting()==attackSite);
            require(h.monuments[0]==1 && h.events.size()==1 && !h.events.front().destroyed);
            require(demo->damageObjectForTesting(monument,100000));
            for(int i=0;i<30;++i)demo->update(1.f/30,{});
            require(h.events.size()==2 && h.events.back().destroyed && h.monuments[0]==1);
            demo->resignSkirmish();
            require(h.levels[0][0]==2 && h.workerHigh[0]==workers+1 &&
                    h.samples.back().population[0]>h.samples.front().population[0]);
            menu.showAchievements(*demo);
        }
        menu.render(false);
        require(renderer.savePng("results-awards-smoke.png"));
        choose(560,562);
        menu.render(false);
        require(renderer.savePng("society-change-smoke.png"));
        choose(672,562);
        require(menu.screen()==desktop::Screen::Achievements);
        menu.render(false);
        require(renderer.savePng("timeline-change-smoke.png"));
        choose(709,512);
        require(menu.screen()==desktop::Screen::Main);
        menu.showAchievements(game);
        choose(785,12);
        require(menu.screen()==desktop::Screen::Main);
        menu.showAchievements(game);
        key(SDLK_TAB);
        key(SDLK_TAB);
        key(SDLK_RETURN);
        require(menu.screen()==desktop::Screen::Main);
        menu.showAchievements(game);
        key(SDLK_DOWN);
        require(key(SDLK_RETURN)==desktop::Action::Start && menu.playing());
        menu.showAchievements(game);
        require(choose(568,510)==desktop::Action::Start && menu.playing());
        std::fprintf(stderr,"RESULTS PASS: six results pages, main menu, close and replay dispatch\n");
        game.clearSelectionForTesting();
        game.render(renderer,960,544);
        float workerX,workerY; require(game.objectScreenPosition(8,960,544,workerX,workerY));
        // A paused minimap drag records camera deltas, not a selection box.
        {
            auto demo=std::make_unique<swgb::Game>(assets);
            demo->setClassicHud(true);
            desktop::SkirmishSave::resetView(*demo);
            require(demo->initSkirmish(0x5A17,&error));
            desktop::SkirmishSave journal;
            desktop::Preferences setup;
            setup.explored=true;setup.population=200;setup.conquest=false;
            journal.start(setup,false);
            journal.syncHud(*demo,800);
            const swgb::ClassicHudLayout map(800,600);
            const auto middle=map.project(32,32,64);
            swgb::Game::MinimapGrab grab;
            swgb::InputState click;
            click.screenW=800;click.screenH=600;
            click.pointerX=middle[0];click.pointerY=middle[1];click.selectPressed=true;
            const auto step=[&](swgb::InputState frame) {
                demo->prepareMinimapDrag(frame,grab);
                require(!frame.boxSelectActive && !frame.boxSelectCommit);
                journal.frame(1000,.025f,frame,true);
                demo->updatePaused(.025f,frame);
            };
            // The same pixel was a continuous (32,32) in earlier saves.
            // Replaying both frame kinds must also preserve the subsequent drag.
            click.legacyMapClick=true;
            step(click);
            const auto oldCenter=demo->cameraForTesting();
            click.legacyMapClick=false;
            step(click);
            const auto before=demo->cameraForTesting();
            require(before[0]==oldCenter[0]+48 && before[1]==oldCenter[1]);
            click.selectPressed=false;
            click.boxStartX=middle[0]+4;click.boxStartY=middle[1]+2;
            for(int offset:{10,20}) {
                click.boxSelectActive=click.pointerHeld=offset==10;
                click.boxSelectCommit=offset==20;
                click.boxEndX=click.pointerX=click.boxStartX+offset;
                click.boxEndY=click.pointerY=click.boxStartY;
                step(click);
                const auto after=demo->cameraForTesting();
                // (600,530) and (610,530) select original tiles (34,36)
                // and (36,38), respectively. Both follow tile centers.
                require(std::abs(after[0]-(offset==10?7:11)*48)<.01f &&
                        std::abs(after[1]-before[1]-2*24)<.01f && demo->matchTime()==0);
            }
            require(!grab);
            const auto path=std::filesystem::temp_directory_path()/
                ("gg-map-drag-"+std::to_string(SDL_GetPerformanceCounter()));
            require(journal.write(path,*demo));
            desktop::SkirmishSave reader;
            auto replay=std::make_unique<swgb::Game>(assets);
            replay->setClassicHud(true);
            const bool restored=reader.load(path,*replay,error);
            std::filesystem::remove(path);
            require(restored && replay->cameraForTesting()==demo->cameraForTesting());
            require(replay->goToPreviousView() && replay->cameraForTesting()==oldCenter);
        }
        // Inclusive viewport edges for the same Tiny map camera at each
        // stock resolution, relative to the installed minimap mask.
        {
            using Box=swgb::MinimapView::Bounds;
            const auto checkViewport=[&](int height,int columns,int rows,Box expected) {
                const auto *view=assets.minimapView(height,120);
                require(view!=nullptr);
                const Box box=view->bounds(37,28,columns,rows);
                require(box.left==expected.left && box.top==expected.top &&
                        box.right==expected.right && box.bottom==expected.bottom);
                int pixels=0;
                view->outline(box,[&](int,int,int length){pixels+=length;});
                require(pixels==2*(box.right-box.left+box.bottom-box.top));
            };
            checkViewport(134,8,8,{63,56,85,67});
            checkViewport(164,10,11,{74,67,106,85});
            checkViewport(198,13,16,{86,77,131,107});
        }
        // Selected objects are white on the minimap. Changing selection
        // restores the DAT minimap ink rather than a shade of the sprite.
        {
            auto fixture=std::make_unique<swgb::Game>(assets);
            require(fixture->initSkirmish(0x5A17,&error,true,1,1));
            fixture->setClassicHud(true);
            const auto center=fixture->spawnObjectForTesting(1,109,1,20,40);
            const auto scout=fixture->spawnObjectForTesting(1,550,1,40,20);
            // Scouts have three stats. A raw DAT capacity of one must not
            // put a transport icon or a 0/1 value in the second column.
            fixture->clearSelectionForTesting();
            fixture->render(renderer,800,600);
            const auto emptyPanel=renderer.pixels();
            require(fixture->selectObjectForTesting(scout));
            fixture->render(renderer,800,600);
            const auto hasStat=[&](int x) {
                for(int y=537;y<551;++y) {
                    const int offset=4*(y*800+x);
                    if(!std::equal(emptyPanel.begin()+offset,emptyPanel.begin()+offset+4*40,
                                   renderer.pixels().begin()+offset))return true;
                }
                return false;
            };
            require(hasStat(185) && !hasStat(274));
            for(const auto size:desktop::matchSizes) {
                const swgb::ClassicHudLayout layout(size.width,size.height);
                if(layout.scale!=1.f)continue;
                for(auto id:{center,scout}) {
                    require(fixture->selectObjectForTesting(id));
                    fixture->render(renderer,size.width,size.height);
                    for(auto marker:{center,scout}) {
                        // Measured top-left offsets for the two 3x3 markers on a 64-tile map.
                        const bool building=marker==center;
                        const int left=size.width==800?(building?89:174):
                                       size.width==1024?(building?110:213):(building?133:258);
                        const int top=size.width==800?62:size.width==1024?76:92;
                        const int px=int(layout.x(layout.mapX-layout.rx+left));
                        const int py=int(layout.y(layout.mapY-layout.ry+top));
                        for(int dy=0;dy<3;++dy)for(int dx=0;dx<3;++dx) {
                            const auto *c=renderer.pixels().data()+4*((py+dy)*size.width+px+dx);
                            require(c[0]==(marker==id?255:0) && c[1]==c[0] && c[2]==255);
                        }
                    }
                }
            }
        }
        // F means cruiser at a Fortress and prepaid reseeding at a food
        // processor. The other producer keys likewise depend on the selection.
        {
            auto fixture=std::make_unique<swgb::Game>(assets);
            require(fixture->initSkirmish(0x5A17,&error,true,8,1));
            fixture->setClassicHud(true);fixture->setKeyboardMouseControls(true);
            // Supply the stock Confederacy unlocks independently of starting age.
            for(int tech:{13,121,293,295,584,585,586})require(fixture->researchTechnologyForTesting(1,tech));
            const auto fortress=fixture->spawnObjectForTesting(8,82,1,10,11);
            const auto processor=fixture->spawnObjectForTesting(8,68,1,15,11);
            const auto core=fixture->spawnObjectForTesting(8,12,1,20,11);
            const auto nursery=fixture->spawnObjectForTesting(8,319,1,25,11);
            const auto order=[&](uint32_t site,int key,int expected) {
                require(fixture->selectObjectForTesting(site));
                for(int resource=0;resource<4;++resource)fixture->setResourceForTesting(1,resource,5000);
                swgb::InputState click;
                require(collectContextKey(*fixture,click,{},desktop::hotkeySymbol(key),800,600));
                fixture->update(0,click);
                if(expected==50) {
                    require(fixture->reseedQueueForTesting(1)==1 && !fixture->productionQueueSizeForTesting(site));
                    return;
                }
                require(fixture->productionQueueSizeForTesting(site)==1);
                require(fixture->aiQueuedUnitCountForTesting(1,expected)==1 && fixture->cancelProductionForTesting(site));
            };
            order(fortress,'a',642);order(fortress,'d',1535);order(fortress,'f',620);
            order(processor,'f',50);order(core,'a',1008);
            order(nursery,'a',860);order(nursery,'s',921);order(nursery,'d',481);
            require(fixture->researchTechnologyForTesting(1,291));
            order(fortress,'s',1532);
        }
        // A formation needs multiple troops. Q/E and M must reach the visible
        // grid before the tab controls or debug overlay consume them.
        {
            auto fixture=std::make_unique<swgb::Game>(assets);
            require(fixture->initSkirmish(0x5A17,&error,true,1,1));
            fixture->setClassicHud(true);fixture->setKeyboardMouseControls(true);
            const auto first=fixture->spawnObjectForTesting(1,448,1,15,12);
            const auto second=fixture->spawnObjectForTesting(1,448,1,16,12);
            const auto check=[&](int code,int slot) {
                for(const auto size:desktop::matchSizes) {
                    const swgb::ClassicHudLayout layout(size.width,size.height);
                    swgb::InputState click;
                    const auto key=desktop::hotkeySymbol(code);
                    const bool handled=collectGridOrPanelKey(*fixture,click,{},key,key,size.width,size.height,false);
                    require(handled==(slot>=0));
                    if(handled)require(click.selectPressed && layout.slot(click.pointerX,click.pointerY)==slot);
                }
            };
            require(fixture->selectObjectForTesting(first));
            check('q',-1);
            require(fixture->selectObjectsForTesting({first,second}));
            constexpr char commands[]="zxksadmoqwef";
            for(int i=0;i<12;++i)if(i!=3)check(commands[i],i);
        }
        // Hover uses the configured button mode even before a click.
        // Pausing hides the order hint without changing selection.
        {
            auto fixture=std::make_unique<swgb::Game>(assets);
            require(fixture->initSkirmish(0x5A17,&error,true,1,1));
            fixture->setClassicHud(true);fixture->setKeyboardMouseControls(true);
            const auto actor=fixture->spawnObjectForTesting(1,83,1,24,24);
            const auto target=fixture->spawnObjectForTesting(1,109,2,26,24);
            require(fixture->selectObjectForTesting(actor) && fixture->lookAtObject(target));
            swgb::InputState hover;
            hover.screenW=800;hover.screenH=600;hover.cursorVisible=true;
            require(fixture->objectScreenPosition(target,800,600,hover.pointerX,hover.pointerY));
            hover.pointerY-=12;
            const auto hint=[&](bool paused,bool single) {
                fixture->setOneButtonHints(single);
                if(paused)fixture->updatePaused(0,hover);
                else fixture->update(0,hover);
                fixture->render(renderer,800,600);
                const auto &pixels=renderer.pixels();
                return std::vector<uint8_t>(pixels.begin()+392*800*4,pixels.begin()+430*800*4);
            };
            const auto checkHint=[&] {
                const auto paused=hint(true,false),right=hint(false,false),left=hint(false,true);
                require(paused!=right && paused!=left && right!=left && hint(true,true)==paused);
            };
            checkHint();
            const auto tree=fixture->spawnObjectForTesting(0,348,0,22,24);
            require(fixture->observedForTesting(1,22,24));
            require(fixture->lookAtObject(tree) && fixture->objectScreenPosition(tree,800,600,hover.pointerX,hover.pointerY));
            hover.pointerY-=12;
            checkHint();
            // The tree still identifies the required collector without a worker.
            const auto inspection=hint(true,false);
            fixture->clearSelectionForTesting();
            require(hint(false,true)==inspection);
            hover.cursorVisible=false;
            require(hint(true,false)!=inspection);

            // Without Alt, the shelter hint must leave a plain click as selection.
            const auto shelter=fixture->spawnObjectForTesting(1,109,1,24,27);
            require(fixture->selectObjectForTesting(actor) && fixture->lookAtObject(shelter));
            require(fixture->objectScreenPosition(shelter,800,600,hover.pointerX,hover.pointerY));
            hover.pointerY-=12;
            hover.cursorVisible=true;
            const auto ordinary=hint(false,true);
            require(hint(true,true)!=ordinary);
            hover.buildingGarrison=true;
            require(hint(false,true)!=ordinary);
            hover.buildingGarrison=false;
            hover.oneButtonMouse=hover.selectPressed=true;
            fixture->update(0,hover);
            require(fixture->objectSelected(shelter) && !fixture->objectSelected(actor));
        }
        // Paused inspection works without a selection and clears on focus loss.
        swgb::InputState hoverWorker;
        hoverWorker.screenW=960;hoverWorker.screenH=544;
        hoverWorker.pointerX=workerX;hoverWorker.pointerY=workerY-12;
        const auto promptPixels=[&]() {
            game.updatePaused(0,hoverWorker);
            game.render(renderer,960,544);
            const auto &pixels=renderer.pixels();
            return std::vector<uint8_t>(pixels.begin()+316*960*4,pixels.begin()+340*960*4);
        };
        const auto blankPrompt=promptPixels();
        hoverWorker.cursorVisible=true;
        require(promptPixels()!=blankPrompt && game.worldCursorVisible());
        const int cursorState=SDL_ShowCursor(SDL_QUERY);
        {
            WorldCursor pointer;
            pointer.sync(game.worldCursorVisible());
            require(SDL_ShowCursor(SDL_QUERY)==SDL_DISABLE);
            active->suspend();
            require(!game.worldCursorVisible());
            pointer.sync(game.worldCursorVisible());
            require(SDL_ShowCursor(SDL_QUERY)==cursorState);
            pointer.sync(true);
        }
        require(SDL_ShowCursor(SDL_QUERY)==cursorState);
        hoverWorker.cursorVisible=false;
        require(promptPixels()==blankPrompt);
        SDL_Event workerClick{}; workerClick.type=SDL_MOUSEBUTTONDOWN; workerClick.button.button=SDL_BUTTON_LEFT;
        workerClick.button.x=int(workerX);workerClick.button.y=int(workerY)-12;
        require(SDL_PushEvent(&workerClick)==1);
        workerClick.type=SDL_MOUSEBUTTONUP; require(SDL_PushEvent(&workerClick)==1);
        std::fprintf(stderr, "MENU PASS: launcher, main, disabled mode, setup/back, shared navigation, options, start, pause/resign/restart/cancel\n");
    }
    std::fprintf(stderr, "Ready: %zu objects. Left click/select, drag/box, right click/command, arrows/pan, wheel/zoom, Tab/actions, Q/E/pages, F3/pause, Space/center selection, Escape/menu back, Cmd-Q/quit.\n", active->game.activeObjectCount());
    audio.startMusic(root,smoke);
    Uint32 lastManualPause=SDL_GetTicks()-1000u;
    WorldCursor worldCursor;
    std::optional<desktop::Screen> titleScreen;
    bool running = true, paused = false, held = false, moved = false, lastPaused = false, lastMuted = false;
    float startX = 0, startY = 0;
    swgb::Game::MinimapGrab minimapGrab;
    Uint64 previous = SDL_GetPerformanceCounter();
    Uint32 previousStoryTick=SDL_GetTicks();
    int frames = 0;
    const auto present=[&](const desktop::Menu &menu) {
        SDL_Surface *surface = SDL_GetWindowSurface(window.get());
        if (!surface) throw std::runtime_error(SDL_GetError());
        presentPixels(*surface, renderer.pixels(), menu.width(), menu.height());
        if (SDL_UpdateWindowSurface(window.get()) != 0) throw std::runtime_error(SDL_GetError());
    };
    while (running) {
        auto &game=active->game;
        auto &menu=active->menu;
        auto &journal=active->journal;
        std::unique_ptr<DesktopSession> replacement;
        swgb::InputState input;
        const bool wasPlaying = menu.playing();
        SDL_Event event;
        while (SDL_PollEvent(&event)) {
            if(requestsQuit(event)) {running=false;break;}
            // Route the shortcut through the same slot and overwrite prompt
            // as F10 → Save. Do not feed the initiating key to the pause menu.
            const bool saveKey=!held && menu.saveShortcut(event) && game.matchResult()<0;
            if(saveKey) {
                menu.pause();
                active->suspend();
                input={};
            }
            if (!menu.playing()) {
                worldCursor.sync(false);
                if (event.type == SDL_KEYDOWN && !event.key.repeat && menu.screen()!=desktop::Screen::Keys &&
                    fixedFunctionKey(event.key.keysym,8)) audio.toggleMute();
                const auto before = menu.screen();
                const auto action = saveKey ? desktop::Action::SaveMatch : menu.event(event, audio.muted());
                if(action==desktop::Action::PreviewTree)menu.previewTechnology(game,assets);
                if(action==desktop::Action::LocalMessage) {
                    const auto id=menu.chatVoice();
                    if(id && !menu.recordings()[id].empty()) audio.file(menu.recordings()[id],false);
                }
                if((before==desktop::Screen::Chat || before==desktop::Screen::Files) && menu.screen()!=before && startedTextInput) {
                    SDL_StopTextInput();
                    startedTextInput=false;
                }
                if(before==desktop::Screen::Story && menu.screen()!=before) audio.stopNarration();
                // Drag motion can generate a new preview every pixel. Avoid
                // filling the effects mixer with a burst of button clicks.
                if (menu.screen() != before || (action != desktop::Action::None && event.type!=SDL_MOUSEMOTION)) {
                    std::vector<uint8_t> wave;
                    if (assets.readSoundResource(Audio::menuClick, wave)) audio.effect(std::move(wave),0,0,Audio::menuClick);
                }
                if (action == desktop::Action::ReadObjectives) journal.readObjectives(game);
                if (action == desktop::Action::Quit) {running=false;break;}
                if (action == desktop::Action::Mute) audio.toggleMute();
                if (action == desktop::Action::Volume) audio.setVolumes(menu.musicVolume(),menu.effectsVolume());
                if (action == desktop::Action::SaveSettings) {
                    if(menu.screen()==desktop::Screen::Pause) journal.setSpeed(menu.matchSpeed());
                    game.setTerrainDetail(swgb::TerrainDetail(menu.preferences().terrainDetail));
                    game.setFriendOrEnemyColors(menu.preferences().friendOrEnemyColors);
                    game.setOneButtonHints(!menu.twoButtonMouse());
                    saveSettings(desktop::ProfileUpdate::Options);
                }
                if(action==desktop::Action::SaveMatch || action==desktop::Action::LoadMatch) {
                    const bool saving=action==desktop::Action::SaveMatch;
                    std::error_code ec;
                    auto names=desktop::saveSlotNames(saveFolder,ec);
                    if(ec) {
                        if(saving)dialogs.saved(false,menu.campaignSelected(),"");
                        else dialogs.loadError(false);
                        continue;
                    }
                    menu.openFiles(saving,std::move(names));
                    if(saving && !SDL_IsTextInputActive()) {
                        SDL_StartTextInput();startedTextInput=true;
                    }
                    continue;
                }
                if(action==desktop::Action::DeleteFile) {
                    const auto path=desktop::saveSlotPath(saveFolder,menu.fileName());
                    bool confirmed=false;
                    if(!desktop::SkirmishSave::removeSlot(path,[&] {
                        confirmed=dialogs.confirmRemoval(menu.fileName());return confirmed;
                    })) {
                        SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_WARNING,dialogs.label(9417,"Delete"),
                            dialogs.french()?"Suppression impossible.":"Could not delete the save.",window.get());
                    } else if(confirmed) {
                        std::error_code ec;
                        auto names=desktop::saveSlotNames(saveFolder,ec);
                        // Drop the deleted entry even when listing the directory failed.
                        menu.refreshAfterRemoval(std::move(names));
                        if(ec)dialogs.loadError(false);
                    }
                    continue;
                }
                if(action==desktop::Action::WriteFile) {
                    const auto path=desktop::saveSlotPath(saveFolder,menu.fileName());
                    if(path.empty()) {
                        SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_WARNING,dialogs.label(9411,"Save Game"),
                            dialogs.label(9414,"Enter a valid save name."),window.get());
                        continue;
                    }
                    const bool campaign=menu.campaignSelected();
                    bool cancelled=false;
                    const bool saved=journal.write(path,game,audio.instructionFrame(),[&] {
                        return dialogs.replace(campaign,menu.fileName(),cancelled);
                    });
                    if(!cancelled)dialogs.saved(saved,campaign,menu.fileName());
                    if(saved) {
                        if(startedTextInput) {SDL_StopTextInput();startedTextInput=false;}
                        menu.play();
                    }
                    continue;
                }
                if(action==desktop::Action::ReadFile) {
                    auto slot=desktop::SkirmishSave::openSlot(desktop::saveSlotPath(saveFolder,menu.fileName()));
                    const auto mode=desktop::SkirmishSave::campaignSlot(slot);
                    if(!mode) {dialogs.loadError(false);continue;}
                    const bool campaign=*mode;
                    auto request=RestoreInput::Continue;
                    RestoreControls controls{menu.restoreCancelButton()};
                    titleScreen.reset();
                    try {
                        restoreBackground();
                        dialogs.progress(menu,-1,false);
                        present(menu);
                        int lastPercent=-1;
                        replacement=prepareLoad(std::move(slot),campaign,[&](int percent) {
                            const bool wasPushed=controls.pushed;
                            request=controls.poll();
                            if(request!=RestoreInput::Continue)return false;
                            if(percent!=lastPercent || controls.pushed!=wasPushed) {
                                lastPercent=percent;
                                dialogs.progress(menu,percent,controls.pushed);
                                present(menu);
                            }
                            return true;
                        });
                    } catch(const std::runtime_error &failure) {
                        std::fprintf(stderr,"Could not restore saved game: %s\n",failure.what());
                    }
                    // Also check the last partial batch and saves with no frames.
                    if(request==RestoreInput::Continue)request=controls.poll();
                    if(request==RestoreInput::Quit) {running=false;break;}
                    if(request==RestoreInput::Cancel) {replacement.reset();continue;}
                    if(replacement)break;
                    dialogs.loadError(false);
                }
                if (action == desktop::Action::Start) {
                    if(startMatch()) {
                        saveSettings(menu.campaignSelected()?desktop::ProfileUpdate::Campaign:desktop::ProfileUpdate::Skirmish);
                        paused = false; held = false; moved = false;
                    }
                }
                if (action == desktop::Action::Resign) {
                    menu.confirmQuit(game);
                    if(!menu.playing()) {
                        audio.stopMatchAudio();
                        active->suspend();
                        paused = held = moved = false;
                        input = {};
                    }
                }
                continue;
            }
            if (event.type == SDL_WINDOWEVENT && event.window.event == SDL_WINDOWEVENT_FOCUS_LOST) {
                paused = true; active->suspend(); held = false; moved = false;
            }
            if(event.type==SDL_MOUSEBUTTONDOWN && !held && game.matchResult()<0 && !game.tributeOpen()) {
                const int code=desktop::extraButtonCode(event.button.button);
                const auto &bindings=menu.hotkeys().keys;
                if(code==desktop::Hotkeys::middle &&
                   (code==bindings[desktop::Hotkeys::Notification] || code==bindings[desktop::Hotkeys::NotificationAlternate])) {
                    journal.goToNotification(game);
                    break;
                }
                if(menu.hotkeys().resourceShortcut(code)) {
                    journal.selectBuilding(game,swgb::Game::resourceBuildingCommand);
                    break;
                }
                if(code>0 && code==bindings[desktop::Hotkeys::MilitaryAlternate]) {
                    input.nextIdleMilitary=true;
                    break;
                }
                if(code>0 && code==bindings[desktop::Hotkeys::CenterAlternate]) {
                    journal.selectBuilding(game,16319);
                    break;
                }
                if(code>0 && code==bindings[desktop::Hotkeys::WorkerAlternate]) {
                    input.nextIdleWorker=true;
                    break;
                }
            }
            if (event.type == SDL_KEYDOWN && !event.key.repeat) {
                const auto resolved=desktop::matchKey(menu.hotkeys(),event.key.keysym);
                if(game.tributeOpen() && game.matchResult()<0) {
                    if(held)continue;
                    if(collectTributeKey(input,event.key.keysym,resolved))break;
                }
                if(!held && game.matchResult()<0 && menu.hotkeys().resourceShortcut(desktop::hotkeyCode(event.key.keysym))) {
                    journal.selectBuilding(game,swgb::Game::resourceBuildingCommand);
                    break;
                }
                const auto key=resolved.sym;
                if(!held && game.matchResult()<0 && menu.handleSpeedKey(resolved)) {
                    journal.setSpeed(menu.matchSpeed());
                    break;
                }
                if (desktop::hotkeyCode(resolved)==desktop::Hotkeys::function+3 && SDL_GetTicks()-lastManualPause>=1000u) {
                    lastManualPause=SDL_GetTicks();
                    paused=!paused;
                    if(paused) active->suspend();
                }
                if(!held && game.matchResult()<0) {
                    if(desktop::hotkeyCode(resolved)==SDLK_BACKSPACE) {
                        journal.returnToView(game);
                        break;
                    }
                    if(desktop::hotkeyCode(resolved)==desktop::Hotkeys::defaults[desktop::Hotkeys::JumpGather]) {
                        journal.jumpToGatherPoint(game);
                        break;
                    }
                    if(desktop::hotkeyCode(resolved)==desktop::Hotkeys::home) {
                        journal.goToNotification(game);
                        break;
                    }
                    if(const int id=buildingJump(resolved)) {
                        journal.selectBuilding(game,id);
                        break;
                    }
                }
                if(!held && game.matchResult()<0 &&
                   (menu.reviewChat(resolved,SDL_GetTicks()) || menu.handleClockKey(resolved) || menu.handleColorKey(game,resolved) || handleStatisticsKey(game,resolved) ||
                    collectGridOrPanelKey(game,input,menu.hotkeys(),event.key.keysym,resolved,
                                          menu.width(),menu.height(),paused)))break;
                if(!held && game.matchResult()<0) {
                    const bool page=key==SDLK_n || key==SDLK_v;
                    if((page || !paused) && collectCommandKey(game,input,resolved,menu.width(),menu.height()))break;
                }
                collectMatchKey(input,resolved);
                if (fixedFunctionKey(resolved,8)) audio.toggleMute();
                if (fixedFunctionKey(resolved,10) || (key == SDLK_ESCAPE && !game.handlesEscape())) {
                    menu.pause(); active->suspend(); held = false; moved = false; input = {}; continue;
                }
                if (desktop::isEnterKey(event.key.keysym.sym) && game.matchResult() >= 0) {
                    audio.stopMatchAudio();
                    if(menu.campaignSelected())menu.finishGame(game.matchResult()==1);
                    else menu.showAchievements(game);
                    active->suspend(); paused = false; input = {}; continue;
                }
            }
            if (event.type == SDL_MOUSEWHEEL && event.wheel.y)
                input.zoomStep=desktop::wheelSteps(event.wheel);
            if (event.type == SDL_MOUSEBUTTONDOWN && event.button.button == SDL_BUTTON_LEFT) {
                held = true; input.pointerPressed=true; moved = false; startX = event.button.x; startY = event.button.y;
                input.pointerX=event.button.x; input.pointerY=event.button.y;
            }
            if(held && !moved && selectionDragEvent(event,startX,startY)) moved=true;
            if (event.type == SDL_MOUSEBUTTONUP && event.button.button == SDL_BUTTON_LEFT && held) {
                held = false; input.boxSelectCommit = moved; input.selectPressed = !moved;
                input.hudShortcutClick=false;
                const auto mods=SDL_GetModState();
                input.addToSelection=(mods & KMOD_SHIFT)!=0;
                input.oneButtonMouse=!moved && !menu.twoButtonMouse();
                if(input.oneButtonMouse) input.buildingGarrison=menu.buildingGarrison(mods);
                input.pointerX=event.button.x; input.pointerY=event.button.y;
            }
            if (event.type == SDL_MOUSEBUTTONDOWN && event.button.button == SDL_BUTTON_RIGHT) {
                input.buildingGarrison=menu.buildingGarrison(SDL_GetModState());
                input.commandPressed = true; input.pointerX=event.button.x; input.pointerY=event.button.y;
            }
        }
        if(!running)break;
        if(replacement) {
            // Commit only a verified replay. Rebind the frame references
            // on the next iteration and discard inputs from the old match.
            audio.stopMatchAudio();
            active=std::move(replacement);
            active->resumeSpeech();
            paused=true;held=moved=false;
            lastManualPause=SDL_GetTicks()-1000u;
            previous=SDL_GetPerformanceCounter();
            continue;
        }
        int x, y; SDL_GetMouseState(&x, &y);
        // Button actions use their event position, not a later cursor poll.
        if(!input.pointerPressed && !input.selectPressed && !input.boxSelectCommit && !input.commandPressed &&
           !(game.tributeOpen() && input.menuActivate)) {
            input.pointerX = x; input.pointerY = y;
        }
        if(!input.commandPressed && !input.oneButtonMouse) input.buildingGarrison=menu.buildingGarrison(SDL_GetModState());
        pollCameraInput(input,menu.hotkeys(),smoke?0:SDL_GetWindowFlags(window.get()),SDL_GetKeyboardState(nullptr));
        input.pointerHeld=held;
        input.boxSelectActive = held && moved;
        input.boxStartX = startX; input.boxStartY = startY; input.boxEndX = input.boxSelectCommit?input.pointerX:x; input.boxEndY = input.boxSelectCommit?input.pointerY:y;
        input.scrollDelay=menu.scrollDelay();
        const auto now = SDL_GetPerformanceCounter();
        const float dt = std::min(0.05, double(now - previous) / SDL_GetPerformanceFrequency()); previous = now;
        if (!running) break;
        const Uint32 storyTick=SDL_GetTicks();
        if(menu.screen()==desktop::Screen::Story) {
            const auto storyAction=menu.advanceStory(storyTick-previousStoryTick,playDialogue,
                [&]{return audio.speechFrame(Audio::narrationKey).has_value();});
            if(menu.screen()!=desktop::Screen::Story) audio.stopNarration();
            if(storyAction==desktop::Action::Start && startMatch()) {
                saveSettings(desktop::ProfileUpdate::Campaign);paused=false;held=false;moved=false;
            }
        }
        menu.advanceCredits(storyTick-previousStoryTick);
        previousStoryTick=storyTick;
        int windowWidth, windowHeight;
        SDL_GetWindowSize(window.get(), &windowWidth, &windowHeight);
        if (windowWidth != menu.width() || windowHeight != menu.height())
            SDL_SetWindowSize(window.get(), menu.width(), menu.height());
        if (titleScreen != menu.screen() || paused != lastPaused || audio.muted() != lastMuted) {
            titleScreen=menu.screen();
            const auto title=menu.windowTitle(paused,audio.muted());
            SDL_SetWindowTitle(window.get(), title.c_str());
            lastPaused = paused; lastMuted = audio.muted();
        }
        if(menu.playing() || menu.overlay())journal.syncHud(game,menu.width());
        if (menu.playing() && (wasPlaying || !smoke)) {
            const auto host=smoke ? 1000u+uint32_t(frames)*33u : SDL_GetTicks();
            const float interval=smoke && !paused ? 1.f/30 : dt;
            input.screenW=menu.width(); input.screenH=menu.height();
            menu.prepareTribute(game,input);
            game.prepareMinimapDrag(input,minimapGrab);
            journal.frame(host,interval,input,paused,game.tributeOpen());
            if(paused) game.updatePaused(interval,input);
            else game.updateLocal(host,interval,input,journal.worldSpeed());
        }
        if(menu.playing() && game.matchResult()==1 && menu.recordCampaignVictory()) {
            pendingVictory=menu.savedMissionTitle(journal.mission);
            saveSettings(desktop::ProfileUpdate::Progress);
        }
        if(game.takeHudChatRequest() && menu.playing()) {
            menu.showChat(game);
            startedTextInput=!SDL_IsTextInputActive();
            if(startedTextInput) SDL_StartTextInput();
            held=moved=false;
        }
        if(game.takeHudTreeRequest() && menu.playing()) {
            menu.showTechnology(game,assets);held=false;
        }
        if(game.takeHudDiplomacyRequest() && menu.playing()) {
            menu.showDiplomacy(game);held=false;
        }
        if(game.takeHudObjectivesRequest() && menu.playing()) {
            journal.readObjectives(game);
            menu.showMissionObjectives(game.missionObjectives());held=false;
        }
        if (game.takeHudMenuRequest()) { menu.pause(); held=false; }
        if(!menu.playing())active->suspend();
        if (input.selectPressed || input.commandPressed || input.cycleAttackMode || input.boxSelectCommit)
            std::fprintf(stderr, "input: select=%d command=%d actions=%d box=%d paused=%d selected=%zu pointer=%.0f,%.0f polled=%d,%d\n",
                         input.selectPressed, input.commandPressed, input.cycleAttackMode, input.boxSelectCommit,
                         paused, game.selectedObjectCount(),input.pointerX,input.pointerY,x,y);
        if (menu.playing() || menu.overlay()) {
            const auto *review=menu.playing()?menu.reviewedChat(SDL_GetTicks()):nullptr;
            game.render(renderer,menu.width(),menu.height(),false,menu.mutedChatPlayers(),review?&review->text:nullptr);
            menu.drawGameClock(game);
        }
        if (menu.playing() && paused) {
            renderer.beginOverlay();
            menu.drawPauseCaption(menu.width(),menu.height());
        }
        if(menu.playing() && game.tributeOpen() && game.matchResult()<0) {
            renderer.beginOverlay();
            menu.drawTribute(game,{x,y},held);
        }
        if (!menu.playing()) { renderer.beginOverlay(); menu.render(audio.muted(),paused); }
        present(menu);
        worldCursor.sync(menu.playing() && input.cursorVisible && game.worldCursorVisible());
        // Presentation drains and clears the DAT queue (429938, 42993f).
        audio.flushUnitEffects();
        if(smoke && frames==0) {
            if(!game.objectSelected(8)) throw std::runtime_error("Button event position was replaced by mouse polling");
            game.clearSelectionForTesting();
        }
        if (smoke && ++frames == 60) {
            if(!game.selectObjectForTesting(game.commandCenterId(1))) throw std::runtime_error("HUD fixture selection failed");
            game.render(renderer,960,544);
            if(!renderer.savePng("hud-selection-smoke.png")) throw std::runtime_error("Cannot save selection HUD frame");
            if(!game.selectObjectForTesting(6)) throw std::runtime_error("HUD worker fixture missing");
            for(const auto size:desktop::matchSizes) {
                swgb::InputState idle;
                if(collectCommandKey(game,idle,desktop::hotkeySymbol(SDLK_s),size.width,size.height))
                    throw std::runtime_error("Idle worker exposed a hidden Stop shortcut");
            }
            const auto workerPosition=game.objectPosition(6);
            game.groupMoveForTesting({6},workerPosition[0]+8,workerPosition[1]+4);
            for(const auto size:desktop::matchSizes) {
                const swgb::ClassicHudLayout layout(size.width,size.height);
                const auto checkShortcut=[&](SDL_Keycode key,int slot) {
                    swgb::InputState click;
                    if(!collectCommandKey(game,click,desktop::hotkeySymbol(key),size.width,size.height) ||
                       !click.selectPressed || layout.slot(click.pointerX,click.pointerY)!=slot ||
                       collectCommandKey(game,click,desktop::hotkeySymbol(SDLK_s),size.width,size.height))
                        throw std::runtime_error("Worker shortcut did not resolve to the visible command");
                };
                checkShortcut(SDLK_n,2);
                checkShortcut(SDLK_v,1);
                checkShortcut(SDLK_DELETE,14);
                checkShortcut(SDLK_s,3);
                checkShortcut(SDLK_r,7);
                checkShortcut(SDLK_g,12);
            }
            swgb::InputState actions; actions.cycleAttackMode=true;
            game.update(0,actions); game.render(renderer,960,544);
            if(!game.classicHudSubmenuOpen() || !renderer.savePng("hud-actions-smoke.png")) throw std::runtime_error("HUD action fixture failed");
            swgb::InputState hidden;
            if(collectCommandKey(game,hidden,desktop::hotkeySymbol(SDLK_s),960,544))
                throw std::runtime_error("Stop replaced a building choice on a different command page");
            // The worker shortcuts must follow the same three pages as the HUD arrow.
            const auto page=[&] {
                std::array<int,13> icons{};
                for(size_t i=0;i<icons.size();++i) icons[i]=game.classicHudIconForTesting(i);
                return icons;
            };
            const auto nextPage=[&] {
                swgb::InputState click;
                click.pointerX=80; click.pointerY=515; // Center of command slot 13 at 960 x 544.
                click.pointerTap=true;
                game.update(0,click);
                return page();
            };
            const auto shortcut=[&](SDL_Keycode key,bool paused=false) {
                SDL_Keysym sym{}; sym.sym=key;
                swgb::InputState input;
                collectMatchKey(input,sym);
                if(paused) game.updatePaused(0,input); else game.update(0,input);
                return page();
            };
            // Q is shared by three building pages. Resolve it to the same
            // displayed slot as a mouse click, without queuing a world order.
            const auto checkBuildKey=[&](SDL_Keycode key,int slot) {
                for(const auto size:desktop::matchSizes) {
                    const swgb::ClassicHudLayout layout(size.width,size.height);
                    swgb::InputState click;
                    if(!collectContextKey(game,click,{},desktop::hotkeySymbol(key),size.width,size.height) ||
                       !click.selectPressed || layout.slot(click.pointerX,click.pointerY)!=slot)
                        throw std::runtime_error("Worker building key missed its current command page");
                }
            };
            checkBuildKey(SDLK_q,0);
            checkBuildKey(SDLK_w,1);
            checkBuildKey(SDLK_b,13);
            const auto economy=page(), military=nextPage();
            checkBuildKey(SDLK_q,0);
            const auto defense=nextPage();
            if(economy==military || military==defense || defense==economy || nextPage()!=economy)
                throw std::runtime_error("Worker category arrow cycle failed");
            if(shortcut(SDLK_e)!=military || shortcut(SDLK_e)!=defense || shortcut(SDLK_e)!=economy ||
               shortcut(SDLK_q,true)!=defense || shortcut(SDLK_q)!=military || shortcut(SDLK_q)!=economy)
                throw std::runtime_error("Worker Q/E shortcuts differ from the HUD category arrow");
            actions={}; actions.menuBack=true; game.update(0,actions);
            const auto root=page();
            if(shortcut(SDLK_e)!=root || game.classicHudSubmenuOpen() || shortcut(SDLK_b)!=economy ||
               shortcut(SDLK_TAB)!=root || game.classicHudSubmenuOpen())
                throw std::runtime_error("Worker category shortcuts escaped their submenu");
            if(!game.selectObjectsForTesting({11,12,13,14})) throw std::runtime_error("Formation fixture selection failed");
            game.render(renderer,960,544);
            if(!renderer.savePng("hud-formations-smoke.png")) throw std::runtime_error("Formation frame failed");
            if(!game.garrisonForTesting(11,game.commandCenterId(1)) || !game.garrisonForTesting(12,game.commandCenterId(1))) throw std::runtime_error("Garrison fixture failed");
            for(int i=0;i<1800 && game.garrisonedCount(game.commandCenterId(1))<2;++i) game.update(1.f/30,{});
            if(game.garrisonedCount(game.commandCenterId(1))<2) throw std::runtime_error("Garrison entry timed out");
            game.selectObjectForTesting(game.commandCenterId(1)); game.render(renderer,960,544);
            if(!renderer.savePng("hud-garrison-smoke.png")) throw std::runtime_error("Garrison frame failed");
            swgb::InputState portraitPress; portraitPress.pointerX=portraitPress.boxStartX=333*1.2f;
            portraitPress.pointerY=portraitPress.boxStartY=340+62*1.2f; portraitPress.pointerPressed=true; portraitPress.pointerHeld=true;
            game.update(0,portraitPress); game.render(renderer,960,544);
            if(!renderer.savePng("hud-garrison-pressed-smoke.png")) throw std::runtime_error("Pressed garrison frame failed");
            portraitPress.pointerPressed=false; portraitPress.pointerHeld=false; portraitPress.pointerX=440*1.2f; game.update(0,portraitPress);

            desktop::Hotkeys centerKeys;
            swgb::InputState alarm;
            if(!collectContextKey(game,alarm,centerKeys,desktop::hotkeySymbol('b'),960,544))
                throw std::runtime_error("Command Center B must toggle the alarm");
            auto functionKeys=centerKeys;
            using Keys=desktop::Hotkeys;
            const auto f1=desktop::hotkeySymbol(Keys::function+1);
            if(!functionKeys.assign(Keys::Alarm,Keys::function+1))
                throw std::runtime_error("Cannot bind alarm to F1");
            const auto resolved=desktop::matchKey(functionKeys,f1);
            swgb::InputState bound,pausedHelp,help;
            if(!collectGridOrPanelKey(game,bound,functionKeys,f1,resolved,960,544,false) ||
               bound.pointerX!=alarm.pointerX || bound.pointerY!=alarm.pointerY ||
               !collectPanelKey(help,f1,960,544) ||
               !collectGridOrPanelKey(game,pausedHelp,functionKeys,f1,resolved,960,544,true) ||
               pausedHelp.pointerX!=help.pointerX || pausedHelp.pointerY!=help.pointerY)
                throw std::runtime_error("F1 did not respect the active command grid and pause state");
            game.update(0,alarm);
            for(int i=0;i<1800 && game.garrisonedCount(game.commandCenterId(1))<7;++i) game.update(1.f/30,{});
            if(game.garrisonedCount(game.commandCenterId(1))<7 || game.classicHudIconForTesting(11)!=64) throw std::runtime_error("Alarm shelter fixture failed");
            game.render(renderer,960,544);
            if(!renderer.savePng("hud-alarm-smoke.png")) throw std::runtime_error("Alarm frame failed");
            swgb::InputState work;
            if(!collectContextKey(game,work,centerKeys,desktop::hotkeySymbol('w'),960,544))
                throw std::runtime_error("Command Center W must recall sheltered workers to work");
            game.update(0,work);
            if(game.garrisonedCount(game.commandCenterId(1))!=2 || !game.alarmActiveForTesting(game.commandCenterId(1))) throw std::runtime_error("Return-to-work must leave soldiers and bell state unchanged");
            for(int id:{50357,50358}) {
                std::vector<uint8_t> wave;
                if(!assets.readSoundResource(id,wave) || wave.empty()) throw std::runtime_error("Original alarm WAV missing");
            }
            swgb::InputState remapped;
            if(!centerKeys.assign(desktop::Hotkeys::Alarm,desktop::Hotkeys::ctrl+'k') ||
               collectContextKey(game,remapped,centerKeys,desktop::hotkeySymbol('b'),960,544) ||
               !collectContextKey(game,remapped,centerKeys,desktop::hotkeySymbol(desktop::Hotkeys::ctrl+'k'),960,544))
                throw std::runtime_error("Command Center alarm did not honor its replacement binding");
            game.update(0,remapped);
            if(game.alarmActiveForTesting(game.commandCenterId(1)))throw std::runtime_error("Alarm still active");
            game.clearSelectionForTesting(); game.render(renderer,960,544);
            const float frozenTime=game.matchTime();
            const size_t frozenObjects=game.activeObjectCount();
            menu.pause(); renderer.beginOverlay(); menu.render(audio.muted());
            if(!renderer.savePng("pause-smoke.png")) throw std::runtime_error("Cannot save pause frame");
            SDL_Event nav{}; nav.type=SDL_KEYDOWN; nav.key.keysym.sym=SDLK_UP; menu.event(nav,false); menu.event(nav,false);
            nav.key.keysym.sym=SDLK_RETURN; menu.event(nav,false);
            game.render(renderer,960,544); renderer.beginOverlay(); menu.render(audio.muted());
            if(!renderer.savePng("options-smoke.png") || game.matchTime()!=frozenTime || game.activeObjectCount()!=frozenObjects)
                throw std::runtime_error("Overlay changed match state");
            menu.play(); game.render(renderer,960,544);
            if (!renderer.savePng("desktop-smoke.png")) throw std::runtime_error("Cannot write smoke frame");
            if (!audio.musicVerified()) throw std::runtime_error("Music stream/EOF-loop check failed");
            if (!audio.mixedSamples()) throw std::runtime_error("Audio callback produced no PCM");
            // The same key trains different units at the two producers.
            // Changing the Troop Center must leave the Command Center alone.
            desktop::Hotkeys training;
            const auto barracks=game.spawnObjectForTesting(menu.humanCiv(),87,1,16,16);
            const auto train=[&](uint32_t building,int key,bool expected) {
                game.clearSelectionForTesting();
                if(!building || !game.selectObjectForTesting(building))
                    throw std::runtime_error("Missing shortcut test producer");
                swgb::InputState order;
                if(collectContextKey(game,order,training,desktop::hotkeySymbol(key),960,544)!=expected)
                    throw std::runtime_error("Training key crossed producer groups");
                if(!expected)return;
                for(int resource=0;resource<4;++resource)game.setResourceForTesting(1,resource,5000);
                const auto before=game.productionQueueSizeForTesting(building);
                game.update(0,order);
                if(game.productionQueueSizeForTesting(building)!=before+1)
                    throw std::runtime_error("Training key did not enqueue a recruit");
            };
            train(barracks,'a',true);
            if(!training.assign(desktop::Hotkeys::TrainTrooper,'f'))
                throw std::runtime_error("Training binding rejected");
            train(barracks,'a',false);
            train(barracks,'f',true);
            train(game.commandCenterId(1),'a',true);
            std::fprintf(stderr, "SMOKE PASS: 60 update/render/present frames, effects + streamed music + EOF loop verified, %zu objects\n", game.activeObjectCount());
            running = false;
        }
        SDL_Delay(10);
    }
    if(pendingVictory)saveSettings(desktop::ProfileUpdate::Progress,true);
    return 0;
}
}

int main(int argc, char **argv) {
    if (argc > 3 || (argc == 3 && std::string(argv[2]) != "--smoke")) {
        std::fprintf(stderr, "usage: swgb-desktop <Game directory> [--smoke]\n"); return 2;
    }
    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_TIMER) != 0) {
        std::fprintf(stderr, "%s\n", SDL_GetError()); return 1;
    }
    int result = 1;
    try {
        const char *home = std::getenv("HOME");
        const char *configured = std::getenv("SWGB_GAME_DIR");
        std::string root = argc >= 2 ? argv[1] : configured ? configured :
            home ? std::string(home) + "/Library/Application Support/Galactic Genie/Game-CloneCampaigns" : "";
        if (root.empty()) throw std::runtime_error("Set SWGB_GAME_DIR to your installed Game directory");
        result = run(root, argc == 3);
    }
    catch (const std::exception &e) {
        std::fprintf(stderr, "%s\n", e.what());
        if (argc != 3) SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, "Galactic Genie", e.what(), nullptr);
    }
    SDL_Quit(); return result;
}
