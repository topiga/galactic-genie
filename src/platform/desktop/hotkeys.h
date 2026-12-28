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
                PlaceShield,PlaceTurret,PlaceWall, Count };
    static constexpr int function=256, arrow=300, ctrl=512, alt=1024, shift=2048;
    static constexpr std::array<int,Count> defaults{
        'b','y',alt+'t',alt+'d',function+2,',','.',' ',arrow,arrow+1,arrow+2,arrow+3,
        't','c','u','g','r','i','s','p','l','n',127,'v',
        'w','s','d','b','a',
        'r','s','v','e','w','t','f','d','a','q','c','z','x','x','v','z','s','a','w','q','e','d','a','q','z','w','s'
    };
    std::array<int,Count> keys=defaults;

    static constexpr int countForVersion(int version) {
        return version==11 ? AttackGround : version==12 ? DefensePage : version==13 ? PlaceNursery : Count;
    }
    static constexpr bool unitOnly(int slot) {
        return slot==Build || slot==Heal || (slot>=AttackGround && slot<ReturnToWork && slot!=Rally);
    }
    static constexpr bool scroll(int slot) { return slot>=Down && slot<=Up; }
    static bool allowed(int slot,int code) {
        if(slot>=PlaceNursery && (code=='q' || code=='e'))return true;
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
    // Continuous scrolling polls the base key even while modifiers are held.
    static constexpr int page(int slot) {
        return slot>=PlaceAntiAir?3:slot>=PlaceAirbase?2:slot>=PlaceNursery?1:0;
    }
    static bool conflicts(int a,int x,int b,int y) {
        // Each construction page replaces both the unit grid and the other
        // pages. Global commands and scrolling are active on every page.
        if(page(a)!=page(b) && (unitOnly(a) || a>=ReturnToWork) &&
                                (unitOnly(b) || b>=ReturnToWork))return false;
        // A center and a mobile unit never occupy the same command grid.
        // Rally, selection, scrolling and panel commands remain shared.
        if((a>=ReturnToWork && unitOnly(b)) || (b>=ReturnToWork && unitOnly(a)))return false;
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
            return i>=PlaceNursery?14:i>=DefensePage?13:i>=AttackGround?12:11;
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
