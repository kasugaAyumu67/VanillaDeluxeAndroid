// The bottom screen's parts the one-screen view still needs (idea from the NSMB DS Vanilla+ native
// port, which the user liked, 2026-12-05; written anew here):
//
// - On the world map, Select (a tap of Back on a controller) shows the bottom screen, the world's
//   overview, as a panel over the map; Select or B closes it. While it is open the game gets no
//   buttons: the directions move a cursor over the worlds that are open, and A goes to the one it is on, by a touch, as on the DS.
//   The mouse touches the panel.
// - In a level, the stored item's button (Select's unless the player chose another: frontend/controls.h) uses it: it touches the item's circle on the bottom screen for the
//   game (the DS uses it only by touch). What else is there is on the one screen too: hud.h.
//
// Copyright (C) 2026 the Replumbed authors. GPL-3.0-or-later.
#pragma once
#include <cstdint>

#include "state.h"

namespace nsmb
{
// Before each game frame (the game's thread): the player's keys (DS bits: A 0, B 1, Select 2, ...; 12: the stored item)
// for the game, with the touch (0x80000000 | x << 8 | y, or 0) it gets.
uint32_t BottomKeys(const GameState& last, uint32_t keys, uint32_t& touch);
// After each game frame (the game's thread).
void BottomAfterFrame(const GameState& s);

// For the window (the main thread):
bool MapPanelOpen();   // the overview is wanted on screen
// The box around the world that the overview's cursor is on, in the lower screen's pixels; false: there is none.
struct MapBox { int x = 0, y = 0, w = 0, h = 0; };
bool MapCursor(MapBox& box);
bool OnMap();          // the world map, its overview not taken over by a menu of its own
bool HudLate();        // the frame after the last BottomAfterFrame has only a part of a level's HUD: none of it is shown
int StoredItem();      // the stored item (0: none)
}
