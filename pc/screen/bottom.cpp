// The bottom screen's parts the one-screen view still needs (bottom.h).
//
// Copyright (C) 2026 the Replumbed authors. GPL-3.0-or-later.
#include "bottom.h"

#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstdio>

#include "PC/Values.hpp"
#include "game_host.h"

namespace nsmb
{
namespace
{
const uint32_t kKeyB = 1u << 1, kKeySelect = 1u << 2, kKeyItem = 1u << 12;     // (the item's: controls.h)
// The stored item's circle on the bottom screen in a level (x 184-247, y 120-183): a touch in it
// uses the item. Touched for this many game frames, then let go.
const uint32_t kItemX = 216, kItemY = 152;
const int kTapFrames = 4;

std::atomic<bool> panelOpen{false}, onMap{false}, hudLate{false};
std::atomic<int> storedItem{0};
uint32_t prevKeys = 0;
uint32_t heldBack = 0;   // keys that closed or opened the panel: kept from the game until let go
int tap = 0;

// ---- the overview's worlds
const uint32_t kKeyA = 1u, kKeyRight = 1u << 4, kKeyLeft = 1u << 5, kKeyUp = 1u << 6, kKeyDown = 1u << 7;
const int kWorlds = 8;
const uint32_t kCurrentWorld = 0x20, kWorldFlags = 0x60, kUnlocked = 0x40;      // MainSave
const int kGiveUp = 300;                // frames for the player to come to a stand after a world was chosen
int cursor = 0, wanted = -1, waited = 0;        // wanted: chosen here, and the game hasn't been told yet
bool chosen = false, arriving = false;          // the game has one that was chosen since the panel came; one from before
std::atomic<uint32_t> cursorBox{0};

uint32_t CurrentWorld() { return game::At<uint32_t>(game::Symbol("_ZN4Save8mainSaveE") + kCurrentWorld); }

// Where the game takes a touch for this world; false: it isn't open (or the screen isn't there yet).
bool WorldBox(int world, MapBox& box)
{
    const uint32_t file = game::Var<uint32_t>("_ZN2UI4bnblE");
    if (!file || game::At<uint16_t>(file + 6) < kWorlds) return false;
    if (!(game::At<uint16_t>(game::Symbol("_ZN4Save8mainSaveE") + kWorldFlags + 2 * world) & kUnlocked)) return false;
    const auto edge = [](uint16_t v, int size) {        // (12 bits, then what of the box is there: its beginning, middle or end)
        return (int16_t)(v << 4) / 16 - (v >> 12 & 3) * size / 2;
    };
    const uint32_t b = file + 8 + 6 * world;
    box.w = game::At<uint8_t>(b + 4);
    box.h = game::At<uint8_t>(b + 5);
    box.x = edge(game::At<uint16_t>(b), box.w);
    box.y = edge(game::At<uint16_t>(b + 2), box.h);
    return true;
}

// The open world next to this one in a direction, or the same.
int WorldTowards(int from, int dx, int dy)
{
    MapBox a, b;
    if (!WorldBox(from, a)) return from;
    int best = from;
    float least = 1e9f;
    for (int i = 0; i < kWorlds; i++)
    {
        if (i == from || !WorldBox(i, b)) continue;
        const float x = b.x + b.w / 2.0f - (a.x + a.w / 2.0f), y = b.y + b.h / 2.0f - (a.y + a.h / 2.0f);
        const float along = x * dx + y * dy, across = std::fabs(x * dy) + std::fabs(y * dx);
        if (along < 4.0f || along + 2 * across >= least) continue;
        least = along + 2 * across;
        best = i;
    }
    return best;
}

// One frame of the open panel. False: the player goes to another world, or stays after all, and the panel can go.
bool ChooseWorld(uint32_t pressed, uint32_t& touch)
{
    const int next = game::Var<int8_t>("_ZN8WorldMap9nextWorldE");
    if (arriving && next < 0) arriving = false;
    if (next >= 0 && !arriving)
    {
        if (!chosen) fprintf(stderr, "state: world %d chosen on the overview (from world %u)\n", next + 1, CurrentWorld() + 1);
        chosen = true;
        wanted = -1;
        cursor = next;
    }
    if (chosen) return next >= 0 && game::Var<uint32_t>("_ZN8WorldMap5worldE") == CurrentWorld();
    if (wanted >= 0)
    {
        MapBox box;
        if (++waited > kGiveUp || !WorldBox(wanted, box)) wanted = -1;
        else if (game::Var<uint32_t>("_ZN8WorldMap10playerIdleE") && waited % (2 * kTapFrames) < kTapFrames)
            touch = 0x80000000u | (uint32_t)(box.x + box.w / 2) << 8 | (uint32_t)(box.y + box.h / 2);
        return true;
    }
    const int to = pressed & kKeyRight ? WorldTowards(cursor, 1, 0) : pressed & kKeyLeft ? WorldTowards(cursor, -1, 0)
                 : pressed & kKeyUp ? WorldTowards(cursor, 0, -1) : pressed & kKeyDown ? WorldTowards(cursor, 0, 1) : cursor;
    if (to != cursor) game::SetValue(PC_CURSOR_MOVED, 1);
    cursor = to;
    if (pressed & kKeyA) wanted = cursor, waited = 0;
    return true;
}
}

uint32_t BottomKeys(const GameState& last, uint32_t keys, uint32_t& touch)
{
    const uint32_t pressed = keys & ~prevKeys;
    prevKeys = keys;
    const Scene scene = (Scene)last.scene;
    const bool map = scene == Scene::Worldmap && !last.bottomMenu;
    game::SetValue(PC_CURSOR_MOVED, 0);
    if (map)
    {
        if (panelOpen && (pressed & (kKeySelect | kKeyB)))
        {
            panelOpen = false;
            heldBack = keys;
            fprintf(stderr, "state: the world's overview closed (%s)\n", pressed & kKeySelect ? "Select" : "B");
        }
        else if (!panelOpen && (pressed & kKeySelect))
        {
            panelOpen = true;
            heldBack = keys;
            cursor = (int)std::min(CurrentWorld(), kWorlds - 1u);
            wanted = -1;
            chosen = false;
            arriving = game::Var<int8_t>("_ZN8WorldMap9nextWorldE") >= 0;
            fprintf(stderr, "state: the world's overview (the bottom screen) opened (Select)\n");
        }
        else if (panelOpen && !ChooseWorld(pressed, touch))
        {
            panelOpen = false;
            heldBack = keys;
            fprintf(stderr, "state: the world's overview closed (a world was chosen)\n");
        }
        if (panelOpen) keys = 0;    // (the open panel takes the buttons; the mouse touches it)
        else touch = 0;              // (the bottom screen is out of sight)
        keys &= ~kKeySelect;
    }
    else if (panelOpen)
    {
        panelOpen = false;
        fprintf(stderr, "state: the world's overview closed (the map left)\n");
    }
    if (scene == Scene::Stage && !last.bottomMenu)
    {
        // The stored item's button: a touch on its circle, as the DS has it.
        if ((pressed & kKeyItem) && !last.paused && tap == 0)
        {
            tap = kTapFrames;
            fprintf(stderr, "input: the stored item touched for the game (item %d)\n", storedItem.load());
        }
        keys &= ~kKeySelect;
    }
    else tap = 0;
    if (tap > 0)
    {
        touch = 0x80000000u | (kItemX << 8) | kItemY;
        tap--;
    }
    heldBack &= keys;
    return keys & ~heldBack & 0xFFF;
}

void BottomAfterFrame(const GameState& s)
{
    const Scene scene = (Scene)s.scene;
    onMap = scene == Scene::Worldmap && !s.bottomMenu;
    hudLate = s.hudLate;
    MapBox box;
    cursorBox = onMap && panelOpen && WorldBox(cursor, box) ? (uint32_t)(box.x & 0xFF) << 24 | (uint32_t)(box.y & 0xFF) << 16 | (uint32_t)box.w << 8 | (uint32_t)box.h : 0u;
    storedItem = scene == Scene::Stage ? (&game::Var<uint8_t>("_ZN4Game22playerInventoryPowerupE"))[game::Var<uint32_t>("_ZN4Game13localPlayerIDE") & 1] : 0;
}

bool MapPanelOpen() { return panelOpen; }
bool MapCursor(MapBox& box)
{
    const uint32_t v = cursorBox;
    box = {(int)(v >> 24), (int)(v >> 16 & 0xFF), (int)(v >> 8 & 0xFF), (int)(v & 0xFF)};
    return v != 0;
}
bool OnMap() { return onMap; }
bool HudLate() { return hudLate; }
int StoredItem() { return storedItem; }
}
