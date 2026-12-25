// The file select's rows (files.h).
//
// Copyright (C) 2026 the Replumbed authors. GPL-3.0-or-later.
#include "files.h"

#include <algorithm>
#include <cmath>

#include "PC/Values.hpp"

namespace nsmb
{
namespace
{
using render::HudPiece;

const int kDsRows = 3;                                  // the files, which the DS has too
const float kMiddle = 128.0f;                           // of everything, across
const float kSize = 0.74f;                              // of the DS's
const float kFirst = 48.0f, kPitch = 26.0f, kButtons = 178.7f;      // the middles, down
const float kDsFirst = 54.0f, kDsPitch = 40.0f, kDsButtons = 174.0f;
const float kHalfWidth = 85.0f, kHalfHeight = 14.0f;    // of a row on the DS
const float kAway = 320.0f, kSpread = 64.0f;            // PC_OUT_FILES: the most
// Who plays, left of the row: the head with an arrow on each side.
const float kHeadSize = 0.92f, kArrowSize = 0.62f, kArrowX = 17.0f, kHeadX = kMiddle - kHalfWidth * kSize - 27.0f;

struct Files
{
    float away[PC_HUD_ROW_COUNT], spread;               // 0 to 1: how far the rows are at the DS's places
    int selected;                                       // the file, 15: none
};

Files Read(const render::Frame& f)
{
    Files s;
    for (int i = 0; i < PC_HUD_ROW_COUNT; i++) s.away[i] = (float)(f.files[i / 3] >> (i % 3 * 10) & 0x3FF);
    s.spread = (f.files[1] >> 20 & 0x7F) / kSpread;
    s.selected = (int)(f.files[1] >> 28);
    return s;
}

float Between(float from, float to, float t) { return from + (to - from) * t; }
float RowY(int row, float spread) { return Between(kFirst + kPitch * row, kDsFirst + kDsPitch * row, spread); }
}

bool OnFilesFrame(const render::Frame& frame) { return frame.hudDrawn >> PC_HUD_ROW & 1; }

std::vector<HudPiece> LayoutFiles(const render::Frame* before, const render::Frame& frame, float alpha, float shift)
{
    Files s = Read(frame);
    if (before && before->number + 1 == frame.number && OnFilesFrame(*before))
    {
        const Files was = Read(*before);
        for (int i = 0; i < PC_HUD_ROW_COUNT; i++) s.away[i] = Between(was.away[i], s.away[i], alpha);
        s.spread = Between(was.spread, s.spread, alpha);
    }

    std::vector<HudPiece> out;
    // What the game has around (fromX, fromY), so far to all sides, with its middle at (x, y).
    const auto piece = [&](int which, int screen, float fromX, float fromY, float halfWidth, float up, float down, float x, float y, float size) {
        HudPiece p;
        p.screen = screen;
        p.piece = which;
        p.sx = fromX - halfWidth, p.sy = fromY - up, p.sw = 2 * halfWidth, p.sh = up + down;
        p.x = shift + x - halfWidth * size, p.y = y - up * size, p.w = p.sw * size, p.h = p.sh * size;
        out.push_back(p);
    };
    const float size = Between(kSize, 1.0f, s.spread);
    for (int i = 0; i < PC_HUD_ROW_COUNT; i++)
    {
        const bool ds = i < kDsRows;
        const float x = kMiddle + s.away[i] + (ds ? 0.0f : s.spread * kAway);
        const float from = ds ? kDsFirst + kDsPitch * i : i == kDsRows ? PC_FILES_MINIGAMES_Y : PC_FILES_MARIO_VS_LUIGI_Y;
        piece(PC_HUD_ROW + i, ds ? 1 : 0, kMiddle, from, 92, 18, 20, x, RowY(i, ds ? s.spread : 0.0f), size);
    }
    for (int which : {PC_HUD_COPY, PC_HUD_ERASE})
        piece(which, 1, kMiddle, kDsButtons, 120, 18, 18, kMiddle, Between(kButtons, kDsButtons, s.spread), size);
    if (s.selected < kDsRows)
    {
        const float x = kHeadX + s.away[s.selected] + s.spread * kAway, y = RowY(s.selected, 0.0f);
        piece(PC_HUD_HEAD, 0, PC_FILES_HEAD_X, PC_FILES_HEAD_Y, 13, 13, 13, x, y, kHeadSize);
        piece(PC_HUD_HEAD_LEFT, 0, PC_FILES_LEFT_X, PC_FILES_HEAD_Y, 10, 18, 18, x - kArrowX, y, kArrowSize);
        piece(PC_HUD_HEAD_RIGHT, 0, PC_FILES_RIGHT_X, PC_FILES_HEAD_Y, 10, 18, 18, x + kArrowX, y, kArrowSize);
    }
    return out;
}

void FilesTouch(const render::Frame& frame, float& x, float& y)
{
    if (!OnFilesFrame(frame)) return;
    const Files s = Read(frame);
    if (x >= 224 && y >= 160) return;                   // the arrow that goes back
    const float fromX = x - kMiddle;
    const auto at = [&](float nowX, float nowY) { x = nowX, y = nowY; };
    const auto own = [&](int touch) { at(kMiddle, (touch + 0.5f) * PC_TOUCH_ROW_HEIGHT); };
    for (int i = 0; i < PC_HUD_ROW_COUNT; i++)
    {
        const float fromY = y - RowY(i, 0.0f);
        if (std::fabs(fromY) > kPitch / 2) continue;
        if (std::fabs(fromX) <= kHalfWidth * kSize)
        {
            if (i >= kDsRows) return own(i == kDsRows ? PC_TOUCH_MINIGAMES : PC_TOUCH_MARIO_VS_LUIGI);
            return at(kMiddle + fromX / kSize, kDsFirst + kDsPitch * i + std::clamp(fromY / kSize, -kHalfHeight, kHalfHeight - 1));
        }
        if (i == s.selected && std::fabs(x - kHeadX) <= kArrowX + 8) return own(PC_TOUCH_CHARACTER);
    }
    const float fromY = y - kButtons;
    if (std::fabs(fromY) <= kHalfHeight * kSize) return at(kMiddle + fromX / kSize, kDsButtons + fromY / kSize);
    at(0, 24);                                          // (the bar: nothing)
}
}
