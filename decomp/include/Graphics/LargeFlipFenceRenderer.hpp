#pragma once

#include "Graphics/Texture.hpp"
#include "Graphics/TileGrid.hpp"
#include "Math/Vec.hpp"

// A large panel that turns around its upright middle, with perspective: the pictures of the stage have none by themselves.
class LargeFlipFenceRenderer {
public:
    struct VertexPair {
        VecFx16 top;
        VecFx16 bottom;
    };
    CHECK_SIZEOF(VertexPair, 0xC);

    enum { PAIR_COUNT = 3 };        // left edge, middle, right edge

    Texture texture;
    VertexPair vertices[PAIR_COUNT];
    TextureInfo textureInfo;
    u16 rotation;

    static void loadTexture();
    bool setupTexture();
    void init(u16 rotation);
    void computeVertices();                                         // after rotation has changed
    void render(const Vec3& position);
    void transformPosition(const Vec3& position, Vec3& out) const;  // where something on the panel is seen, from its middle
};
CHECK_SIZEOF(LargeFlipFenceRenderer, 0x38);
