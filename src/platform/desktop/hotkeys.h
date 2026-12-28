// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <array>
#include <cstddef>

namespace desktop {

// Profile codes are independent of SDL. Keep indices stable when adding actions.
struct Hotkeys {
    enum Slot { Build, Heal, Chat, Diplomacy, Technology, Military, Worker, Center,
                Down, Left, Right, Up, Count };
    static constexpr int function=256, arrow=300, ctrl=512, alt=1024, shift=2048;
    static constexpr std::array<int,Count> defaults{
        'b','y',alt+'t',alt+'d',function+2,',','.',' ',arrow,arrow+1,arrow+2,arrow+3
    };
    std::array<int,Count> keys=defaults;

    static bool allowed(int slot,int code) {
        if(code==0)return true; // explicitly cleared
        if(code<0 || code>=2*shift)return false;
        const int base=code%ctrl;
        if(base>=arrow && base<arrow+4)return slot>=Down && code==base;
        if(slot>=Down && base!=code)return false;
        if(base>function && base<=function+12)
            return base!=function+3 && base!=function+8 && base!=function+10;
        return (base>='a' && base<='z' && base!='m' && base!='q' && base!='e') ||
               base==' ' || base=='.' || base==',';
    }
    // Continuous scrolling polls the base key even while modifiers are held.
    static bool conflicts(int a,int x,int b,int y) {
        return x && y && (x==y || ((a>=Down || b>=Down) && x%ctrl==y%ctrl));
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
