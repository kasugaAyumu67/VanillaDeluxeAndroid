// A level's HUD on the one screen: the counters of the DS's upper screen and the pieces of its lower one (the way to the
// level's end, lives, score, star coins, the stored item), each at a place the player chooses (the menu's HUD page). With an
// elements pack they are put together from its sheet as in New Super Mario Bros. U Deluxe, else from the DS's pictures, which
// the game draws as on the DS; the renderer puts them on the screen (render/gl_renderer.h: SetHud).
//
// Copyright (C) 2026 the Replumbed authors. GPL-3.0-or-later.
#pragma once
#include <cstdint>
#include <map>
#include <string>
#include <vector>

#include "PC/Values.hpp"
#include "gl_renderer.h"

namespace nsmb
{
enum HudPlace { HudHidden = -1, HudTopLeft, HudTop, HudTopRight, HudBottomLeft, HudBottom, HudBottomRight, HudPlaceCount };

struct HudSettings
{
    bool show = true;
    int place[PC_HUD_PIECE_COUNT];          // PCHudPiece -> HudPlace
    float scale = 1.0f, opacity = 1.0f;
    bool within169 = false;                 // on a wider screen, no further out than on a 16:9 one
    HudSettings();
};

const char* HudPieceName(int piece);        // "Star coins"
const char* HudPieceKey(int piece);         // settings.ini [hud] star_coins
int HudDefaultPlace(int piece);
int HudOrder(int n);                        // the pieces from the top down, where several are in one place
const char* HudPlaceKey(int place);         // "top-left"
HudSettings ReadHudSettings(const std::map<std::string, std::string>& settings);

// What the pieces show.
struct HudState
{
    uint32_t drawn = 0;                     // a bit for each the game drew (Frame::hudDrawn)
    int coins = 0, time = 0, lives = 0, score = 0;
    bool luigi = false;
    struct Star { bool there, bright; float scale; } star[3] = {};
    float progress = 0.0f, flag = 0.0f;     // from the level's start to its end, 0 to 1: the player, the checkpoint
    float flagUp = 0.0f;                    // how far above the line it still is, in the DS's pixels
    bool head = false, boss = false;        // the player is shown there; the end is a boss
    bool item = false;                      // one is stored
    bool sheet = false;                     // a pack has the pictures for them (HdTextures::HudSheet)
    bool face = false;                      // a character plays in Mario's place (GiveFace)
    bool ownFlag = false;                   // and has a flag of its own
    bool match = false;                     // Mario vs. Luigi's: what it shows, and in the frame before
    PCMatchHud vs = {}, vsBefore = {};
    float alpha = 1.0f;                     // where between the two the picture is
    float extra = 0.0f;                     // how much wider than the DS's the view is
};
// Of a frame, between it and the one before (alpha: 0 to 1); item, sheet, face and extra are the caller's.
HudState ReadHudState(const render::Frame* before, const render::Frame& frame, float alpha);
// Where these show Mario's head, they get the character's that plays in his place.
void GiveFace(std::vector<render::HudPiece>& pieces);

// The world map's frames have the stored item, which stays where the game has it, the star coins found in the level under its
// name, and how many are left to spend; MarkMapCounters gives the sprites of those two their owner (render::Capture::SetFinish).
bool OnMapFrame(const render::Frame& frame);
void MarkMapCounters(render::Frame& frame);
std::vector<render::HudPiece> LayoutMap(const render::Frame* before, const render::Frame& frame, float alpha, bool sheet);

// A level's start card: how many lives there are, in digits all of one height (the DS's are 8 pixels wide, of which a pack's letters
// but the 1 need more). MarkStartCard gives those sprites their owner.
bool OnStartCard(const render::Frame& frame);
void MarkStartCard(render::Frame& frame);
std::vector<render::HudPiece> LayoutStartCard(const render::Frame& frame);

// The windows with texts: a level's pause menu, the map's, the questions both ask (TextBox). MarkWindow gives their sprites their
// owner, as MarkMapCounters does; the level's own window, all black on the DS, is drawn as the map's: see-through. ownTexts: a pack
// has the texts, in letters wider than the DS's.
void MarkWindow(render::Frame& frame);
// Connecting for Mario vs. Luigi: what the DS's upper screen says, above the buttons of the lower one, which is shown.
// After a match of Mario vs. Luigi: its two buttons, over the upper screen's lower part.
std::vector<render::HudPiece> LayoutResults(const render::Frame& frame, float width);
std::vector<render::HudPiece> LayoutMessage(const render::Frame& frame, float width);
std::vector<render::HudPiece> LayoutWindow(const render::Frame* before, const render::Frame& frame, float alpha, bool ownTexts);

// Where everything is now: width is the view's in DS pixels, away how far the pieces are out of the picture (0: not, 1: all).
std::vector<render::HudPiece> LayoutHud(const HudSettings& s, const HudState& now, float width, float away);
// How much further down than on the DS Mega Mario's meter has to be, in DS pixels: it is in the middle of the top, and on a narrower
// screen the score is there too (PC_HUD_METER_DROP).
int MegaMeterDrop(const HudSettings& s, HudState now, float width);
}
