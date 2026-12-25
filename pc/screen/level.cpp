// The level's whole terrain, read from the game's memory (level.h, render/level_layer.h).
//
// StageLayout::getChunkID finds a place's chunk in a 32x16 byte table of the layout (x masked first in a level that loops);
// getTile reads the tile number from the chunk (16x16 u16 each); drawTileColumn turns the tile number into four BG2 map
// entries from a table and copies them into BG2's map (512x512, wrapping). The tile number is drawn as it is but for some
// ranges and for tiles that are shown as models (StageLayout::showModelTile, DrawnTile below).
//
// Copyright (C) 2026 the Replumbed authors. GPL-3.0-or-later.
#include "level.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>

#include "PC/Values.hpp"
#include "capture.h"
#include "game_host.h"
#include "level_layer.h"

namespace nsmb
{
namespace
{
struct Places
{
    uint32_t layout, chunks, cells, stageBlocks, cameraX, cameraY, turn, replacements, tileset, textures300, textures315,
        quicksand, water, modelTiles, loop, loopRepeats;
    bool Found() const
    {
        for (const uint32_t* p = &layout; p <= &loopRepeats; p++) if (!*p) return false;
        return true;
    }
};
uint32_t TileKind(int index)            // the tables of decomp/src/Game/StageLayoutTileKinds.cpp
{
    const uint32_t tables = game::Symbol("PC_tileKinds");
    return tables ? game::At<uint32_t>(tables + index * 4) : 0;
}
const Places& Where()
{
    static const Places p = {
        game::Symbol("_ZN5Stage11stageLayoutE"), game::Symbol("_ZN11StageLayout6chunksE"), game::Symbol("_ZN11StageLayout9tileCellsE"),
        game::Symbol("_ZN5Stage11stageBlocksE"), game::Symbol("_ZN5Stage7cameraXE"), game::Symbol("_ZN5Stage7cameraYE"),
        game::Symbol("_ZN11StageLayout4turnE"), game::Symbol("_ZN11StageLayout12replacementsE"), game::Symbol("_ZN11StageLayout7tilesetE"),
        TileKind(0), TileKind(1), TileKind(2), TileKind(3), game::Symbol("_ZN11StageLayout17modelTileTexturesE"),
        game::Symbol("_ZN11StageLayout12currentLoopsE"), game::Symbol("_ZN11StageLayout11loopRepeatsE") };
    return p;
}
const int kTerrainBG = 2;

bool InRam(uint32_t a, uint32_t size) { return a >= 0x02000000u && a + size <= 0x02400000u; }

// The tile drawTileColumn draws for a tile number:
// the number itself, but for some number ranges in some tilesets, and for tiles the game animates by
// other means (a nonzero kind in its tables): a stand-in (*w.replacements) in their place.
template <class R8, class R16>
uint16_t DrawnTile(uint16_t t, R8 rd8, R16 rd16)
{
    const Places& w = Where();
    const uint16_t blank = rd16(w.replacements);
    const uint16_t set = rd16(w.tileset);   // the tileset's kind
    uint8_t kind = 0;
    if (set == 1 || set == 0x3A || set == 0x2D || set == 0x29 || set == 0x2F || set == 0x31 || set == 0x27)
    {
        if (t >= 0x300 && t <= 0x30C) kind = rd8(w.textures300 + (t - 0x300));
        if (t >= 0x311 && t <= 0x314) t -= 4;
        if ((t >= 0x320 && t <= 0x323) || (t >= 0x32C && t <= 0x330)) t = blank;
        if (t >= 0x315 && t <= 0x31D) kind = rd8(w.textures315 + (t - 0x315));
        if (set == 0x2F && (uint16_t)(t - 0x1D9) <= 1) kind = rd8(w.quicksand + (t - 0x1D9));
    }
    if ((set == 6 || set == 0x34 || set == 0x35 || set == 0x14 || set == 2) && (uint16_t)(t - 0x130) <= 1)
        kind = rd8(w.quicksand + (t - 0x130));
    if ((t >= 0x5B0 && t <= 0x5BB) || (t >= 0x5F0 && t <= 0x5F8)) return t;
    if (kind == 0 && t >= 0x70 && t < 0x100 && rd8(w.modelTiles + (t - 0x70))) kind = rd8(w.modelTiles + (t - 0x70));
    if (kind == 0)
        for (uint32_t i = 0; i < 256; i++)
        {
            const uint16_t listed = rd16(w.water + i * 2);
            if (listed == 0xFFFF) break;
            if (listed == t) return t;
        }
    return kind ? blank : t;
}

// Where the level has something else than what is to be seen there: the columns from (to not included) show those `shift` further on.
struct Columns { int from, to, shift; };

void ShowColumns(render::LevelLayer& l, const Columns& c)
{
    const int from = std::max(c.from, 0), to = std::min(c.to, 32 * 256);
    if (from >= to) return;
    uint8_t own[512];                   // (what is copied is the level's, not a copy)
    memcpy(own, l.chunkTable, sizeof own);
    for (int row = 0; row < 16; row++)
        for (int place = from >> 8; place <= (to - 1) >> 8; place++)
        {
            const size_t count = l.chunks.size() / 256;
            if (count > 255) return;
            uint16_t tiles[256];
            const uint16_t* was = &l.chunks[(size_t)own[row * 32 + place] * 256];
            memcpy(tiles, was, sizeof tiles);
            for (int column = 0; column < 16; column++)
            {
                const int x = place * 256 + column * 16, at = x + c.shift;
                if (x < from || x >= to || at < 0 || at >= 32 * 256) continue;
                const uint16_t* source = &l.chunks[(size_t)own[row * 32 + (at >> 8)] * 256];
                for (int y = 0; y < 256; y += 16) tiles[y + column] = source[y + (at >> 4 & 15)];
            }
            if (!memcmp(tiles, was, sizeof tiles)) continue;
            l.chunks.insert(l.chunks.end(), tiles, tiles + 256);
            l.chunkTable[row * 32 + place] = (uint8_t)count;
        }
}

// A part that the player goes through again and again (decomp/src/Game/StageLayoutLoop.cpp): its end and its start are alike for as far as
// the DS's screen shows. Whoever is caught sees its start behind its end, and its end in front of its start after coming back, so
// that nothing changes in a wide view either. StageLayout: viewIDs, loops[view].parts[part]; LoopPart: startX, box, cameBack.
void ShowLoop(render::LevelLayer& l, uint32_t layout)
{
    const Places& w = Where();
    const int part = game::At<uint8_t>(w.loop) - 1, view = game::At<uint8_t>(layout + 0x478);
    if (part < 0 || part >= 4 || view >= 16) return;
    const uint32_t p = layout + 0x7824 + (uint32_t)view * 0x304 + (uint32_t)part * 0xC0;
    if (!InRam(p, 0xC0) || game::At<uint8_t>(p + 0xBC)) return;     // (none goes left)
    const int start = (int)(game::At<uint32_t>(p) >> 12) & ~15, end = (int)(game::At<uint32_t>(p + 0x14) >> 12) & ~15;
    const int length = end - start;
    if (length <= 0) return;
    if (game::At<uint8_t>(w.loopRepeats)) ShowColumns(l, {end, end + length, -length});
    else if (game::At<uint32_t>(p + 0x18) == 1) ShowColumns(l, {start - length, start, length});
}
}

bool ReadLevelLayer(render::LevelLayer& out)
{
    out.bg = -1;
    const Places& w = Where();
    if (!w.Found())
    {
        static bool told = false;
        if (!told) fprintf(stderr, "level: error: a variable of the level's layout is not in the program\n");
        told = true;
        return false;
    }
    auto rd8 = [](uint32_t a) { return game::At<uint8_t>(a); };
    auto rd16 = [](uint32_t a) { return game::At<uint16_t>(a); };
    auto rd32 = [](uint32_t a) { return game::At<uint32_t>(a); };

    if (rd8(w.turn) >= 4) return false;
    const uint32_t layout = rd32(w.layout);
    if (!InRam(layout, 0x500)) return false;
    memcpy(out.chunkTable, &game::At<uint8_t>(layout + 0x64), 512);
    int chunks = 0;
    for (int i = 0; i < 512; i++) chunks = std::max(chunks, out.chunkTable[i] + 1);
    out.chunks.resize((size_t)chunks * 256);
    uint16_t maxTile = 0;
    for (int c = 0; c < chunks; c++)
    {
        const uint32_t p = rd32(w.chunks + (uint32_t)c * 4);
        if (!InRam(p, 512)) return false;
        memcpy(&out.chunks[(size_t)c * 256], &game::At<uint8_t>(p), 512);
        for (int k = 0; k < 256; k++) maxTile = std::max(maxTile, out.chunks[(size_t)c * 256 + k]);
    }
    if (maxTile >= 0x1000) return false;   // (not tile numbers: something else is there)
    // Each tile number's four entries: those of the tile the game draws for it.
    const uint32_t entries = rd32(w.cells);
    const uint32_t count = (uint32_t)maxTile + 1;
    out.entries.resize((size_t)count * 4);
    for (uint32_t t = 0; t < count; t++)
    {
        const uint16_t drawn = DrawnTile((uint16_t)t, rd8, rd16);
        const uint32_t at = entries + (uint32_t)drawn * 8;
        if (!InRam(at, 8)) return false;
        for (int k = 0; k < 4; k++) out.entries[t * 4 + k] = rd16(at + k * 2);
    }
    const uint32_t area = rd32(w.stageBlocks);
    out.loopMask = InRam(area, 4) && (rd16(area + 2) & 0x20) ? rd16(layout + 0x470) : 0xFFFF;
    out.cameraX = (int32_t)rd32(w.cameraX) >> 12;
    out.cameraY = (int32_t)rd32(w.cameraY) >> 12;
    ShowLoop(out, layout);
    out.bg = kTerrainBG;
    return true;
}

bool ReadBackdrop(render::Backdrop& out)
{
    out = {};
    static const uint32_t player = game::Symbol("_ZN4Game13localPlayerIDE"), backs = game::Symbol("_ZN11StageLayout19backgroundScreenIDsE"),
        world = game::Symbol("_ZN5Stage10stageGroupE"), level = game::Symbol("_ZN5Stage7stageIDE"), sides = game::Symbol("_ZN5Stage9viewSidesE"),
        ends = game::Symbol("_ZN5Stage8viewEndsE"), x = game::Symbol("_ZN5Stage7cameraXE"), y = game::Symbol("_ZN5Stage7cameraYE"),
        width = game::Symbol("_ZN5Stage11cameraWidthE"), height = game::Symbol("_ZN5Stage12cameraHeightE");
    if (!player || !backs || !world || !level || !sides || !ends || !x || !y || !width || !height)
    {
        static bool told = false;
        if (!told) fprintf(stderr, "level: error: a variable of the level's background is not in the program\n");
        told = true;
        return false;
    }
    const uint32_t p = game::At<uint32_t>(player) & 1;
    const auto pixels = [&](uint32_t at, uint32_t i) { return (float)game::At<int32_t>(at + i * 4) / 4096.0f; };
    const uint16_t back = game::At<uint16_t>(backs + p * 2);
    if (back == 0xFFFF) return false;
    const float left = pixels(sides, p * 2), right = pixels(sides, p * 2 + 1), top = pixels(ends, p * 2), bottom = pixels(ends, p * 2 + 1);
    if (right <= left || top <= bottom) return false;       // (the level is still being made)
    out.back = back;
    out.world = (int)game::At<uint8_t>(world) + 1;
    out.level = (int)game::At<uint8_t>(level) + 1;
    out.x = pixels(x, p) - left;
    out.width = std::max(0.0f, right - left - pixels(width, p));
    out.up = -(bottom + pixels(height, p) + pixels(y, p));
    out.height = std::max(0.0f, top - bottom - pixels(height, p));
    const Places& w = Where();
    if (!w.Found()) return true;
    const uint32_t layout = game::At<uint32_t>(w.layout), area = game::At<uint32_t>(w.stageBlocks);
    if (!InRam(layout, 0x500)) return true;
    if (InRam(area, 4) && (game::At<uint16_t>(area + 2) & 0x20)) out.loop = game::At<uint16_t>(layout + 0x470) + 1;
    else if (const int part = game::At<uint8_t>(w.loop) - 1, view = game::At<uint8_t>(layout + 0x478); part >= 0 && part < 4 && view < 16)
    {
        const uint32_t at = layout + 0x7824 + (uint32_t)view * 0x304 + (uint32_t)part * 0xC0;       // (as ShowLoop)
        if (InRam(at, 0xC0)) out.repeats = std::max(0, (game::At<int32_t>(at + 0x14) - game::At<int32_t>(at)) >> 12);
    }
    return true;
}

bool ReadTitleBackdrop(render::Backdrop& out, float width)
{
    out = {};
    static const uint32_t x = game::Symbol("_ZN3GFX3bgXE"), y = game::Symbol("_ZN3GFX3bgYE"), scene = game::Symbol("_ZN9TitleDemo5sceneE");
    if (!x || !y || !scene) return false;
    const uint32_t title = game::At<uint32_t>(scene);
    if (!InRam(title, 0x10)) return false;
    const bool intro = game::At<uint32_t>(title + 8) != 0;  // (Base::settings)
    // BG3 has the DS's castle (decomp/src/Title/TitleDemo.cpp): 192 pixels from the left when the picture has come to a halt, and 288 is
    // where its map starts.
    const float across = (float)game::At<int32_t>(x + 3 * 4) / 4096.0f, down = (float)game::At<int32_t>(y + 3 * 4) / 4096.0f - 288.0f;
    if (std::fabs(down) > 64.0f || std::fabs(across) > 256.0f) return false;    // (the title is still being made)
    float castle = 192.0f - across;
    if (!intro)
    {
        // In the middle between the logo, which ends at 232, and the picture's right end, and as much of it to be seen as there is
        // room for.
        const float side = std::max(0.0f, (width - 256.0f) / 2.0f);
        castle = std::min(232.0f + (24.0f + side) / 2.0f, 256.0f + side - 30.0f) - across;
    }
    out.back = 1000;                                        // (tools/models/make_scenes.py)
    out.world = out.level = 1;
    out.x = 128.0f - castle;
    out.up = 100.0f - down;
    return true;
}

void SetTestLevel(int world, int level, int area)
{
    if (world < 1 || level < 1) return;
    game::SetValue(PC_TEST_WORLD, world);
    game::SetValue(PC_TEST_LEVEL, level);
    game::SetValue(PC_TEST_AREA, area);
    fprintf(stderr, "test: every level loaded is %d-%d, area %d\n", world, level, area > 0 ? area : 1);
}
}
