// The level's whole terrain, read from the game's memory (level.cpp), for the renderer to draw
// the terrain from rather than from the DS's 512-pixel BG map (render/level_layer.h).
#pragma once

namespace render { struct LevelLayer; struct Backdrop; }

namespace nsmb
{
// After a frame in a level: the terrain as the game holds it now. False (and out.bg -1) when it is
// not there to read (not in a level, between areas).
bool ReadLevelLayer(render::LevelLayer& out);

// The same for what is behind it: which background, and where the camera is (render/scenery.h).
bool ReadBackdrop(render::Backdrop& out);

// On the title page and in a new game's intro: the castle, and where in the picture (that is this wide, in DS pixels) it is.
bool ReadTitleBackdrop(render::Backdrop& out, float width);

// (tests, --test-level W-L) Every level the game loads is world W's level L instead (1-based), so a
// script that enters 1-1 plays another level.
void SetTestLevel(int world, int level, int area);
}
