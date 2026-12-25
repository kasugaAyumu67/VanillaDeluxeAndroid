// ov010
#include "Game/StageCamera.hpp"
#include "Game/Game.hpp"
#include "Game/Stage.hpp"
#include "Game/StageView.hpp"
#include "Graphics/GFX.hpp"
#include "Math/Math.hpp"
#include "Math/Matrix.hpp"
#include "Nitro/G3d.hpp"
#include "Player/Player.hpp"

#define DISTANCE FX32(1024)             // from what it looks at
#define CLOSE_UP_SPEED FX32(0.06640625)
#define SCREEN_HALF_WIDTH FX32(128)
#define NEAR FX32(1)
#define FAR FX32(2048)
#define SCALE_W FX32(128)

u32 StageCamera::unk02129320;
u32 StageCamera::unk02129324;

StageCamera::StateFunction StageCamera::beginFunctions[STATE_COUNT] = {
    &StageCamera::beginScroll,
    &StageCamera::beginCloseUp
};

StageCamera::StateFunction StageCamera::updateFunctions[STATE_COUNT] = {
    &StageCamera::updateScroll,
    &StageCamera::updateCloseUp
};

const ObjectProfile StageCamera::profile = { StageCamera::construct, 0x13C, 0 };

const StageCamera::CloseUp StageCamera::closeUps[4] = {
    { 0x25555, FX32(21), -0xF00, 0x38 },
    { 0x25555, FX32(21), -0xF00, 0x38 },
    { 0x2E555, FX32(28), -0xF00, 0x2E },
    { 0x2E555, FX32(28), -0xF00, 0x2E }
};

static inline fx32 roundUp(fx32 value) { return (value + FX32(1) - 1) & -FX32(1); }
static inline fx32 getHalfHeight(fx32 halfWidth) { return halfWidth * 3 / 4; }

void StageCamera::updateState()
{
    if (stateChanged) {
        (this->*beginFunctions[state])();
        stateChanged = false;
    }
    (this->*update)();
}

void StageCamera::switchState(u32 newState)
{
    state = newState;
    update = updateFunctions[newState];
    stateChanged = true;
}

void StageCamera::updateCloseUp()
{
    Player* player = Game::getLocalPlayer();
    PlayerHeight height = player->getHeight();
    Vec3 closeFocus;
    if ((Stage::endFlags & Stage::END_CAMERA_STOPS) == 0) {
        s16 targetRoll = closeUps[height].roll;
        closeFocus = player->position;
        closeFocus.y += closeUps[height].y - FX32(1);
        Math::lerp(focus, closeFocus, CLOSE_UP_SPEED, FX32(4096), FX32(0.0625));
        Math::lerpFx32(halfWidth, targetHalfWidth, CLOSE_UP_SPEED, FX32(4096), FX32(0.0625));
        if ((Stage::endFlags & Stage::END_CAMERA_TURNS) != 0)
            Math::stepFx<s16>((s16&)roll, targetRoll, 0x100);
    }

    Vec3 center = wrapFocus(focus.x, focus.y, focus.z);
    target = center;
    Vec3 offset(0, 0, DISTANCE);
    rotation.x = roll;
    rotation.y = 0;
    rotation.z = 0;
    MTX::setRotation(Game::modelMatrix, rotation.x, rotation.y, rotation.z);
    MTX_MultVec43(&offset, &Game::modelMatrix, &offset);
    GFX::cameraRotation = Game::modelMatrix;
    position.x = offset.x + center.x;
    position.y = offset.y + center.y;
    position.z = offset.z + center.z;
    fx32 halfHeight = getHalfHeight(halfWidth);
    setProjection(halfHeight, -halfHeight, -halfWidth, halfWidth, FX_Div(halfWidth, SCREEN_HALF_WIDTH));
}

void StageCamera::beginCloseUp()
{
    Player* player = Game::getLocalPlayer();
    PlayerHeight height = player->getHeight();
    halfWidth = Stage::cameraWidth[Game::localPlayerID] >> 1;
    targetHalfWidth = closeUps[height].halfWidth;
    focus.x = Stage::cameraX[Game::localPlayerID];
    focus.y = Stage::cameraY[Game::localPlayerID];
    focus.x += halfWidth;
    focus.y += getHalfHeight(halfWidth);
    focus.y = -focus.y;
    focus.z = player->position.z;
    roll = 0;
}

void StageCamera::updateScroll()
{
    u32 playerID = Game::localPlayerID;
    fx32 width = Stage::cameraWidth[playerID];
    fx32 height = Stage::cameraHeight[playerID];
    fx32 x = roundUp(Stage::cameraX[playerID]);
    fx32 y = roundUp(Stage::cameraY[playerID]);
    Vec3 corner = wrapFocus(x, -(height + y), 0);
    target = corner;
    position.x = corner.x;
    position.y = corner.y;
    position.z = corner.z + DISTANCE;
    setProjection(height, 0, 0, width, Stage::cameraZoom[playerID]);
}

void StageCamera::beginScroll()
{
}

s32 StageCamera::onUpdate()
{
    NNS_G3dGeFlushBuffer();
    Game::localCameraX = Stage::cameraX[Game::localPlayerID];
    updateState();
    return true;
}

s32 StageCamera::onRender()
{
    NNS_G3dGeFlushBuffer();
    G3i_LookAt_(&position, &up, &target, true, &viewMatrix);
    NNS_G3dGlbLookAt(&position, &up, &target);
    return OrthoView::onRender();
}

s32 StageCamera::onCreate()
{
    GFX::cameraScale = FX32(1);
    MTX_Identity43_(&GFX::cameraRotation);
    up.x = 0;
    up.y = FX32(1);
    up.z = 0;
    rotation.x = 0;
    rotation.y = 0;
    rotation.z = 0;
    unk02129320 = 0;
    unk02129324 = 0;
    NNS_G3dGlbPolygonAttr(0, GX_POLYGONMODE_MODULATE, GX_CULL_BACK, 0, 28, GX_POLYGON_ATTR_MISC_XLU_DEPTH_UPDATE);
    switchState(STATE_SCROLL);
    GFX::sortMode = GX_SORTMODE_MANUAL;
    GFX::bufferMode = GX_BUFFERMODE_Z;
    onUpdate();
    return true;
}

void StageCamera::setViewLighting(u8 viewID)
{
    GFX::setLighting(StageView::getLightType(viewID));
}

void StageCamera::setPlayerLighting(s32 playerID)
{
    if (playerID == (s32)Game::localPlayerID)
        setViewLighting(Game::getPlayer(playerID)->viewID);
}

void StageCamera::setProjection(fx32 top, fx32 bottom, fx32 left, fx32 right, fx32 scale)
{
    G3i_OrthoW_(top, bottom, left, right, NEAR, FAR, SCALE_W, true, NULL);
    NNS_G3dGlbOrthoW(top, bottom, left, right, NEAR, FAR, SCALE_W);
    GFX::cameraScale = scale;
}

Vec3 StageCamera::wrapFocus(fx32 x, fx32 y, fx32 z)
{
    if (!Stage::hasSetting(STAGE_WRAP_AROUND))
        return Vec3(x, y, z);
    Vec3 result;
    result.x = x & Game::wrapX;
    if (Game::wrapType == Game::WRAP_SCROLLING) {
        fx32 width = Stage::viewSides[Game::localPlayerID].right;
        if (result.x < width / 2)
            result.x += width;
    }
    result.y = y;
    result.z = 0;
    Game::scrollingWrapLeft = result.x - Stage::viewSides[Game::localPlayerID].right / 2;
    return result;
}

StageCamera::~StageCamera()
{
}

Object* StageCamera::construct()
{
    return new StageCamera;
}

OrthoView::~OrthoView()
{
}
