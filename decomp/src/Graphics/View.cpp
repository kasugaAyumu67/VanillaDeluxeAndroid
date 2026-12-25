// ov000
#include "Graphics/View.hpp"
#include "Graphics/GFX.hpp"
#include "Nitro/G3d.hpp"

Vec3 GFX::lightVectors[4];

const GFX::Lighting GFX::lightingTable[LIGHTING_COUNT] = {
    { 0, FX32(-1), FX32(-1), GX_COLOR_WHITE, GX_COLOR_WHITE, GX_RGB(6, 6, 6), GX_RGB(10, 9, 8) },
    { FX32(-0.1875), FX32(0.625), FX32(-1), GX_RGB(27, 31, 31), GX_COLOR_WHITE, GX_RGB(6, 6, 6), GX_RGB(10, 9, 8) },
    { 0, FX32(1), FX32(-1), GX_COLOR_WHITE, GX_COLOR_WHITE, GX_RGB(6, 6, 6), GX_RGB(10, 9, 8) },
    { FX32(-1), FX32(-5.875), FX32(-3), GX_COLOR_WHITE, GX_COLOR_WHITE, GX_RGB(6, 6, 6), GX_RGB(10, 9, 8) },
    { FX32(1), FX32(7), FX32(-4), GX_COLOR_WHITE, GX_COLOR_WHITE, GX_RGB(15, 6, 6), GX_RGB(19, 16, 0) },
    { FX32(-0.375), FX32(-0.1875), FX32(-1), GX_COLOR_WHITE, GX_COLOR_WHITE, GX_RGB(6, 6, 6), GX_RGB(10, 9, 8) }
};

u16 GFX::ambientColor;
u16 GFX::diffuseColor;
u16 GFX::emissionColor;
View* GFX::camera;
fx32 GFX::cameraScale;
u16 GFX::lightColors[4];
MtxFx43 GFX::cameraRotation;

View::~View()
{
}

s32 View::onRender()
{
    GFX::setViewMatrix(viewMatrix);
    return true;
}

void GFX::updateGlbMaterial()
{
    NNS_G3dGlbMaterialColorDiffAmb(diffuseColor, ambientColor, false);
    NNS_G3dGlbMaterialColorSpecEmi(GX_RGB(10, 16, 0), emissionColor, false);
}

void GFX::setLighting(u32 type)
{
    if (type >= LIGHTING_COUNT)
        type = 0;
    const Lighting& lighting = lightingTable[type];
    Vec3 direction(lighting.directionX, lighting.directionY, lighting.directionZ);
    direction.normalize();
    NNS_G3dGlbLightVector(0, direction.x, direction.y, direction.z);
    NNS_G3dGlbLightColor(0, lighting.light);
    setLightVector(0, direction);
    lightColors[0] = lighting.light;
    diffuseColor = lighting.diffuse;
    ambientColor = lighting.ambient;
    emissionColor = lighting.emission;
    updateGlbMaterial();
}

void GFX::setLightVector(s32 light, Vec3 direction)
{
    direction.normalize();
    lightVectors[light] = direction;
}
