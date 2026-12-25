// ov008
#include "Ending/EndingCamera.hpp"
#include "Game/Game.hpp"
#include "Graphics/GFX.hpp"
#include "Nitro/G3d.hpp"

const ObjectProfile EndingCamera::profile = { EndingCamera::construct, 0x144, 4 };

EndingCamera::StateFunction EndingCamera::stateFunctions[STATE_COUNT] = {
    &EndingCamera::slideshowState
};

EndingCamera::StateFunction EndingCamera::enterFunctions[STATE_COUNT] = {
    &EndingCamera::enterSlideshowState
};

EndingCamera::~EndingCamera()
{
}

void EndingCamera::setOrtho(fx32 top, fx32 bottom, fx32 left, fx32 right)
{
    G3i_OrthoW_(top, bottom, left, right, FX32(1), FX32(2048), FX32(128), true, NULL);
    NNS_G3dGlbOrthoW(top, bottom, left, right, FX32(1), FX32(2048), FX32(128));
}

Vec3 EndingCamera::setVector(fx32 x, fx32 y, fx32 z)
{
    return Vec3(x, y, z);
}

void EndingCamera::callState()
{
    if (stateChanged) {
        (this->*enterFunctions[stateID])();
        stateChanged = false;
    }
    (this->*updateFunction)();
}

void EndingCamera::setState(u32 newState)
{
    stateID = newState;
    updateFunction = stateFunctions[newState];
    stateChanged = true;
}

void EndingCamera::slideshowState()
{
    Vec3 center = setVector(0, FX32(-192), 0);
    target = center;
    Vec3 eye(center.x, center.y, center.z + FX32(1024));
    position = eye;
    setOrtho(FX32(192), 0, 0, FX32(256));
}

void EndingCamera::enterSlideshowState()
{
}

s32 EndingCamera::onUpdate()
{
    NNS_G3dGeFlushBuffer();
    callState();
    return 1;
}

s32 EndingCamera::onRender()
{
    NNS_G3dGeFlushBuffer();
    G3i_LookAt_(&position, &up, &target, true, &viewMatrix);
    NNS_G3dGlbLookAt(&position, &up, &target);
    return PerspView::onRender();
}

s32 EndingCamera::onCreate()
{
    GFX::cameraScale = FX32(1);
    MTX_Identity43_(&GFX::cameraRotation);
    up.x = 0;
    up.y = FX32(1);
    up.z = 0;
    rotation.x = 0;
    rotation.y = 0;
    rotation.z = 0;

    Vec3 light(0, FX32(-1), FX32(-1));
    light.normalize();              // does nothing: it returns the vector
    for (s32 i = 0; i < 4; i++) {
        GFX::setLightVector(i, light);
        GFX::lightColors[i] = GX_COLOR_WHITE;
    }
    NNS_G3dGlbLightVector(0, light.x, light.y, light.z);
    NNS_G3dGlbLightColor(0, GX_COLOR_WHITE);
    NNS_G3dGlbMaterialColorDiffAmb(GX_RGB(20, 10, 10), GX_RGB(6, 6, 6), false);
    NNS_G3dGlbMaterialColorSpecEmi(GX_RGB(10, 16, 0), GX_RGB(6, 6, 14), false);
    NNS_G3dGlbPolygonAttr(0, GX_POLYGONMODE_MODULATE, GX_CULL_BACK, 0, 28, GX_POLYGON_ATTR_MISC_XLU_DEPTH_UPDATE);
    GFX::sortMode = GX_SORTMODE_MANUAL;
    GFX::bufferMode = GX_BUFFERMODE_Z;
    setState(SLIDESHOW);
    onUpdate();
    return 1;
}

Object* EndingCamera::construct()
{
    return new EndingCamera;
}
