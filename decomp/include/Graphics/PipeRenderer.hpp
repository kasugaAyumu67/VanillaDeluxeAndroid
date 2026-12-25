#pragma once

#include "Graphics/TileGrid.hpp"
#include "Math/Vec.hpp"

// Draws a piece of pipe that isn't made of tiles. Its position is its middle.
class PipeRenderer {
public:
    enum Color {
        GREEN,
        RED,
        YELLOW,
        COLOR_COUNT
    };

    enum Flags {
        HORIZONTAL = 1,
        MINI = 2                                // of Mini Mario's pipes, one tile wide
    };

    enum EndType {                              // what the pipe looks like where it ends
        END_EXIT,
        END_NONE,
        END_BROKEN,                             // upright pipes only
        END_TYPE_COUNT
    };

    enum { TEXTURE_COUNT = 56, ACTIVE_TEXTURE_COUNT = 6 };

    typedef void (PipeRenderer::*RenderFunction)(const Vec3& position, u16 rotation);

    TextureInfo loadedTextures[TEXTURE_COUNT];
    TextureInfo* activeTextures[ACTIVE_TEXTURE_COUNT];      // of the top or left end, the body and the other end: a pair each
    TextureInfo** lastActiveTexture;                        // behind the last one
    RenderFunction renderFunction;
    fx32 length;
    u8 flags;
    u8 topLeftEnd;                              // EndType
    u8 bottomRightEnd;
    u8 fromRight;                               // what is too short for its ends lacks the left one; horizontal pipes only

    static void loadTextures();
    bool setupTextures();
    void setup(fx32 length, u32 color, u32 flags, u32 topLeftEnd, u32 bottomRightEnd, u32 fromRight);
    void render(const Vec3& position, u16 rotation);

private:
    void assignTextures(u32 color, u32 miniFlag, u32 horizontalFlag, u32 topLeftEnd, u32 bottomRightEnd);
    void renderHorizontal(const Vec3& position, u16 rotation);
    void renderVertical(const Vec3& position, u16 rotation);
    void renderHorizontalMini(const Vec3& position, u16 rotation);
    void renderVerticalMini(const Vec3& position, u16 rotation);
    void renderQuad(const Vec2& vertex, const TextureInfo& info, fx32 width, fx32 height, const Vec2& texCoords);

    // Indexes of loadedTextures: by color, horizontal and which of the pair. Of mini pipes by horizontal.
    static const u8 miniPipeExitTLTexIDs[2];
    static const u8 miniPipeExitBRTexIDs[2];
    static const u8 miniPipeBodyTexIDs[2];
    static const u8 brokenPipeTLTexIDs[COLOR_COUNT][2];     // what the top of a broken pipe has: for a lower end
    static const u8 brokenPipeBRTexIDs[COLOR_COUNT][2];
    static const u8 pipeExitBRTexIDs[COLOR_COUNT][2][2];
    static const u8 pipeExitTLTexIDs[COLOR_COUNT][2][2];
    static const u8 pipeBodyTexIDs[COLOR_COUNT][2][2];

    static const u8 textureTiles[TEXTURE_COUNT];            // what loadedTextures has: numbers of StageTileRenderer
    static Vec2 noOffset;
};
CHECK_SIZEOF(PipeRenderer, 0x1EC);
