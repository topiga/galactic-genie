// SPDX-License-Identifier: GPL-3.0-or-later
// Included by game.cpp: desktop presentation using the installed HUD sheets.
namespace {
struct ClassicGarrisonLayout {
    size_t first, count, columns=4;
    float step=38;
    ClassicGarrisonLayout(size_t occupants,bool busy):first(occupants>size_t(busy?19:40)?occupants-size_t(busy?19:40):0),count(occupants-first) {
        const size_t rows=busy?1:3;
        if(count>rows*columns) {columns=(count+rows-1)/rows;step=114.f/float(columns-1);}
    }
    std::array<float,2> position(size_t index) const {
        const size_t cell=count-1-(index-first);
        return {float(int(275+float(cell%columns)*step)),42+float(cell/columns)*41};
    }
    int hit(float x,float y) const {
        // Later portraits are painted on top where original compressed columns overlap.
        for(size_t i=first+count;i>first;--i) {
            const auto p=position(i-1);
            if(x>=p[0] && x<p[0]+40 && y>=p[1] && y<p[1]+40) return int(i-1);
        }
        return -1;
    }
};

}

void Game::syncClassicHud() {
    const auto selected=selectedObjectsInOrder(false);
    const uint32_t subject=selected.empty()?0:selected.front()->spawnId;
    if(subject!=classicHudSubject_) {
        classicHudSubject_=subject; classicHudRoot_=true; classicGarrisonPressed_=0;
    }
}

std::array<Game::HudButton,16> Game::classicHudButtons(bool includeKeyboardOnly) {
    syncClassicHud();
    std::array<HudButton,16> slots{};
    Object *subject=findObject(classicHudSubject_);
    if(mapFlare_.targeting) {
        slots[14].kind=HudButton::CancelTarget; slots[14].helpId=4911; slots[14].icon=0;
        slots[14].label=commandText(assets_,19240,"Cancel");
        return slots;
    }
    if(!subject || subject->player!=localPlayer_ || !isInspectable(*subject)) return slots;
    if(healingCursorActive() || conversionCursorActive()) {
        slots[14].kind=HudButton::CancelTarget; slots[14].helpId=4911; slots[14].icon=0; slots[14].label=commandText(assets_,19240,"Cancel");
        return slots;
    }
    if(gatherPointBuildingId_==subject->spawnId) {
        // Original mode 0x6f replaces the command grid with remove/cancel.
        slots[0].kind=HudButton::RemoveRally; slots[0].helpId=4949; slots[0].icon=46;
        slots[0].label=buildingCommandTitle(*subject,BuildingCommand::RemoveGatherPoint);
        slots[14].kind=HudButton::CancelTarget; slots[14].helpId=4911; slots[14].icon=0; slots[14].label=commandText(assets_,19240,"Cancel");
        return slots;
    }
    // Foundations can be inspected, but their producer commands are
    // rejected until construction finishes.
    if(subject->underConstruction) return slots;
    const int civ=civilizationForPlayer(subject->player);
    const int iconSet=std::max(1,int(assets_.dat().civs[size_t(civ)].iconSet));
    std::vector<HudButton> entries;
    auto appendCosts=[&](HudButton &button,const auto &costs) {
        static constexpr const char *names[]={"Food","Carbon","Ore","Nova"};
        for(const auto &cost:costs) {
            if(!cost.flag || cost.type<0 || cost.type>=4 || cost.amount<=0) continue;
            if(resource(subject->player,cost.type)+.001f<cost.amount) button.shortOnResources=true;
            button.label+="  "+commandText(assets_,4301+cost.type,names[cost.type])+": "+std::to_string(cost.amount);
        }
    };
    auto units=[&](ActionMenuTab tab,const std::vector<const dat::Unit *> &options) {
        for(size_t i=0;i<options.size();++i) {
            const auto *u=options[i];
            HudButton b; b.kind=HudButton::Action; b.tab=tab; b.option=i;
            // The DAT hotkey resource follows the building, even for upgraded
            // walls and turrets. Scenario-only buttons may reuse a grid cell.
            if(isWorkboat(*subject) && u->id==199)b.shortcut=HudShortcut::PlaceAqua;
            if(!classicHudRoot_)switch(u->hotKeyId) {
                case 16352: b.shortcut=HudShortcut::PlaceNursery; break;
                case 16309: b.shortcut=HudShortcut::PlaceCarbon; break;
                case 16319: b.shortcut=HudShortcut::PlaceCenter; break;
                case 16376: b.shortcut=HudShortcut::PlaceFarm; break;
                case 16301: b.shortcut=HudShortcut::PlaceFood; break;
                case 16339: b.shortcut=HudShortcut::PlaceMonument; break;
                case 16351: b.shortcut=HudShortcut::PlaceNova; break;
                case 16305: b.shortcut=HudShortcut::PlaceOre; break;
                case 16353: b.shortcut=HudShortcut::PlacePower; break;
                case 16313: b.shortcut=HudShortcut::PlacePrefab; break;
                case 16344: b.shortcut=HudShortcut::PlaceResearch; break;
                case 16346: b.shortcut=HudShortcut::PlaceSpaceport; break;
                case 16340: b.shortcut=HudShortcut::PlaceWarCenter; break;
                case 16350: b.shortcut=HudShortcut::PlaceAirbase; break;
                case 16317: b.shortcut=HudShortcut::PlaceFortress; break;
                case 16367: b.shortcut=HudShortcut::PlaceHeavy; break;
                case 16357: b.shortcut=HudShortcut::PlaceTemple; break;
                case 16361: b.shortcut=HudShortcut::PlaceMech; break;
                case 16349: b.shortcut=HudShortcut::PlaceShipyard; break;
                case 16364: b.shortcut=HudShortcut::PlaceTroops; break;
                case 16375: case 16007: b.shortcut=HudShortcut::PlaceAntiAir; break;
                case 16378: b.shortcut=HudShortcut::PlaceGate; break;
                case 16371: b.shortcut=HudShortcut::PlaceLightWall; break;
                case 16318: b.shortcut=HudShortcut::PlaceSentry; break;
                case 16354: b.shortcut=HudShortcut::PlaceShield; break;
                case 16372: case 16373: case 16374: b.shortcut=HudShortcut::PlaceTurret; break;
                case 16369: case 16370: case 16379: b.shortcut=HudShortcut::PlaceWall; break;
                default: break;
            }
            if(subject->unit->id==109 && tab==ActionMenuTab::Units) {
                // Class and production row distinguish the eight civilization
                // variants from unrelated scenario recruits in the same slot.
                if(u->buttonId==1 && u->cls==58)b.shortcut=HudShortcut::TrainWorker;
                if(u->buttonId==2 && u->cls==54)b.shortcut=HudShortcut::TrainMedic;
                if(u->buttonId==3 && u->cls==52)b.shortcut=HudShortcut::TrainProbot;
            }
            // Production rows use the effective unit's DAT location, slot and
            // class. This includes upgrades while excluding unrelated heroes.
            if(tab==ActionMenuTab::Units) {
                struct TrainingKey { int location,slot,unitClass; HudShortcut command; };
                static constexpr TrainingKey training[]={
                    {45,7,16,HudShortcut::TrainAirDestroyer},
                    {45,7,40,HudShortcut::TrainAirDestroyer},
                    {45,8,11,HudShortcut::TrainCruiser},
                    {45,6,13,HudShortcut::TrainDestroyer},
                    {45,5,15,HudShortcut::TrainFrigate},
                    {45,5,39,HudShortcut::TrainFrigate},
                    {45,2,17,HudShortcut::TrainTransport},
                    {45,1,14,HudShortcut::TrainTrawler},
                    {317,3,59,HudShortcut::TrainAirTransport},
                    {317,7,48,HudShortcut::TrainAWing},
                    {317,2,43,HudShortcut::TrainBomber},
                    {317,1,48,HudShortcut::TrainFighter},
                    {87,2,55,HudShortcut::TrainAirTrooper},
                    {87,4,49,HudShortcut::TrainGrenadier},
                    {87,3,56,HudShortcut::TrainMounted},
                    {87,1,52,HudShortcut::TrainTrooper},
                    {101,4,53,HudShortcut::TrainAssaultMech},
                    {101,3,53,HudShortcut::TrainMechDestroyer},
                    {101,1,47,HudShortcut::TrainScout},
                    {101,2,53,HudShortcut::TrainStrikeMech},
                    {49,3,33,HudShortcut::TrainAntiAir},
                    {49,2,32,HudShortcut::TrainArtillery},
                    {49,1,35,HudShortcut::TrainPummel},
                    {104,1,50,HudShortcut::TrainPadawan},
                    {104,2,50,HudShortcut::TrainMaster},
                    {84,1,45,HudShortcut::TrainFreighter},
                    {82,1,48,HudShortcut::TrainUnique},
                    {82,1,52,HudShortcut::TrainUnique},
                    {82,1,56,HudShortcut::TrainUnique},
                    {82,1,57,HudShortcut::TrainUnique},
                    {82,1,63,HudShortcut::TrainUnique},
                    {82,1,64,HudShortcut::TrainUnique},
                    {82,2,34,HudShortcut::TrainCannon},
                    {82,3,44,HudShortcut::TrainBountyHunter},
                    {12,1,61,HudShortcut::TrainPowerDroid},
                    {319,9,56,HudShortcut::TrainNexu},
                    {319,10,56,HudShortcut::TrainReek},
                };
                for(const auto &row:training)
                    if(row.location==u->trainLocationId && row.slot==u->buttonId && row.unitClass==u->cls) {
                        b.shortcut=row.command;
                        break;
                    }
                // The fourth Fortress slot and last Nursery slot also hold
                // scenario units of the same class. Check their DAT bindings.
                if(u->trainLocationId==82 && u->buttonId==4 && u->cls==62 &&
                   u->hotKeyId>=16911 && u->hotKeyId<=16918)b.shortcut=HudShortcut::TrainAirCruiser;
                if(u->trainLocationId==319 && u->buttonId==11 && u->hotKeyId==16459)
                    b.shortcut=HudShortcut::TrainAcklay;
                // This row offers a prepaid reseed, not the worker's build order.
                if(isFoodProcessingCenter(*subject) && isLandFarm(*u))b.shortcut=HudShortcut::QueueFarm;
            }
            b.slp=(u->type==dat::UT_Building?kBuildingIconSlpBase:kUnitIconSlpBase)+iconSet-1;
            b.icon=u->iconId; b.preferred=int(u->buttonId)-(u->buttonId>=17 && u->buttonId<=31?17:1); b.label=unitDisplayName(*u);
            appendCosts(b,unitCosts(subject->player,*u));
            entries.push_back(b);
        }
    };
    if(!classicHudRoot_) {
        units(classicHudTab_,buildingOptions(*subject,classicHudTab_));
    } else {
        const auto selected=selectedObjectsInOrder(false);
        if(isWorker(*subject)) {
            for(auto tab:{ActionMenuTab::Economy,ActionMenuTab::Military,ActionMenuTab::Defense}) {
                const auto options=buildingOptions(*subject,tab);
                if(options.empty()) continue;
                HudButton b; b.kind=HudButton::Tab; b.tab=tab;
                b.helpId=tab==ActionMenuTab::Economy?41061:tab==ActionMenuTab::Military?41062:41063;
                b.preferred=tab==ActionMenuTab::Economy?0:tab==ActionMenuTab::Military?1:2;
                if(tab==ActionMenuTab::Military)b.shortcut=HudShortcut::MilitaryPage;
                if(tab==ActionMenuTab::Defense)b.shortcut=HudShortcut::DefensePage;
                b.icon=tab==ActionMenuTab::Economy?30:tab==ActionMenuTab::Military?31:29;
                b.label=tab==ActionMenuTab::Economy?commandText(assets_,19214,"Economic buildings"):
                        tab==ActionMenuTab::Military?commandText(assets_,19215,"Military buildings"):
                        commandText(assets_,19212,"Defensive buildings");
                entries.push_back(b);
            }
        } else if(isWorkboat(*subject)) {
            units(ActionMenuTab::Economy,buildingOptions(*subject,ActionMenuTab::Economy));
        } else if(subject->unit->type==dat::UT_Building) {
            units(ActionMenuTab::Units,productionOptions(*subject));
            if(subject->unit->id==84 || subject->unit->id==530) {
                // 505C96 / 505DB0: the two rows order carbon before food.
                static constexpr int resources[]={1,0,2}, icons[]={18,19,21};
                for(bool buy:{false,true}) for(int column=0;column<3;++column) {
                    HudButton b;
                    b.kind=buy?HudButton::Buy:HudButton::Sell;
                    b.option=resources[column];
                    b.preferred=(buy?9:5)+column;
                    b.icon=icons[column];
                    b.label=assets_.localizedString((buy?40076:40072)+column);
                    if(b.label.empty()) {
                        static constexpr const char *names[]={"Carbon","Food","Ore"};
                        b.label=std::string(buy?"Buy":"Sell")+" 100 "+names[column]+" for %d Nova";
                    }
                    const auto marker=b.label.find("%d");
                    if(marker!=std::string::npos)
                        b.label.replace(marker,2,std::to_string(commodityPrice(subject->player,int(b.option),buy)));
                    entries.push_back(b);
                }
            }
            const auto technologies=researchOptions(*subject);
            for(size_t i=0;i<technologies.size();++i) {
                const auto &tech=assets_.dat().techs[size_t(technologies[i])];
                HudButton b; b.kind=HudButton::Action; b.tab=ActionMenuTab::Research; b.option=i;
                b.slp=kTechnologyIconSlpBase+iconSet-1; b.icon=tech.iconId; b.preferred=int(tech.buttonId)-1;
                b.label=technologyDisplayName(technologies[i]);
                appendCosts(b,researchCosts(subject->player,tech));
                entries.push_back(b);
            }
        }
        if(subject->unit->type==dat::UT_Building) {
            const auto commands=buildingCommands(*subject);
            for(size_t i=0;i<commands.size();++i) {
                HudButton b; b.kind=HudButton::Action; b.tab=ActionMenuTab::Commands; b.option=i;
                b.preferred=commands[i]==BuildingCommand::Alarm?14:commands[i]==BuildingCommand::ReturnToWork?11:commands[i]==BuildingCommand::ToggleGate?0:commands[i]==BuildingCommand::Eject?12:13;
                if(commands[i]==BuildingCommand::RemoveGatherPoint) continue;
                if(commands[i]==BuildingCommand::Eject && garrisonedCount(*subject)==0) continue;
                if(commands[i]==BuildingCommand::CannonGround) b.preferred=2;
                if(commands[i]==BuildingCommand::Pack) b.preferred=1;
                if(commands[i]==BuildingCommand::Deploy) b.preferred=0;
                if(commands[i]==BuildingCommand::CancelTransform) continue;
                switch(commands[i]) {
                case BuildingCommand::Alarm: b.shortcut=HudShortcut::Alarm; break;
                case BuildingCommand::ReturnToWork: b.shortcut=HudShortcut::ReturnToWork; break;
                case BuildingCommand::SetGatherPoint: b.shortcut=HudShortcut::Rally; break;
                case BuildingCommand::Deploy: b.shortcut=HudShortcut::Deploy; break;
                case BuildingCommand::Pack: b.shortcut=HudShortcut::Pack; break;
                case BuildingCommand::CannonGround: b.shortcut=HudShortcut::AttackGround; break;
                default: break;
                }
                b.icon=buildingCommandIcon(*subject,commands[i]); b.label=buildingCommandTitle(*subject,commands[i]); entries.push_back(b);
            }
        } else {
            const auto commands=unitCommands(*subject);
            for(size_t i=0;i<commands.size();++i) {
                HudButton b; b.kind=HudButton::Action; b.tab=ActionMenuTab::Commands; b.option=i;
                if(isBuilder(*subject) && commands[i]!=UnitCommand::Stop) continue;
                // A lone idle worker leaves slot 3 empty. A group can still
                // have a moving worker behind an idle selection leader.
                if(commands[i]==UnitCommand::Stop && selected.size()==1 &&
                   isWorker(*subject) && idleSelectionCandidate(*subject,false)) continue;
                if(canAttackGround(*subject) && commands[i]!=UnitCommand::Stop && commands[i]!=UnitCommand::AttackGround && commands[i]!=UnitCommand::Unload && commands[i]!=UnitCommand::DropHolocron) continue;
                // 503055 sets the carried holocron's command in slot zero.
                b.preferred=commands[i]==UnitCommand::DropHolocron?0:(commands[i]==UnitCommand::Unload || commands[i]==UnitCommand::Convert)?13:commands[i]==UnitCommand::Stop?3:commands[i]==UnitCommand::Guard?1:commands[i]==UnitCommand::Follow?2:0;
                switch(commands[i]) {
                case UnitCommand::Patrol: b.shortcut=HudShortcut::Patrol; break;
                case UnitCommand::Guard: b.shortcut=HudShortcut::Guard; break;
                case UnitCommand::Follow: b.shortcut=HudShortcut::Follow; break;
                case UnitCommand::Stop: b.shortcut=HudShortcut::Stop; break;
                case UnitCommand::Convert: b.shortcut=HudShortcut::Convert; break;
                case UnitCommand::AttackGround: b.shortcut=HudShortcut::AttackGround; break;
                case UnitCommand::Unload: b.shortcut=HudShortcut::Unload; break;
                default: break;
                }
                b.icon=unitCommandIcon(commands[i]); b.label=unitCommandTitle(commands[i]); entries.push_back(b);
            }
            if(!isWorker(*subject) && canAttack(*subject)) for(size_t i=0;i<4;++i) {
                HudButton b; b.kind=HudButton::Action; b.tab=ActionMenuTab::Stances; b.option=i; b.preferred=4+int(i);
                constexpr HudShortcut shortcuts[]={HudShortcut::Aggressive,HudShortcut::Defensive,HudShortcut::StandGround,HudShortcut::Passive};
                b.shortcut=shortcuts[i];
                b.icon=int(size_t(subject->attackMode)==i?kStanceActiveIcons[i]:kStanceIcons[i]);
                b.label=assets_.localizedString(kStanceNameStrings[i]); entries.push_back(b);
            }
            if(hasAnyGarrisonTask(*subject)) {
                HudButton b; b.kind=HudButton::Garrison; b.helpId=41068; b.shortcut=HudShortcut::Garrison; b.preferred=12; b.icon=int(kCommandGarrisonIcon); b.label=commandText(assets_,40068,"Garrison"); entries.push_back(b);
            }
            if(isBuilder(*subject)) {
                HudButton b; b.kind=HudButton::Repair; b.helpId=4927; b.shortcut=HudShortcut::Repair; b.preferred=7; b.icon=int(kCommandRepairIcon); b.label=commandText(assets_,4127,"Repair"); entries.push_back(b);
            }
        }
        const auto military=std::count_if(selected.begin(),selected.end(),[&](const Object *o) {
            return o->player==localPlayer_ && !isWorker(*o) && o->unit->speed>0 && o->unit->type>=dat::UT_Combatant;
        });
        if(military>1) {
            // 0x502d20: slots 8..11; original help strings establish the formation names.
            const FormationType types[]={FormationType::Line,FormationType::Box,FormationType::Staggered,FormationType::Flank};
            const int normal[]={40,43,63,62},active[]={65,66,68,67};
            constexpr HudShortcut shortcuts[]={HudShortcut::LineFormation,HudShortcut::BoxFormation,HudShortcut::StaggeredFormation,HudShortcut::FlankFormation};
            const int help[]={41021,41020,41022,41023};
            for(int i=0;i<4;++i) {
                HudButton b; b.kind=HudButton::Formation; b.shortcut=shortcuts[i]; b.helpId=help[i]; b.option=size_t(types[i]); b.preferred=8+i;
                b.icon=selectedFormation_==types[i]?active[i]:normal[i]; b.label=assets_.localizedString(help[i]);
                const auto end=b.label.find("\n"); if(end!=std::string::npos) b.label.resize(end);
                for(size_t tag=b.label.find("<b>");tag!=std::string::npos;tag=b.label.find("<b>")) b.label.erase(tag,3);
                entries.push_back(b);
            }
        }
        if(subject->unit->type!=dat::UT_Building) {
            HudButton b; b.kind=HudButton::Destroy; b.helpId=4941; b.shortcut=HudShortcut::DeleteUnit; b.preferred=14; b.icon=int(kCommandDestroyIcon); b.label=commandText(assets_,19000,"Delete selected unit"); entries.push_back(b);
        }
    }
    // Original constructors use these DAT slots directly; empty cells remain empty.
    for(const auto &button:entries) if(button.preferred>=0 && button.preferred<15)
        slots[size_t(button.preferred)]=button;
    // The minimap switch also controls military tasks and stances (4928).
    // Filter resolved buttons so unrelated actions sharing these cells survive.
    if(!advancedMap_ && !includeKeyboardOnly && classicHudRoot_) {
        // The same switch gates unit deletion and formations (503103, 503c69).
        if(slots[14].kind==HudButton::Destroy)slots[14]={};
        if(slots[0].shortcut==HudShortcut::Patrol && selectionOrder_.size()==1 &&
           slots[3].shortcut==HudShortcut::Stop && idleSelectionCandidate(*subject,true))slots[3]={};
        for(auto &button:slots) {
            if(button.shortcut==HudShortcut::Patrol || button.shortcut==HudShortcut::Guard ||
               button.shortcut==HudShortcut::Follow || button.tab==ActionMenuTab::Stances ||
               button.kind==HudButton::Formation)
                button={};
        }
    }
    if(!classicHudRoot_) {
        // 0x504490/0x504900/0x504b80 and action 12: Economy -> Military -> Defense.
        slots[13].kind=HudButton::Tab; slots[13].helpId=4912; slots[13].icon=32;
        if(classicHudTab_==ActionMenuTab::Economy)slots[13].shortcut=HudShortcut::MoreBuildings;
        slots[13].tab=cycleBuildingTab(classicHudTab_,true);
        slots[13].label=commandText(assets_,4112,"Next building category");
        slots[14].kind=HudButton::Root; slots[14].icon=0; slots[14].label=commandText(assets_,9306,"Back");
    }
    return slots;
}

// Resolve after slot collisions and page filtering. The ordinary HUD click
// handles targeting, queued commands, feedback and save replay.
bool Game::collectHudShortcuts(const HudShortcut *choices,size_t count,InputState &in) {
    if(!classicHud_ || !count || tribute_.open || cheatMenuOpen_ ||
       in.selectPressed || in.pointerPressed || in.pointerHeld || in.commandPressed ||
       in.pointerTap || in.boxSelectActive || in.boxSelectCommit)return false;
    const auto buttons=classicHudButtons(true);
    const ClassicHudLayout layout(in.screenW,in.screenH,legacyHudReplay_);
    for(int slot=0;slot<16;++slot) {
        const auto command=buttons[slot].shortcut;
        if(command==HudShortcut::None || std::find(choices,choices+count,command)==choices+count)continue;
        in.pointerX=layout.x(layout.gridX+(slot%4)*layout.pitch+20);
        in.pointerY=layout.y(layout.gridY+(slot/4)*layout.pitch+20);
        in.selectPressed=true;
        in.hudShortcutClick=true;
        return true;
    }
    return false;
}

std::vector<Game::Object *> Game::classicGarrisonMembers() {
    std::vector<Object *> members;
    const Object *subject=findObject(classicHudSubject_);
    if(!subject || subject->player!=localPlayer_) return members;
    for(size_t slot:garrisonSlots(subject->spawnId)) members.push_back(&objects_[slot]);
    return members;
}

bool Game::idleSelectionCandidate(const Object &o,bool military) {
    if (!o.active || !o.unit || o.underConstruction || o.resourceDeathState ||
        !populationClass(o.unit->cls,military)) return false;
    // 4099b0 tests the controller's current task, including standing work and pursuit.
    return o.state==State::Idle && !o.moveGoalActive && !o.pointMovement.present &&
           !o.tacticalMovement.present && !o.exploration && !o.trade && !o.patrolActive &&
           !o.guardTargetId && !o.followTargetId && !o.hasEconomicGatherTask() &&
           !o.constructionTargetId && !o.repairTargetId && !o.healTargetId && !o.conversionTargetId &&
           !o.holocronTargetId && !o.garrisonTargetId && !o.attackTargetId && !o.attackGroundActive;
}

bool Game::selectNextBuilding(int hotKeyId) {
    if(cheatMenuOpen_ || actionMenuOpen_ || tribute_.open)return false;
    // Use the prototype shortcut shared by a building's civilization
    // variants. Leave the current selection intact on a failed lookup.
    Object *first=nullptr;
    Object *next=nullptr;
    const auto selected=selectionOrder_.empty()?0:selectionOrder_.front();
    bool after=false;
    for(auto &o:objects_) {
        if(o.player!=localPlayer_ || !o.unit || o.unit->type!=dat::UT_Building ||
           o.hitPoints<=0 || o.underConstruction)continue;
        // The three turret tiers share the placement and navigation commands.
        const int key=o.unit->hotKeyId;
        if(hotKeyId==resourceBuildingCommand) {
            if(key!=16301 && key!=16305 && key!=16309 && key!=16351)continue;
        } else if(key!=hotKeyId && !(hotKeyId==16372 && (key==16373 || key==16374)))continue;
        if(!isInspectable(o))continue;
        if(!first)first=&o;
        if(after){next=&o;break;}
        after=o.spawnId==selected;
    }
    if(!first)return false;
    auto &subject=*(next?next:first);
    cancelHudTarget();
    clearSelection();
    selectObject(subject);
    jumpCamera(subject.x,subject.y);
    if(playUnitSound_ && subject.unit->selectionSound>=0)
        playUnitSound_(subject.unit->selectionSound,civilizationForPlayer(localPlayer_));
    return true;
}

void Game::selectNextIdle(bool military) {
    auto &cycle=idleCycles_[military?1:0];
    const auto &list=ownerUpdateLists_[size_t(localPlayer_)];
    uint32_t previous=cycle.last;
    if (!selectionOrder_.empty()) {
        const auto *selected=findObject(selectionOrder_.front());
        if (selected && selected->unit && populationClass(selected->unit->cls,military)) previous=selected->spawnId;
    }
    const auto *last=findObject(previous);
    size_t slot=last && last->updateOwner==localPlayer_ && last->updateList==0 ? last->updateSlot : 0;
    for (size_t i=0;i<list.size();++i) {
        if (++slot>=list.size()) {slot=0;cycle.visitedHosts.clear();}
        const size_t index=list[slot];
        if (index&projectileEntry) continue;
        auto &actor=objects_[index];
        if (!idleSelectionCandidate(actor,military)) continue;
        Object *subject=&actor;
        if (actor.garrisonedInId>=0) {
            subject=findObject(uint32_t(actor.garrisonedInId));
            if (!subject || !isInspectable(*subject) || std::find(cycle.visitedHosts.begin(),cycle.visitedHosts.end(),
                    subject->spawnId)!=cycle.visitedHosts.end()) continue;
            if (cycle.visitedHosts.size()==250) cycle.visitedHosts.pop_front();
            cycle.visitedHosts.push_back(subject->spawnId);
        } else if (!isInspectable(actor)) continue;
        cycle.last=actor.spawnId;
        clearSelection();
        placementUnit_=nullptr;placementBuilderId_=0;wallDragActive_=false;
        gatherPointBuildingId_=0;garrisonCursorActive_=repairCursorActive_=false;
        selectObject(*subject);
        jumpCamera(subject->x,subject->y);
        if(playUnitSound_ && subject->unit->selectionSound>=0)
            playUnitSound_(subject->unit->selectionSound,civilizationForPlayer(subject->player));
        return;
    }
    cycle.visitedHosts.clear();
    playInterfaceFeedback(kInterfaceCannotDoSound);
}

#include "classic_tribute.h"
#include "classic_tech_tree.h"

void Game::cancelHudTarget() {
    mapFlare_.targeting=false;
    unitCommandCursorActive_=unitCommandJustBegun_=false;
    attackGroundCursorActive_=attackGroundJustBegun_=false;
    garrisonCursorActive_=repairCursorActive_=false;
    gatherPointBuildingId_=0; gatherPointJustBegun_=false;
    placementUnit_=nullptr; placementBuilderId_=0;
    placementJustBegun_=wallDragActive_=false;
    statusMessage_.clear(); statusTime_=0;
}

void Game::prepareMinimapDrag(InputState &in,MinimapGrab &grab) const {
    if(in.pointerPressed || (!in.boxSelectActive && !in.boxSelectCommit))grab.reset();
    if(!classicHud_ || !mapSize_ || tribute_.open || cheatMenuOpen_ || actionMenuOpen_ ||
       hudTargeting() || in.commandPressed || (!in.boxSelectActive && !in.boxSelectCommit))return;
    const ClassicHudLayout layout(in.screenW,in.screenH,legacyHudReplay_);
    const float px=in.boxStartX/layout.scale,py=(in.boxStartY-layout.top)/layout.scale;
    float tx,ty;
    const auto *view=assets_.minimapView(int(2*layout.ry),mapSize_);
    const auto target=[&](float x,float y) {
        return layout.cameraPoint(x,y,mapSize_,tx,ty,view);
    };
    if(!target(in.boxStartX,in.boxStartY) ||
       layout.mapControlAt(px,py,advancedMap_)>=0 || layout.helpHit(px,py) ||
       layout.idleHit(px,py))return;
    const float centerY=camY_-viewOffsetY();
    if(!grab) {
        float x,y;
        toScreen(tx,ty,x,y);
        // Stock drags center on the tile under the pointer (4574e3).
        // Keep the grab offset only for the unmasked fallback.
        const bool inside=!view && std::abs(x-camX_)*zoom_<=in.screenW*.5f &&
                          std::abs(y-centerY)*zoom_<=layout.top*.5f;
        grab=inside?std::array<float,2>{x-camX_,y-centerY}:std::array<float,2>{};
    }
    if(target(in.boxEndX,in.boxEndY)) {
        float x,y;
        toScreen(tx,ty,x,y);
        in.dragX=(camX_-x+(*grab)[0])*zoom_;
        in.dragY=(centerY-y+(*grab)[1])*zoom_;
    }
    if(in.boxSelectCommit)grab.reset();
    in.boxSelectActive=in.boxSelectCommit=in.cursorVisible=false;
    in.scrollX=in.scrollY=0;
    in.zoomStep=0;
}

void Game::handleClassicHudInput(InputState &in,bool allowOrders) {
    // Save focus before consuming HUD input and hiding the world cursor.
    hudPointerVisible_=in.cursorVisible;
    if (tribute_.open) return;
    if(in.menuBack && hudTargeting()) {
        cancelHudTarget();
        in.menuBack=false;
    }
    syncClassicHud();
    Object *subject=findObject(classicHudSubject_);
    if(in.menuBack && !classicHudRoot_) {classicHudRoot_=true; in.menuBack=false;}
    const bool worker=subject && subject->player==localPlayer_ && isWorker(*subject);
    if(in.cycleAttackMode) {
        if(worker) {classicHudRoot_=!classicHudRoot_; classicHudTab_=ActionMenuTab::Economy;}
        in.cycleAttackMode=false;
    } else if(worker && !classicHudRoot_ && !hudTargeting() && !actionMenuOpen_ &&
              (in.actionTabLeft || in.actionTabRight)) {
        classicHudTab_=cycleBuildingTab(classicHudTab_,in.actionTabRight);
        in.actionTabLeft=in.actionTabRight=false;
    }
    const ClassicHudLayout layout(in.screenW,in.screenH,legacyHudReplay_);
    if(in.boxStartY>=layout.top) {in.boxSelectActive=false; in.boxSelectCommit=false;}
    else {in.boxEndY=std::min(in.boxEndY,layout.top-1);}
    // A flare is a local presentation gesture. Consume it before either
    // selection or command dispatch, even with no selected unit or on pause.
    if(mapFlare_.targeting && (in.selectPressed || in.pointerTap || in.commandPressed || in.boxSelectCommit)) {
        float fx,fy;
        const bool world=in.pointerY<layout.top;
        const bool map=layout.mapPoint(in.pointerX,in.pointerY,mapSize_,fx,fy);
        if(world || map || layout.slot(in.pointerX,in.pointerY)==14) {
            if(world)screenToWorld(in.pointerX,in.pointerY,in.screenW,in.screenH,fx,fy);
            // Preserve gesture admission at the rim for existing journals.
            // Inside the mask, a flare marks the picked tile like a unit.
            else if(map)layout.cameraPoint(in.pointerX,in.pointerY,mapSize_,fx,fy,
                                           assets_.minimapView(int(2*layout.ry),mapSize_));
            if((world || map) && !in.boxSelectCommit)
                mapFlare_.place(fx,fy,scenarioInstructions_.now());
            else mapFlare_.targeting=false;
            in.selectPressed=in.pointerTap=in.commandPressed=in.boxSelectCommit=in.boxSelectActive=false;
            lastSelectionUnitId_=-1;
            return;
        }
    }
    if(in.pointerY<layout.top) {if(!in.pointerHeld) classicGarrisonPressed_=0; return;}
    const auto members=classicGarrisonMembers();
    const ClassicGarrisonLayout garrison(members.size(),subject && !subject->productionQueue.empty());
    if(in.pointerPressed) {
        const int hit=garrison.hit(in.boxStartX/layout.scale-layout.panelX,(in.boxStartY-layout.top)/layout.scale-layout.panelY);
        classicGarrisonPressed_=selectedObjectsInOrder(false).size()==1 && hit>=0?members[size_t(hit)]->spawnId:0;
    }

    const bool clicked=in.selectPressed || in.pointerTap;
    // A HUD click, including a minimap jump, breaks the battlefield double-click sequence.
    if (clicked) lastSelectionUnitId_=-1;
    const float px=in.pointerX/layout.scale,py=(in.pointerY-layout.top)/layout.scale;
    const float x=px-layout.panelX,y=py-layout.panelY;
    const auto sideButton=[&](float top) {
        return clicked && px>=layout.sideX && px<layout.sideX+50 && py>=top && py<top+19;
    };
    float tx,ty;
    // Only camera jumps use the click handler's tile-center conversion.
    // Orders and older journal entries retain their continuous targets.
    const auto *cameraMask=clicked && !in.commandPressed && !in.legacyMapClick
        ?assets_.minimapView(int(2*layout.ry),mapSize_):nullptr;
    const int mapButton=layout.mapControlAt(px,py,advancedMap_);
    if(mapButton>=0) {
        if(clicked) {
            if(mapButton==ClassicHudLayout::Advanced) {
                mapFlare_.targeting=false;
                advancedMap_=!advancedMap_;
                // Windows retains the chosen view, including its F4 rows.
            } else if(mapButton==ClassicHudLayout::Statistics) {
                toggleMapStatistics();
            } else if(mapButton==ClassicHudLayout::Flare) {
                const bool begin=!mapFlare_.targeting;
                cancelHudTarget();
                mapFlare_.targeting=begin;
            } else if(mapButton==ClassicHudLayout::Terrain)mapTerrain_=!mapTerrain_;
            else mapFilter_=mapButton;
            playInterfaceFeedback(kInterfaceButtonSound);
        }
    } else if(clicked && layout.helpHit(px,py)) {
        popupHelp_=!popupHelp_;
        playInterfaceFeedback(kInterfaceButtonSound);
    } else if (clicked && layout.idleHit(px,py)) {
        selectNextIdle(false);
    } else if(layout.cameraPoint(in.pointerX,in.pointerY,mapSize_,tx,ty,cameraMask)) {
        if(clicked) jumpCamera(tx,ty);
        if(in.commandPressed && allowOrders) {
            float sx,sy; toScreen(tx,ty,sx,sy);
            commandAtScreen((sx-camX_)*zoom_+in.screenW/2.f,(sy-camY_)*zoom_+in.screenH/2.f,in.screenW,in.screenH);
        }
    } else if(sideButton(layout.menuY)) {
        classicHudMenuRequested_=true;
    } else if(sideButton(layout.objectivesY)) {
        classicHudObjectivesRequested_=true;
    } else if (!legacyTributeSlot_ && sideButton(layout.diplomacyY) && !hasTributeSpaceport(localPlayer_)) {
        // The Spaceport gates payment, not inspection of the other players.
        classicHudDiplomacyRequested_=true;
    } else if (sideButton(legacyTributeSlot_?layout.chatY:layout.diplomacyY) && allowOrders) {
        if (!hasTributeSpaceport(localPlayer_)) showCannotDo(9863,"Tribute requires a Spaceport");
        else {
            cancelHudTarget();
            // Keep each row on the same player if a recipient resigns mid-click.
            for (int id=1;id<=8;++id) if (tributeRecipient(id)) tribute_.recipients.push_back(id);
            if (tribute_.recipients.empty()) { playInterfaceFeedback(kInterfaceCannotDoSound); }
            else { tribute_.open=true;playInterfaceFeedback(kInterfaceButtonSound); }
        }
    } else if (!legacyTributeSlot_ && sideButton(layout.treeY)) {
        classicHudTreeRequested_=true;
    } else if (!legacyTributeSlot_ && sideButton(layout.chatY)) {
        classicHudChatRequested_=true;
    } else if(clicked && subject && subject->player==localPlayer_) {
        const auto selected=selectedObjectsInOrder(false);
        if(selected.size()>1 && x>=185 && x<425 && y>=82 && y<162) {
            const size_t index=size_t((y-82)/40)*6+size_t((x-185)/40);
            if(index<selected.size()) {
                Object *chosen=selected[index]; clearSelection(); selectObject(*chosen);
                if(playUnitSound_ && chosen->unit->selectionSound>=0)
                    playUnitSound_(chosen->unit->selectionSound,civilizationForPlayer(chosen->player));
            }
        } else if(selected.size()==1 && garrison.hit(x,y)>=0) {
            const size_t index=size_t(garrison.hit(x,y));
            if(allowOrders && (in.pointerTap || classicGarrisonPressed_==members[index]->spawnId)) {
                enqueueGarrisonEjection(*subject,*members[index],true);
            }
        } else if(selected.size()==1 && x>=185 && x<435 && y>=123 && y<162) {
            const size_t index=size_t((x-185)/48);
            if(allowOrders && index==0 && subject->cannonTransformWork>=0.f)
                executeBuildingCommand(*subject,BuildingCommand::CancelTransform);
            else if(allowOrders && index<subject->productionQueue.size()) enqueueProductionCancellation(*subject,index);
        } else {
            const int slot=layout.slot(in.pointerX,in.pointerY);
            if(slot>=0) {
                auto b=classicHudButtons(in.hudShortcutClick)[size_t(slot)];
                if(in.legacyWorkerCell && b.kind==HudButton::Destroy && selected.size()==1 && isWorker(*subject))
                    b={};
                if(b.kind==HudButton::Tab) {classicHudTab_=b.tab; classicHudRoot_=false;}
                if(b.kind==HudButton::Root) {classicHudRoot_=true;}
                if(b.kind==HudButton::CancelTarget) cancelHudTarget();
                if(allowOrders && b.kind==HudButton::RemoveRally) {
                    executeBuildingCommand(*subject,BuildingCommand::RemoveGatherPoint);
                    gatherPointBuildingId_=0; gatherPointJustBegun_=false;
                }
                if(allowOrders && b.kind==HudButton::Formation) { applyFormation(FormationType(b.option)); playInterfaceFeedback(kInterfaceButtonSound); }
                if(allowOrders && (b.kind==HudButton::Buy || b.kind==HudButton::Sell)) {
                    localCommands_.enqueue([this,id=subject->spawnId,owner=subject->player,
                                            resource=int(b.option),buy=b.kind==HudButton::Buy] {
                        const auto *port=findObject(id);
                        if(!port || !port->active || port->player!=owner || port->underConstruction ||
                           (port->unit->id!=84 && port->unit->id!=530)) return;
                        if(tradeCommodity(owner,resource,buy)) playInterfaceFeedback(kInterfaceButtonSound);
                    });
                }
                if(allowOrders && b.kind==HudButton::Action) {
                    actionMenuObjectId_=subject->spawnId; actionMenuTab_=b.tab;
                    activateActionMenuOption(b.option);
                    actionMenuOpen_=false; actionMenuObjectId_=0;
                }
                if(allowOrders && (b.kind==HudButton::Garrison || b.kind==HudButton::Repair || b.kind==HudButton::Destroy)) {
                    const float offset=b.kind==HudButton::Garrison?20:b.kind==HudButton::Repair?72:124;
                    handleSelectionPanelClick(std::max(500.f,in.screenW-300.f)+offset,in.screenH-kSelectionPanelHeight+25,in.screenW,in.screenH);
                }
            }
        }
    }
    if(!in.pointerHeld) classicGarrisonPressed_=0;
    // UI gestures must never select, place, scroll or issue world orders underneath it.
    in.selectPressed=in.pointerTap=in.commandPressed=false;
    in.cursorVisible=false; in.zoomStep=0;
}

void Game::renderClassicHud(Renderer &r,int width,int height) {
    syncClassicHud();
    const ClassicHudLayout layout(width,height);
    const float unit=1/zoom_;
    float originX=0,originY=0;
    auto rect=[&](float x,float y,float w,float h,uint8_t red,uint8_t green,uint8_t blue) {
        r.fillRect(layout.x(originX+x)*unit,layout.y(originY+y)*unit,w*layout.scale*unit,h*layout.scale*unit,red,green,blue,255);
    };
    auto text=[&](const std::string &s,float x,float y,float size=11) {
        drawBitmapText(r,{s},layout.x(originX+x)*unit,layout.y(originY+y)*unit,size*layout.scale*unit/9);
    };
    auto icon=[&](int slp,int index,float x,float y,float size) {
        const auto *sheet=assets_.interfaceSheet(slp);
        if(!sheet || index<0 || size_t(index)>=sheet->frames.size()) return;
        const auto &frame=sheet->frames[size_t(index)];
        if(frame.w<=0 || frame.h<=0) return;
        const float factor=std::min(size/frame.w,size/frame.h);
        r.draw(frame.tex,{layout.x(originX+x+(size-frame.w*factor)/2)*unit,layout.y(originY+y+(size-frame.h*factor)/2)*unit,
            frame.w*factor*layout.scale*unit,frame.h*factor*layout.scale*unit,frame.u,frame.v,frame.u+frame.w,frame.v+frame.h});
    };
    auto croppedIcon=[&](int slp,int index,float x,float y,float cx,float cy,float cw,float ch) {
        const auto *sheet=assets_.interfaceSheet(slp);
        if(!sheet || index<0 || size_t(index)>=sheet->frames.size()) return;
        const auto &f=sheet->frames[size_t(index)];
        const float left=std::max(x,cx),top=std::max(y,cy),right=std::min(x+f.w,cx+cw),bottom=std::min(y+f.h,cy+ch);
        if(right<=left || bottom<=top) return;
        r.draw(f.tex,{layout.x(originX+left)*unit,layout.y(originY+top)*unit,(right-left)*layout.scale*unit,(bottom-top)*layout.scale*unit,
            f.u+left-x,f.v+top-y,f.u+right-x,f.v+bottom-y});
    };
    const int civ=civilizationForPlayer(localPlayer_);
    const int iconSet=std::max(1,int(assets_.dat().civs[size_t(civ)].iconSet));
    const auto *skin=assets_.interfaceSheet(layout.skinBase+std::clamp(iconSet,1,8));
    const bool hasSkin=skin && !skin->frames.empty();
    if(hasSkin) {
        const auto &f=skin->frames.front();
        // The expansion's 1024-wide sheets have 131 leading transparent rows.
        const float h=classicHudHeight(width);
        const float rows=std::min(float(f.h),h/layout.scale);
        r.draw(f.tex,{0,layout.top*unit,width*unit,h*unit,f.u,f.v+f.h-rows,f.u+f.w,f.v+f.h});
    }
    // Stock counters are bold with a shadow. The object panel uses bold
    // headings and smaller regular numbers, both without a shadow.
    using HudFont=Renderer::HudFont;
    const auto hudPixel=[&](HudFont font) {
        return (font==HudFont::Value?11:12)*layout.scale*unit/9;
    };
    const auto hudWidth=[&](const std::string &value,HudFont font) {
        const float pixel=hudPixel(font);
        const float width=r.measureHudText(value,interfaceFontPixels(pixel),font);
        return width<0?textWidth(r,value,pixel):width*unit;
    };
    const auto hudText=[&](const std::string &value,float x,float y,HudFont font,
                           uint8_t red=255,uint8_t green=255,uint8_t blue=255) {
        const float pixel=hudPixel(font);
        const int pixels=interfaceFontPixels(pixel);
        if(r.measureHudText("",pixels,font)<0) drawBitmapText(r,{value},x,y,pixel,red,green,blue);
        else r.drawHudText(value,x,y,pixels,font,red,green,blue);
    };
    if(mapStatistics_) {
        // At 800x600 the last line occupies y=410..418 above the panel at 430.
        float y=(layout.top-23*layout.scale)*unit;
        const auto row=[&](const std::string &value,uint8_t red=223,uint8_t green=223,uint8_t blue=223,
                           bool struck=false) {
            if(value.empty() || y<0)return;
            const auto font=HudFont::Counter;
            const float advance=hudWidth(value,font);
            const float x=(width-6*layout.scale)*unit-advance;
            const float line=y+std::round(7*layout.scale)*unit;
            const float thickness=std::max(1.f,std::round(layout.scale))*unit;
            if(struck)r.fillRect(x-unit,line+unit,advance,thickness,0,0,0,255);
            hudText(value,x,y,font,red,green,blue);
            if(struck)r.fillRect(x,line,advance,thickness,red,green,blue,255);
            y-=20*layout.scale*unit;
        };
        if(mapFilter_==ClassicHudLayout::Normal) {
            const auto entries=matchScores();
            std::array<ClassicRank,8> ranks{};
            const auto count=collectClassicRanks(ranks,entries);
            rankClassicScores(ranks,count,[&](int id,int peer) {
                const auto &self=players_[id-1],&ally=players_[peer-1];
                return self.alliedVictory && ally.alliedVictory &&
                       self.diplomacy[peer]==0 && ally.diplomacy[id]==0;
            });
            for(size_t i=0;i<count;++i) {
                const auto &rank=ranks[i];
                const auto &entry=*std::find_if(entries.begin(),entries.end(),
                    [&](const ScoreRow &item){return item.id==rank.id;});
                const auto c=entry.color;
                row(entry.name+": "+std::to_string(rank.score)+"/"+std::to_string(rank.teamScore),c.r,c.g,c.b,rank.struck);
            }
        } else {
            // 20500..20528 are localized format strings in the installed DLL.
            std::array<int,29> counts{};
            bool port=false;
            // Sleeping units still count, even when absent from the awake list.
            for(const auto &o:objects_) {
                if(o.player!=localPlayer_ || !o.active || !o.unit || o.underConstruction || o.resourceDeathState || o.hitPoints<=0)continue;
                const int cls=o.unit->cls;
                if(mapFilter_==ClassicHudLayout::Combat) {
                    countCombatUnit(counts,cls,o.unit->id);
                    continue;
                }
                if(showsMarketPrices(o.unit->id))port=true;
                const auto *role=o.jobUnit?o.jobUnit:o.unit;
                const bool idle=(cls==14 || cls==58) && idleSelectionCandidate(o,false);
                if(int label=economicStatRow(cls,role->id,idle))++counts[label];
            }
            const auto formatted=[&](int label,int first,int second=0) {
                auto value=assets_.localizedString(20500+label);
                for(int number:{first,second}) {
                    const auto pos=value.find("%d");
                    if(pos==std::string::npos)break;
                    value.replace(pos,2,std::to_string(number));
                }
                row(value);
            };
            if(port) {
                constexpr int types[]={1,0,2};
                for(int i=0;i<3;++i)
                    formatted(i,commodityPrice(localPlayer_,types[i],true),commodityPrice(localPlayer_,types[i],false));
            }
            for(int i:{3,5,27,6,7,8,9,10,11,12,13,14,23,15,16,17,18,19,20,21,28,22,24,25,26})
                if(counts[i])formatted(i,counts[i]);
        }
    }
    const std::string &ageLabel=assets_.localizedString(4200+aiTechLevel(localPlayer_));
    const float halfAge=std::floor(hudWidth(ageLabel,HudFont::Counter)/(2*unit))*unit;
    hudText(ageLabel,layout.x(layout.ageX)*unit-halfAge,layout.y(layout.ageY)*unit,HudFont::Counter);
    const int resources[]={1,0,3,2};
    const auto inventory=[&](size_t field,const std::string &value) {
        const float right=layout.x(layout.inventoryRight[field])*unit;
        hudText(value,right-hudWidth(value,HudFont::Counter),layout.y(layout.inventoryY)*unit,HudFont::Counter);
    };
    for(int i=0;i<4;++i) inventory(i,std::to_string(int(resource(localPlayer_,resources[i]))));
    inventory(4,std::to_string(int(populationUsed(localPlayer_)))+"/"+std::to_string(int(populationCapacity(localPlayer_))));
    // Terrain and objects use the same isometric transform as minimap input.
    const auto &terrains=assets_.dat().terrainBlock.terrains;
    // The HUD sheet already supplies the black interior and its thin rim.
    // Repainting darkness over the projected diamond clips the artwork.
    if(mapTerrain_ || !hasSkin)for(int y=int(layout.mapY-layout.ry);y<layout.mapY+layout.ry;++y) {
        const float halfWidth=(layout.rx+5)*(1-std::abs((y+.5f-layout.mapY)/layout.ry));
        if(!mapTerrain_) {
            rect(layout.mapX-halfWidth,y,2*halfWidth,1,0,0,0);
            continue;
        }
        for(int x=int(std::ceil(layout.mapX-halfWidth));x<layout.mapX+halfWidth;x+=2) {
            float tx,ty;
            if(!layout.mapPoint(layout.x(x+.5f),layout.y(y+.5f),mapSize_,tx,ty)) continue;
            const int terrain=rememberedTerrainAt(int(tx),int(ty));
            if(terrain<0 || size_t(terrain)>=terrains.size()) continue;
            const auto c=assets_.palette()[terrains[size_t(terrain)].colors[0]];
            const int visibility=tileVisibility(int(tx),int(ty));
            if(!visibility && hasSkin)continue;
            const float light=visibility==2?1.f:visibility==1?144.f/255:0;
            rect(x,y,std::min(2.f,layout.mapX+halfWidth-x),1,uint8_t(c.r*light),uint8_t(c.g*light),uint8_t(c.b*light));
        }
    }
    // The map uses a dedicated DAT palette index, independent of the
    // sprite ramp. A remembered snapshot cannot retain a selection.
    const auto &colors=assets_.dat().playerColours;
    std::array<Rgba,9> mapColors{};
    for(int id=1;id<=8;++id) {
        const auto index=playerColorIndex(id);
        const int ink=index<colors.size()?colors[index].minimapColor:20;
        mapColors[id]=assets_.palette()[uint8_t(ink)];
    }
    const auto *view=assets_.minimapView(int(2*layout.ry),mapSize_);
    auto marker=[&](const Object &o,bool remembered) {
        if(!o.active || o.hidden || o.player<=0 || o.player>8) return;
        if(mapFilter_==ClassicHudLayout::Combat && (!o.unit || !populationClass(o.unit->cls,true)))return;
        if(mapFilter_==ClassicHudLayout::Economic) {
            if(!o.unit)return;
            // The installed help specifies traders, depots and trade buildings.
            // DAT command families also cover the alternate depot graphics.
            if(o.unit->cls!=45) {
                if(o.unit->type!=dat::UT_Building)return;
                if(o.player!=localPlayer_ && o.unit->hotKeyId!=16346 && o.unit->id!=530)return;
                switch(o.unit->hotKeyId) {
                case 16301: case 16305: case 16309: case 16319: case 16346: break;
                default: if(o.unit->id!=530)return;
                }
            }
        }
        const auto p=layout.markerOrigin(o.x,o.y,mapSize_,view,1);
        const auto c=!remembered && o.selected?Rgba{255,255,255,255}:mapColors[o.player];
        const float light=remembered?144.f/255:1.f;
        r.fillRect(p[0]*unit,p[1]*unit,3*layout.scale*unit,3*layout.scale*unit,uint8_t(c.r*light),uint8_t(c.g*light),uint8_t(c.b*light),255);
    };
    for(const auto &o:objects_) if(renderObjectVisible(o)) marker(o,false);
    for(const auto &entry:rememberedObjects_) if(!renderObjectVisible(entry.second) && tileVisibility(int(entry.second.x),int(std::ceil(entry.second.y))-1)>0) marker(entry.second,true);
    if(view) {
        // Use the playable center, independent of elevation at the four
        // screen corners. The original world axes are rotated relative to ours.
        const float dx=camX_/kTileHalfW,dy=(camY_-viewOffsetY())/kTileHalfH;
        const auto box=view->bounds(int(mapSize_-(dy-dx)*.5f),int((dy+dx)*.5f),
                                    int(width/(2*kTileHalfW*zoom_)),int(layout.top/(2*kTileHalfH*zoom_)));
        for(int offset:{1,0}) {
            const uint8_t ink=offset?0:255;
            view->outline(box,[&](int x,int y,int length) {
                rect(layout.mapX-layout.rx+x+offset,layout.mapY-layout.ry+y+offset,length,1,ink,ink,ink);
            });
        }
    } else {
        std::array<std::array<float,2>,4> corners;
        for(int i=0;i<4;++i) {
            float tx,ty; screenToWorld((i==1 || i==2)?float(width):0,(i>=2)?layout.top:0,width,height,tx,ty);
            corners[size_t(i)]=layout.project(std::clamp(tx,0.f,float(mapSize_)),std::clamp(ty,0.f,float(mapSize_)),mapSize_);
        }
        // Draw the complete shadow first so corners of the white camera
        // outline stay connected, even when clipped against the map edge.
        const auto cameraOutline=[&](float offset,uint8_t ink) {
            for(int i=0;i<4;++i) {
                const auto &a=corners[i],&b=corners[(i+1)%4];
                r.drawLine((a[0]+offset)*unit,(a[1]+offset)*unit,
                           (b[0]+offset)*unit,(b[1]+offset)*unit,unit,ink,ink,ink,255);
            }
        };
        cameraOutline(1,0);
        cameraOutline(0,255);
    }
    const auto &primary=ownerUpdateLists_[size_t(localPlayer_)];
    bool idleWorker=false;
    for (size_t slot=0;slot<primary.size() && !idleWorker;++slot) {
        const size_t index=primary[slot];
        idleWorker=!(index&projectileEntry) && idleSelectionCandidate(objects_[index],false);
    }
    const double now=scenarioInstructions_.now();
    mapFlare_.advance(now);
    const auto flarePosition=[&](const MapFlare::Mark &mark) {
        const auto p=layout.markerOrigin(mark.x,mark.y,mapSize_,view);
        return std::array<float,2>{std::round(p[0]/layout.scale),std::round((p[1]-layout.top)/layout.scale)};
    };
    // Only the shrinking outlines use the five notification slots.
    for(const auto &mark:mapFlare_.rings) {
        const double flareAge=now-mark.start;
        if(flareAge<0 || flareAge>=2.4)continue;
        const auto [x,y]=flarePosition(mark);
        constexpr int radii[]={16,11,8,6,4,2};
        const int stage=flareAge<.7?0:flareAge<1.?1:flareAge<1.3?2:
                        flareAge<1.6?3:flareAge<1.9?4:5;
        const int radius=radii[stage];
        for(int offset:{1,0}) {
            const auto ink=assets_.palette()[offset?0:71-stage];
            for(int edge:{-radius,radius}) {
                rect(x-radius+offset,y+edge+offset,2*radius+1,1,ink.r,ink.g,ink.b);
                rect(x+edge+offset,y-radius+1+offset,1,2*radius-1,ink.r,ink.g,ink.b);
            }
        }
    }
    // Crosses share the minimap clock and outlive their outlines.
    for(const auto &mark:mapFlare_.crosses) {
        if(now<mark.start || now-mark.start>=13.6)continue;
        const auto [x,y]=flarePosition(mark);
        const auto cross=mapFlare_.gold?assets_.palette()[69]:Rgba{255,255,255,255};
        for(int offset:{1,0}) {
            const auto ink=offset?Rgba{0,0,0,255}:cross;
            for(int i=-4;i<=4;++i) {
                rect(x+i+offset,y+i,1,1,ink.r,ink.g,ink.b);
                if(i)rect(x-i+offset,y+i,1,1,ink.r,ink.g,ink.b);
            }
        }
    }
    if (!idleWorker) idleButtonBright_=false;
    else if (!idleButtonActive_ || now-idleButtonLastBlink_>=1.) {
        idleButtonBright_=!idleButtonBright_;
        idleButtonLastBlink_=now;
    }
    idleButtonActive_=idleWorker;
    croppedIcon(layout.minimapSheet,popupHelp_?1:0,layout.helpX,layout.helpY,
                layout.helpX,layout.helpY,layout.helpSize,layout.helpSize);
    for(int i=0;i<(advancedMap_?ClassicHudLayout::ButtonCount:1);++i) {
        const auto c=layout.mapControl(i);
        const bool active=i==mapFilter_;
        // GAME.SIN clips the horizontal leads when a frame is wider than its control.
        croppedIcon(layout.minimapSheet,c.frame+int(active),c.x,c.y,c.x+c.clipLeft,c.y,c.clipWidth,std::max(32,c.diameter));
    }
    croppedIcon(layout.minimapSheet,idleButtonBright_?16:12,layout.idleX,layout.idleY,layout.idleX,layout.idleY,layout.idleSize,layout.idleSize);
    croppedIcon(50754,0,layout.sideX,layout.menuY,layout.sideX,layout.menuY,50,19);
    // A restore replays the UI clock without drawing intermediate frames.
    // Keep both the icon and the text on the same one-second cadence.
    const bool noticeVisible=objectivesChanged_ && now>=objectiveNoticeStart_;
    const bool noticeBright=noticeVisible && std::fmod(now-objectiveNoticeStart_,2.)<1.;
    croppedIcon(50754,2,layout.sideX,layout.chatY,layout.sideX,layout.chatY,50,19);
    croppedIcon(50754,tribute_.open?7:6,layout.sideX,layout.diplomacyY,layout.sideX,layout.diplomacyY,50,19);
    croppedIcon(50754,4,layout.sideX,layout.treeY,layout.sideX,layout.treeY,50,19);
    croppedIcon(50754,noticeBright ? 10 : 8,layout.sideX,layout.objectivesY,layout.sideX,layout.objectivesY,50,19);
    if (noticeVisible) {
        // GAME.SIN centers this panel in the right half of the viewport at y=6.
        const std::string &notice=assets_.localizedString(3117);
        const uint8_t shade=noticeBright ? 255 : 100;
        const float center=width*.75f*unit;
        if(!r.drawScenarioInstruction(notice,center,6*unit,255,shade,shade,true)) {
            const float size=12.f*unit/9;
            drawBitmapText(r,{notice},center-textWidth(r,notice,size)/2,6*unit,size,255,shade,shade);
        }
    }
    const auto buttons=classicHudButtons();
    for(size_t i=0;i<buttons.size();++i) if(buttons[i].kind!=HudButton::Empty) {
        const float x=layout.gridX+float(i%4)*layout.pitch,y=layout.gridY+float(i/4)*layout.pitch;
        if(buttons[i].kind==HudButton::Sell || buttons[i].kind==HudButton::Buy) {
            const bool buy=buttons[i].kind==HudButton::Buy;
            const auto price=std::to_string(commodityPrice(localPlayer_,int(buttons[i].option),buy));
            icon(buttons[i].slp,buttons[i].icon,x+7,y+1,25);
            text((buy?"-":"+")+price,x+4,y+27,9);
        } else if(buttons[i].icon>=0) {
            icon(buttons[i].slp,buttons[i].icon,x+2,y+2,36);
            // Keep the command interactive so a click still explains the shortage.
            if(buttons[i].shortOnResources) {
                if(auto *mask=assets_.commandStipple()) {
                    const float left=layout.x(x+2),top=layout.y(y+2),size=36*layout.scale*unit;
                    const float u=(int(left)+int(top))%2;
                    r.draw(mask,{left*unit,top*unit,size,size,u,0,u+36,36});
                }
            }
        }
        else text(buttons[i].label,x+2,y+13,9);
    }
    const auto outlined=[&](const std::string &label,float left,float top,bool yellow=false) {
        // Four diagonal passes leave the small openings in the original glyphs.
        for(int dx:{-1,1})for(int dy:{-1,1})
            hudText(label,left+dx*unit,top+dy*unit,HudFont::Heading,0,0,0);
        hudText(label,left,top,HudFont::Heading,255,255,yellow?0:255);
    };
    const auto prompt=[&](const std::string &label,float x=4) {
        outlined(label,layout.x(x)*unit,layout.y(-19)*unit);
    };

    const auto showHelp=[&](const std::string &title,const std::string &body) {
        if(body.empty()) {
            if(!title.empty())prompt(title);
            return;
        }
        // GAME.SIN rollover panel starts 4 pixels from the left. The
        // original leaves 130 pixels for help above the compact HUD.
        const float top=layout.y(-130)*unit;
        const float left=layout.x(4)*unit;
        // The panel alternates opaque black pixels with the live scene.
        // Repeat the existing even-sized command mask without stretching it.
        if(auto *mask=assets_.commandStipple()) {
            const int w=int(layout.x(540)),h=int(layout.x(128));
            const float u=(int(layout.x(4))+int(layout.y(-130)))&1;
            for(int y=0;y<h;y+=36)for(int x=0;x<w;x+=36) {
                const float dx=std::min(w-x,36),dy=std::min(h-y,36);
                r.draw(mask,{left+x*unit,top+y*unit,dx*unit,dy*unit,u,0,u+dx,dy});
            }
        } else r.fillRect(left,top,layout.x(540)*unit,layout.x(128)*unit,0,0,0,128);
        hudText(title,layout.x(9)*unit,top,HudFont::Counter);
        // Measure the localized text in the same proportional face used to draw it.
        int line=0;
        const auto emit=[&](const std::string &value) {
            if(line<6)hudText(value,layout.x(9)*unit,top+layout.x(18+line*18)*unit,HudFont::HelpBody);
            ++line;
        };
        std::istringstream paragraphs(body);
        std::string paragraph;
        while(line<6 && std::getline(paragraphs,paragraph)) {
            std::istringstream words(paragraph);
            std::string current,word;
            while(line<6 && words>>word) {
                const auto next=current.empty()?word:current+" "+word;
                if(!current.empty() && hudWidth(next,HudFont::HelpBody)>layout.x(530)*unit) {
                    emit(current);
                    current=word;
                } else current=next;
            }
            emit(current);
        }
    };
    if(hudPointerVisible_ && !tribute_.open && !cheatMenuOpen_) {
        const auto panelHelp=[&](int label,int help) {
            if(!popupHelp_)return std::string{};
            auto text=originalHelpText(help,nullptr,nullptr);
            if(hudShortcutLabel_) {
                const auto shortcut=hudShortcutLabel_(label,HudShortcut::None);
                if(!shortcut.empty())text+=(text.empty()?"":"\n")+shortcut;
            }
            return text;
        };
        // The sidebar remains interactive even with no selected subject.
        if(cursorX_>=layout.x(layout.sideX) && cursorX_<layout.x(layout.sideX+50)) {
            const auto sideHelp=[&](float y,int label,int help,const char *fallback) {
                if(cursorY_<layout.y(y) || cursorY_>=layout.y(y+19))return;
                showHelp(commandText(assets_,label,fallback),panelHelp(label,help));
            };
            sideHelp(layout.menuY,19299,4915,"Menu");
            sideHelp(layout.objectivesY,19300,4945,"Objectives");
            sideHelp(layout.chatY,19301,4913,"Chat");
            sideHelp(layout.diplomacyY,19298,4914,"Diplomacy");
            sideHelp(layout.treeY,19282,41101,"Technology tree");
        }
        const int mapButton=layout.mapControlAt(cursorX_/layout.scale,(cursorY_-layout.top)/layout.scale,advancedMap_);
        if(mapButton>=0) {
            const auto c=layout.mapControl(mapButton);
            const int label=mapButton==ClassicHudLayout::Advanced && advancedMap_?4129:
                            mapButton==ClassicHudLayout::Statistics && mapStatistics_?4117:c.label;
            const int help=mapButton==ClassicHudLayout::Terrain?41114:label+(label<10000?800:1000);
            showHelp(assets_.localizedString(label),panelHelp(label,help));
        } else if(layout.helpHit(cursorX_/layout.scale,(cursorY_-layout.top)/layout.scale))
            prompt(assets_.localizedString(popupHelp_?40110:40109));
        else if(layout.idleHit(cursorX_/layout.scale,(cursorY_-layout.top)/layout.scale)) {
            // The installed long description embeds a fixed military key.
            // Pair the localized action names with the player's live bindings.
            std::string detail;
            if(popupHelp_) {
                detail=assets_.localizedString(19023);
                if(hudShortcutLabel_) {
                    const auto worker=hudShortcutLabel_(19023,HudShortcut::None);
                    const auto military=hudShortcutLabel_(19068,HudShortcut::None);
                    if(!worker.empty())detail+=" "+worker;
                    if(!military.empty())detail+="\n"+assets_.localizedString(19068)+" "+military;
                }
            }
            showHelp(assets_.localizedString(40108),detail);
        } else if(popupHelp_ && !mapFlare_.targeting) {
            float tx,ty;
            if(layout.mapPoint(cursorX_,cursorY_,mapSize_,tx,ty))
                showHelp(assets_.localizedString(42000),originalHelpText(43000,nullptr,nullptr));
        }
    }
    if(mapFlare_.targeting) {
        const auto message=assets_.localizedString(3097);
        const float x=(width*unit-hudWidth(message,HudFont::Heading))/2;
        outlined(message,x,layout.y(-61)*unit,true);
        if(hudPointerVisible_ && cursorY_<layout.top)
            prompt(assets_.localizedString(oneButtonHints_?3717:3917),5);
        return;
    }
    // Short world prompts are independent of F1's extended panel help.
    if(hudHoverId_ && hudPointerVisible_ && cursorY_<layout.top && !hudTargeting()) {
        const auto *target=findObject(hudHoverId_);
        if(target && isInspectable(*target) && renderObjectVisible(*target)) {
            const int cls=target->unit->cls;
            const bool ship=cls==11 || (cls>=13 && cls<=17) || cls==39 || cls==40;
            const bool building=target->unit->type==dat::UT_Building && cls!=34 && cls!=36;
            // The DLL pairs single-click 37xx with right-click 39xx.
            const int action=oneButtonHints_?3700:3900;
            int label=0;
            if(cursorMode_==CursorMode::Attack)
                label=action+(cls==6?3:ship?4:building?2:1);
            else if(cursorMode_==CursorMode::Heal)label=action;
            else if(cursorMode_==CursorMode::Convert)label=action+(building?52:51);
            else if(cursorMode_==CursorMode::Garrison)
                label=action+(isTransport(*target)?6:target->unit->id==319?25:34);
            else if(cursorMode_==CursorMode::Normal && hudAltGarrison_)label=action+14;
            else if(cursorMode_==CursorMode::ContextWork && cls==28)label=action+22;
            else if(cursorMode_==CursorMode::ContextWork && target->unit->id==104)label=action+32;
            else if(cursorMode_==CursorMode::ContextDeposit)label=action+23;
            else if(cursorMode_==CursorMode::ContextBuild)label=action+(target->unit->id==199?24:55);
            else if(cursorMode_==CursorMode::ContextRepair)label=action+(cls==6?13:building?5:33);
            else if(cursorMode_==CursorMode::ContextGather)switch(target->resourceType) {
            case 0:
                if(cls==7)label=action+(isLandFarm(*target->unit)?27:28);
                else if(cls>=23 && cls<=25)label=action+7;
                else if(isHuntPrey(*target->unit) && isLiveAnimal(*target))label=action+10;
                else label=action+9;
                break;
            case 1: label=action+8; break;
            case 2: label=action+11; break;
            case 3: label=action+12; break;
            }
            // Inspection names the required collector even with no active order.
            else if(cursorMode_==CursorMode::Normal && cls==28)label=3820;
            else if(cursorMode_==CursorMode::Normal &&
                    (target->player==0 || target->player==localPlayer_) && isGatherable(*target)) {
                if(cls==7)label=isLandFarm(*target->unit)?3827:3828;
                else if(cls>=23 && cls<=25)label=3821;
                else if(isHuntPrey(*target->unit) && isLiveAnimal(*target))label=3826;
                else if(target->unit->id==59)label=3823;
                else {
                    constexpr int sourceLabel[]={3829,3822,3824,3825};
                    label=sourceLabel[target->resourceType];
                }
            }
            else if(cursorMode_==CursorMode::Normal && target->player==localPlayer_)switch(cls) {
            case 58: label=3800; break; // Worker
            case 18: label=3801; break; // Building
            case 43: case 44: case 47: case 49: case 52: case 53: case 55: case 56:
                label=3803; break; // Military
            case 32: case 33: case 35: case 36: label=3805; break; // Siege
            case 50: case 51: label=3806; break; // Force user
            case 9: case 10: label=3808; break; // Defensive building
            case 34: label=3809; break; // Packed cannon
            case 8: label=3810; break; // Gate
            default: if(ship)label=3804; break;
            }
            if(label) {
                const auto &message=assets_.localizedString(label);
                const auto split=message.find(". ");
                if(split!=std::string::npos && hudWidth(message,HudFont::Heading)>(width-10)*unit) {
                    outlined(message.substr(0,split+1),layout.x(5)*unit,layout.y(-35)*unit);
                    prompt(message.substr(split+2),5);
                } else prompt(message,5);
            }
        }
    }
    Object *subject=findObject(classicHudSubject_);
    if(!subject || !isInspectable(*subject)) return;
    const int selectedCiv=civilizationForPlayer(subject->player);
    const int selectedIcons=std::max(1,int(assets_.dat().civs[size_t(selectedCiv)].iconSet));
    const auto selected=selectedObjectsInOrder(false);
    originX=selected.size()==1?layout.infoX:layout.panelX;
    originY=selected.size()==1?layout.infoY:layout.panelY;
    std::string hoverLabel,detail;
    const auto statHelp=[&](float x,float y,float width,float height,int stringId) {
        if(hudPointerVisible_ && !tribute_.open && stringId>=0 &&
           cursorX_>=layout.x(originX+x) && cursorX_<layout.x(originX+x+width) &&
           cursorY_>=layout.y(originY+y) && cursorY_<layout.y(originY+y+height)) {
            hoverLabel=assets_.localizedString(stringId);
            if(popupHelp_)detail=originalHelpText(stringId+1000,nullptr,nullptr);
        }
    };
    const auto panelValue=[&](const std::string &value,float x,float y) {
        hudText(value,layout.x(originX+x)*unit,layout.y(originY+y)*unit,HudFont::Value);
    };
    const auto elide=[](std::string &value,const auto &fits) {
        if(value.empty() || (value.size()<=128 && fits(value)))return;
        do {
            size_t last=std::min<size_t>(128,value.size()-1);
            while(last && (value[last]&0xc0)==0x80) --last;
            value.resize(last);
        } while(!value.empty() && !fits(value+"..."));
        value+="...";
    };
    if(selected.size()==1) {
    const int sheet=subject->unit->type==dat::UT_Building?kBuildingIconSlpBase:kUnitIconSlpBase;
    // The single-selection frame is hollow. Unit portraits start one
    // pixel under its top and left edges, exposing the skin opposite.
    rect(180,47,40,2,255,201,121);
    rect(180,85,40,2,255,201,121);
    rect(180,49,2,36,255,201,121);
    rect(218,49,2,36,255,201,121);
    const int inset=sheet==kUnitIconSlpBase?1:0;
    rect(182,49,36-inset,36-inset,0,0,0);
    croppedIcon(sheet+selectedIcons-1,subject->unit->iconId,182-inset,49-inset,182,49,36,36);
    // Integer glyph advances can grow faster than the scaled panel. Keep
    // localized names clear of the divider without shrinking short names.
    auto title=objectDisplayName(*subject);
    const float titleX=layout.x(originX+180)*unit,titleY=layout.y(originY+32)*unit;
    int titlePixels=interfaceFontPixels(hudPixel(HudFont::Heading));
    if(r.measureHudText("",titlePixels,HudFont::Heading)<0) {
        hudText(title,titleX,titleY,HudFont::Heading,0,255,0);
    } else {
        const auto fits=[&](const std::string &s) {
            return r.measureHudText(s,titlePixels,HudFont::Heading)<=layout.x(256);
        };
        while(title.size()<=128 && titlePixels>11 && !fits(title)) --titlePixels;
        elide(title,fits);
        r.drawHudText(title,titleX,titleY,titlePixels,HudFont::Heading,0,255,0);
    }
    const float healthX=layout.skinBase==51100?223:225;
    panelValue(std::to_string(int(subject->hitPoints))+"/"+std::to_string(int(subject->maxHitPoints)),healthX,84);
    rect(180,89,40,4,75,10,10);
    rect(180,89,40*std::clamp(subject->hitPoints/std::max(1.f,subject->maxHitPoints),0.f,1.f),4,0,255,0);
    if(subject->maxShieldPoints>0) {
        rect(180,99,40,3,75,45,0);
        rect(180,99,40*std::clamp(subject->shieldPoints/subject->maxShieldPoints,0.f,1.f),3,240,185,40);
        panelValue(std::to_string(int(subject->shieldPoints))+"/"+std::to_string(int(subject->maxShieldPoints)),healthX,94);
    }
    if(subject->unit->cls==50 && !aiConversionSourceVirtual30(subject->unit->id,subject->unit->copyId)) {
        icon(50731,10,280,94,16);
        statHelp(280,94,50,16,42027);
        text(std::to_string(int(subject->conversionCharge+.5f))+"%",300,94,10);
    }
    }
    if(selected.size()>1) {
        for(size_t i=0;i<std::min(size_t(12),selected.size());++i) {
            const auto *o=selected[i];
            const int set=std::max(1,int(assets_.dat().civs[size_t(civilizationForPlayer(o->player))].iconSet));
            const float x=185+(i%6)*40,y=82+(i/6)*40;
            icon((o->unit->type==dat::UT_Building?kBuildingIconSlpBase:kUnitIconSlpBase)+set-1,o->unit->iconId,x,y,34);
            rect(x,y+35,34*std::clamp(o->hitPoints/std::max(1.f,o->maxHitPoints),0.f,1.f),2,20,210,40);
        }
    }
    if(subject->underConstruction) text(std::to_string(int(100*(1-subject->constructionRemaining/std::max(1.f,subject->constructionTotal))))+"%",300,101);
    if(selected.size()==1) {
        const auto members=classicGarrisonMembers();
        const ClassicGarrisonLayout garrison(members.size(),!subject->productionQueue.empty());
        // A queue or transformation takes the space below the first stat.
        const bool busy=subject->player==localPlayer_ &&
            (!subject->productionQueue.empty() || subject->cannonTransformWork>=0.f);
        int row=0;
        auto stats=selectionStats(subject);
        if(subject->unit->type==dat::UT_Building) {
            // The classic building panel starts with capacity and omits the
            // mobile unit armor row. Preserve the order of the other stats.
            const auto capacity=std::find_if(stats.begin(),stats.end(),[](const StatRow &s){return s.icon==4;});
            if(capacity!=stats.end()) std::rotate(stats.begin(),capacity,capacity+1);
            stats.erase(std::remove_if(stats.begin(),stats.end(),[](const StatRow &s){return s.icon==8;}),stats.end());
        }
        for(const auto &stat:stats) {
            if(subject->player!=localPlayer_ && (stat.help==43029 || stat.help==43030 ||
                (stat.help>=43201 && stat.help<=43204))) continue;
            const int column=row/3;
            const float x=185+column*89,y=107+(row%3)*18;
            icon(50731,stat.icon,x,y,14);
            panelValue(stat.text,x+20,y);
            // The one-line help strings precede their detailed entries by 1000.
            const float valueWidth=hudWidth(stat.text,HudFont::Value)/(layout.scale*unit);
            statHelp(x,y,20+valueWidth,14,stat.help-1000);
            if(++row==(busy?1:members.empty() && subject->player==localPlayer_?6:3)) break;
        }
        // The portrait grid replaces the owner block while a building is occupied.
        if(members.empty() && subject->player>0 && selectedCiv>0) {
            const float scale=layout.scale*unit;
            const auto ownerLine=[&](std::string value,float y,int red=255,int green=255,int blue=255) {
                if(value.empty()) return;
                elide(value,[&](const std::string &s){return hudWidth(s,HudFont::Heading)<=132*scale;});
                hudText(value,layout.x(originX+300)*unit,layout.y(originY+y)*unit,HudFont::Heading,red,green,blue);
            };
            const auto &civName=assets_.localizedString(10230+selectedCiv);
            ownerLine(civName.empty()?factionName(selectedCiv):civName,62);
            auto name=playerDisplayName(subject->player);
            if(name.empty()) name=players_[size_t(subject->player)-1].human?
                commandText(assets_,9646,"Player"):commandText(assets_,9683,"Computer");
            ownerLine(name,77);
            if(subject->player!=localPlayer_) {
                const auto stance=localStanceToward(subject->player);
                if(stance==3) ownerLine(commandText(assets_,9855,"Enemy"),122,255,40,20);
                else if(stance==0) ownerLine(commandText(assets_,9853,"Ally"),122,60,255,60);
                else ownerLine(commandText(assets_,9854,"Neutral"),122);
            }
        }
        originX=layout.panelX;
        originY=layout.panelY;
        if(!members.empty()) {
            for(size_t i=garrison.first;i<garrison.first+garrison.count;++i) {
                const auto *o=members[i];
                const auto p=garrison.position(i); const float x=p[0],y=p[1];
                const int memberIcons=std::max(1,int(assets_.dat().civs[size_t(civilizationForPlayer(o->player))].iconSet));
                const int pressed=classicGarrisonPressed_==o->spawnId?1:0;
                // Original btngame frame is54px; two cropped draws preserve its40px button corners.
                croppedIcon(50751,36+pressed,x-14,y-14,x,y,40,40);
                croppedIcon(50751,36+pressed,x,y,x,y,38,38);
                croppedIcon(kUnitIconSlpBase+memberIcons-1,o->unit->iconId,x+1+pressed,y+1+pressed,x+2+pressed,y+2+pressed,36-pressed,36-pressed);
                rect(x+2,y+36,36,2,75,10,10);
                rect(x+2,y+36,36*std::clamp(o->hitPoints/std::max(1.f,o->maxHitPoints),0.f,1.f),2,20,210,40);
                if(o->maxShieldPoints>0) {
                    rect(x+2,y+38,36,2,75,45,0);
                    rect(x+2,y+38,36*std::clamp(o->shieldPoints/o->maxShieldPoints,0.f,1.f),2,240,185,40);
                }
            }
        }
    }
    if(selected.size()==1 && subject->player==localPlayer_ && subject->cannonTransformWork>=0.f) {
        // Original 5dbf36 puts the active packing/deployment icon in the selected object's work panel.
        rect(185,123,43,39,5,12,20);
        icon(50721,subject->unit->cls==34?13:12,187,124,34);
        const float fraction=subject->cannonTransformWork/std::max(1,int(subject->unit->trainTime));
        rect(185,163,43*std::clamp(fraction,0.f,1.f),3,50,190,240);
    }
    if(selected.size()==1 && subject->player==localPlayer_) for(size_t i=0;i<std::min(size_t(5),subject->productionQueue.size());++i) {
        const auto &item=subject->productionQueue[i];
        rect(185+i*48,123,43,39,5,12,20);
        if(item.unit) icon(kUnitIconSlpBase+selectedIcons-1,item.unit->iconId,187+i*48,124,34);
        else if(item.technologyId>=0) icon(kTechnologyIconSlpBase+selectedIcons-1,assets_.dat().techs[size_t(item.technologyId)].iconId,187+i*48,124,34);
        if(i==0) rect(185,163,43*std::clamp(1-subject->productionRemaining/std::max(.1f,item.duration),0.f,1.f),3,50,190,240);
    }
    originX=originY=0;
    if(!hudPointerVisible_ || tribute_.open || cheatMenuOpen_) return;
    const int hover=layout.slot(cursorX_,cursorY_);
    if(hover>=0 && buttons[size_t(hover)].kind!=HudButton::Empty) hoverLabel=buttons[size_t(hover)].label;
    if(selected.size()==1) {
        const auto members=classicGarrisonMembers();
        const ClassicGarrisonLayout garrison(members.size(),!subject->productionQueue.empty());
        const float x=cursorX_/layout.scale-layout.panelX,y=(cursorY_-layout.top)/layout.scale-layout.panelY;
        const int index=garrison.hit(x,y);
        if(subject->cannonTransformWork>=0.f && x>=185 && x<228 && y>=123 && y<162)
            hoverLabel=buildingCommandHelp(*subject,BuildingCommand::CancelTransform);
        if(index>=0) {
                const auto *member=members[index];
                hoverLabel=objectDisplayName(*member)+"  "+std::to_string(int(member->hitPoints))+"/"+std::to_string(int(member->maxHitPoints));
                if(member->maxShieldPoints>0) hoverLabel+="  "+commandText(assets_,7385,"Shield")+": "+std::to_string(int(member->shieldPoints))+"/"+std::to_string(int(member->maxShieldPoints));
                hoverLabel+="  — "+commandText(assets_,19278,"Click to eject");
        }
    }
    if(popupHelp_ && hover>=0 && buttons[size_t(hover)].kind!=HudButton::Empty) {
        const auto &button=buttons[size_t(hover)];
        int label=0;
        if(button.kind==HudButton::Tab && classicHudRoot_ && button.tab==ActionMenuTab::Economy)
            label=19214;
        if(button.helpId) {
            detail=originalHelpText(button.helpId,nullptr,nullptr);
        } else if(button.kind==HudButton::Action && button.tab==ActionMenuTab::Commands) {
            if(subject->unit->type==dat::UT_Building) {
                const auto commands=buildingCommands(*subject);
                if(button.option<commands.size())detail=buildingCommandHelp(*subject,commands[button.option]);
            } else {
                const auto commands=unitCommands(*subject);
                if(button.option<commands.size()) {
                    const auto command=commands[button.option];
                    if(command==UnitCommand::Heal)label=4124;
                    detail=unitCommandHelp(command);
                }
            }
        } else if(button.kind==HudButton::Action && button.tab==ActionMenuTab::Research) {
            const auto options=researchOptions(*subject);
            if(button.option<options.size()) {
                const auto &tech=assets_.dat().techs[size_t(options[button.option])];
                detail=originalHelpText(tech.languageDllDescription+20000,nullptr,&tech);
            }
        } else if(button.kind==HudButton::Action && (button.tab==ActionMenuTab::Units ||
                  button.tab==ActionMenuTab::Economy || button.tab==ActionMenuTab::Military ||
                  button.tab==ActionMenuTab::Defense)) {
            const auto options=button.tab==ActionMenuTab::Units ? productionOptions(*subject) :
                buildingOptions(*subject,button.tab);
            if(button.option<options.size()) {
                const auto *option=options[button.option];
                detail=originalHelpText(option->languageDllCreation+20000,option,nullptr);
            }
        }
        if(hudShortcutLabel_) {
            const auto shortcut=hudShortcutLabel_(label,button.shortcut);
            if(!shortcut.empty())detail+=(detail.empty()?"":"\n")+shortcut;
        }
    }
    showHelp(hoverLabel,detail);
}

std::vector<Game::ScoreRow> Game::matchScores() const {
    std::array<ClassicScore,9> scores{};
    // Count personal exploration only. The initially revealed map
    // and the local spectator overlay must not give free points.
    std::array<int,9> explored{};
    for(uint16_t bits:observedTiles_) {
        for(int id=1;bits && id<=8;++id,bits>>=1)
            explored[id]+=bits&1;
    }
    // Native resource 98 currently records startup costs only.
    // Recompute current assets, including paid recruit orders.
    for(const auto &o:objects_) {
        if(!o.active || !o.unit || o.player<1 || o.player>8 || o.hitPoints<=0 ||
           (o.unit->type!=dat::UT_Creatable && o.unit->type!=dat::UT_Building))continue;
        auto &score=scores[o.player];
        // An annex can repeat its parent's entire cost (Fortress gun 1206).
        if(o.annexParentId)continue;
        if(o.unit->id!=82 && o.unit->stackUnitId!=82 && o.unit->id!=276)
            score.assets+=classicPaidCost(unitCosts(o));
        for(const auto &item:o.productionQueue)
            if(item.unit)score.assets+=classicPaidCost(unitCosts(o.player,*item.unit));
    }
    std::vector<ScoreRow> result;
    for(int id=1; id<=8 && size_t(id)<=players_.size() && uint32_t(id)<=worldPlayerCount_; ++id) {
        if(!players_[id-1].active)continue;
        auto &score=scores[id];
        for(int i=0;i<4;++i)score.stock[i]=int(resource(id,i));
        if(!observedTiles_.empty())score.exploredPercent=int(100ULL*explored[id]/observedTiles_.size());
        score.research=int(resource(id,99));
        score.defeated=int(resource(id,170));
        score.other=int(resource(id,184));
        score.tributePaid=int(resource(id,175));
        score.tributeReceived=int(resource(id,171));
        auto name=playerDisplayName(id);
        if(name.empty())name=players_[id-1].human?commandText(assets_,9646,"Player"):commandText(assets_,9683,"Computer");
        result.push_back({id,name,assets_.palette()[uint8_t(playerColorBase(id)+5)],score,resignedPlayers_[id]});
    }
    return result;
}
