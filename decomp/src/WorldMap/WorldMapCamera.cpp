// ov008
#include "WorldMap/WorldMapCamera.hpp"
#include "Game/Game.hpp"
#include "Graphics/GFX.hpp"
#include "Math/Math.hpp"
#include "Math/Matrix.hpp"
#include "Net/Net.hpp"
#include "Nitro/G3d.hpp"
#include "Sound/SND.hpp"
#include "WorldMap/WorldMap.hpp"
#ifdef NSMB_PC
#include "PC/View.hpp"
#endif

#ifdef NSMB_PC
#define ASPECT_RATIO PC_value(PC_MAP_ASPECT)
#else
#define ASPECT_RATIO FX32(4.0 / 3)
#endif
#define NEAR_PLANE FX32(1)
#define FAR_PLANE FX32(2048)

#define ZOOM_SPEED FX32(0.125)
#define ZOOM_MIN_STEP FX32(0.125)

WorldMapCamera::StateFunction WorldMapCamera::beginFunctions[STATE_COUNT] = {
    &WorldMapCamera::beginFollow,
    &WorldMapCamera::beginZoom
};

WorldMapCamera::StateFunction WorldMapCamera::updateFunctions[STATE_COUNT] = {
    &WorldMapCamera::updateFollow,
    &WorldMapCamera::updateZoom
};

const ObjectProfile WorldMapCamera::profile = { WorldMapCamera::construct, 0x142, 2 };

const WorldMapCamera::ShakeDirection WorldMapCamera::shakeDirections[8] = {
    { 0, 1 }, { 1, 1 }, { 1, 0 }, { 1, -1 }, { 0, -1 }, { -1, -1 }, { -1, 0 }, { -1, 1 }
};

const fx32 WorldMapCamera::sineTable[450] = {
    0, 71, 143, 214, 286, 357, 428, 499, 570, 641, 711, 782, 852, 921, 991,
    1060, 1129, 1198, 1266, 1334, 1401, 1468, 1534, 1600, 1666, 1731, 1796, 1860, 1923, 1986,
    2048, 2110, 2171, 2231, 2290, 2349, 2408, 2465, 2522, 2578, 2633, 2687, 2741, 2793, 2845,
    2896, 2946, 2996, 3044, 3091, 3138, 3183, 3228, 3271, 3314, 3355, 3396, 3435, 3474, 3511,
    3547, 3582, 3617, 3650, 3681, 3712, 3742, 3770, 3798, 3824, 3849, 3873, 3896, 3917, 3937,
    3956, 3974, 3991, 4006, 4021, 4034, 4046, 4056, 4065, 4074, 4080, 4086, 4090, 4094, 4095,
    4096, 4095, 4094, 4090, 4086, 4080, 4074, 4065, 4056, 4046, 4034, 4021, 4006, 3991, 3974,
    3956, 3937, 3917, 3896, 3873, 3849, 3824, 3798, 3770, 3742, 3712, 3681, 3650, 3617, 3582,
    3547, 3511, 3474, 3435, 3396, 3355, 3314, 3271, 3228, 3183, 3138, 3091, 3044, 2996, 2946,
    2896, 2845, 2793, 2741, 2687, 2633, 2578, 2522, 2465, 2408, 2349, 2290, 2231, 2171, 2110,
    2048, 1986, 1923, 1860, 1796, 1731, 1666, 1600, 1534, 1468, 1401, 1334, 1266, 1198, 1129,
    1060, 991, 921, 852, 782, 711, 641, 570, 499, 428, 357, 286, 214, 143, 71,
    0, -71, -143, -214, -286, -357, -428, -499, -570, -641, -711, -782, -852, -921, -991,
    -1060, -1129, -1198, -1266, -1334, -1401, -1468, -1534, -1600, -1666, -1731, -1796, -1860, -1923, -1986,
    -2048, -2110, -2171, -2231, -2290, -2349, -2408, -2465, -2522, -2578, -2633, -2687, -2741, -2793, -2845,
    -2896, -2946, -2996, -3044, -3091, -3138, -3183, -3228, -3271, -3314, -3355, -3396, -3435, -3474, -3511,
    -3547, -3582, -3617, -3650, -3681, -3712, -3742, -3770, -3798, -3824, -3849, -3873, -3896, -3917, -3937,
    -3956, -3974, -3991, -4006, -4021, -4034, -4046, -4056, -4065, -4074, -4080, -4086, -4090, -4094, -4095,
    -4096, -4095, -4094, -4090, -4086, -4080, -4074, -4065, -4056, -4046, -4034, -4021, -4006, -3991, -3974,
    -3956, -3937, -3917, -3896, -3873, -3849, -3824, -3798, -3770, -3742, -3712, -3681, -3650, -3617, -3582,
    -3547, -3511, -3474, -3435, -3396, -3355, -3314, -3271, -3228, -3183, -3138, -3091, -3044, -2996, -2946,
    -2896, -2845, -2793, -2741, -2687, -2633, -2578, -2522, -2465, -2408, -2349, -2290, -2231, -2171, -2110,
    -2048, -1986, -1923, -1860, -1796, -1731, -1666, -1600, -1534, -1468, -1401, -1334, -1266, -1198, -1129,
    -1060, -991, -921, -852, -782, -711, -641, -570, -499, -428, -357, -286, -214, -143, -71,
    0, 71, 143, 214, 286, 357, 428, 499, 570, 641, 711, 782, 852, 921, 991,
    1060, 1129, 1198, 1266, 1334, 1401, 1468, 1534, 1600, 1666, 1731, 1796, 1860, 1923, 1986,
    2048, 2110, 2171, 2231, 2290, 2349, 2408, 2465, 2522, 2578, 2633, 2687, 2741, 2793, 2845,
    2896, 2946, 2996, 3044, 3091, 3138, 3183, 3228, 3271, 3314, 3355, 3396, 3435, 3474, 3511,
    3547, 3582, 3617, 3650, 3681, 3712, 3742, 3770, 3798, 3824, 3849, 3873, 3896, 3917, 3937,
    3956, 3974, 3991, 4006, 4021, 4034, 4046, 4056, 4065, 4074, 4080, 4086, 4090, 4094, 4095
};

WorldMapCamera::~WorldMapCamera()
{
}

void WorldMapCamera::updateState()
{
    if (stateChanged) {
        (this->*beginFunctions[state])();
        stateChanged = false;
    }
    (this->*update)();
}

void WorldMapCamera::setState(u32 newState)
{
    state = newState;
    update = updateFunctions[newState];
    stateChanged = true;
}

void WorldMapCamera::updateZoom()
{
    u32 world = Save::mainSave.currentWorld;
    Vec3 target;
    target.y = WorldMap::getCameraHeight(world, zoomedOut);
    target.z = WorldMap::getCameraDistance(world, zoomedOut);
    target.x = WorldMap::getCameraTilt(world, zoomedOut);
    fx32 viewLeft = Math::lerp(view, target, ZOOM_SPEED, FX32(256), ZOOM_MIN_STEP);
    fx32 fovLeft = Math::lerpFx32(halfFov, WorldMap::getCameraFov(world, zoomedOut), ZOOM_SPEED, FX32(1), FX32(1));
    if (zoomedOut) {
        target.x = 0;
        target.y = 0;
        target.z = 0;
    } else {
        target.x = WorldMap::cameraFocus.x;
        target.y = WorldMap::cameraFocus.y;
        target.z = WorldMap::cameraFocus.z;
    }
    fx32 focusLeft = Math::lerp(focus, target, ZOOM_SPEED, FX32(256), ZOOM_MIN_STEP);
    stateTimer++;
    if (viewLeft == 0 && fovLeft == 0 && focusLeft == 0) {
        WorldMap::playerCanAct = true;
        setState(STATE_FOLLOW);
    }
}

void WorldMapCamera::beginZoom()
{
    zoomedOut ^= 1;
    if (zoomedOut)
        SND::playSFX(0x2E);
    else
        SND::playSFX(0x2F);
    stateTimer = 0;
}

void WorldMapCamera::updateFollow()
{
    if (!zoomedOut) {
        focus.x = WorldMap::cameraFocus.x;
        focus.y = WorldMap::cameraFocus.y;
        focus.z = WorldMap::cameraFocus.z;
    }
}

void WorldMapCamera::beginFollow()
{
}

s32 WorldMapCamera::onUpdate()
{
    NNS_G3dGeFlushBuffer();
    updateState();

#ifdef NSMB_PC          // a wide screen sees further to the sides, so the camera stays further inside
    fx32 margin = PC_mapCameraMargin(&position, &target, halfFov);
    fx32 leftLimit = this->leftLimit + margin;
    fx32 rightLimit = this->rightLimit - margin;
    if (leftLimit > rightLimit)
        leftLimit = rightLimit = ((fx64)this->leftLimit + this->rightLimit) / 2;
#endif
    fx32 x = focus.x;
    bool scrolls = WorldMap::cameraScrolls;
    if (x <= leftLimit) {
        x = leftLimit;
        scrolls = false;
    } else if (x >= rightLimit) {
        x = rightLimit;
        scrolls = false;
    }
    if (scrolls)
        SND::playSFXContinuous(0xEC);
    WorldMap::cameraX = x;

    rotation.x = view.x >> 4;
    fx32 distance = FX_Mul(view.z, WorldMap::cameraZoom);
    Vec3 eye(x, focus.y, focus.z + distance);
    MTX::setRotationX(Game::modelMatrix, rotation.x);
    MTX_MultVec43(&eye, &Game::modelMatrix, &eye);
    if (!(WorldMap::worldFlags & WorldInfo::WORLD_CAMERA_UP_FIXED)) {
        if (eye.z >= 0) {
            up.x = 0;
            up.y = FX32(1);
            up.z = 0;
        } else {
            up.x = 0;
            up.y = -FX32(1);
            up.z = 0;
        }
    }

    Vec3 center(x, focus.y + view.y, focus.z);
    eye.x = 0;
    eye.y = 0;
    eye.z = distance;
    MTX::setRotationY(Game::modelMatrix, rotation.y);
    MTX::rotateX(Game::modelMatrix, rotation.x);
    MTX_MultVec43(&eye, &Game::modelMatrix, &eye);
    GFX::cameraRotation = Game::modelMatrix;
    VEC_Add(&eye, &center, &eye);
    Vec3 shake;
    fx32 shakeAmount = WorldMap::cameraShake;
    if (shakeAmount != 0) {
        const ShakeDirection& direction = shakeDirections[(Net::getRandom() & 0x7FFF) >> 12];
        shake.x = shakeAmount * direction.x;
        shake.y = shakeAmount * direction.y;
        shake.z = 0;
        MTX_MultVec43(&shake, &Game::modelMatrix, &shake);
        VEC_Add(&center, &shake, &center);
        VEC_Add(&eye, &shake, &eye);
    }
    target.x = center.x;
    target.y = center.y;
    target.z = center.z;
    position.x = eye.x;
    position.y = eye.y;
    position.z = eye.z;

    s32 angle = halfFov >> 12;
    G3i_PerspectiveW_(sineTable[angle], sineTable[(angle + 90) % 360], ASPECT_RATIO, NEAR_PLANE, FAR_PLANE,
        FX32(1), true, NULL);
    NNS_G3dGlbPerspectiveW(sineTable[angle], sineTable[(angle + 90) % 360], ASPECT_RATIO, NEAR_PLANE, FAR_PLANE,
        FX32(1));
    return true;
}

s32 WorldMapCamera::onRender()
{
    NNS_G3dGeFlushBuffer();
    G3i_LookAt_(&position, &up, &target, true, &viewMatrix);
    NNS_G3dGlbLookAt(&position, &up, &target);
    return PerspView::onRender();
}

s32 WorldMapCamera::onCreate()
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
    position.y = 0;
    position.z = FX32(512);

    zoomedOut = false;
    u32 world = Save::mainSave.currentWorld;
    view.y = WorldMap::getCameraHeight(world, zoomedOut);
    view.z = WorldMap::getCameraDistance(world, zoomedOut);
    view.x = WorldMap::getCameraTilt(world, zoomedOut);
    halfFov = WorldMap::getCameraFov(world, zoomedOut);
    leftLimit = WorldMap::getLeftLimit(world);
    rightLimit = WorldMap::getRightLimit(world);

    light.x = WorldMap::getLightX(world);
    light.y = WorldMap::getLightY(world);
    light.z = WorldMap::getLightZ(world);
    for (s32 i = 0; i < 4; i++) {
        GFX::setLightVector(i, light);
        GFX::lightColors[i] = GX_RGB(31, 31, 31);
    }
    NNS_G3dGlbLightVector(0, light.x, light.y, light.z);
    NNS_G3dGlbLightVector(1, light.x, light.y, light.z);
    NNS_G3dGlbLightVector(2, light.x, light.y, light.z);
    NNS_G3dGlbLightVector(3, light.x, light.y, light.z);
    NNS_G3dGlbLightColor(0, GX_RGB(31, 31, 31));
    NNS_G3dGlbLightColor(1, GX_RGB(31, 31, 31));
    NNS_G3dGlbLightColor(2, GX_RGB(31, 31, 31));
    NNS_G3dGlbLightColor(3, GX_RGB(31, 31, 31));
    NNS_G3dGlbMaterialColorDiffAmb(GX_RGB(20, 10, 10), GX_RGB(6, 6, 6), false);
    NNS_G3dGlbMaterialColorSpecEmi(GX_RGB(10, 16, 0), GX_RGB(6, 6, 14), false);
    NNS_G3dGlbPolygonAttr(0, GX_POLYGONMODE_MODULATE, GX_CULL_BACK, 0, 28, GX_POLYGON_ATTR_MISC_XLU_DEPTH_UPDATE);
    GFX::sortMode = GX_SORTMODE_MANUAL;
    GFX::bufferMode = GX_BUFFERMODE_W;
    setState(STATE_FOLLOW);
    onUpdate();
    return true;
}

Object* WorldMapCamera::construct()
{
    return new WorldMapCamera;
}
