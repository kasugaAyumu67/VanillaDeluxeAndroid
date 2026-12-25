#pragma once

#include "Graphics/Texture.hpp"
#include "Graphics/TileGrid.hpp"
#include "Math/Vec.hpp"

// A box of any size, drawn from the nine parts of z_lift.nsbtx: four corners, four edges and the inside. It can have
// spikes on its sides.
class BoxPicture {
public:
    enum Spikes {                           // bits
        SPIKES_ABOVE = 1,
        SPIKES_BELOW = 2,
        SPIKES_RIGHT = 4,
        SPIKES_LEFT = 8
    };

    enum { TEXTURE_COUNT = 5, PART_COUNT = 9, LINE_COUNT = 6 };

    Texture textures[TEXTURE_COUNT];        // the box, then the spikes below, above, to the left, to the right
    TextureInfo parts[PART_COUNT];
    TextureInfo spikes[TEXTURE_COUNT - 1];
    fx32 linesY[LINE_COUNT];                // where the parts meet, from the box's middle: the uppermost first
    fx16 linesX[LINE_COUNT];                // in units of 64 pixels, the leftmost first
    fx32 innerWidth;                        // without the corners
    fx32 innerHeight;
    fx32 spikesWidth;                       // of those above and below
    fx32 spikesHeight;
    u8 tilesX;                              // of the inside
    u8 tilesY;
    u8 spikeSides;                          // Spikes

    void render(const Vec3& position);
    void setup(u32 tilesX, u32 tilesY, u32 spikeSides);
    bool load();
    static void loadFiles();

private:
    enum Part {
        TOP_LEFT,
        TOP,
        TOP_RIGHT,
        LEFT,
        INSIDE,
        RIGHT,
        BOTTOM_LEFT,
        BOTTOM,
        BOTTOM_RIGHT
    };

    void renderCorners();
    void renderTopAndBottom();
    void renderSides();
    void renderInside();
    void renderSpikesAbove();
    void renderSpikesBelow();
    void renderSpikesRight();
    void renderSpikesLeft();
    void setSizes(u32 tilesX, u32 tilesY);
    void setLines(u32 tilesX, u32 tilesY);
    void setupTextures();

    // The picture repeats: from its left edge to textureRight, and from textureTop to textureBottom.
    void renderPart(const TextureInfo& texture, fx32 textureTop, fx32 textureBottom, fx32 textureRight, fx16 top, fx16 bottom,
                    fx16 left, fx16 right);

    static const u32 fileIDs[TEXTURE_COUNT];
};
CHECK_SIZEOF(BoxPicture, 0xC8);
