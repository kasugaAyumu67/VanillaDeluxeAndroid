#pragma once

#include "Math/Vec.hpp"

// A strip of quads with one texture, drawn from arrays: two points for each edge between quads. What to draw is set in
// these variables first.
namespace QuadStrip {

struct Vertex {
    fx16 x;
    fx16 y;
};

extern const Vertex* vertices;
extern const u32* texCoords;        // s | t << 16, with 4 binary places
extern u32 texImageParam;
extern s32 vertexCount;             // an even number, 4 or more
extern u32 texPlttBase;
extern Vec3 scale;

void draw();                        // with the matrix and material as they are
void draw(const Vec3& position);    // unlit, seen from both sides, scaled by scale

}
