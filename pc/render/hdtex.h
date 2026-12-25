// A texture pack for the renderer: larger pictures drawn in place of the game's own.
//
// Nothing here knows the game's files. Each picture the DS draws is looked up by what it is in the
// memory it is drawn from: an 8x8 character of a BG, a sprite, a 3D texture, by its pixels (the
// palette's numbers, not the colors). So a picture is found wherever the game puts it, and animated
// ones frame by frame. The pack holds each with the colors it was seen with; with other colors (a
// fade, a tint, another world's palette) the nearest of those is drawn through the color change
// that makes its colors the ones in use (Transform).
//
// The pack is made from the player's own game by tools/textures (its files are described there). A second one can go before
// it: other pictures for the coins, the blocks, the levels' ground, the items and the HUD (tools/elements), some of which move.
//
// Copyright (C) 2026 the Replumbed authors. GPL-3.0-or-later.
#pragma once
#include <cstdint>
#include <memory>
#include <string>

namespace render
{
struct EngineState;
struct Frame;
struct Frame3D;
struct LevelLayer;

class HdTextures
{
public:
    HdTextures();
    ~HdTextures();

    // Opens a pack, the elements' or both ("": none; needs the OpenGL context). inMemory: the whole first file is read now rather
    // than each picture when it is first drawn.
    bool Open(const std::string& path, const std::string& elements, bool inMemory, std::string& why);
    void Close();
    // One sprite more, for as long as the packs stay open: px its w * h colors' numbers as the DS has them; for each of the colorings
    // (count of them) the 16 colors and its picture, 8 times as large, RGBA8, stride pixels from one row to the next.
    struct Coloring { const uint16_t* colors; const uint8_t* rgba; };
    void AddSprite(const uint8_t* px, int w, int h, const Coloring* colorings, int count, size_t stride);
    bool IsOpen() const;
    bool HasElements() const;
    // The elements' pictures for a level's HUD (tools/elements/hud.py; RGBA8, premultiplied): 0 without any.
    unsigned HudSheet() const;
    // (making a pack) every state of the 2D engines and every 3D texture with a picture that is in neither the pack nor an
    // earlier one of these goes into this folder.
    void SetDump(const std::string& dir);

    // The frame to be drawn next: finds its pictures, reads the ones not on the GPU yet and sends them there.
    void Prepare(const Frame& f);

    // For the 2D shader: an engine's table of the BGs' characters (R32UI: BG * 16384 + palette * 1024 + character), its sprites'
    // (R32UI: sprite * 64 + character of it), each a tile's number + 1 in Tiles() (low 16 bits; 0: the game's own picture) and a
    // color change (high 16 bits); the characters' address each BG's part is for (-1: none).
    unsigned MapTexture(int engine) const;
    unsigned SpriteTexture(int engine) const;
    const int* TileBase(int engine) const;
    unsigned Tiles() const;           // RGBA8 2D array, 2048x2048 a layer, 32x32 tiles of 64x64 (4 levels)
    unsigned Transforms() const;      // RGBA32F buffer: 3 texels each (a row of the matrix, what is added)

    // A level's terrain (engine A's BG of LevelLayer) by whole blocks, where the elements have other pictures for them: from 65536 on
    // in MapTexture(0), four numbers a block (0: as the characters are drawn, ~0: nothing to see), rows of GroundPlace(): x and y
    // of the first block in the level, width, height (0: none).
    const int* GroundPlace() const;

    // For the 3D shader: a polygon's texture (0: the game's own): color change in bits 0-15, layer in 16-27, which of
    // Textures() in 28-29, bit 31 always set.
    uint32_t Texture(uint32_t texParam, uint32_t texPalette) const;
    static constexpr int kClasses = 4;           // 256, 512, 1024, 2048 pixels square
    unsigned Textures(int c) const;

    // For the log: what is in use, what was not found (since the last call).
    std::string Report();

private:
    struct Impl;
    std::unique_ptr<Impl> I;
};
}
