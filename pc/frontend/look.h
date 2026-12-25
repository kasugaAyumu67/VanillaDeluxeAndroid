// What the program's screens are drawn with (ui.cpp), in the look of Reluxe, the port of New Super Mario Bros. U Deluxe: its start
// screen in flat dark grays with Inter's letters, its settings in that game's greens and yellows with that game's own lettering,
// which comes from the player's elements pack (tools/elements/menu.py). Without a pack Inter stands in for it.
//
// Copyright (C) 2026 the Replumbed authors. GPL-3.0-or-later.
#pragma once
#include <string>
#include <vector>

#include "imgui.h"

namespace look
{
constexpr ImU32 Color(int rgb, float a = 1.0f)
{
    return IM_COL32(rgb >> 16 & 255, rgb >> 8 & 255, rgb & 255, (int)(a * 255.0f + 0.5f));
}
ImU32 Faded(ImU32 color, float a);

// The settings.
namespace menu
{
constexpr int kGreen = 0x009636, kBar = 0x00B454, kDot = 0x2ECC72, kGreenDark = 0x00722A;
constexpr int kYellow = 0xFFD626, kYellowLow = 0xF8B412;
constexpr int kBackdrop = 0x02200D, kRow = 0x0B4C20, kRowHot = 0x0F5E28, kRowValue = 0x063A18, kLine = 0x1E8E41, kCard = 0x052E14;
constexpr int kInk = 0x003F12, kWhite = 0xFFFFFF, kDim = 0x9CC9A8, kSand = 0xE4FCE4;
}
// The start screen.
namespace start
{
constexpr int kBack = 0x101216, kSurface = 0x1A1D23, kSurfaceHigh = 0x23272F, kBorder = 0x2D323B;
constexpr int kText = 0xEDEFF2, kTextDim = 0x9CA4B0, kTextFaint = 0x6E7582;
constexpr int kAccent = 0xE24141, kAccentHigh = 0xEF5757, kGold = 0xF9BC1B, kGood = 0x4CC366, kBad = 0xF96158;
}

// With the window's OpenGL context current.
void Init();
void Shutdown();
void UseLettering(const std::string& pack);     // of this elements pack ("": none)
void BuildFonts(float scale);                   // Inter's, for the start screen at this scale (1 at 720 lines)

// The game's lettering: px is a line's height.
ImVec2 Measure(float px, const char* text);
void Text(ImDrawList* dl, float px, ImVec2 at, ImU32 color, const char* text);
std::string Fit(float px, const std::string& text, float w);        // cut to w, with "..."
// The game's lettering with its black outline, around a point; spacing: pixels more between two letters. false: the pack has none.
bool Outlined(ImDrawList* dl, float px, float spacing, ImVec2 middle, ImU32 color, const char* text);
// A line of it as numbers from 0 to 1, as large as the pack has it: how light it is, and how much shows. Without one Inter's letters
// with a line around them.
struct Line { int w = 0, h = 0; std::vector<float> light, show; };
Line Write(const std::string& text);
// A key's or a button's name on a plate; returns its width.
float Cap(ImDrawList* dl, ImVec2 at, float h, const char* name, bool draw = true);

// Inter.
enum Weight { Regular, SemiBold, Bold };
ImVec2 Measure(Weight weight, float px, const char* text);
void Text(ImDrawList* dl, Weight weight, float px, ImVec2 at, ImU32 color, const char* text);
void TextCentered(ImDrawList* dl, Weight weight, float px, float x, float y, ImU32 color, const char* text);
std::string Fit(Weight weight, float px, const std::string& text, float w);     // cut in the middle

enum Icon { None, Play, Gear, Close, Folder, Box, Check, Heart, Back, Star, Download, Discord };
void DrawIcon(ImDrawList* dl, Icon icon, ImVec2 middle, float size, ImU32 color);

ImTextureID ProgramIcon();
ImTextureID Glow();                             // around the icon
}
