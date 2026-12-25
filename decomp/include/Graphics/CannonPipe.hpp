#pragma once

#include "Graphics/TileGrid.hpp"
#include "Math/Vec.hpp"

// Draws a pipe that bends: the cannon that shoots players. It is made of straight segments, its lower end stands at its
// position.
class CannonPipe {
public:
    struct Segment {
        fx32 length;
        u16 angle;                      // 0x4000 is upward
    };
    CHECK_SIZEOF(Segment, 8);

    enum {
        TEXTURE_LEFT,
        TEXTURE_LEFT_MOUTH,
        TEXTURE_RIGHT,
        TEXTURE_RIGHT_MOUTH,
        TEXTURE_COUNT = 6               // the last two are never used
    };

    TextureInfo textures[TEXTURE_COUNT];

    bool setupTextures();

    // squash: by how much its last segment is shorter, and thicker in its middle.
    void render(const Vec3& position, const Segment* segments, const Segment* end, fx32 squash);

private:
    struct Point {
        fx16 x;
        fx16 y;

        void set(fx32 pixelX, fx32 pixelY);
    };

    struct Edge {                       // where one part ends and the next one begins
        Point middle;
        Point left;
        Point right;

        void set(fx32 x, fx32 y, u16 angle);
    };

    void draw(const Segment* segments, const Segment* end, fx32 squash);
    void drawPart(const Edge& from, const Edge& to, fx32 textureFrom, fx32 textureTo, s32 texture);
    void drawQuad(const Point& fromLeft, const Point& fromRight, const Point& toLeft, const Point& toRight, fx32 textureFrom,
                  fx32 textureTo, const TextureInfo& texture);
    fx32 getLength(const Segment* segments, const Segment* end);

    static const u32 textureIDs[TEXTURE_COUNT];
};
CHECK_SIZEOF(CannonPipe, 0x30);
