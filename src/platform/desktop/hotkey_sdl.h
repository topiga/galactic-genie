// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "hotkeys.h"
#include <SDL.h>

namespace desktop {
inline constexpr SDL_Keycode directions[]={SDLK_DOWN,SDLK_LEFT,SDLK_RIGHT,SDLK_UP};

// Profiles store period and colon. The two keys just after comma produce
// ; and : on French PC keyboards, but . and / on US keyboards.
inline SDL_Keycode layoutSymbol(SDL_Keycode symbol) {
    if(symbol==SDLK_PERIOD && SDL_GetKeyFromScancode(SDL_SCANCODE_PERIOD)==SDLK_SEMICOLON)
        return SDLK_SEMICOLON;
    if(symbol==SDLK_COLON && SDL_GetKeyFromScancode(SDL_SCANCODE_SLASH)==SDLK_SLASH)
        return SDLK_SLASH;
    return symbol;
}

inline int hotkeyCode(SDL_Keysym key) {
    if(key.mod & (KMOD_GUI|KMOD_MODE))return -1;
    int base=key.sym;
    if(key.scancode==SDL_SCANCODE_PERIOD && base==SDLK_SEMICOLON)base=SDLK_PERIOD;
    if(key.scancode==SDL_SCANCODE_SLASH && base==SDLK_SLASH)base=SDLK_COLON;
    if(base>=SDLK_F1 && base<=SDLK_F12)base=Hotkeys::function+1+base-SDLK_F1;
    else if(base==SDLK_KP_ENTER)base=SDLK_RETURN;
    else if(base==SDLK_KP_MINUS)base=Hotkeys::keypadMinus;
    else if(base==SDLK_KP_PLUS)base=Hotkeys::keypadPlus;
    else if(base==SDLK_HOME)base=Hotkeys::home;
    else if(base==SDLK_PAGEUP)base=Hotkeys::pageUp;
    else if(base==SDLK_PAGEDOWN)base=Hotkeys::pageDown;
    else if(base>=128) {
        base=-1;
        for(int i=0;i<4;++i)if(key.sym==directions[i])base=Hotkeys::arrow+i;
    }
    if(base<=0)return -1;
    return base | ((key.mod & KMOD_CTRL)?Hotkeys::ctrl:0) |
           ((key.mod & KMOD_ALT)?Hotkeys::alt:0) | ((key.mod & KMOD_SHIFT)?Hotkeys::shift:0);
}
inline int extraButtonCode(Uint8 button) {
    if(button==SDL_BUTTON_MIDDLE)return Hotkeys::middle;
    return button==SDL_BUTTON_X1?Hotkeys::extra1:button==SDL_BUTTON_X2?Hotkeys::extra2:-1;
}
inline SDL_Keysym hotkeySymbol(int code) {
    if(code>=Hotkeys::extra1)return {};
    SDL_Keysym key{};
    const int base=code%Hotkeys::ctrl;
    if(base>=Hotkeys::arrow && base<Hotkeys::arrow+4)key.sym=directions[base-Hotkeys::arrow];
    else if(base==Hotkeys::keypadMinus)key.sym=SDLK_KP_MINUS;
    else if(base==Hotkeys::keypadPlus)key.sym=SDLK_KP_PLUS;
    else if(base==Hotkeys::home)key.sym=SDLK_HOME;
    else if(base==Hotkeys::pageUp)key.sym=SDLK_PAGEUP;
    else if(base==Hotkeys::pageDown)key.sym=SDLK_PAGEDOWN;
    else if(base>Hotkeys::function)key.sym=SDLK_F1+base-Hotkeys::function-1;
    else key.sym=base;
    key.mod=((code & Hotkeys::ctrl)?KMOD_CTRL:0) | ((code & Hotkeys::alt)?KMOD_ALT:0) |
            ((code & Hotkeys::shift)?KMOD_SHIFT:0);
    return key;
}

// Translate before collecting frame actions. Journals contain the resolved
// action, so replay never consults the current player's keyboard settings.
inline SDL_Keysym matchKey(const Hotkeys &map,SDL_Keysym pressed) {
    const int code=hotkeyCode(pressed);
    if(code<0)return pressed;
    for(int i=0;i<Hotkeys::Count;++i) {
        if(Hotkeys::contextual(i))continue;
        if(map.keys[i]!=code)continue;
        // The original consumes Save Chapter without saving anything when
        // recording is off. A match journal is not a recorded game.
        if(i==Hotkeys::SaveChapter)return {};
        const int action=i==Hotkeys::NotificationAlternate?Hotkeys::Notification:
                         i==Hotkeys::CenterAlternate?Hotkeys::FindCenter:
                         i==Hotkeys::MilitaryAlternate?Hotkeys::Military:
                         i==Hotkeys::WorkerAlternate?Hotkeys::Worker:i;
        return hotkeySymbol(Hotkeys::defaults[action]);
    }
    // Suppress a cleared or reassigned panel shortcut. A producer
    // using the old chord still receives the raw event separately.
    for(int i=Hotkeys::Statistics;i<Hotkeys::TrainPadawan;++i)
        if(code==Hotkeys::defaults[i])return {};
    for(int i=0;i<Hotkeys::ReturnToWork;++i) {
        const int original=Hotkeys::defaults[i];
        if(code==original)return {};
        if(original<Hotkeys::ctrl && code%Hotkeys::ctrl==original && map.keys[i]!=original)
            return {};
    }
    return pressed;
}
inline bool scrollHeld(const Hotkeys &map,int slot,const Uint8 *keys) {
    const auto scan=SDL_GetScancodeFromKey(layoutSymbol(hotkeySymbol(map.keys[slot]).sym));
    return scan!=SDL_SCANCODE_UNKNOWN && keys[scan];
}
} // namespace desktop
