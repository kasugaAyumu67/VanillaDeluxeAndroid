// Widescreen: the game's view made wider than the DS's 256 pixels (widescreen.cpp).
#pragma once

#include <cstdint>
namespace nsmb
{
struct GameState;

// The widest view for now: sprites at X 448-511 count as left of the screen (OAM's X has 9 bits),
// and the level's BG maps are 512 pixels wide. 21:9 at the DS's 192 lines.
constexpr float kMaxViewWidth = 448.0f;

// At the start, before the game runs. Off: the game as it is on the DS.
void Enable(bool on);
// (tests) The terrain that is 3D is drawn in strips of this many columns when the view needs more, 28 at most.
void SetTileColumns(int columns);
// The width of the game's view in DS pixels, at the DS's 192 lines: 256 is the DS's own (4:3),
// 341.3 is 16:9, 448 is 21:9. Any thread; it takes effect in the next game frame.
void SetViewWidth(float px);
float ViewWidth();
// After each game frame (on the game's thread): what the next one is drawn for, and the frame's widths.
void AfterFrame(const GameState& gs);
// The width the last frame shows: the view width in a level (but for its pause menu) and on the
// world map, else 256.
float FrameViewWidth();
// The width the game's camera had in the last frame (its 3D squeezed from it into 256 pixels).
float FrameGameWidth();
// How far right the last frame's 2D picture is moved, in DS pixels: on the title screen, its
// 256-pixel picture in the middle of the wide screen (0 elsewhere).
float FrameShift();
uint32_t NarrowLayers();     // (Frame::narrowLayers)
}
