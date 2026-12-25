// ov008
#include "WorldMap/WorldCamera.hpp"
#include "Game/Game.hpp"
#include "Graphics/GFX.hpp"
#include "Math/Matrix.hpp"
#include "Nitro/G3d.hpp"
#include "System/Input.hpp"

#define FOV_SINE FX32(0.173583984375)       // half of it: 10 degrees
#define FOV_COSINE FX32(0.98486328125)

WorldCamera::StateFunction WorldCamera::updateFunctions[STATE_COUNT] = {
    &WorldCamera::state0
};

WorldCamera::StateFunction WorldCamera::beginFunctions[STATE_COUNT] = {
    &WorldCamera::enterState0
};

const ObjectProfile WorldCamera::profile = { WorldCamera::construct, 0x13E, 1 };

WorldCamera::~WorldCamera()
{
}

void WorldCamera::updateState()
{
    if (stateChanged) {
        (this->*beginFunctions[state])();
        stateChanged = false;
    }
    (this->*update)();
}

void WorldCamera::setState(u32 newState)
{
    state = newState;
    update = updateFunctions[newState];
    stateChanged = true;
}

void WorldCamera::state0()
{
}

void WorldCamera::enterState0()
{
}

s32 WorldCamera::onUpdate()
{
    NNS_G3dGeFlushBuffer();
    updateState();

    u16 held = Input::getHeldKeys(Input::localConsoleID);
    if (held & (PAD_BUTTON_L | PAD_BUTTON_R)) {
        // L: one step for each time a key is pressed.
        u16 keys = held & PAD_BUTTON_L ? Input::getPressedKeys(Input::localConsoleID) : held;
        if (keys & PAD_KEY_DOWN)
            pitch -= 0x100;
        else if (keys & PAD_KEY_UP)
            pitch += 0x100;
        if (keys & PAD_BUTTON_X)
            distance -= FX32(1);
        else if (keys & PAD_BUTTON_Y)
            distance += FX32(1);
    }

    Vec3 center(0, 0, 0);
    target = center;
    Vec3 eye(0, 0, distance);
    rotation.x = pitch;
    rotation.y = 0;
    rotation.z = 0;
    MTX::setRotation(Game::modelMatrix, rotation.x, rotation.y, rotation.z);
    MTX_MultVec43(&eye, &Game::modelMatrix, &eye);
    VEC_Add(&eye, &center, &eye);
    position = eye;

    G3i_PerspectiveW_(FOV_SINE, FOV_COSINE, FX32(4.0 / 3), FX32(1), FX32(2048), FX32(1), true, NULL);
    NNS_G3dGlbPerspectiveW(FOV_SINE, FOV_COSINE, FX32(4.0 / 3), FX32(1), FX32(2048), FX32(1));
    return 1;
}

s32 WorldCamera::onRender()
{
    NNS_G3dGeFlushBuffer();
    G3i_LookAt_(&position, &up, &target, true, &viewMatrix);
    NNS_G3dGlbLookAt(&position, &up, &target);
    return PerspView::onRender();
}

s32 WorldCamera::onCreate()
{
    GFX::cameraScale = FX32(1);
    MTX_Identity43_(&GFX::cameraRotation);
    up.x = 0;
    up.y = FX32(1);
    up.z = 0;
    rotation.x = 0;
    rotation.y = 0;
    rotation.z = 0;
    target.x = 0;
    target.y = 0;
    target.z = 0;
    position.x = 0;
    position.y = FX32(64);
    position.z = FX32(256);

    Vec3 light(FX32(-1), FX32(-0.2265625), FX32(-1));
    for (s32 i = 0; i < 4; i++) {
        GFX::setLightVector(i, light);
        GFX::lightColors[i] = GX_COLOR_WHITE;
    }
    NNS_G3dGlbLightVector(0, light.x, light.y, light.z);
    NNS_G3dGlbLightVector(1, light.x, light.y, light.z);
    NNS_G3dGlbLightVector(2, light.x, light.y, light.z);
    NNS_G3dGlbLightVector(3, light.x, light.y, light.z);
    NNS_G3dGlbLightColor(0, GX_COLOR_WHITE);
    NNS_G3dGlbLightColor(1, GX_COLOR_WHITE);
    NNS_G3dGlbLightColor(2, GX_COLOR_WHITE);
    NNS_G3dGlbLightColor(3, GX_COLOR_WHITE);
    NNS_G3dGlbMaterialColorDiffAmb(GX_RGB(20, 10, 10), GX_RGB(6, 6, 6), false);
    NNS_G3dGlbMaterialColorSpecEmi(GX_RGB(10, 16, 0), GX_RGB(6, 6, 14), false);
    NNS_G3dGlbPolygonAttr(0, GX_POLYGONMODE_MODULATE, GX_CULL_BACK, 0, 28, GX_POLYGON_ATTR_MISC_XLU_DEPTH_UPDATE);
    GFX::sortMode = GX_SORTMODE_AUTO;
    GFX::bufferMode = GX_BUFFERMODE_W;
    distance = FX32(275);
    pitch = -0xB00;
    setState(0);
    onUpdate();
    return 1;
}

Object* WorldCamera::construct()
{
    return new WorldCamera;
}

PerspView::~PerspView()
{
}
