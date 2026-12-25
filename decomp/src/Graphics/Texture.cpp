#include "Graphics/Texture.hpp"

bool Texture::getPaletteParams(u32& params, u32 paletteID)
{
    return G3D::getPaletteParams(texture, paletteID, params);
}

bool Texture::getTextureParams(u32& params, u32 textureID)
{
    return G3D::getTextureParams(texture, textureID, params);
}

bool Texture::load(void* file)
{
    if (file == NULL)
        return false;
    texture = NNS_G3dGetTex(file);
    return texture != NULL;
}

Texture::~Texture()
{
}

Texture::Texture()
{
}
