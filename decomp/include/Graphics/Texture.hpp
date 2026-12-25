#pragma once

#include "Nitro/G3d.hpp"

namespace G3D {

void initialize();
void shutdown();

// What G3_TexImageParam and G3_TexPlttBase take to draw with a texture of a file, wherever it was loaded to.
bool getTextureParams(NNSG3dResTex* texture, u32 textureID, u32& params);
bool getPaletteParams(NNSG3dResTex* texture, u32 paletteID, u32& params);

}

// The textures of a file.
class Texture {
public:
    NNSG3dResTex* texture;

    Texture();
    virtual ~Texture();

    bool load(void* file);
    bool getTextureParams(u32& params, u32 textureID);
    bool getPaletteParams(u32& params, u32 paletteID);
};
CHECK_SIZEOF(Texture, 8);
