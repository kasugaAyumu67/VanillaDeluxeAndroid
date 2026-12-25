// ov010
#include "Actors/Lift.hpp"
#include "Actors/LiftPath.hpp"
#include "Game/Game.hpp"
#include "Game/Stage.hpp"
#include "Game/StageObjects.hpp"
#include "Graphics/TextureHelper.hpp"
#include "Nitro/G3d.hpp"
#include "System/Cache.hpp"
#include "System/Heap.hpp"

enum { FILE_LIFT_TEXTURES = 0xC70B0596 };

// Points of the pictures are in units of 64 pixels.
#define PICTURE_SCALE FX32(64)
static inline fx16 toPoint(fx32 value) { return value >> 6; }

#define PLATFORM_HEIGHT FX32(8)
#define PLATFORM_MARGIN FX32(4)

static inline fx32 toWholePixels(fx32 value) { return value & ~0xFFF; }

u8 LiftBase::nextDepth;

const s16 VerticalLift::speeds[2] = { FX32(1), FX32(0.5) };
const s16 HorizontalLift::speeds[2] = { FX32(1), FX32(0.5) };

const ActorProfile VerticalLift::profile = { VerticalLift::construct, 0xA1, 0xC8, Lift::loadResources };
const ActorProfile HorizontalLift::profile = { HorizontalLift::construct, 0xA2, 0xC9, Lift::loadResources };
const ActorProfile HorizontalLift::profile163 = { HorizontalLift::construct163, 0xA3, 0xCA, Lift::loadResources };

s32 LiftBase::onCreate()
{
    collisionType = COLLISION_UNK1;
    u32 depth = nextDepth & (DEPTH_COUNT - 1);
    position.z = FX32(64) - (depth << 12);
    nextDepth = (depth + 1) & (DEPTH_COUNT - 1);
    return 1;
}

bool LiftBase::resetDepth()
{
    nextDepth = 0;
    return true;
}

void LiftPicture::setScale(fx32 size)
{
    if (flags & MIRRORED)
        scale.x = -(size << 6);
    else
        scale.x = size << 6;
    scale.y = size << 6;
    scale.z = size << 6;
}

void LiftPicture::render(const Vec3& position, const Vec3& offset, fx32 width, u16 angle)
{
    TextureHelper::beginRenderNoCulling(position, scale, angle);

    fx32 x = offset.x;
    fx16 top = toPoint(offset.y);
    fx16 bottom = toPoint(offset.y - FX32(16));

    TextureHelper::bindTexture(leftEnd);
    fx16 left = toPoint(x);
    x += FX32(16);
    fx16 right = toPoint(x);
    G3_Begin(GX_BEGIN_QUADS);
    G3_TexCoord(0, 0);
    G3_Vtx(left, top, 0);
    G3_TexCoord(0, FX32(16));
    G3_VtxXY(left, bottom);
    G3_TexCoord(FX32(16), FX32(16));
    G3_VtxXY(right, bottom);
    G3_TexCoord(FX32(16), 0);
    G3_VtxXY(right, top);
    G3_End();

    fx32 middleWidth = width - FX32(32);
    if (middleWidth > 0) {
        TextureHelper::bindTexture(middle);
        left = right;
        x += middleWidth;
        right = toPoint(x);
        G3_Begin(GX_BEGIN_QUADS);
        G3_TexCoord(0, 0);
        G3_VtxXY(left, top);
        G3_TexCoord(0, FX32(16));
        G3_VtxXY(left, bottom);
        G3_TexCoord(middleWidth, FX32(16));
        G3_VtxXY(right, bottom);
        G3_TexCoord(middleWidth, 0);
        G3_VtxXY(right, top);
        G3_End();
    }

    TextureHelper::bindTexture(rightEnd);
    left = right;
    right = toPoint(x + FX32(16));
    G3_Begin(GX_BEGIN_QUADS);
    G3_TexCoord(0, 0);
    G3_VtxXY(left, top);
    G3_TexCoord(0, FX32(16));
    G3_VtxXY(left, bottom);
    G3_TexCoord(FX32(16), FX32(16));
    G3_VtxXY(right, bottom);
    G3_TexCoord(FX32(16), 0);
    G3_VtxXY(right, top);
    G3_End();
}

void LiftPicture::setup(u8 pictureFlags)
{
    flags = pictureFlags;
    setupTextures();
    if (pictureFlags & MIRRORED)
        scale.x = -PICTURE_SCALE;
    else
        scale.x = PICTURE_SCALE;
    scale.y = PICTURE_SCALE;
    scale.z = PICTURE_SCALE;
}

void LiftPicture::setupTextures()
{
    TextureHelper::setupTexture(texture, leftEnd, 0, 0, 0);
    TextureHelper::setupTexture(texture, middle, GX_TEXREPEAT_S, 1, 1);
    TextureHelper::setupTexture(texture, rightEnd, 0, 2, 2);
}

bool LiftPicture::load(u32 fileID)
{
    return texture.load(FS::Cache::getFile(fileID));
}

void LiftPicture::loadFile(u32 fileID)
{
    FS::Cache::loadFile(fileID, false);
}

void Lift::show()
{
    size = FX32(1);
    picture.setScale(FX32(1));
    sizeState = SIZE_FULL;
}

void Lift::shrink()
{
    sizeState = size != 0 ? SIZE_SHRINKING : SIZE_HIDDEN;
}

void Lift::grow()
{
    size = 0;
    swing = FX32(1);
    swingAngle = 0x2000;
    sizeState = SIZE_GROWING;
}

void Lift::updateSize()
{
    if (sizeState == SIZE_GROWING) {
        s32 newSize = FX32(1);
        s32 newSwing = swing - ((swing >> 4) + 0x80);
        if (newSwing < 0)
            newSwing = 0;
        if (newSwing == 0) {
            sizeState = SIZE_FULL;
        } else {
            swingAngle += 0x1000;
            newSize = FX32(1) - FX_Mul(newSwing, FX_Cos(swingAngle));
        }
        swing = newSwing;
        size = newSize;
        picture.setScale(newSize);
    } else if (sizeState == SIZE_SHRINKING) {
        s32 newSize = size - 0x1C0;
        if (newSize <= 0x200) {
            newSize = 0;
            sizeState = SIZE_HIDDEN;
        }
        size = newSize;
        picture.setScale(newSize);
    }
}

void Lift::hide()
{
    size = 0;
    swing = FX32(1);
    swingAngle = 0;
    sizeState = SIZE_HIDDEN;
}

s32 Lift::onCreate()
{
    if (!prepareResourcesSafe(0x40, Memory::gameHeapPtr))
        return 0;
    scale.x = FX32(1);
    scale.y = FX32(1);
    scale.z = FX32(1);
    return LiftBase::onCreate();
}

bool Lift::onPrepareResources()
{
    return picture.load(FILE_LIFT_TEXTURES);
}

bool Lift::loadResources()
{
    LiftPicture::loadFile(FILE_LIFT_TEXTURES);
    return resetDepth();
}

s32 VerticalLift::onDestroy()
{
    platform.unlink();
    return 1;
}

s32 VerticalLift::onRender()
{
    if (isHidden())
        return 1;
    Vec3 place = position;
    place.x = toWholePixels(place.x - pictureOffset.x);
    place.y = toWholePixels(place.y);
    NNS_G3dGeFlushBuffer();
    G3_LoadMtx43(&Game::viewMatrix);
    picture.render(place, pictureOffset, width, 0);
    return 1;
}

bool VerticalLift::updateMain()
{
    if (destroyInactive(0))
        return true;
    updateState(NULL);
    updateSize();
    platform.follow();
    return true;
}

s32 VerticalLift::onCreate()
{
    if (!Lift::onCreate())
        return 0;
    s32 tiles = (settings & SETTING_WIDTH) + 1;
    if (tiles < 2)
        tiles = 2;
    width = tiles * TILE_SIZE;
    pictureOffset.x = -tiles * (TILE_SIZE / 2);
    pictureOffset.y = FX32(8);
    pictureOffset.z = 0;
    picture.setup(0);
    hide();

    fx32 halfWidth = tiles * (TILE_SIZE / 2);
    centerOffset.x = halfWidth;
    centerOffset.y = 0;
    centerOffset.z = 0;
    platform.init(this, halfWidth, 0, PLATFORM_HEIGHT, halfWidth + PLATFORM_MARGIN, -(halfWidth + PLATFORM_MARGIN), 0, 0,
                  NULL);
    platform.link();
    spawnPosition = position;

    u32 bits = settings;
    s32 distance = LiftPath::getDistance(bits);
    viewOffset.x = 64;
    viewOffset.y = 0;
    activeSize.x = 128;
    activeSize.y = distance * 32 + 16;
    renderSize.x = 128;
    renderSize.y = distance * 32 + 16;
    startsBackward = LiftPath::isBackward(bits);
    backward = LiftPath::isBackward(bits);
    LiftPath::setEnds(ends, bits);
    ends[0] += position.y;
    ends[1] += position.y;
    speed = speeds[LiftPath::isSlow(bits)];
    updateFunction = NULL;
    needsEvent = bits & LiftPath::SETTING_EVENT;
    if (needsEvent) {
        if (Stage::events & Stage::spawningEvents) {
            show();
            switchState(&VerticalLift::moveState, NULL);
        } else {
            switchState(&VerticalLift::hiddenState, NULL);
        }
    } else {
        show();
        switchState(&VerticalLift::moveState, NULL);
    }
    return 1;
}

bool VerticalLift::moveState(void*)
{
    if (updateStep == 0) {
        updateStep++;
        platform.link();
        velocity.x = 0;
        velocity.y = 0;
        velocity.z = 0;
    } else if (updateStep != -1) {
        fx32 step;
        position.y = LiftPath::move(position.y, ends, backward, speed, step);
        if (needsEvent && !(Stage::events & eventMask))
            switchState(&VerticalLift::hiddenState, NULL);
    }
    return true;
}

bool VerticalLift::hiddenState(void*)
{
    if (updateStep == 0) {
        updateStep++;
        shrink();
        platform.unlink();
    } else if (updateStep == -1) {
        position.x = spawnPosition.x;
        position.y = spawnPosition.y;
        position.z = spawnPosition.z;
        backward = startsBackward;
        grow();
    } else if (Stage::events & eventMask) {
        switchState(&VerticalLift::moveState, NULL);
    }
    return true;
}

bool VerticalLift::updateState(void* arg)
{
    return (this->*updateFunction)(arg);
}

bool VerticalLift::switchState(StateFunction function, void* arg)
{
    if (updateFunction == function)
        return true;
    if (isSet(updateFunction)) {
        updateStep = -1;
        (this->*updateFunction)(arg);
    }
    updateFunction = function;
    updateStep = 0;
    (this->*updateFunction)(arg);
    return true;
}

Object* VerticalLift::construct()
{
    return new VerticalLift;
}

bool HorizontalLift::skipRender()
{
    if (forceRender || updateStateID == UPDATE_CARRIED)
        return false;
    Vec3 place = position;
    place.x += offset;
    return Stage::isOutsideCamera(place, viewBox, Game::localPlayerID);
}

s32 HorizontalLift::onDestroy()
{
    platform.unlink();
    return 1;
}

s32 HorizontalLift::onRender()
{
    if (isHidden())
        return 1;
    Vec3 place = position;
    place.x += halfWidth;
    place.x = toWholePixels(place.x + offset);
    place.y = toWholePixels(place.y);
    NNS_G3dGeFlushBuffer();
    G3_LoadMtx43(&Game::viewMatrix);
    picture.render(place, pictureOffset, width, 0);
    return 1;
}

bool HorizontalLift::updateMain()
{
    if (destroyInactive(0))
        return true;
    updateState(NULL);
    updateSize();
    platform.center.x = halfWidth + offset;
    platform.center.y = 0;
    centerOffset.x = halfWidth + offset;
    centerOffset.y = 0;
    centerOffset.z = 0;
    platform.follow();
    return true;
}

s32 HorizontalLift::onCreate()
{
    if (!Lift::onCreate())
        return 0;
    u32 bits = settings;
    s32 tiles = (bits & SETTING_WIDTH) + 1;
    if (tiles < 2)
        tiles = 2;
    width = tiles * TILE_SIZE;
    pictureOffset.x = -tiles * (TILE_SIZE / 2);
    pictureOffset.y = FX32(8);
    pictureOffset.z = 0;
    picture.setup(0);
    hide();

    halfWidth = tiles * (TILE_SIZE / 2);
    viewBox.x = halfWidth;
    viewBox.y = 0;
    viewBox.halfWidth = halfWidth;
    viewBox.halfHeight = FX32(8);
    offset = 0;
    centerOffset.x = halfWidth;
    centerOffset.y = 0;
    centerOffset.z = 0;
    platform.init(this, halfWidth, 0, PLATFORM_HEIGHT, halfWidth + PLATFORM_MARGIN, -(halfWidth + PLATFORM_MARGIN), 0, 0,
                  NULL);
    platform.link();

    startDirection = LiftPath::isBackward(bits);
    direction = LiftPath::isBackward(bits);
    LiftPath::setEnds(ends, bits);
    speed = speeds[LiftPath::isSlow(bits)];
    step = 0;
    updateFunction = NULL;
    needsEvent = bits & LiftPath::SETTING_EVENT;
    if (needsEvent) {
        if (Stage::events & Stage::spawningEvents) {
            show();
            switchState(&HorizontalLift::moveState, NULL);
        } else {
            switchState(&HorizontalLift::hiddenState, NULL);
        }
    } else {
        show();
        switchState(&HorizontalLift::moveState, NULL);
    }
    return 1;
}

bool HorizontalLift::moveState(void*)
{
    if (updateStep == 0) {
        updateStep++;
        platform.link();
    } else if (updateStep != -1) {
        fx32 newStep;
        offset = LiftPath::move(offset, ends, direction, speed, newStep);
        step = newStep;
        if (needsEvent && !(Stage::events & eventMask))
            switchState(&HorizontalLift::hiddenState, NULL);
    }
    return true;
}

bool HorizontalLift::hiddenState(void*)
{
    if (updateStep == 0) {
        updateStep++;
        shrink();
        platform.unlink();
    } else if (updateStep == -1) {
        offset = 0;
        step = 0;
        direction = startDirection;
        grow();
    } else if (Stage::events & eventMask) {
        switchState(&HorizontalLift::moveState, NULL);
    }
    return true;
}

bool HorizontalLift::updateState(void* arg)
{
    return (this->*updateFunction)(arg);
}

bool HorizontalLift::switchState(StateFunction function, void* arg)
{
    if (updateFunction == function)
        return true;
    if (isSet(updateFunction)) {
        updateStep = -1;
        (this->*updateFunction)(arg);
    }
    updateFunction = function;
    updateStep = 0;
    (this->*updateFunction)(arg);
    return true;
}

Object* HorizontalLift::construct163()
{
    return new HorizontalLift;
}

Object* HorizontalLift::construct()
{
    return new HorizontalLift;
}
