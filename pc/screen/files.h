// The file select's five rows on the one screen: the DS's three files, the minigames and Mario vs. Luigi (decomp/include/PC/TitleRows.hpp).
// The game draws each of them at a place of its own; here they go one below the other, smaller than on the DS, with the two buttons
// below them. On the way to the menus for copying and erasing, which are as on the DS, they go to the DS's places.
//
// Copyright (C) 2026 the Replumbed authors. GPL-3.0-or-later.
#pragma once
#include <vector>

#include "gl_renderer.h"

namespace nsmb
{
bool OnFilesFrame(const render::Frame& frame);
// shift: how far right of the screen's left end the DS's picture begins, in its pixels.
std::vector<render::HudPiece> LayoutFiles(const render::Frame* before, const render::Frame& frame, float alpha, float shift);
// A touch of the lower screen as the game takes it, from where it is on the picture that is shown.
void FilesTouch(const render::Frame& frame, float& x, float& y);
}
