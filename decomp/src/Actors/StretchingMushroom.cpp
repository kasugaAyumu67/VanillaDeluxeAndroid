// ov090
#include "Actors/StretchingMushroom.hpp"
#include "Game/Game.hpp"
#include "Game/Stage.hpp"
#include "Game/StageObjects.hpp"
#include "Graphics/Particle.hpp"
#include "Math/Math.hpp"
#include "Nitro/G3d.hpp"
#include "Physics/PlatformMgr.hpp"
#include "Sound/SND.hpp"
#include "System/Heap.hpp"

enum {
    SFX_SINK = 0x12C,
    SFX_RISE = 0x130
};

#define SURFACE_HEIGHT FX32(33)         // of the cap above the stem's end
#define EDGE_WIDTH FX32(6)
#define SLOPE_WIDTH 0x1138C
#define SLOPE_ANGLE 0x12E4

#define COLLIDER_HEIGHT FX32(29)        // above the stem's end

#define MAX_SPEED FX32(2)
#define ACCEL FX32(0.25)

enum { VANISH_TIME = 16 };

const AcConfig StretchingMushroom::colliderConfig = {
    { 0, 0, 0, FX32(8) }, GROUP_ENTITY, ATTACK_NONE, AC_BIT(GROUP_PLAYER), 0, 0, touchCallback
};

const ActorProfile StretchingMushroom::profile = {
    StretchingMushroom::construct, 0xBF, 0xED, StretchingMushroom::loadResources
};

inline bool StretchingMushroom::isEventOn() const
{
    return !needsEvent || (Stage::events & eventMask) != 0;
}

inline void StretchingMushroom::updateCollider()
{
    playerTouches = false;
    activeCollider.config.rect.y = height + COLLIDER_HEIGHT;
}

s32 StretchingMushroom::onDestroy()
{
    unlinkPlatforms();
    return 1;
}

s32 StretchingMushroom::onRender()
{
    (this->*renderFunction)();
    return 1;
}

bool StretchingMushroom::updateMain()
{
    if (destroyInactive(0))
        return true;
    updateState(NULL);
    picture.setHeight(height);
    platforms.follow();
    return true;
}

s32 StretchingMushroom::onCreate()
{
    u32 firstTiles = (settings & SETTING_HEIGHT) >> 4;
    u32 targetTiles = (settings & SETTING_TARGET) >> 8;
    type = targetTiles < firstTiles ? StretchingMushroomCap::TYPE_YELLOW : StretchingMushroomCap::TYPE_ORANGE;
    if (!prepareResourcesSafe(0x40, Memory::gameHeapPtr))
        return 0;
    if (!LiftBase::onCreate())
        return 0;
    fx32 first = (firstTiles + 1) * FX32(16);
    firstHeight = first;
    height = first;
    fx32 target = (targetTiles + 1) * FX32(16) - FX32(1);
    targetHeight = target;
    u32 middles = settings & SETTING_WIDTH;
    position.y -= first;
    halfWidth = middles * FX32(8) + EDGE_WIDTH;
    fx32 middle = first >> 1;
    platforms.init(this, middle, middle + SURFACE_HEIGHT, halfWidth, SLOPE_WIDTH, SLOPE_ANGLE);
    platforms.setModifier(TILE_MODIFIER_NO_SLIDING);
    platforms.platforms[MushroomPlatforms::TOP].carryMode = Platform::CARRY_BY_STEP;
    platforms.platforms[MushroomPlatforms::RIGHT].carryMode = Platform::CARRY_BY_STEP;
    platforms.platforms[MushroomPlatforms::LEFT].carryMode = Platform::CARRY_BY_STEP;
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
    renderFunction = &StretchingMushroom::renderPicture;
    updateFunction = NULL;
    if (Stage::spawningEvents != 0) {
        needsEvent = true;
        switchState(&StretchingMushroom::hiddenState, NULL);
    } else {
        needsEvent = false;
        if (comesBack)
            switchState(&StretchingMushroom::returnState, NULL);
        else
            switchState(&StretchingMushroom::waitState, NULL);
    }
    return 1;
}

bool StretchingMushroom::vanishState(void*)
{
    if (updateStep == 0) {
        updateStep++;
        timer = VANISH_TIME;
        makeSmoke();
    } else if (updateStep != -1) {
        timer--;
        if (timer == 0)
            switchState(&StretchingMushroom::hiddenState, NULL);
    }
    return true;
}

bool StretchingMushroom::returnState(void*)
{
    if (updateStep == 0) {
        updateStep++;
        activeCollider.link();
        linkPlatforms();
        renderFunction = &StretchingMushroom::renderPicture;
    } else if (updateStep != -1) {
        if (!isEventOn()) {
            switchState(&StretchingMushroom::vanishState, NULL);
        } else if (isPlayerOn()) {
            switchState(&StretchingMushroom::stretchState, NULL);
        } else {
            stretchTo(firstHeight);
            playSound();
        }
        updateCollider();
    }
    return true;
}

bool StretchingMushroom::stretchState(void*)
{
    if (updateStep == 0) {
        updateStep++;
        activeCollider.link();
        linkPlatforms();
        renderFunction = &StretchingMushroom::renderPicture;
    } else if (updateStep != -1) {
        if (!isEventOn()) {
            switchState(&StretchingMushroom::vanishState, NULL);
        } else if (isPlayerOn()) {
            stretchTo(targetHeight);
            playSound();
        } else if (playerTouches) {
            speed = 0;
        } else {
            switchState(&StretchingMushroom::returnState, NULL);
        }
        updateCollider();
    }
    return true;
}

bool StretchingMushroom::stretchOnceState(void*)
{
    if (updateStep == 0) {
        updateStep++;
    } else if (updateStep != -1) {
        if (!isEventOn()) {
            switchState(&StretchingMushroom::vanishState, NULL);
        } else {
            stretchTo(targetHeight);
            playSound();
        }
    }
    return true;
}

bool StretchingMushroom::waitState(void*)
{
    if (updateStep == 0) {
        updateStep++;
        height = firstHeight;
        speed = 0;
        linkPlatforms();
        if (needsEvent)
            makeSmoke();
        renderFunction = &StretchingMushroom::renderPicture;
    } else if (updateStep != -1) {
        if (!isEventOn())
            switchState(&StretchingMushroom::vanishState, NULL);
        else if (isPlayerOn())
            switchState(&StretchingMushroom::stretchOnceState, NULL);
    }
    return true;
}

bool StretchingMushroom::hiddenState(void*)
{
    if (updateStep == 0) {
        updateStep++;
        activeCollider.unlink();
        unlinkPlatforms();
        renderFunction = &StretchingMushroom::renderNothing;
    } else if (updateStep != -1) {
        if (Stage::events & eventMask) {
            if (comesBack) {
                height = firstHeight;
                speed = 0;
                activeCollider.link();
                makeSmoke();
                switchState(&StretchingMushroom::returnState, NULL);
            } else {
                switchState(&StretchingMushroom::waitState, NULL);
            }
        }
    }
    return true;
}

void StretchingMushroom::makeSmoke()
{
    Vec3 place(position);
    place.y += height;
    place.y += FX32(24);
    Particle::Handler::createBigSmokePuff(place);
}

s32 StretchingMushroom::isPlayerOn()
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

void StretchingMushroom::playSound()
{
    Vec3 place(position);
    place.y += height;
    if (speed < 0)
        SND::playSFXContinuous(SFX_SINK, &place);
    else if (speed > 0)
        SND::playSFXContinuous(SFX_RISE, &place);
}

void StretchingMushroom::stretchTo(fx32 newHeight)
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

void StretchingMushroom::placePlatforms(const Vec2& center, fx32 surfaceHeight)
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

void StretchingMushroom::unlinkPlatforms()
{
    platforms.unlink();
}

void StretchingMushroom::linkPlatforms()
{
    platforms.link();
}

void StretchingMushroom::damagePlayer(ActiveCollider&, Player&)
{
    playerTouches = true;
}

void StretchingMushroom::touchCallback(ActiveCollider& self, ActiveCollider& other)
{
    if (other.owner->actorType == ACTOR_PLAYER)
        ((StageEntity*)self.owner)->damagePlayer(self, *(Player*)other.owner);
}

bool StretchingMushroom::updateState(void* arg)
{
    return (this->*updateFunction)(arg);
}

bool StretchingMushroom::switchState(StateFunction function, void* arg)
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

void StretchingMushroom::renderPicture()
{
    NNS_G3dGeFlushBuffer();
    G3_LoadMtx43(&Game::viewMatrix);
    picture.render(position);
}

void StretchingMushroom::renderNothing()
{
}

bool StretchingMushroom::onPrepareResources()
{
    return picture.load(type);
}

bool StretchingMushroom::loadResources()
{
    StretchingMushroomPicture::loadFiles();
    return resetDepth();
}

Object* StretchingMushroom::construct()
{
    return new StretchingMushroom;
}
