// ov010
#include "Graphics/TextureHelper.hpp"
#include "Nitro/Gx.hpp"

#define TEXPARAM_KEEP 0x3FF0FFFF        // all but how it repeats and how the coordinates are made
#define TEXPLTT_MASK 0x1FFF

#define OPAQUE 31

Vec3 TextureHelper::vertexScale(FX32(64), FX32(64), FX32(64));

void TextureHelper::bindTexture(const TextureInfo& info)
{
    G3_TexImageParam(info.textureParams);
    G3_TexPlttBase(info.paletteParams);
}

void TextureHelper::beginRender(const Vec3& translation, const Vec3& scale)
{
    G3_Translate(translation.x, translation.y, translation.z);
    G3_Scale(scale.x, scale.y, scale.z);
    setDefaultColor();
    G3_PolygonAttr(0, GX_POLYGONMODE_MODULATE, GX_CULL_BACK, 0, OPAQUE, 0);
    setTextureIndentity();
}

void TextureHelper::beginRender(const Vec3& translation, const Vec3& scale, u16 rotationZ)
{
    G3_Translate(translation.x, translation.y, translation.z);
    G3_Scale(scale.x, scale.y, scale.z);
    rotateZ(rotationZ);
    setDefaultColor();
    G3_PolygonAttr(0, GX_POLYGONMODE_MODULATE, GX_CULL_BACK, 0, OPAQUE, 0);
    setTextureIndentity();
}

void TextureHelper::beginRenderNoCulling(const Vec3& translation, const Vec3& scale, u16 rotationZ)
{
    G3_Translate(translation.x, translation.y, translation.z);
    G3_Scale(scale.x, scale.y, scale.z);
    rotateZ(rotationZ);
    setDefaultColor();
    G3_PolygonAttr(0, GX_POLYGONMODE_MODULATE, GX_CULL_NONE, 0, OPAQUE, 0);
    setTextureIndentity();
}

void TextureHelper::setTextureIndentity()
{
    G3_MtxMode(GX_MTXMODE_TEXTURE);
    G3_Identity();
    G3_MtxMode(GX_MTXMODE_POSITION_VECTOR);
}

void TextureHelper::setDefaultColor()
{
    G3_MaterialColorDiffAmb(GX_COLOR_WHITE, 0, true);
    G3_MaterialColorSpecEmi(0, 0, false);
}

void TextureHelper::rotateZ(u16 angle)
{
    G3_RotZ(FX_Sin(angle), FX_Cos(angle));
}

TextureInfo* TextureHelper::setupTextures(Texture& texture, TextureInfo* info, u32 texParam, u32 beginID, u32 endID)
{
    for (u32 id = beginID; id < endID; id++) {
        setupTexture(texture, *info, texParam, id, id);
        info++;
    }
    return info;
}

void TextureHelper::setupTexture(Texture& texture, TextureInfo& info, u32 texParam, u32 texID, u32 palID)
{
    info.textureParams = getTextureParams(texture, texID) | texParam;
    info.paletteParams = getPaletteParams(texture, palID);
}

u32 TextureHelper::getPaletteParams(Texture& texture, u32 palID)
{
    u32 params;
    texture.getPaletteParams(params, palID);
    return params & TEXPLTT_MASK;
}

u32 TextureHelper::getTextureParams(Texture& texture, u32 texID)
{
    u32 params;
    texture.getTextureParams(params, texID);
    return params & TEXPARAM_KEEP;
}
