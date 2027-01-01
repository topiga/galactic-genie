// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <array>
#include <cstddef>

namespace desktop {

// Profile codes are independent of SDL. Keep indices stable when adding actions.
struct Hotkeys {
    enum Slot { Build, Heal, Chat, Diplomacy, Technology, Military, Worker, Center,
                Down, Left, Right, Up, AttackGround, Convert, Deploy, Garrison, Repair,
                Rally, Stop, Pack, Unload, DefensePage, DeleteUnit, MilitaryPage,
                ReturnToWork, TrainMedic, TrainProbot, Alarm, TrainWorker,
                PlaceNursery,PlaceCarbon,PlaceCenter,PlaceFarm,
                PlaceFood,PlaceMonument,PlaceNova,PlaceOre,
                PlacePower,PlacePrefab,PlaceResearch,PlaceSpaceport,
                PlaceWarCenter,PlaceAirbase,PlaceFortress,PlaceHeavy,
                PlaceTemple,PlaceMech,PlaceShipyard,PlaceTroops,
                PlaceAntiAir,PlaceGate,PlaceLightWall,PlaceSentry,
                PlaceShield,PlaceTurret,PlaceWall,
                TrainAirDestroyer,TrainCruiser,TrainDestroyer,TrainFrigate,
                TrainTransport,TrainTrawler,TrainAirTransport,TrainAWing,
                TrainBomber,TrainFighter,TrainAirTrooper,TrainGrenadier,
                TrainMounted,TrainTrooper,TrainAssaultMech,TrainMechDestroyer,
                TrainScout,TrainStrikeMech,TrainAntiAir,TrainArtillery,
                TrainPummel, PlaceAqua, MoreBuildings, Statistics, Flare, GameClock,
                FindAirbase, FindNursery, FindCarbon, FindCenter, FindFood, FindFortress, FindHeavy,
                FindTemple, FindMech, FindPower, FindNova, FindOre, FindResearch, FindShipyard,
                FindSpaceport, FindTroops, FindWar, CenterAlternate, WorkerAlternate,
                MapCombat, MapEconomic, MapNormal, PlayerColors, MapTerrain,
                PauseGame, SlowDown, SpeedUp, Objectives, SaveGame, SendChat, ReviewOlder, ReviewNewer, Notification, NotificationAlternate, FindTurret, JumpGather, PreviousView,
                MilitaryAlternate, FindResource, ResourceAlternate,
                TrainPadawan, TrainMaster, TrainFreighter,
                BoxFormation,LineFormation,StaggeredFormation,FlankFormation,Patrol,Guard,Follow,Aggressive,Defensive,StandGround,Passive,
                TrainCannon,TrainUnique,TrainBountyHunter,TrainAirCruiser,
                QueueFarm,TrainPowerDroid,TrainNexu,TrainReek,TrainAcklay, SaveChapter, Count };
    static constexpr int function=256, arrow=300, keypadMinus=310, keypadPlus=311, pageUp=312, pageDown=313, home=314, ctrl=512, alt=1024, shift=2048;
    static constexpr int extra1=4096, extra2=4097, middle=4098;
    static constexpr std::array<int,Count> defaults{
        'b','y',alt+'t',alt+'d',function+2,',','.',' ',arrow,arrow+1,arrow+2,arrow+3,
        't','c','u','g','r','i','s','p','l','n',127,'v',
        'w','s','d','b','a',
        'r','s','v','e','w','t','f','d','a','q','c','z','x','x','v','z','s','a','w','q','e','d','a','q','z','w','s',
        'd','f','s','a','w','q','d','v','s','a','s','f','d','a','f','d','a','s','d','s','a','g','b',function+4,alt+'f',function+11,
        ctrl+'a',ctrl+'b',ctrl+'c','h',ctrl+'f',ctrl+'d',ctrl+'h',
        ctrl+'j',ctrl+'m',ctrl+'p',ctrl+'n',ctrl+'o',ctrl+'r',ctrl+'y',ctrl+'s',ctrl+'t',ctrl+'w',
        extra1,extra2,alt+'c',alt+'r',alt+'n',alt+'g',alt+'m',function+3,keypadMinus,keypadPlus,
        alt+'o',function+12,'\r',pageUp,pageDown,home,middle,ctrl+'v','j','\b',0,':',0,'a','s','a',
        'w','q','e','f','z','x','k','a','d','m','o',
        's','a','d','f','f','a','a','s','d',function+9
    };
    std::array<int,Count> keys=defaults;

    bool resourceShortcut(int code) const {
        return code>0 && (keys[FindResource]==code || keys[ResourceAlternate]==code);
    }
    static constexpr int countForVersion(int version) {
        return version==11 ? AttackGround : version==12 ? DefensePage : version==13 ? PlaceNursery :
               version==14 ? TrainAirDestroyer : version==15 ? PlaceAqua : version==16 ? Statistics : version==17 ? GameClock :
               version==18 ? FindAirbase : version==19 ? FindTemple : version==20 ? MapCombat :
               version==21 ? PauseGame : version==22 ? Objectives : version==23 ? SendChat : version==24 ? ReviewOlder : version==25 ? Notification : version==26 ? FindTurret : version==27 ? PreviousView : version==28 ? MilitaryAlternate :
               version==29 ? TrainPadawan : version==30 ? BoxFormation : version==31 ? TrainCannon : version==32 ? SaveChapter : Count;
    }
    // Later production groups are appended to preserve existing profile indices.
    static constexpr bool contextual(int slot) {
        return (slot>=ReturnToWork && slot<Statistics) || (slot>=TrainPadawan && slot<SaveChapter);
    }
    static constexpr int contextSlot(int index) {
        return index<Statistics-ReturnToWork ? ReturnToWork+index : TrainPadawan+index-(Statistics-ReturnToWork);
    }
    static constexpr bool unitOnly(int slot) {
        return slot==Build || slot==Heal || (slot>=AttackGround && slot<ReturnToWork && slot!=Rally);
    }
    static constexpr bool scroll(int slot) { return slot>=Down && slot<=Up; }
    static bool allowed(int slot,int code) {
        if(slot>=BoxFormation && slot<TrainCannon && code=='m')return true;
        if(slot>=PlaceNursery && contextual(slot) && (code=='q' || code=='e'))return true;
        if(code==':')return slot==FindResource || slot==ResourceAlternate;
        if(code==home || code==middle)return slot==Notification || slot==NotificationAlternate;
        if(code==extra1 || code==extra2)return slot==CenterAlternate || slot==WorkerAlternate ||
            slot==MilitaryAlternate || slot==ResourceAlternate;
        if(code==ctrl+'m' || code==alt+'m')return !scroll(slot);
        if(code==keypadMinus || code==keypadPlus || code==function+3)return !scroll(slot);
        if(code=='\b')return slot==PreviousView;
        if(code=='\r')return slot==SendChat;
        if(code==pageUp || code==pageDown)return slot==ReviewOlder || slot==ReviewNewer;
        if(code==127)return slot==DeleteUnit; // SDL Delete
        if(code==0)return true; // explicitly cleared
        if(code<0 || code>=2*shift)return false;
        const int base=code%ctrl;
        if(base>=arrow && base<arrow+4)return scroll(slot) && code==base;
        if(scroll(slot) && base!=code)return false;
        if(base>function && base<=function+12)
            return base!=function+3 && base!=function+8 && base!=function+10;
        return (base>='a' && base<='z' && base!='m' && base!='q' && base!='e') ||
               base==' ' || base=='.' || base==',';
    }
    // Each unit grid, construction page or producer has its own bindings.
    // Selection, panels, scrolling and rally remain shared across grids.
    static constexpr int page(int slot) {
        if(slot==SaveChapter)return 0;
        if(slot==PlaceAqua || slot==MoreBuildings)return 3;
        if(slot>=TrainNexu)return 16;
        if(slot==TrainPowerDroid)return 15;
        if(slot==QueueFarm)return 14;
        if(slot>=TrainCannon)return 13;
        if(unitOnly(slot) || slot>=BoxFormation)return 1;
        if(slot==TrainPadawan || slot==TrainMaster)return 11;
        if(slot==TrainFreighter)return 12;
        if(slot<ReturnToWork || slot>=Statistics)return 0;
        if(slot<PlaceNursery)return 2;
        if(slot<PlaceAirbase)return 3;
        if(slot<PlaceAntiAir)return 4;
        if(slot<TrainAirDestroyer)return 5;
        if(slot<TrainAirTransport)return 6;
        if(slot<TrainAirTrooper)return 7;
        if(slot<TrainAssaultMech)return 8;
        if(slot<TrainAntiAir)return 9;
        return 10;
    }
    static bool conflicts(int a,int x,int b,int y) {
        // Trawlers show their construction button next to mobile commands.
        if((a==PlaceAqua && (b==Stop || b==DeleteUnit || b==Repair)) ||
           (b==PlaceAqua && (a==Stop || a==DeleteUnit || a==Repair)))return x && x==y;
        if(page(a) && page(b) && page(a)!=page(b))return false;
        // Continuous scrolling polls the base key even while modifiers are held.
        return x && y && (x==y || ((scroll(a) || scroll(b)) && x%ctrl==y%ctrl));
    }
    // Earlier profiles could bind any of the new defaults to an older command.
    // Keep the user's choice and leave the new command unbound in that case.
    void migrateOldBindings(int oldCount) {
        for(int i=oldCount;i<Count;++i)
            for(int j=0;j<oldCount;++j)
                if(conflicts(i,keys[i],j,keys[j]))keys[i]=0;
    }
    int profileVersion() const {
        for(int i=Count-1;i>=0;--i)if(keys[i]!=defaults[i])
            return i>=SaveChapter?33:i>=TrainCannon?32:i>=BoxFormation?31:i>=TrainPadawan?30:i>=MilitaryAlternate?29:i>=PreviousView?28:i>=FindTurret?27:i>=Notification?26:i>=ReviewOlder?25:i>=SendChat?24:i>=Objectives?23:i>=PauseGame?22:i>=MapCombat?21:i>=FindTemple?20:i>=FindAirbase?19:i>=GameClock?18:i>=Statistics?17:i>=PlaceAqua?16:i>=TrainAirDestroyer?15:i>=PlaceNursery?14:i>=DefensePage?13:i>=AttackGround?12:11;
        return 0;
    }
    bool valid() const {
        for(int i=0;i<Count;++i) {
            if(!allowed(i,keys[i]))return false;
            for(int j=0;j<i;++j)if(conflicts(i,keys[i],j,keys[j]))return false;
        }
        return true;
    }
    bool assign(int slot,int code) {
        if(slot<0 || slot>=Count || !allowed(slot,code))return false;
        for(int i=0;i<Count;++i)if(conflicts(slot,code,i,keys[i]))keys[i]=0;
        keys[slot]=code;
        return true;
    }
};

} // namespace desktop
