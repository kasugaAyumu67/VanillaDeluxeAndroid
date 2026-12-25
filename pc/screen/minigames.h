// The minigames on the one screen: they need both of the DS's screens, which are shown as one tall picture, and its touch screen.
// The mouse touches its lower half, and so does a controller: a stick or the d-pad moves a pointer there, the button that accepts
// touches. For the minigame that wants to be blown at: any of the buttons the DS has besides (X, Y, L, R), or the mouse's right one.
//
// Copyright (C) 2026 the Replumbed authors. GPL-3.0-or-later.
#pragma once
#include <cstdint>

#include "overlay.h"

namespace nsmb
{
class MinigamePointer
{
public:
    // Once for each picture shown. keys: what the player holds (the DS's bits), of which what the pointer takes is cleared; x, y:
    // the sticks, -1 to 1. on: the minigames are on the screen; back: a menu whose arrow the button that goes back touches.
    void Update(bool on, bool back, double now, uint32_t& keys, float x, float y);
    void Hide() { shownUntil = 0; }         // the mouse is in use
    bool Touches() const { return down || goesBack; }
    int X() const { return goesBack ? 236 : (int)px; }      // on the lower screen
    int Y() const { return goesBack ? 171 : (int)py; }
    bool Blows() const { return blows; }
    // Into the lower screen's place in the window.
    void Draw(render::Overlay& overlay, const render::Rect& screen, double now) const;

private:
    float px = 128.0f, py = 96.0f;
    bool on = false, down = false, goesBack = false, blows = false;
    double last = 0, shownUntil = 0;
};
}
