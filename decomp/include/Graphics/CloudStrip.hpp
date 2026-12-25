#pragma once

#include "Graphics/Texture.hpp"
#include "Math/Vec.hpp"

// A layer of clouds along a curve: a textured strip with two ends.
class CloudStrip {
public:
    enum { PIECE_POINTS = 4 };              // of the curve for each corner

    Texture texture;
    u32 middleParams;                       // for G3_TexImageParam
    u32 leftParams;
    u32 rightParams;
    u32 paletteParams;

    // points: room for the curve, PIECE_POINTS for each corner but the last two, and one more.
    void draw(const Vec3& position, const Vec2* corners, const Vec2* cornersEnd, Vec2* points);
    void setup();
    bool load();

    static void loadFile();
};
CHECK_SIZEOF(CloudStrip, 0x18);
