#pragma once

#include "Graphics/Texture.hpp"
#include "Graphics/TileGrid.hpp"
#include "Math/Vec.hpp"

// For what gets drawn right away as a few textured squares.
namespace TextureHelper {

// The textures from beginID to endID, each with the palette of the same number. texParam is for the picture's repeats and
// so on: bits of G3_TexImageParam. Returns what is behind the last one.
TextureInfo* setupTextures(Texture& texture, TextureInfo* info, u32 texParam, u32 beginID, u32 endID);
void setupTexture(Texture& texture, TextureInfo& info, u32 texParam, u32 texID, u32 palID);
u32 getTextureParams(Texture& texture, u32 texID);
u32 getPaletteParams(Texture& texture, u32 palID);

// Before the squares: where, how large, white without light.
void beginRender(const Vec3& translation, const Vec3& scale);
void beginRender(const Vec3& translation, const Vec3& scale, u16 rotationZ);
void beginRenderNoCulling(const Vec3& translation, const Vec3& scale, u16 rotationZ);   // the back is drawn too
void bindTexture(const TextureInfo& info);
void rotateZ(u16 angle);
void setDefaultColor();
void setTextureIndentity();

extern Vec3 vertexScale;                // most use this for the scale: vertices are in units of 64 pixels then

}
