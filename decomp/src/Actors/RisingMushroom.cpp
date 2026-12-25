// ov049
#include "Actors/RisingMushroom.hpp"
#include "Game/Game.hpp"
#include "Game/Stage.hpp"
#include "Game/StageObjects.hpp"
#include "Graphics/Particle.hpp"
#include "Graphics/TextureHelper.hpp"
#include "Math/Math.hpp"
#include "Nitro/G3d.hpp"
#include "Nitro/Gx.hpp"
#include "Physics/PlatformMgr.hpp"
#include "System/Cache.hpp"
#include "System/Heap.hpp"

enum {
    FILE_CAP = 0x533,
    FILE_STEM = 0x541
};

static inline fx16 toPoint(fx32 value) { return value >> 6; }

// Repeats from left to right, every second time turned around: the right end is the left one's reflection.
#define TEXPARAM_REFLECT_S (GX_TEXREPEAT_S | 0x40000)

#define STEM_DEPTH FX32(0.25)           // the stem is that much farther back than the cap

#define SURFACE_HEIGHT FX32(33)         // of the cap above the stem's end
#define SLOPE_WIDTH 0x17F47
#define SLOPE_ANGLE 0x12E4

#define COLLIDER_HEIGHT FX32(29)        // above the stem's end

#define MAX_SPEED FX32(2)
#define ACCEL FX32(0.25)

const AcConfig RisingMushroom::colliderConfig = {
    { 0, 0, 0, FX32(8) }, GROUP_ENTITY, ATTACK_NONE, AC_BIT(GROUP_PLAYER), 0, 0, touchCallback
};

const ActorProfile RisingMushroom::profile = {
    RisingMushroom::construct, 0xC0, 0xEE, RisingMushroom::loadResources
};

// A piece of the cap; s: where it begins in the texture.
static inline void addPiece(fx16 left, fx16 right, fx16 top, fx16 bottom, fx32 s)
{
    G3_TexCoord(s, 0);
    G3_VtxXY(left, top);
    G3_TexCoord(s, FX32(24));
    G3_VtxXY(left, bottom);
    G3_TexCoord(s + FX32(16), FX32(24));
    G3_VtxXY(right, bottom);
    G3_TexCoord(s + FX32(16), 0);
    G3_VtxXY(right, top);
}

void RisingMushroomCap::render(const Vec3& position)
{
    TextureHelper::beginRender(position, TextureHelper::vertexScale);
    TextureHelper::bindTexture(info);

    const fx16 pieceWidth = FX32(16) >> 6;
    fx16 x = left + pieceWidth;
    G3_Begin(GX_BEGIN_QUADS);
    G3_TexCoord(0, 0);
    G3_Vtx(left, top, 0);
    G3_TexCoord(0, FX32(24));
    G3_VtxXY(left, bottom);
    G3_TexCoord(FX32(16), FX32(24));
    G3_VtxXY(x, bottom);
    G3_TexCoord(FX32(16), 0);
    G3_VtxXY(x, top);
    while (x < rightEnd) {
        fx16 next = x + pieceWidth;
        addPiece(x, next, top, bottom, FX32(16));
        x = next;
    }
    addPiece(x, x + pieceWidth, top, bottom, FX32(112));
    G3_End();
}

void RisingMushroomCap::setup(fx32 y, s32 middles)
{
    setY(y);
    left = toPoint(-middles * FX32(8)) - toPoint(FX32(16));
    rightEnd = left + toPoint(FX32(16)) + middles * toPoint(FX32(16));
    TextureHelper::setupTexture(texture, info, TEXPARAM_REFLECT_S, 0, 0);
}

void RisingMushroomCap::setY(fx32 y)
{
    top = toPoint(y + FX32(17));
    bottom = toPoint(y - FX32(7));
}

bool RisingMushroomCap::load()
{
    return texture.load(FS::Cache::getFile(FILE_CAP));
}

void RisingMushroomCap::loadFile()
{
    FS::Cache::loadFile(FILE_CAP, false);
}

void RisingMushroomStem::render(const Vec3& position, fx32 fullHeight, fx32 height)
{
    TextureHelper::beginRender(position, TextureHelper::vertexScale);

    const fx16 left = -FX32(8) >> 6;
    const fx16 right = FX32(8) >> 6;
    fx16 jointY = toPoint(height);
    fx16 topY = jointY + (FX32(16) >> 6);
    G3_TexPlttBase(paletteParams);
    G3_TexImageParam(params);
    G3_Begin(GX_BEGIN_QUADS);
    G3_TexCoord(0, fullHeight);
    G3_Vtx(left, 0, 0);
    G3_TexCoord(FX32(16), fullHeight);
    G3_VtxXY(right, 0);
    G3_TexCoord(FX32(16), 0);
    G3_VtxXY(right, jointY);
    G3_TexCoord(0, 0);
    G3_VtxXY(left, jointY);
    G3_End();

    G3_TexImageParam(topParams);
    G3_Begin(GX_BEGIN_QUADS);
    G3_TexCoord(0, FX32(16));
    G3_VtxXY(left, jointY);
    G3_TexCoord(FX32(16), FX32(16));
    G3_VtxXY(right, jointY);
    G3_TexCoord(FX32(16), 0);
    G3_VtxXY(right, topY);
    G3_TexCoord(0, 0);
    G3_VtxXY(left, topY);
    G3_End();
}

void RisingMushroomStem::setup()
{
    // Bits of G3_TexImageParam.
    const u32 addressMask = 0xFFFF;         // in 8 bytes
    const u32 heightMask = 0x3800000;
    const u32 height16 = 0x800000;

    // The rest's texture is the lower half of the whole one: it alone can repeat.
    topParams = TextureHelper::getTextureParams(texture, 0);
    u32 lowerHalf = ((topParams & addressMask) + 0x20) & addressMask;
    params = (topParams & ~(heightMask | GX_TEXREPEAT_MASK | addressMask)) | lowerHalf | height16 | GX_TEXREPEAT_T;
    paletteParams = TextureHelper::getPaletteParams(texture, 0);
}

bool RisingMushroomStem::load()
{
    return texture.load(FS::Cache::getFile(FILE_STEM));
}

void RisingMushroomStem::loadFile()
{
    FS::Cache::loadFile(FILE_STEM, false);
}

void RisingMushroomPicture::setHeight(fx32 newHeight)
{
    cap.setY((newHeight >> 1) + FX32(16));
    height = newHeight;
}

void RisingMushroomPicture::render(const Vec3& position)
{
    G3_PushMtx();
    Vec3 capPlace(position);
    capPlace.y += height >> 1;
    cap.render(capPlace);
    G3_PopMtx(1);
    Vec3 stemPlace(position);
    stemPlace.z -= STEM_DEPTH;
    stem.render(stemPlace, fullHeight, height);
}

void RisingMushroomPicture::setup(fx32 newFullHeight, fx32 newHeight, s32 middles)
{
    fullHeight = newFullHeight;
    height = newHeight;
    cap.setup((newHeight >> 1) + FX32(16), middles);
    stem.setup();
}

bool RisingMushroomPicture::load()
{
    if (!cap.load())
        return false;
    return stem.load();
}

void RisingMushroomPicture::loadFiles()
{
    RisingMushroomCap::loadFile();
    RisingMushroomStem::loadFile();
}

inline void RisingMushroom::updateCollider()
{
    playerTouches = false;
    activeCollider.config.rect.y = height + COLLIDER_HEIGHT;
}

s32 RisingMushroom::onDestroy()
{
    unlinkPlatforms();
    return 1;
}

s32 RisingMushroom::onRender()
{
    (this->*renderFunction)();
    return 1;
}

bool RisingMushroom::updateMain()
{
    if (destroyInactive(0))
        return true;
    updateState(NULL);
    picture.setHeight(height);
    platforms.follow();
    return true;
}

s32 RisingMushroom::onCreate()
{
    if (!prepareResourcesSafe(0x40, Memory::gameHeapPtr))
        return 0;
    if (!LiftBase::onCreate())
        return 0;
    fx32 first = (((settings & SETTING_HEIGHT) >> 4) + 1) * FX32(16);
    firstHeight = first;
    height = first;
    u32 middles = settings & SETTING_WIDTH;
    position.y -= first;
    fx32 target = (((settings & SETTING_TARGET) >> 8) + 1) * FX32(16) - FX32(1);
    targetHeight = target;
    halfWidth = middles * FX32(8);
    fx32 middle = first >> 1;
    platforms.init(this, middle, middle + SURFACE_HEIGHT, halfWidth, SLOPE_WIDTH, SLOPE_ANGLE);
    platforms.setModifier(TILE_MODIFIER_NO_SLIDING);
    for (s32 i = 0; i < MushroomPlatforms::COUNT; i++) {
        platforms.platforms[i].carryMode = Platform::CARRY_BY_STEP;
        platforms.platforms[i].flags |= Platform::LEVEL_GROUND;
    }
    placePlatforms(Vec2(0, middle), middle + SURFACE_HEIGHT);
    picture.setup(MATH_MAX(target, first), first, middles);
    speed = 0;

    activeCollider.init(this, colliderConfig, 0);
    if (target > first)
        activeCollider.config.rect.halfWidth = middles * FX32(8) + FX32(9);
    else
        activeCollider.config.rect.halfWidth = middles * FX32(8) + FX32(17);
    activeCollider.config.rect.y = first + COLLIDER_HEIGHT;
    playerTouches = false;
    comesBack = (settings & SETTING_COMES_BACK) >> 12;
    renderFunction = &RisingMushroom::renderPicture;
    updateFunction = NULL;
    if (Stage::spawningEvents != 0) {
        needsEvent = true;
        switchState(&RisingMushroom::hiddenState, NULL);
    } else {
        needsEvent = false;
        if (comesBack)
            switchState(&RisingMushroom::returnState, NULL);
        else
            switchState(&RisingMushroom::waitState, NULL);
    }
    return 1;
}

bool RisingMushroom::returnState(void*)
{
    if (updateStep == 0) {
        updateStep++;
        activeCollider.link();
        linkPlatforms();
        renderFunction = &RisingMushroom::renderPicture;
    } else if (updateStep != -1) {
        if (!checkEventOver()) {
            if (isPlayerOn())
                switchState(&RisingMushroom::stretchState, NULL);
            else
                stretchTo(firstHeight);
        }
        updateCollider();
    }
    return true;
}

bool RisingMushroom::stretchState(void*)
{
    if (updateStep == 0) {
        updateStep++;
        activeCollider.link();
        linkPlatforms();
        renderFunction = &RisingMushroom::renderPicture;
    } else if (updateStep != -1) {
        if (!checkEventOver()) {
            if (isPlayerOn())
                stretchTo(targetHeight);
            else if (playerTouches)
                speed = 0;
            else
                switchState(&RisingMushroom::returnState, NULL);
        }
        updateCollider();
    }
    return true;
}

bool RisingMushroom::stretchOnceState(void*)
{
    if (updateStep == 0) {
        updateStep++;
    } else if (updateStep != -1) {
        if (!checkEventOver())
            stretchTo(targetHeight);
    }
    return true;
}

bool RisingMushroom::waitState(void*)
{
    if (updateStep == 0) {
        updateStep++;
        height = firstHeight;
        speed = 0;
        linkPlatforms();
        if (needsEvent)
            makeSmoke();
        renderFunction = &RisingMushroom::renderPicture;
    } else if (updateStep != -1) {
        if (!checkEventOver() && isPlayerOn())
            switchState(&RisingMushroom::stretchOnceState, NULL);
    }
    return true;
}

bool RisingMushroom::hiddenState(void*)
{
    if (updateStep == 0) {
        updateStep++;
        activeCollider.unlink();
        unlinkPlatforms();
        renderFunction = &RisingMushroom::renderNothing;
    } else if (updateStep != -1) {
        if (Stage::events & eventMask) {
            if (comesBack) {
                height = firstHeight;
                speed = 0;
                activeCollider.link();
                makeSmoke();
                switchState(&RisingMushroom::returnState, NULL);
            } else {
                switchState(&RisingMushroom::waitState, NULL);
            }
        }
    }
    return true;
}

bool RisingMushroom::checkEventOver()
{
    if (needsEvent && !(Stage::events & eventMask)) {
        makeSmoke();
        switchState(&RisingMushroom::hiddenState, NULL);
        return true;
    }
    return false;
}

void RisingMushroom::makeSmoke()
{
    Vec3 place(position);
    place.y += height;
    place.y += FX32(24);
    Particle::Handler::createParticleBoss(16, place);
    Particle::Handler::createParticleBoss(17, place);
}

s32 RisingMushroom::isPlayerOn()
{
    RotatingPlatform* end = platforms.platforms + MushroomPlatforms::COUNT;
    for (RotatingPlatform* platform = platforms.platforms; platform < end; platform++) {
        for (PlatformMgr* manager = platform->managers; manager != NULL; manager = manager->next) {
            StageActor* rider = manager->owner;
            if (rider->actorType == ACTOR_PLAYER)
                return rider->collisionMgr.collisionResult & CollisionMgr::GROUND_ANY ? 1 : 2;
        }
    }
    return 0;
}

void RisingMushroom::stretchTo(fx32 newHeight)
{
    fx32 difference = newHeight - height;
    fx32 step = difference >> 2;            // slower near the end
    if (difference < 0) {
        if (step < speed) {
            step = speed - ACCEL;
            if (step < -MAX_SPEED)
                step = -MAX_SPEED;
        } else if (step > -ACCEL) {
            height = newHeight;
            speed = 0;
            return;
        }
    } else {
        if (step > speed) {
            step = speed + ACCEL;
            if (step > MAX_SPEED)
                step = MAX_SPEED;
        } else if (step < ACCEL) {
            height = newHeight;
            step = 0;
        }
    }
    speed = step;
    height += step;
    fx32 middle = height >> 1;
    placePlatforms(Vec2(0, middle), middle + SURFACE_HEIGHT);
}

void RisingMushroom::placePlatforms(const Vec2& center, fx32 surfaceHeight)
{
    RotatingPlatform& top = platforms.platforms[MushroomPlatforms::TOP];
    top.height = surfaceHeight;
    top.center.x = center.x;
    top.center.y = center.y;
    fx32 x = halfWidth + center.x;
    fx32 y = surfaceHeight + center.y;
    RotatingPlatform& right = platforms.platforms[MushroomPlatforms::RIGHT];
    right.center.x = x;
    right.center.y = y;
    RotatingPlatform& left = platforms.platforms[MushroomPlatforms::LEFT];
    left.center.x = -x;
    left.center.y = y;
}

void RisingMushroom::unlinkPlatforms()
{
    platforms.unlink();
}

void RisingMushroom::linkPlatforms()
{
    platforms.link();
}

void RisingMushroom::damagePlayer(ActiveCollider&, Player&)
{
    playerTouches = true;
}

void RisingMushroom::touchCallback(ActiveCollider& self, ActiveCollider& other)
{
    if (other.owner->actorType == ACTOR_PLAYER)
        ((StageEntity*)self.owner)->damagePlayer(self, *(Player*)other.owner);
}

bool RisingMushroom::updateState(void* arg)
{
    return (this->*updateFunction)(arg);
}

bool RisingMushroom::switchState(StateFunction function, void* arg)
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

void RisingMushroom::renderPicture()
{
    NNS_G3dGeFlushBuffer();
    G3_LoadMtx43(&Game::viewMatrix);
    picture.render(position);
}

void RisingMushroom::renderNothing()
{
}

bool RisingMushroom::onPrepareResources()
{
    return picture.load();
}

bool RisingMushroom::loadResources()
{
    RisingMushroomPicture::loadFiles();
    return resetDepth();
}

Object* RisingMushroom::construct()
{
    return new RisingMushroom;
}
