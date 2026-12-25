#pragma once

#include "Graphics/Texture.hpp"
#include "Graphics/TileGrid.hpp"
#include "Math/Vec.hpp"

// A tightrope, bent where players stand on it: a textured strip along a curve.
class TightropeStrip {
public:
    enum Shape {
        HIDDEN,
        BENT_AT_ONE,                // at the second corner, from end to end
        BENT_AT_ONE_NEAR,           // straight up to the middle of its two parts
        BENT_AT_TWO                 // at the second and the third corner
    };
    enum { CORNER_COUNT = 4, POINT_COUNT = 15 };

    Texture texture;
    TextureInfo info;
    Vec2 corners[CORNER_COUNT];     // from the strip's position; the first and the last one are the ends
    Vec2 points[POINT_COUNT];       // the upper edge
    fx32 heights[POINT_COUNT];      // from there down to the lower edge
    Vec2* pointsEnd;
    u8 shape;                       // Shape

    void draw(const Vec3& position);
    void setup();
    void updateCurve();
    void limitHeights();            // where it is steep the lower edge would cross itself
    void updateHeights();
    fx32 getHeight(fx32 x, fx32 y); // of a piece that goes that far to the side and up
    bool load();

    static bool loadFile();
};
CHECK_SIZEOF(TightropeStrip, 0x138);
