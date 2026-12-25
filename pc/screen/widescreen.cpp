// Widescreen: the game's view made wider than the DS's 256 pixels.
//
// The game already supports a view of any size: its zoom sets how much of the stage the camera shows, and the camera, the
// scrolling, the level's tiles streamed into the BG maps and the checks for what is on screen follow it. Its PC code
// (decomp/include/PC/View.hpp and what uses it) makes the camera wider by the width set here. The game squeezes the wider view's 3D
// into the DS's 256 pixels (the GPU renderer stretches it back); its 2D layers are drawn 1:1.
//
// This file decides, after each frame, what the next one is drawn for: the whole screen in levels and on the world map, the
// DS's 256 pixels in the middle of it on the title screen, the DS's own picture elsewhere.
//
// Copyright (C) 2026 the Replumbed authors. GPL-3.0-or-later.
#include "widescreen.h"

#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstdint>
#include <cstdio>

#include "PC/Values.hpp"
#include "extra.h"
#include "game_host.h"
#include "state.h"

namespace nsmb
{
namespace
{
constexpr int32_t kAspect43 = 0x1555;         // 4/3, the game's own

bool enabled = false;
std::atomic<float> viewWidth{256.0f};
std::atomic<float> wantedWidth{256.0f}, heldWidth{0.0f};      // in a match the width stays what it was at its start
std::atomic<float> frameViewWidth{256.0f};
std::atomic<float> frameGameWidth{256.0f};
float frameShift = 0.0f;
uint32_t narrowLayers = 0;
uint32_t cameraFrames = 0;                    // the last value of PC_OUT_CAMERA_FRAMES
bool cameraRan = false;                       // a level's camera has its size
int32_t mapAspect = kAspect43;                // what the frame just drawn had

int32_t Fx(float value) { return (int32_t)std::lround(value * 4096.0f); }

// A picture for 256 pixels in the middle of a wide screen (the title's): shift is where it starts. Sprites are kept in what
// is left of it too, and the opening's people go on beyond what the 3D camera sees before they stop.
void SetTitleValues(float shift, float beyond, bool lowerWide)
{
    const int left = (int)std::ceil(shift);
    game::SetValue(PC_SPRITE_LEFT, (uint32_t)-left);
    game::SetValue(PC_SPRITE_LEFT_SUB, lowerWide ? (uint32_t)-left : 0);
    game::SetValue(PC_SPRITE_RIGHT_SUB, lowerWide ? 256 + left : 256);
    game::SetValue(PC_INTRO_BEYOND, (uint32_t)std::ceil(std::max(0.0f, beyond)));
}
}

void Enable(bool on)
{
    enabled = on;
    viewWidth = 256.0f;
    game::SetValue(PC_VIEW_WIDTH, 0x100000);
    game::SetValue(PC_MAP_ASPECT, kAspect43);
    game::SetValue(PC_SPRITE_RIGHT, 256);
    game::SetValue(PC_HUD_EXTRA, 0);
    game::SetValue(PC_TEXT_SHIFT, 0);
    game::SetValue(PC_TILE_COLUMNS, 28);
    SetTitleValues(0.0f, 0.0f, false);
}

void SetTileColumns(int columns) { game::SetValue(PC_TILE_COLUMNS, std::clamp(columns, 4, 28)); }

void SetViewWidth(float px)
{
    px = enabled ? std::clamp(px, 256.0f, kMaxViewWidth) : 256.0f;
    wantedWidth = px;
    if (heldWidth > 0.0f) px = heldWidth;
    if (std::fabs(px - viewWidth.load()) < 0.05f) return;
    viewWidth = px;
    game::SetValue(PC_VIEW_WIDTH, Fx(px));
    fprintf(stderr, "widescreen: the game's view %.1f pixels wide (%.2f:1)%s\n", px, px / 192.0f,
            px > 256.0f ? "" : ", the DS's own");
}

float ViewWidth() { return viewWidth; }
float FrameViewWidth() { return frameViewWidth; }
float FrameGameWidth() { return frameGameWidth; }
float FrameShift() { return frameShift; }
uint32_t NarrowLayers() { return narrowLayers; }

void AfterFrame(const GameState& gs)
{
    static const uint32_t vsMode = game::Symbol("_ZN4Game6vsModeE"), localPlayer = game::Symbol("_ZN4Game13localPlayerIDE"),
                          widths = game::Symbol("PC_playerViewWidths");
    const bool match = gs.scene == (uint16_t)Scene::Stage && game::At<int32_t>(vsMode) != 0;
    const float held = match ? (&game::At<int32_t>(widths))[game::At<uint32_t>(localPlayer) & 1] / 4096.0f : 0.0f;
    if (held != heldWidth)
    {
        heldWidth = held;
        SetViewWidth(wantedWidth);
    }
    const float width = viewWidth;
    const bool wide = enabled && width > 256.0f;
    const bool level = gs.scene == (uint16_t)Scene::Stage && !gs.stopped;
    const uint32_t frames = game::GetValue(PC_OUT_CAMERA_FRAMES);
    if (!level) cameraRan = false;
    else if (frames != cameraFrames) cameraRan = true;
    cameraFrames = frames;
    const bool drawn = level && cameraRan;

    // The world map: the frame just drawn had the shape set before it.
    const bool map = gs.scene == (uint16_t)Scene::Worldmap;
    const float mapWidth = map && mapAspect != kAspect43 ? mapAspect * 192.0f / 4096.0f : 256.0f;
    mapAspect = map && wide ? Fx(width / 192.0f) : kAspect43;
    game::SetValue(PC_MAP_ASPECT, (uint32_t)mapAspect);

    const bool title = gs.scene == (uint16_t)Scene::TitleScreen && wide;
    const int32_t titleSeen = (int32_t)game::GetValue(PC_OUT_TITLE_WIDTH);
    const float titleWidth = title && titleSeen > 0x100000 ? titleSeen / 4096.0f : 256.0f;
    // (a level's and the map's options are on the lower screen, in the middle as the title's menus are)
    const bool options = (level || map) && gs.bottomMenu && wide;
    // (Mario vs. Luigi's too)
    const bool versus = gs.bottomMenu && wide && (gs.scene == (uint16_t)Scene::VSConnect || gs.scene == (uint16_t)Scene::VSMenu);
    // (after a match: who has won, on the upper screen; its word gives way to the buttons)
    const bool results = wide && (gs.scene == (uint16_t)Scene::VSResults || gs.stopped);
    const bool buttons = game::GetValue(PC_OUT_HUD_DRAWN) >> PC_HUD_RESULT_BUTTONS & 1;
    // (its rules and courses are pages side by side: only the one in the middle is seen, and the
    // bars behind its rows go on to the screen's sides)
    narrowLayers = versus && gs.scene == (uint16_t)Scene::VSMenu ? 0x512 : gs.stopped ? 0 : gs.scene == (uint16_t)Scene::VSResults ? 0x18000413 | (buttons ? 0x20000 : 0) : 0;
    frameShift = title || options || versus || results ? (width - 256.0f) / 2.0f : 0.0f;
    frameViewWidth = drawn || title || options || versus || results ? width : mapWidth;
    frameGameWidth = drawn ? width : title ? titleWidth : mapWidth;
    SetTitleValues(title || versus ? frameShift : 0.0f, (titleWidth - 256.0f) / 2.0f, (title && gs.bottomMenu) || versus);
    if (options) game::SetValue(PC_SPRITE_RIGHT_SUB, 256 + (uint32_t)std::ceil(frameShift));      // (they come from the right)
    // Sprites are kept up to the screen's right end (on the title, the picture is moved).
    game::SetValue(PC_SPRITE_RIGHT, (uint32_t)std::ceil(title ? width - frameShift : width));
    game::SetValue(PC_TEXT_SHIFT, (drawn || map) && wide ? (uint32_t)std::lround((width - 256.0f) / 2.0f) : 0);
    game::SetValue(PC_HUD_EXTRA, (drawn || map) && wide ? (uint32_t)std::lround(width - 256.0f) : 0);
}

// What a save state keeps of this file: what the frame on the screen was drawn for.
void WidescreenSaveExtra(ExtraWriter& w)
{
    w.Put(cameraFrames);
    w.Put(cameraRan);
    w.Put(mapAspect);
    w.Put(frameShift);
    w.Put(frameViewWidth.load());
    w.Put(frameGameWidth.load());
}

bool WidescreenLoadExtra(ExtraReader& r)
{
    uint32_t frames = 0;
    bool ran = false;
    int32_t aspect = kAspect43;
    float shift = 0, view = 256.0f, whole = 256.0f;
    r.Get(frames);
    r.Get(ran);
    r.Get(aspect);
    r.Get(shift);
    r.Get(view);
    r.Get(whole);
    if (!r.ok) return false;
    cameraFrames = frames;
    cameraRan = ran;
    mapAspect = aspect;
    frameShift = shift;
    frameViewWidth = view;
    frameGameWidth = whole;
    return true;
}
}
