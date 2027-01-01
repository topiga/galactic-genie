// SPDX-License-Identifier: GPL-3.0-or-later
#include "assets.h"

#include "../core/slp.h"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <utility>

namespace swgb {

static bool fileExists(const std::string &p) {
    FILE *f = fopen(p.c_str(), "rb");
    if (!f) return false;
    fclose(f);
    return true;
}

std::string findFileNoCase(const std::string &dir, const std::string &name) {
    std::string lower = name, upper = name;
    std::transform(lower.begin(), lower.end(), lower.begin(), ::tolower);
    std::transform(upper.begin(), upper.end(), upper.begin(), ::toupper);
    for (const std::string &n : {name, lower, upper}) {
        std::string p = dir + "/" + n;
        if (fileExists(p)) return p;
    }
    return std::string();
}

Assets::~Assets() {
    for(const auto &entry:fogMasks_) renderer_->destroyTexture(entry.second.tex);
    for (auto &kv : sheets_)
        if (kv.second)
            for (Texture *t : kv.second->pages) renderer_->destroyTexture(t);
    for (auto &kv : slopeFrames_)
        if (kv.second)
            for (Texture *t : kv.second->pages) renderer_->destroyTexture(t);
    for (auto &kv : slopeBlendMasks_)
        if (kv.second)
            for (Texture *t : kv.second->pages) renderer_->destroyTexture(t);
    renderer_->destroyTexture(blendMaskTexture_);
    renderer_->destroyTexture(commandStipple_);
    renderer_->destroyTexture(selectionRingTexture_);
}

Texture *Assets::commandStipple() {
    if (!commandStipple_) {
        // The extra column lets either screen parity use a single 36px draw.
        std::array<uint8_t,37*36*4> pixels{};
        for (int y=0;y<36;++y) for (int x=0;x<37;++x)
            if ((x+y)%2) pixels[4*(y*37+x)+3]=255;
        commandStipple_=renderer_->createTexture(37,36,pixels.data());
        if (commandStipple_) textureBytes_+=pixels.size();
    }
    return commandStipple_;
}

Texture *Assets::selectionRing() {
    if (selectionRingAttempted_) return selectionRingTexture_;
    selectionRingAttempted_ = true;
    constexpr int width = 128, height = 64;
    std::vector<uint8_t> pixels((size_t)width * height * 4, 0);
    for (int y = 0; y < height; y++)
        for (int x = 0; x < width; x++) {
            const float nx = (x - 63.5f) / 59.0f;
            const float ny = (y - 31.5f) / 26.0f;
            const float edge = std::abs(std::sqrt(nx * nx + ny * ny) - 1.0f);
            uint8_t *pixel = &pixels[((size_t)y * width + x) * 4];
            if (edge <= 0.075f) {
                pixel[3] = 255;
                if (edge <= 0.035f) pixel[0] = pixel[1] = pixel[2] = 235;
            }
        }
    selectionRingTexture_ = renderer_->createTexture(width, height, pixels.data());
    if (selectionRingTexture_) textureBytes_ += pixels.size();
    return selectionRingTexture_;
}

void Assets::destroySheet(std::unique_ptr<SpriteSheet> &sheet) {
    sheetCache_.fill(SheetCacheEntry{});
    if (!sheet) return;
    for (Texture *texture : sheet->pages) renderer_->destroyTexture(texture);
    for (Texture *texture : sheet->outlinePages)
        renderer_->destroyTexture(texture);
    textureBytes_ = sheet->bytes <= textureBytes_ ? textureBytes_ - sheet->bytes : 0;
    sheet.reset();
}

void Assets::beginTerrainFrame(size_t textureBudget) {
    terrainTextureBudget_ = textureBudget;
    terrainGeneration_++;
    if (terrainGeneration_ == 0) {
        terrainGeneration_ = 1;
        for (auto &entry : sheetUse_) entry.second = 0;
        for (auto &entry : slopeFrameUse_) entry.second = 0;
        for (auto &entry : slopeBlendMaskUse_) entry.second = 0;
    }
}

void Assets::ensureTerrainCacheSpace(size_t additionalBytes) {
    if (additionalBytes <= terrainTextureBudget_ &&
        textureBytes_ <= terrainTextureBudget_ - additionalBytes)
        return;

    enum class CacheKind { SlopeBlend, SlopeFrame, Sheet };
    struct Candidate {
        CacheKind kind;
        uint64_t lastUse;
        uint64_t sheetKey = 0;
        SlopeFrameKey slopeKey{};
        uint32_t blendKey = 0;
    };
    std::vector<Candidate> candidates;
    candidates.reserve(slopeBlendMasks_.size() + slopeFrames_.size() + sheets_.size());
    for (const auto &entry : slopeBlendMasks_) {
        if (!entry.second || !entry.second->bytes) continue;
        auto used = slopeBlendMaskUse_.find(entry.first);
        const uint64_t generation = used == slopeBlendMaskUse_.end() ? 0 : used->second;
        if (generation != terrainGeneration_)
            candidates.push_back({CacheKind::SlopeBlend, generation, 0, {}, entry.first});
    }
    for (const auto &entry : slopeFrames_) {
        if (!entry.second || !entry.second->bytes) continue;
        auto used = slopeFrameUse_.find(entry.first);
        const uint64_t generation = used == slopeFrameUse_.end() ? 0 : used->second;
        if (generation != terrainGeneration_)
            candidates.push_back({CacheKind::SlopeFrame, generation, 0, entry.first, 0});
    }
    for (const auto &entry : sheets_) {
        if (!entry.second || !entry.second->bytes) continue;
        auto used = sheetUse_.find(entry.first);
        const uint64_t generation = used == sheetUse_.end() ? 0 : used->second;
        if (generation != terrainGeneration_)
            candidates.push_back({CacheKind::Sheet, generation, entry.first, {}, 0});
    }
    std::sort(candidates.begin(), candidates.end(), [](const Candidate &a, const Candidate &b) {
        if (a.lastUse != b.lastUse) return a.lastUse < b.lastUse;
        return a.kind < b.kind;
    });

    for (const Candidate &candidate : candidates) {
        if (additionalBytes <= terrainTextureBudget_ &&
            textureBytes_ <= terrainTextureBudget_ - additionalBytes)
            return;
        if (candidate.kind == CacheKind::SlopeBlend) {
            auto it = slopeBlendMasks_.find(candidate.blendKey);
            destroySheet(it->second);
            slopeBlendMasks_.erase(it);
            slopeBlendMaskUse_.erase(candidate.blendKey);
        } else if (candidate.kind == CacheKind::SlopeFrame) {
            auto it = slopeFrames_.find(candidate.slopeKey);
            destroySheet(it->second);
            slopeFrames_.erase(it);
            slopeFrameUse_.erase(candidate.slopeKey);
        } else {
            auto it = sheets_.find(candidate.sheetKey);
            destroySheet(it->second);
            sheets_.erase(it);
            sheetUse_.erase(candidate.sheetKey);
        }
    }
}

bool Assets::readRmsResource(int32_t id, std::vector<uint8_t> &data, std::string *err) {
    data.clear();
    const auto *entry=gameData_.find(id);
    if(id<0 || !entry || entry->type!=DrsType::Bina || !entry->size || entry->size>4*1024*1024 ||
       !gameData_.read(id,data)) {
        data.clear();
        if(err)*err="could not read packaged RMS resource "+std::to_string(id);
        return false;
    }
    return true;
}

bool Assets::readAiSource(const std::string &name, std::string &source, std::string *err) {
    source.clear();
    // Original 0x5ff440..0x5ff88c registers these names as resources 60001..60056.
    static constexpr const char *names[] = {
        "age-advancement.per", "aggressive.per", "airbase.per", "animal.per",
        "attack.per", "building-count.per", "carbon.per", "cheats.per",
        "civ-loads.per", "combat-arm.per", "constants.per", "deathmatch.per",
        "defensive.per", "difficulty-loads.per", "dip-boomer.per", "dip-bully.per",
        "dip-feeder.per", "diplomacy.per", "fishboat.per", "food.per",
        "fortress.per", "ground.per", "groups.per", "heavy-weapons.per",
        "homebase.per", "init-goals.per", "jedi-temple.per", "map-loads.per",
        "map-specs.per", "mech-factory.per", "military-population.per", "monument.per",
        "no-diplomacy.per", "nova.per", "ore.per", "population.per",
        "randomgame.per", "research-center.per", "research.per", "rush.per",
        "shipyard.per", "sn-gather.per", "sn-homebase.per", "sn-soldiers.per",
        "spaceport.per", "supplement.per", "tower.per", "troop-center.per",
        "war-center.per", "warboat-island.per", "warboat.per", "wonder-kill.per",
        "wonder-rush.per", "resign.per", "escrow.per", "military-population-hard.per",
    };
    std::string key=name;
    std::transform(key.begin(),key.end(),key.begin(),[](unsigned char c){return char(std::tolower(c));});
    for (size_t i=0;i<sizeof(names)/sizeof(*names);++i) {
        if (key!=names[i]) continue;
        const auto *entry=gameData_.find(int32_t(60001+i));
        std::vector<uint8_t> bytes;
        if (!entry || entry->type!=DrsType::Bina || entry->size>16*1024*1024 ||
            !gameData_.read(int32_t(60001+i),bytes)) {
            if (err) *err="could not read packaged AI script '"+name+"'";
            return false;
        }
        source.assign(bytes.begin(),bytes.end());
        return true;
    }
    if (err) *err="unknown packaged AI script '"+name+"'";
    return false;
}

bool Assets::init(const std::string &dataDir, std::string *err) {
    minimaps_.clear();
    struct Want {
        ResourceSet *set;
        const char *name;
        bool required;
    };
    // Expansion archives first so Clone Campaigns overrides win.
    const Want wants[] = {
        {&graphics_, "graphics_x1.drs", true}, {&graphics_, "graphics.drs", true},
        {&terrain_, "terrain_x1.drs", false},  {&terrain_, "terrain.drs", true},
        {&interfac_, "interfac_x1.drs", false}, {&interfac_, "interfac.drs", true},
        {&sounds_, "sounds_x1.drs", false}, {&sounds_, "sounds.drs", false},
        {&gameData_, "gamedata_x1.drs", false}, {&gameData_, "gamedata.drs", false},
    };
    for (const Want &w : wants) {
        std::string p = findFileNoCase(dataDir, w.name);
        std::string e;
        if (p.empty() || !w.set->add(p, &e)) {
            if (w.required) {
                if (err) *err = std::string("missing ") + w.name + " in " + dataDir + (e.empty() ? "" : (": " + e));
                return false;
            }
            continue;
        }
        log(std::string("opened ") + p);
    }

    std::vector<uint8_t> buf;
    if (!interfac_.read(50500, buf)) {
        if (err) *err = "palette 50500 not found in interfac.drs";
        return false;
    }
    if (!palette_.parse(buf, err)) return false;

    std::string datPath = findFileNoCase(dataDir, "genie_x1.dat");
    if (datPath.empty()) {
        if (err) *err = "missing genie_x1.dat in " + dataDir;
        return false;
    }
    if (!dat_.load(datPath, err)) return false;
    // The engine's world axes are the original's swapped (X = original y,
    // Y = mapSize - original x, as in scenario loading and annex offsets),
    // so footprint half-sizes swap too. Square footprints are unaffected;
    // gates (1.0 x 0.5 along their posts) now lie along their posts.
    for (dat::Civ &civ : dat_.civs)
        for (dat::Unit &unit : civ.units) {
            std::swap(unit.collisionSize[0], unit.collisionSize[1]);
            std::swap(unit.outlineSize[0], unit.outlineSize[1]);
            std::swap(unit.clearanceSize[0], unit.clearanceSize[1]);
        }
    dat_.footprintAxesSwapped = true;
    log("loaded " + datPath + ": " + std::to_string(dat_.graphics.size()) + " graphics, " +
        std::to_string(dat_.civs.size()) + " civs");

    bool loadedLanguage = false;
    for (const char *name :
         {"language.dll", "language_x0.dll", "language_x1.dll",
          "language_x2.dll"}) {
        std::string languagePath = findFileNoCase(dataDir, name);
        if (languagePath.empty())
            languagePath = findFileNoCase(dataDir + "/..", name);
        if (languagePath.empty()) continue;
        std::string languageError;
        if (languageStrings_.load(languagePath, &languageError,
                                  loadedLanguage)) {
            loadedLanguage = true;
            log("loaded " + languagePath + ": " +
                std::to_string(languageStrings_.size()) +
                " localized strings");
        } else {
            log(languageError);
        }
    }
    if (!loadedLanguage)
        log("language DLLs not found; using internal object names");

    std::string blendPath = findFileNoCase(dataDir, "blendomatic.dat");
    if (blendPath.empty()) {
        log("blendomatic.dat not found; terrain blending disabled");
    } else {
        auto blendomatic = std::make_unique<Blendomatic>();
        if (!blendomatic->load(blendPath, err) || !buildBlendMasks(*blendomatic, err)) return false;
        log("loaded " + blendPath + ": " + std::to_string(blendomatic->modeCount()) + " modes, " +
            std::to_string(blendomatic->maskCount()) + " masks each");
        blendomatic_ = std::move(blendomatic);
    }

    const std::string templatePath = findFileNoCase(dataDir, "STemplet.dat");
    const std::string filterPath = findFileNoCase(dataDir, "FilterMaps.dat");
    const std::string icmPath = findFileNoCase(dataDir, "VIEW_ICM.DAT");
    const std::string lightPath = findFileNoCase(dataDir, "lightMaps.dat");
    const std::string patternPath = findFileNoCase(dataDir, "PatternMasks.dat");
    if (templatePath.empty() || filterPath.empty() || icmPath.empty() || lightPath.empty() ||
        patternPath.empty()) {
        log("terrain elevation resources not found; sloped terrain disabled");
    } else {
        auto maps = std::make_unique<ElevationMaps>();
        if (!maps->load(templatePath, filterPath, icmPath, lightPath, patternPath, err)) return false;
        const auto lowPath=findFileNoCase(dataDir,"LoQMaps.dat");
        if (!lowPath.empty() && !maps->loadLowMaps(lowPath))
            log("invalid LoQMaps.dat, using single-source filters for low detail");
        elevationMaps_ = std::move(maps);
        log("loaded terrain elevation maps: " + std::to_string(kSlopeCount) + " slope types");
    }
    const auto tileEdges=findFileNoCase(dataDir,"TileEdge.Dat"),blackEdges=findFileNoCase(dataDir,"BlkEdge.Dat");
    if(!tileEdges.empty() && !blackEdges.empty()) {
        auto edges=std::make_unique<FogEdges>();
        if(!edges->load(tileEdges,blackEdges,err)) return false;
        fogEdges_=std::move(edges);
    } else log("original fog edge files not found; using flat fog fallback");
    return true;
}

const SpriteFrame *Assets::fogMask(int slope,int pattern,int kind) {
    if(!fogEdges_ || slope<0 || slope>=17 || pattern<0 || pattern>=47 || kind<0 || kind>2) return nullptr;
    if(kind==2) pattern=0;
    const int key=(slope*47+pattern)*3+kind;
    auto found=fogMasks_.find(key);if(found!=fogMasks_.end()) return &found->second;
    const auto &shape=fogEdges_->shape(slope,pattern);
    const auto &spans=kind==0?shape.fog:(kind==1?shape.black:shape.clear);
    if(spans.empty()) return nullptr;
    const int width=97,height=fogEdges_->height(slope);
    std::vector<uint8_t> alpha(size_t(width)*height,0);
    for(const auto &span:spans) for(int x=span.left;x<=span.right;++x) alpha[size_t(span.y)*width+x]=255;
    Texture *texture=renderer_->createMaskTexture(width,height,alpha.data());
    if(!texture) return nullptr;
    textureBytes_+=alpha.size();
    return &fogMasks_.emplace(key,SpriteFrame{texture,0,0,width,height,0,0}).first->second;
}

static const dat::Sound *findSound(const dat::DatFile &data, int id) {
    if (id < 0) return nullptr;
    if (size_t(id) < data.sounds.size() && data.sounds[id].id == id)
        return &data.sounds[id];
    for (const auto &sound : data.sounds)
        if (sound.id == id) return &sound;
    return nullptr;
}

std::string Assets::terrainSoundName(int soundId, uint32_t sequence) const {
    const auto *sound = findSound(dat_, soundId);
    if (!sound) return {};
    // Terrain clips live outside the DRS. Accept only simple WAV filenames
    // before passing a data-file string to a platform filesystem.
    const auto weight = [](const dat::SoundItem &item) -> uint32_t {
        const auto &name = item.fileName;
        if (item.resourceId >= 0 || item.civilization >= 0 || item.probability <= 0 ||
            name.size() <= 4 || (name.compare(name.size()-4, 4, ".wav") &&
                                 name.compare(name.size()-4, 4, ".WAV"))) return 0;
        for (size_t i = 0; i < name.size()-4; ++i) {
            const unsigned char c = name[i];
            if (!std::isalnum(c) && c != '-' && c != '_') return 0;
        }
        return item.probability;
    };
    uint32_t total = 0;
    for (const auto &item : sound->items) total += weight(item);
    if (!total) return {};
    // Spread consecutive ambience requests across the weighted range without
    // consuming the simulation RNG when the local camera moves.
    const uint32_t phase = sequence * 0x9e3779b9u;
    uint32_t pick = uint32_t((uint64_t(phase) * total) >> 32);
    for (const auto &item : sound->items) {
        const uint32_t span = weight(item);
        if (pick < span) return item.fileName.substr(0, item.fileName.size()-4);
        pick -= span;
    }
    return {};
}

bool Assets::readSound(int soundId, int civilization, uint32_t choice,
                       std::vector<uint8_t> &data, int *resourceId,
                       std::string *fileName) {
    const auto *bytes = soundBytes(soundId, civilization, choice, resourceId, fileName);
    if (!bytes) return false;
    data = *bytes;
    return true;
}

const std::vector<uint8_t> *Assets::soundBytes(int soundId, int civilization, uint32_t choice,
                                               int *resourceId, std::string *fileName, int *itemIndex) {
    const auto *sound = findSound(dat_, soundId);
    if (!sound || sound->items.empty()) return nullptr;

    // 544400 maps world+90 to an inclusive percentile and walks the DAT
    // backwards. Unassigned probability is silence, not another variant.
    int roll=int((choice & 0x7fffu)*100u/32767u);
    for (auto it=sound->items.rbegin();it!=sound->items.rend();++it) {
        const auto &selected=*it;
        if ((selected.civilization!=-1 && selected.civilization!=civilization) ||
            selected.iconSet!=-1) continue;
        roll-=selected.probability;
        if (roll>0) continue;
        if (selected.resourceId<0) return nullptr;
        auto cached = soundDataCache_.find(selected.resourceId);
        if (cached == soundDataCache_.end()) {
            std::vector<uint8_t> data;
            if (!sounds_.read(selected.resourceId, data)) return nullptr;
            if (soundDataCache_.size() >= 32) soundDataCache_.clear();
            cached = soundDataCache_.emplace(selected.resourceId, std::move(data)).first;
        }
        if (resourceId) *resourceId = selected.resourceId;
        if (fileName) *fileName = selected.fileName;
        if (itemIndex) *itemIndex = int(&selected - sound->items.data());
        return &cached->second;
    }
    return nullptr;
}

bool Assets::buildBlendMasks(const Blendomatic &blendomatic, std::string *err) {
    if (blendomatic.modes().empty() || blendomatic.modes()[0].masks.empty()) {
        if (err) *err = "blendomatic contains no masks";
        return false;
    }
    const int maskW = blendomatic.modes()[0].masks[0].width;
    const int maskH = blendomatic.modes()[0].masks[0].height;
    const int strideW = maskW + 2, strideH = maskH + 2;
    const int count = (int)blendomatic.maskCount();
    const int modes = (int)blendomatic.modeCount();
    const int columns = std::min(count, 2048 / strideW);
    if (columns <= 0) {
        if (err) *err = "blendomatic masks are too wide for an atlas";
        return false;
    }
    const int rowsPerMode = (count + columns - 1) / columns;
    const int atlasW = columns * strideW;
    const int atlasH = modes * rowsPerMode * strideH;
    if (atlasH > 2048) {
        if (err) *err = "blendomatic masks are too large for an atlas";
        return false;
    }

    std::vector<uint8_t> alpha((size_t)atlasW * atlasH, 0);
    blendMasks_.assign(modes, std::vector<SpriteFrame>(count));
    for (int mode = 0; mode < modes; mode++) {
        if ((int)blendomatic.modes()[mode].masks.size() != count) {
            if (err) *err = "blendomatic modes have inconsistent mask counts";
            return false;
        }
        for (int maskIndex = 0; maskIndex < count; maskIndex++) {
            const BlendMask &mask = blendomatic.modes()[mode].masks[maskIndex];
            if (mask.width != maskW || mask.height != maskH) {
                if (err) *err = "blendomatic masks have inconsistent dimensions";
                return false;
            }
            const int cellX = maskIndex % columns;
            const int cellY = mode * rowsPerMode + maskIndex / columns;
            const int x = cellX * strideW + 1;
            const int y = cellY * strideH + 1;
            for (int row = 0; row < maskH; row++)
                std::memcpy(&alpha[(size_t)(y + row) * atlasW + x],
                            &mask.alpha[(size_t)row * maskW], (size_t)maskW);
            SpriteFrame &frame = blendMasks_[mode][maskIndex];
            frame.u = (float)x;
            frame.v = (float)y;
            frame.w = maskW;
            frame.h = maskH;
            frame.hotX = frame.hotY = 0;
        }
    }

    blendMaskTexture_ = renderer_->createMaskTexture(atlasW, atlasH, alpha.data());
    if (!blendMaskTexture_) {
        blendMasks_.clear();
        if (err) *err = "failed to create blend mask texture";
        return false;
    }
    for (auto &mode : blendMasks_)
        for (SpriteFrame &frame : mode) frame.tex = blendMaskTexture_;
    textureBytes_ += alpha.size();
    return true;
}

const SpriteFrame *Assets::blendMask(int mode, int mask, int slope) {
    if (mode < 0 || (size_t)mode >= blendMasks_.size()) return nullptr;
    if (mask < 0 || (size_t)mask >= blendMasks_[mode].size()) return nullptr;
    if (slope > 0 && elevationMaps_) {
        if ((size_t)slope >= kSlopeCount) return nullptr;
        uint32_t key = (uint32_t)(uint8_t)mode << 16 | (uint32_t)(uint8_t)mask << 8 |
                       (uint32_t)(uint8_t)slope;
        auto it = slopeBlendMasks_.find(key);
        if (it != slopeBlendMasks_.end()) {
            slopeBlendMaskUse_[key] = terrainGeneration_;
            return it->second && !it->second->frames.empty() ? &it->second->frames[0] : nullptr;
        }
        return buildSlopeBlendMask(mode, mask, slope, key);
    }
    return &blendMasks_[mode][mask];
}

const SpriteFrame *Assets::buildSlopeBlendMask(int mode, int mask, int slope, uint32_t key) {
    if (!blendomatic_ || (size_t)mode >= blendomatic_->modes().size() ||
        (size_t)mask >= blendomatic_->modes()[(size_t)mode].masks.size()) {
        slopeBlendMasks_[key] = nullptr;
        slopeBlendMaskUse_[key] = terrainGeneration_;
        return nullptr;
    }
    const BlendMask &source = blendomatic_->modes()[(size_t)mode].masks[(size_t)mask];
    if (source.width != 97 || source.height != 49) {
        slopeBlendMasks_[key] = nullptr;
        slopeBlendMaskUse_[key] = terrainGeneration_;
        return nullptr;
    }

    std::vector<uint16_t> commandPixels;
    size_t commandOffset = 0;
    for (int y = 0; y < source.height; y++) {
        const int width = 1 + 4 * std::min(y, source.height - 1 - y);
        const int left = (source.width - width) / 2;
        const int commandBytes = width <= 63 ? 1 : 2;
        if (commandPixels.size() < commandOffset + commandBytes + (size_t)width + 1)
            commandPixels.resize(commandOffset + commandBytes + (size_t)width + 1, UINT16_MAX);
        for (int x = 0; x < width; x++)
            commandPixels[commandOffset + commandBytes + x] =
                (uint16_t)((size_t)y * source.width + left + x);
        commandOffset += commandBytes + width + 1;
    }

    const SlopeTemplate &shape = elevationMaps_->slopeTemplate((size_t)slope);
    const FilterMap &filter = elevationMaps_->filterMap((size_t)slope);
    std::vector<uint8_t> alpha((size_t)shape.width * shape.height, 0);
    bool valid = true;
    for (int y = 0; y < shape.height && valid; y++) {
        int x = shape.leftEdges[(size_t)y];
        for (const FilterPixel &pixel : filter.lines[(size_t)y].pixels) {
            uint32_t value = 0;
            for (const FilterSource &sample : pixel.sources) {
                if (sample.sourceOffset >= commandPixels.size() ||
                    commandPixels[sample.sourceOffset] == UINT16_MAX) {
                    valid = false;
                    break;
                }
                value += source.alpha[commandPixels[sample.sourceOffset]] * sample.alpha;
            }
            if (!valid) break;
            alpha[(size_t)y * shape.width + x++] = (uint8_t)std::min(255u, (value + 128) >> 8);
        }
    }
    if (!valid) {
        log("slope blend mask references invalid source data");
        slopeBlendMasks_[key] = nullptr;
        slopeBlendMaskUse_[key] = terrainGeneration_;
        return nullptr;
    }

    ensureTerrainCacheSpace(alpha.size());
    Texture *texture = renderer_->createMaskTexture(shape.width, shape.height, alpha.data());
    if (!texture) {
        log("slope blend mask texture allocation failed");
        slopeBlendMasks_[key] = nullptr;
        slopeBlendMaskUse_[key] = terrainGeneration_;
        return nullptr;
    }
    auto sheet = std::make_unique<SpriteSheet>();
    sheet->pages.push_back(texture);
    sheet->bytes = alpha.size();
    sheet->frames.push_back({texture, 0, 0, shape.width, shape.height, 0, 0});
    textureBytes_ += sheet->bytes;
    const SpriteFrame *result = &sheet->frames[0];
    slopeBlendMasks_[key] = std::move(sheet);
    slopeBlendMaskUse_[key] = terrainGeneration_;
    return result;
}

const SpriteSheet *Assets::cachedSheet(uint64_t key) {
    SheetCacheEntry &entry = sheetCache_[(size_t)((key ^ (key >> 16) ^ (key >> 40)) & 255)];
    if (entry.key != key) return nullptr;
    if (entry.stamped != terrainGeneration_) {
        entry.stamped = terrainGeneration_;
        sheetUse_[key] = terrainGeneration_;
    }
    return entry.sheet;
}

void Assets::rememberSheet(uint64_t key, const SpriteSheet *sheet) {
    if (!sheet) return;
    SheetCacheEntry &entry = sheetCache_[(size_t)((key ^ (key >> 16) ^ (key >> 40)) & 255)];
    entry.key = key;
    entry.sheet = sheet;
    entry.stamped = terrainGeneration_;
}

const SpriteSheet *Assets::sheet(int32_t slpId, int playerColorBase) {
    uint64_t key = ((uint64_t)(uint32_t)slpId << 16) | (uint16_t)playerColorBase;
    if (const SpriteSheet *hit = cachedSheet(key)) return hit;
    auto it = sheets_.find(key);
    if (it != sheets_.end()) {
        sheetUse_[key] = terrainGeneration_;
        rememberSheet(key, it->second.get());
        return it->second.get();
    }
    const SpriteSheet *built = build(graphics_, slpId, playerColorBase, key);
    rememberSheet(key, built);
    return built;
}

const MinimapView *Assets::minimapView(int height,int mapSize) {
    const int id=height==134?50411:height==164?50408:height==198?50409:0;
    if(!id)return nullptr;
    auto [it,inserted]=minimaps_.try_emplace(id);
    if(inserted) {
        std::vector<uint8_t> data;
        const auto *entry=interfac_.find(id);
        if(entry && entry->size<=1024*1024 && interfac_.read(id,data))
            it->second.load(data,height);
    }
    return it->second.prepare(mapSize)?&it->second:nullptr;
}

const SpriteSheet *Assets::interfaceSheet(int32_t slpId) {
    const uint64_t key = (1ull << 63) | ((uint64_t)(uint32_t)slpId << 16);
    if (const SpriteSheet *hit = cachedSheet(key)) return hit;
    auto it = sheets_.find(key);
    if (it != sheets_.end()) {
        sheetUse_[key] = terrainGeneration_;
        rememberSheet(key, it->second.get());
        return it->second.get();
    }
    const SpriteSheet *built = build(interfac_, slpId, 16, key);
    rememberSheet(key, built);
    return built;
}

const SpriteSheet *Assets::terrainSheet(int32_t slpId) {
    uint64_t key = ((uint64_t)(uint32_t)slpId << 16) | 0xFFFF;
    if (const SpriteSheet *hit = cachedSheet(key)) return hit;
    auto it = sheets_.find(key);
    if (it != sheets_.end()) {
        sheetUse_[key] = terrainGeneration_;
        rememberSheet(key, it->second.get());
        return it->second.get();
    }
    const SpriteSheet *built = build(terrain_, slpId, 16, key);
    rememberSheet(key, built);
    return built;
}

bool Assets::SlopeFrameKey::operator<(const SlopeFrameKey &other) const {
    if (slpId != other.slpId) return slpId < other.slpId;
    if (frame != other.frame) return frame < other.frame;
    if (slope != other.slope) return slope < other.slope;
    if (detail != other.detail) return detail < other.detail;
    if (lighting.count != other.lighting.count) return lighting.count < other.lighting.count;
    return lighting.patterns < other.lighting.patterns;
}

const SpriteFrame *Assets::terrainSlopeFrame(int32_t slpId, int slope, size_t frame,
                                             const std::array<int8_t, 8> &neighbors, TerrainDetail detail) {
    if (slope == 0 || !elevationMaps_) {
        const SpriteSheet *sheet = terrainSheet(slpId);
        return sheet && frame < sheet->frames.size() ? &sheet->frames[frame] : nullptr;
    }
    if (slope < 0 || (size_t)slope >= kSlopeCount || frame > 0xFFFFFF) return nullptr;
    SlopeFrameKey key{
        slpId, (uint32_t)frame, (uint8_t)slope, detail==TerrainDetail::Low && !elevationMaps_->lowMap(slope).empty()
            ? SlopeLighting{} : selectSlopeLighting((uint8_t)slope, neighbors), detail};
    auto it = slopeFrames_.find(key);
    if (it != slopeFrames_.end()) {
        slopeFrameUse_[key] = terrainGeneration_;
        return it->second && !it->second->frames.empty() ? &it->second->frames[0] : nullptr;
    }
    return buildTerrainSlopeFrame(key);
}

const SpriteSheet *Assets::build(ResourceSet &set, int32_t slpId, int playerColorBase, uint64_t key) {
    buildCount_++;
    std::vector<uint8_t> data;
    if (slpId < 0 || !set.read(slpId, data)) {
        sheets_[key] = nullptr;
        sheetUse_[key] = terrainGeneration_;
        return nullptr;
    }
    Slp slp;
    std::string err;
    if (!slp.parse(std::move(data), &err)) {
        log("slp " + std::to_string(slpId) + ": " + err);
        sheets_[key] = nullptr;
        sheetUse_[key] = terrainGeneration_;
        return nullptr;
    }

    const size_t n = slp.frameCount();
    std::vector<SlpImage> imgs(n);
    for (size_t i = 0; i < n; i++) {
        if (!slp.decode(i, imgs[i], &err)) {
            log("slp " + std::to_string(slpId) + " frame " + std::to_string(i) + ": " + err);
            imgs[i] = SlpImage{};
        }
    }

    auto sheet = pack(imgs, playerColorBase);
    if (!sheet) {
        sheets_[key] = nullptr;
        sheetUse_[key] = terrainGeneration_;
        return nullptr;
    }
    // Laser bolt frames: a large frame with only a few coloured pixels, the
    // bolt's ends. Record the two farthest ones and their colour.
    for (size_t i = 0; i < n && i < sheet->frames.size(); i++) {
        const SlpImage &image = imgs[i];
        if (image.width < 8 && image.height < 8) continue;
        std::vector<int> lit;
        for (size_t p = 0; p < image.kind.size() && lit.size() <= 48; p++)
            if (image.kind[p] == PX_COLOR || image.kind[p] == PX_PLAYER) lit.push_back((int)p);
        if (lit.size() < 2 || lit.size() > 48) continue;
        int best0 = lit[0], best1 = lit[1], bestD = -1;
        for (int a : lit)
            for (int b : lit) {
                const int dx = a % image.width - b % image.width, dy = a / image.width - b / image.width;
                if (dx * dx + dy * dy > bestD) { bestD = dx * dx + dy * dy; best0 = a; best1 = b; }
            }
        if (bestD < 16) continue;
        SpriteFrame &frame = sheet->frames[i];
        frame.laser = true;
        frame.laserX0 = (float)(best0 % image.width - image.hotspotX);
        frame.laserY0 = (float)(best0 / image.width - image.hotspotY);
        frame.laserX1 = (float)(best1 % image.width - image.hotspotX);
        frame.laserY1 = (float)(best1 / image.width - image.hotspotY);
        const uint8_t index = image.kind[(size_t)best0] == PX_PLAYER
                                  ? (uint8_t)(image.index[(size_t)best0] + playerColorBase)
                                  : image.index[(size_t)best0];
        frame.laserR = palette_.colors[index].r;
        frame.laserG = palette_.colors[index].g;
        frame.laserB = palette_.colors[index].b;
    }
    textureBytes_ += sheet->bytes;
    const SpriteSheet *res = sheet.get();
    sheets_[key] = std::move(sheet);
    sheetUse_[key] = terrainGeneration_;
    return res;
}

const SpriteFrame *Assets::buildTerrainSlopeFrame(const SlopeFrameKey &key) {
    const int32_t slpId = key.slpId;
    const int slope = key.slope;
    const size_t frame = key.frame;
    std::string err;
    auto slpIt = terrainSlps_.find(slpId);
    if (slpIt == terrainSlps_.end()) {
        std::vector<uint8_t> data;
        if (slpId < 0 || !terrain_.read(slpId, data)) {
            slopeFrames_[key] = nullptr;
            slopeFrameUse_[key] = terrainGeneration_;
            return nullptr;
        }
        auto parsed = std::make_unique<Slp>();
        if (!parsed->parse(std::move(data), &err)) {
            log("terrain slp " + std::to_string(slpId) + ": " + err);
            slopeFrames_[key] = nullptr;
            slopeFrameUse_[key] = terrainGeneration_;
            return nullptr;
        }
        slpIt = terrainSlps_.emplace(slpId, std::move(parsed)).first;
    }
    Slp &slp = *slpIt->second;
    if (frame >= slp.frameCount()) {
        slopeFrames_[key] = nullptr;
        slopeFrameUse_[key] = terrainGeneration_;
        return nullptr;
    }

    const SlopeTemplate &shape = elevationMaps_->slopeTemplate((size_t)slope);
    const FilterMap &filter = elevationMaps_->filterMap((size_t)slope);
    SlpImage source;
    std::vector<uint8_t> commandPalette;
    if (!slp.decode(frame, source, &err, &commandPalette)) {
        log("terrain slp " + std::to_string(slpId) + " frame " + std::to_string(frame) + ": " + err);
        slopeFrames_[key] = nullptr;
        slopeFrameUse_[key] = terrainGeneration_;
        return nullptr;
    }

    SlpImage out;
    out.width = shape.width;
    out.height = shape.height;
    out.hotspotX = shape.hotspotX;
    out.hotspotY = shape.hotspotY;
    out.kind.assign((size_t)out.width * out.height, PX_TRANSPARENT);
    out.index.assign((size_t)out.width * out.height, 0);
    bool valid = true;
    const auto &low=elevationMaps_->lowMap(slope);
    size_t index=0;
    for (int y = 0; y < out.height && valid; y++) {
        const FilterLine &line = filter.lines[(size_t)y];
        int x = shape.leftEdges[(size_t)y];
        if (x + (int)line.pixels.size() + shape.rightEdges[(size_t)y] != out.width) {
            valid = false;
            break;
        }
        for (const FilterPixel &pixel : line.pixels) {
            if (key.detail!=TerrainDetail::High) {
                const bool fixed=key.detail==TerrainDetail::Low && !low.empty();
                const auto source=fixed ? low[index].source : pixel.sources.front().sourceOffset;
                if (source>=commandPalette.size()) { valid=false; break; }
                const auto light=fixed ? low[index].light : elevationMaps_->lightIndex(
                    pixel.lightIndex,key.lighting.patterns.data(),key.lighting.count);
                const auto &color=palette_[commandPalette[source]];
                const size_t dst=(size_t)y*out.width+x++;
                out.kind[dst]=PX_COLOR;
                out.index[dst]=elevationMaps_->colorIndex(light,color.r>>3,color.g>>3,color.b>>3);
                ++index;
                continue;
            }
            uint32_t r = 0, g = 0, b = 0;
            for (const FilterSource &sample : pixel.sources) {
                if (sample.sourceOffset >= commandPalette.size()) {
                    valid = false;
                    break;
                }
                const Rgba &color = palette_[commandPalette[sample.sourceOffset]];
                r += color.r * sample.alpha;
                g += color.g * sample.alpha;
                b += color.b * sample.alpha;
            }
            if (!valid) break;
            const size_t dst = (size_t)y * out.width + x++;
            out.kind[dst] = PX_COLOR;
            uint8_t light = elevationMaps_->lightIndex(
                pixel.lightIndex, key.lighting.patterns.data(), key.lighting.count);
            out.index[dst] = elevationMaps_->colorIndex(
                light, (uint8_t)std::min(31u, r >> 11), (uint8_t)std::min(31u, g >> 11),
                (uint8_t)std::min(31u, b >> 11));
        }
    }
    if (!valid) {
        log("terrain slp " + std::to_string(slpId) + " frame " + std::to_string(frame) +
            ": filter map references invalid source data");
        slopeFrames_[key] = nullptr;
        slopeFrameUse_[key] = terrainGeneration_;
        return nullptr;
    }

    std::vector<uint8_t> pixels((size_t)out.width * out.height * 4, 0);
    ColorizeOptions options;
    colorize(out, palette_, options, pixels.data(), out.width);
    ensureTerrainCacheSpace(pixels.size());
    Texture *texture = renderer_->createTexture(out.width, out.height, pixels.data());
    if (!texture) {
        log("terrain slope texture allocation failed");
        slopeFrames_[key] = nullptr;
        slopeFrameUse_[key] = terrainGeneration_;
        return nullptr;
    }
    auto sheet = std::make_unique<SpriteSheet>();
    sheet->pages.push_back(texture);
    sheet->bytes = pixels.size();
    sheet->frames.push_back({texture, 0, 0, out.width, out.height, out.hotspotX, out.hotspotY});
    textureBytes_ += sheet->bytes;
    const SpriteFrame *result = &sheet->frames[0];
    slopeFrames_[key] = std::move(sheet);
    slopeFrameUse_[key] = terrainGeneration_;
    return result;
}

std::unique_ptr<SpriteSheet> Assets::pack(const std::vector<SlpImage> &imgs, int playerColorBase) {
    const size_t n = imgs.size();
    // Shelf-pack frames into pages. Pages are 1024 wide (wider if a single
    // frame needs it) and at most 2048 tall. 1px padding avoids bleeding.
    struct Place { int page, x, y; };
    std::vector<Place> place(n);
    std::vector<std::pair<int, int>> pageSize; // w, h
    int maxW = 1;
    size_t totalArea = 0;
    for (const auto &image : imgs) {
        maxW = std::max(maxW, image.width + 2);
        totalArea += (size_t)std::max(1, image.width + 1) * std::max(1, image.height + 1);
    }
    int packedWidth = 1;
    while (packedWidth < maxW) packedWidth *= 2;
    while (packedWidth < 1024 && (size_t)packedWidth * packedWidth < totalArea) packedWidth *= 2;
    maxW = std::max(maxW, packedWidth);
    const int maxH = 2048;
    int page = 0, cx = 0, cy = 0, rowH = 0;
    pageSize.push_back({maxW, 0});
    for (size_t i = 0; i < n; i++) {
        int w = imgs[i].width + 1, h = imgs[i].height + 1;
        if (cx + w > maxW) { cx = 0; cy += rowH; rowH = 0; }
        if (cy + h > maxH && cy > 0) {
            page++;
            pageSize.push_back({maxW, 0});
            cx = cy = rowH = 0;
        }
        place[i] = {page, cx, cy};
        cx += w;
        rowH = std::max(rowH, h);
        pageSize[page].second = std::max(pageSize[page].second, cy + rowH);
    }

    auto sheet = std::make_unique<SpriteSheet>();
    std::vector<std::vector<uint8_t>> pixels(pageSize.size());
    bool hasOutlines = false;
    for (const SlpImage &image : imgs)
        if (std::find(image.kind.begin(), image.kind.end(),
                      PX_OUTLINE) != image.kind.end()) {
            hasOutlines = true;
            break;
        }
    std::vector<std::vector<uint8_t>> outlines(
        hasOutlines ? pageSize.size() : 0);
    for (size_t p = 0; p < pageSize.size(); p++) {
        pageSize[p].second = std::max(1, pageSize[p].second);
        pixels[p].assign((size_t)pageSize[p].first * pageSize[p].second * 4, 0);
        if (hasOutlines)
            outlines[p].assign(
                (size_t)pageSize[p].first * pageSize[p].second, 0);
    }
    ColorizeOptions opt;
    opt.playerColorBase = playerColorBase;
    for (size_t i = 0; i < n; i++) {
        const Place &pl = place[i];
        const int pw = pageSize[pl.page].first;
        if (imgs[i].width > 0 && imgs[i].height > 0) {
            colorize(imgs[i], palette_, opt, &pixels[pl.page][((size_t)pl.y * pw + pl.x) * 4], pw);
            if (hasOutlines)
                for (int y = 0; y < imgs[i].height; y++)
                    for (int x = 0; x < imgs[i].width; x++)
                        if (imgs[i].kind[
                                (size_t)y * imgs[i].width + x] ==
                            PX_OUTLINE)
                            outlines[pl.page][
                                (size_t)(pl.y + y) * pw +
                                pl.x + x] = 255;
        }
    }
    size_t packedBytes = 0;
    for (const auto &pagePixels : pixels) packedBytes += pagePixels.size();
    for (const auto &pageOutlines : outlines)
        packedBytes += pageOutlines.size();
    ensureTerrainCacheSpace(packedBytes);
    for (size_t p = 0; p < pageSize.size(); p++) {
        Texture *t = renderer_->createTexture(pageSize[p].first, pageSize[p].second, pixels[p].data());
        if (!t) {
            for (Texture *pageTexture : sheet->pages) renderer_->destroyTexture(pageTexture);
            log("sprite texture allocation failed");
            return nullptr;
        }
        sheet->pages.push_back(t);
        if (hasOutlines) {
            Texture *outline = renderer_->createMaskTexture(
                pageSize[p].first, pageSize[p].second,
                outlines[p].data());
            if (!outline) {
                for (Texture *pageTexture : sheet->pages)
                    renderer_->destroyTexture(pageTexture);
                for (Texture *pageTexture :
                     sheet->outlinePages)
                    renderer_->destroyTexture(pageTexture);
                log("sprite outline texture allocation failed");
                return nullptr;
            }
            sheet->outlinePages.push_back(outline);
        }
    }
    sheet->bytes = packedBytes;
    sheet->frames.resize(n);
    for (size_t i = 0; i < n; i++) {
        SpriteFrame &f = sheet->frames[i];
        f.tex = sheet->pages[place[i].page];
        if (hasOutlines)
            f.outlineTex =
                sheet->outlinePages[place[i].page];
        f.u = (float)place[i].x;
        f.v = (float)place[i].y;
        f.w = imgs[i].width;
        f.h = imgs[i].height;
        f.hotX = imgs[i].hotspotX;
        f.hotY = imgs[i].hotspotY;
    }
    return sheet;
}

} // namespace swgb
