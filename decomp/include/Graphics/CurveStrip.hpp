#pragma once

#include "Graphics/Texture.hpp"
#include "Graphics/TileGrid.hpp"
#include "Math/Vec.hpp"

// Textured strips along a curve: ropes with one texture, vines with others at their ends.

struct CurvePoint {
    Vec2 position;
    fx32 place;                     // along the texture

    CurvePoint() {}
    ~CurvePoint() {}
};
CHECK_SIZEOF(CurvePoint, 0x10);

// The curve bends towards the corners between the first and the last one and goes through the middle between each two.
// lengths are those between the corners, along the texture.
class CurveStrip {
public:
    enum { PIECE_POINTS = 8 };

    Texture texture;
    u32 primitive;                  // for G3_Begin
    TextureInfo info;
    fx32 textureWidth;              // across the strip
    s8 halfWidth;                   // pixels
    Vec2 curve[PIECE_POINTS + 1];   // of three corners
    fx32 curveLengths[PIECE_POINTS];

    void drawPoints(const Vec3& position, CurvePoint* points, const CurvePoint* end);
    void setup(s8 halfWidth, fx32 textureWidth, u32 textureParams, u32 primitive);
    s32 isApart(const CurvePoint& a, CurvePoint& b, Vec2& difference);    // by half a pixel; the difference is b - a
    bool load(u32 fileID);
    static bool loadFile(u32 fileID);

    void draw(const Vec3& position, const Vec2* corners, const Vec2* cornersEnd, const fx32* lengths, CurvePoint* points,
              fx32 start);
    CurvePoint* makePoints(const Vec2* corners, const Vec2* cornersEnd, const fx32* lengths, CurvePoint* points, fx32 start);
};
CHECK_SIZEOF(CurveStrip, 0xA8);

struct VinePoint {
    Vec2 position;
    fx32 place;                     // pixels from the start
    u8 part;                        // VineStrip::Part

    VinePoint() {}
    ~VinePoint() {}
};
CHECK_SIZEOF(VinePoint, 0x14);

class VineStrip {
public:
    enum Part { PART_START, PART_MIDDLE, PART_END, PART_COUNT };
    enum { PIECE_POINTS = 8 };

    Texture texture;
    TextureInfo infos[PART_COUNT];
    Vec2 curve[PIECE_POINTS + 1];
    fx32 curveLengths[PIECE_POINTS];

    // Here lengths are half as long, and so is length, that of the whole vine.
    void draw(const Vec3& position, const Vec2* corners, const Vec2* cornersEnd, const fx32* lengths, VinePoint* points,
              fx32 length);
    VinePoint* splitParts(VinePoint* points, VinePoint* end, fx32 length);
    void makeRoom(VinePoint* point, VinePoint* end);    // moves it and those after it by one
    VinePoint* makePoints(const Vec2* corners, const Vec2* cornersEnd, const fx32* lengths, VinePoint* points);
    // Adds a point unless it is where the last one is; returns where the next one goes.
    VinePoint* addPoint(VinePoint* point, const Vec2& position, VinePoint** last, fx32 place);
    s32 isApart(const Vec2& a, Vec2& b);             // by half a pixel
    void drawPoints(const Vec3& position, VinePoint* points, const VinePoint* end);
    void setup();
    bool load();
    static void loadFile();

    static const fx32 partTextureY[PART_COUNT];
};
CHECK_SIZEOF(VineStrip, 0xAC);

// A rope or a vine that hangs from its first node, through all others.
class HangingRopeStrip {
public:
    enum { NODE_COUNT = 4, POINT_COUNT = 25 };

    CurveStrip strip;
    CurvePoint points[POINT_COUNT];
    Vec2 nodes[NODE_COUNT];
    Vec2 corners[NODE_COUNT + 1];
    fx32 nodeLengths[NODE_COUNT - 1];
    fx32 lengths[NODE_COUNT];

    void draw(const Vec3& position, s32 nodeCount);
    void setup(s8 halfWidth, fx32 textureWidth);
    Vec2* makeCorners(s32 nodeCount);
    void makeLengths(s32 nodeCount);
};
CHECK_SIZEOF(HangingRopeStrip, 0x2C0);

class HangingVineStrip {
public:
    enum { NODE_COUNT = 4, POINT_COUNT = 27 };

    VineStrip strip;
    VinePoint points[POINT_COUNT];
    Vec2 nodes[NODE_COUNT];
    Vec2 corners[NODE_COUNT + 1];
    fx32 nodeLengths[NODE_COUNT - 1];
    fx32 lengths[NODE_COUNT];

    void draw(const Vec3& position, fx32 length, s32 nodeCount);
    void setup();
    Vec2* makeCorners(s32 nodeCount);
    void makeLengths(s32 nodeCount);
};
CHECK_SIZEOF(HangingVineStrip, 0x350);
